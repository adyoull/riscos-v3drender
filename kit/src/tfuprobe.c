/* tfuprobe.c: finds which of the TFU's input types (ICFG TTYPE) convert
   YUV to RGB on the Pi 4 (V3D 4.2). Broadcom never published them; Linux
   and Mesa pass ICFG and the four coefficient registers through.

   A 64x16 test image of four bands of known colours (BT.601 video range:
   red, green, blue, white) in three layouts: Y with interleaved UV
   (NV12), Y with separate U and V (I420), and the same with U and V the
   other way round. For each type 0-511 and each layout, a TFU job turns
   it into a UIF (no XOR) RGBA8888 image with the default coefficients
   (COEF0's USECOEF clear); the centre pixel of each band is read back.
   A line is written for each job that changed the output, marked "**"
   when all four bands are within 24 of the expected colour.

   TFUProbe [first [last]] [-f first-format last-format] [-c coef0 coef1 coef2 coef3] [-o file]
   (-f: the ICFG input formats tried, default 0 0: raster)

   SPDX-License-Identifier: GPL-2.0-or-later
   Copyright (c) 2026 Andrew Youll */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "drm/drm.h"
#include "drm/v3d_drm.h"
#include "v3djob.h"
#include "tiling.h"

static int file;
static uint32_t sync;
static FILE *out;
static unsigned cstride = 32;	/* -s: I420's chroma rows at the full Y stride */

#define W 64u
#define H 16u
#define Y_OFF 0u
#define U_OFF 8192u
#define V_OFF 12288u
#define UV_OFF 16384u
#define SRC_BYTES 32768u

struct bo { uint32_t handle, gpu; uint8_t *cpu; };

static int
ioctl_ (uint32_t req, void *arg)
{
  const char *err = 0;
  int r = sys_ioctl (file, req, arg, &err);
  if (err)
    {
      fprintf (stderr, "V3DRender_Ioctl: %s\n", err);
      return -9999;
    }
  return r;
}

static int
bo_new (struct bo *b, uint32_t size)
{
  struct drm_v3d_create_bo c = { .size = size };
  int r = ioctl_ (DRM_IOCTL_V3D_CREATE_BO, &c);
  if (r)
    return r;
  struct drm_v3d_mmap_bo m = { .handle = c.handle };
  r = ioctl_ (DRM_IOCTL_V3D_MMAP_BO, &m);
  b->handle = c.handle;
  b->gpu = c.offset;
  b->cpu = (uint8_t *) (uintptr_t) m.offset;
  return r;
}

static int
wait_sync (unsigned cs)
{
  struct drm_syncobj_wait w = {
    .handles = (uintptr_t) &sync,
    .timeout_nsec = (int64_t) (now_cs () + cs) * 10000000,
    .count_handles = 1,
    .flags = DRM_SYNCOBJ_WAIT_FLAGS_WAIT_ALL,
  };
  return ioctl_ (DRM_IOCTL_SYNCOBJ_WAIT, &w);
}

/* the bands: Y, U (Cb), V (Cr), and the RGB BT.601 video range gives */
static const struct { uint8_t y, u, v, r, g, b; const char *name; } band[4] = {
  { 81, 90, 240, 255, 0, 0, "red" },
  { 145, 54, 34, 0, 255, 0, "green" },
  { 41, 240, 110, 0, 0, 255, "blue" },
  { 235, 128, 128, 255, 255, 255, "white" },
};

static void
fill (uint8_t *s)
{
  memset (s, 0, SRC_BYTES);
  for (uint32_t y = 0; y < H; y++)
    for (uint32_t x = 0; x < W; x++)
      s[Y_OFF + y * W + x] = band[y / 4].y;
  for (uint32_t y = 0; y < H / 2; y++)
    for (uint32_t x = 0; x < W / 2; x++)
      {
	int b = (int) (y * 2 / 4);
	s[U_OFF + y * cstride + x] = band[b].u;
	s[V_OFF + y * cstride + x] = band[b].v;
	s[UV_OFF + y * W + 2 * x] = band[b].u;
	s[UV_OFF + y * W + 2 * x + 1] = band[b].v;
      }
}

static int
near (uint32_t px, int r, int g, int b)
{
  int pr = px & 0xFF, pg = (px >> 8) & 0xFF, pb = (px >> 16) & 0xFF;
  return abs (pr - r) <= 24 && abs (pg - g) <= 24 && abs (pb - b) <= 24;
}

int
main (int argc, char **argv)
{
  unsigned first = 0, last = 511, ffirst = 0, flast = 0;
  uint32_t coef[4] = { 0, 0, 0, 0 };
  int nargs = 0;
  out = stdout;
  for (int i = 1; i < argc; i++)
    if (!strcmp (argv[i], "-o") && i + 1 < argc)
      {
	out = fopen (argv[++i], "w");
	if (!out)
	  {
	    fprintf (stderr, "can't write %s\n", argv[i]);
	    return 1;
	  }
      }
    else if (!strcmp (argv[i], "-s"))
      cstride = W;
    else if (!strcmp (argv[i], "-f") && i + 2 < argc)
      {
	ffirst = (unsigned) strtoul (argv[++i], 0, 0);
	flast = (unsigned) strtoul (argv[++i], 0, 0);
      }
    else if (!strcmp (argv[i], "-c") && i + 4 < argc)
      for (int k = 0; k < 4; k++)
	coef[k] = (uint32_t) strtoul (argv[++i], 0, 0);
    else if (nargs++ == 0)
      first = last = (unsigned) strtoul (argv[i], 0, 0);
    else
      last = (unsigned) strtoul (argv[i], 0, 0);

  const char *e = sys_open (&file);
  if (e)
    {
      fprintf (stderr, "%s\n", e);
      return 1;
    }
  struct drm_syncobj_create sc = { .flags = 0 };
  ioctl_ (DRM_IOCTL_SYNCOBJ_CREATE, &sc);
  sync = sc.handle;
  struct bo src, dst;
  if (bo_new (&src, SRC_BYTES) || bo_new (&dst, 8192))
    {
      fprintf (stderr, "no buffers\n");
      return 1;
    }
  fill (src.cpu);
  fprintf (out, "I420 chroma stride %u\n", cstride);
  fprintf (out, "TFUProbe: types %u-%u, coefficients &%08X &%08X &%08X &%08X\n",
	   first, last, (unsigned) coef[0], (unsigned) coef[1], (unsigned) coef[2], (unsigned) coef[3]);
  fprintf (out, "expected (RGBA8888 words): red &FF0000FF, green &FF00FF00, blue &FFFF0000, white &FFFFFFFF\n");
  static const char *const lname[3] = { "NV12 (ICA=UV)", "I420 (ICA=U, IUA=V)", "I420 (ICA=V, IUA=U)" };
  unsigned timeouts = 0, jobs = 0, changed = 0, hits = 0;
  for (unsigned fm = ffirst; fm <= flast; fm++)
  for (unsigned t = first; t <= last && timeouts < 6; t++)
    for (int l = 0; l < 3 && timeouts < 6; l++)
      {
	uint32_t *d = (uint32_t *) dst.cpu;
	for (unsigned i = 0; i < 8192 / 4; i++)
	  d[i] = 0xDEADBEEF;
	struct drm_v3d_submit_tfu j = {
	  .icfg = (fm << 18) | (t << 9),	/* the format and type tried */
	  .iia = src.gpu + Y_OFF,
	  .iis = W,
	  .ica = src.gpu + (l == 0 ? UV_OFF : l == 1 ? U_OFF : V_OFF),
	  .iua = l == 0 ? 0 : src.gpu + (l == 1 ? V_OFF : U_OFF),
	  .ioa = dst.gpu | (6u << 3),		/* UIF, no XOR */
	  .ios = (H << 16) | W,
	  .coef = { coef[0], coef[1], coef[2], coef[3] },
	  .bo_handles = { dst.handle, src.handle },
	  .out_sync = sync,
	};
	int r = ioctl_ (DRM_IOCTL_V3D_SUBMIT_TFU, &j);
	int w = r == 0 ? wait_sync (100) : r;
	jobs++;
	if (w == -62)
	  {
	    timeouts++;
	    fprintf (out, "fmt %2u type %3u %-20s: timed out\n", fm, t, lname[l]);
	    continue;
	  }
	if (r || w)
	  {
	    fprintf (out, "fmt %2u type %3u %-20s: submit %d, wait %d\n", fm, t, lname[l], r, w);
	    continue;
	  }
	uint32_t px[4];
	int same = 1, all = 1;
	for (int b = 0; b < 4; b++)
	  {
	    px[b] = d[uif_pixel_offset (H, 33, (uint32_t) b * 4 + 1, 0) / 4];
	    if (px[b] != 0xDEADBEEF)
	      same = 0;
	    if (!near (px[b], band[b].r, band[b].g, band[b].b))
	      all = 0;
	  }
	if (same)
	  continue;
	changed++;
	hits += all;
	fprintf (out, "fmt %2u type %3u %-20s: %s &%08X &%08X &%08X &%08X\n", fm, t, lname[l], all ? "**" : "  ",
		 (unsigned) px[0], (unsigned) px[1], (unsigned) px[2], (unsigned) px[3]);
	if (all)
	  {
	    /* every pixel of the image, for the matching ones */
	    unsigned bad = 0;
	    for (uint32_t y = 0; y < H; y++)
	      for (uint32_t x = 0; x < W; x++)
		if (!near (d[uif_pixel_offset (H, x, y, 0) / 4], band[y / 4].r, band[y / 4].g, band[y / 4].b))
		  bad++;
	    fprintf (out, "    every pixel: %u of %u off\n", bad, W * H);
	  }
      }
  fprintf (out, "%u jobs, %u changed the output, %u matched every band, %u timed out\n",
	   jobs, changed, hits, timeouts);
  if (out != stdout)
    fclose (out);
  sys_close (file);
  return 0;
}
