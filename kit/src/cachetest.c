/* cachetest.c: V3DRender's presents of a frame in the program's memory
   that the CPU caches (0.66), through RISC3D_Present on the real screen:
   1. what the driver's cache cleaning costs a present, for one whole
      frame, one small rectangle and 64 of them, cleaning big buffers
      whole and by address (*V3DRender cache, 0.66);
   2. a frame drawn by a thread on another core (MWC), then presented and
      read back from the screen, every pixel checked: whether what that
      core still held in its cache reached the screen;
   3. how long 2,000 small presents take to be waited for: the longest,
      and how many took over 2 ms.
   Needs RISC3D 0.17 or later, and a 32 bpp screen for 2. Runs with older
   V3DRenders too, to compare. Writes over part of the screen, then asks
   the Wimp to redraw.

   CacheTest [-o file]

   SPDX-License-Identifier: GPL-2.0-or-later
   Copyright (c) 2026 Andrew Youll */
#include <pthread.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <kernel.h>
#include <swis.h>
#include "v3d.h"
#include "v3djob.h"

/* riscos-unixlib 5.0.3.13: this program's threads on MWC's cores */
extern int pthread_mwc_default_np (int on);

static FILE *out;
static unsigned fails, ctx;

static int
r3d (const char *name, unsigned a0, unsigned a1, unsigned a2, unsigned a3, unsigned *o1)
{
  int n = 0, r0 = 0, r1 = 0;
  if (_swix (OS_SWINumberFromString, _IN (1) | _OUT (0), name, &n))
    return -25;
  if (_swix (n, _INR (0, 3) | _OUT (0) | _OUT (1), a0, a1, a2, a3, &r0, &r1))
    return -25;
  if (o1)
    *o1 = (unsigned) r1;
  return r0;
}

struct rect { int32_t dst_x, dst_y, width, height, src_x, src_y; };
#define FW 1920u
#define FH 1080u
#define PITCH (FW * 4)
#define FOURCC_XRGB 0x34325258u
#define DX 64
#define DY 64
#define WW 640u			/* the part the other core draws */
#define WH 400u

static uint32_t *frame, handle;

static int
show (const struct rect *r, uint32_t n)
{
  uint32_t b[18];
  memset (b, 0, sizeof b);
  b[0] = 72, b[1] = handle, b[2] = FOURCC_XRGB, b[4] = PITCH, b[5] = FW, b[6] = FH;
  b[7] = 8 | 16, b[10] = n, b[11] = (uint32_t) (uintptr_t) r;	/* CPU_WROTE, FENCE */
  int e = r3d ("RISC3D_Present", ctx, (unsigned) (uintptr_t) b, 0, 0, 0);
  if (e == -116)
    e = r3d ("RISC3D_Present", ctx, (unsigned) (uintptr_t) b, 0, 0, 0);
  return e ? e : r3d ("RISC3D_Wait", ctx, b[15], 200, 0, 0);
}

static const struct v3d_stats *
stats (void)
{
  return (const struct v3d_stats *) (const void *) sys_stats ();
}

static uint64_t
now_us (void)
{
  struct timespec t;
  clock_gettime (CLOCK_MONOTONIC, &t);
  return (uint64_t) t.tv_sec * 1000000u + (uint32_t) t.tv_nsec / 1000u;
}

/* ---- the thread on another core ---- */

static volatile unsigned asked, drawn, stop;
static void barrier (void) { __asm__ volatile ("dmb ish" ::: "memory"); }

static uint32_t
want (unsigned n, uint32_t x, uint32_t y)
{
  return (n * 0x030B1Du + x * 0x000103u + y * 0x010700u) & 0xFFFFFFu;
}

static void *
painter (void *arg)
{
  (void) arg;
  unsigned n = 0;
  while (!stop)
    {
      if (asked == n)
	continue;
      barrier ();
      n = asked;
      for (uint32_t y = 0; y < WH; y++)
	for (uint32_t x = 0; x < WW; x++)
	  frame[y * FW + x] = want (n, x, y);
      barrier ();
      drawn = n;
    }
  return 0;
}

static int
paint (unsigned n)			/* 0: drawn while this core only looked */
{
  barrier ();
  asked = n;
  unsigned t0 = now_cs ();
  while (drawn != n)
    if (now_cs () - t0 > 200)
      return -1;
  barrier ();
  return 0;
}

static void
other_core (const struct sys_screen *s, const char *how)
{
  struct rect r = { DX, DY, WW, WH, 0, 0 };
  int rgb = (s->flags >> 14) & 1;
  unsigned bad_frames = 0, bad = 0, first_y = 0, frames = 40;
  static unsigned n;
  for (unsigned k = 0; k < frames; k++)
    {
      if (paint (++n))
	{
	  fprintf (out, "  %s: the thread didn't draw while this core waited: not on another core (MWC?); skipped\n", how);
	  return;
	}
      int e = show (&r, 1);
      if (e)
	{
	  fprintf (out, "  FAIL  %s: present or wait gave %d\n", how, e);
	  fails++;
	  return;
	}
      unsigned b0 = bad;
      for (uint32_t y = 0; y < WH; y++)
	{
	  const volatile uint32_t *p = (const volatile uint32_t *) (const void *) (s->base + (DY + y) * s->stride + DX * 4);
	  for (uint32_t x = 0; x < WW; x++)
	    {
	      uint32_t w = want (n, x, y), g = p[x] & 0xFFFFFFu;
	      if (!rgb)
		w = (w & 0xFF00u) | (w >> 16) | (w & 0xFFu) << 16;
	      if (g != w && !bad++)
		first_y = y;
	    }
	}
      bad_frames += bad != b0;
    }
  fprintf (out, "  %s  %s: %u of %u frames had wrong pixels, %u in all", bad ? "FAIL" : "ok  ", how,
	   bad_frames, frames, bad);
  if (bad)
    fprintf (out, " (the first in row %u of %u)", first_y, WH);
  fprintf (out, "\n");
  fails += bad != 0;
}

/* ---- the cost ---- */

static void
cost (const char *what, const struct rect *r, uint32_t n)
{
  uint64_t c0 = stats ()->cache_ns, all = 0;
  int bad = 0;
  for (int k = 0; k < 20; k++)
    {
      memset (frame, 0x30 + k, PITCH * FH);	/* the program draws */
      uint64_t t0 = now_us ();
      bad |= show (r, n);
      all += now_us () - t0;
    }
  uint32_t us = (uint32_t) ((stats ()->cache_ns - c0) / 1000u);
  fprintf (out, "  %s  %s: %u us of cache work a present, %u us to the end of the wait\n", bad ? "FAIL" : "ok  ", what,
	   us / 20, (unsigned) (all / 20));
  fails += bad != 0;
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
  unsigned ver = 0, v3d = 0, hz = 0;
  sys_info (&ver, &v3d, &hz);
  fprintf (out, "CacheTest: V3DRender 0.%u\n", ver);
  uint8_t *raw = malloc (PITCH * FH + 8192);
  if (!raw)
    return 1;
  frame = (uint32_t *) (((uintptr_t) raw + 4095) & ~(uintptr_t) 4095);
  uint32_t bytes = (PITCH * FH + 4095) & ~4095u;
  if (r3d ("RISC3D_Import", ctx, (unsigned) (uintptr_t) frame, bytes, 0, &handle))
    {
      fprintf (out, "FAIL: RISC3D_Import\n");
      return 1;
    }
  struct sys_screen s;
  if (sys_screen (&s))
    return 1;
  struct rect whole = { 0, 0, FW, FH, 0, 0 }, small = { 200, 200, 64, 64, 200, 200 }, many[64];
  for (int i = 0; i < 64; i++)
    many[i] = (struct rect) { i % 8 * 80, i / 8 * 40, 32, 16, i % 8 * 80, i / 8 * 40 };
  static const char *const modes[3] = { "auto", "whole", "address" };
  int n = ver >= 66 ? 3 : 1;
  for (int m = 0; m < n; m++)
    {
      char cmd[40];
      snprintf (cmd, sizeof cmd, "V3DRender cache %s", modes[m]);
      if (ver >= 66)
	sys_cli (cmd);
      fprintf (out, "%s:\n", ver >= 66 ? cmd : "as this version does it");
      cost ("a whole 1920x1080 frame", &whole, 1);
      cost ("one 64x64 rectangle", &small, 1);
      cost ("64 rectangles of 32x16", many, 64);
    }
  if (s.log2bpp == 5 && s.width >= DX + WW && s.height >= DY + WH)
    {
      pthread_t t;
      pthread_mwc_default_np (1);
      if (pthread_create (&t, 0, painter, 0))
	fprintf (out, "no thread\n");
      else
	{
	  for (int m = n - 1; m >= 0; m--)
	    {
	      char cmd[40], how[100];
	      snprintf (cmd, sizeof cmd, "V3DRender cache %s", modes[m]);
	      if (ver >= 66)
		sys_cli (cmd);
	      snprintf (how, sizeof how, "drawn on another core, %s", ver >= 66 ? cmd : "as this version does it");
	      other_core (&s, how);
	    }
	  stop = 1;
	  pthread_join (t, 0);
	}
    }
  else
    fprintf (out, "the other core's frame needs a 32 bpp screen: skipped\n");
  if (ver >= 66)
    sys_cli ("V3DRender cache auto");
  {
    unsigned worst = 0, late = 0, bad = 0;
    uint64_t all = 0;
    for (int k = 0; k < 2000; k++)
      {
	uint64_t t0 = now_us ();
	bad += show (&small, 1) != 0;
	unsigned us = (unsigned) (now_us () - t0);
	all += us;
	late += us > 2000;
	if (us > worst)
	  worst = us;
      }
    fprintf (out, "  %s  2000 presents of 64x64, each waited for: %u us on average, the longest %u, %u over 2 ms\n",
	     bad ? "FAIL" : "ok  ", (unsigned) (all / 2000), worst, late);
    fails += bad != 0;
  }
  r3d ("RISC3D_Release", ctx, handle, 0, 0, 0);
  _swix (Wimp_ForceRedraw, _INR (0, 4), -1, 0, 0, 0x7FFF, 0x7FFF);
  sys_risc3d_close ((int) ctx);
  fprintf (out, fails ? "%u failed.\n" : "All passed.\n", fails);
  if (out != stdout)
    fclose (out);
  free (raw);
  return fails != 0;
}
