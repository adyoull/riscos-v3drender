/* qpusim.h: a V3D 4.2 QPU interpreter for the host tests (0.38): enough
   of the instruction set, the uniform stream and the TMU to run the
   compute programs V3DRender makes (PRESENT's scaling program), lane by
   lane, with texture lookups (UIF RGBA8 and RGB565, nearest and
   bilinear, returned as 16-bit floats) and general TMU writes.
   Instructions are decoded with Mesa's own unpacker (tools/qpu/mesa).

   SPDX-License-Identifier: GPL-2.0-or-later
   Copyright (c) 2026 Andrew Youll */
#ifndef QPUSIM_H
#define QPUSIM_H
#include <stdint.h>

/* the GPU's memory: a pointer to len bytes at a GPU address, or 0 */
typedef uint8_t *(*qpusim_mem) (uint32_t gpu, uint32_t len);

struct qpusim_stats
{
  uint32_t threads, instructions, lookups, writes;
};

/* Runs a compute dispatch as DRM_V3D_SUBMIT_CSD's cfg describes it.
   0, or -1 with why set (an instruction or access it can't do). */
int qpusim_csd (const uint32_t cfg[7], qpusim_mem mem, struct qpusim_stats *st,
		char *why, unsigned why_len);

/* 16-bit float conversions, as the interpreter does them */
uint16_t qpusim_f32_to_f16 (float f);
float qpusim_f16_to_f32 (uint16_t h);

/* the byte offset of pixel (x, y) in a UIF image (Mesa's
   v3d_get_uif_pixel_offset): cpp 2 or 4, padded_h its padded height */
uint32_t qpusim_uif_offset (uint32_t cpp, uint32_t padded_h, uint32_t x, uint32_t y, int do_xor);

/* (0.40) one 16-bit lookup (two words: R | G << 16, B | A << 16) at
   (s, t), with the configurations p0 and p1; 0, or -1 with why set */
int qpusim_lookup (uint32_t p0, uint32_t p1, float s, float t, qpusim_mem mem,
		   uint32_t words[2], char *why, unsigned why_len);

#endif
