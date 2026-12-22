/* jobhost.c: runs the kit's V3DJob on the build machine, against
   V3DRender's core and a simulated GPU that carries out the frames it
   sends: a render job reads its control list back out of the buffer
   memory (GPU address = offset), finds the image's size, clear colour
   and store (address, stride, format) and writes the pixels, as the V3D
   would for a frame that only clears. A bin job that starts with "wait
   on semaphore" never finishes, so the hang test exercises the reset.

   SPDX-License-Identifier: GPL-2.0-or-later
   Copyright (c) 2026 Andrew Youll */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "v3d.h"
#include "v3d_regs.h"
#include "v3djob.h"
#include "tiling.h"
#include "csd_prog.h"

static uint32_t regs[V3D_NBANKS][0x4000 / 4];
static int busy[V3D_HW_QUEUES], hung, csd_hung, oom_pending;
static uint32_t time_cs = 1000, resets;
static uint8_t *area;
static const uint32_t area_pages = 16384;	/* 64 MB */
static uint32_t pt[1 << 20];
static struct v3d_dev *dev;

uint32_t v3d_rd (struct v3d_dev *v, int b, uint32_t o) { (void) v; return regs[b][o / 4]; }
uint64_t plat_page_pa (struct v3d_dev *v, uint32_t p) { (void) v; return 0x100000000ull + p * 4096ull; }
int plat_pages_claim (struct v3d_dev *v, uint32_t f, uint32_t n, int c) { (void) v; (void) c; memset (area + f * 4096, 0xAA, n * 4096); return 0; }
/* (0.11) imported memory: the program's pages get physical addresses
   from &300000000, and the simulated GPU reaches them through its PTEs */
static uint8_t *import_page[65536];
static unsigned nimport;
uint64_t plat_virt_pa (uintptr_t va)
{
  for (unsigned i = 0; i < nimport; i++)
    if (import_page[i] == (uint8_t *) va)
      return 0x300000000ull + i * 4096ull;
  if (nimport == 65536)
    return 0;
  import_page[nimport] = (uint8_t *) va;
  return 0x300000000ull + nimport++ * 4096ull;
}
unsigned cache_cleans, cache_invals;
void plat_cache_clean (const void *p, uint32_t n) { (void) p; (void) n; cache_cleans++; }
void plat_cache_inval (const void *p, uint32_t n) { (void) p; (void) n; cache_invals++; }
static uint8_t *pub_mem;	/* (0.59) */
void *plat_pub_area (uint32_t b) { (void) b; if (!pub_mem) pub_mem = calloc (1, V3D_PUB_MAX); return pub_mem; }
void plat_store64 (volatile void *p, uint32_t lo, uint32_t hi)
{ ((volatile uint32_t *) p)[0] = lo; ((volatile uint32_t *) p)[1] = hi; }
void plat_cache_inval_shared (const void *p, uint32_t n) { (void) p; (void) n; cache_invals++; }
int plat_file_is_caller (struct v3d_dev *v, int f) { (void) v; (void) f; return 1; }
int plat_task_local (uintptr_t a) { (void) a; return 0; }
void plat_later (void) { }
void plat_zero_pages (void *p, uint32_t n) { memset (p, 0, n); }
void plat_pages_release (struct v3d_dev *v, uint32_t f, uint32_t n) { (void) v; (void) f; (void) n; }
int plat_area_grow (struct v3d_dev *v, uint32_t s) { (void) v; (void) s; return -1; }
void plat_area_shrink (struct v3d_dev *v, uint32_t s) { (void) v; (void) s; }
void plat_gpu_reset (struct v3d_dev *v) { (void) v; resets++; hung = 0; csd_hung = 0; memset (busy, 0, sizeof busy); }
uint32_t plat_time_cs (void) { return time_cs; }
static uint64_t ns_ticks;
uint64_t plat_time_ns (void) { return (uint64_t) time_cs * 10000000u + (ns_ticks += 1000); }
void plat_barrier (void) { }
unsigned plat_irq_off (void) { return 0; }
void plat_irq_restore (unsigned s) { (void) s; }
void *plat_alloc (size_t n) { return calloc (1, n); }
void *dump_buf; uint32_t dump_bytes;
void *plat_dump_buffer (uint32_t n) { free (dump_buf); dump_bytes = n; return dump_buf = calloc (1, n); }
void plat_free (void *p) { free (p); }
void plat_log (struct v3d_dev *v, const char *m, uint32_t x) { (void) v; printf ("    [log] %s %x\n", m, x); }

static uint8_t *
va (uint32_t a)
{
  if (a >= area_pages * 4096 || pt[a >> 12] == 0)
    {
      printf ("SIM: the GPU read or wrote an unmapped address &%x\n", a);
      exit (2);
    }
  uint64_t pa = (uint64_t) (pt[a >> 12] & 0xFFFFFF) << 12;
  if (pa >= 0x300000000ull)
    return import_page[(pa - 0x300000000ull) >> 12] + (a & 4095);
  return area + a;
}

static uint64_t
bits (const uint8_t *p, int start, int size)
{
  uint64_t v = 0;
  for (int i = 0; i < size; i++)
    v |= (uint64_t) ((p[(start + i) / 8] >> ((start + i) % 8)) & 1) << i;
  return v;
}

/* the render job: the frame */
static void
render (uint32_t start, uint32_t end)
{
  uint32_t w = 0, h = 0, colour = 0, gen = 0, gen_end = 0, tiles = 0;
  for (uint32_t a = start; a < end;)
    {
      uint8_t *p = va (a), op = p[0];
      if (op == 121 && (p[1] & 15) == 0)
	w = (uint32_t) bits (p + 1, 8, 16), h = (uint32_t) bits (p + 1, 24, 16);
      if (op == 121 && (p[1] & 15) == 3)
	colour = (uint32_t) bits (p + 1, 8, 32);
      if (op == 20)
	gen = (uint32_t) bits (p + 1, 0, 32), gen_end = (uint32_t) bits (p + 1, 32, 32);
      if (op == 23)
	tiles++;
      static const uint8_t len[128] = { [16] = 5, [4] = 1, [6] = 1, [8] = 1, [13] = 1, [18] = 1, [19] = 1,
	[20] = 9, [21] = 2, [23] = 3, [25] = 2, [26] = 1, [27] = 1, [29] = 13, [54] = 5,
	[56] = 2, [92] = 5, [120] = 9, [121] = 9, [122] = 9, [123] = 5, [124] = 4,
	[125] = 1, [126] = 2 };
      if (op >= 128 || !len[op])
	{
	  printf ("SIM: unknown opcode %u in the RCL\n", op);
	  exit (2);
	}
      a += len[op];
    }
  /* the store in the generic list */
  for (uint32_t a = gen; a < gen_end; a++)
    {
      uint8_t *p = va (a);
      if (p[0] == 29 && bits (p + 1, 0, 4) == 0)
	{
	  uint32_t stride = (uint32_t) bits (p + 1, 28, 20), addr = (uint32_t) bits (p + 1, 64, 32);
	  if (bits (p + 1, 12, 6) != 27 || bits (p + 1, 4, 3) != 0)
	    printf ("SIM: not a raster RGBA8 store\n"), exit (2);
	  for (uint32_t y = 0; y < h; y++)
	    for (uint32_t x = 0; x < w; x++)
	      memcpy (va (addr + y * stride + x * 4), &colour, 4);
	  if (!tiles)
	    printf ("SIM: no supertiles: nothing would be rendered\n"), exit (2);
	  return;
	}
    }
  printf ("SIM: no store to render target 0\n");
  exit (2);
}

void
v3d_wr (struct v3d_dev *v, int bank, uint32_t off, uint32_t val)
{
  (void) v;
  if (bank == V3D_BANK_CORE0 && off == V3D_CTL_INT_CLR)
    {
      regs[bank][V3D_CTL_INT_STS / 4] &= ~val;
      return;
    }
  if (bank == V3D_BANK_HUB && off == V3D_HUB_INT_CLR)
    {
      regs[bank][V3D_HUB_INT_STS / 4] &= ~val;
      return;
    }
  if (bank == V3D_BANK_HUB && off == V3D_MMUC_CONTROL)
    val &= ~V3D_MMUC_CONTROL_FLUSHING;
  if (bank == V3D_BANK_HUB && off == V3D_MMU_CTL)
    val &= ~V3D_MMU_CTL_TLB_CLEARING;
  if (bank == V3D_BANK_CORE0 && off == V3D_CTL_L2TCACTL)
    val &= ~(V3D_L2TCACTL_TMUWCF | V3D_L2TCACTL_L2TFLS);
  regs[bank][off / 4] = val;
  if (bank == V3D_BANK_CORE0 && off == V3D_CLE_CT0QEA)
    {
      uint8_t *bcl = va (regs[bank][V3D_CLE_CT0QBA / 4]);
      busy[V3D_BIN] = 1;
      hung = bcl[0] == 8;			/* wait on semaphore */
      /* a cleared frame never runs the binner out of memory, however
	 little it's given (the Pi 4, kit 3): oom_pending stays 0 */
    }
  /* the TFU: raster R32 in, the layout asked for out (by Mesa's tiling) */
  if (bank == V3D_BANK_HUB && off == (uint32_t) V3D_TFU_ICFG (42))
    {
      uint32_t ioa = regs[bank][V3D_TFU_IOA (42) / 4], ios = regs[bank][V3D_TFU_IOS (42) / 4];
      uint32_t w = ios & 0xffff, h = ios >> 16, fmt = (ioa >> 3) & 7, dst = ioa & ~0xfffu;
      uint32_t src = regs[bank][V3D_TFU_IIA (42) / 4], stride = regs[bank][V3D_TFU_IIS (42) / 4];
      if ((val >> 18) & 15 || ((val >> 9) & 127) != 29)
	printf ("SIM: TFU input isn't raster R32F\n"), exit (2);
      for (uint32_t y = 0; y < h; y++)
	for (uint32_t x = 0; x < w; x++)
	  {
	    uint32_t o = fmt == 3 ? lt_pixel_offset (x, y) : uif_pixel_offset (h, x, y, fmt == 7);
	    memcpy (va (dst + o), va (src + (y * stride + x) * 4), 4);
	  }
      busy[V3D_TFU] = 1;
    }
  /* compute: run csd_prog: store uniform 0 at uniform 1 */
  if (bank == V3D_BANK_CORE0 && off == (uint32_t) V3D_CSD_QUEUED_CFG0 (42))
    {
      uint32_t code = regs[bank][(V3D_CSD_QUEUED_CFG0 (42) + 20) / 4] & ~7u;
      uint32_t unif = regs[bank][(V3D_CSD_QUEUED_CFG0 (42) + 24) / 4];
      if (!memcmp (va (code), csd_wide, sizeof csd_wide))
	{
	  /* every workgroup writes its number at base + 4 * number */
	  uint32_t groups = val >> 16, base;	/* (CFG0, being written) */
	  memcpy (&base, va (unif + 4), 4);
	  for (uint32_t g = 0; g < groups; g++)
	    memcpy (va (base + 4 * g), &g, 4);
	  csd_hung = !(regs[bank][(V3D_CSD_QUEUED_CFG0 (42) + 20) / 4] & 2);
	  busy[V3D_CSD] = 1;
	  return;
	}
      if (memcmp (va (code), csd_prog, sizeof csd_prog))
	printf ("SIM: not csd_prog\n"), exit (2);
      /* csd_prog's one thrsw is its end only if it starts in the final
	 segment (CFG5 bit 1); otherwise the QPU runs on (the Pi 4, kit 3) */
      csd_hung = !(regs[bank][(V3D_CSD_QUEUED_CFG0 (42) + 20) / 4] & 2);
      uint32_t value, addr;
      memcpy (&value, va (unif), 4);
      memcpy (&addr, va (unif + 4), 4);
      memcpy (va (addr), &value, 4);
      busy[V3D_CSD] = 1;
    }
  if (bank == V3D_BANK_CORE0 && off == V3D_CLE_CT1QEA)
    {
      render (regs[bank][V3D_CLE_CT1QBA / 4], val);
      busy[V3D_RENDER] = 1;
    }
}

void plat_cache_clean_rows (const void *p, uint32_t n, uint32_t s, uint32_t r) { (void) p; (void) n; (void) s; (void) r; }
int plat_sleep (volatile uint32_t *w, int e) { (void) w; (void) e; return 0; }
void plat_wake (void) { }

void
plat_wait (const volatile uint32_t *events, uint32_t seen)
{
  if (events && *events != seen)
    return;
  time_cs++;
  if (busy[V3D_BIN] && oom_pending)
    {
      /* out of memory: the interrupt must give the binner more */
      oom_pending = 0;
      regs[V3D_BANK_CORE0][V3D_PTB_BPOS / 4] = 0;
      regs[V3D_BANK_CORE0][V3D_CTL_INT_STS / 4] |= V3D_INT_OUTOMEM;
      v3d_irq (dev);
      uint32_t a = regs[V3D_BANK_CORE0][V3D_PTB_BPOA / 4], n = regs[V3D_BANK_CORE0][V3D_PTB_BPOS / 4];
      if (!n)
	return;				/* no memory given: the bin job stalls */
      va (a);
      va (a + n - 1);			/* (mapped) */
    }
  static const uint32_t bit[4] = { V3D_INT_FLDONE, V3D_INT_FRDONE, 0, 0 };
  for (int q = 0; q < V3D_HW_QUEUES; q++)
    if (busy[q] && !(q == V3D_BIN && hung) && !(q == V3D_CSD && csd_hung))
      {
	busy[q] = 0;
	if (q == V3D_TFU)
	  regs[V3D_BANK_HUB][V3D_HUB_INT_STS / 4] |= V3D_HUB_INT_TFUC;
	else if (q == V3D_CSD)
	  regs[V3D_BANK_CORE0][V3D_CTL_INT_STS / 4] |= V3D_INT_CSDDONE (42);
	else
	  regs[V3D_BANK_CORE0][V3D_CTL_INT_STS / 4] |= bit[q];
	v3d_irq (dev);
      }
}

/* ---- v3djob.h ---- */

const char *
sys_info (unsigned *version, unsigned *v3d, unsigned *hz)
{
  if (!dev)
    {
      regs[V3D_BANK_HUB][V3D_HUB_IDENT1 / 4] = 0x000E1124;
      regs[V3D_BANK_HUB][V3D_MMU_DEBUG_INFO / 4] = (6 << 8) | (2 << 4);
      area = calloc (area_pages, 4096);
      dev = calloc (1, sizeof *dev);
      dev->ver = 42;
      dev->pt = pt;
      dev->pt_pa = 0x80000000ull;
      dev->scratch_pa = 0x80400000ull;
      dev->area = area;
      dev->area_pages = area_pages;
      if (v3d_hw_probe (dev) || v3d_init (dev))
	return "init failed";
    }
  *version = 2;
  *v3d = (unsigned) dev->ver;
  *hz = 500000000;
  return 0;
}

const char *
sys_open (int *file)
{
  int f = v3d_open (dev, 0);
  *file = f + 1;
  return f < 0 ? "open failed" : 0;
}

void sys_close (int file) { v3d_close (dev, file - 1); }

int
sys_ioctl (int file, uint32_t request, void *arg, const char **err)
{
  *err = 0;
  return v3d_ioctl (dev, file - 1, request, arg);
}

unsigned now_cs (void) { return time_cs; }
/* (0.59) the GPU moves on; and the callback the interrupt asks for on the Pi */
void sys_gpu_runs (void) { plat_wait (0, 0); if (dev->pub_due) v3d_service (dev); }

const uint32_t *
sys_stats (void)
{
  return (const uint32_t *) &dev->stats;
}

const char *
sys_risc3d_info (const char **name, unsigned *flags, unsigned *ioctl_swi, const char **drm)
{
  (void) name; (void) flags; (void) ioctl_swi; (void) drm;
  return "not on the build machine";
}

const char *sys_risc3d_open (int *c, int *f) { (void) c; (void) f; return "no"; }
void sys_risc3d_close (int c) { (void) c; }

uint32_t sys_pte (uint32_t gpu) { return dev->pt[gpu >> 12]; }
unsigned sys_ioctl_swi (void) { return 0x5AFC3; }
int sys_place_at (uint32_t gpu) { dev->place_at = gpu >> 12; return 0; }
int sys_reset (int all) { (void) all; v3d_cancel_all (dev); return 0; }
int sys_pa_width (void) { return dev->pa_width; }
unsigned sys_ram_mb (void) { return 4096; }
const char *sys_screen (struct sys_screen *s) { (void) s; return "no screen here"; }
void sys_cursors (int on) { (void) on; }
int sys_cli (const char *cmd) { (void) cmd; return 1; }

void
sys_status (const char *also_to)
{
  (void) also_to;
  printf ("[sim] render jobs %u, bin jobs %u, timeouts %u, resets %u, pages in use %u\n",
	  dev->stats.jobs[V3D_RENDER], dev->stats.jobs[V3D_BIN], dev->stats.timeouts,
	  resets, dev->pages_used);
  if (dump_buf)
    {
      /* the hang's dump, for tools/v3ddump.py (build.sh) */
      FILE *f = fopen ("out/obj/hang.dump", "wb");
      if (f)
	{
	  fwrite (dump_buf, 1, dump_bytes, f);
	  fclose (f);
	}
    }
}
