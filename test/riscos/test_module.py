#!/usr/bin/env python3
"""test_module.py: V3DRender,ffa itself, run in Unicorn (emu.py) with a
stand-in for the parts of a Raspberry Pi 4 and RISC OS it uses:

- the V3D's registers, the PM block and the ASB gates as MMIO, with a
  GPU that "runs" a job when its start register is written and finishes
  it when the test says (setting the interrupt status bit, as hardware);
- BCMSupport's property mailbox (board revision, V3D clock);
- OS_Memory 12, 13 and 65, physical memory pools (OS_DynamicArea 0, 1,
  21 and 22, mapped page by page), OS_Hardware 0 and 1 (a HAL_IRQClear
  that counts its calls), OS_ClaimDeviceVector and its release.

The interrupt is delivered by calling the module's device vector entry
in IRQ mode, with its own stack, as the kernel does.

Usage: test_module.py MODULE REGS_JSON
SPDX-License-Identifier: GPL-2.0-or-later
Copyright (c) 2026 Andrew Youll
"""
import json
import re
import struct
import sys

from unicorn import UcError
from unicorn.arm_const import UC_ARM_REG_CPSR, UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_PC
from emu import Machine, Module, EmuError, REGS, SCRATCH, RETURN, X_BIT

R = json.load(open(sys.argv[2]))
V3D_LOG = 0x60000000            # where OS_Memory 13 maps the V3D
PM_LOG = 0x61000000
HAL_CLEAR = RETURN + 0x100      # a HAL routine: counts, returns
ARMOP = RETURN + 0x200          # (0.15) the kernel's ARMops 0, 1 and 3 (8 bytes each)
IRQ_STACK = 0x31000000
AREA_BASE = 0x80000000          # dynamic areas are given out from here
GB = 0x40000000                 # physical page number = address >> 12, as on a Pi

checks = failures = 0


last_what = [None]
def check(cond, what):
    global checks, failures
    checks += 1
    last_what[0] = what
    if not cond:
        failures += 1
        print("FAIL:", what)


class Pi4(Machine):
    def __init__(self):
        super().__init__()
        uc = self.uc
        self.hub = {R["HUB_IDENT0"]: 0x42554856, R["HUB_IDENT1"]: 0x000E1124,
                    R["HUB_IDENT3"]: 0x00000E00, R["MMU_DEBUG_INFO"]: (6 << 8) | (2 << 4)}
        self.core = {R["CTL_IDENT0"]: 0x04443356}
        self.asb = {0x11008: 3, 0x1100C: 3}   # both gates stopped (a fresh boot)
        self.grafx = 0                          # V3D held in reset
        self.started = []                       # (queue, start, end)
        self.writes = []
        uc.mmio_map(V3D_LOG, 0x20000, self._v3d_read, None, self._v3d_write, None)
        uc.mmio_map(PM_LOG, 0x1000, self._pm_read, None, self._pm_write, None)
        uc.mem_write(HAL_CLEAR, struct.pack("<I", 0xE12FFF1E))     # BX lr
        self.hal_clears = 0
        # ARMop 0 Cache_CleanInvalidateAll, 1 Cache_CleanAll: BX lr, counted;
        # 3 Cache_RangeThreshold: MOV r0, #&100000 (1 MB); BX lr
        uc.mem_write(ARMOP, struct.pack("<IIIIII", 0xE12FFF1E, 0, 0xE12FFF1E, 0,
                                        0, 0) + struct.pack("<II", 0xE3A00601, 0xE12FFF1E))
        self.armop_calls = [0, 0]
        uc.hook_add(1 << 2, self._armop, begin=ARMOP, end=ARMOP + 8)
        uc.hook_add(1 << 2, self._code, begin=HAL_CLEAR, end=HAL_CLEAR)  # UC_HOOK_CODE
        uc.mem_map(IRQ_STACK, 0x10000)
        self.saved = None
        self.areas = {}          # number -> dict(base, pages, claimed{idx: pa}, mapped set)
        self.area_next = AREA_BASE
        self.phys_next = 0x10000                # low recommendations: from 256 MB
        self.high_next = GB >> 12               # (0.12) above 1 GB: from 1 GB
        self.high_limit = 0x100000              # a 4 GB Pi: nothing from 4 GB up
        self.honour_range = True                # RISC OS 5.29+ (R4-R7)
        self.mem12 = []                         # (flags, bytes, lo, hi) asked
        self.vector = None
        self.mailbox = []
        self.time = 1000
        self.risc3d = None
        self.risc3d_swi = 0x5AF81               # (0.16) RISC3D_Register, allocated chunk
        self.swi_lookups = []
        self.revision = 0xC03114                # (0.13) a Pi 4B 4GB: processor 3
        self.bcm = True                         # BCMSupport is there
        self.touched = 0                        # GPU/PM register accesses
        self.mem13 = 0                          # devices mapped

    # -- the GPU
    def _v3d_read(self, uc, off, size, ud):
        self.touched += 1
        if off < 0x11000 and getattr(self, "domain", 0) == 0 and getattr(self, "strict_domain", False):
            self.read_while_off = getattr(self, "read_while_off", 0) + 1   # (0.20) would abort
        if off >= 0x11000:
            return self.asb.get(off, 0)
        if off >= 0x4000:
            return self.core.get(off - 0x4000, 0)
        return self.hub.get(off, 0)

    def _v3d_write(self, uc, off, size, value, ud):
        self.touched += 1
        self.writes.append((off, value))
        if off >= 0x11000:
            v = value & 0xFFFFFF
            self.asb[off] = (v & 1) | ((v & 1) << 1)     # ACK follows REQ_STOP
            return
        if off >= 0x4000:
            o = off - 0x4000
            if o == R["CTL_INT_CLR"]:
                self.core[R["CTL_INT_STS"]] = self.core.get(R["CTL_INT_STS"], 0) & ~value
                return
            if o == R["L2TCACTL"]:
                value &= ~R["L2T_BUSY"]
            if o == R["CT0QEA"]:
                self.started.append(("bin", self.core.get(R["CT0QBA"]), value))
            if o == R["CT1QEA"]:
                self.started.append(("render", self.core.get(R["CT1QBA"]), value))
            if o == R["CSD_CFG0"]:                    # (0.38) a compute job starts
                self.started.append(("csd", value) + tuple(self.core.get(R["CSD_CFG0"] + 4 * i, 0)
                                                           for i in range(1, 7)))
            self.core[o] = value
            return
        if off == R["HUB_INT_CLR"]:
            self.hub[R["HUB_INT_STS"]] = self.hub.get(R["HUB_INT_STS"], 0) & ~value
            return
        if off == R["MMUC_CONTROL"]:
            value &= ~R["MMUC_FLUSHING"]
        if off == R["MMU_CTL"]:
            value &= ~R["TLB_CLEARING"]
        self.hub[off] = value

    def _pm_read(self, uc, off, size, ud):
        self.touched += 1
        return self.grafx if off == 0x10C else 0

    def _pm_write(self, uc, off, size, value, ud):
        self.touched += 1
        if off == 0x10C:
            check((value >> 24) == 0x5A, "PM writes carry the password")
            self.grafx = value & 0xFFFFFF

    def _code(self, uc, address, size, ud):
        self.hal_clears += 1

    def _armop(self, uc, address, size, ud):
        self.armop_calls[(address - ARMOP) // 8] += 1

    def finish(self, bit):
        """the GPU finishes: the status bit, then the interrupt"""
        self.core[R["CTL_INT_STS"]] = self.core.get(R["CTL_INT_STS"], 0) | bit
        self.irq()

    def irq(self):
        uc = self.uc
        check(self.vector is not None, "the device vector is claimed")
        entry, r12 = self.vector
        uc.reg_write(UC_ARM_REG_CPSR, 0x93)
        saved_svc_sp = uc.reg_read(UC_ARM_REG_SP)
        uc.reg_write(UC_ARM_REG_LR, 0xDEADBEE0)        # (0.34) SVC's r14, as the interrupted code had it
        uc.reg_write(UC_ARM_REG_CPSR, 0x92)            # IRQ mode, IRQs off
        uc.reg_write(UC_ARM_REG_SP, IRQ_STACK + 0xFFF4)  # not 8-aligned on purpose
        uc.reg_write(UC_ARM_REG_LR, RETURN)
        uc.reg_write(REGS[12], r12)
        uc.reg_write(REGS[0], 10)
        self.fault = None
        uc.emu_start(entry, RETURN, count=2_000_000)
        if self.fault:
            raise EmuError(self.fault)
        check(uc.reg_read(UC_ARM_REG_PC) == RETURN, "the interrupt returned")
        check(uc.reg_read(UC_ARM_REG_SP) == IRQ_STACK + 0xFFF4, "the IRQ stack is balanced")
        check(uc.reg_read(UC_ARM_REG_CPSR) & 0x1F == 0x12, "still in IRQ mode")
        uc.reg_write(UC_ARM_REG_CPSR, 0x93)
        check(uc.reg_read(UC_ARM_REG_LR) == 0xDEADBEE0, "(0.34) SVC's r14 kept through the interrupt")
        check(uc.reg_read(UC_ARM_REG_SP) == saved_svc_sp, "(0.34) SVC's stack balanced")
        uc.reg_write(UC_ARM_REG_SP, saved_svc_sp)

    def tick(self):
        """(0.48) the OS_CallEvery routines, called as the kernel's
        ticker would be: in IRQ mode here (the harder case), every
        register kept, SVC's r14 kept for the code it interrupted"""
        uc = self.uc
        for (every, entry, r12) in list(getattr(self, "tickers", [])):
            uc.reg_write(UC_ARM_REG_CPSR, 0x93)
            saved_svc_sp = uc.reg_read(UC_ARM_REG_SP)
            uc.reg_write(UC_ARM_REG_LR, 0xDEADBEE4)
            uc.reg_write(UC_ARM_REG_CPSR, 0x92)
            uc.reg_write(UC_ARM_REG_SP, IRQ_STACK + 0xFFF4)
            for i, reg in enumerate(REGS[:12]):
                uc.reg_write(reg, 0x66660000 + i)
            uc.reg_write(REGS[12], r12)
            uc.reg_write(UC_ARM_REG_LR, RETURN)
            self.fault = None
            uc.emu_start(entry, RETURN, count=2_000_000)
            if self.fault:
                raise EmuError(self.fault)
            check(uc.reg_read(UC_ARM_REG_PC) == RETURN and uc.reg_read(UC_ARM_REG_SP) == IRQ_STACK + 0xFFF4
                  and uc.reg_read(UC_ARM_REG_CPSR) & 0x1F == 0x12
                  and all(uc.reg_read(reg) == 0x66660000 + i for i, reg in enumerate(REGS[:12]))
                  and uc.reg_read(REGS[12]) == r12, "(0.48) the ticker returns as it came, every register kept")
            uc.reg_write(UC_ARM_REG_CPSR, 0x93)
            check(uc.reg_read(UC_ARM_REG_LR) == 0xDEADBEE4 and uc.reg_read(UC_ARM_REG_SP) == saved_svc_sp,
                  "(0.48) SVC's r14 and stack kept through the ticker")

    # -- the OS
    def swi(self, number):
        uc = self.uc
        r = [uc.reg_read(x) for x in REGS[:13]]
        base = number & ~X_BIT
        out = lambda i, v: uc.reg_write(REGS[i], v & 0xFFFFFFFF)
        # (0.34) a SWI in IRQ mode overwrites SVC's r14 and SPSR
        check(uc.reg_read(UC_ARM_REG_CPSR) & 0x1F != 0x12, "(0.34) no SWI &%X in IRQ mode" % base)
        if base == 0x591C5 and not self.bcm:      # (0.13) not a Pi
            return self._fail(number, 0x1E6, "SWI &591C5 not known")
        if base == 0x591C5:                       # BCMSupport_SendTempPropertyBuffer
            req = [self.word(r[0] + 4 * i) for i in range(9)]
            tag, a0, a1 = req[2], req[5], req[6]
            self.mailbox.append(tag)
            resp = list(req)
            if tag == 0x00010002:
                resp[5] = self.revision
            elif tag in (0x00030002,):
                resp[6] = 500000000 if getattr(self, "clock_set", 0) else 0
            elif tag == 0x00030004:
                resp[6] = 500000000
            elif tag == 0x00038002:
                self.clock_set = a1
                resp[6] = a1
            elif tag == 0x00030001:
                resp[6] = 0
            elif tag == 0x00030047:               # (0.42) GET_CLOCK_RATE_MEASURED
                resp[6] = 1799999000 if a0 == 3 else 0
            elif tag == 0x00030006:               # GET_TEMPERATURE
                resp[6] = 47530
            elif tag == 0x0003000A:               # GET_MAX_TEMPERATURE
                resp[6] = 85000
            elif tag == 0x00030046:               # GET_THROTTLED
                resp[5] = getattr(self, "throttled", 0)
            elif tag == 0x00030030:               # GET_DOMAIN_STATE
                resp[6] = getattr(self, "domain", 0) if a0 == 10 else 0
            elif tag == 0x00038030:               # SET_DOMAIN_STATE
                if a0 == 10:
                    self.domain = a1
                    self.domain_sets = getattr(self, "domain_sets", []) + [a1]
                resp[6] = a1
            for i, v in enumerate(resp):
                self.set_word(r[1] + 4 * i, v)
            return
        if base == 0x6B and (r[0] & 0xFF) == 2:   # (0.15) OS_MMUControl 2: ARMops
            i = (r[0] >> 8) & 0xFF
            if i not in (0, 1, 3) or not getattr(self, "armops", True):
                return self._fail(number, 0x1E6, "ARMop %d" % i)
            out(0, ARMOP + 8 * i)
            return
        if base == 0x1E and r[0] == 18:           # OS_Module lookup: nothing loaded, or MWC (0.66)
            if self.cstr(r[1]) == "MWC" and getattr(self, "mwc", False):
                return
            return self._fail(number, 0x102, "Module '%s' not found" % self.cstr(r[1]))
        if base == 0x35:                          # (0.29) OS_ReadModeVariable
            mv = getattr(self, "modevars", {9: 5, 0: 0x40, 11: 1919, 12: 1199, 3: 0xFFFFFFFF})
            if r[1] not in mv:
                return self._fail(number, 0xAA, "Bad mode variable")
            out(2, mv[r[1]])
            return
        if base == 0x3F:                          # (0.29) OS_CheckModeValid
            sel = [self.word(r[0] + 4 * i) for i in range(10)]
            self.checked_modes = getattr(self, "checked_modes", []) + [sel]
            out(0, r[0] if getattr(self, "alpha_ok", False) else 0xFFFFFFFF)
            return
        if base == 0x0D:                          # (0.27) OS_Find
            if not hasattr(self, "files"):
                self.files, self.handles, self.ftypes = {}, {}, {}
            if r[0] == 0:
                self.handles.pop(r[1], None)
                return
            name = self.cstr(r[1])
            if (r[0] & 0xC0) == 0x80:             # OpenOut: create
                self.files[name] = b""
            elif name not in self.files:
                if r[0] & 8:
                    return self._fail(number, 0xD6, "File '%s' not found" % name)
                out(0, 0)
                return
            h = 50 + len(self.handles)
            self.handles[h] = name
            out(0, h)
            return
        if base == 0x09 and r[0] == 2:            # (0.27) OS_Args 2: extent
            out(2, len(self.files[self.handles[r[1]]]))
            return
        if base == 0x0C and r[0] == 1:            # (0.27) OS_GBPB 1: write at
            name = self.handles[r[1]]
            data = self.files[name]
            check(r[4] == len(data), "the log is appended to")
            self.files[name] = data[:r[4]] + bytes(self.uc.mem_read(r[2], r[3]))
            return
        if base == 0x08 and r[0] == 18:           # (0.27) OS_File 18: set type
            self.ftypes[self.cstr(r[1])] = r[2]
            return
        if base == 0x68 and (r[0] & 0xFF) == 8:   # (0.27) OS_Memory 8: DRAM
            out(1, getattr(self, "dram_mb", 2048) * 256)   # 2 GB of 4 KB pages (or dram_mb)
            out(2, 4096)
            return
        if base == 0x68:                          # OS_Memory
            reason = r[0] & 0xFF
            if reason == 13:
                self.mem13 += 1
                out(3, {0xFEC00000: V3D_LOG, 0xFE100000: PM_LOG}[r[1]])
                return
            if reason == 12:
                pages = (r[1] + 4095) // 4096
                align = max(1, (1 << r[2]) >> 12)
                ranged = bool(r[0] & (1 << 9))
                lo = r[4] | (r[5] << 32) if ranged else 0
                hi = r[6] | (r[7] << 32) if ranged else 0xFFFFFFFF
                self.mem12.append((r[0], r[1], lo, hi))
                if ranged and lo == 0:
                    ranged = False                # (0.35) "anywhere below 4 GB", as a range
                if ranged and self.honour_range:
                    check(lo >= GB and hi >= lo, "a range from 1 GB: &%X-&%X" % (lo, hi))
                    start = (max(self.high_next, lo >> 12) + align - 1) // align * align
                    if (start + pages) > min(self.high_limit, (hi + 1) >> 12):
                        return self._fail(number, 0x1E7, "No contiguous memory in that range")
                    self.high_next = start + pages
                    out(3, start)
                    return
                start = (self.phys_next + align - 1) // align * align
                self.phys_next = start + pages
                out(3, start)
                return
            if reason == 64:                     # (0.35) page -> 64-bit PA (page = PA >> 12 here)
                check(r[0] & (1 << 8) and r[0] & (1 << 13) and r[2] == 1, "OS_Memory 64: a page number in, its PA out")
                pa = self.word(r[1]) * 4096
                self.uc.mem_write(r[1] + 12, struct.pack("<II", pa & 0xFFFFFFFF, pa >> 32))
                return
            if reason == 65:
                sm = getattr(self, "screen_map", None)   # (0.31) the screen's logical address
                if sm and sm[0] <= r[1] < sm[0] + sm[2]:
                    pa = sm[1] + (r[1] - sm[0])
                    out(0, pa & 0xFFFFFFFF)
                    out(1, pa >> 32)
                    return
                um = getattr(self, "user_mem", None)
                if um and um[0] <= r[1] < um[0] + um[1]:
                    pa = 0x500000000 + (r[1] - um[0])     # the program's memory
                    out(0, pa & 0xFFFFFFFF)
                    out(1, pa >> 32)
                    return
                for a in self.areas.values():
                    i = (r[1] - a["base"]) // 4096
                    if 0 <= i < a["pages"] and i in a["mapped"]:
                        pa = a["claimed"][a["mapped"][i]] + (r[1] & 4095)
                        out(0, pa & 0xFFFFFFFF)
                        out(1, pa >> 32)
                        return
                return self._fail(number, 0xFC, "bad address")
        if base == 0x3C:                          # (0.48) OS_CallEvery
            self.tickers = getattr(self, "tickers", []) + [(r[0] + 1, r[1], r[2])]
            return
        if base == 0x3D:                          # (0.48) OS_RemoveTickerEvent
            self.tickers = [t for t in getattr(self, "tickers", []) if (t[1], t[2]) != (r[0], r[1])]
            return
        if base == 0x54:                          # (0.26) OS_AddCallBack
            self.callbacks = getattr(self, "callbacks", []) + [(r[0], r[1])]
            self.callbacks_added = getattr(self, "callbacks_added", 0) + 1
            return
        if base == 0x33:                          # (0.52) OS_UpCall
            self.upcalls = getattr(self, "upcalls", []) + [(r[0], r[1], r[2], r[3])]
            if r[0] == 6 and getattr(self, "upcall_claim", 0):
                out(0, 0)                         # claimed (UnixLib's)
            return
        if base == 0x1B:                          # (0.52) OS_SetCallBack
            self.setcallbacks = getattr(self, "setcallbacks", 0) + 1
            return
        if base == 0x5F:                          # (0.26) OS_RemoveCallBack
            self.callbacks = [c for c in getattr(self, "callbacks", []) if c != (r[0], r[1])]
            return
        if base == 0x24:                          # (0.24) OS_SetVarVal
            if not hasattr(self, "vars"):
                self.vars = {}
            name = self.cstr(r[0])
            self.vars[name] = bytes(self.uc.mem_read(r[1], r[2])).decode("latin-1")
            self.var_log = getattr(self, "var_log", []) + [(name, self.vars[name])]
            return
        if base == 0x23:                          # OS_ReadVarVal
            name = self.cstr(r[0])
            val = getattr(self, "vars", {}).get(name)
            if val is None:
                return self._fail(number, 0x124, "System variable not found")
            self.uc.mem_write(r[1], val.encode())
            out(2, len(val))
            return
        if base == 0x08 and r[0] == 10:           # OS_File 10: save
            name = bytes(self.uc.mem_read(r[1], 64)).split(b"\r")[0].split(b"\0")[0].decode()
            self.saved = (name, r[2], r[5] - r[4])
            return
        if base == 0x66:                          # OS_DynamicArea
            return self.dynamic_area(number, r, out)
        if base == 0x2A:                          # (0.59) OS_ChangeDynamicArea: an ordinary area grows
            a = self.areas[r[0]]
            check(a["size"] + r[1] <= a["max"], "(0.59) an area grows within its maximum")
            a["size"] += r[1]
            self.da_changes = getattr(self, "da_changes", 0) + 1
            out(1, r[1])
            return
        if base == 0x42:                          # OS_ReadMonotonicTime
            self.time += 1
            out(0, self.time)
            return
        if base == 0x400F2:                       # Wimp_ReadSysInfo 5: no task (or m.task)
            out(0, getattr(self, "task", 0))
            return
        if base == 0x7A:                          # OS_Hardware
            if r[8] == 1:
                check(r[9] == 3, "OS_Hardware 1 looks up HAL_IRQClear")
                out(0, HAL_CLEAR)
                out(1, 0x5B5B5B5B)
            return
        if base == 0x4B:                          # OS_ClaimDeviceVector
            check(r[0] == 10, "device 10 (the V3D)")
            self.vector = (r[1], r[2])
            return
        if base == 0x4C:
            check(self.vector == (r[1], r[2]), "the same vector is released")
            self.vector = None
            return
        if base == 0x39:                          # (0.16) OS_SWINumberFromString
            name = self.cstr(r[1])
            self.swi_lookups.append(name)
            if name == "RISC3D_Register" and self.risc3d_swi:
                out(0, self.risc3d_swi)
                return
            return self._fail(number, 0x1E4, "SWI name not known")
        if self.risc3d_swi and base == self.risc3d_swi:   # RISC3D_Register (a stand-in RISC3D)
            if r[0] == 0:
                self.risc3d = dict(entry=r[1], r12=r[2], name=self.cstr(r[3]),
                                   flags=r[4], ioctl=r[5], drm=self.cstr(r[6]))
            else:
                check(self.risc3d and self.risc3d["entry"] == r[1], "deregisters what it registered")
                self.risc3d = None
            return
        if base in (0xD4, 0xD8):                  # OS_ConvertHex8 / Cardinal4
            s = ("%08X" % r[0]) if base == 0xD4 else str(r[0])
            uc.mem_write(r[1], s.encode() + b"\0")
            out(0, r[1])
            return
        # (0.17) the desktop's side of the 2D copies
        if base == 0x1F and r[0] == 42:           # OS_Claim GraphicsV
            check(getattr(self, "gfxv", None) is None, "GraphicsV claimed once")
            self.gfxv = (r[1], r[2])
            return
        if base == 0x20 and r[0] == 42:           # OS_Release GraphicsV
            check(getattr(self, "gfxv", None) == (r[1], r[2]), "GraphicsV released as claimed")
            self.gfxv = None
            return
        if base == 0x31:                          # OS_ReadVduVariables
            i = 0
            while True:
                v = self.word(r[0] + 4 * i)
                if v == 0xFFFFFFFF:
                    break
                self.set_word(r[1] + 4 * i, self.vdu[v])
                i += 1
            return
        if base == 0x34 and r[9] == 42:           # OS_CallAVector GraphicsV
            self.gv9 = getattr(self, "gv9", 0) + 1
            check(r[4] == 9, "only GraphicsV 9 is called")
            out(0, self.fs[0])
            out(1, self.fs[1])
            out(4, 0)
            return
        if base == 0x65 and r[0] == 4:            # OS_ScreenMode 4: read
            out(1, self.screen_flags)
            return
        return super().swi(number)

    def dynamic_area(self, number, r, out):
        reason = r[0]
        if reason == 8:                           # (0.30) clamps, as RISC OS 5.30's 128 MB
            old = getattr(self, "da_clamps", [0xFFFFFFFF, 0x8000000, 0xFFFFF000])
            new = list(old)
            for i in range(3):
                if r[1 + i]:
                    new[i] = r[1 + i]
            self.da_clamps = new
            self.clamp_calls = getattr(self, "clamp_calls", []) + [tuple(new)]
            out(1, old[0]); out(2, old[1]); out(3, old[2])
            return
        if reason == 25 and r[1] == 6:            # (0.35) PMP_GetPages on the free pool, by page
            used = getattr(self, "used_pages", set())
            self.free_asks = getattr(self, "free_asks", 0) + r[3]
            for i in range(r[3]):
                e = r[2] + 16 * i
                page = self.word(e + 4)
                if page not in used:
                    self.uc.mem_write(e, struct.pack("<I", page))       # a PMP index: in the pool
                    self.uc.mem_write(e + 12, struct.pack("<I", 1))
            return
        if reason == 2 and r[1] == 2:             # (0.17) the screen's area
            out(4, self.screen_da_flags)
            return
        if reason == 0 and not r[4] & (1 << 20):
            # an ordinary area (the hang dump): memory mapped at once
            n = 300 + len(self.areas)
            size = (r[5] + 0xFFFFF) & ~0xFFFFF
            self.uc.mem_map(self.area_next, size)
            self.areas[n] = dict(base=self.area_next, pages=0, claimed={}, mapped={},
                                 name=self.cstr(r[8]), size=r[2], flags=r[4], max=size)
            out(1, n)
            out(3, self.area_next)
            self.area_next += size
            return
        if reason == 0:
            check(r[4] & (1 << 20) and r[4] & (1 << 8), "a PMP with specific pages")
            n = 300 + len(self.areas)
            size = (r[5] + 0xFFFFF) & ~0xFFFFF
            if size > 0x10000000:
                return self._fail(number, 0x1E5, "Not enough address space")  # 1 GB won't fit here
            if getattr(self, "pmp_fail", False):
                return self._fail(number, 0x1E5, "Not enough address space")  # (0.24) none at all
            if size > getattr(self, "da_room", 1 << 40):     # (0.43) the room left
                self.da_refused = getattr(self, "da_refused", 0) + 1
                return self._fail(number, 0x1E5, "Not enough address space")
            clamp = getattr(self, "da_clamps", [0xFFFFFFFF, 0x8000000, 0xFFFFF000])[1]
            got = min(r[5], clamp)                # (0.30) the clamp, as RISC OS
            self.areas[n] = dict(base=self.area_next, pages=r[9], claimed={}, mapped={},
                                 name=self.cstr(r[8]), got=got)
            out(1, n)
            out(3, self.area_next)
            out(5, got)
            self.area_next += size
            return
        if reason == 1:
            a = self.areas.pop(r[1])
            check(not a["mapped"] and not a["claimed"], "an area is empty when removed (%s)" % a["name"])
            return
        a = self.areas[r[1]]
        self.pmp_calls = getattr(self, "pmp_calls", 0) + 1   # (0.26) each tells the Wimp memory moved
        for i in range(r[3]):
            e = r[2] + 12 * i
            idx, page, flags = self.word(e), self.word(e + 4), self.word(e + 8)
            if reason == 21 and i == 0:              # (0.41) each call's length
                self.claim_calls = getattr(self, "claim_calls", []) + [r[3]]
            if reason == 21:
                if page == 0xFFFFFFFF:
                    check(idx not in a["mapped"].values(), "a mapped page isn't released")
                    a["claimed"].pop(idx, None)
                    a.setdefault("any_idx", set()).discard(idx)     # (0.40)
                    a["releases"] = a.get("releases", 0) + 1     # (0.26)
                else:
                    check(flags & (1 << 15), "pages are locked")
                    if page == 0xFFFFFFFE and getattr(self, "kernel_high", False):
                        # (0.40) the kernel picks: above 1 GB (as on the Pi)
                        pa = 0x180000000 + ((idx * 7919) % 50000) * 4096
                        a.setdefault("any_idx", set()).add(idx)
                    elif page == 0xFFFFFFFE:    # the kernel picks: low memory
                        pa = 0x08000000 + ((idx * 7919) % 50000) * 4096
                        a["any"] = a.get("any", 0) + 1
                        a.setdefault("any_idx", set()).add(idx)
                    else:
                        pa = page * 4096
                    a["claimed"][idx] = pa
                    a["claims"] = a.get("claims", 0) + 1     # (0.25)
            elif reason == 22:
                addr = a["base"] + idx * 4096
                if page == 0xFFFFFFFF:
                    if idx in a["mapped"]:
                        del a["mapped"][idx]
                        self.uc.mem_unmap(addr, 4096)
                else:
                    check(page in a["claimed"], "a mapped page was claimed")
                    a.setdefault("flags", {})[idx] = flags
                    a["mapped"][idx] = page
                    self.uc.mem_map(addr, 4096)
                    self.uc.mem_write(addr, b"\xAA" * 4096)
            else:
                return self._fail(number, 0x1E6, "OS_DynamicArea %d" % reason)


def initialise(mod, tail, early=True):
    """RISC OS passes the command tail in r10 (emu.py's initialise is for
    CMunge modules, which take it from r0). (0.35) Early unless asked
    not: the tests before 0.35 look at the GPU's memory and interrupt
    straight after loading; test_035_first_use tests the default. An
    empty tail stays empty (V3DRender$Options)."""
    m = mod.m
    if early and tail:
        tail += " Early"
    t = SCRATCH + 0x1000
    m.uc.mem_write(t, tail.encode() + b"\0")
    keep = {7: 0x7007, 8: 0x8008, 9: 0x9009, 11: 0xB00B}
    out, v, _ = m.call(mod.base + mod.init, {10: t, 12: m.pw, **keep})
    for i, val in keep.items():
        check(out[i] == val, "initialisation keeps r%d" % i)
    return m.cstr(out[0] + 4) if v else None


def test_066_mwc(m, mod):
    """(0.66) Big buffers by address while MWC is loaded (its cores' L1s),
    whole again when it goes; *V3DRender cache overrides. create: a 1 MB
    cached BO's zeroes are cleaned at once."""
    def service(n):
        m.uc.mem_write(SCRATCH + 0x1800, b"MWC\0")
        m.call(mod.base + mod.service, {1: n, 2: SCRATCH + 0x1800, 12: m.pw})

    def whole():
        n = m.armop_calls[1]
        f = mod.swi(1, {0: 0})[0][0]
        A = SCRATCH + 0x1900
        m.uc.mem_write(A, struct.pack("<4I", 1 << 20, 0x80000000, 0, 0))
        o, e = mod.swi(3, {0: f, 1: R["IOCTL_CREATE_BO"], 2: A})
        check(e is None and o[0] == 0, "(0.66) a 1 MB cached BO")
        mod.swi(2, {0: f})
        return m.armop_calls[1] - n
    check(whole() == 1, "(0.66) no MWC: the whole cache")
    m.mwc = True
    service(0xDA)
    check(whole() == 0, "(0.66) MWC loaded: by address")
    check(mod.command("V3DRender", "cache whole", 2) is None and whole() == 1, "(0.66) *V3DRender cache whole")
    check(mod.command("V3DRender", "cache address", 2) is None and whole() == 0, "(0.66) *V3DRender cache address")
    check(mod.command("V3DRender", "cache auto", 2) is None and whole() == 0, "(0.66) *V3DRender cache auto")
    check(mod.command("V3DRender", "cache maybe", 2) is not None, "(0.66) *V3DRender cache maybe: an error")
    m.output = ""
    mod.command("V3DRender")
    check("by address, for every core (MWC is loaded)" in m.output, "(0.66) the status says so")
    m.mwc = False
    service(0xDB)
    check(whole() == 1, "(0.66) MWC gone (Service_ModulePostFinal): whole again")


def main():
    data = open(sys.argv[1], "rb").read()
    m = Pi4()
    mod = Module(m, data, 0x20010000)
    check(mod.title == "V3DRender", "title")

    err = initialise(mod, "NoWFI")
    check(err is None, "initialises: %s" % err)
    if err:
        return
    check(m.grafx & (1 << 6), "the V3D is out of reset")
    check(m.asb[0x11008] == 0 and m.asb[0x1100C] == 0, "both ASB gates open")
    check(0x00038002 in m.mailbox, "the clock was set (it read 0)")
    pt = [a for a in m.areas.values() if a["name"] == "V3DRender page table"][0]
    bo_area = [a for a in m.areas.values() if a["name"] == "V3DRender buffers"][0]
    check(len(pt["mapped"]) == 1025, "the page table is mapped")
    pt_pa = pt["claimed"][0]
    check(m.hub.get(R["MMU_PT_PA_BASE"]) == pt_pa >> 12, "the MMU points at it")
    check(m.hub.get(R["MMU_CTL"], 0) & 1, "the MMU is on")
    check(m.core.get(R["CTL_INT_MSK_CLR"]) not in (None, 0), "interrupts unmasked")
    print("  areas: buffers %d pages at &%08X, page table at physical &%X"
          % (bo_area["pages"], bo_area["base"], pt_pa))
    check(bo_area["pages"] == 16384, "the buffer area's first piece is 64 MB (0.55; 128 MB in 0.39-0.54)")
    check(pt_pa >= GB and all(pt["claimed"][i] == pt_pa + i * 4096 for i in range(1024)),
          "the page table is above 1 GB and contiguous (0.12)")
    check(m.mem12 and m.mem12[0][0] == 12 | 1 << 9 and m.mem12[0][2] == GB,
          "asked OS_Memory 12 for memory from 1 GB: %s" % m.mem12[:1])

    out, e = mod.swi(0)
    check(e is None and out[1] == 42 and out[2] == 0x000E1124, "V3DRender_Info")
    check(out[0] == 66 and out[8] != 0, "version 0.66, statistics in r8")
    check(out[4] == 1 << 30, "(0.39) Info r4: up to 1 GB by default")
    check(struct.unpack("<I", data[0x1C:0x20])[0] == 0x5AFC0, "(0.16) the allocated SWI chunk, &5AFC0")
    stats_addr = out[8]

    # RISC3D: registered as a DRM device; its calls open, describe, close
    d = m.risc3d
    check(d is not None and d["flags"] == 2041 and d["ioctl"] == 0x5AFC3 and d["drm"] == "v3d"
          and "RISC3D_Register" in m.swi_lookups,
          "registered with RISC3D as a DRM device (%s)" % d)
    if d:
        o, v, _ = m.call(d["entry"], {0: 0, 12: d["r12"]})
        check(not v and o[0] >= 1 and o[1] == 0 and o[2] == 0, "RISC3D open -> a file")
        rf = o[0]
        o, v, _ = m.call(d["entry"], {0: 3, 12: d["r12"]})
        check(not v and o[0] == 0, "RISC3D describe -> 0, on a GPU")
        # (0.20) reason 4: the hardware, label TAB value LF, for RISC3DSetup
        B = SCRATCH + 0xB000
        o, v, _ = m.call(d["entry"], {0: 4, 1: B, 2: 0, 12: d["r12"]})
        need = o[2]
        check(not v and 100 < need < 600, "reason 4 with no buffer gives the size (%d)" % need)
        o, v, _ = m.call(d["entry"], {0: 4, 1: B, 2: need, 12: d["r12"]})
        txt = bytes(m.uc.mem_read(B, need))
        check(not v and o[2] == need and txt[-1] == 0, "reason 4 fills it, ended by 0")
        lines = txt[:-1].decode().split("\n")
        check(lines[-1] == "" and all("\t" in l for l in lines[:-1]) and len(lines) - 1 <= 8
              and lines[0] == "GPU\tV3D 4.2, revision 14 (the Pi 4's VideoCore VI)"
              and lines[1].startswith("Clock\t") and lines[2].startswith("GPU memory\t")
              and "Largest image\t4096 x 4096" in txt.decode(),
              "reason 4's lines: %s" % lines)
        print("  reason 4:\n    " + "\n    ".join(lines[:-1]))
        m.uc.mem_write(B, b"\xAA" * 64)
        o, v, _ = m.call(d["entry"], {0: 4, 1: B, 2: 20, 12: d["r12"]})
        cut = bytes(m.uc.mem_read(B, 21))
        check(not v and o[2] == need and cut[19] == 0 and cut[20] == 0xAA and cut[:19] == txt[:19],
              "reason 4 into 20 bytes: 19 and a 0, nothing past it")
        # (0.29) Z-layer complex overlays, in all three states
        def hw():
            o, v, _ = m.call(d["entry"], {0: 4, 1: B, 2: 600, 12: d["r12"]})
            return bytes(m.uc.mem_read(B, o[2])).split(b"\0")[0].decode()
        t1 = hw()
        check("Z-layer complex overlays\toff: needs framebuffer_ignore_alpha=0" in t1,
              "(0.29) no alpha modes offered: needs the config.txt line")
        sel = m.checked_modes[-1]
        check(sel[:4] == [1, 1920, 1200, 5] and sel[5:7] == [0, 0x8040] and sel[9] == 0xFFFFFFFF,
              "(0.29) asks for this mode's alpha form (%s)" % sel)
        m.alpha_ok = True
        check("Z-layer complex overlays\toff: available" in hw(), "(0.29) alpha mode available")
        m.modevars = {9: 5, 0: 0x8040, 11: 1919, 12: 1199, 3: 0xFFFFFFFF}
        check("Z-layer complex overlays\ton: video overlays behind the desktop" in hw(), "(0.29) on in an alpha mode")
        m.modevars = {9: 4, 0: 0x4040, 11: 1919, 12: 1199, 3: 65535}
        check("Z-layer complex overlays\toff: needs a 16 million colour desktop" in hw(), "(0.29) 16bpp: needs 16M colours")
        del m.modevars
        m.alpha_ok = False
        # (0.28) reason 5: desktop 2D, the same as *V3DRender 2D
        o, v, _ = m.call(d["entry"], {0: 5, 1: 0xFFFFFFFF, 12: d["r12"]})
        check(not v and o[0] == 0, "(0.28) reason 5 reads: off")
        o, v, _ = m.call(d["entry"], {0: 5, 1: 1, 12: d["r12"]})
        claimed = getattr(m, "gfxv", None) is not None
        o2, v2, _ = m.call(d["entry"], {0: 5, 1: 0xFFFFFFFF, 12: d["r12"]})
        m.output = ""
        mod.command("V3DRender")
        check(not v and o[0] == 1 and not v2 and o2[0] == 1
              and "Desktop copies (2D):   on" in m.output and "not waited" not in m.output.split("Desktop copies")[1].split("\n")[0],
              "(0.28) reason 5 on: GraphicsV claimed, *V3DRender agrees")
        o, v, _ = m.call(d["entry"], {0: 5, 1: 2, 12: d["r12"]})
        m.output = ""
        mod.command("V3DRender")
        check(not v and o[0] == 2 and "not waited for" in m.output, "(0.28) reason 5 async")
        err = mod.command("V3DRender", "2D off", 3)
        o, v, _ = m.call(d["entry"], {0: 5, 1: 0xFFFFFFFF, 12: d["r12"]})
        check(err is None and not v and o[0] == 0, "(0.28) *V3DRender 2D off: reason 5 reads off")
        o, v, _ = m.call(d["entry"], {0: 5, 1: 7, 12: d["r12"]})
        o2, v2, _ = m.call(d["entry"], {0: 5, 1: 0xFFFFFFFF, 12: d["r12"]})
        check(v and not v2 and o2[0] == 0, "(0.28) reason 5 with an unknown state: an error, nothing changed")
        # (0.44) reason 6: statistics for !GPUTop (r3d_stats.h)
        o, v, _ = m.call(d["entry"], {0: 6, 1: B, 2: 0, 12: d["r12"]})
        need = o[2]
        check(not v and need == 288 + 56, "(0.44) reason 6 with no room gives the size: the block and one client (%d)" % need)
        m.uc.mem_write(B, b"\0" * need)
        o, v, _ = m.call(d["entry"], {0: 6, 1: B, 2: need, 12: d["r12"]})
        blk = bytes(m.uc.mem_read(B, need))
        (ver, size, flags, neng, now, used, limit, clk, clkmax, temp, arm, resets, timeouts,
         presents, d2) = struct.unpack_from("<4IQQQ2Ii3I2I", blk, 0)
        engines = [struct.unpack_from("<12sIQ", blk, 88 + 24 * i) for i in range(8)]
        ncl = struct.unpack_from("<I", blk, 280)[0]
        cl = struct.unpack_from("<I28sIIQQ", blk, 288)
        check(not v and o[2] == need and ver == 1 and size == need and flags == 0xFF and neng == 5,
              "(0.44) reason 6: version 1, all of it, flags &FF, 5 engines (%d %d %x %d)" % (ver, size, flags, neng))
        check([e[0].rstrip(b"\0") for e in engines[:5]] == [b"bin", b"render", b"TFU", b"compute", b"cache"]
              and engines[5][0] == b"\0" * 12, "(0.44) the engines' names: %s" % [e[0] for e in engines[:6]])
        check(now > 0 and limit == 1 << 30 and used > 0 and clk == 500 and clkmax == 500 and temp == 47530
              and arm == 1799 and resets == 0 and timeouts == 0,
              "(0.44) memory, clocks, temperature, resets: %s" % ((now, used, limit, clk, clkmax, temp, arm, resets, timeouts),))
        check(ncl == 1 and cl[0] == m.task_handle if hasattr(m, "task_handle") else ncl == 1,
              "(0.44) one client: the file RISC3D opened (%s)" % (cl,))
        o, v, _ = m.call(d["entry"], {0: 6, 1: B, 2: 288, 12: d["r12"]})
        check(not v and o[2] == need and struct.unpack_from("<I", bytes(m.uc.mem_read(B, 288)), 280)[0] == 0
              and struct.unpack_from("<I", bytes(m.uc.mem_read(B, 8)), 4)[0] == 288,
              "(0.44) reason 6 without room for the client: the block, nclients 0, size 288")
        # (0.51) reason 8: settings, as RISC3D 0.14 asked: named, -1 = the default
        def drv(reason, regs):
            regs = dict(regs)
            regs.update({0: reason, 12: d["r12"]})
            o, v, _ = m.call(d["entry"], regs)
            return o, v
        o, e = drv(8, {1: 0, 2: 0})
        check(not e and m.cstr(o[0]) == "keep" and m.cstr(o[1]) == "Memory kept for programs"
              and m.cstr(o[2]) == "MB" and o[3] == 0 and o[4] >= 256 and o[5] == 0xFFFFFFFF and o[6] == 32,
              "(0.51) reason 8 describes keep: not set, 32 in use (%s %s)" % (m.cstr(o[0]), o[3:7]))
        o, e = drv(8, {1: 0, 2: 1})
        check(not e and m.cstr(o[0]) == "ahead" and o[5] == 0xFFFFFFFF and o[6] == 32,
              "(0.51) and ahead (%s %s)" % (m.cstr(o[0]), o[5:7]))
        o, e = drv(8, {1: 0, 2: 2})
        check(not e and m.cstr(o[0]) == "sleep" and m.cstr(o[2]) == "" and o[3] == 0 and o[4] == 1
              and o[5] == 0xFFFFFFFF and o[6] == 0,
              "(0.53) and sleep: a tick box (unit \"\", 0 to 1), not set, off (%s %s)" % (m.cstr(o[0]), o[3:7]))
        o, e = drv(8, {1: 0, 2: 3})
        check(not e and o[0] == 0, "(0.51) past the last: r0 = 0")
        K = SCRATCH + 0x7000
        m.uc.mem_write(K, b"keep\0")
        o, e = drv(8, {1: 1, 2: K, 3: 64})
        check(not e and o[0] == 64, "(0.51) set keep 64: in use 64 (%s)" % o[0])
        m.output = ""
        mod.command("V3DRender")
        check("(up to 65536, kept between programs too)" in m.output, "(0.51) *V3DRender shows it")
        o, e = drv(8, {1: 0, 2: 0})
        check(o[5] == 64 and o[6] == 64, "(0.51) described as set: %s" % (o[5:7],))
        o, e = drv(8, {1: 1, 2: K, 3: 0xFFFFFFFF})
        check(not e and o[0] == 32, "(0.51) -1: the default again (%s)" % o[0])
        m.uc.mem_write(K, b"ahead\0")
        o, e = drv(8, {1: 1, 2: K, 3: 0})
        check(not e and o[0] == 0, "(0.51) ahead 0: none")
        mod.command("V3DRender", "pool 32 reserve 32", 4)
        o, e = drv(8, {1: 0, 2: 1})
        check(o[5] == 32 and o[6] == 32, "(0.51) *V3DRender pool and reason 8 are the same settings")
        mod.command("V3DRender", "pool 40", 2)
        o, e = drv(8, {1: 0, 2: 1})
        check(o[5] == 32, "(0.51) pool <MB> alone leaves ahead as it was")
        m.uc.mem_write(K, b"speed\0")
        o, e = drv(8, {1: 1, 2: K, 3: 1})
        check(bool(e), "(0.51) an unknown key: an error")
        m.uc.mem_write(K, b"keep\0")
        o, e = drv(8, {1: 1, 2: K, 3: 1 << 20})
        check(bool(e), "(0.51) out of range: an error")
        o, e = drv(8, {1: 2})
        check(bool(e), "(0.51) reason 8, r1 = 2: an error")
        m.uc.mem_write(K, b"sleep\0")
        o, e = drv(8, {1: 1, 2: K, 3: 1})
        m.output = ""
        mod.command("V3DRender")
        check(not e and o[0] == 1 and "Sleeping waits:        on" in m.output,
              "(0.53) set sleep 1: on, as *V3DRender sleep on")
        o, e = drv(8, {1: 1, 2: K, 3: 2})
        check(bool(e), "(0.53) sleep 2: out of range")
        mod.command("V3DRender", "sleep off", 2)
        o, e = drv(8, {1: 0, 2: 2})
        check(o[5] == 0 and o[6] == 0, "(0.53) *V3DRender sleep off and reason 8 are the same setting")
        o, e = drv(8, {1: 1, 2: K, 3: 0xFFFFFFFF})
        check(not e and o[0] == 0, "(0.53) -1: the default (off)")
        mod.command("V3DRender", "pool 32 reserve 32", 4)
        # (0.45) reason 7: the performance counters (selected by a Wimp task)
        m.task = 0x4A5B0001
        o, v, _ = m.call(d["entry"], {0: 7, 1: 0, 2: 0, 12: d["r12"]})
        check(not v and m.cstr(o[0]) == "FEP-valid-primitives-no-rendered-pixels"
              and m.cstr(o[1]).startswith("[FEP] Valid primitives that result in no rendered"),
              "(0.45) reason 7 lists event 0: %s / %s" % (m.cstr(o[0]), m.cstr(o[1])[:30]))
        o, v, _ = m.call(d["entry"], {0: 7, 1: 0, 2: 32, 12: d["r12"]})
        check(not v and m.cstr(o[0]) == "cycle-count", "(0.45) event 32 is the cycle counter")
        o, v, _ = m.call(d["entry"], {0: 7, 1: 0, 2: 86, 12: d["r12"]})
        check(not v and m.cstr(o[0]) == "compute-active-cycles", "(0.45) event 86, the last")
        o, v, _ = m.call(d["entry"], {0: 7, 1: 0, 2: 87, 12: d["r12"]})
        check(v, "(0.45) event 87: an error, so a caller can count them")
        EV = SCRATCH + 0xC000
        m.uc.mem_write(EV, struct.pack("<3I", 32, 15, 17))
        o, v, _ = m.call(d["entry"], {0: 7, 1: 1, 2: EV, 3: 33, 12: d["r12"]})
        check(v, "(0.45) 33 events refused")
        m.uc.mem_write(EV + 12, struct.pack("<I", 87))
        o, v, _ = m.call(d["entry"], {0: 7, 1: 1, 2: EV, 3: 4, 12: d["r12"]})
        check(v and m.core.get(0x650, 0) == 0, "(0.45) an unknown event refused, nothing counting")
        o, v, _ = m.call(d["entry"], {0: 7, 1: 1, 2: EV, 3: 3, 12: d["r12"]})
        check(not v and m.core.get(0x660) == (32 | 15 << 8 | 17 << 16) and m.core.get(0x650) == 7,
              "(0.45) select 3: sources and enables set (%x %x)" % (m.core.get(0x660, 0), m.core.get(0x650, 0)))
        m.core[0x680], m.core[0x684], m.core[0x688] = 5000, 77, 3
        RB = SCRATCH + 0xD000
        o, v, _ = m.call(d["entry"], {0: 7, 1: 2, 2: RB, 3: 400, 12: d["r12"]})
        blk = bytes(m.uc.mem_read(RB, 400))
        cnt = struct.unpack_from("<I", blk, 0)[0]
        evs = struct.unpack_from("<3I", blk, 4)
        now = struct.unpack_from("<Q", blk, 136)[0]
        vals = struct.unpack_from("<3Q", blk, 144)
        check(not v and o[3] == 400 and cnt == 3 and evs == (32, 15, 17) and now > 0 and vals == (5000, 77, 3),
              "(0.45) read: count, events, now, totals (%d %s %s)" % (cnt, evs, vals))
        m.core[0x680] = 6000
        o, v, _ = m.call(d["entry"], {0: 7, 1: 2, 2: RB, 3: 400, 12: d["r12"]})
        check(struct.unpack_from("<Q", bytes(m.uc.mem_read(RB, 152)), 144)[0] == 6000, "(0.45) and again: 6000")
        m.output = ""
        mod.command("V3DRender")
        check("Performance counters:  3 events counted, for " in m.output, "(0.45) *V3DRender shows it:\n" + "\n".join(l for l in m.output.split("\n") if "erformance" in l or "counted" in l))
        m.output = ""
        mod.command("V3DRender", "counters", 1)
        check("GPU performance counters, for " in m.output and "  32 cycle-count: 6000" in m.output
              and "  15 QPU-total-active-clk-cycles-fragment-shading: 77" in m.output,
              "(0.45) *V3DRender counters: the totals by name:\n%s" % m.output)
        owner = struct.unpack_from("<I", blk, 132)[0]
        m.call(mod.base + mod.service, {0: 1, 1: 0x53, 2: owner, 12: m.pw})   # starting a program: not ended
        check(m.core.get(0x650) == 7, "(0.45) WimpCloseDown with r0 != 0: still counting")
        m.call(mod.base + mod.service, {0: 0, 1: 0x53, 2: owner, 12: m.pw})
        check(owner == 0x4A5B0001 and m.core.get(0x650) == 0, "(0.45) the selecting task's closedown stops it")
        m.task = 0
        o, v, _ = m.call(d["entry"], {0: 7, 1: 2, 2: RB, 3: 400, 12: d["r12"]})
        check(struct.unpack_from("<I", bytes(m.uc.mem_read(RB, 4)), 0)[0] == 0, "(0.45) then the read has no events")
        # the command: selects with no owner, so no task's closedown stops it
        check(mod.command("V3DRender", "counters 32 86", 3) is None and m.core.get(0x650) == 3
              and m.core.get(0x660) == 32 | 86 << 8, "(0.45) *V3DRender counters 32 86")
        m.call(mod.base + mod.service, {0: 0, 1: 0x53, 2: owner, 12: m.pw})
        m.call(mod.base + mod.service, {0: 0, 1: 0x53, 2: 0, 12: m.pw})
        check(m.core.get(0x650) == 3, "(0.45) a command's counting goes on past any task's closedown")
        m.output = ""
        mod.command("V3DRender")
        check("2 events counted, from *V3DRender counters" in m.output, "(0.45) and says it's the command's")
        check(mod.command("V3DRender", "counters 87", 3) is not None, "(0.45) *V3DRender counters 87: refused")
        # (0.46) 0.45's table allowed 7 words, so 6 events at most (0 A.D. found it)
        twelve = "counters 32 13 15 17 34 2 3 5 6 24 25 54"
        check(mod.command("V3DRender", twelve, 13) is None and m.core.get(0x650) == 0xFFF,
              "(0.46) *V3DRender counters with 12 events")
        all32 = "counters " + " ".join(str(e) for e in range(32))
        check(mod.command("V3DRender", all32, 33) is None and m.core.get(0x650) == 0xFFFFFFFF,
              "(0.46) and with 32")
        check(mod.command("V3DRender", all32 + " 40", 34) is not None, "(0.46) 33 refused")
        mod.command("V3DRender", "counters off", 3)
        m.output = ""
        mod.command("V3DRender", "counters", 1)
        check(m.core.get(0x650) == 0 and "No GPU performance counters are selected" in m.output,
              "(0.45) *V3DRender counters off stops it")
        o, v, _ = m.call(d["entry"], {0: 2, 1: rf, 12: d["r12"]})
        check(v, "RISC3D sync refused (no command stream)")
        o, v, _ = m.call(d["entry"], {0: 1, 1: rf, 12: d["r12"]})
        check(not v, "RISC3D close")
    out, e = mod.swi(1, {0: 0})
    check(e is None and out[0] == 1, "V3DRender_Open -> file 1")
    f = out[0]
    out, e = mod.swi(2, {0: 9})
    check(e is not None and "Not a V3DRender file" in e, "a bad file is refused")

    A = SCRATCH + 0x8000

    def ioctl(req, payload):
        m.uc.mem_write(A, payload)
        out, e = mod.swi(3, {0: f, 1: req, 2: A})
        check(e is None, "ioctl raised no error: %s" % e)
        res = out[0] - (1 << 32) if out[0] & 0x80000000 else out[0]
        return res, bytes(m.uc.mem_read(A, len(payload)))

    ret, b = ioctl(R["IOCTL_GET_PARAM"], struct.pack("<IIQ", R["PARAM_HUB_IDENT1"], 0, 0))
    check(ret == 0 and struct.unpack("<IIQ", b)[2] == 0x000E1124, "GET_PARAM through the SWI")

    ret, b = ioctl(R["IOCTL_CREATE_BO"], struct.pack("<IIII", 20000, 0, 0, 0))
    _, _, handle, offset = struct.unpack("<IIII", b)
    check(ret == 0 and handle == 1 and offset and offset % 4096 == 0, "CREATE_BO")
    ret, b = ioctl(R["IOCTL_MMAP_BO"], struct.pack("<IIQ", handle, 0, 0))
    addr = struct.unpack("<IIQ", b)[2]
    check(ret == 0 and addr == bo_area["base"] + offset, "MMAP_BO gives the BO's address")
    check(bytes(m.uc.mem_read(addr, 16)) == b"\0" * 16, "a new BO is zeroed")
    # the PTE for its first page, read from the page table's memory
    pte = m.word(pt["base"] + (offset >> 12) * 4)
    pa = bo_area["claimed"][bo_area["mapped"][offset >> 12]]
    check(pte & (1 << 28) and (pte & 0xFFFFFF) == pa >> 12, "its PTE (&%08X)" % pte)
    pas = [bo_area["claimed"][bo_area["mapped"][(offset >> 12) + i]] for i in range(5)]
    check(all(x >= GB for x in pas) and pas == [pas[0] + 4096 * i for i in range(5)],
          "a small BO's pages are above 1 GB, in a run (0.12)")
    check(not bo_area.get("any_idx"), "none was left to the kernel (0.40: its low pages given back)")
    mod.command("V3DRender", "claim small on", 3)   # (0.41: off by default)
    m.kernel_high = True                            # (0.40) the kernel's pages above 1 GB
    mod.command("V3DRender", "pool 0", 2)           # (0.48: kept pages from before would serve it)
    mod.command("V3DRender", "pool 16", 2)
    ret, b = ioctl(R["IOCTL_CREATE_BO"], struct.pack("<IIII", 8192, 0, 0, 0))
    qh, qoff = struct.unpack("<IIII", b)[2], struct.unpack("<IIII", b)[3]
    qpas = [bo_area["claimed"][bo_area["mapped"][(qoff >> 12) + i]] for i in range(2)]
    check(ret == 0 and len(bo_area.get("any_idx", ())) == 2 and all(x >= GB for x in qpas),
          "(0.40) a small BO takes the kernel's pages when they're above 1 GB")
    check(bytes(m.uc.mem_read(bo_area["base"] + qoff, 16)) == b"\0" * 16, "(0.40) and it's zeroed")
    ret, _ = ioctl(R["IOCTL_GEM_CLOSE"], struct.pack("<II", qh, 0))
    m.kernel_high = False

    ret, b = ioctl(R["IOCTL_SYNCOBJ_CREATE"], struct.pack("<II", 0, 0))
    sync = struct.unpack("<II", b)[0]
    check(ret == 0 and sync == 1, "SYNCOBJ_CREATE")
    hlist = SCRATCH + 0x9000
    m.uc.mem_write(hlist, struct.pack("<I", handle))
    cl = struct.pack("<9I4xQ4IQ", 0x1000, 0x1040, 0x2000, 0x2040, 0, 0, sync,
                     0x3000, 0x8000, hlist, 1, 0, 0, 0, 0)
    check(len(cl) == R["SIZEOF_SUBMIT_CL"], "submit_cl layout")
    ret, _ = ioctl(R["IOCTL_SUBMIT_CL"], cl)
    check(ret == 0, "SUBMIT_CL")
    check(m.started == [("bin", 0x1000, 0x1040)], "the bin job started: %s" % m.started)

    def wait(timeout_ns):
        m.uc.mem_write(SCRATCH + 0x9100, struct.pack("<I", sync))
        return ioctl(R["IOCTL_SYNCOBJ_WAIT"],
                     struct.pack("<QqIIII", SCRATCH + 0x9100, timeout_ns, 1, 1, 0, 0))[0]

    check(wait(0) == -62, "not done yet (ETIME)")
    m.finish(R["INT_FLDONE"])
    check(m.hal_clears == 1, "HAL_IRQClear called from the interrupt")
    check(m.started[-1] == ("render", 0x2000, 0x2040), "the render job started from the interrupt")
    m.finish(R["INT_FRDONE"])
    check(m.hal_clears == 2, "and again")
    check(wait(0) == 0, "done")
    check(not getattr(m, "upcalls", None), "(0.52) sleep off (the default): no UpCall")

    # (0.52) *V3DRender sleep on: UnixLib takes the UpCall, the wait ends
    # with EINTR; the job finishing sets the poll word and asks for a callback
    mod.command("V3DRender", "sleep on", 2)
    ret, _ = ioctl(R["IOCTL_SUBMIT_CL"], cl)
    m.upcall_claim = 1
    check(wait(1 << 40) == -4, "(0.52) a sleeping wait UnixLib takes ends with EINTR")
    ups = getattr(m, "upcalls", [])
    check(len(ups) == 1 and ups[0][0] == 6 and ups[0][1] % 4 == 0 and m.word(ups[0][1]) == 0,
          "(0.52) OS_UpCall 6 with a word-aligned poll word, 0 (%s)" % ups)
    check(ups[0][2] == 0x52443356 and ups[0][3] == 1,
          "(0.56) marked as V3DRender's (r2 \"V3DR\"), r3 1: a claim ends the request (%s)" % (ups,))
    sc = getattr(m, "setcallbacks", 0)
    m.finish(R["INT_FLDONE"])
    check(m.word(ups[0][1]) == 1 and getattr(m, "setcallbacks", 0) == sc + 1,
          "(0.52) a job finishing sets the word and asks for a callback (from the interrupt)")
    m.finish(R["INT_FRDONE"])
    check(wait(1 << 40) == 0 and len(m.upcalls) == 1, "(0.52) asked again: done")
    ret, _ = ioctl(R["IOCTL_SUBMIT_CL"], cl)
    m.upcall_claim = 0
    m.finish(R["INT_FLDONE"])
    m.finish(R["INT_FRDONE"])
    check(wait(1 << 40) == 0, "(0.52) nobody takes it: the usual wait")
    m.output = ""
    mod.command("V3DRender", "", 0)
    check("Sleeping waits:        on; " in m.output and " asked, 1 taken" in m.output,
          "(0.52) *V3DRender shows the sleeping waits")

    m.output = ""
    mod.command("V3DRender", "requests", 1)
    o = m.output.replace("\r", "")
    check("SYNCOBJ_WAIT  " in o and "SUBMIT_CL     " in o and "GPU waits that made OS_UpCall 6: " in o
          and "GPU busy (any engine): " in o and "; bin " in o and "ended with EINTR: 0" in o
          and "Published fences: 0 files;" in o,
          "(0.56) *V3DRender requests lists them by kind (%r)" % o[:300])
    mod.command("V3DRender", "requests zero", 2)
    m.output = ""
    mod.command("V3DRender", "requests", 1)
    check("SYNCOBJ_WAIT  " not in m.output, "(0.56) *V3DRender requests zero")
    mod.command("V3DRender", "sleep off", 2)
    m.upcalls = []
    ret, _ = ioctl(R["IOCTL_WAIT_BO"], struct.pack("<IIQ", handle, 0, 0))
    check(ret == 0, "WAIT_BO")
    ret, _ = ioctl(R["IOCTL_GEM_CLOSE"], struct.pack("<II", handle, 0))
    check(ret == 0 and (offset >> 12) in bo_area["mapped"] and m.word(pt["base"] + (offset >> 12) * 4) == 0,
          "(0.25) GEM_CLOSE keeps the pages for the next BO, but not in the GPU's MMU")
    m.uc.mem_write(addr, b"\x55" * 16)
    claims0 = bo_area.get("claims", 0)
    ret, b = ioctl(R["IOCTL_CREATE_BO"], struct.pack("<IIII", 20000, 0, 0, 0))
    _, _, handle, off2 = struct.unpack("<IIII", b)
    check(ret == 0 and off2 == offset and bo_area.get("claims", 0) == claims0
          and bytes(m.uc.mem_read(addr, 16)) == b"\0" * 16,
          "(0.25) the next BO of its size gets those pages, zeroed, with no claim")
    ret, _ = ioctl(R["IOCTL_GEM_CLOSE"], struct.pack("<II", handle, 0))
    check(m.core.get(R["CTL_INT_STS"], 0) == 0, "the interrupts were acknowledged")

    check(all(fl & (1 << 5) for fl in bo_area.get("flags", {}).values()),
          "ordinary BOs are mapped not cacheable")

    # (0.11) a cached BO, and the program's memory imported, through a job
    ret, b = ioctl(R["IOCTL_CREATE_BO"], struct.pack("<IIII", 8192, 0x80000000, 0, 0))
    ch, coff = struct.unpack("<IIII", b)[2], struct.unpack("<IIII", b)[3]
    check(ret == 0 and not bo_area["flags"][coff >> 12] & (1 << 5)
          and bo_area["flags"][coff >> 12] & (1 << 15), "a cached BO: mapped cacheable, locked")
    ret, _ = ioctl(R["IOCTL_CREATE_BO"], struct.pack("<IIII", 4096, 1, 0, 0))
    check(ret == -22, "an unknown CREATE_BO flag is refused")
    UMEM = 0x48000000
    m.uc.mem_map(UMEM, 0x10000)
    m.user_mem = (UMEM, 0x10000)
    ret, b = ioctl(R["IOCTL_IMPORT_MEMORY"], struct.pack("<QIIII", UMEM + 0x1000, 0x3000, 0, 0, 0))
    ih, ioff = struct.unpack("<QIIII", b)[2], struct.unpack("<QIIII", b)[3]
    check(ret == 0 and ih and ioff, "IMPORT_MEMORY: handle %d at GPU &%X" % (ih, ioff))
    pte = m.word(pt["base"] + (ioff >> 12) * 4)
    check((pte & 0xFFFFFF) == (0x500001000 >> 12) & 0xFFFFFF and pte & (1 << 28),
          "the GPU's MMU points at the program's memory: &%08X" % pte)
    ret, b = ioctl(R["IOCTL_MMAP_BO"], struct.pack("<IIQ", ih, 0, 0))
    check(ret == 0 and struct.unpack("<IIQ", b)[2] == UMEM + 0x1000, "MMAP_BO gives its own address")
    check((ioff >> 12) not in bo_area["mapped"], "and no buffer-area page was taken for it")
    # (0.40) the two promises are taken (and cleaned once, now); others refused
    ret2, b2 = ioctl(R["IOCTL_IMPORT_MEMORY"], struct.pack("<QIIII", UMEM + 0x5000, 0x1000, 0, 0, 6))
    check(ret2 == 0, "(0.40) IMPORT_MEMORY with NO_CPU_WRITES | NO_CPU_READS accepted")
    if ret2 == 0:
        ioctl(R["IOCTL_GEM_CLOSE"], struct.pack("<II", struct.unpack("<QIIII", b2)[2], 0))
    ret2, b2 = ioctl(R["IOCTL_IMPORT_MEMORY"], struct.pack("<QIIII", UMEM + 0x5000, 0x1000, 0, 0, 8))
    check(ret2 == -22, "(0.40) an unknown import flag refused")
    # (0.61) RISC3D 0.16's reason 11 (import) and 10 (reserve): the same
    # code as 'R' 2 and 5, the file as V3DRender_Open gave it
    def neg(x):
        return x - (1 << 32) if x & 0x80000000 else x
    o, v, _ = m.call(d["entry"], {0: 11, 1: f, 2: UMEM + 0x7000, 3: 0x1000, 4: 0, 12: d["r12"]})
    check(not v and o[0] == 0 and o[1] and o[2], "(0.61) reason 11 imports: handle %d at GPU &%X" % (o[1], o[2]))
    if not v and o[0] == 0:
        pte = m.word(pt["base"] + (o[2] >> 12) * 4)
        check(pte & (1 << 28), "(0.61) and the GPU's MMU maps it")
        ioctl(R["IOCTL_GEM_CLOSE"], struct.pack("<II", o[1], 0))
    o, v, _ = m.call(d["entry"], {0: 11, 1: f, 2: UMEM + 0x7004, 3: 0x1000, 4: 0, 12: d["r12"]})
    check(not v and neg(o[0]) == -22 and o[1] == 0, "(0.61) reason 11: not page-aligned, -EINVAL")
    o, v, _ = m.call(d["entry"], {0: 11, 1: f, 2: UMEM + 0x7000, 3: 0x1000, 4: 8, 12: d["r12"]})
    check(not v and neg(o[0]) == -22, "(0.61) reason 11: an unknown flag, -EINVAL")
    o, v, _ = m.call(d["entry"], {0: 11, 1: 99, 2: UMEM + 0x7000, 3: 0x1000, 4: 0, 12: d["r12"]})
    check(not v and neg(o[0]) == -22, "(0.61) reason 11: not a file, -EINVAL")
    o, v, _ = m.call(d["entry"], {0: 10, 1: f, 2: 1 << 20, 3: 2, 12: d["r12"]})
    check(not v and o[0] == 0, "(0.61) reason 10: a keep-only reserve")
    o, v, _ = m.call(d["entry"], {0: 10, 1: f, 2: 1 << 20, 3: 4, 12: d["r12"]})
    check(not v and neg(o[0]) == -22, "(0.61) reason 10: an unknown flag, -EINVAL")
    o, v, _ = m.call(d["entry"], {0: 10, 1: f, 2: 0, 3: 0, 12: d["r12"]})
    check(not v and o[0] == 0, "(0.61) reason 10: 0 bytes withdraws")
    # (0.62) reason 14: RISC3D_Release, GEM_CLOSE's code
    o, v, _ = m.call(d["entry"], {0: 11, 1: f, 2: UMEM + 0x7000, 3: 0x1000, 4: 0, 12: d["r12"]})
    hrel = o[1]
    o, v, _ = m.call(d["entry"], {0: 14, 1: f, 2: hrel, 12: d["r12"]})
    check(not v and o[0] == 0, "(0.62) reason 14 releases an import")
    o, v, _ = m.call(d["entry"], {0: 14, 1: f, 2: hrel, 12: d["r12"]})
    check(not v and neg(o[0]) == -22, "(0.62) reason 14: released already, -EINVAL")
    # (0.23) the OS moves one of the imported pages: no job starts between
    # Service_PagesUnsafe64 and Service_PagesSafe64, then the GPU's MMU
    # points at the page's new place. The 32-bit pair inside is ignored.
    PB = SCRATCH + 0xC000
    old, new = 0x500002000, 0x600005000
    m.uc.mem_write(PB, struct.pack("<5I", 0x500002, UMEM + 0x2000, 0, old & 0xFFFFFFFF, old >> 32))
    m.uc.mem_write(PB + 20, struct.pack("<5I", 0x600005, UMEM + 0x2000, 0, new & 0xFFFFFFFF, new >> 32))
    sw0 = len(m.swis)
    m.call(mod.base + mod.service, {1: 0xE3, 2: PB, 3: 1, 12: m.pw})
    m.uc.mem_write(PB + 40, struct.pack("<3I", 0x1234, 0x9000, 0x1234000))
    m.call(mod.base + mod.service, {1: 0x8E, 2: PB + 40, 3: 1, 12: m.pw})
    check(0x1E not in m.swis[sw0:] and 0x42 not in m.swis[sw0:],
          "(0.60) PagesUnsafe claims no memory and doesn't read RISC OS's clock (%r)"
          % [hex(x) for x in m.swis[sw0:]])
    n0 = len(m.started)
    m.uc.mem_write(hlist, struct.pack("<II", ch, ih))
    cl = struct.pack("<9I4xQ4IQ", 0x1000, 0x1040, 0x2000, 0x2040, 0, 0, sync,
                     0x3000, 0x8000, hlist, 2, 0, 0, 0, 0)
    ret, _ = ioctl(R["IOCTL_SUBMIT_CL"], cl)
    check(ret == 0 and len(m.started) == n0, "pages moving: the job waits (%d started)" % (len(m.started) - n0))
    m.call(mod.base + mod.service, {1: 0x8F, 2: 1, 3: PB + 40, 4: PB + 40, 12: m.pw})
    check(len(m.started) == n0, "the 32-bit PagesSafe inside the 64-bit pair changes nothing")
    sw0 = len(m.swis)
    m.call(mod.base + mod.service, {1: 0xE4, 2: 1, 3: PB, 4: PB + 20, 12: m.pw})
    check(0x1E not in m.swis[sw0:], "(0.60) PagesSafe claims no memory")
    pte = m.word(pt["base"] + ((ioff >> 12) + 1) * 4)
    check((pte & 0xFFFFFF) == (new >> 12) & 0xFFFFFF and pte & (1 << 28),
          "the moved page's PTE follows it (&%08X)" % pte)
    pte0 = m.word(pt["base"] + (ioff >> 12) * 4)
    check((pte0 & 0xFFFFFF) == (0x500001000 >> 12) & 0xFFFFFF, "the others stay")
    check(len(m.started) > n0, "PagesSafe64: the job starts")
    m.output = ""
    mod.command("V3DRender")
    check("Pages moved by the OS: 1 imported pages, 1 times" in m.output, "*V3DRender counts the move")
    # pages nobody imported: no hold at all
    m.uc.mem_write(PB + 60, struct.pack("<5I", 0x7000, 0x9000, 0, 0x7000000, 0))
    m.call(mod.base + mod.service, {1: 0xE3, 2: PB + 60, 3: 1, 12: m.pw})
    m.call(mod.base + mod.service, {1: 0xE4, 2: 1, 3: PB + 60, 4: PB + 60, 12: m.pw})
    check("Pages moved by the OS: 1 imported pages, 1 times" in (m.output if False else m.output),
          "pages not imported: nothing held")
    m.finish(R["INT_FLDONE"])
    m.finish(R["INT_FRDONE"])
    check(wait(0) == 0, "done (and invalidated before the wait returned)")
    for h in (ch, ih):
        ret, _ = ioctl(R["IOCTL_GEM_CLOSE"], struct.pack("<II", h, 0))
        check(ret == 0, "GEM_CLOSE %d" % h)
    check(not m.word(pt["base"] + (ioff >> 12) * 4) & (1 << 28), "the import is out of the MMU")
    check(m.armop_calls == [0, 0], "small BOs: by address, not the whole cache")

    # (0.15) a 1 MB cached BO: the kernel's whole-cache ARMops instead
    ret, b = ioctl(R["IOCTL_CREATE_BO"], struct.pack("<IIII", 1 << 20, 0x80000000, 0, 0))
    wh = struct.unpack("<IIII", b)[2]
    m.uc.mem_write(hlist, struct.pack("<I", wh))
    cl = struct.pack("<9I4xQ4IQ", 0x1000, 0x1040, 0x2000, 0x2040, 0, 0, sync,
                     0x3000, 0x8000, hlist, 1, 0, 0, 0, 0)
    ret, _ = ioctl(R["IOCTL_SUBMIT_CL"], cl)
    check(ret == 0 and m.armop_calls == [0, 2],
          "a 1 MB cached BO: Cache_CleanAll for its zeroes and at submit %s" % m.armop_calls)
    m.finish(R["INT_FLDONE"])
    m.finish(R["INT_FRDONE"])
    check(wait(0) == 0 and m.armop_calls == [1, 2],
          "and Cache_CleanInvalidateAll after the job %s" % m.armop_calls)
    ret, _ = ioctl(R["IOCTL_GEM_CLOSE"], struct.pack("<II", wh, 0))

    # (0.12) a 1 MB BO above 1 GB; then with nothing left there, the kernel's pages
    ret, b = ioctl(R["IOCTL_CREATE_BO"], struct.pack("<IIII", 1 << 20, 0, 0, 0))
    bh, boff = struct.unpack("<IIII", b)[2], struct.unpack("<IIII", b)[3]
    pas = [bo_area["claimed"][bo_area["mapped"][(boff >> 12) + i]] for i in range(256)]
    check(ret == 0 and all(x >= GB for x in pas) and pas == [pas[0] + 4096 * i for i in range(256)],
          "a 1 MB BO: above 1 GB, contiguous")
    big_pte = m.word(pt["base"] + (boff >> 12) * 4)
    check(boff & 0xFFFFF == 0 and pas[0] & 0xFFFFF == 0 and big_pte & (1 << 31),
          "(0.13) and on a 1 MB GPU address and 1 MB physical: a 1 MB entry (&%08X)" % big_pte)
    ret, b = ioctl(R["IOCTL_CREATE_BO"], struct.pack("<IIII", 64 * 1024, 0, 0, 0))
    kh, koff = struct.unpack("<IIII", b)[2], struct.unpack("<IIII", b)[3]
    kpte = m.word(pt["base"] + (koff >> 12) * 4)
    check(ret == 0 and koff & 0xFFFF == 0 and kpte & (1 << 30) and not kpte & (1 << 31),
          "a 64 KB BO: a 64 KB entry (&%08X at &%X)" % (kpte, koff))
    ret, _ = ioctl(R["IOCTL_GEM_CLOSE"], struct.pack("<II", kh, 0))
    out, e = mod.swi(5, {0: 2, 1: 0x00777000})      # (0.13) Debug 2: place the next BO
    ret, b = ioctl(R["IOCTL_CREATE_BO"], struct.pack("<IIII", 66 * 4096, 0, 0, 0))
    ph, poff = struct.unpack("<IIII", b)[2], struct.unpack("<IIII", b)[3]
    check(e is None and ret == 0 and poff == 0x00777000, "V3DRender_Debug 2 places a BO (&%X)" % poff)
    ret, _ = ioctl(R["IOCTL_GEM_CLOSE"], struct.pack("<II", ph, 0))
    m.high_limit = m.high_next + 40                 # room for 40 pages only
    ret, b = ioctl(R["IOCTL_CREATE_BO"], struct.pack("<IIII", 100 * 4096, 0, 0, 0))
    lh, loff = struct.unpack("<IIII", b)[2], struct.unpack("<IIII", b)[3]
    pas = [bo_area["claimed"][bo_area["mapped"][(loff >> 12) + i]] for i in range(100)]
    hi_n = sum(x >= GB for x in pas)
    kern = sum(bo_area["mapped"][(loff >> 12) + i] in bo_area.get("any_idx", ()) for i in range(100))
    check(ret == 0 and 16 <= hi_n <= 40 and kern == 100 - hi_n
          and all(x >= GB for x in pas[:hi_n]),
          "high memory short: %d pages above 1 GB, the rest from the kernel" % hi_n)
    check(bytes(m.uc.mem_read(bo_area["base"] + loff + 99 * 4096, 16)) == b"\0" * 16,
          "and the BO is still whole and zeroed")
    m.output = ""
    err = mod.command("V3DRender")
    used = re.search(r"in use \(KB\): +(\d+)", m.output)
    above = re.search(r"above 1 GB \(KB\): +(\d+)", m.output)
    check(err is None and used and above
          and int(above.group(1)) + (100 - hi_n) * 4 == int(used.group(1))
          and "below 1 GB (KB):     %d" % ((100 - hi_n) * 4) in m.output
          and "Page table at:         &%08X (above 1 GB)" % pt_pa in m.output
          and "in 1 MB entries (KB):1024" in m.output and "GPU time (ms):" in m.output
          and "jobs run again after:0" in m.output
          and "ARM clock (MHz):" in m.output
          and "whole cache 3 times (from 1024 KB)" in m.output,
          "*V3DRender says where the buffers are: %d high\n%s" % (hi_n, m.output))
    test_066_mwc(m, mod)
    for h in (bh, lh):
        ret, _ = ioctl(R["IOCTL_GEM_CLOSE"], struct.pack("<II", h, 0))
        check(ret == 0, "GEM_CLOSE %d" % h)
    m.high_limit = 0x100000

    m.output = ""
    err = mod.command("V3DRender")
    # (0.52: two more frames, for the sleeping waits)
    check(err is None and "Render jobs:           5" in m.output, "*V3DRender")
    check(m.word(stats_addr + 4 * 1) == 5 and m.word(stats_addr + 4 * 5) == 10,
          "the statistics block: 5 render jobs, 10 interrupts")
    print("  " + m.output.replace("\n", "\n  ").rstrip())

    # (0.59) DRM_IOCTL_RISCOS_FENCES: the published fences
    ret, b = ioctl(R["IOCTL_FENCES"], struct.pack("<Q8I", 0, 0, 0, 0, 0, 0, 0, 0, 0))
    fbase, done_off, sync_off, sync_n, bo_off, bo_n, stride, ver, _ = struct.unpack("<Q8I", b)
    check(ret == 0 and fbase and ver == 1 and done_off == 64 and sync_n == 256 and bo_n == 4096
          and stride == 32 and bo_off == sync_off + 2048,
          "(0.59) FENCES gives the area and this file's tables (%d %r)" % (ret, (fbase, done_off, sync_off, bo_off)))
    fa = [a for a in m.areas.values() if a.get("base") == fbase]
    check(len(fa) == 1 and fa[0]["name"] == "V3DRender fences" and fa[0]["flags"] & 0xF == 1
          and fa[0]["size"] >= sync_off + 2048 + 4096 * 32,
          "(0.59) an ordinary area, read-only to user mode, big enough for this file (%r)"
          % [(a.get("name"), a.get("flags"), a.get("size")) for a in fa])
    check(m.word(fbase) == 1, "(0.59) the header's version")
    ret, b = ioctl(R["IOCTL_CREATE_BO"], struct.pack("<IIII", 4096, 0, 0, 0))
    handle = struct.unpack("<IIII", b)[2]
    m.uc.mem_write(hlist, struct.pack("<I", handle))
    cl = struct.pack("<9I4xQ4IQ", 0x1000, 0x1040, 0x2000, 0x2040, 0, 0, sync,
                     0x3000, 0x8000, hlist, 1, 0, 0, 0, 0)
    ret, _ = ioctl(R["IOCTL_SUBMIT_CL"], cl)
    fseq, finfo = struct.unpack("<II", bytes(m.uc.mem_read(fbase + sync_off + sync * 8, 8)))
    check(ret == 0 and fseq and finfo == 0x80000001,
          "(0.59) the out_sync's entry, written before SUBMIT_CL returns (%d, %d, &%X)" % (ret, fseq, finfo))
    check(m.word(fbase + bo_off + handle * 32 + 4) == fseq and m.word(fbase + bo_off + handle * 32) == 0,
          "(0.59) the BO's entry: its last render job (a submit's BOs go on its last job, as Linux)")
    check(m.word(fbase + 64 + 4) != fseq, "(0.59) render not done yet")
    d0 = m.word(fbase + 64)
    m.finish(R["INT_FLDONE"])
    check(m.word(fbase + 64) == d0 + 1 and m.word(fbase + 64 + 4) != fseq,
          "(0.59) bin done: done[0] moved on from the interrupt, render's not")
    m.finish(R["INT_FRDONE"])
    check(m.word(fbase + 64 + 4) == fseq, "(0.59) render done: done[1]")
    check(wait(0) == 0, "(0.59) and the wait agrees")
    m.output = ""
    mod.command("V3DRender", "requests", 1)
    check("Published fences: 1 file; done[] held for cache work 0 times" in m.output,
          "(0.59) *V3DRender requests: published fences (%r)" % m.output[-300:])

    check(getattr(m, "domain_sets", None) == [1], "the firmware's V3D domain turned on at load (0.08)")
    m.output = ""
    err = mod.command("V3DPower")
    check(err is None and "power domain: on" in m.output and "PM_GRAFX" in m.output,
          "*V3DPower: %s" % m.output.strip().replace("\n", " / "))

    # a bin job that hangs on a list in a BO: *V3DRender shows where (0.05)
    ret, b = ioctl(R["IOCTL_CREATE_BO"], struct.pack("<IIII", 4096, 0, 0, 0))
    h2, off2 = struct.unpack("<IIII", b)[2], struct.unpack("<IIII", b)[3]
    m.uc.mem_write(bo_area["base"] + off2, struct.pack("<8I", *range(0x11, 0x19)))
    m.uc.mem_write(hlist, struct.pack("<I", h2))
    cl = struct.pack("<9I4xQ4IQ", off2, off2 + 0x20, off2, off2 + 0x20, 0, 0, sync,
                     0x3000, 0x8000, hlist, 1, 0, 0, 0, 0)
    ret, _ = ioctl(R["IOCTL_SUBMIT_CL"], cl)
    check(ret == 0 and m.started[-1] == ("bin", off2, off2 + 0x20), "a bin job that won't end")
    m.core[R["CT0CA"]] = off2 + 0x10
    for i in range(4):
        m.time += 60
        wait(0)
    check(m.word(stats_addr + 4 * 13) >= 1, "found hung and reset")
    m.output = ""
    err = mod.command("V3DRender")
    check(err is None and "First hang: bin job, list &%08X" % off2 in m.output
          and "at &%08X: &00000011 &00000012" % off2 in m.output, "*V3DRender shows the hang")
    print("  " + m.output.replace("\n", "\n  ").rstrip())
    dump = [a for a in m.areas.values() if a["name"] == "V3DRender hang dump"]
    check(len(dump) == 1, "the hang dump area")
    if dump:
        d = dump[0]
        w = struct.unpack("<12I", bytes(m.uc.mem_read(d["base"], 48)))
        check(w[0] == 0x44443356 and w[1] == 0x31504d55 and w[3] == 0 and w[6] == off2
              and w[11] == 1, "the dump's header: %s" % [hex(x) for x in w])
        # after the hang words: the BO's address, size, then its contents
        hw = 12 + 32
        bo = struct.unpack("<4I", bytes(m.uc.mem_read(d["base"] + hw * 4, 16)))
        check(bo[0] == off2 and bo[1] == 4096 and bo[2] == 0x11 and bo[3] == 0x12,
              "the dump holds the BO: %s" % [hex(x) for x in bo])
        m.files = {}
        err = mod.command("V3DDump", "RAM::0.$.Dump", 1)
        check(err is None and m.saved and m.saved[0] == "RAM::0.$.Dump" and m.saved[1] == 0xFFD
              and m.saved[2] == d["size"], "*V3DDump saves it: %s" % (m.saved,))

    m.output = ""
    mod.command("V3DRender")
    check("Buffers made:" in m.output and " all from kept pages" in m.output,
          "(0.25) *V3DRender shows buffers made from the pool")
    out, e = mod.swi(2, {0: f})
    check(e is None, "V3DRender_Close")
    m.output = ""
    mod.command("V3DRender")
    check("kept for reuse (KB): 0 (up to " not in m.output and "kept between programs too" in m.output,
          "(0.48) the last program closed: its pages kept for the next (%s)"
          % [l for l in m.output.splitlines() if "kept" in l])
    err = mod.command("V3DRender", "pool 4", 1)
    m.output = ""
    mod.command("V3DRender")
    check(err is None and "(up to 4096," in m.output, "(0.25) *V3DRender pool 4")
    err = mod.command("V3DRender", "pool", 1)
    check(err is not None, "(0.25) *V3DRender pool needs a number")
    mod.command("V3DRender", "pool 16", 1)
    # (0.10) *V3DReset: the GPU reset; "all": every file closed
    out, e = mod.swi(1, {0: 0})
    check(e is None, "a file left open by a program that stopped")
    m.output = ""
    err = mod.command("V3DReset")
    check(err is None and "reset" in m.output and "Files closed" not in m.output,
          "*V3DReset: %s" % m.output.strip())
    out, e = mod.swi(0)
    check(out[6] == 1, "the file is still open")
    m.output = ""
    err = mod.command("V3DReset", "all", 1)
    check(err is None and "Files closed: 1" in m.output, "*V3DReset all: %s" % m.output.strip())
    out, e = mod.swi(0)
    check(out[6] == 0, "no files open after *V3DReset all")
    out, e = mod.swi(4, {0: 1})
    check(e is None, "V3DRender_Reset with r0 = 1")

    m.output = ""
    err = mod.command("V3DPower", "cycle", 1)
    check(err is None and "off and on again" in m.output and m.domain_sets[-2:] == [0, 1],
          "*V3DPower cycle: %s" % m.output.strip().replace("\n", " / "))
    err = mod.finalise()
    check(err is None, "finalises: %s" % err)
    check(m.vector is None, "the device vector is released")
    check(m.risc3d is None, "deregistered from RISC3D")
    check(not m.areas, "both areas removed")
    check(m.hub.get(R["MMU_CTL"]) == 0, "the MMU left off")
    print("  most SVC stack used: %d bytes" % m.stack_used())

    # loaded again on a running V3D: no reset pulse
    m2 = Pi4()
    m2.grafx = 1 << 6
    m2.asb = {0x11008: 0, 0x1100C: 0}
    mod2 = Module(m2, data, 0x20010000)
    check(initialise(mod2, "NoWFI") is None, "loads on a running V3D")
    check(not any(o == 0x11008 or o == 0x1100C for o, _ in m2.writes), "and doesn't touch the gates")
    check(mod2.finalise() is None, "finalises")

    # the buffer area's size (0.09): the Size option, V3DRender$Size, fallback
    def area_after(tail, var=None):
        m3 = Pi4()
        m3.grafx = 1 << 6
        m3.asb = {0x11008: 0, 0x1100C: 0}
        if var is not None:
            m3.vars = {"V3DRender$Size": var}
        mod3 = Module(m3, data, 0x20010000)
        err = initialise(mod3, tail)
        if err is None:
            mod3.swi(1, {0: 0})                   # (0.35) the area is made on first use
        pages = [a["pages"] for a in m3.areas.values() if a["name"] == "V3DRender buffers"]
        mod3.finalise()
        return err, pages[0] if pages else None
    check(area_after("NoWFI Size 64") == (None, 16384), "Size 64: a 64 MB area")
    check(area_after("Size=128 NoWFI") == (None, 16384), "Size=128: a first piece of 64 MB (0.55)")
    check(area_after("", "32") == (None, 8192), "V3DRender$Size 32: a 32 MB area")
    check(area_after("Size 64", "32") == (None, 16384), "the option over the variable")
    check(area_after("Size 1024") == (None, 16384), "(0.55) Size 1024: a first piece of 64 MB")

    # (0.12) a 1 GB Pi (nothing above 1 GB), and a RISC OS older than 5.29
    for what, setup in (("a 1 GB Pi", lambda m: setattr(m, "high_limit", GB >> 12)),
                        ("RISC OS before 5.29", lambda m: setattr(m, "honour_range", False))):
        m4 = Pi4()
        setup(m4)
        mod4 = Module(m4, data, 0x20010000)
        err = initialise(mod4, "NoWFI")
        pt4 = [a for a in m4.areas.values() if a["name"] == "V3DRender page table"]
        ok = err is None and pt4 and pt4[0]["claimed"][0] < GB
        if ok:
            out, e = mod4.swi(1, {0: 0})
            A4 = SCRATCH + 0x8000
            m4.uc.mem_write(A4, struct.pack("<IIII", 64 * 4096, 0, 0, 0))
            o2, e2 = mod4.swi(3, {0: out[0], 1: R["IOCTL_CREATE_BO"], 2: A4})
            ok = e2 is None and o2[0] == 0
            mod4.swi(2, {0: out[0]})
        check(ok, "%s: loads, page table below 1 GB, a BO still made" % what)
        mod4.finalise()

    # (0.14) after a job, imported and cached BOs are cleaned and
    # invalidated (DCCIMVAC), never just invalidated (DCIMVAC): the CPU
    # may have written elsewhere in a cached screen meanwhile
    words = struct.unpack("<%dI" % (len(data) // 4), data[:len(data) // 4 * 4])
    check(0xEE070F3E in words and 0xEE070F36 not in words,
          "cache maintenance after jobs is clean+invalidate, not invalidate")

    # (0.13) RISC3D's package puts V3DRender on every machine: it must
    # refuse to start wherever there's no V3D 4.2, touching nothing
    def refuses(what, setup, errnum, hardware_ok=False):
        m5 = Pi4()
        setup(m5)
        mod5 = Module(m5, data, 0x20010000)
        t = SCRATCH + 0x1000
        m5.uc.mem_write(t, b"\0")
        out, v, _ = m5.call(mod5.base + mod5.init, {10: t, 12: m5.pw})
        num = m5.word(out[0]) if v else 0
        ok = v and num == errnum and not m5.areas and m5.vector is None
        if not hardware_ok:
            ok = ok and m5.touched == 0 and m5.mem13 == 0 \
                and all(t == 0x00010002 for t in m5.mailbox)
        check(ok, "%s: refused with &%X (%s), nothing claimed%s" % (
            what, num, m5.cstr(out[0] + 4) if v else "no error",
            "" if hardware_ok else ", no hardware touched"))
    refuses("a Pi 3B+", lambda m: setattr(m, "revision", 0xA020D3), 0x823E01)
    refuses("a Pi 1 (old-style revision)", lambda m: setattr(m, "revision", 0x000E), 0x823E01)
    refuses("not a Pi (no BCMSupport)", lambda m: setattr(m, "bcm", False), 0x823E01)
    def no_v3d(m):
        m.hub, m.core = {}, {}
    refuses("a BCM2711 whose V3D doesn't answer", no_v3d, 0x823E03, hardware_ok=True)


def gfxv(m, r):
    """GraphicsV as the kernel calls a claimant: SVC mode, IRQs on, the
    return address for a claim stacked, lr to pass the call on. Returns
    ("claimed" | "passed", r0-r12)."""
    from emu import STACK_BASE, STACK_SIZE
    uc = m.uc
    entry, r12 = m.gfxv
    CLAIMED = RETURN + 0x300
    sp = STACK_BASE + STACK_SIZE - 4
    m.set_word(sp, CLAIMED)
    for i, reg in enumerate(REGS[:13]):
        uc.reg_write(reg, r.get(i, 0x66660000 + i))
    uc.reg_write(REGS[12], r12)
    uc.reg_write(UC_ARM_REG_SP, sp)
    uc.reg_write(UC_ARM_REG_LR, RETURN)
    uc.reg_write(UC_ARM_REG_CPSR, 0x13)
    stop = uc.hook_add(1 << 2, lambda u, a, s, d: u.emu_stop(), begin=RETURN, end=RETURN + 0x3FF)
    m.fault = None
    try:
        uc.emu_start(entry, 0, count=5_000_000)
    finally:
        uc.hook_del(stop)
    if m.fault:
        raise EmuError(m.fault)
    pc, nsp = uc.reg_read(UC_ARM_REG_PC), uc.reg_read(UC_ARM_REG_SP)
    o = [uc.reg_read(x) for x in REGS[:13]]
    if pc == CLAIMED and nsp == sp + 4:
        return "claimed", o
    if pc == RETURN and nsp == sp:
        return "passed", o
    raise EmuError("GraphicsV returned to &%08X, sp &%08X" % (pc, nsp))


def run_callbacks(m):
    """(0.26) the kernel calls transient callbacks as it leaves SVC mode:
    SVC mode, IRQs off, every register to be preserved, back by lr"""
    from emu import STACK_BASE, STACK_SIZE
    uc = m.uc
    cbs, m.callbacks = getattr(m, "callbacks", []), []
    for entry, r12 in cbs:
        sp = STACK_BASE + STACK_SIZE - 0x100
        for i, reg in enumerate(REGS[:12]):
            uc.reg_write(reg, 0x77770000 + i)
        uc.reg_write(REGS[12], r12)
        uc.reg_write(UC_ARM_REG_SP, sp)
        uc.reg_write(UC_ARM_REG_LR, RETURN)
        uc.reg_write(UC_ARM_REG_CPSR, 0x93)
        m.fault = None
        uc.emu_start(entry, RETURN, count=5_000_000)
        if m.fault:
            raise EmuError(m.fault)
        ok = all(uc.reg_read(reg) == 0x77770000 + i for i, reg in enumerate(REGS[:12]))
        check(ok and uc.reg_read(REGS[12]) == r12 and uc.reg_read(UC_ARM_REG_SP) == sp
              and uc.reg_read(UC_ARM_REG_CPSR) & 0x1F == 0x13 and uc.reg_read(UC_ARM_REG_CPSR) & 0x80,
              "(0.26) the callback preserved every register and the mode")
    return len(cbs)


def test_2d(data):
    """(0.17) the GPU's desktop copies: GraphicsV claimed, copies taken or
    left to the CPU, the framestore mapped, the commands and services"""
    FS = 0x3E000000
    m = Pi4()
    m.vdu = {9: 5, 6: 7680, 11: 1919, 12: 1079, 0x94: 0xFE000000, 0x95: 0xFE000000, 0x96: 7680 * 1080}
    m.fs = (FS, 16 << 20)
    m.screen_flags = 0
    m.screen_da_flags = 1 << 5 | 1 << 4                 # not cacheable, not bufferable
    m.vars = {"V3DRender$2D": "async"}
    mod = Module(m, data, 0x20010000)
    check(initialise(mod, "NoWFI") is None, "loads with V3DRender$2D async")
    check(getattr(m, "gfxv", None) is not None, "GraphicsV claimed")
    if not getattr(m, "gfxv", None):
        return
    bo_area = [a for a in m.areas.values() if a["name"] == "V3DRender buffers"][0]
    pt = [a for a in m.areas.values() if a["name"] == "V3DRender page table"][0]
    P = SCRATCH + 0xA000

    def copy(sx, sy, dx, dy, w, h, flags=0, head=0):
        m.uc.mem_write(P, struct.pack("<6I", sx, sy, dx, dy, w - 1, h - 1))
        return gfxv(m, {0: flags, 1: 1, 2: P, 4: 13 | head << 16})

    how, o = gfxv(m, {4: 8})
    check(how == "passed" and o[4] == 8, "other reasons are passed on untouched")
    how, o = copy(0, 0, 100, 0, 10, 10)
    check(how == "passed" and o[4] == 13, "a small copy is left to the CPU")
    how, _ = copy(0, 0, 400, 0, 200, 100, head=1)
    check(how == "passed", "head 1 is left alone")
    n = len(m.started)
    how, o = copy(40, 1079 - 109, 800, 1079 - 399, 200, 100)
    check(how == "claimed" and o[4] == 0, "a 200x100 copy is claimed, r4 = 0")
    check(len(m.started) == n + 1 and m.started[-1][0] == "render", "as a render job (no binning)")
    if len(m.started) > n:
        rcl = m.started[-1][1]
        # the list in the 2D file's buffer: header, then the first tile's load
        i = (rcl >> 12)
        page = bo_area["mapped"].get(i)
        check(page is not None, "the render list is in a buffer")
        if page is not None:
            va = bo_area["base"] + (rcl & ~0xFFF) + (rcl & 0xFFF)
            b = bytes(m.uc.mem_read(va, 96))
            w, h = struct.unpack_from("<HH", b, 2)
            check(b[0] == 121 and (w, h) == (200, 100), "TRMC 200x100 (%d, %d)" % (w, h))
            ld = 52 + 4                             # after the header and the first coordinates
            check(b[52] == 124 and b[ld] == 30, "a tile, then its load")
            addr = struct.unpack_from("<I", b, ld + 9)[0]
            pte = m.word(pt["base"] + (addr >> 12) * 4)
            want = FS + 10 * 7680 + 40 * 4
            check(pte & (1 << 28) and ((pte & 0xFFFFFF) << 12) + (addr & 0xFFF) == want,
                  "the load reads the framestore at &%X (PTE &%08X)" % (want, pte))
    m.finish(R["INT_FRDONE"])
    how, _ = gfxv(m, {0: 1, 1: 0, 4: 13})
    check(how == "passed", "a no-op with synchronise: waited, passed on")
    how, _ = copy(0, 0, 0, 1, 200, 100)
    check(how == "claimed", "a scroll by one row is claimed")
    m.finish(R["INT_FRDONE"])
    # left to the CPU: hardware acceleration disabled, a cached screen
    m.screen_flags = 4
    how, _ = copy(0, 0, 400, 0, 200, 100)
    check(how == "passed", "OS_ScreenMode 4 bit 2: left to the CPU")
    m.screen_flags = 0
    m.screen_da_flags = 0                             # (checked again at a bank change)
    gfxv(m, {0: 3, 1: FS, 4: 6})                      # GraphicsV 6: VDU writes at the start
    how, _ = copy(0, 0, 400, 0, 200, 100)
    check(how == "passed", "a cached screen: left to the CPU")
    m.screen_da_flags = 1 << 5
    gfxv(m, {0: 3, 1: FS + 7680 * 1080, 4: 6})        # the second bank
    n = len(m.started)
    how, _ = copy(0, 0, 400, 0, 200, 100)
    check(how == "claimed", "the second bank is used")
    m.finish(R["INT_FRDONE"])
    # (0.18) flipping banks: no GraphicsV 9 or new mapping, just the bank
    gv9 = m.gv9
    for i in range(3):
        gfxv(m, {0: 3, 1: FS + (i & 1) * 7680 * 1080, 4: 6})
        how, _ = copy(0, 0, 400, 0, 200, 100)
        check(how == "claimed", "bank flip %d: claimed" % i)
        if how == "claimed":
            va = bo_area["base"] + m.started[-1][1]
            addr = struct.unpack_from("<I", bytes(m.uc.mem_read(va + 52 + 4 + 9, 4)))[0]
            pte = m.word(pt["base"] + (addr >> 12) * 4)
            want = FS + (i & 1) * 7680 * 1080 + 980 * 7680
            check(((pte & 0xFFFFFF) << 12) + (addr & 0xFFF) == want, "bank flip %d reads its bank" % i)
        m.finish(R["INT_FRDONE"])
    check(m.gv9 == gv9, "no GraphicsV 9 for a bank flip (%d)" % (m.gv9 - gv9))
    gfxv(m, {0: 3, 1: FS + (16 << 20) - 100, 4: 6})  # off the end
    how, _ = copy(0, 0, 400, 0, 200, 100)
    check(how == "passed", "a bank past the framestore: left to the CPU")
    # a mode change forgets the framestore's mapping
    mapped = sum(1 for i in range(1024 * 1024 // 4) if m.word(pt["base"] + 4 * i) & (1 << 28)
                 and ((m.word(pt["base"] + 4 * i) & 0xFFFFFF) << 12) == FS)
    check(mapped == 1, "the framestore is in the GPU's MMU")
    m.call(mod.base + mod.service, {1: 0x4D, 12: m.pw})
    mapped = sum(1 for i in range(1024 * 1024 // 4) if m.word(pt["base"] + 4 * i) & (1 << 28)
                 and ((m.word(pt["base"] + 4 * i) & 0xFFFFFF) << 12) == FS)
    check(mapped == 0, "Service_PreModeChange: the framestore unmapped")
    m.call(mod.base + mod.service, {1: 0x46, 12: m.pw})
    how, _ = copy(0, 0, 400, 0, 200, 100)
    check(how == "claimed", "after the mode change: mapped again, claimed")
    m.finish(R["INT_FRDONE"])
    out, e = mod.swi(0)
    check(out[6] == 0, "the 2D file isn't counted as a program's")
    m.output = ""
    err = mod.command("V3DRender")
    # fills: solid ones taken, patterned and small ones left
    ECF = SCRATCH + 0xA100

    def fill(l, t, r, b, ecf):
        m.uc.mem_write(ECF, struct.pack("<16I", *ecf))
        m.uc.mem_write(P, struct.pack("<5I", l, t, r, b, ECF))
        return gfxv(m, {0: 0, 1: 2, 2: P, 4: 13})
    solid = [0xFFFFFFFF, 0xFF00FF00] * 8
    n = len(m.started)
    how, o = fill(100, 999, 499, 700, solid)
    check(how == "claimed" and o[4] == 0 and len(m.started) == n + 1, "a 400x300 solid fill is claimed")
    if len(m.started) > n:
        va = bo_area["base"] + m.started[-1][1]
        b = bytes(m.uc.mem_read(va, 96))
        check(b[9] == 121 and b[10] & 15 == 3 and struct.unpack_from("<I", b, 11)[0] == 0x00FF00FF,
              "the clear colour is the pixel, ~EOR (&%08X)" % struct.unpack_from("<I", b, 11)[0])
        st = 52 + 4 + 1
        check(b[52] == 124 and b[st] == 29 and b[st + 1] & 15 == 8 and b[st + 13] == 25,
              "the first tile clears the buffer")
    m.finish(R["INT_FRDONE"])
    how, _ = fill(100, 999, 499, 700, [0xFFFFFFFF, 0xFF00FF00, 0xFFFFFFFF, 0xFF00FF01] * 4)
    check(how == "passed", "a patterned fill is left to the CPU")
    how, _ = fill(100, 999, 499, 700, [0x0000FFFF, 0xFF00FF00] * 8)
    check(how == "passed", "a fill that keeps some of the old pixels is left to the CPU")
    how, _ = fill(100, 120, 140, 100, solid)
    check(how == "passed", "a small fill is left to the CPU")
    how, _ = fill(0, 1079, 1919, 1072, solid)
    check(how == "passed", "a wide, short fill (8 rows) is left to the CPU")
    # (0.18) the limits: lowered, a small copy goes to the GPU; reset
    err = mod.command("V3DRender", "2D limits 0 1 0 1 0", 7)
    how, _ = copy(0, 0, 100, 0, 10, 10)
    check(err is None and how == "claimed", "with the limits lowered a 10x10 copy is claimed")
    m.finish(R["INT_FRDONE"])
    m.output = ""
    mod.command("V3DRender")
    check("limits (changed):    copies 0 bytes, 1 rows" in m.output, "*V3DRender shows changed limits")
    check(mod.command("V3DRender", "2D limits 1 2 3", 5) is not None, "three limits refused")
    err = mod.command("V3DRender", "2D limits", 2)
    how, _ = copy(0, 0, 100, 0, 10, 10)
    check(err is None and how == "passed", "*V3DRender 2D limits: the defaults again")
    # (0.19) measured limits: a 32x32 copy is the GPU's, a 16x16 one the CPU's
    how, _ = copy(0, 0, 100, 0, 32, 32)
    check(how == "claimed", "0.19's limits: a 32x32 copy is claimed")
    m.finish(R["INT_FRDONE"])
    how, _ = copy(0, 0, 100, 0, 15, 15)
    check(how == "passed", "0.19's limits: a 15x15 copy is left to the CPU")
    m.output = ""
    mod.command("V3DRender")
    check(re.search(r"us an op \(claimed\): +\d+ in GraphicsV: list \d+, submit \d+, wait \d+", m.output),
          "*V3DRender shows where an op's time goes")
    # (0.21) not while a program has the GPU open, unless "alongside on"
    out, e = mod.swi(1, {0: 0})                       # V3DRender_Open: a program's file
    pf = out[0] if e is None else 0
    how, _ = fill(100, 999, 499, 700, solid)
    check(e is None and how == "passed", "a program has the GPU open: the fill is left to the CPU")
    err = mod.command("V3DRender", "2D alongside on", 3)
    how, _ = fill(100, 999, 499, 700, solid)
    check(err is None and how == "claimed", "*V3DRender 2D alongside on: claimed beside the program")
    m.finish(R["INT_FRDONE"])
    err = mod.command("V3DRender", "2D alongside off", 3)
    if pf:
        mod.swi(2, {0: pf})                           # V3DRender_Close
    how, _ = fill(100, 999, 499, 700, solid)
    check(how == "claimed", "the program closed: claimed again")
    m.finish(R["INT_FRDONE"])

    # (0.26) no RISC OS memory claimed or given back inside GraphicsV: a
    # program's last job, released by the desktop's next fill, leaves its
    # buffer's pages for a callback to give back
    A2 = SCRATCH + 0xA000
    out, e = mod.swi(1, {0: 0})
    pf2 = out[0]
    def pio(req, payload):
        m.uc.mem_write(A2, payload)
        o, e2 = mod.swi(3, {0: pf2, 1: req, 2: A2})
        res = o[0] - (1 << 32) if o[0] & 0x80000000 else o[0]
        return res, bytes(m.uc.mem_read(A2, len(payload)))
    ret, b = pio(R["IOCTL_CREATE_BO"], struct.pack("<IIII", 3 * 4096, 0, 0, 0))
    _, _, h2, off2 = struct.unpack("<IIII", b)
    m.uc.mem_write(A2 + 0x100, struct.pack("<I", h2))
    cl2 = struct.pack("<9I4xQ4IQ", 0x1000, 0x1040, 0x2000, 0x2040, 0, 0, 0,
                      0x3000, 0x8000, A2 + 0x100, 1, 0, 0, 0, 0)
    ret2, _ = pio(R["IOCTL_SUBMIT_CL"], cl2)
    ret3, _ = pio(R["IOCTL_GEM_CLOSE"], struct.pack("<II", h2, 0))
    mod.command("V3DRender", "pool 0", 2)             # (0.48: else kept for the next program)
    mod.swi(2, {0: pf2})                              # the program closes; its job runs on
    m.finish(R["INT_FLDONE"])
    m.finish(R["INT_FRDONE"])                         # ...and finishes
    check(ret == 0 and ret2 == 0 and ret3 == 0 and (off2 >> 12) in bo_area["mapped"],
          "(0.26) a closed program's buffer, held by its finished job")
    rel0, cb0 = bo_area.get("releases", 0), getattr(m, "callbacks_added", 0)
    pmp0 = getattr(m, "pmp_calls", 0)
    how, _ = fill(100, 999, 499, 700, solid)
    check(how == "claimed" and (off2 >> 12) in bo_area["mapped"]
          and bo_area.get("releases", 0) == rel0 and getattr(m, "pmp_calls", 0) == pmp0,
          "(0.26) the fill releases the job, but its pages aren't given back in GraphicsV")
    check(getattr(m, "callbacks_added", 0) == cb0 + 1 and len(m.callbacks) == 1,
          "(0.26) a callback is asked for, once")
    m.finish(R["INT_FRDONE"])
    how, _ = fill(100, 999, 499, 700, solid)
    m.finish(R["INT_FRDONE"])
    check(getattr(m, "callbacks_added", 0) == cb0 + 1, "(0.26) and not again while it's pending")
    check(run_callbacks(m) == 1 and (off2 >> 12) not in bo_area["mapped"]
          and bo_area.get("releases", 0) > rel0,
          "(0.26) the callback gives the pages back")
    mod.command("V3DRender", "pool 32", 2)
    m.output = ""
    mod.command("V3DRender")
    check("1 a program using the GPU" in m.output, "*V3DRender counts it")
    err = mod.command("V3DRender", "2D fills off", 3)
    how, _ = fill(100, 999, 499, 700, solid)
    check(err is None and how == "passed", "*V3DRender 2D fills off: fills passed on")
    err = mod.command("V3DRender", "2D fills on", 3)
    m.output = ""
    err = mod.command("V3DRender")
    check(err is None and "Desktop copies (2D):   on, not waited for" in m.output
          and "copies by the GPU:   9 of 15 (1 scrolls; 3 small)" in m.output
          and "fills by the GPU:    5 of 10 (2 small, 2 patterned)" in m.output
          and "1 acceleration off" in m.output, "*V3DRender shows them:\n%s" % m.output)
    print("  " + "\n  ".join(l for l in m.output.splitlines() if "2D" in l or "by the GPU" in l
                                or "left to" in l.lower() or "GPU work" in l))
    err = mod.command("V3DRender", "2D off", 2)
    check(err is None and m.gfxv is None, "*V3DRender 2D off releases GraphicsV")
    err = mod.command("V3DRender", "2D on", 2)
    check(err is None and m.gfxv is not None, "*V3DRender 2D on claims it again")
    err = mod.command("V3DRender", "2D zero", 2)
    m.output = ""
    mod.command("V3DRender")
    check(err is None and "copies by the GPU" not in m.output, "*V3DRender 2D zero: counters from 0")
    # the GPU hangs on a waited-for copy: reset, 2D stops itself, but
    # GraphicsV stays claimed (not released inside its own call)
    m.core[R["CT1CA"]] = 0x1234
    how, _ = copy(0, 0, 400, 0, 200, 100)
    check(how == "passed" and m.gfxv is not None, "a copy the GPU hung on: left to the CPU")
    how, _ = copy(0, 0, 400, 0, 200, 100)
    check(how == "passed", "and 2D stays off")
    m.output = ""
    mod.command("V3DRender")
    check("off (stopped after the GPU failed)" in m.output and "1 errors" in m.output,
          "*V3DRender says why: %s" % [l for l in m.output.splitlines() if "2D" in l or "errors" in l])
    err = mod.command("V3DRender", "2D off", 2)
    check(err is None and m.gfxv is None, "*V3DRender 2D off releases GraphicsV after a stop")
    err = mod.command("V3DRender", "2D on", 2)
    check(err is None and m.gfxv is not None, "and 2D on claims it again")
    err = mod.command("V3DRender", "2D sideways", 2)
    check(err is not None, "*V3DRender 2D sideways is refused: %s" % err)
    err = mod.finalise()
    check(err is None and m.gfxv is None and not m.areas, "finalised: GraphicsV released, areas gone")


def test_031_present(data):
    """(0.31) DRM_IOCTL_RISCOS_PRESENT through the module: the screen read
    from the VDU variables, GraphicsV 9 and OS_Memory 65 (the VDU's bank),
    the formats it takes, and the jobs on the program's queue"""
    FS = 0x3E000000
    m = Pi4()
    m.vdu = {0: 0, 3: 0xFFFFFFFF, 9: 5, 6: 7680, 11: 1919, 12: 1079, 148: 0xFE000000 + 7680 * 1080,
             0x94: 0xFE000000, 0x95: 0xFE000000, 0x96: 7680 * 1080}
    m.fs = (FS, 16 << 20)
    m.screen_map = (0xFE000000, FS, 16 << 20)
    m.screen_flags = 0
    m.screen_da_flags = 1 << 5 | 1 << 4
    mod = Module(m, data, 0x20010000)
    check(initialise(mod, "NoWFI") is None, "(0.31) loads")
    check(getattr(m, "gfxv", None) is None, "(0.31) 2D off: GraphicsV not claimed")
    out, e = mod.swi(1, {0: 0})
    f = out[0]
    A = SCRATCH + 0x8000

    def io(req, payload):
        m.uc.mem_write(A, payload)
        o, e2 = mod.swi(3, {0: f, 1: req, 2: A})
        check(e2 is None, "ioctl raised no error: %s" % e2)
        return o[0] - (1 << 32) if o[0] & 0x80000000 else o[0]
    ret, b = None, None
    m.uc.mem_write(A, struct.pack("<IIII", 640 * 480 * 4, 0, 0, 0))
    o, _ = mod.swi(3, {0: f, 1: R["IOCTL_CREATE_BO"], 2: A})
    _, _, h, off = struct.unpack("<IIII", bytes(m.uc.mem_read(A, 16)))
    RECTS = A + 0x200
    m.uc.mem_write(RECTS, struct.pack("<12i", 0, 0, 640, 480, 0, 0, 1900, 1070, 100, 100, 0, 0))

    def present(flags=0, fmt=0x34324241, count=2, stride=2560, handle=None):
        return io(R["IOCTL_PRESENT"], struct.pack("<8IQII", h if handle is None else handle, fmt, flags,
                                                     640, 480, stride, count, 0, RECTS, 0, 0))
    check(present(count=0) == 0, "(0.31) a check without drawing")
    n = len(m.started)
    check(present() == 0, "(0.31) a 32bpp TBGR screen, the second bank")
    jobs = [s for s in m.started[n:] if s[0] == "render"]
    check(len(jobs) == 1 and jobs[0][2] - jobs[0][1] == 52 + 10 * 8 * 32 + 1,
          "(0.31) the first rectangle's job (10x8 tiles) started: %s" % jobs)
    for _ in range(4):
        m.finish(R["INT_FRDONE"])
    jobs = [s for s in m.started[n:] if s[0] == "render"]
    check(len(jobs) == 2 and jobs[1][2] - jobs[1][1] == 52 + 1 * 1 * 32 + 1,
          "(0.31) then the clipped one (20x10: one tile): %s" % jobs)
    check(present(flags=2) == -95, "(0.31) VSYNC isn't offered: -EOPNOTSUPP")
    check(present(fmt=0x36314752, stride=1280) == 0, "(0.31) an RGB565 source")
    m.finish(R["INT_FRDONE"])
    m.finish(R["INT_FRDONE"])
    m.vdu.update({0: 0x80, 3: 65535, 9: 4, 6: 3840})      # 16bpp 5:6:5
    check(present() == 0, "(0.31) a 5:6:5 screen")
    m.finish(R["INT_FRDONE"])
    m.finish(R["INT_FRDONE"])
    m.vdu.update({0: 0x4000})                             # 1:5:5:5 TRGB
    check(present() == 0, "(0.31) a 1:5:5:5 TRGB screen")
    m.finish(R["INT_FRDONE"])
    m.finish(R["INT_FRDONE"])
    m.vdu.update({0: 0, 3: 4095})                         # 4,096 colours
    check(present(count=0) == -22, "(0.31) a 4K screen: -EINVAL")
    m.vdu.update({3: 255, 9: 3, 6: 1920})                 # 256 colours
    check(present(count=0) == -22, "(0.31) 8bpp: -EINVAL")
    m.vdu.update({0: 0, 3: 0xFFFFFFFF, 9: 5, 6: 7680})
    m.screen_da_flags = 1 << 4                            # cacheable
    check(present() == -16, "(0.31) a screen the CPU caches: -EBUSY")
    m.screen_da_flags = 1 << 5 | 1 << 4
    m.vdu[148] = 0x80000000                               # not the screen
    check(present(count=0) == -22, "(0.31) the VDU writing outside the framestore: -EINVAL")
    m.vdu[148] = 0xFE000000
    check(present(handle=77) == -2, "(0.31) a bad handle: -ENOENT")
    # (0.61) RISC3D 0.16's reason 9: struct r3d_present, the same code as 'R' 4
    d = m.risc3d
    check(d is not None and d["flags"] & 256, "(0.61) registered with flags bit 8")
    BLK = A + 0x400

    def present9(layout=0, flags=0, count=2, pitch=2560, size=64, pitch2=0, handle=None, fence=0x5A5A5A5A, in_sync=0):
        m.uc.mem_write(BLK, struct.pack("<16I", size, h if handle is None else handle, 0x34324241, layout,
                                        pitch, 640, 480, flags, 0, 0, count, RECTS, in_sync, 0, pitch2, fence))
        o, v, _ = m.call(d["entry"], {0: 9, 1: f, 2: BLK, 12: d["r12"]})
        check(not v, "(0.61) reason 9 returns with V clear")
        return o[0] - (1 << 32) if o[0] & 0x80000000 else o[0]
    check(present9(count=0) == 0, "(0.61) reason 9: a check without drawing")
    check(m.word(BLK + 60) == 0, "(0.61) reason 9: fence written 0 (V3DRender signals out_sync)")
    n = len(m.started)
    check(present9() == 0 and len([s2 for s2 in m.started[n:] if s2[0] == "render"]) == 1,
          "(0.61) reason 9: drawn, one render job as 'R' 4")
    check(present9(flags=1) == -95, "(0.61) reason 9: vsync, -EOPNOTSUPP")
    check(present9(layout=3) == -22, "(0.61) reason 9: a VC4 layout, -EINVAL")
    check(present9(flags=4) == -22, "(0.61) reason 9: bilinear without scale, -EINVAL")
    check(present9(flags=64) == -22, "(0.63) reason 9: an unknown flag, -EINVAL")
    n = len(m.started)
    check(present9(flags=8) == 0 and m.word(BLK + 60) == 0
          and len([s2 for s2 in m.started[n:] if s2[0] == "render"]) <= 1,
          "(0.62) reason 9: CPU_WROTE taken, no fence unless asked")
    # (0.62) FENCE: the last job's, queue (render, 1) in the top 3 bits
    check(present9(flags=16) == 0, "(0.62) reason 9: FENCE drawn")
    fence = m.word(BLK + 60)
    check(fence >> 29 == 1 and fence & 0x1FFFFFFF, "(0.62) reason 9: fence &%08X, the render queue" % fence)
    check(present9(flags=16, count=0) == 0 and m.word(BLK + 60) == 0, "(0.62) a probe's fence is 0")

    def wait12(fw, cs, file=None):
        o, v, _ = m.call(d["entry"], {0: 12, 1: f if file is None else file, 2: fw, 3: cs & 0xFFFFFFFF, 12: d["r12"]})
        check(not v, "(0.62) reason 12 returns with V clear")
        return o[0] - (1 << 32) if o[0] & 0x80000000 else o[0]
    check(wait12(fence, 0) == -110, "(0.62) reason 12: not done yet, a poll gives -ETIMEDOUT")
    # (0.63) IN_FENCE (32): in_sync is a fence
    check(present9(flags=32 | 16, in_sync=fence) == 0 and m.word(BLK + 60) >> 29 == 1,
          "(0.63) reason 9: IN_FENCE on a fence not yet passed is taken (queue order), with its own fence")
    fence2 = m.word(BLK + 60)
    check(present9(flags=32, in_sync=0) == 0, "(0.63) reason 9: IN_FENCE 0, nothing to wait for")
    check(present9(flags=32, in_sync=(fence2 + 1000) & 0xFFFFFFFF) == -22, "(0.63) reason 9: IN_FENCE from the future, -EINVAL")
    check(present9(flags=32, in_sync=7 << 29 | 1) == -22, "(0.63) reason 9: IN_FENCE on no such queue, -EINVAL")
    check(wait12((fence2 + 1000) & 0xFFFFFFFF, 0) == -22, "(0.63) reason 12: a fence from the future, -EINVAL")
    check(wait12(0, 0) == 0, "(0.62) reason 12: fence 0 is done")
    check(wait12(7 << 29 | 1, 0) == -22, "(0.62) reason 12: no such queue, -EINVAL")
    check(wait12(fence, 0, file=99) == -22, "(0.62) reason 12: not a file, -EINVAL")
    got = None
    for _ in range(12):
        m.finish(R["INT_FRDONE"])
        got = wait12(fence, 0)
        if got == 0:
            break
    check(got == 0, "(0.62) reason 12: done once its jobs finish")
    check(wait12(fence, -1) == 0, "(0.62) reason 12: for ever, when done, returns at once")
    got = None
    for _ in range(12):
        got = wait12(fence2, 0)
        if got == 0:
            break
        m.finish(R["INT_FRDONE"])
    check(got == 0, "(0.63) reason 12: the IN_FENCE present's own fence passes once its jobs finish")
    check(present9(flags=32, in_sync=fence2) == 0, "(0.63) reason 9: IN_FENCE on a fence already passed")
    # (0.63) reason 15: RISC3D_CPURead
    def cpuread(addr, n):
        o, v, _ = m.call(d["entry"], {0: 15, 1: f, 2: addr, 3: n, 12: d["r12"]})
        check(not v, "(0.63) reason 15 returns with V clear")
        return o[0] - (1 << 32) if o[0] & 0x80000000 else o[0]
    m.uc.mem_map(0x49000000, 0x10000)
    m.user_mem = um = (0x49000000, 0x10000)
    check(cpuread(um[0] + 100, 9000) == 0, "(0.63) reason 15: a mapped range is invalidated")
    check(cpuread(um[0], 0) == 0, "(0.63) reason 15: 0 bytes")
    check(cpuread(um[0] + um[1] - 4096, 8192) == -14, "(0.64) reason 15: running off the mapped memory, -EFAULT")
    check(cpuread(0xFFFFF000, 0x2000) == -14, "(0.64) reason 15: wrapping, -EFAULT")
    # (0.62) reason 13: struct r3d_gpu_caps
    CAPS = A + 0x600
    m.uc.mem_write(CAPS, b"\xEE" * 48)
    o, v, _ = m.call(d["entry"], {0: 13, 1: 0, 2: CAPS, 3: 48, 12: d["r12"]})
    caps = struct.unpack("<10I", bytes(m.uc.mem_read(CAPS, 40)))
    check(not v and o[0] == 0 and o[2] == 40 and caps == (40, 7, 0x5F, 0xFE, 0x10001, 1, 1, 4096, 0x1BE, 256)
          and m.word(CAPS + 40) == 0xEEEEEEEE, "(0.62) reason 13: the caps, no file needed: %s" % (caps,))
    m.uc.mem_write(CAPS, b"\xEE" * 48)
    o, v, _ = m.call(d["entry"], {0: 13, 1: f, 2: CAPS, 3: 14, 12: d["r12"]})
    check(not v and o[0] == 0 and o[2] == 12 and m.word(CAPS) == 12 and m.word(CAPS + 12) == 0xEEEEEEEE,
          "(0.62) reason 13: a 14-byte buffer gets 3 whole words")
    # (0.64) YUV presents: NV12 through the TFU (input format 3; types 40,
    # 39, 41 by the colour flags), then the UIF present of the scratch
    def yuv9(fmt=0x3231564E, flags=0, count=2, pitch=640, size=72, uv=640 * 480, w=640, hh=480, layout=0):
        m.uc.mem_write(BLK, struct.pack("<18I", size, h, fmt, layout, pitch, w, hh, flags, 0, 0, count, RECTS,
                                        0, 0, 0, 0, uv, 0))
        o, v, _ = m.call(d["entry"], {0: 9, 1: f, 2: BLK, 12: d["r12"]})
        check(not v, "(0.64) reason 9 (YUV) returns with V clear")
        return o[0] - (1 << 32) if o[0] & 0x80000000 else o[0]
    def tfu_icfg():
        return [v for (o, v) in m.writes if o == 0x408]
    for fl, tt, name in ((0, 40, "BT.601 video range"), (64, 39, "BT.709 video range"), (128, 41, "BT.601 full range")):
        for _ in range(4):
            m.finish(R["INT_FRDONE"])      # the jobs ahead of it, on the same buffer
        nw = len(m.writes)
        ret = yuv9(flags=fl)
        for _ in range(4):
            m.finish(R["INT_FRDONE"])
        m.hub[R["HUB_INT_STS"]] = m.hub.get(R["HUB_INT_STS"], 0) | 2   # the TFU finishes (V3D_HUB_INT_TFUC)
        m.irq()
        for _ in range(4):
            m.finish(R["INT_FRDONE"])
        icfg = [v for (o, v) in m.writes[nw:] if o == 0x408]
        iia = [v for (o, v) in m.writes[nw:] if o == 0x40c]
        ica = [v for (o, v) in m.writes[nw:] if o == 0x410]
        ios = [v for (o, v) in m.writes[nw:] if o == 0x420]
        check(ret == 0 and icfg == [(3 << 18) | (tt << 9) | 1] and iia and ica == [iia[0] + 640 * 480]
              and ios == [(480 << 16) | 640],
              "(0.64) NV12 %s: a TFU job, format 3, type %d, CbCr at Y + 640x480: %s" % (name, tt, [hex(x) for x in icfg]))
    # (0.65) the TFU's two-plane input steps its rows by the width (IIS ignored), so a
    # picture narrower than its pitch is converted pitch wide (IOS) and shown at its width
    for _ in range(4):
        m.finish(R["INT_FRDONE"])
    nw = len(m.writes)
    ret = yuv9(pitch=640, w=426, hh=240)
    for _ in range(4):
        m.finish(R["INT_FRDONE"])
    m.hub[R["HUB_INT_STS"]] = m.hub.get(R["HUB_INT_STS"], 0) | 2
    m.irq()
    ios = [v for (o, v) in m.writes[nw:] if o == 0x420]
    check(ret == 0 and ios == [(240 << 16) | 640], "(0.65) NV12 426 wide, pitch 640: the TFU converts 640 a row: %s" % [hex(x) for x in ios])
    check(yuv9(layout=10, pitch=736, uv=480 * 128) == -22, "(0.65) SAND128 (layout 10): -EINVAL (the TFU reads it byte-reversed)")
    check(yuv9(pitch=4098, w=640) == -22, "(0.65) a pitch over 4096: -EINVAL")
    check(yuv9(flags=64 | 128) == -95, "(0.64) NV12 BT.709 full range: -EOPNOTSUPP")
    check(yuv9(fmt=0x32315559) == -22, "(0.64) I420 (YU12): -EINVAL, the TFU reads two planes only")
    check(yuv9(size=64) == -22, "(0.64) a YUV present needs the 72-byte block")
    check(yuv9(uv=640 * 480 * 4) == -22, "(0.64) the CbCr plane outside the buffer: -EINVAL")
    check(yuv9(pitch=639) == -22, "(0.64) an odd pitch: -EINVAL")
    check(yuv9(layout=1) == -22, "(0.64) NV12 in a tiled layout: -EINVAL")
    check(yuv9(uv=640 * 480 + 4) == -22, "(0.64) a CbCr plane not 16-byte aligned: -EINVAL")
    m.screen_da_flags = 1 << 4                            # cacheable
    nw = len(m.writes)
    check(yuv9() == -16 and not [v for (o, v) in m.writes[nw:] if o == 0x408],
          "(0.66) a screen the CPU caches: -EBUSY before the conversion, not after")
    m.screen_da_flags = 1 << 5 | 1 << 4
    nw = len(m.writes)
    check(yuv9(count=0) == 0 and not [v for (o, v) in m.writes[nw:] if o == 0x408],
          "(0.64) a YUV check without rectangles: 0, and no TFU job")
    # (0.62) -ESTALE: the VDU moves to the other bank
    m.vdu[148] = 0xFE000000 + 7680 * 1080
    check(present9() == -116, "(0.62) reason 9: the screen changed, -ESTALE")
    check(present9() == 0, "(0.62) reason 9: once only, the next draws")
    m.vdu[148] = 0xFE000000
    check(present9(count=0, handle=0, layout=9) == 0, "(0.62) a probe ignores the layout, and isn't stale")
    check(present9() == 0, "(0.62) after a probe noted the screen, drawing isn't stale")
    check(present9(pitch2=4) == -22, "(0.61) reason 9: pitch2 not 0, -EINVAL")
    check(present9(size=40) == -22, "(0.61) reason 9: too short, -EINVAL")
    check(present9(size=48, count=0) == 0, "(0.61) reason 9: 48 bytes is enough")
    check(present9(handle=77) == -2, "(0.61) reason 9: a bad handle, -ENOENT")
    m.output = ""
    mod.command("V3DRender")
    check("Presents:              16 (" in m.output and "refused:" in m.output,
          "(0.31) *V3DRender shows them:\n%s" % [l for l in m.output.splitlines() if "resent" in l or "refused" in l])
    # (0.42) *V3DRender presents: each asked for, oldest first
    m.output = ""
    check(mod.command("V3DRender", "presents", 1) is None, "(0.42) *V3DRender presents")
    pl = [l.strip() for l in m.output.splitlines()]
    want_first = "1: file %d, handle %d, 640x480, flags 0, result 0, 0 rectangles" % (f, h)
    want_two = ("2: file %d, handle %d, 640x480, flags 0, result 0, 2 rectangles: 640x480 at 0,0 from 0,0; "
                "100x100 at 1900,1070 from 0,0" % (f, h))
    check(pl and pl[0].startswith("Presents asked for: ") and want_first in pl and want_two in pl
          and any(l.startswith("3: ") and "flags 2, result -95" in l for l in pl)
          and any("handle 77" in l and "result -2" in l for l in pl),
          "(0.42) the presents listed:\n%s" % "\n".join(pl[:6]))
    # (0.42) the firmware's view of the ARM
    m.throttled = 0x50005
    m.output = ""
    mod.command("V3DRender")
    check("ARM clock (MHz):       0 (the firmware's most: 0); measured 1799" in m.output
          or "; measured 1799" in m.output, "(0.42) the measured ARM clock")
    check("Temperature (C):       47 (the firmware throttles at 85); throttling now: under-voltage throttled; "
          "since start-up: under-voltage throttled" in m.output,
          "(0.42) temperature and throttling:\n%s" % [l for l in m.output.splitlines() if "emperature" in l or "ARM" in l])
    m.throttled = 0
    m.output = ""
    mod.command("V3DRender")
    check("throttling now: none; since start-up: none" in m.output, "(0.42) no throttling: none")
    mod.swi(2, {0: f})                                    # the last program: PRESENT's file goes
    m.output = ""
    mod.command("V3DRender")
    check("Files open:            0" in m.output, "(0.31) no files left open")
    err = mod.finalise()
    check(err is None and not m.areas, "(0.31) finalised")


def test_038_scale(data):
    """(0.38) The scaled present through the module: a compute job per
    rectangle with the scaling program, its uniforms and records, then the
    cache clean that ends it"""
    import re
    FS = 0x3E000000
    m = Pi4()
    m.vdu = {0: 0, 3: 0xFFFFFFFF, 9: 5, 6: 7680, 11: 1919, 12: 1079, 148: 0xFE000000,
             0x94: 0xFE000000, 0x95: 0xFE000000, 0x96: 7680 * 1080}
    m.fs = (FS, 16 << 20)
    m.screen_map = (0xFE000000, FS, 16 << 20)
    m.screen_flags = 0
    m.screen_da_flags = 1 << 5 | 1 << 4
    mod = Module(m, data, 0x20010000)
    check(initialise(mod, "NoWFI") is None, "(0.38) loads")
    mod.command("V3DRender", "scale compute", 2)     # (0.40) 0.38's way
    out, e = mod.swi(1, {0: 0})
    f = out[0]
    A = SCRATCH + 0x8000

    def io(req, payload):
        m.uc.mem_write(A, payload)
        o, e2 = mod.swi(3, {0: f, 1: req, 2: A})
        check(e2 is None, "ioctl raised no error: %s" % e2)
        return o[0] - (1 << 32) if o[0] & 0x80000000 else o[0]
    m.uc.mem_write(A, struct.pack("<IIII", 320 * 200 * 4, 0, 0, 0))
    mod.swi(3, {0: f, 1: R["IOCTL_CREATE_BO"], 2: A})
    _, _, h, off = struct.unpack("<IIII", bytes(m.uc.mem_read(A, 16)))
    RECTS = A + 0x200
    m.uc.mem_write(RECTS, struct.pack("<12i", 100, 50, 640, 400, 0, 0, 1900, 1070, 100, 100, 0, 0))

    def present(flags=9, count=1, sw=640, sh=400, ph=200):
        return io(R["IOCTL_PRESENT"], struct.pack("<8IQIIII", h, 0x34324241, flags, 320, 200, ph,
                                                     count, 0, RECTS, 0, 0, sw, sh))
    check(present(count=0) == 0, "(0.38) offered: a check with SCALE")
    check(present(flags=8, count=0) == -22, "(0.38) SCALE needs a UIF source")
    check(present(flags=1 | 16, count=0) == -22, "(0.38) LINEAR needs SCALE")
    check(present(ph=200 + 16 * 8, count=0) == -22, "(0.38) UB_PAD over 15: -EINVAL")
    n = len(m.started)
    check(present(flags=9 | 16, count=2) == 0, "(0.38) a scaled present, bilinear, two rectangles")
    jobs = [s for s in m.started[n:] if s[0] == "csd"]
    check(len(jobs) == 1, "(0.38) the first rectangle's compute job started: %s" % jobs)
    cfg = jobs[0][1:]
    rows = int(re.search(r"#define V3D_SCALE_ROWS (\d+)", open("core/v3d_scale_prog.h").read()).group(1))
    gy = (400 + rows - 1) // rows
    check(cfg[0] == 40 << 16 and cfg[1] == gy << 16 and cfg[2] == 1 << 16 and cfg[3] == (15 << 8 | 14 << 12 | 16)
          and cfg[4] == 40 * gy - 1 and cfg[5] & 7 == 6,
          "(0.38) its dispatch (16 across, %d rows down each): %s" % (rows, [hex(c) for c in cfg]))
    area = [a for a in m.areas.values() if a["name"] == "V3DRender buffers"][0]
    words = [int(w, 16) for w in re.findall(r"0x([0-9a-f]{16})ull", open("core/v3d_scale_prog.h").read())]
    code = struct.unpack("<%dQ" % len(words), bytes(m.uc.mem_read(area["base"] + (cfg[5] & ~7), 8 * len(words))))
    check(list(code) == words and len(words) > 40, "(0.38) the program in its buffer (%d instructions)" % len(words))
    nu = 16 + 3 * rows
    u = struct.unpack("<%dI" % nu, bytes(m.uc.mem_read(area["base"] + cfg[6], 4 * nu)))
    groups = ((((cfg[6] - 128) | 3, cfg[6] - 64) * 4 + (0xFFFFFFFF,) * 4) * (rows // 4))
    check(u[0] == 639 and u[1] == 399 and u[2] == 0 and u[3] == 0 and u[4] == 0x3ACCCCCD and u[5] == 0x3B23D70A
          and u[7] == 7680 and u[8] == 2 and u[9:12] == (0x437F0000,) * 3 and u[12:15] == (0, 8, 16)
          and u[15] == 0xFF000000 and u[6] % 4 == 0 and u[16:] == groups,
          "(0.38) its uniforms: %s" % [hex(x) for x in u])
    tsr = bytes(m.uc.mem_read(area["base"] + cfg[6] - 128, 24))
    smp = bytes(m.uc.mem_read(area["base"] + cfg[6] - 64, 24))
    t = int.from_bytes(tsr, "little")
    sm = int.from_bytes(smp, "little")
    check(t & 0xFFFFFFFF == off and (t >> 58) & 0x3FFF == 320 and (t >> 72) & 0x3FFF == 200
          and (t >> 100) & 0x7F == 4 and (t >> 134) & 1 and not (t >> 132) & 1 and (t >> 128) & 15 == 0,
          "(0.38) the texture record: %s" % tsr.hex())
    check(sm & 7 == 4 and (sm >> 48) & 0x1FF == 0o111, "(0.38) the sampler: bilinear, clamped: %s" % smp.hex())
    m.finish(R["INT_CSDDONE"])
    jobs = [s for s in m.started[n:] if s[0] == "csd"]
    gy = (10 + rows - 1) // rows
    check(len(jobs) == 2 and jobs[1][1] == 2 << 16 and jobs[1][2] == gy << 16 and jobs[1][5] == 2 * gy - 1,
          "(0.38) then the clipped one (20x10: two workgroups across, %d down): %s" % (gy, jobs))
    m.finish(R["INT_CSDDONE"])
    m.output = ""
    mod.command("V3DRender")
    check("1 scaled, 0 rectangles drawn, scaling by compute)" in m.output, "(0.38) *V3DRender counts it:\n%s" % [l for l in m.output.splitlines() if "resent" in l])
    mod.swi(2, {0: f})
    err = mod.finalise()
    check(err is None and not m.areas, "(0.38) finalised")


def test_040_draw(data):
    """(0.40) The scaled present drawn: a bin job and a render job per
    rectangle, the shaders in their buffer, the bin list's draw, its
    shader record and vertices, the store to the screen"""
    import re
    FS = 0x3E000000
    m = Pi4()
    m.vdu = {0: 0, 3: 0xFFFFFFFF, 9: 5, 6: 7680, 11: 1919, 12: 1079, 148: 0xFE000000,
             0x94: 0xFE000000, 0x95: 0xFE000000, 0x96: 7680 * 1080}
    m.fs = (FS, 16 << 20)
    m.screen_map = (0xFE000000, FS, 16 << 20)
    m.screen_flags = 0
    m.screen_da_flags = 1 << 5 | 1 << 4
    mod = Module(m, data, 0x20010000)
    check(initialise(mod, "NoWFI") is None, "(0.40) loads")
    mod.command("V3DRender", "scale draw", 2)        # (0.40: compute is the default)
    out, e = mod.swi(1, {0: 0})
    f = out[0]
    A = SCRATCH + 0x8000

    def io(req, payload):
        m.uc.mem_write(A, payload)
        o, e2 = mod.swi(3, {0: f, 1: req, 2: A})
        return o[0] - (1 << 32) if o[0] & 0x80000000 else o[0]
    m.uc.mem_write(A, struct.pack("<IIII", 320 * 200 * 4, 0, 0, 0))
    mod.swi(3, {0: f, 1: R["IOCTL_CREATE_BO"], 2: A})
    _, _, h, off = struct.unpack("<IIII", bytes(m.uc.mem_read(A, 16)))
    RECTS = A + 0x200
    m.uc.mem_write(RECTS, struct.pack("<12i", 100, 50, 640, 400, 0, 0, 1900, 1070, 100, 100, 0, 0))
    n = len(m.started)
    check(io(R["IOCTL_PRESENT"], struct.pack("<8IQIIII", h, 0x34324241, 9 | 16, 320, 200, 200,
                                              2, 0, RECTS, 0, 0, 640, 400)) == 0,
          "(0.40) a scaled present, bilinear, two rectangles")
    st = m.started[n:]
    check([s[0] for s in st] == ["bin"], "(0.40) the first rectangle's bin job started: %s" % st)
    area = [a for a in m.areas.values() if a["name"] == "V3DRender buffers"][0]
    base = area["base"]
    bcl = bytes(m.uc.mem_read(base + st[0][1], st[0][2] - st[0][1]))
    ops = []
    i = 0
    L = {119: 2, 120: 9, 19: 1, 92: 5, 6: 1, 107: 9, 96: 4, 108: 9, 110: 9, 111: 9, 109: 9, 83: 2, 87: 5,
         97: 1, 99: 1, 88: 1, 91: 5, 71: 2, 64: 5, 36: 10, 4: 1}
    while i < len(bcl) and bcl[i] in L:
        ops.append(bcl[i])
        i += L[bcl[i]]
    check(i == len(bcl) and ops[0] == 119 and ops[-3:] == [64, 36, 4],
          "(0.40) the bin list: %s" % ops)
    tb = bcl[2:11]
    w = int.from_bytes(tb[5:7], "little") + 1       # (tb[0] is the opcode)
    hh = int.from_bytes(tb[7:9], "little") + 1
    check((w, hh) == (640, 400), "(0.40) the frame is the rectangle: %dx%d" % (w, hh))
    gi = bcl.index(bytes([64]), len(bcl) - 16)
    gw = int.from_bytes(bcl[gi + 1:gi + 5], "little")
    rec = bytes(m.uc.mem_read(base + (gw & ~31), 68))
    check(gw & 31 == 2 and rec[3] == 2, "(0.40) the shader record: two attributes, two varyings")
    code = struct.unpack("<3I", rec[12:16] + rec[20:24] + rec[28:32])
    progs = {}
    for name in ("cs", "vs", "fs"):
        txt = open("core/v3d_draw_prog.h").read().split("v3d_draw_%s[]" % name)[1].split("};")[0]
        progs[name] = [int(x, 16) for x in re.findall(r"0x([0-9a-f]{16})ull", txt)]
    for name, c in zip(("fs", "vs", "cs"), code):
        words = struct.unpack("<%dQ" % len(progs[name]), bytes(m.uc.mem_read(base + (c & ~7), 8 * len(progs[name]))))
        flags = 5 if name == "fs" else 6        # (the fragment shader is four-way threaded)
        check(list(words) == progs[name] and c & 7 == flags, "(0.40) the %s shader in its buffer" % name)
    xy = struct.unpack("<8I", bytes(m.uc.mem_read(base + int.from_bytes(rec[36:40], "little"), 32)))
    stc = struct.unpack("<8f", bytes(m.uc.mem_read(base + int.from_bytes(rec[52:56], "little"), 32)))
    check(xy == (0, 0, 640 << 8, 0, 0, 400 << 8, 640 << 8, 400 << 8), "(0.40) the vertices: %s" % (xy,))
    check(stc == (0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 1.0, 1.0), "(0.40) the texture's corners: %s" % (stc,))
    u = struct.unpack("<2I", bytes(m.uc.mem_read(base + int.from_bytes(rec[16:20], "little"), 8)))
    tsr = int.from_bytes(bytes(m.uc.mem_read(base + (u[0] & ~31), 24)), "little")
    check(u[0] & 3 == 3 and tsr & 0xFFFFFFFF == off and (tsr >> 100) & 0x7F == 4,
          "(0.40) the lookup's records: %s" % [hex(x) for x in u])
    m.finish(R["INT_FLDONE"])
    st = m.started[n:]
    check([s[0] for s in st] == ["bin", "render"], "(0.40) then its render job: %s" % st)
    rcl = bytes(m.uc.mem_read(base + st[1][1], st[1][2] - st[1][1]))
    check(rcl[0] == 121 and rcl[-1] == 13 and bytes([20]) in rcl, "(0.40) the render list")
    gi = rcl.index(bytes([20]), 60)
    gen0 = int.from_bytes(rcl[gi + 1:gi + 5], "little")
    gen = bytes(m.uc.mem_read(base + gen0, 40))
    si = gen.index(bytes([29]))
    sg = int.from_bytes(gen[si + 1:si + 9], "little")
    dst = int.from_bytes(gen[si + 9:si + 13], "little")
    scr = [a for a in m.areas.values()]
    check((sg >> 12) & 63 == 27 and (sg >> 28) & 0xFFFFF == 7680 and (sg >> 4) & 7 == 0,
          "(0.40) the store: RGBA8, raster, the screen's stride: %x" % sg)
    m.finish(R["INT_FRDONE"])
    st = m.started[n:]
    check([s[0] for s in st] == ["bin", "render", "bin"], "(0.40) the next rectangle's bin job after it: %s" % st)
    m.finish(R["INT_FLDONE"])
    m.finish(R["INT_FRDONE"])
    m.output = ""
    mod.command("V3DRender")
    check("1 scaled, 2 rectangles drawn, scaling by drawing)" in m.output,
          "(0.40) *V3DRender counts them: %s" % [l for l in m.output.splitlines() if "resent" in l])
    mod.command("V3DRender", "scale bad", 2)
    mod.swi(2, {0: f})
    check(mod.finalise() is None and not m.areas, "(0.40) finalised")


def test_035_first_use(data):
    """(0.35) The GPU's memory and interrupt are taken on first use, not at
    load (Early: at load); FreeOnly takes only free pages"""
    def bits(m):
        names = [a["name"] for a in m.areas.values()]
        return "V3DRender buffers" in names, "V3DRender page table" in names, m.vector is not None
    m = Pi4()
    mod = Module(m, data, 0x20010000)
    check(initialise(mod, "NoWFI", early=False) is None, "(0.35) loads")
    check(bits(m) == (False, False, False), "(0.35) nothing taken at load: %s" % (bits(m),))
    steps = [v for n, v in getattr(m, "var_log", []) if n == "V3DRender$Step"]
    check(steps == ["1 checks", "2 map", "3 power", "4 probe", "8 RISC3D", "ready"],
          "(0.35) start-up stops at the probe: %s" % steps)
    out, e = mod.swi(0, {})
    check(e is None and out[4] == 1 << 30 and out[5] == 0, "(0.35) Info: 1 GB to be asked for, none used")
    m.output = ""
    mod.command("V3DRender")
    check("none yet: taken when a program first uses the GPU (up to 1048576)" in m.output
          and "Page table" not in m.output and "Files open:            0" in m.output
          and "hang" not in m.output and "refused" not in m.output,
          "(0.35) *V3DRender says so:\n%s" % m.output[:600])
    m.output = ""
    mod.command("V3DReset")
    check("nothing to reset" in m.output, "(0.35) *V3DReset before first use: %s" % m.output)
    out, e = mod.swi(5, {0: 0, 1: 0x10000})
    check(e is None and out[0] == 0, "(0.35) Debug 0 before first use: no PTE")
    out, e = mod.swi(1, {0: 0})
    check(e is None and bits(m) == (True, True, True), "(0.35) the first open takes them: %s" % (bits(m),))
    steps = [v for n, v in getattr(m, "var_log", []) if n == "V3DRender$Step"]
    check(steps[-4:] == ["5 memory", "6 init", "7 interrupt", "GPU ready"], "(0.35) steps then: %s" % steps)
    f = out[0]
    mod.swi(2, {0: f})
    out, e = mod.swi(1, {0: 0})
    check(e is None and len(m.areas) == 2, "(0.35) taken once (0.55: one piece and the page table)")
    mod.swi(2, {0: out[0]})
    check(mod.finalise() is None and not m.areas and m.vector is None, "(0.35) finalised")

    # desktop 2D turned on: the GPU taken for it
    m = Pi4()
    mod = Module(m, data, 0x20010000)
    initialise(mod, "NoWFI", early=False)
    mod.command("V3DRender", "2D on", 2)
    check(bits(m) == (True, True, True), "(0.35) *V3DRender 2D on takes them: %s" % (bits(m),))
    mod.command("V3DRender", "2D off", 2)
    mod.finalise()

    # never used: finalised with nothing to give back
    m = Pi4()
    mod = Module(m, data, 0x20010000)
    initialise(mod, "NoWFI", early=False)
    check(mod.finalise() is None and not m.areas and m.vector is None, "(0.35) never used: finalised")

    # FreeOnly: pages in use above 1 GB are passed over
    GBP = GB >> 12
    for free_only in (False, True):
        m = Pi4()
        m.used_pages = set(range(GBP, GBP + 300))         # another module's pages
        mod = Module(m, data, 0x20010000)
        initialise(mod, "NoWFI" + (" FreeOnly" if free_only else " MovePages"), early=False)
        out, e = mod.swi(1, {0: 0})
        claimed = [pa >> 12 for a in m.areas.values() for pa in a["claimed"].values()]
        hit = [p for p in claimed if p in m.used_pages]
        if free_only:
            check(e is None and claimed and not hit and getattr(m, "free_asks", 0) > 0,
                  "(0.35) FreeOnly: no page in use claimed (%d claimed, %d in use)" % (len(claimed), len(hit)))
            m.output = ""
            mod.command("V3DRender")
            check("Free pages only: runs passed over (in use): " in m.output and "passed over (in use): 0\n" not in m.output,
                  "(0.35) FreeOnly's count shown")
        else:
            check(e is None and hit and not getattr(m, "free_asks", 0),
                  "(0.35) with MovePages (0.50) the pages in use are asked for (%d), as before" % len(hit))
        mod.swi(2, {0: out[0]})
        mod.finalise()

    # (0.54) no free 4 MB anywhere (every page RISC OS recommends is in
    # use): the page table is still made, by letting pages be moved, once
    m = Pi4()
    m.used_pages = range(0, 1 << 21)
    m.honour_range = False                  # (ranges from below 1 GB as the search moves on)
    mod = Module(m, data, 0x20010000)
    initialise(mod, "NoWFI", early=False)
    out, e = mod.swi(1, {0: 0})
    m.output = ""
    mod.command("V3DRender")
    check(e is None and "pages in use were moved to make it" in m.output,
          "(0.54) no free 4 MB: the page table moves pages in use rather than fail (%s)" % (e,))
    claimed = [pa >> 12 for a in m.areas.values() for pa in a["claimed"].values()]
    check(any(p in m.used_pages for p in claimed), "(0.54) a page in use was asked for, for the page table")
    if e is None:
        mod.swi(2, {0: out[0]})
    mod.finalise()


def test_036_closedown(data):
    """(0.36) Service_WimpCloseDown closes a task's files only when it
    ends (r0 = 0), not when it starts a program within itself"""
    m = Pi4()
    m.task = 0x4A3B0001
    mod = Module(m, data, 0x20010000)
    check(initialise(mod, "NoWFI") is None, "(0.36) loads")
    out, e = mod.swi(1, {0: 0})
    check(e is None, "(0.36) a task's file")
    files = lambda: mod.swi(0, {})[0][6]
    m.call(mod.base + mod.service, {0: 1, 1: 0x53, 2: m.task, 12: m.pw})
    check(files() == 1, "(0.36) the task starting a program within itself: its file stays")
    m.call(mod.base + mod.service, {0: 0, 1: 0x53, 2: 0x99990002, 12: m.pw})
    check(files() == 1, "(0.36) another task ending: its file stays")
    m.call(mod.base + mod.service, {0: 0, 1: 0x53, 2: m.task, 12: m.pw})
    check(files() == 0, "(0.36) the task ending: its file closed")
    mod.finalise()


def test_domain_first(data):
    """(0.20) the firmware's V3D power domain is turned on before any V3D
    register is read: a CM4 aborted at start-up, most likely from the
    IDENT0 read on a V3D whose domain was off (reset released, gates open)"""
    m = Pi4()
    m.strict_domain = True
    m.domain = 0
    m.grafx = 0x40                                   # PM_V3DRSTN: reset released
    m.asb = {0x11008: 0, 0x1100C: 0}                 # gates open
    mod = Module(m, data, 0x20010000)
    err = initialise(mod, "NoWFI")
    check(getattr(m, "read_while_off", 0) == 0, "no V3D register read while its domain was off (%d)"
          % getattr(m, "read_while_off", 0))
    check(getattr(m, "domain_sets", [None])[0] == 1, "the domain turned on first (%s)" % getattr(m, "domain_sets", None))
    check(err is None, "loads (%s)" % err)
    steps = [v for n, v in getattr(m, "var_log", []) if n == "V3DRender$Step"]
    check(steps == ["1 checks", "2 map", "3 power", "4 probe", "5 memory", "6 init", "7 interrupt",
                    "GPU ready", "8 RISC3D", "ready"], "(0.24) V3DRender$Step follows start-up: %s" % steps)
    if err is None:
        # (0.22) an MMU error's client is named (0.21 printed through an
        # unrelocated pointer table, and aborted in OS_Write0 on the Pi)
        m.hub[R["HUB_INT_STS"]] = R["HUB_INT_MMU_PTI"]
        m.hub[R["MMU_VIO_ID"]] = 3 << 5
        m.hub[R["MMU_VIO_ADDR"]] = 0x1234
        m.irq()
        m.hub[R["HUB_INT_STS"]] = 0
        m.output = ""
        mod.command("V3DRender")
        check("MMU errors:            1" in m.output and "last: client TLB, page address &00001234" in m.output,
              "the MMU error's client is named: %s" % [l for l in m.output.splitlines() if "client" in l])
        mod.finalise()


def test_start_fails_part_way(data):
    """(0.24) start-up failing after the device is set up (no buffer area):
    an error, no v3d_fini on a half-made device, nothing claimed, and
    V3DRender$Step says where"""
    m = Pi4()
    m.pmp_fail = True
    mod = Module(m, data, 0x20010000)
    err = initialise(mod, "NoWFI")
    steps = [v for n, v in getattr(m, "var_log", []) if n == "V3DRender$Step"]
    check(err is not None and steps[-1:] == ["5 memory"], "fails at step 5: %s (%s)" % (steps[-1:], err))
    check(getattr(m, "vector", None) is None and not m.areas, "nothing left claimed")

def test_030_clamp(data):
    """(0.30) the 128 MB clamp lifted for V3DRender's area and put back;
    the area's real size used"""
    m = Pi4()
    mod = Module(m, data, 0x20010000)
    check(initialise(mod, "NoWFI") is None, "loads")
    bo = [a for a in m.areas.values() if a["name"] == "V3DRender buffers"][0]
    check(bo["got"] == 64 << 20, "(0.55) the buffer area's first piece is the 64 MB asked for (%x)" % bo["got"])
    check(m.da_clamps[1] == 0x8000000 and (0, 0xFFFFFFFF, 0) != m.clamp_calls[0]
          and m.clamp_calls[0][1] == 0xFFFFFFFF and m.clamp_calls[-1][1] == 0x8000000,
          "(0.30) the clamp lifted, then put back (%s)" % m.clamp_calls)
    m.output = ""
    mod.command("V3DRender")
    check("Buffer memory (KB):    up to 1048576; address space taken now 65536 in 1 piece\n" in m.output.replace("\r", "")
          and "buffers (BOs):" in m.output and "of 1023 (grows to 65535)" in m.output,
          "(0.30) *V3DRender: the area and the BO table")
    mod.finalise(0)
    # a clamp it can't lift (an older OS): it uses what it got, and says so
    m = Pi4()
    m.da_clamps = [0xFFFFFFFF, 0x2000000, 0xFFFFF000]
    real_swi = m.dynamic_area
    def no8(number, r, out):
        if r[0] == 8:
            return m._fail(number, 0x1E6, "Unknown dynamic area reason")
        return real_swi(number, r, out)
    m.dynamic_area = no8
    mod = Module(m, data, 0x20010000)
    check(initialise(mod, "NoWFI") is None, "loads with a 32 MB clamp")
    m.output = ""
    mod.command("V3DRender")
    check("Buffer memory (KB):    up to 1048576; address space taken now 32768 in 1 piece (RISC OS gave less than the 65536 asked for)" in m.output,
          "(0.30) *V3DRender says the area is smaller than asked (%s)"
          % [l for l in m.output.splitlines() if "Buffer memory" in l])
    o, e = mod.swi(0, {})
    check(e is None and o[4] == 1 << 30, "(0.39) Info r4: the most it may grow to")
    mod.finalise(0)


def test_039_grow(data):
    """(0.39) the buffer area grows in 128 MB pieces as BOs need them, up
    to V3DRender$Size (read again at first use); BOs never cross pieces;
    empty pieces go back when no program has the GPU open; and the
    alignment that no longer strands space"""
    m = Pi4()
    mod = Module(m, data, 0x20010000)
    check(initialise(mod, "NoWFI Piece 16", early=False) is None, "(0.39) loads")
    m.vars = {"V3DRender$Size": "48"}          # set after load, before first use
    out, e = mod.swi(1, {0: 0})
    f = out[0]
    check(e is None, "(0.39) first use")
    o, e = mod.swi(0, {})
    check(o[4] == 48 << 20, "(0.39) V3DRender$Size read at first use: %d MB" % (o[4] >> 20))
    names = sorted(a["name"] for a in m.areas.values() if a["name"].startswith("V3DRender buffers"))
    check(names == ["V3DRender buffers"],
          "(0.55) one piece to start (0.43-0.54: two): %s" % names)
    A = SCRATCH + 0x8000

    def ioctl(req, payload):
        m.uc.mem_write(A, payload)
        out, e = mod.swi(3, {0: f, 1: req, 2: A})
        res = out[0] - (1 << 32) if out[0] & 0x80000000 else out[0]
        return res, bytes(m.uc.mem_read(A, len(payload)))

    handles = []
    offsets = []
    for i in range(3):                          # 3 x 12 MB: a 16 MB piece each
        ret, b = ioctl(R["IOCTL_CREATE_BO"], struct.pack("<IIII", 12 << 20, 0, 0, 0))
        _, _, h, off = struct.unpack("<IIII", b)
        check(ret == 0, "(0.39) a 12 MB BO (%d): %d" % (i, ret))
        handles.append(h)
        offsets.append(off)
    pieces = [o >> 24 for o in offsets]
    check(sorted(pieces) == [0, 1, 2] and all((o >> 24) == ((o + (12 << 20) - 1) >> 24) for o in offsets),
          "(0.39) each in its own piece, none across: %s" % [hex(o) for o in offsets])
    names = sorted(a["name"] for a in m.areas.values() if a["name"].startswith("V3DRender buffers"))
    check(names == ["V3DRender buffers", "V3DRender buffers 2", "V3DRender buffers 3"],
          "(0.39) pieces made as needed: %s" % names)
    ret, b = ioctl(R["IOCTL_CREATE_BO"], struct.pack("<IIII", 12 << 20, 0, 0, 0))
    check(ret != 0, "(0.39) a fourth: refused, the area is at its 48 MB")
    ret, b = ioctl(R["IOCTL_CREATE_BO"], struct.pack("<IIII", 20 << 20, 0, 0, 0))
    check(ret != 0, "(0.39) a BO bigger than a piece: refused")
    # a BO's CPU address is in its piece
    ret, b = ioctl(R["IOCTL_MMAP_BO"], struct.pack("<IIQ", handles[1], 0, 0))
    addr = struct.unpack("<IIQ", b)[2]
    p2 = [a for a in m.areas.values() if a["name"] == "V3DRender buffers 2"][0]
    check(ret == 0 and p2["base"] <= addr < p2["base"] + (16 << 20), "(0.39) MMAP_BO: in its piece")
    m.output = ""
    mod.command("V3DRender")
    txt = m.output.replace("\r", "")
    check("up to 49152; address space taken now 49152 in 3 pieces (2 added as buffers needed them, 0 given back)" in txt,
          "(0.39) *V3DRender: the pieces: %s" % [l for l in txt.splitlines() if "Buffer memory" in l])
    check("    file " in txt and ": 36864 KB" in txt, "(0.39) *V3DRender: each file's buffers: %s"
          % [l for l in txt.splitlines() if l.startswith("    file")])
    check("\n\r" not in m.output and "\r\n" in m.output, "(0.39) lines end CR LF")
    for h in handles:
        ioctl(R["IOCTL_GEM_CLOSE"], struct.pack("<II", h, 0))
    names = sorted(a["name"] for a in m.areas.values() if a["name"].startswith("V3DRender buffers"))
    check(len(names) == 3, "(0.39) pieces kept while a program has the GPU open")
    mod.swi(2, {0: f})
    names = sorted(a["name"] for a in m.areas.values() if a["name"].startswith("V3DRender buffers"))
    check(names == ["V3DRender buffers"],
          "(0.55) empty pieces after the first given back with the last program: %s" % names)
    mod.finalise(0)
    check(not [a for a in m.areas.values() if a["name"].startswith("V3DRender")], "(0.39) all gone at the end")


def test_043_area_room(data):
    """(0.43) a piece that can't be made at its size is tried at half, down
    to 16 MB; when none can be made it's logged once, counted, shown, and
    not tried again for a second"""
    m = Pi4()
    mod = Module(m, data, 0x20010000)
    check(initialise(mod, "NoWFI Piece 32 Size 128 Log $.V3DLog", early=False) is None, "(0.43) loads")
    out, e = mod.swi(1, {0: 0})
    f = out[0]
    A = SCRATCH + 0x8000

    def ioctl(req, payload):
        m.uc.mem_write(A, payload)
        out, e = mod.swi(3, {0: f, 1: req, 2: A})
        res = out[0] - (1 << 32) if out[0] & 0x80000000 else out[0]
        return res, bytes(m.uc.mem_read(A, len(payload)))

    def bo(mb):
        ret, b = ioctl(R["IOCTL_CREATE_BO"], struct.pack("<IIII", mb << 20, 0, 0, 0))
        return ret, struct.unpack("<IIII", b)[3]

    def pieces():
        return sorted((a["name"], a["pages"]) for a in m.areas.values() if a["name"].startswith("V3DRender buffers"))

    check([p for _, p in pieces()] == [8192], "(0.55) one 32 MB piece at first use: %s" % pieces())
    check(bo(20)[0] == 0 and bo(20)[0] == 0, "(0.43) one BO in each")
    m.da_room = 16 << 20                        # only 16 MB of address space left
    ret, off = bo(14)
    check(ret == 0 and (off >> 25) == 2 and ("V3DRender buffers 3", 4096) in pieces(),
          "(0.43) the third piece made at 16 MB: %d %x %s" % (ret, off, pieces()))
    m.da_room = 0                               # none at all
    m.da_refused = 0
    check(bo(14)[0] != 0, "(0.43) then a BO with nowhere to go is refused")
    tried = m.da_refused
    check(tried == 2, "(0.43) the fourth piece tried at 32 and 16 MB: %d" % tried)
    check(bo(14)[0] != 0 and m.da_refused == tried, "(0.43) not tried again within a second")
    m.output = ""
    mod.command("V3DRender")
    check("; 1 times RISC OS wouldn't make another piece" in m.output,
          "(0.43) *V3DRender says so: %s" % [l for l in m.output.splitlines() if "Buffer memory" in l])
    check("Buffer area: RISC OS wouldn't make another piece, even of 16 MB" in m.output, "(0.43) and its log has it")
    m.time += 200
    check(bo(14)[0] != 0 and m.da_refused == 2 * tried, "(0.43) tried again after a second")
    m.output = ""
    mod.command("V3DRender")
    check(m.output.count("Buffer area: RISC OS wouldn't make another piece") == 1
          and "; 2 times RISC OS wouldn't make another piece" in m.output, "(0.43) counted twice, logged once")
    m.da_room = 1 << 40
    m.time += 200
    check(bo(14)[0] == 0, "(0.43) with room again, the fourth piece is made")
    mod.swi(2, {0: f})
    mod.finalise(0)


def test_041_claims(data):
    """(0.41) claims 64 pages a call and small buffers on named pages by
    default (0.39's way); *V3DRender claim batch|small; trace to the log"""
    m = Pi4()
    mod = Module(m, data, 0x20010000)
    check(initialise(mod, "NoWFI Log $.V3DLog") is None, "(0.41) loads")
    out, e = mod.swi(1, {0: 0})
    f = out[0]
    A = SCRATCH + 0x8000

    def ioctl(req, payload):
        m.uc.mem_write(A, payload)
        out, e = mod.swi(3, {0: f, 1: req, 2: A})
        res = out[0] - (1 << 32) if out[0] & 0x80000000 else out[0]
        return res, bytes(m.uc.mem_read(A, len(payload)))

    def bo(size):
        m.claim_calls = []
        ret, b = ioctl(R["IOCTL_CREATE_BO"], struct.pack("<IIII", size, 0, 0, 0))
        return ret, struct.unpack("<IIII", b)[2], list(m.claim_calls)

    m.output = ""
    mod.command("V3DRender")
    check("claims of up to 64 pages a call, small off)" not in m.output
          and "claims of up to 64 pages a call, small off" in m.output,
          "(0.41) *V3DRender: 64 pages a call, small off by default")
    def kernel_pages():
        return sum(len(a.get("any_idx", ())) for a in m.areas.values())

    m.kernel_high = True                    # even with the kernel's pages above 1 GB
    k0 = kernel_pages()
    ret, h, calls = bo(8192)
    check(ret == 0 and calls == [2] and kernel_pages() == k0,
          "(0.41) a small BO takes named pages by default: %s" % calls)
    ret, h, calls = bo(300 * 4096)
    check(ret == 0 and calls and max(calls) == 64, "(0.41) 64 pages a call: %s" % calls)
    check(mod.command("V3DRender", "claim batch 1024", 4) is None, "(0.41) claim batch 1024")
    ret, h, calls = bo(300 * 4096)
    check(ret == 0 and max(calls) > 64, "(0.41) then more a call: %s" % calls)
    mod.command("V3DRender", "claim batch 0", 4)
    m.output = ""
    mod.command("V3DRender")
    check("claims of up to 1 pages a call" in m.output, "(0.41) claim batch 0 means 1")
    mod.command("V3DRender", "claim batch 64", 4)
    check(mod.command("V3DRender", "claim small on", 3) is None, "(0.41) claim small on")
    k0 = kernel_pages()
    ret, h, calls = bo(8192)
    check(ret == 0 and kernel_pages() == k0 + 2,
          "(0.41) then a small BO takes the kernel's pages above 1 GB")
    check(mod.command("V3DRender", "claim nonsense", 3) is not None, "(0.41) a bad claim command is refused")
    m.kernel_high = False
    check(mod.command("V3DRender", "trace on", 3) is None, "(0.41) trace on")
    ret, h, calls = bo(40 * 4096)
    log = m.files.get("$.V3DLog", b"").decode("latin-1")
    lines = [l.split(": ", 1)[1] for l in log.splitlines()]
    check("trace on" in lines and "claim 40 " in " ".join(lines) and any(l.startswith("claimed 40 40") for l in lines),
          "(0.41) a traced claim: its start and end in the log: %s" % lines[-4:])
    m.output = ""
    mod.command("V3DRender")
    check(", traced" in m.output, "(0.41) *V3DRender says it's traced")
    mod.command("V3DRender", "trace off", 3)
    n = len(m.files.get("$.V3DLog", b""))
    bo(40 * 4096)
    check("claimed" not in m.files.get("$.V3DLog", b"")[n:].decode("latin-1"),
          "(0.41) trace off: no more claim lines")


def test_048_ahead(data):
    """(0.48) pages claimed ahead, from a ticker and a callback, while no
    program is calling; kept between programs; *V3DRender pool <MB>
    reserve <MB>; claim free on|off"""
    m = Pi4()
    mod = Module(m, data, 0x20010000)
    check(initialise(mod, "NoWFI") is None, "(0.48) loads")
    out, e = mod.swi(1, {0: 0})
    f = out[0]
    check(len(getattr(m, "tickers", [])) == 1 and m.tickers[0][0] == 5, "(0.48) a ticker every 5 cs from first use")
    A = SCRATCH + 0x8000

    def ioctl(req, payload):
        m.uc.mem_write(A, payload)
        out, e = mod.swi(3, {0: f, 1: req, 2: A})
        res = out[0] - (1 << 32) if out[0] & 0x80000000 else out[0]
        return res, bytes(m.uc.mem_read(A, len(payload)))

    def status():
        m.output = ""
        mod.command("V3DRender")
        return m.output

    def ahead_kb():
        s = status()
        i = s.find("claimed ahead: ")
        return s[i:s.find("\n", i)].strip() if i >= 0 else ""

    # (0.48) 32 MB kept and ahead with more than 1.5 GB of RAM; 16 and 8 below
    s0 = status()
    target = 32768 if "up to 32768, kept" in s0 else 8192
    check(("up to 32768, kept" in s0 and "claimed ahead: 32768 KB" in s0)
          or ("up to 16384, kept" in s0 and "claimed ahead: 8192 KB" in s0),
          "(0.48) the defaults by RAM: %s" % [l for l in s0.splitlines() if "kept" in l])
    m.callbacks = []
    m.tick()
    check(not m.callbacks, "(0.48) nothing ahead before a program has called")
    ret, _ = ioctl(R["IOCTL_CREATE_BO"], struct.pack("<IIII", 4096, 0, 0, 0))
    check(ret == 0, "(0.48) a program calls")
    m.tick()
    check(not m.callbacks, "(0.48) not while it's just called")
    m.time += 10
    claims0 = sum(len(a.get("claimed", {})) for a in m.areas.values())
    m.tick()
    check(len(m.callbacks) == 1, "(0.48) quiet for 5 cs: the ticker asks for a callback")
    m.tick()
    check(len(m.callbacks) == 1, "(0.48) and only once while it's pending")
    run_callbacks(m)
    check(ahead_kb().endswith(" KB, 256 KB so far") and ahead_kb().startswith("claimed ahead: " + str(target) + " KB"),
          "(0.48) the callback claimed a chunk ahead: %s" % ahead_kb())
    for _ in range(3):
        m.time += 10
        m.tick()
        run_callbacks(m)
    check(ahead_kb().endswith(" KB, 1024 KB so far"), "(0.48) a chunk a quiet moment: %s" % ahead_kb())
    claimed = sum(len(a.get("claimed", {})) for a in m.areas.values())
    m.claim_calls = []
    ret, b = ioctl(R["IOCTL_CREATE_BO"], struct.pack("<IIII", 61 * 4096, 0, 0, 0))
    check(ret == 0 and not m.claim_calls, "(0.48) the next buffer takes pages claimed ahead: no claim (%s)" % m.claim_calls)
    check("kept between programs too" in status(), "(0.48) *V3DRender says pages are kept between programs")
    check(mod.command("V3DRender", "pool 16 reserve 0", 4) is None, "(0.48) *V3DRender pool 16 reserve 0")
    m.time += 10
    m.callbacks = []
    m.tick()
    check(not m.callbacks and "claimed ahead: 0 KB" in ahead_kb(), "(0.48) then none ahead: %s" % ahead_kb())
    check(mod.command("V3DRender", "pool 16 reserve 4", 4) is None, "(0.48) *V3DRender pool 16 reserve 4")
    check("claimed ahead: 4096 KB" in ahead_kb(), "(0.48) and back: %s" % ahead_kb())
    check(mod.command("V3DRender", "pool 16 reserve", 3) is not None, "(0.48) reserve with no size: refused")
    check(mod.command("V3DRender", "claim free on", 3) is None and "free pages only" in status(),
          "(0.48) *V3DRender claim free on")
    mod.command("V3DRender", "claim free off", 3)
    check("free pages only" not in status() and "moving pages in use" in status(), "(0.48) claim free off")
    mod.command("V3DRender", "claim free on", 3)
    # the last program gone: its pages kept for the next
    mod.swi(2, {0: f})
    s = status()
    i = s.find("kept for reuse (KB): ")
    kept = int(s[i + 21:].split()[0]) if i >= 0 else 0
    check(kept > 0, "(0.48) the last program closed: its pages kept (%d KB)" % kept)
    check(mod.finalise() is None and not getattr(m, "tickers", []), "(0.48) the ticker removed at the end")
    # (0.49) DRM_IOCTL_RISCOS_RESERVE: what a program says it will make
    m = Pi4()
    mod = Module(m, data, 0x20010000)
    check(initialise(mod, "NoWFI") is None, "(0.49) loads")
    out, e = mod.swi(1, {0: 0})
    f = out[0]
    mod.command("V3DRender", "pool 4 reserve 1", 4)  # (so the program's 6 MB is what counts)
    m.claim_calls = []
    ret, b = ioctl(R["IOCTL_RESERVE"], struct.pack("<QII", 6 << 20, 1, 0))
    ready = struct.unpack_from("<I", b, 12)[0]
    check(ret == 0 and ready >= 6 * 1024 and m.claim_calls,
          "(0.49) RESERVE 6 MB with the pool at 4, now: claimed before it returns (%d KB ready)" % ready)
    s = status()
    check("expects 6144 KB" in s and "claimed ahead: 6144 KB" in s,
          "(0.49) *V3DRender shows it: %s" % [l for l in s.splitlines() if "expects" in l or "ahead" in l])
    m.claim_calls = []
    ret, b = ioctl(R["IOCTL_CREATE_BO"], struct.pack("<IIII", 2 << 20, 0, 0, 0))
    check(ret == 0 and not m.claim_calls, "(0.49) a 2 MB buffer then claims nothing")
    check("claimed ahead: 4096 KB" in status(), "(0.49) and it counts against the 6: 4 MB more ahead")
    ret, b = ioctl(R["IOCTL_RESERVE"], struct.pack("<QII", 4096, 4, 0))   # (2 is keep-only since 0.51)
    check(ret != 0, "(0.49) unknown flags refused")
    ret, b = ioctl(R["IOCTL_RESERVE"], struct.pack("<QII", 0, 0, 0))
    check(ret == 0 and "expects" not in status(), "(0.49) withdrawn")
    mod.swi(2, {0: f})
    mod.finalise()
    # a 1 GB Pi: 16 MB kept, 8 ahead
    m = Pi4()
    m.dram_mb = 1024
    mod = Module(m, data, 0x20010000)
    check(initialise(mod, "NoWFI") is None, "(0.48) loads (1 GB)")
    out, e = mod.swi(1, {0: 0})
    m.output = ""
    mod.command("V3DRender")
    check("up to 16384, kept" in m.output and "claimed ahead: 8192 KB" in m.output,
          "(0.48) 1 GB of RAM: 16 MB kept, 8 ahead: %s" % [l for l in m.output.splitlines() if "kept" in l])
    mod.swi(2, {0: out[0]})
    mod.finalise()


def test_027_log_and_options(data):
    """(0.27) the start-up log and the diagnostic load options"""
    # every step in the log, appended, as text
    m = Pi4()
    mod = Module(m, data, 0x20010000)
    err = initialise(mod, "NoWFI Log $.V3DLog")
    log = m.files.get("$.V3DLog", b"").decode("latin-1")
    lines = [l.split(": ", 1)[1] for l in log.splitlines()]
    want = ["1 checks", "2 map", "3 power", "4 probe", "5 memory", "6 init",
            "7 interrupt", "8 RISC3D", "ready"]
    check(err is None and [l for l in lines if l in want] == want,
          "(0.27) every step in the log: %s" % lines)
    check(any(l.startswith("options: NoWFI Early Size 1024 MB; 2048 MB of RAM") for l in lines),
          "(0.27) the options and RAM in the log")
    check(any(l.startswith("HAL_IRQClear at &") for l in lines), "(0.27) HAL_IRQClear's address")
    check("registering with RISC3D" in lines and "registered with RISC3D" in lines,
          "(0.33) the registration in the log")
    check(m.ftypes.get("$.V3DLog") == 0xFFF and log.splitlines()[0].split(" cs  ")[1].startswith("V3DRender 0.66: "),
          "(0.27) a text file, each line timed and versioned")
    # the first interrupt, noted from a callback
    m.finish(R["INT_FRDONE"])
    run_callbacks(m)
    m.finish(R["INT_FRDONE"])
    run_callbacks(m)
    log = m.files["$.V3DLog"].decode("latin-1")
    check(log.count("first GPU interrupt") == 1, "(0.27) the first interrupt noted, once")
    check(any("first GPU interrupt: core &" in l and ", hub &" in l for l in log.splitlines()),
          "(0.34) with the GPU's status: %s" % [l for l in log.splitlines() if "interrupt" in l])
    # (0.33) later events, each logged the first time only
    mod.swi(1, {0: 0})
    mod.swi(1, {0: 0})
    m.call(mod.base + mod.service, {1: 0x4D, 12: m.pw})
    m.call(mod.base + mod.service, {1: 0x46, 12: m.pw})
    m.call(mod.base + mod.service, {1: 0x46, 12: m.pw})
    log = m.files["$.V3DLog"].decode("latin-1")
    check(log.count("first program opening the GPU") == 1 and log.count("first mode change starting") == 1
          and log.count("first mode change done") == 1,
          "(0.33) later events logged once each:\n%s" % log[-400:])
    n = len(log.splitlines())
    mod.finalise(0)
    log = m.files["$.V3DLog"].decode("latin-1")
    check(len(log.splitlines()) == n + 1 and log.splitlines()[-1].endswith(": final"),
          "(0.27) final noted, appended")

    # V3DRender$Log; a start-up that fails says why
    m = Pi4()
    m.pmp_fail = True
    m.vars = {"V3DRender$Log": "RAM::RamDisc0.$.Log"}
    mod = Module(m, data, 0x20010000)
    err = initialise(mod, "NoWFI")
    lines = [l.split(": ", 1)[1] for l in m.files.get("RAM::RamDisc0.$.Log", b"").decode("latin-1").splitlines()]
    check(err is not None and lines[-3] == "5 memory" and lines[-2].startswith("failed: &")
          and lines[-1] == "final (fatal)",
          "(0.27) the failure and its error in the log: %s" % lines[-3:])

    # (0.33) V3DRender$Options when RMLoad gives none (RISC3D's !Boot)
    m = Pi4()
    m.vars = {"V3DRender$Options": "NoIRQ NoRISC3D LowMem Log RAM::RamDisc0.$.Boot"}
    mod = Module(m, data, 0x20010000)
    err = initialise(mod, "")
    lines = [l.split(": ", 1)[1] for l in m.files.get("RAM::RamDisc0.$.Boot", b"").decode("latin-1").splitlines()]
    check(err is None and any(l.startswith("options: NoIRQ NoRISC3D LowMem Size 1024 MB") for l in lines)
          and m.vector is None and not getattr(m, "risc3d", None),
          "(0.33) V3DRender$Options used with no command tail: %s" % lines[:3])
    mod.finalise(0)
    m = Pi4()
    m.vars = {"V3DRender$Options": "NoIRQ"}
    mod = Module(m, data, 0x20010000)
    check(initialise(mod, "NoWFI") is None and m.vector is not None,
          "(0.33) the command tail wins over V3DRender$Options")
    mod.finalise(0)

    # no log asked for: no file
    m = Pi4()
    mod = Module(m, data, 0x20010000)
    check(initialise(mod, "NoWFI") is None and not getattr(m, "files", {}),
          "(0.27) no log unless asked for")
    mod.finalise(0)

    # NoIRQ: no vector, no HAL_IRQEnable; jobs still finish, by polling
    m = Pi4()
    mod = Module(m, data, 0x20010000)
    err = initialise(mod, "NoIRQ NoRISC3D NoWFI")
    steps = [v for n, v in getattr(m, "var_log", []) if n == "V3DRender$Step"]
    check(err is None and m.vector is None and steps[-1] == "ready"
          and "7 interrupt not claimed (NoIRQ): waits poll the GPU" in steps
          and "8 not registered with RISC3D (NoRISC3D)" in steps,
          "(0.27) NoIRQ and NoRISC3D: %s" % steps)
    check(not getattr(m, "risc3d", None), "(0.27) NoRISC3D: RISC3D not called")
    out, e = mod.swi(1, {0: 0})
    f = out[0]
    A = SCRATCH + 0xB000
    def io(req, payload):
        m.uc.mem_write(A, payload)
        o, e2 = mod.swi(3, {0: f, 1: req, 2: A})
        res = o[0] - (1 << 32) if o[0] & 0x80000000 else o[0]
        return res, bytes(m.uc.mem_read(A, len(payload)))
    ret, b = io(R["IOCTL_CREATE_BO"], struct.pack("<IIII", 4096, 0, 0, 0))
    _, _, h, _ = struct.unpack("<IIII", b)
    m.uc.mem_write(A + 0x100, struct.pack("<I", h))
    cl = struct.pack("<9I4xQ4IQ", 0x1000, 0x1040, 0x2000, 0x2040, 0, 0, 0,
                     0x3000, 0x8000, A + 0x100, 1, 0, 0, 0, 0)
    ret2, _ = io(R["IOCTL_SUBMIT_CL"], cl)
    busy, _ = io(R["IOCTL_WAIT_BO"], struct.pack("<IIQ", h, 0, 0))
    m.core[R["CTL_INT_STS"]] = m.core.get(R["CTL_INT_STS"], 0) | R["INT_FLDONE"]   # no interrupt
    io(R["IOCTL_WAIT_BO"], struct.pack("<IIQ", h, 0, 0))
    m.core[R["CTL_INT_STS"]] = m.core.get(R["CTL_INT_STS"], 0) | R["INT_FRDONE"]
    done, _ = io(R["IOCTL_WAIT_BO"], struct.pack("<IIQ", h, 0, 0))
    check(ret == 0 and ret2 == 0 and busy != 0 and done == 0,
          "(0.27) NoIRQ: the job finishes by polling (%d %d %d %d)" % (ret, ret2, busy, done))
    mod.swi(2, {0: f})
    mod.finalise(0)

    # LowMem: nothing asked for above 1 GB
    m = Pi4()
    mod = Module(m, data, 0x20010000)
    check(initialise(mod, "LowMem NoWFI") is None
          and not [x for x in m.mem12 if x[0] & (1 << 9) and x[2] >= GB],
          "(0.27) LowMem: no OS_Memory 12 range above 1 GB")
    mod.finalise(0)

    # whole words: "NoIRQ" alone isn't NoWFI any more
    m = Pi4()
    mod = Module(m, data, 0x20010000)
    initialise(mod, "NoIRQ")
    m.output = ""
    mod.command("V3DRender")
    check("wfi" not in m.output.lower() or "NoWFI" not in m.output, "(0.27) options are whole words")
    mod.finalise(0)


try:
    main()
    test_2d(open(sys.argv[1], "rb").read())
    test_start_fails_part_way(open(sys.argv[1], "rb").read())
    test_domain_first(open(sys.argv[1], "rb").read())
    test_027_log_and_options(open(sys.argv[1], "rb").read())
    test_030_clamp(open(sys.argv[1], "rb").read())
    test_031_present(open(sys.argv[1], "rb").read())
    test_035_first_use(open(sys.argv[1], "rb").read())
    test_036_closedown(open(sys.argv[1], "rb").read())
    test_038_scale(open(sys.argv[1], "rb").read())
    test_039_grow(open(sys.argv[1], "rb").read())
    test_040_draw(open(sys.argv[1], "rb").read())
    test_041_claims(open(sys.argv[1], "rb").read())
    test_048_ahead(open(sys.argv[1], "rb").read())
    test_043_area_room(open(sys.argv[1], "rb").read())
except (EmuError, UcError) as e:
    failures += 1
    print("FAIL:", e, "(after:", last_what[0], ")")
print("%d checks, %d failed" % (checks, failures))
sys.exit(1 if failures else 0)
