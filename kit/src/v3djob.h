/* v3djob.h: what V3DJob needs from the machine (v3djob_riscos.c on
   RISC OS, test/host/jobhost.c on the build machine). Errors are
   messages; 0 is success.
   SPDX-License-Identifier: GPL-2.0-or-later
   Copyright (c) 2026 Andrew Youll */
#ifndef V3DJOB_H
#define V3DJOB_H
#include <stdint.h>
const char *sys_info (unsigned *version, unsigned *v3d, unsigned *hz);
const char *sys_open (int *file);
void sys_close (int file);
int sys_ioctl (int file, uint32_t request, void *arg, const char **err);
unsigned now_cs (void);
void sys_status (const char *also_to);
const uint32_t *sys_stats (void);	/* V3DRender_Info r8 */
uint32_t sys_pte (uint32_t gpu);	/* V3DRender_Debug 0 (0.07): 0 if none */
int sys_place_at (uint32_t gpu);
unsigned sys_ioctl_swi (void);		/* (0.16) V3DRender_Ioctl's number */	/* V3DRender_Debug 2 (0.13): -1 if older */
int sys_pa_width (void);		/* V3DRender_Debug 1; 0 if older */
unsigned sys_ram_mb (void);		/* OS_Memory 8: the DRAM (0.12); 0 if unknown */
int sys_reset (int all);		/* V3DRender_Reset (0.10: ends every job) */
/* (0.38) the screen the VDU draws to: its address for the CPU, size,
   bytes a row, Log2BPP, NColour and ModeFlags; an error if there's none
   (the build machine) */
struct sys_screen { uint8_t *base; unsigned width, height, stride, log2bpp, ncolour, flags; };
const char *sys_screen (struct sys_screen *s);
int sys_cli (const char *cmd);		/* (0.40) a * command: 0 if it worked */
void sys_cursors (int on);		/* (0.38) the text cursor off (0) or back (1) */
const char *sys_risc3d_info (const char **name, unsigned *flags, unsigned *ioctl_swi,
			     const char **drm);
const char *sys_risc3d_open (int *context, int *file);
void sys_risc3d_close (int context);	/* *V3DRender, and to a file */
/* (0.59) while a test spins in user mode: on the Pi nothing (the GPU
   runs by itself); on the build machine the simulated GPU moves on */
void sys_gpu_runs (void);
#endif
