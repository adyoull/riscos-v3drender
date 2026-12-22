#!/bin/bash
# build.sh: builds V3DRender into out/.
#   out/V3DRender,ffa   the module (RISC OS 5, Raspberry Pi 4)
#   out/sim             the core's host test, with a simulated V3D (run it)
# RISCOS_TOOLCHAIN: riscos-crossdev's toolchain (1.11).
#
# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright (c) 2026 Andrew Youll
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p out/obj
CORE="core/v3d_hw.c core/v3d_sched.c core/v3d_bo.c core/v3d_ioctl.c core/v3d_2d.c core/v3d_present.c"
INC="-Iinclude -Icore -Icore/compat"

# (0.38) PRESENT's scaling program, assembled with Mesa's QPU packer
# (must match the copy in core/)
QPU="tools/qpu/mesa/qpu_instr.c tools/qpu/mesa/qpu_pack.c tools/qpu/mesa/qpu_disasm.c"
gcc -D_GNU_SOURCE -std=gnu11 -Itools/qpu/mesa -o out/mkscale tools/qpu/mkscale.c $QPU
out/mkscale out/v3d_scale_prog.h out/scale_progs.h out/v3d_draw_prog.h
cmp out/v3d_scale_prog.h core/v3d_scale_prog.h
cmp out/v3d_draw_prog.h core/v3d_draw_prog.h	# (0.40) the scaling draw's shaders
cmp out/scale_progs.h kit/src/scale_progs.h

# the host test, with the address and undefined-behaviour checkers; its
# compute jobs run in a QPU interpreter (test/host/qpusim.c, decoding
# with Mesa's unpacker)
mkdir -p out/cl2d out/qpu
for c in $QPU; do
  gcc -D_GNU_SOURCE -std=gnu11 -O1 -g -fsanitize=address,undefined -Itools/qpu/mesa \
    -c -o out/qpu/$(basename "${c%.c}").o "$c" 2> /dev/null
done
gcc -D_GNU_SOURCE -std=gnu11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined $INC \
  -Itools/qpu/mesa -o out/sim test/host/sim.c test/host/qpusim.c $CORE out/qpu/*.o -lm
mkdir -p out/draw
V3D_DRAW_DUMP=out/draw out/sim
python3 -B test/host/cldraw.py test/host/v3d_packet.xml out/draw	# (0.40) the scaling draw's lists

T=${RISCOS_TOOLCHAIN:?set RISCOS_TOOLCHAIN}/bin/arm-riscos-gnueabihf-
MC="-std=gnu11 -O2 -marm -march=armv7-a -mno-unaligned-access -fpie -fvisibility=hidden \
 -mgeneral-regs-only -ffreestanding -fno-common -fno-stack-protector \
 -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-builtin \
 -nostdinc -isystem $(${T}gcc -print-file-name=include) -Wall -Wextra -Werror -Icommon -Iriscos $INC"
ML="-nostdlib -static -Wl,--no-dynamic-linker -Wl,-T,common/module.ld -Wl,--build-id=none -Wl,-z,norelro"
${T}as -I common -o out/obj/header.o riscos/header.s
objs="out/obj/header.o"
for c in common/cmodule.c riscos/module.c riscos/plat_pi4.c riscos/twod.c $CORE; do
  o=out/obj/$(basename "${c%.c}").o
  ${T}gcc $MC -c -o "$o" "$c"
  objs="$objs $o"
done
${T}gcc $MC $ML -o out/obj/V3DRender.elf $objs -lgcc
# (0.51) the second link at 64 KB with its own script: this linker doesn't
# see a command line's --defsym in the script's DEFINED(), so 0.16-0.50's
# second link also came out at 0 and check-pic compared an image with
# itself (EtnaRender found it, 29 Nov 2026)
sed 's/DEFINED(__link_base) ? __link_base : 0/0x10000/' common/module.ld > out/obj/module-64k.ld
${T}gcc $MC ${ML/common\/module.ld/out\/obj\/module-64k.ld} -o out/obj/V3DRender-64k.elf $objs -lgcc
${T}objcopy -O binary out/obj/V3DRender.elf out/obj/V3DRender-0.bin
${T}objcopy -O binary out/obj/V3DRender-64k.elf out/obj/V3DRender-1.bin
python3 -B common/check-pic.py out/obj/V3DRender-0.bin out/obj/V3DRender-1.bin 0x10000 \
  0x$(${T}nm out/obj/V3DRender.elf | awk '$3=="__got_start"{print $1}') \
  0x$(${T}nm out/obj/V3DRender.elf | awk '$3=="__got_end"{print $1}')
cp out/obj/V3DRender-0.bin "out/V3DRender,ffa"

# the module itself in Unicorn, with a stand-in Pi 4 (pip install unicorn)
gcc -Iinclude -Icore -Icore/compat -o out/obj/regs test/riscos/regs.c
out/obj/regs > out/obj/regs.json
if python3 -c "import unicorn" 2>/dev/null; then
  python3 -B test/riscos/test_module.py "out/V3DRender,ffa" out/obj/regs.json | grep -E "^FAIL|checks"
else
  echo "(unicorn isn't installed: the module's emulator test was skipped)"
fi

# the compute test's GPU program, assembled with Mesa's QPU packer (must
# match the copy in kit/src)
gcc -D_GNU_SOURCE -std=gnu11 -Itools/qpu/mesa -o out/mkcsd tools/qpu/mkcsd.c \
  tools/qpu/mesa/qpu_instr.c tools/qpu/mesa/qpu_pack.c tools/qpu/mesa/qpu_disasm.c
out/mkcsd out/csd_prog.h > /dev/null
cmp out/csd_prog.h kit/src/csd_prog.h

# the kit's first GPU jobs: the control lists checked against Mesa's
# packet definitions, then V3DJob run against the core with a GPU that
# carries out its frames, then built for RISC OS
mkdir -p out/cl
gcc -std=gnu11 -Wall -Wextra -Werror -Ikit/src -o out/cltest test/host/cltest.c kit/src/clbuild.c
out/cltest out/cl > /dev/null
python3 -B test/host/cldecode.py test/host/v3d_packet.xml out/cl | tail -1
python3 -B test/host/cl2d.py test/host/v3d_packet.xml out/cl2d
gcc -std=gnu11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined $INC -Ikit/src \
  -o out/jobhost kit/src/v3djob.c kit/src/clbuild.c test/host/jobhost.c $CORE -lm
out/jobhost | grep -E "passed|failed"
out/jobhost hang | grep -E "passed|failed"
out/jobhost scale | grep -E "passed|failed|skipped"
python3 -B tools/v3ddump.py out/obj/hang.dump > out/obj/hang.txt
{ out/jobhost replay out/obj/hang.dump || true; } | grep -q "16 failed" && echo "replay: ok" || { echo "replay: FAIL"; exit 1; }
grep -q "Hung: bin job" out/obj/hang.txt && grep -q "Wait on Semaphore" out/obj/hang.txt && QMA=$(sed -n 's/^Tile alloc (qma) \([0-9A-F]*\),.*/\1/p' out/obj/hang.txt) && grep -q "Set Base: address=0x$(printf %x 0x$QMA)," out/obj/hang.txt \
  && grep -q "Clear Colors\|Tile Rendering Mode Cfg" out/obj/hang.txt && echo "v3ddump: ok" || { echo "v3ddump: FAIL"; exit 1; }
AC="-std=gnu11 -O2 -mfpu=vfpv3 -mfloat-abi=hard -Wall -Wextra -Werror"
# (0.38) UNIXLIB_DIR: a folder with another libunixlib.a to link the kit
# with (riscos-unixlib 5.0.3.13, Crossdev 1.15's, from 0.61); else the
# toolchain's (1.11's UnixLib stops V3DJob at start-up now and then)
UL=${UNIXLIB_DIR:+-L$UNIXLIB_DIR}
${T}gcc $AC -Iinclude -Ikit/src -Icore -static $UL -o out/obj/v3djob.elf kit/src/v3djob.c \
  kit/src/v3djob_riscos.c kit/src/clbuild.c -lm
${T}strip out/obj/v3djob.elf
"${RISCOS_TOOLCHAIN}/bin/elf2aif" -e out/obj/v3djob.elf "out/obj/V3DJob,ff8" > /dev/null
# (0.64) YUVTest (YUV presents through RISC3D, checked on the screen) and
# TFUProbe (finds the TFU's YUV input types); (0.66) CacheTest, which needs
# riscos-unixlib 5.0.3.13 or later (pthread_mwc_default_np)
for p in yuvtest:YUVTest tfuprobe:TFUProbe cachetest:CacheTest; do
  ${T}gcc $AC -Iinclude -Ikit/src -Icore -static $UL -o out/obj/${p%%:*}.elf kit/src/${p%%:*}.c \
    kit/src/v3djob_riscos.c -lm
  ${T}strip out/obj/${p%%:*}.elf
  "${RISCOS_TOOLCHAIN}/bin/elf2aif" -e out/obj/${p%%:*}.elf "out/obj/${p##*:},ff8" > /dev/null
done

# the Pi test kit
cp "out/V3DRender,ffa" out/obj/
python3 tools/mkkit.py out/V3DRenderTest.zip V3DRenderTest kit/ReadMe,fff kit/Check,feb \
  kit/HangTest,feb kit/Replay,feb kit/Scale,feb kit/BOFrag,feb kit/V3DCheck,fd1 kit/Desk2D,feb kit/Draw2D,fd1 kit/Time2D,feb kit/Time2DProg,fd1 "out/obj/V3DJob,ff8" "out/obj/V3DRender,ffa" \
  "kit/RISC3D,ffa" "kit/MesaJob,ffd" "out/obj/YUVTest,ff8" "out/obj/TFUProbe,ff8" kit/YUV,feb "out/obj/CacheTest,ff8" kit/Cache,feb
ls -la "out/V3DRender,ffa" out/V3DRenderTest.zip
# (delivered kits are numbered: V3DRenderTest-2.zip was 0.02's)
