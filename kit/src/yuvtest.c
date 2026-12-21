/* yuvtest.c: V3DRender's YUV presents (0.64) through RISC3D_Present on
   the real screen: an NV12 frame in the program's memory (RISC3D_Import)
   converted by the TFU and copied to the screen, read back and checked
   pixel by pixel against the CPU's conversion, for BT.601 video range,
   BT.709 video range and BT.601 full range; then the refusals (I420,
   BT.709 full range, a short block, a plane outside the buffer), a
   426x240 picture whose rows are further apart than its width (0.65; the
   TFU takes rows the width apart) checked the same way, a
   scaled present, a frame of odd size, and the time a 1920x1080 frame
   takes. Needs RISC3D 0.17 or later and a 32 bpp screen for the pixel
   checks. Writes over part of the screen, then asks the Wimp to redraw.

   YUVTest [-o file]

   SPDX-License-Identifier: GPL-2.0-or-later
   Copyright (c) 2026 Andrew Youll */
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <kernel.h>
#include <swis.h>
#include "v3djob.h"

static FILE *out;
static unsigned fails;

static void
check (int ok, const char *what)
{
  fprintf (out, "  %s  %s\n", ok ? "ok  " : "FAIL", what);
  if (out != stdout)
    printf ("  %s  %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok)
    fails++;
}

static int
swi_num (const char *name)
{
  int n = 0;
  if (_swix (OS_SWINumberFromString, _IN (1) | _OUT (0), name, &n))
    return 0;
  return n;
}

/* a RISC3D call: r0 as the result (0 or -errno); -25 if there's no such SWI */
static int
r3d (const char *name, unsigned a0, unsigned a1, unsigned a2, unsigned a3, unsigned *o1)
{
  int n = swi_num (name);
  if (!n)
    return -25;
  int r0 = 0, r1 = 0;
  _kernel_oserror *e = _swix (n, _INR (0, 3) | _OUT (0) | _OUT (1), a0, a1, a2, a3, &r0, &r1);
  if (e)
    return e->errnum == 0x823D02 ? -9 : -25;
  if (o1)
    *o1 = (unsigned) r1;
  return r0;
}

#define FOURCC_NV12 0x3231564Eu
#define FOURCC_YU12 0x32315559u

struct rect { int32_t dst_x, dst_y, width, height, src_x, src_y; };

static unsigned ctx;

/* an r3d_present block, 72 bytes; returns the present's result */
static uint32_t layout;			/* R3D_LAYOUT: 0, linear */

static int
present (uint32_t handle, uint32_t format, uint32_t w, uint32_t h, uint32_t pitch, uint32_t flags,
	 uint32_t sw, uint32_t sh, const struct rect *r, uint32_t nr, uint32_t uv_off, uint32_t size,
	 uint32_t *fence)
{
  uint32_t b[18];
  memset (b, 0, sizeof b);
  b[0] = size, b[1] = handle, b[2] = format, b[3] = layout, b[4] = pitch, b[5] = w, b[6] = h;
  b[7] = flags | 16, b[8] = sw, b[9] = sh, b[10] = nr, b[11] = (uint32_t) (uintptr_t) r;
  b[16] = uv_off;
  int ret = r3d ("RISC3D_Present", ctx, (unsigned) (uintptr_t) b, 0, 0, 0);
  if (fence)
    *fence = b[15];
  return ret;
}

static uint8_t
clamp8 (double v)
{
  long i = lround (v);
  return (uint8_t) (i < 0 ? 0 : i > 255 ? 255 : i);
}

/* the CPU's conversion: mode 0 BT.601 video, 1 BT.709 video, 2 BT.601 full */
static void
yuv_rgb (int mode, int y, int u, int v, uint8_t *r, uint8_t *g, uint8_t *b)
{
  double Y, U = u - 128.0, V = v - 128.0;
  if (mode == 2)
    {
      Y = y;
      *r = clamp8 (Y + 1.402 * V);
      *g = clamp8 (Y - 0.344136 * U - 0.714136 * V);
      *b = clamp8 (Y + 1.772 * U);
      return;
    }
  Y = 1.164383 * (y - 16);
  if (mode == 0)
    {
      *r = clamp8 (Y + 1.596027 * V);
      *g = clamp8 (Y - 0.391762 * U - 0.812968 * V);
      *b = clamp8 (Y + 2.017232 * U);
    }
  else
    {
      *r = clamp8 (Y + 1.792741 * V);
      *g = clamp8 (Y - 0.213249 * U - 0.532909 * V);
      *b = clamp8 (Y + 2.112402 * U);
    }
}

int
main (int argc, char **argv)
{
  out = stdout;
  for (int i = 1; i < argc; i++)
    if (!strcmp (argv[i], "-o") && i + 1 < argc)
      out = fopen (argv[++i], "w");
  if (!out)
    return 1;
  int file = 0;
  const char *e = sys_risc3d_open ((int *) &ctx, &file);
  if (e)
    {
      fprintf (out, "RISC3D_Open: %s\n", e);
      return 1;
    }
  uint32_t caps[11] = { 0 };
  unsigned filled = 0;
  int cr = r3d ("RISC3D_GPUCaps", ctx, (unsigned) (uintptr_t) caps, sizeof caps, 0, 0);
  (void) filled;
  fprintf (out, "YUVTest: caps %d: formats &%X, present flags &%X\n", cr, (unsigned) caps[2], (unsigned) caps[3]);
  check (cr == 0 && (caps[2] & 64) && (caps[3] & 0xC0) == 0xC0, "caps offer NV12 (formats bit 6) and flags 64, 128");

  /* a 1920x1080 NV12 frame in the program's memory, page-aligned */
  const uint32_t FW = 1920, FH = 1080, P = 1920;
  uint32_t ybytes = P * FH, bytes = (ybytes + P * FH / 2 + 4095) & ~4095u;
  uint8_t *raw = malloc (bytes + 4096);
  if (!raw)
    return 1;
  uint8_t *f = (uint8_t *) (((uintptr_t) raw + 4095) & ~(uintptr_t) 4095);
  for (uint32_t y = 0; y < FH; y++)
    for (uint32_t x = 0; x < FW; x++)
      f[y * P + x] = (uint8_t) (16 + (x * 3 + y * 5) % 220);
  for (uint32_t y = 0; y < FH / 2; y++)
    for (uint32_t x = 0; x < FW / 2; x++)
      {
	f[ybytes + y * P + 2 * x] = (uint8_t) (16 + (x * 7 + y) % 225);
	f[ybytes + y * P + 2 * x + 1] = (uint8_t) (16 + (y * 11 + x * 2) % 225);
      }
  unsigned h = 0;
  int ir = r3d ("RISC3D_Import", ctx, (unsigned) (uintptr_t) f, bytes, 0, &h);
  check (ir == 0 && h, "RISC3D_Import of a 1920x1080 NV12 frame");
  if (ir)
    return 1;

  struct sys_screen s;
  e = sys_screen (&s);
  int px32 = !e && s.log2bpp == 5;
  int rgb_order = (s.flags >> 14) & 1;	/* ModeFlags bit 14: red in the high byte */
  fprintf (out, "screen %ux%u, %u bpp%s\n", s.width, s.height, 1u << s.log2bpp,
	   px32 ? "" : ": the pixel checks need 32 bpp, skipped");

  static const char *const mname[3] = { "BT.601 video range", "BT.709 video range", "BT.601 full range" };
  static const uint32_t mflag[3] = { 0, 64, 128 };
  const uint32_t RW = 320, RH = 180, DX = 64, DY = 64;
  for (int pass = 0; pass < 2; pass++)
  for (int m = 0; m < 3; m++)
    {
      /* pass 1: a 426x240 picture, the frame's top left, its rows P apart */
      uint32_t SX = pass ? 100 : 200, SY = pass ? 50 : 100;
      struct rect r = { DX, DY, RW, RH, SX, SY };
      uint32_t fence = 0;
      int pr = pass ? present (h, FOURCC_NV12, 426, 240, P, mflag[m], 0, 0, &r, 1, ybytes, 72, &fence)
	: present (h, FOURCC_NV12, FW, FH, P, mflag[m], 0, 0, &r, 1, ybytes, 72, &fence);
      int wr = pr ? pr : r3d ("RISC3D_Wait", ctx, fence, 200, 0, 0);
      char what[120];
      snprintf (what, sizeof what, "%s%s: present %d, fence &%08X, wait %d", pass ? "426x240, rows 1920 apart, " : "", mname[m], pr,
		(unsigned) fence, wr);
      check (pr == 0 && fence && wr == 0, what);
      if (!px32 || pr || wr)
	continue;
      unsigned bad = 0, worst = 0, fx = 0, fy = 0;
      uint32_t got = 0, want = 0;
      for (uint32_t y = 0; y < RH; y++)
	for (uint32_t x = 0; x < RW; x++)
	  {
	    uint32_t sx = SX + x, sy = SY + y;
	    uint8_t R, G, B;
	    yuv_rgb (m, f[sy * P + sx], f[ybytes + (sy / 2) * P + (sx & ~1u)],
		     f[ybytes + (sy / 2) * P + (sx & ~1u) + 1], &R, &G, &B);
	    uint32_t p = *(volatile uint32_t *) (s.base + (DY + y) * s.stride + (DX + x) * 4);
	    unsigned pr8 = rgb_order ? (p >> 16) & 255 : p & 255, pg = (p >> 8) & 255,
	      pb = rgb_order ? p & 255 : (p >> 16) & 255;
	    unsigned d = (unsigned) abs ((int) pr8 - R);
	    if ((unsigned) abs ((int) pg - G) > d)
	      d = (unsigned) abs ((int) pg - G);
	    if ((unsigned) abs ((int) pb - B) > d)
	      d = (unsigned) abs ((int) pb - B);
	    if (d > worst)
	      worst = d;
	    if (d > 3 && !bad++)
	      fx = x, fy = y, got = p, want = (uint32_t) R | (uint32_t) G << 8 | (uint32_t) B << 16;
	  }
      snprintf (what, sizeof what, "%s%s: %u of %u pixels more than 3 off (worst %u)", pass ? "426x240, rows 1920 apart, " : "",
		mname[m], bad, RW * RH, worst);
      check (bad == 0, what);
      if (bad)
	fprintf (out, "    first at %u,%u: screen &%08X, the CPU's R,G,B &%06X\n", fx, fy, (unsigned) got, (unsigned) want);
    }

  /* refusals */
  struct rect r1 = { 0, 0, 64, 64, 0, 0 };
  check (present (h, FOURCC_YU12, FW, FH, P, 0, 0, 0, &r1, 1, ybytes, 72, 0) == -22, "I420 (YU12): -EINVAL (the TFU can't read three planes)");
  check (present (h, FOURCC_NV12, FW, FH, P, 64 | 128, 0, 0, &r1, 1, ybytes, 72, 0) == -95, "BT.709 full range: -EOPNOTSUPP");
  check (present (h, FOURCC_NV12, FW, FH, P, 0, 0, 0, &r1, 1, ybytes, 64, 0) == -22, "a 64-byte block for NV12: -EINVAL");
  check (present (h, FOURCC_NV12, FW, FH, P, 0, 0, 0, &r1, 1, bytes, 72, 0) == -22, "the CbCr plane outside the buffer: -EINVAL");
  check (present (h, FOURCC_NV12, FW, FH, P, 0, 0, 0, 0, 0, ybytes, 72, 0) == 0, "a check of the source (no rectangles): 0");

  /* scaled: the whole frame into a 640x360 rectangle, bilinear */
  {
    struct rect r = { DX, DY + 200, 640, 360, 0, 0 };
    uint32_t fence = 0;
    int pr = present (h, FOURCC_NV12, FW, FH, P, 2 | 4, 640, 360, &r, 1, ybytes, 72, &fence);
    int wr = pr ? pr : r3d ("RISC3D_Wait", ctx, fence, 200, 0, 0);
    char what[100];
    snprintf (what, sizeof what, "scaled 1920x1080 -> 640x360, bilinear: present %d, wait %d", pr, wr);
    check (pr == 0 && wr == 0, what);
  }
  /* a frame of odd size: 321x181, the chroma rounded up */
  {
    struct rect r = { DX + 400, DY, 321, 181, 0, 0 };
    uint32_t fence = 0;
    int pr = present (h, FOURCC_NV12, 321, 181, P, 0, 0, 0, &r, 1, ybytes, 72, &fence);
    int wr = pr ? pr : r3d ("RISC3D_Wait", ctx, fence, 200, 0, 0);
    char what[100];
    snprintf (what, sizeof what, "a 321x181 frame: present %d, wait %d", pr, wr);
    check (pr == 0 && wr == 0, what);
  }
  /* time: 30 whole 1920x1080 frames to the screen's top left, each waited for */
  {
    uint32_t cw = s.width < FW ? s.width : FW, chh = s.height < FH ? s.height : FH;
    struct rect r = { 0, 0, (int32_t) cw, (int32_t) chh, 0, 0 };
    unsigned t0 = now_cs (), bad = 0;
    for (int i = 0; i < 30; i++)
      {
	uint32_t fence = 0;
	if (present (h, FOURCC_NV12, FW, FH, P, 0, 0, 0, &r, 1, ybytes, 72, &fence)
	    || r3d ("RISC3D_Wait", ctx, fence, 200, 0, 0))
	  bad++;
      }
    unsigned cs = now_cs () - t0;
    char what[120];
    snprintf (what, sizeof what, "30 frames of 1920x1080 (%ux%u shown), each waited for: %u cs, %u ms a frame",
	      (unsigned) cw, (unsigned) chh, cs, cs * 10 / 30);
    check (bad == 0, what);
  }
  check (r3d ("RISC3D_Release", ctx, h, 0, 0, 0) == 0, "RISC3D_Release");
  int box[4] = { 0, 0, 0x7FFF, 0x7FFF };
  _swix (Wimp_ForceRedraw, _INR (0, 4), -1, box[0], box[1], box[2], box[3]);
  sys_risc3d_close ((int) ctx);
  fprintf (out, fails ? "%u failed.\n" : "All passed.\n", fails);
  if (out != stdout)
    {
      printf (fails ? "%u failed.\n" : "All passed.\n", fails);
      fclose (out);
    }
  free (raw);
  return fails != 0;
}
