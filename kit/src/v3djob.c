/* v3djob.c: V3DRender's first GPU jobs on a Raspberry Pi 4.

   1. A 128x128 frame cleared to a colour by a bin job and a render job
      (V3DRender's queues, the GPU's MMU, its interrupt, the wait). Every
      pixel is read back and checked; the bytes around the image must be
      untouched.
   2. The same at 1920x1080, then 200 frames in a row, alternating two
      colours, timed.
   3. "V3DJob hang" only: a bin job that never ends (it waits for a
      semaphore). V3DRender should
      notice after 500 ms, reset the GPU, end the job, and the next frame
      should work.

   Writes what it finds to the screen, and with "-o file" adds it to
   that file too. The calls to RISC OS are in v3djob_riscos.c (SWIs, by
   number: provisional); test/host/jobhost.c gives the same calls on the
   build machine, against V3DRender's core and a simulated GPU.

   SPDX-License-Identifier: GPL-2.0-or-later
   Copyright (c) 2026 Andrew Youll */
#include <math.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "clbuild.h"
#include "drm/drm.h"
#include "drm/v3d_drm.h"
#include "v3djob.h"
#include "tiling.h"
#include "csd_prog.h"
#include "scale_progs.h"
#include "v3d_scale.h"

static int file, fails;
static FILE *results;
static const char *results_path;

/* to the screen, and to the results file when there is one */
static void
say (const char *fmt, ...)
{
  va_list a;
  va_start (a, fmt);
  vprintf (fmt, a);
  va_end (a);
  if (results)
    {
      va_start (a, fmt);
      vfprintf (results, fmt, a);
      va_end (a);
    }
}
#define printf say

static int
ioctl_ (uint32_t req, void *arg)
{
  const char *err = 0;
  int r = sys_ioctl (file, req, arg, &err);
  if (err)
    {
      printf ("V3DRender_Ioctl: %s\n", err);
      return -9999;
    }
  return r;
}

static void
check (int cond, const char *what)
{
  printf ("  %s  %s\n", cond ? "ok  " : "FAIL", what);
  if (!cond)
    fails++;
}

struct bo { uint32_t handle, gpu; uint8_t *cpu; uint32_t size; };

static uint32_t bo_flags;		/* for the next bo_new (0.11) */

static int
bo_new (struct bo *b, uint32_t size)
{
  struct drm_v3d_create_bo c = { .size = size, .flags = bo_flags };
  int r = ioctl_ (DRM_IOCTL_V3D_CREATE_BO, &c);
  if (r)
    {
      printf ("  CREATE_BO %u bytes: %d\n", size, r);
      return r;
    }
  struct drm_v3d_mmap_bo m = { .handle = c.handle };
  r = ioctl_ (DRM_IOCTL_V3D_MMAP_BO, &m);
  b->handle = c.handle;
  b->gpu = c.offset;
  b->cpu = (uint8_t *) (uintptr_t) m.offset;
  b->size = size;
  return r;
}

static uint32_t import_flags;		/* (0.40) bo_import's flags */
static int scale_one;			/* (0.40) V3DJob scale1 */

/* (0.11) the program's own memory as a BO */
static int
bo_import (struct bo *b, uint8_t *mem, uint32_t size)
{
  struct drm_riscos_import_memory im = { .address = (uintptr_t) mem, .size = size, .flags = import_flags };
  int r = ioctl_ (DRM_IOCTL_RISCOS_IMPORT_MEMORY, &im);
  if (r)
    {
      printf ("  IMPORT_MEMORY %u bytes at &%08X: %d\n", size, (unsigned) im.address, r);
      return r;
    }
  struct drm_v3d_mmap_bo m = { .handle = im.handle };
  r = ioctl_ (DRM_IOCTL_V3D_MMAP_BO, &m);
  b->handle = im.handle;
  b->gpu = im.offset;
  b->cpu = (uint8_t *) (uintptr_t) m.offset;
  b->size = size;
  return r;
}

static uint8_t *import_mem;		/* frame_new's target, if set (0.11) */

static void
bo_free (struct bo *b)
{
  struct drm_gem_close c = { .handle = b->handle };
  if (b->handle)
    ioctl_ (DRM_IOCTL_GEM_CLOSE, &c);
  b->handle = 0;
}

static uint32_t sync;

/* waits for the sync object; 0, or -62 (ETIME) after the time in cs */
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

struct frame
{
  struct bo target, alloc, state, lists;
  struct clear_job j;
  uint32_t qms;				/* the binner's memory given (0: all) */
};

static int
frame_new (struct frame *f, uint32_t w, uint32_t h, int hang)
{
  memset (f, 0, sizeof *f);
  uint32_t asize, ssize;
  clear_job_sizes (w, h, &asize, &ssize);
  /* the image has 4 KB of guard either side */
  uint32_t tsize = (w * h * 4 + 8192 + 4095) & ~4095u;
  if ((import_mem ? bo_import (&f->target, import_mem, tsize) : bo_new (&f->target, tsize))
      || (bo_flags = 0, 0) || bo_new (&f->alloc, asize)
      || bo_new (&f->state, ssize) || bo_new (&f->lists, 3 * 65536))
    return -1;
  struct clear_job *j = &f->j;
  j->width = w;
  j->height = h;
  j->stride = w * 4;
  j->target = f->target.gpu + 4096;
  j->tile_alloc = f->alloc.gpu;
  j->tile_state = f->state.gpu;
  j->bcl = f->lists.cpu;
  j->bcl_gpu = f->lists.gpu;
  j->gen = f->lists.cpu + 65536;
  j->gen_gpu = f->lists.gpu + 65536;
  j->rcl = f->lists.cpu + 2 * 65536;
  j->rcl_gpu = f->lists.gpu + 2 * 65536;
  j->hang = hang;
  return 0;
}

static int
frame_submit (struct frame *f, uint32_t colour)
{
  f->j.colour = colour;
  clear_job_build (&f->j);
  uint32_t handles[4] = { f->target.handle, f->alloc.handle, f->state.handle, f->lists.handle };
  struct drm_v3d_submit_cl s = {
    .bcl_start = f->j.bcl_gpu, .bcl_end = f->j.bcl_gpu + f->j.bcl_len,
    .rcl_start = f->j.rcl_gpu, .rcl_end = f->j.rcl_gpu + f->j.rcl_len,
    .qma = f->alloc.gpu, .qms = f->qms ? f->qms : f->alloc.size, .qts = f->state.gpu,
    .bo_handles = (uintptr_t) handles, .bo_handle_count = 4,
    .out_sync = sync,
  };
  return ioctl_ (DRM_IOCTL_V3D_SUBMIT_CL, &s);
}

static void
frame_free (struct frame *f)
{
  bo_free (&f->target);
  bo_free (&f->alloc);
  bo_free (&f->state);
  bo_free (&f->lists);
}

/* every pixel the colour, the guard bytes untouched */
static int
frame_check (struct frame *f, uint32_t colour, uint32_t guard)
{
  uint32_t *p = (uint32_t *) (f->target.cpu + 4096);
  uint32_t n = f->j.width * f->j.height, bad = 0, first = 0, firstv = 0;
  for (uint32_t i = 0; i < n; i++)
    if (p[i] != colour && !bad++)
      first = i, firstv = p[i];
  uint32_t *g0 = (uint32_t *) f->target.cpu, *g1 = p + n, gbad = 0;
  for (int i = 0; i < 1024; i++)
    gbad += (g0[i] != guard) + (g1[i] != guard);
  if (bad)
    printf ("    %u of %u pixels wrong; the first at (%u,%u) is &%08X\n", bad, n,
	    first % f->j.width, first / f->j.width, firstv);
  if (gbad)
    printf ("    %u guard words changed\n", gbad);
  return !bad && !gbad;
}

static void
fill (struct frame *f, uint32_t v)
{
  uint32_t *p = (uint32_t *) f->target.cpu;
  for (uint32_t i = 0; i < f->target.size / 4; i++)
    p[i] = v;
}

static void
status (void)
{
  printf ("\n");
  sys_status (results_path);
}

/* ---- kit 3 ---- */

static const uint32_t *
stats (void)
{
  return sys_stats ();
}

enum { ST_JOBS = 0, ST_IRQS = 5, ST_IRQS_EMPTY, ST_OVERFLOWS, ST_OVERFLOW_MISSES, ST_MMU_ERRORS };
/* (0.40) struct v3d_stats' cache_cleans, cache_invals, cache_skipped */
enum { ST_CACHE_CLEANS = 94, ST_CACHE_INVALS = 95, ST_CACHE_SKIPPED = 118 };

/* the TFU copies a raster image into one of the GPU's tiled layouts, as
   Mesa's v3dX(tfu) does for a blit (32-bit pixels as R32F: no conversion);
   each pixel is checked where Mesa's tiling code says it goes */
static void
test_tfu (const char *name, uint32_t w, uint32_t h, uint32_t format, int layout)
{
  struct bo src, dst;
  uint32_t bytes = w * h * 4;
  if (bo_new (&src, bytes) || bo_new (&dst, bytes + 4096))
    {
      check (0, "buffers for the TFU");
      return;
    }
  uint32_t *s = (uint32_t *) src.cpu, *d = (uint32_t *) dst.cpu;
  for (uint32_t y = 0; y < h; y++)
    for (uint32_t x = 0; x < w; x++)
      s[y * w + x] = 0xA5000000u | (y << 12) | x;
  for (uint32_t i = 0; i < (bytes + 4096) / 4; i++)
    d[i] = 0xDEADBEEF;
  struct drm_v3d_submit_tfu t = {
    .icfg = (0u << 18) | (29u << 9),		/* raster in; R32F */
    .iia = src.gpu, .iis = w,			/* stride in pixels */
    .ioa = dst.gpu | (format << 3),
    .ios = (h << 16) | w,
    .bo_handles = { dst.handle, src.handle },
    .out_sync = sync,
  };
  unsigned t0 = now_cs ();
  int r = ioctl_ (DRM_IOCTL_V3D_SUBMIT_TFU, &t);
  int w8 = r == 0 ? wait_sync (200) : r;
  char what[120];
  snprintf (what, sizeof what, "TFU %ux%u raster -> %s: done in %u cs", w, h, name, now_cs () - t0);
  check (r == 0 && w8 == 0 && now_cs () - t0 < 40, what);
  uint32_t bad = 0, firstx = 0, firsty = 0, got = 0;
  for (uint32_t y = 0; y < h; y++)
    for (uint32_t x = 0; x < w; x++)
      {
	uint32_t off = layout == 0 ? lt_pixel_offset (x, y)
		       : uif_pixel_offset (h, x, y, layout == 2);
	uint32_t v = d[off / 4];
	if (v != s[y * w + x] && !bad++)
	  firstx = x, firsty = y, got = v;
      }
  uint32_t guard = 0;
  for (uint32_t i = bytes / 4; i < (bytes + 4096) / 4; i++)
    guard += d[i] != 0xDEADBEEF;
  if (bad)
    printf ("    %u of %u pixels not where Mesa puts them; (%u,%u) has &%08X\n",
	    bad, w * h, firstx, firsty, got);
  snprintf (what, sizeof what, "every pixel where Mesa's tiling puts it%s",
	    guard ? " (but the memory after it was written)" : "");
  check (!bad && !guard, what);
  bo_free (&src);
  bo_free (&dst);
}

/* a compute dispatch: one workgroup of 16 runs csd_prog (made with
   Mesa's QPU packer), which stores a value from its uniforms at an
   address from its uniforms; then the cache clean */
static void
test_csd (void)
{
  struct bo code, unif, out;
  if (bo_new (&code, 4096) || bo_new (&unif, 4096) || bo_new (&out, 4096))
    {
      check (0, "buffers for the compute job");
      return;
    }
  memcpy (code.cpu, csd_prog, sizeof csd_prog);
  uint32_t *o = (uint32_t *) out.cpu;
  for (int i = 0; i < 1024; i++)
    o[i] = 0xDEADBEEF;
  uint32_t *u = (uint32_t *) unif.cpu;
  u[0] = 0xC0DE1234;
  u[1] = out.gpu + 256;
  uint32_t handles[3] = { code.handle, unif.handle, out.handle };
  struct drm_v3d_submit_csd c = {
    .cfg = { 1u << 16, 1u << 16, 1u << 16,		/* 1x1x1 workgroups */
	     (1u << 8) | (0u << 12) | 16,		/* 1 per supergroup, 1 batch, 16 each */
	     0,						/* batches - 1 (V3D 4.2) */
	     /* the program; propagate NaNs; single segment: its only thrsw
		is the end, so it starts after the "last thrsw" (Mesa's
		single_seg; without this the QPU runs past the end: kit 3) */
	     code.gpu | 4 | 2,
	     unif.gpu },
    .bo_handles = (uintptr_t) handles, .bo_handle_count = 3,
    .out_sync = sync,
  };
  uint32_t before = stats ()[ST_JOBS + V3D_CSD];
  unsigned t0 = now_cs ();
  int r = ioctl_ (DRM_IOCTL_V3D_SUBMIT_CSD, &c);
  int w8 = r == 0 ? wait_sync (200) : r;
  char what[120];
  snprintf (what, sizeof what, "compute job done in %u cs (its interrupt came)", now_cs () - t0);
  check (r == 0 && w8 == 0 && now_cs () - t0 < 40, what);
  check (stats ()[ST_JOBS + V3D_CSD] == before + 1, "counted as a compute job");
  if (o[64] != 0xC0DE1234)
    printf ("    the word reads &%08X\n", o[64]);
  check (o[64] == 0xC0DE1234, "the GPU's program stored &C0DE1234 where it was told");
  int others = 0;
  for (int i = 0; i < 1024; i++)
    others += i != 64 && o[i] != 0xDEADBEEF;
  check (!others, "and nothing else");
  bo_free (&code);
  bo_free (&unif);
  bo_free (&out);
}

/* Test 8 (kit 5): a compute dispatch of many workgroups, each writing
   its own number, so that threads run on every QPU. Mesa's programs on
   the Pi 4 draw a few tiles, then stop with pixels waiting for fragment
   shaders; if some QPUs never finish a thread, this stops too. */
static unsigned csd_nops;		/* (0.47) no-ops put first in each thread */
static unsigned csd_sg = 1;		/* (0.47) workgroups a supergroup (1-15) */

static void
test_csd_wide (unsigned groups)
{
  struct bo code, unif, out;
  if (csd_nops > 1000)
    csd_nops = 1000;
  if (bo_new (&code, 16384) || bo_new (&unif, 4096) || bo_new (&out, groups * 4 + 4096))
    {
      check (0, "buffers for the compute job");
      return;
    }
  for (unsigned i = 0; i < csd_nops; i++)	/* nop ; nop */
    ((uint64_t *) code.cpu)[i] = 0x3c003186bb800000ull;
  memcpy ((uint64_t *) code.cpu + csd_nops, csd_wide, sizeof csd_wide);
  uint32_t *o = (uint32_t *) out.cpu;
  for (unsigned i = 0; i < groups + 1024; i++)
    o[i] = 0xDEADBEEF;
  uint32_t *u = (uint32_t *) unif.cpu;
  u[0] = 2;
  u[1] = out.gpu;
  uint32_t handles[3] = { code.handle, unif.handle, out.handle };
  struct drm_v3d_submit_csd c = {
    .cfg = { groups << 16, 1u << 16, 1u << 16,
	     (csd_sg << 8) | ((csd_sg - 1) << 12) | 16,	/* n per supergroup (batches as many), 16 each */
	     groups - 1,				/* batches - 1 */
	     code.gpu | 4 | 2,				/* propagate NaNs; single segment */
	     unif.gpu },
    .bo_handles = (uintptr_t) handles, .bo_handle_count = 3,
    .out_sync = sync,
  };
  unsigned t0 = now_cs ();
  int r = ioctl_ (DRM_IOCTL_V3D_SUBMIT_CSD, &c);
  int w8 = r == 0 ? wait_sync (200) : r;
  char what[120];
  snprintf (what, sizeof what, "%u workgroups done in %u cs (no reset)", groups, now_cs () - t0);
  check (r == 0 && w8 == 0 && now_cs () - t0 < 40, what);
  unsigned wrong = 0, first = 0;
  for (unsigned i = 0; i < groups; i++)
    if (o[i] != i && !wrong++)
      first = i;
  if (wrong)
    printf ("    %u workgroups didn't write theirs; the first is %u (reads &%08X)\n",
	    wrong, first, o[first]);
  check (!wrong, "every workgroup wrote its number");
  unsigned others = 0;
  for (unsigned i = groups; i < groups + 1024; i++)
    others += o[i] != 0xDEADBEEF;
  check (!others, "and nothing else");
  bo_free (&code);
  bo_free (&unif);
  bo_free (&out);
}

/* Test 11 (0.11): a frame drawn into a BO the CPU maps cacheable, and
   into the program's own memory (imported). The CPU reads each frame
   back, as riscos-mesa does, timed. Before each job the CPU has read the
   whole target (its lines are in the cache), so a missing invalidate
   would show the old contents. */
static uint32_t
read_all (struct frame *f, unsigned *cs)
{
  unsigned t0 = now_cs ();
  uint32_t sum = 0;
  const volatile uint32_t *p = (const uint32_t *) (f->target.cpu + 4096);
  for (int rep = 0; rep < 10; rep++)
    for (uint32_t i = 0; i < f->j.width * f->j.height; i++)
      sum += p[i];
  *cs = now_cs () - t0;
  return sum;
}

/* (0.14) Mesa writes its vertex data, uniforms and lists into BOs with
   the CPU: how fast does it write to each kind of memory? memset (STM
   bursts, as memcpy) 10 times over the frame. */
static void
write_all (struct frame *f, unsigned *cs)
{
  unsigned t0 = now_cs ();
  for (int rep = 0; rep < 10; rep++)
    memset (f->target.cpu + 4096, rep, f->j.width * f->j.height * 4);
  *cs = now_cs () - t0;
}

static void
test_cached_frame (const char *what, uint32_t w, uint32_t h, int mode)
{
  struct frame f;
  uint8_t *mem = 0;
  if (mode == 2)
    {
      uint32_t tsize = (w * h * 4 + 8192 + 4095) & ~4095u;
      mem = malloc (tsize + 4096);
      if (!mem)
	{
	  check (0, "memory to import");
	  return;
	}
      import_mem = (uint8_t *) (((uintptr_t) mem + 4095) & ~(uintptr_t) 4095);
    }
  bo_flags = mode == 1 ? DRM_RISCOS_BO_CPU_CACHED : 0;
  int r = frame_new (&f, w, h, 0);
  import_mem = 0;
  bo_flags = 0;
  if (r)
    {
      check (0, what);
      free (mem);
      return;
    }
  unsigned cs;
  write_all (&f, &cs);
  uint32_t wmb = w * h * 4 * 10 / 1048576;
  if (cs)
    printf ("    the CPU wrote the frame 10 times in %u cs: %u MB/s (0.14)\n", cs, wmb * 100 / cs);
  else
    printf ("    the CPU wrote the frame 10 times in under 1 cs\n");
  fill (&f, 0xDEADBEEF);
  read_all (&f, &cs);			/* the old contents into the cache */
  r = frame_submit (&f, 0xFF336699);
  check (r == 0 && wait_sync (200) == 0, what);
  check (frame_check (&f, 0xFF336699, 0xDEADBEEF), "every pixel the GPU's, the guards the CPU's");
  read_all (&f, &cs);
  uint32_t mb = w * h * 4 * 10 / 1048576;
  if (cs)
    printf ("    the CPU read the frame 10 times in %u cs: %u MB/s\n", cs, mb * 100 / cs);
  else
    printf ("    the CPU read the frame 10 times in under 1 cs\n");
  /* a second frame on the same BO: clean before, invalidate after again */
  r = frame_submit (&f, 0xFF0000FF);
  check (r == 0 && wait_sync (200) == 0 && frame_check (&f, 0xFF0000FF, 0xDEADBEEF),
	 "and a second frame on the same memory");
  frame_free (&f);
  free (mem);
}

/* Test 12 (0.12): where an 8 MB buffer's pages are. V3DRender keeps
   above 1 GB where it can, leaving the VideoCore's 1 GB to VCHIQ and
   ReelHWAccel. Read from the GPU's page table (V3DRender_Debug 0). */
static void
test_where (void)
{
  struct bo b;
  if (bo_new (&b, 8u << 20))
    {
      check (0, "an 8 MB buffer");
      return;
    }
  unsigned pages = b.size >> 12, high = 0, runs = 0, unread = 0, e1m = 0, e64k = 0;
  uint64_t lowest = ~0ull, prev = 0;
  for (unsigned i = 0; i < pages; i++)
    {
      uint32_t pte = sys_pte (b.gpu + i * 4096);
      if (!(pte & 1u << 28))
	{
	  unread++;
	  continue;
	}
      uint64_t pa = (uint64_t) (pte & 0x0FFFFFFFu) << 12;
      high += pa >= 0x40000000u;
      e1m += pte >> 31 & 1;
      e64k += pte >> 30 & 1;
      if (pa < lowest)
	lowest = pa;
      if (!i || pa != prev + 4096)
	runs++;
      prev = pa;
    }
  unsigned ram = sys_ram_mb ();
  printf ("    %u pages: %u above 1 GB, %u below, in %u contiguous run%s; lowest &%llX (RAM %u MB)\n",
	  pages, high, pages - high - unread, runs, runs == 1 ? "" : "s",
	  (unsigned long long) lowest, ram);
  printf ("    GPU address &%08X; pages in 1 MB entries %u, in 64 KB entries %u (0.13)\n",
	  (unsigned) b.gpu, e1m, e64k);
  check (!unread, "every page's entry read (V3DRender_Debug 0)");
  if (ram > 1024 + 64)
    {
      check (high == pages, "all of it above 1 GB, out of the VideoCore's way");
      check ((b.gpu & 0xFFFFF) == 0 && e1m == pages,
	     "on a 1 MB GPU address, all in 1 MB entries (fewer GPU TLB misses)");
    }
  else
    printf ("    (1 GB of RAM or unknown: nothing to check)\n");
  bo_free (&b);
}

/* Test 13 (0.13): riscos-mesa's other asks. The GPU time of this
   program's jobs (DRM_IOCTL_RISCOS_FILE_STATS), and imports marked as
   memory the CPU doesn't cache (DRM_RISCOS_IMPORT_UNCACHED). */
static void
test_stats (void)
{
  static const char *const qn[5] = { "bin", "render", "TFU", "compute", "cache clean" };
  struct drm_riscos_file_stats st;
  memset (&st, 0, sizeof st);
  int r = ioctl_ (DRM_IOCTL_RISCOS_FILE_STATS, &st);
  check (r == 0, "FILE_STATS");
  if (r)
    return;
  for (int q = 0; q < 5; q++)
    printf ("    %-12s this program %5u jobs, %6u us; everyone %6u jobs, %7u us\n", qn[q],
	    st.file[q].jobs, (unsigned) (st.file[q].busy_ns / 1000), st.all[q].jobs,
	    (unsigned) (st.all[q].busy_ns / 1000));
  check (st.file[V3D_BIN].jobs > 200 && st.file[V3D_RENDER].jobs > 200
	 && st.file[V3D_TFU].jobs >= 3 && st.file[V3D_CSD].jobs >= 3,
	 "this program's jobs counted (200+ frames, 3 TFU, 3 compute)");
  check (st.file[V3D_RENDER].busy_ns > 0 && st.file[V3D_RENDER].busy_ns < 60000000000ull
	 && st.all[V3D_RENDER].busy_ns >= st.file[V3D_RENDER].busy_ns,
	 "and their GPU time (within everyone's)");

  static uint8_t mem[3 * 4096];
  uint8_t *p = (uint8_t *) (((uintptr_t) mem + 4095) & ~(uintptr_t) 4095);
  struct drm_riscos_import_memory im = { .address = (uintptr_t) p, .size = 4096,
					 .flags = DRM_RISCOS_IMPORT_UNCACHED };
  r = ioctl_ (DRM_IOCTL_RISCOS_IMPORT_MEMORY, &im);
  check (r == 0, "IMPORT_MEMORY with DRM_RISCOS_IMPORT_UNCACHED accepted");
  struct drm_gem_close c = { .handle = im.handle };
  if (!r)
    ioctl_ (DRM_IOCTL_GEM_CLOSE, &c);
  im.flags = 0x100;
  check (ioctl_ (DRM_IOCTL_RISCOS_IMPORT_MEMORY, &im) == -22, "an unknown import flag refused (EINVAL)");
}

/* Test 17 (0.40): memory imported with DRM_RISCOS_IMPORT_NO_CPU_WRITES and
   NO_CPU_READS (an overlay buffer the GPU draws and the display shows)
   is cleaned once at the import and then left alone: no clean before
   each job, no invalidate after. A 1080p frame (above the whole-cache
   threshold), drawn 10 times on it, timed against the same without the
   promises. */
static void
test_promised (void)
{
  uint32_t w = 1920, h = 1080, tsize = (w * h * 4 + 8192 + 4095) & ~4095u;
  uint8_t *mem = malloc (tsize + 4096);
  if (!mem)
    {
      check (0, "memory to import");
      return;
    }
  for (int promised = 0; promised < 2; promised++)
    {
      struct frame f;
      import_mem = (uint8_t *) (((uintptr_t) mem + 4095) & ~(uintptr_t) 4095);
      import_flags = promised ? DRM_RISCOS_IMPORT_NO_CPU_WRITES | DRM_RISCOS_IMPORT_NO_CPU_READS : 0;
      int r = frame_new (&f, w, h, 0);
      import_mem = 0;
      import_flags = 0;
      if (r)
	{
	  check (0, promised ? "an import with both promises" : "an import without");
	  break;
	}
      uint32_t const *st = stats ();
      uint32_t c0 = st[ST_CACHE_CLEANS], i0 = st[ST_CACHE_INVALS], k0 = st[ST_CACHE_SKIPPED];
      unsigned t0 = now_cs ();
      int ok = 1;
      for (int i = 0; i < 10 && ok; i++)
	ok = frame_submit (&f, 0xFF000000u | (uint32_t) i) == 0 && wait_sync (200) == 0;
      /* the program's next call is when invalidates are done */
      struct drm_v3d_get_param gp = { .param = DRM_V3D_PARAM_SUPPORTS_TFU };
      ioctl_ (DRM_IOCTL_V3D_GET_PARAM, &gp);
      unsigned cs = now_cs () - t0;
      st = stats ();
      uint32_t c = st[ST_CACHE_CLEANS] - c0, inv = st[ST_CACHE_INVALS] - i0, k = st[ST_CACHE_SKIPPED] - k0;
      printf ("    %s: 10 frames in %u cs; %u cleans, %u invalidates, %u not needed\n",
	      promised ? "promised" : "not promised", cs, c, inv, k);
      if (promised)
	check (ok && c == 0 && inv == 0 && k >= 20,
	       "with both promises: no clean before the jobs, no invalidate after (0.40)");
      else
	check (ok && c >= 10 && inv >= 1, "without: cleaned before each job, invalidated after");
      frame_free (&f);
    }
  free (mem);
}

/* Test 6 (kit 3) gave the binner 8 KB for a 1080p frame: it didn't run out
   on the Pi 4, because a cleared frame has no primitives and the tile
   lists' first blocks aren't taken from that memory. Overflow needs drawn
   triangles, so it waits for shaders (Mesa). */

/* the GPU through RISC3D (0.02 or later), as Mesa will reach it */
static void
test_risc3d (void)
{
  const char *name, *drm;
  unsigned flags, ioctl_swi;
  const char *e = sys_risc3d_info (&name, &flags, &ioctl_swi, &drm);
  if (e)
    {
      printf ("    RISC3D isn't loaded: skipped (%s)\n", e);
      return;
    }
  printf ("    RISC3D's driver: %s; flags %u, ioctl SWI &%X, DRM driver %s\n",
	  name ? name : "(none)", flags, ioctl_swi, drm ? drm : "(none)");
  check (name && strstr (name, "V3DRender"), "RISC3D lists V3DRender");
  check ((flags & 1) && ioctl_swi == sys_ioctl_swi () && drm && !strcmp (drm, "v3d"),
	 "as a DRM device: V3DRender_Ioctl, \"v3d\"");
  check (!(flags & 2), "drawing on a GPU, not in software");
  int ctx, rfile;
  e = sys_risc3d_open (&ctx, &rfile);
  check (!e, "RISC3D_Open");
  if (e)
    {
      printf ("    %s\n", e);
      return;
    }
  printf ("    context %d, V3DRender file %d\n", ctx, rfile);
  int mine = file;
  file = rfile;				/* the frame on RISC3D's file */
  struct drm_syncobj_create sc = { 0, 0 };
  ioctl_ (DRM_IOCTL_SYNCOBJ_CREATE, &sc);
  uint32_t mysync = sync;
  sync = sc.handle;
  struct frame f;
  if (!frame_new (&f, 128, 128, 0))
    {
      fill (&f, 0xDEADBEEF);
      check (frame_submit (&f, 0x11223344) == 0 && wait_sync (200) == 0,
	     "a frame on that file");
      check (frame_check (&f, 0x11223344, 0xDEADBEEF), "every pixel right");
      frame_free (&f);
    }
  sys_risc3d_close (ctx);
  struct drm_v3d_get_param gp = { .param = DRM_V3D_PARAM_SUPPORTS_TFU };
  const char *err = 0;
  sys_ioctl (rfile, DRM_IOCTL_V3D_GET_PARAM, &gp, &err);
  check (err != 0, "RISC3D_Close closed V3DRender's file");
  file = mine;
  sync = mysync;
}

/* ---- kit 6: replaying a job from a *V3DDump file ----
   The dump (V3DRender 0.06) holds the job's lists, its BOs as the GPU
   left them, and their GPU addresses. With nothing else allocated, BOs
   made in address order (with fillers for the gaps) land at the same
   addresses (V3DRender allocates first fit), so the lists run as they
   are. Each run copies the BOs back, makes one change to the generic
   tile list, submits, and says whether the GPU finished. */

struct rbo { uint32_t gpu, size; const uint8_t *data; struct bo bo; };

static uint8_t *rd_buf;
static int replay_show;			/* "replay FILE show": print, don't run */
static struct bo spare;
static uint32_t rd_w[12];
static struct rbo rbos[64];
static unsigned nrbos;

/* (0.13) V3DRender places BOs of 64 KB and more at aligned addresses
   from the top of its area. A dump's BOs were placed first fit, so here
   each is made of BOs under 64 KB, which still go first fit, one after
   the other. */
static struct bo rchunks[1024];
static unsigned nrchunks;

static int
bo_new_ff (struct bo *b, uint32_t size)
{
  uint32_t done = 0;
  while (done < size)
    {
      uint32_t part = size - done < 15 * 4096 ? size - done : 15 * 4096;
      struct bo *c = done ? &rchunks[nrchunks] : b;
      if (done && nrchunks == 1024)
	return -1;
      if (bo_new (c, part))
	return -1;
      if (done)
	{
	  nrchunks++;
	  if (c->gpu != b->gpu + done)
	    {
	      printf ("  a part of a BO went to &%08X, not &%08X\n", (unsigned) c->gpu,
		      (unsigned) (b->gpu + done));
	      return -1;
	    }
	}
      done += part;
    }
  b->size = size;
  return 0;
}

static int
replay_load (const char *path)
{
  FILE *f = fopen (path, "rb");
  if (!f)
    {
      printf ("  can't open %s\n", path);
      return -1;
    }
  fseek (f, 0, SEEK_END);
  long n = ftell (f);
  fseek (f, 0, SEEK_SET);
  rd_buf = malloc ((size_t) n);
  if (!rd_buf || fread (rd_buf, 1, (size_t) n, f) != (size_t) n)
    {
      fclose (f);
      printf ("  can't read %s\n", path);
      return -1;
    }
  fclose (f);
  memcpy (rd_w, rd_buf, sizeof rd_w);
  if (rd_w[0] != 0x44443356 || rd_w[1] != 0x31504d55)
    {
      printf ("  %s isn't a V3DRender dump\n", path);
      return -1;
    }
  uint32_t off = (rd_w[2] + 32) * 4;		/* the header, then struct v3d_hang */
  nrbos = rd_w[11] < 64 ? rd_w[11] : 64;
  for (unsigned i = 0; i < nrbos; i++)
    {
      memcpy (&rbos[i].gpu, rd_buf + off, 4);
      memcpy (&rbos[i].size, rd_buf + off + 4, 4);
      rbos[i].data = rd_buf + off + 8;
      off += 8 + rbos[i].size;
    }
  /* in address order */
  for (unsigned i = 0; i < nrbos; i++)
    for (unsigned j = i + 1; j < nrbos; j++)
      if (rbos[j].gpu < rbos[i].gpu)
	{
	  struct rbo t = rbos[i];
	  rbos[i] = rbos[j];
	  rbos[j] = t;
	}
  printf ("  render list &%08X-&%08X, bin list &%08X-&%08X, %u BOs\n",
	  rd_w[4], rd_w[5], rd_w[6], rd_w[7], nrbos);
  static struct bo fill[64];
  unsigned nfill = 0;
  for (unsigned i = 0; i < nrbos; i++)
    {
      if (!rbos[i].size)
	{
	  printf ("  BO &%08X wasn't kept in the dump\n", rbos[i].gpu);
	  return -1;
	}
      /* (0.13) V3DRender_Debug 2 puts it at its address */
      if (sys_place_at (rbos[i].gpu) == 0)
	{
	  if (bo_new (&rbos[i].bo, rbos[i].size))
	    return -1;
	  if (rbos[i].bo.gpu == rbos[i].gpu)
	    continue;
	  printf ("  can't place BO &%08X (got &%08X): something else is there\n",
		  rbos[i].gpu, (unsigned) rbos[i].bo.gpu);
	  return -1;
	}
      /* older: where the next first-fit BO goes: a filler up to the BO's address */
      struct bo probe;
      if (bo_new (&probe, 4096))
	return -1;
      uint32_t got = probe.gpu;
      bo_free (&probe);
      if (got > rbos[i].gpu || nfill == 64)
	{
	  printf ("  can't place BO &%08X (got &%08X): run Replay just after loading V3DRender\n",
		  rbos[i].gpu, got);
	  return -1;
	}
      if (got < rbos[i].gpu && bo_new_ff (&fill[nfill++], rbos[i].gpu - got))
	return -1;
      if (bo_new_ff (&rbos[i].bo, rbos[i].size))
	return -1;
      if (rbos[i].bo.gpu != rbos[i].gpu)
	{
	  printf ("  can't place BO &%08X (got &%08X): run Replay just after loading V3DRender\n",
		  rbos[i].gpu, (unsigned) rbos[i].bo.gpu);
	  return -1;
	}
    }
  /* where the BOs' pages are in memory, from the GPU's page table */
  int paw = sys_pa_width ();
  printf ("  the GPU's MMU: physical addresses of %d bits%s\n", paw,
	  paw ? "" : " (V3DRender older than 0.07: no page details)");
  for (unsigned i = 0; paw && i < nrbos; i++)
    {
      uint64_t lo = ~0ull, hi = 0;
      unsigned big = 0, super = 0, bad = 0;
      for (uint32_t a = rbos[i].gpu; a < rbos[i].gpu + rbos[i].size; a += 4096)
	{
	  uint32_t pte = sys_pte (a);
	  uint64_t pa = (uint64_t) (pte & 0xFFFFFF) << 12;
	  if (!(pte & (1u << 28)))
	    bad++;
	  big += (pte >> 30) & 1;
	  super += (pte >> 31) & 1;
	  if (pa < lo)
	    lo = pa;
	  if (pa > hi)
	    hi = pa;
	}
      printf ("    BO &%08X %7u bytes: physical &%09llX-&%09llX, %u 64K-page and %u 1M-page entries%s%s\n",
	      rbos[i].gpu, rbos[i].size, (unsigned long long) lo, (unsigned long long) hi + 4095,
	      big, super, bad ? ", INVALID ENTRIES" : "",
	      hi + 4096 > (1ull << paw) ? ", BEYOND THE GPU'S REACH" : "");
    }
  /* a spare BO, the size of the biggest store target, for "Z store elsewhere" */
  if (bo_new (&spare, 266240))
    return -1;
  printf ("    spare BO &%08X: physical &%09llX\n", spare.gpu,
	  (unsigned long long) (sys_pte (spare.gpu) & 0xFFFFFF) << 12);
  return 0;
}

static uint8_t *
replay_cpu (uint32_t gpu)
{
  for (unsigned i = 0; i < nrbos; i++)
    if (gpu >= rbos[i].gpu && gpu < rbos[i].gpu + rbos[i].size)
      return rbos[i].bo.cpu + (gpu - rbos[i].gpu);
  return 0;
}

/* the generic tile list's packets: the lengths of those Mesa puts there */
static int
gtl_len (uint8_t op)
{
  switch (op)
    {
    case 0x7D: case 0x1A: case 0x1B: case 0x12: case 0x01: return 1;	/* coords implicit, end of loads, end of tile, return, nop */
    case 0x38: case 0x15: case 0x19: return 2;	/* prim list format, branch implicit, clear */
    case 0x36: return 5;			/* instance ID */
    case 0x1D: case 0x1E: return 13;		/* store / load general */
    default: return 0;
    }
}

enum { NO_CHANGE, NO_Z_STORE, NO_COLOUR_STORE, NO_STORES, NO_PRIMITIVES,
       FS_NOT_4WAY, NO_SCOREBOARD, Z_TO_COLOUR_BO, COLOUR_TO_Z_BO, Z_TO_SPARE_BO,
       Z_AS_ZSTENCIL, Z_AS_STENCIL, LOAD_COLOUR, LOAD_ZS, Z_FORMAT_D24S8, ZS_FORMAT_D24S8,
       LAST_CHANGE = ZS_FORMAT_D24S8 };
static const char *const change_name[] = {
  "as Mesa sent it", "without the Z store", "without the colour store",
  "without either store", "without its primitives (no Branch to Implicit Tile List)",
  "with the fragment shader not 4-way threadable", "with the scoreboard turned off",
  "with the Z store into the colour buffer's memory",
  "with the colour store into the Z buffer's memory, and no Z store",
  "with the Z store into a new BO",
  "with the Z store storing Z+stencil (11) instead of Z (9)",
  "with the Z store storing stencil (10) instead of Z (9)",
  "loading colour into the tile first (a TLB read), with no Z store",
  "loading Z+stencil into the tile first (a TLB read), with no Z store",
  "with the Z store's output image format d24s8 (43) instead of 0",
  "with the Z store as Z+stencil (11) in format d24s8 (43)" };

/* the GL Shader State record the bin list names (opcode 64) */
static uint8_t *
replay_record (void)
{
  uint8_t *bcl = replay_cpu (rd_w[6]);
  for (uint32_t k = 0; bcl && k + 5 <= rd_w[7] - rd_w[6]; k++)
    if (bcl[k] == 64)
      {
	uint32_t w;
	memcpy (&w, bcl + k + 1, 4);
	uint8_t *rec = replay_cpu (w & ~31u);
	if (rec && (w & 31) <= 16)
	  return rec;
      }
  return 0;
}

static void
replay_run (int change)
{
  for (unsigned i = 0; i < nrbos; i++)
    memcpy (rbos[i].bo.cpu, rbos[i].data, rbos[i].size);
  /* the generic tile list: Start Address of Generic Tile List (opcode 20) in the RCL */
  uint8_t *rcl = replay_cpu (rd_w[4]);
  uint32_t gs = 0, ge = 0;
  /* found by opcode 20 followed by two addresses in a BO of the job */
  for (uint32_t k = 0; rcl && k + 9 <= rd_w[5] - rd_w[4]; k++)
    if (rcl[k] == 20)
      {
	uint32_t a, b;
	memcpy (&a, rcl + k + 1, 4);
	memcpy (&b, rcl + k + 5, 4);
	if (replay_cpu (a) && b > a && b - a < 256)
	  {
	    gs = a;
	    ge = b;
	    break;
	  }
      }
  uint8_t *g = gs ? replay_cpu (gs) : 0;
  int stores = 0, changed = change == NO_CHANGE;
  uint32_t colour_at = 0, z_at = 0;
  int ck = -1, zk = -1, lk = -1;		/* colour store, Z store, End of Loads */
  for (uint32_t k = 0; g && k < ge - gs + 1;)
    {
      int n = gtl_len (g[k]);
      if (!n)
	break;
      int kill = 0;
      if (g[k] == 0x1A && lk < 0)
	lk = (int) k;
      if (g[k] == 0x1D)
	{
	  int z = stores > 0;
	  if (z && zk < 0)
	    zk = (int) k;
	  else if (!z && ck < 0)
	    ck = (int) k;
	}
      if (g[k] == 0x1D)
	{
	  int z = stores++ > 0;			/* Mesa stores colour first, then Z */
	  kill = change == NO_STORES || (change == NO_Z_STORE && z) || (change == NO_COLOUR_STORE && !z)
	    || (change == COLOUR_TO_Z_BO && z);
	  /* the address: bits 64-95 of the packet (byte 9), as Mesa packs it */
	  if (!z)
	    memcpy (&colour_at, g + k + 9, 4);
	  else
	    memcpy (&z_at, g + k + 9, 4);
	  if (z && change == Z_TO_COLOUR_BO)
	    {
	      memcpy (g + k + 9, &colour_at, 4);
	      changed = 1;
	    }
	  if (z && change == Z_TO_SPARE_BO)
	    {
	      memcpy (g + k + 9, &spare.gpu, 4);
	      changed = 1;
	    }
	}
      if (g[k] == 0x15 && change == NO_PRIMITIVES)
	kill = 1;
      if (kill)
	{
	  memset (g + k, 0x01, (size_t) n);	/* NOPs */
	  changed = 1;
	}
      if (g[k] == 0x12)
	break;
      k += (uint32_t) n;
    }
  if (change == COLOUR_TO_Z_BO && g && z_at)
    {
      /* the colour store (the first 0x1D) now writes where Z went */
      for (uint32_t k = 0; k < ge - gs + 1;)
	{
	  int n = gtl_len (g[k]);
	  if (!n)
	    break;
	  if (g[k] == 0x1D)
	    {
	      uint32_t a;
	      memcpy (&a, g + k + 9, 4);
	      a = (a & 0x3F) | (z_at & ~0x3Fu);	/* keep the packet's low bits */
	      memcpy (g + k + 9, &a, 4);
	      changed = 1;
	      break;
	    }
	  k += (uint32_t) n;
	}
    }
  if ((change == Z_AS_ZSTENCIL || change == Z_AS_STENCIL) && g && zk >= 0)
    {
      g[zk + 1] = (uint8_t) ((g[zk + 1] & 0xF0) | (change == Z_AS_ZSTENCIL ? 11 : 10));
      changed = 1;
    }
  if ((change == Z_FORMAT_D24S8 || change == ZS_FORMAT_D24S8) && g && zk >= 0)
    {
      /* Output Image Format, bits 12-17 of the payload: d24s8 = 43, as
	 Mesa's format table gives S8_UINT_Z24_UNORM (V3DTri's store has 0,
	 srgb8_alpha8: a format Mesa only gives when it has no table entry) */
      g[zk + 2] = (uint8_t) ((g[zk + 2] & 0x0F) | ((43 & 15) << 4));
      g[zk + 3] = (uint8_t) ((g[zk + 3] & ~3u) | (43 >> 4));
      if (change == ZS_FORMAT_D24S8)
	g[zk + 1] = (uint8_t) ((g[zk + 1] & 0xF0) | 11);
      changed = 1;
    }
  if ((change == LOAD_COLOUR || change == LOAD_ZS) && g && lk >= 0 && ck >= 0 && zk >= 0
      && (gs & 0xFFF) < 0x200)
    {
      /* a new generic tile list 512 bytes on in the same BO: Mesa's, with
	 a Load Tile Buffer General (opcode 30, the store's fields) before
	 End of Loads, and the Z store left out */
      uint8_t *n = g + 0x200, *o = n;
      uint32_t k = 0;
      *o++ = g[0];				/* Tile Coordinates Implicit */
      const uint8_t *src = change == LOAD_COLOUR ? g + ck : g + zk;
      memcpy (o, src, 13);
      o[0] = 0x1E;
      o[1] &= 0x7F;				/* not flipped */
      if (change == LOAD_ZS)
	o[1] = (uint8_t) ((o[1] & 0xF0) | 11);
      o[3] &= (uint8_t) ~0x04;			/* bit 18: force alpha 1 off */
      o += 13;
      for (k = (uint32_t) lk; k < ge - gs;)
	{
	  int len = gtl_len (g[k]);
	  if (!len)
	    break;
	  if ((int) k != zk)
	    {
	      memcpy (o, g + k, (size_t) len);
	      o += len;
	    }
	  if (g[k] == 0x12)
	    break;
	  k += (uint32_t) len;
	}
      uint32_t ns = gs + 0x200, ne = ns + (uint32_t) (o - n);
      for (uint32_t r = 0; rcl && r + 9 <= rd_w[5] - rd_w[4]; r++)
	if (rcl[r] == 20)
	  {
	    uint32_t a;
	    memcpy (&a, rcl + r + 1, 4);
	    if (a == gs)
	      {
		memcpy (rcl + r + 1, &ns, 4);
		memcpy (rcl + r + 5, &ne, 4);
		changed = 1;
		break;
	      }
	  }
    }
  uint8_t *rec = replay_record ();
  if (rec && change == FS_NOT_4WAY)
    {
      rec[12] &= (uint8_t) ~1u;		/* bit 96: Fragment Shader 4-way threadable */
      changed = 1;
    }
  if (rec && change == NO_SCOREBOARD)
    {
      rec[2] |= 1;			/* bit 16: Turn off scoreboard */
      changed = 1;
    }
  printf ("\n  The job %s%s\n", change_name[change], changed ? "" : " (not found: run as sent)");
  if (replay_show)
    {
      /* the generic tile list the RCL now names */
      for (uint32_t r = 0; rcl && r + 9 <= rd_w[5] - rd_w[4]; r++)
	if (rcl[r] == 20)
	  {
	    uint32_t a, b;
	    memcpy (&a, rcl + r + 1, 4);
	    memcpy (&b, rcl + r + 5, 4);
	    uint8_t *q = replay_cpu (a);
	    if (!q || b <= a || b - a > 256)
	      continue;
	    printf ("    generic tile list &%08X-&%08X:", a, b);
	    for (uint32_t i = 0; i < b - a; i++)
	      printf (" %02x", q[i]);
	    printf ("\n");
	    break;
	  }
      return;
    }
  struct drm_v3d_submit_cl c = {
    .bcl_start = rd_w[6], .bcl_end = rd_w[7], .rcl_start = rd_w[4], .rcl_end = rd_w[5],
    .qma = rd_w[8], .qms = rd_w[9], .qts = rd_w[10], .out_sync = sync,
  };
  uint32_t handles[65];
  for (unsigned i = 0; i < nrbos; i++)
    handles[i] = rbos[i].bo.handle;
  handles[nrbos] = spare.handle;
  c.bo_handles = (uintptr_t) handles;
  c.bo_handle_count = nrbos + 1;
  uint32_t resets = stats ()[13];
  unsigned t0 = now_cs ();
  int r = ioctl_ (DRM_IOCTL_V3D_SUBMIT_CL, &c);
  int w8 = r == 0 ? wait_sync (300) : r;
  const uint32_t *st = stats ();
  int hung = st[13] != resets;
  char what[160];
  if (r)
    snprintf (what, sizeof what, "SUBMIT_CL refused: %d", r);
  else if (hung)
    snprintf (what, sizeof what, "the GPU finished it: no, reset after %u cs (render CA &%08X, RA &%08X)",
	      now_cs () - t0, st[48 + 8], st[48 + 10]);
  else
    snprintf (what, sizeof what, "the GPU finished it in %u cs", now_cs () - t0);
  check (r == 0 && w8 == 0 && !hung, what);
}

/* ---- Test 14 (0.38): scaled presents ("V3DJob scale") ----

   A patch of the screen (its top left, up to 1600x1000) is saved, the
   GPU presents scaled frames into it, each pixel is checked against the
   source sampled at its centre (nearest: exactly, or either texel where
   the centre is on an edge; bilinear: within 2 steps of 8 bits, 1 of 5
   or 6), the time is taken, and the patch is put back. The desktop isn't
   redrawn meanwhile: V3DJob runs alone. */

struct scr_kind { int kind, swap; unsigned bpp; double max[3]; };	/* kind: 0 RGBA8, 1 565, 2 5551 */

static int
screen_kind (const struct sys_screen *s, struct scr_kind *k)
{
  unsigned rgb = (s->flags >> 14) & 1;
  if (s->flags & 1)
    return -1;
  if (s->log2bpp == 5)
    *k = (struct scr_kind) { 0, (int) rgb, 4, { 255, 255, 255 } };
  else if (s->log2bpp == 4 && s->ncolour == 65535 && (s->flags & (1u << 7)))
    *k = (struct scr_kind) { 1, !rgb, 2, { 31, 63, 31 } };
  else if (s->log2bpp == 4 && s->ncolour == 65535)
    *k = (struct scr_kind) { 2, (int) rgb, 2, { 31, 31, 31 } };
  else
    return -1;
  return 0;
}

static void
scr_get (const struct scr_kind *k, const uint8_t *m, int *v, int *alpha)
{
  uint32_t p = k->bpp == 4 ? (uint32_t) (m[0] | m[1] << 8 | m[2] << 16 | (uint32_t) m[3] << 24)
	       : (uint32_t) (m[0] | m[1] << 8);
  int sw = k->swap;
  if (k->kind == 0)
    v[0] = (int) (p >> (sw ? 16 : 0)) & 255, v[1] = (int) (p >> 8) & 255,
      v[2] = (int) (p >> (sw ? 0 : 16)) & 255, *alpha = (p >> 24) == 255;
  else if (k->kind == 1)
    v[0] = (int) (p >> (sw ? 0 : 11)) & 31, v[1] = (int) (p >> 5) & 63,
      v[2] = (int) (p >> (sw ? 11 : 0)) & 31, *alpha = 1;
  else
    v[0] = (int) (p >> (sw ? 10 : 0)) & 31, v[1] = (int) (p >> 5) & 31,
      v[2] = (int) (p >> (sw ? 0 : 10)) & 31, *alpha = (p >> 15) & 1;
}

/* UIF addressing for 2-byte pixels too (Mesa's, as tiling.h's) */
static uint32_t
uif_off (uint32_t cpp, uint32_t ph, uint32_t x, uint32_t y, int xor)
{
  if (cpp == 4)
    return uif_pixel_offset (ph, x, y, xor);
  uint32_t mb_x = x >> 4, mb_y = y >> 3, px = x & 15, py = y & 7;
  if (xor && (mb_x / 4) & 1)
    mb_y ^= 0x10;
  uint32_t mb_h = ((ph + 7) & ~7u) >> 3;
  uint32_t mb_id = ((mb_x / 4) * ((mb_h - 1) * 4)) + mb_x + mb_y * 4;
  return mb_id * 256 + (py >= 4) * 128 + (px >= 8) * 64 + (px & 7) * 2 + (py & 3) * 16;
}

struct src { struct bo b; uint32_t fourcc, w, h, ph; int xor; };

static void
src_fill (struct src *s)
{
  int is565 = s->fourcc == DRM_FORMAT_RGB565;
  memset (s->b.cpu, 0x5A, s->b.size);
  for (uint32_t y = 0; y < s->h; y++)
    for (uint32_t x = 0; x < s->w; x++)
      {
	uint32_t o = uif_off (is565 ? 2 : 4, s->ph, x, y, s->xor);
	uint8_t c[4] = { (uint8_t) (x * 7 + y * 3), (uint8_t) ((x * 5) ^ (y * 11)),
			 (uint8_t) (x * y + 40), (uint8_t) (x + y) };
	if (is565)
	  {
	    uint32_t v = (c[0] >> 3) << 11 | (c[1] >> 2) << 5 | c[2] >> 3;
	    s->b.cpu[o] = (uint8_t) v, s->b.cpu[o + 1] = (uint8_t) (v >> 8);
	  }
	else
	  memcpy (s->b.cpu + o, c, 4);
      }
}

static void
src_texel (const struct src *s, uint32_t x, uint32_t y, double c[3])
{
  int is565 = s->fourcc == DRM_FORMAT_RGB565;
  const uint8_t *m = s->b.cpu + uif_off (is565 ? 2 : 4, s->ph, x, y, s->xor);
  if (is565)
    {
      /* widened to 8 bits by repeating the top bits, as the texture unit
	 does (3 reads as 24, not 25) */
      uint32_t v = m[0] | m[1] << 8, r = v >> 11, g = (v >> 5) & 63, b = v & 31;
      c[0] = (r << 3 | r >> 2) / 255.0, c[1] = (g << 2 | g >> 4) / 255.0, c[2] = (b << 3 | b >> 2) / 255.0;
      return;
    }
  int bgr = s->fourcc == DRM_FORMAT_ARGB8888 || s->fourcc == DRM_FORMAT_XRGB8888;
  c[0] = m[bgr ? 2 : 0] / 255.0, c[1] = m[1] / 255.0, c[2] = m[bgr ? 0 : 2] / 255.0;
}

static int
clampi (int v, int n)
{
  return v < 0 ? 0 : v >= n ? n - 1 : v;
}

static int
present_scaled (const struct src *s, uint32_t flags, uint32_t sw, uint32_t sh,
		const struct drm_riscos_present_rect *r, uint32_t n, uint32_t out)
{
  struct drm_riscos_present p = {
    .handle = s->b.handle, .format = s->fourcc,
    .flags = (s->xor ? DRM_RISCOS_PRESENT_SRC_UIF_XOR : DRM_RISCOS_PRESENT_SRC_UIF) | flags,
    .width = s->w, .height = s->h, .uif_height_or_stride = s->ph,
    .rect_count = n, .rects = (uintptr_t) r, .out_sync = out,
    .scaled_width = sw, .scaled_height = sh,
  };
  return ioctl_ (DRM_IOCTL_RISCOS_PRESENT, &p);
}

/* the rectangles' pixels against the source; 0 if all right (the first
   wrong one described in first_wrong: nothing is printed while the
   screen is being checked, or the text would land in the patch) */
static char first_wrong[160];

static unsigned
scaled_check (const struct sys_screen *scr, const struct scr_kind *k, const struct src *s,
	      int lin, uint32_t sw, uint32_t sh, const struct drm_riscos_present_rect *r, uint32_t n)
{
  unsigned wrong = 0;
  float inv_w = 1.0f / (float) sw, inv_h = 1.0f / (float) sh;
  for (uint32_t q = 0; q < n; q++)
    for (int32_t y = 0; y < r[q].height; y++)
      for (int32_t x = 0; x < r[q].width; x++)
	{
	  int dx = r[q].dst_x + x, dy = r[q].dst_y + y, u = r[q].src_x + x, v = r[q].src_y + y;
	  if (dx < 0 || dy < 0 || dx >= (int) scr->width || dy >= (int) scr->height
	      || u < 0 || v < 0 || u >= (int) sw || v >= (int) sh)
	    continue;
	  float fs = ((float) u + 0.5f) * inv_w, ft = ((float) v + 0.5f) * inv_h;
	  double c[4][3], spread[3] = { 0, 0, 0 };
	  int nc = 1;
	  if (!lin)
	    {
	      double fu = (double) fs * s->w, fv = (double) ft * s->h;
	      int tx = (int) floor (fu), ty = (int) floor (fv), xs[2] = { tx, tx }, ys[2] = { ty, ty };
	      if (fabs (fu - floor (fu + 0.5)) < 1e-4)
		xs[1] = (int) floor (fu + 0.5) - (tx == (int) floor (fu + 0.5));
	      if (fabs (fv - floor (fv + 0.5)) < 1e-4)
		ys[1] = (int) floor (fv + 0.5) - (ty == (int) floor (fv + 0.5));
	      nc = 0;
	      for (int j = 0; j < 2; j++)
		for (int i = 0; i < 2; i++)
		  if ((!i || xs[1] != xs[0]) && (!j || ys[1] != ys[0]))
		    src_texel (s, (uint32_t) clampi (xs[i], (int) s->w),
			       (uint32_t) clampi (ys[j], (int) s->h), c[nc++]);
	    }
	  else
	    {
	      double fu = (double) fs * s->w - 0.5, fv = (double) ft * s->h - 0.5;
	      int x0 = (int) floor (fu), y0 = (int) floor (fv);
	      double fx = fu - x0, fy = fv - y0;
	      double lo[3] = { 9, 9, 9 }, hi[3] = { -9, -9, -9 };
	      c[0][0] = c[0][1] = c[0][2] = 0;
	      for (int j = 0; j < 2; j++)
		for (int i = 0; i < 2; i++)
		  {
		    double t[3], wt = (i ? fx : 1 - fx) * (j ? fy : 1 - fy);
		    src_texel (s, (uint32_t) clampi (x0 + i, (int) s->w), (uint32_t) clampi (y0 + j, (int) s->h), t);
		    for (int ch = 0; ch < 3; ch++)
		      {
			c[0][ch] += t[ch] * wt;
			lo[ch] = t[ch] < lo[ch] ? t[ch] : lo[ch];
			hi[ch] = t[ch] > hi[ch] ? t[ch] : hi[ch];
		      }
		  }
	      for (int ch = 0; ch < 3; ch++)
		spread[ch] = hi[ch] - lo[ch];
	    }
	  int got[3], alpha, ok = 0;
	  scr_get (k, scr->base + (unsigned) dy * scr->stride + (unsigned) dx * k->bpp, got, &alpha);
	  for (int a = 0; a < nc && !ok; a++)
	    {
	      ok = alpha;
	      for (int ch = 0; ch < 3; ch++)
		{
		  /* bilinear: a step, and 1/64 of the texels' spread (the
		     filter's weights: the Pi's, up to 3.3 off where the
		     four texels differ by nearly all of 255) */
		  double want = c[a][ch] * k->max[ch], tol = 1.0 + spread[ch] * k->max[ch] / 64.0;
		  if (lin ? fabs (got[ch] - want) > tol : got[ch] != (int) floor (want + 0.5))
		    ok = 0;
		}
	    }
	  if (!ok && !wrong++)
	    snprintf (first_wrong, sizeof first_wrong, "    pixel (%d, %d): %d %d %d%s, want %.2f %.2f %.2f\n",
		      dx, dy, got[0], got[1], got[2], alpha ? "" : " (no alpha)",
		      c[0][0] * k->max[0], c[0][1] * k->max[1], c[0][2] * k->max[2]);
	}
  return wrong;
}

static void
test_scale (void)
{
  struct sys_screen scr;
  struct scr_kind k;
  const char *e = sys_screen (&scr);
  if (e || screen_kind (&scr, &k))
    {
      printf ("  (skipped: %s)\n", e ? e : "a screen mode PRESENT doesn't take");
      return;
    }
  printf ("  screen %ux%u, %u bytes a pixel%s\n", scr.width, scr.height, k.bpp,
	  k.kind == 1 ? " (5:6:5)" : k.kind == 2 ? " (1:5:5:5)" : "");
  /* is it offered? */
  struct src a = { .fourcc = DRM_FORMAT_ABGR8888, .w = 320, .h = 200, .ph = 200 };
  if (bo_new (&a.b, 320 * 200 * 4))
    return;
  int r = present_scaled (&a, DRM_RISCOS_PRESENT_SCALE, 640, 400, 0, 0, 0);
  check (r == 0, "scaled presents offered (a check with SCALE)");
  if (r)
    {
      bo_free (&a.b);
      return;
    }
  unsigned pw = scr.width < 1600 ? scr.width : 1600, ph = scr.height < 1000 ? scr.height : 1000;
  uint8_t *saved = malloc ((size_t) ph * scr.stride);
  if (!saved)
    {
      check (0, "memory to keep the screen's patch");
      bo_free (&a.b);
      return;
    }
  for (unsigned y = 0; y < ph; y++)
    memcpy (saved + (size_t) y * scr.stride, scr.base + (size_t) y * scr.stride, pw * k.bpp);

  struct src b = { .fourcc = DRM_FORMAT_RGB565, .w = 256, .h = 200, .ph = 208 };
  struct src c = { .fourcc = DRM_FORMAT_ARGB8888, .w = 320, .h = 200, .ph = 200 };
  struct src d = { .fourcc = DRM_FORMAT_RGB565, .w = 200, .h = 250, .ph = 256, .xor = 1 };
  struct src x = { .fourcc = DRM_FORMAT_ABGR8888, .w = 200, .h = 250, .ph = 256, .xor = 1 };
  if (bo_new (&b.b, 256 * 208 * 2) || bo_new (&c.b, 320 * 200 * 4)
      || bo_new (&d.b, 256 * 256 * 2) || bo_new (&x.b, 224 * 256 * 4))
    goto done;
  src_fill (&a);
  src_fill (&b);
  src_fill (&c);
  src_fill (&d);
  src_fill (&x);
  /* (0.40) each case drawn, then computed (the default);
     a module before 0.40 refuses the command: computed only */
  for (int way = 0; way < (scale_one ? 1 : 2); way++)
  {
  if (sys_cli (way ? "V3DRender scale compute" : "V3DRender scale draw"))
    {
      if (!way)
	printf ("  (V3DRender before 0.40: scaling computed only)\n");
      else
	break;
    }
  else
    printf ("  scaling %s:\n", way ? "computed (0.38's way)" : "drawn (0.40)");
  static const struct { int which; uint32_t flags, sw, sh, n; struct drm_riscos_present_rect r[2]; const char *what; } cases[] = {
    { 0, 0, 640, 400, 1, { { 0, 0, 640, 400, 0, 0 } }, "320x200 to 640x400, nearest" },
    { 0, DRM_RISCOS_PRESENT_LINEAR, 640, 400, 1, { { 0, 0, 640, 400, 0, 0 } }, "320x200 to 640x400, bilinear" },
    { 2, DRM_RISCOS_PRESENT_LINEAR, 160, 100, 1, { { 20, 10, 160, 100, 0, 0 } }, "ARGB 320x200 to 160x100, bilinear" },
    { 0, DRM_RISCOS_PRESENT_LINEAR, 480, 300, 2, { { 13, 17, 301, 177, 13, 7 }, { 400, 250, 80, 50, 400, 250 } },
      "320x200 to 480x300, bilinear, two rectangles from inside the frame" },
    { 1, 0, 640, 500, 2, { { 0, 0, 640, 100, 0, 0 }, { 0, 100, 200, 300, 0, 100 } },
      "RGB565 (UIF, padded) 256x200 to 640x500, nearest" },
    { 3, 0, 600, 375, 1, { { 20, 30, 600, 375, 0, 0 } }, "RGB565 (UIF with XOR) 200x250 to 600x375, nearest" },
    { 4, DRM_RISCOS_PRESENT_LINEAR, 500, 400, 1, { { 100, 50, 500, 400, 0, 0 } },
      "RGBA8 (UIF with XOR) 200x250 to 500x400, bilinear" },
  };
  for (unsigned i = 0; i < (scale_one ? 1 : sizeof cases / sizeof cases[0]); i++)
    {
      const struct src *srcs[5] = { &a, &b, &c, &d, &x }, *s = srcs[cases[i].which];
      sys_cursors (0);			/* (the cursor's flashing would be "outside") */
      for (unsigned y = 0; y < ph; y++)
	memset (scr.base + (size_t) y * scr.stride, 0x33, pw * k.bpp);
      unsigned t0 = now_cs ();
      r = present_scaled (s, DRM_RISCOS_PRESENT_SCALE | cases[i].flags, cases[i].sw, cases[i].sh,
			  cases[i].r, cases[i].n, sync);
      int w8 = r == 0 ? wait_sync (200) : r;
      unsigned took = now_cs () - t0;
      unsigned wrong = scaled_check (&scr, &k, s, (cases[i].flags & DRM_RISCOS_PRESENT_LINEAR) != 0,
				     cases[i].sw, cases[i].sh, cases[i].r, cases[i].n);
      /* outside the rectangles, untouched (the patch's own colour) */
      unsigned outside = 0, ox = 0, oy = 0;
      for (unsigned y = 0; y < ph; y++)
	for (unsigned x = 0; x < pw; x++)
	  {
	    int in = 0;
	    for (unsigned q = 0; q < cases[i].n; q++)
	      {
		const struct drm_riscos_present_rect *rr = &cases[i].r[q];
		int u = (int) x - rr->dst_x + rr->src_x, v = (int) y - rr->dst_y + rr->src_y;
		in |= (int) x >= rr->dst_x && (int) x < rr->dst_x + rr->width && (int) y >= rr->dst_y
		  && (int) y < rr->dst_y + rr->height && u >= 0 && v >= 0 && u < (int) cases[i].sw
		  && v < (int) cases[i].sh;
	      }
	    if (!in)
	      for (unsigned bb = 0; bb < k.bpp; bb++)
		if (scr.base[(size_t) y * scr.stride + x * k.bpp + bb] != 0x33 && !outside++)
		  ox = x, oy = y;
	  }
      sys_cursors (1);
      char what[160];
      snprintf (what, sizeof what, "%s: done in %u cs", cases[i].what, took);
      check (r == 0 && w8 == 0 && took < 40, what);
      if (wrong)
	printf ("%s    %u pixels wrong\n", first_wrong, wrong);
      check (!wrong, "  every pixel as the source gives it");
      if (outside)
	printf ("    %u bytes outside, the first at (%u, %u)\n", outside, ox, oy);
      check (!outside, "  and nothing outside the rectangles");
    }

  /* the time: 800x500 to 1600x1000 (MESA's case), bilinear and nearest,
     against the same frame presented unscaled at 1600x1000 */
  if (scale_one)
    break;
  if (pw >= 1600 && ph >= 1000 && k.bpp == 4)
    {
      struct src big = { .fourcc = DRM_FORMAT_ABGR8888, .w = 800, .h = 500, .ph = 504 };
      struct src full = { .fourcc = DRM_FORMAT_ABGR8888, .w = 1600, .h = 1000, .ph = 1000 };
      if (bo_new (&big.b, 800 * 504 * 4) == 0 && bo_new (&full.b, 1600 * 1000 * 4) == 0)
	{
	  src_fill (&big);
	  struct drm_riscos_present_rect all = { 0, 0, 1600, 1000, 0, 0 };
	  static const struct { uint32_t flags; const char *what; } t[] = {
	    { DRM_RISCOS_PRESENT_SCALE | DRM_RISCOS_PRESENT_LINEAR, "800x500 to 1600x1000, bilinear" },
	    { DRM_RISCOS_PRESENT_SCALE, "800x500 to 1600x1000, nearest" },
	    { 0, "1600x1000 unscaled (0.37's one pass), for comparison" },
	  };
	  for (unsigned i = 0; i < 3; i++)
	    {
	      const struct src *s = t[i].flags ? &big : &full;
	      unsigned frames = 100, t0 = now_cs (), ok = 1;
	      for (unsigned f = 0; f < frames && ok; f++)
		ok = present_scaled (s, t[i].flags, 1600, 1000, &all, 1, f == frames - 1 ? sync : 0) == 0;
	      ok = ok && wait_sync (2000) == 0;
	      unsigned cs = now_cs () - t0;
	      char what[160];
	      snprintf (what, sizeof what, "%s: 100 in %u cs (%u.%02u ms each)", t[i].what, cs, cs / 10, cs % 10 * 10);
	      check (ok, what);
	    }
	}
      bo_free (&big.b);
      bo_free (&full.b);
    }
  }
  sys_cli ("V3DRender scale compute");	/* (the default) */
done:
  for (unsigned y = 0; y < ph; y++)
    memcpy (scr.base + (size_t) y * scr.stride, saved + (size_t) y * scr.stride, pw * k.bpp);
  free (saved);
  printf ("  (the screen's patch put back)\n");
  bo_free (&a.b);
  bo_free (&b.b);
  bo_free (&c.b);
  bo_free (&d.b);
  bo_free (&x.b);
}

/* (0.38) Which QPUs run a compute job's workgroups: 100 x 63 of them
   (as 1600x1000 at 16 rows a thread), each writing its thread's TIDX;
   one thread a QPU, then four */
static void
test_qpu_spread (void)
{
  struct bo code, unif, dst;
  if (bo_new (&code, 4096) || bo_new (&unif, 4096) || bo_new (&dst, 100 * 63 * 4 + 4096))
    {
      check (0, "buffers for the spread");
      return;
    }
  memcpy (code.cpu, scale_tidx, sizeof scale_tidx);
  uint32_t *u = (uint32_t *) unif.cpu;
  u[0] = 100, u[1] = dst.gpu;
  for (int t4 = 0; t4 < 2; t4++)
    {
      uint32_t *o = (uint32_t *) dst.cpu;
      for (int i = 0; i < 100 * 63; i++)
	o[i] = 0xFFFFFFFF;
      uint32_t handles[3] = { code.handle, unif.handle, dst.handle };
      struct drm_v3d_submit_csd c = {
	.cfg = { 100u << 16, 63u << 16, 1u << 16, (1u << 8) | 16, 100 * 63 - 1,
		 code.gpu | 4 | 2 | (t4 ? 1 : 0), unif.gpu },
	.bo_handles = (uintptr_t) handles, .bo_handle_count = 3, .out_sync = sync,
      };
      unsigned t0 = now_cs ();
      int r = ioctl_ (DRM_IOCTL_V3D_SUBMIT_CSD, &c);
      int w8 = r == 0 ? wait_sync (200) : r;
      unsigned cs = now_cs () - t0;
      unsigned seen[256] = { 0 }, distinct = 0, missing = 0, maxv = 0;
      for (int i = 0; i < 100 * 63; i++)
	{
	  if (o[i] == 0xFFFFFFFF)
	    {
	      missing++;
	      continue;
	    }
	  if (o[i] > maxv)
	    maxv = o[i];
	  if (o[i] < 256 && !seen[o[i]]++)
	    distinct++;
	}
      char what[200];
      snprintf (what, sizeof what, "%s: 6300 workgroups in %u cs, on %u threads (TIDX up to %u), %u not run",
		t4 ? "four threads a QPU" : "one thread a QPU", cs, distinct, maxv, missing);
      check (r == 0 && w8 == 0 && !missing, what);
      printf ("    workgroups a TIDX:");
      for (unsigned v = 0; v <= maxv && v < 64; v++)
	if (seen[v])
	  printf (" %u:%u", v, seen[v]);
      printf ("\n");
    }
  bo_free (&code);
  bo_free (&unif);
  bo_free (&dst);
}

/* (0.38) Where a scaled present's time goes: the scaling program, and
   parts of it, run as compute jobs straight from here (not through
   PRESENT) on 800x500 scaled to 1600x1000 into a buffer: one thread a
   QPU at 4, 16 and 32 rows a thread; four threads a QPU at 8, 16 and 32;
   without the lookups; and a program that does nothing. The full ones'
   pixels are checked (every 7th). */
static void
test_scale_time (void)
{
  struct bo code, unif, dst;
  struct src src = { .fourcc = DRM_FORMAT_ABGR8888, .w = 800, .h = 500, .ph = 504 };
  if (bo_new (&code, 16384) || bo_new (&unif, 4096) || bo_new (&src.b, 800 * 504 * 4)
      || bo_new (&dst, 1600 * 1000 * 4))
    {
      check (0, "buffers for the timings");
      return;
    }
  src_fill (&src);
  /* rows a thread, threads a QPU, pixels across a thread, lookups and
     writes a group (with the writes' configuration), whether to check;
     workgroups a supergroup (each a batch: 1, 4 or 12, which divide 6300) */
  static const struct { const uint64_t *prog; unsigned words; int rows, threads, across, nlook, nwrite;
			uint32_t wcfg; int check; unsigned wgs; const char *what; } v[] = {
    { scale_full16, sizeof scale_full16 / 8, 16, 1, 16, 4, 4, ~0u, 1, 12, "12 workgroups a supergroup" },
    { scale_full16, sizeof scale_full16 / 8, 16, 1, 16, 4, 4, ~0u, 1, 15, "15 workgroups a supergroup" },
    { scale4t_16, sizeof scale4t_16 / 8, 16, 4, 16, 2, 2, ~0u, 1, 15, "4 threads a QPU, 15 a supergroup" },
  };
  struct v3d_scale_pack k;
  v3d_scale_pack (0, 0, &k);
  struct sys_screen bscr = { dst.cpu, 1600, 1000, 6400, 5, 0xFFFFFFFF, 0 };
  struct scr_kind bk = { 0, 0, 4, { 255, 255, 255 } };
  struct drm_riscos_present_rect all = { 0, 0, 1600, 1000, 0, 0 };
  for (int lin = 1; lin >= 0; lin--)
    for (unsigned i = 0; i < sizeof v / sizeof v[0]; i++)
      {
	/* lin 1: 1600x1000 (6300 workgroups); lin 0: 1584x1000 (6237,
	   which neither 12 nor 15 divides: a part supergroup at the end) */
	uint32_t W = lin ? 1600 : 1584;
	memcpy (code.cpu, v[i].prog, v[i].words * 8);
	v3d_scale_records (unif.cpu, unif.cpu + 64, src.b.gpu, 800, 500, 504, 4, 0, 0, lin);
	uint32_t u[16 + 3 * 64];
	int groups = v[i].nwrite == 1 ? v[i].rows : v[i].rows / v[i].nwrite;

	uint32_t nu = v3d_scale_uniforms_g (u, groups, v[i].nlook, v[i].nwrite, v[i].wcfg, W, 1000,
					    0, 0, W, 1000, dst.gpu, 6400, &k, unif.gpu, unif.gpu + 64);
	memcpy (unif.cpu + 128, u, nu * 4);
	memset (dst.cpu, 0x33, 1600 * 1000 * 4);
	uint32_t handles[4] = { code.handle, unif.handle, src.b.handle, dst.handle };
	struct drm_v3d_submit_csd c = {
	  .bo_handles = (uintptr_t) handles, .bo_handle_count = 4,
	};
	v3d_scale_cfg_w (c.cfg, v[i].across, v[i].rows, v[i].threads, W, 1000, code.gpu, unif.gpu + 128);
	c.cfg[3] = (v[i].wgs << 8) | ((v[i].wgs - 1) << 12) | 16;	/* (each workgroup a batch) */
	unsigned frames = 20, t0 = now_cs ();
	int ok = 1;
	for (unsigned f = 0; f < frames && ok; f++)
	  {
	    c.out_sync = f == frames - 1 ? sync : 0;
	    ok = ioctl_ (DRM_IOCTL_V3D_SUBMIT_CSD, &c) == 0;
	  }
	ok = ok && wait_sync (2000) == 0;
	unsigned cs = now_cs () - t0;
	char what[160];
	snprintf (what, sizeof what, "%s, %s, %s: 20 in %u cs (%u.%u ms each)",
		  lin ? "1600x1000" : "1584x1000", lin ? "bilinear" : "nearest", v[i].what, cs, cs / 2, cs % 2 * 5);
	check (ok, what);
	if (ok && v[i].check)
	  {
	    /* every 7th pixel, as the source gives it (a sparse copy of
	       scaled_check's rule) */
	    unsigned wrong = 0, n = 0;
	    for (unsigned p = 0; p < W * 1000; p += 7, n++)
	      {
		struct drm_riscos_present_rect one = { (int) (p % W), (int) (p / W), 1, 1,
						       (int) (p % W), (int) (p / W) };
		wrong += scaled_check (&bscr, &bk, &src, lin, W, 1000, &one, 1) != 0;
	      }
	    if (wrong)
	      printf ("%s    %u of %u pixels wrong\n", first_wrong, wrong, n);
	    check (!wrong, "  its pixels as the source gives them");
	  }
	(void) all;
      }
  bo_free (&code);
  bo_free (&unif);
  bo_free (&src.b);
  bo_free (&dst);
}

/* Test 19 (0.48): n buffers of kb KB made one after another, after a
   quiet wait of wait_cs (pages may be claimed ahead in it): their time,
   as a program's first buffers (Strada's page load: 124 of about 250 KB).
   Freed after. */
static unsigned creates_rounds = 1;

static void
test_creates (unsigned n, unsigned kb, unsigned wait_cs, unsigned reserve_mb)
{
  uint32_t *h = calloc (n ? n : 1, sizeof *h);
  if (!h)
    return;
  struct drm_v3d_get_param gp = { .param = DRM_V3D_PARAM_SUPPORTS_TFU };
  ioctl_ (DRM_IOCTL_V3D_GET_PARAM, &gp);	/* a call: then quiet */
  if (reserve_mb)
    {
      /* (0.49) as a program would at its start: "I'll make this much" */
      struct drm_riscos_reserve r = { .bytes = (uint64_t) reserve_mb << 20,
				      .flags = DRM_RISCOS_RESERVE_NOW };
      unsigned t0 = now_cs ();
      int e = ioctl_ (DRM_IOCTL_RISCOS_RESERVE, &r);
      char what[100];
      snprintf (what, sizeof what, "RESERVE %u MB, now: %u cs, %u KB ready", reserve_mb,
		now_cs () - t0, r.ready_kb);
      check (!e, what);
    }
  unsigned t = now_cs ();
  while (now_cs () - t < wait_cs)
    ;
  for (unsigned round = 1; round <= creates_rounds; round++)
    {
      /* (0.51) more than one round: made, freed, made again (a game
	 coming back to an area) */
      unsigned t0 = now_cs (), made = 0;
      for (unsigned i = 0; i < n; i++)
	{
	  struct drm_v3d_create_bo c = { .size = kb * 1024 };
	  if (ioctl_ (DRM_IOCTL_V3D_CREATE_BO, &c))
	    break;
	  h[i] = c.handle, made++;
	}
      unsigned took = now_cs () - t0;
      for (unsigned i = 0; i < made; i++)
	{
	  struct drm_gem_close g = { .handle = h[i] };
	  ioctl_ (DRM_IOCTL_GEM_CLOSE, &g);
	}
      char what[140];
      snprintf (what, sizeof what, "round %u: %u buffers of %u KB after %u cs quiet: %u cs, %u.%u ms each",
		round, made, kb, wait_cs, took, made ? took * 10 / made : 0,
		made ? took * 100 / made % 10 : 0);
      check (made == n, what);
    }
  free (h);
}

/* Test 16 (0.39): buffers in Mesa's sizes, as David Sharp's BOFrag.
   Mesa asks for many buffers of 2^k + 1 pages (1 MB + 4 KB): 0.13-0.38
   aligned each of 16 pages or more to 16 or 256 pages, so each left a
   gap only smaller ones could use, and the 256 MB area refused a 1 MB +
   4 KB buffer half full. 0.39 aligns only where little is wasted, and
   the area grows in 128 MB pieces (up to 1 GB by default). */
static uint32_t frag_h[2048], frag_off[2048];

static void
test_frag (void)
{
  static const uint32_t mixed[] = { 257, 129, 65, 33, 17, 9, 5, 3, 2, 1, 513, 1025 };
  for (int pass = 0; pass < 2; pass++)
    {
      uint32_t target = pass ? 128u << 20 : 384u << 20, bytes = 0, n = 0, across = 0;
      int refused = 0;
      unsigned t0 = now_cs ();
      while (bytes < target && n < 2048)
	{
	  uint32_t size = (pass ? mixed[n % 12] : 257) * 4096;
	  struct drm_v3d_create_bo c = { .size = size };
	  int r = ioctl_ (DRM_IOCTL_V3D_CREATE_BO, &c);
	  if (r)
	    {
	      refused = r;
	      break;
	    }
	  frag_h[n] = c.handle;
	  frag_off[n] = c.offset;
	  across += (c.offset >> 27) != ((c.offset + size - 1) >> 27);
	  n++;
	  bytes += size;
	}
      unsigned pieces = 0;
      uint32_t seen = 0;
      for (uint32_t i = 0; i < n; i++)
	if (!(seen & 1u << (frag_off[i] >> 27)))
	  seen |= 1u << (frag_off[i] >> 27), pieces++;
      printf ("    %s: %u buffers, %u MB, in %u piece%s of the area, %u cs%s\n",
	      pass ? "mixed sizes, 4 KB to 4 MB" : "1 MB + 4 KB each", n, bytes >> 20,
	      pieces, pieces == 1 ? "" : "s", now_cs () - t0, refused ? " (then refused)" : "");
      check (!refused && bytes >= target, pass ? "128 MB of mixed sizes, none refused"
	     : "384 MB of 1 MB + 4 KB buffers, none refused (0.38: refused at about 130 MB)");
      check (!across, "no buffer crosses from one 128 MB piece to the next");
      if (!pass)
	check (pieces >= 3, "the area grew past its first 128 MB piece");
      for (uint32_t i = 0; i < n; i++)
	{
	  struct drm_gem_close g = { .handle = frag_h[i] };
	  ioctl_ (DRM_IOCTL_GEM_CLOSE, &g);
	}
    }
}

/* Test 18 (0.47): n scaled presents drawn with *V3DRender scale draw
   <variant> (800x500 to 1600x1000, nearest): a known number of quads,
   for reading the performance counters around (cycles a quad with big
   triangles or a grid of small ones, a lookup or a constant colour).
   The screen's patch is put back after. */
static void
test_quads (unsigned n, unsigned variant)
{
  struct sys_screen scr;
  struct scr_kind k;
  const char *e = sys_screen (&scr);
  if (e || screen_kind (&scr, &k) || k.bpp != 4 || scr.width < 1600 || scr.height < 1000)
    {
      printf ("  (skipped: needs a 32bpp screen of at least 1600x1000)\n");
      return;
    }
  char cmd[64];
  snprintf (cmd, sizeof cmd, "V3DRender scale draw %u", variant);
  if (sys_cli (cmd))
    {
      check (0, "*V3DRender scale draw (0.40 or later)");
      return;
    }
  struct src big = { .fourcc = DRM_FORMAT_ABGR8888, .w = 800, .h = 500, .ph = 504 };
  uint8_t *saved = malloc ((size_t) 1000 * scr.stride);
  if (!saved || bo_new (&big.b, 800 * 504 * 4))
    {
      check (0, "memory for the test");
      free (saved);
      sys_cli ("V3DRender scale compute");
      return;
    }
  for (unsigned y = 0; y < 1000; y++)
    memcpy (saved + (size_t) y * scr.stride, scr.base + (size_t) y * scr.stride, 1600 * 4);
  src_fill (&big);
  struct drm_riscos_present_rect all = { 0, 0, 1600, 1000, 0, 0 };
  unsigned t0 = now_cs (), bad = 0;
  for (unsigned i = 0; i < n && !bad; i++)
    {
      int r = present_scaled (&big, DRM_RISCOS_PRESENT_SCALE, 1600, 1000, &all, 1, sync);
      bad = r ? 1 : wait_sync (200) != 0;
    }
  unsigned took = now_cs () - t0;
  for (unsigned y = 0; y < 1000; y++)
    memcpy (scr.base + (size_t) y * scr.stride, saved + (size_t) y * scr.stride, 1600 * 4);
  free (saved);
  bo_free (&big.b);
  sys_cli ("V3DRender scale compute");
  char what[120];
  snprintf (what, sizeof what, "%u presents drawn (variant %u, grid %u px): %u cs, %u quads each",
	    n, variant, (variant >> 16) & 255, took, 1600 * 1000 / 4);
  check (!bad, what);
}

/* Test 20 (0.59): the published fences. A frame's out_sync and BOs are
   in the area before the submit returns; its finish is seen from user
   mode, with no SWI; a frame the CPU caches is invalidated before
   done[] says so. */
static void
fences_frame (const struct drm_riscos_fences *fe, int cached)
{
  const volatile uint8_t *base = (const volatile uint8_t *) (uintptr_t) fe->base;
  const volatile uint32_t *done = (const volatile uint32_t *) (base + fe->done_offset);
  const volatile uint32_t *ent = (const volatile uint32_t *) (base + fe->syncobj_offset + sync * 8);
  struct frame f;
  bo_flags = cached ? DRM_RISCOS_BO_CPU_CACHED : 0;
  int r = frame_new (&f, 1920, 1080, 0);
  bo_flags = 0;
  if (r)
    {
      check (0, "a 1920x1080 frame");
      return;
    }
  fill (&f, 0xDEADBEEF);
  unsigned cs;
  if (cached)
    read_all (&f, &cs);			/* the old contents into the cache */
  r = frame_submit (&f, cached ? 0xFF102030 : 0xFF405060);
  uint32_t seq = ent[0], info = ent[1];
  const volatile uint32_t *be = (const volatile uint32_t *)
    (base + fe->bo_offset + f.target.handle * fe->bo_stride);
  check (r == 0 && seq && info == (DRM_RISCOS_FENCE_HAS | 1) && be[1] == seq,
	 "its out_sync's entry and its target BO's, written by the submit");
  uint32_t spins = 0;
  unsigned t0 = now_cs ();
  while ((int32_t) (done[1] - seq) < 0 && spins < 400000000u)
    if (!(++spins & 1023))
      sys_gpu_runs ();
  char what[120];
  snprintf (what, sizeof what, "seen done from user mode, no SWI (%u reads, %u cs)",
	    spins, now_cs () - t0);
  check ((int32_t) (done[1] - seq) >= 0, what);
  check (frame_check (&f, cached ? 0xFF102030 : 0xFF405060, 0xDEADBEEF),
	 cached ? "every pixel right, read through the cache at once (invalidated first)"
	 : "every pixel right");
  check (wait_sync (0) == 0, "and SYNCOBJ_WAIT agrees");
  uint32_t th = f.target.handle;
  frame_free (&f);
  const volatile uint32_t *ce = (const volatile uint32_t *) (base + fe->bo_offset + th * fe->bo_stride);
  check (ce[1] == 0, "a closed BO's entry is zero");
}

static void
test_fences (void)
{
  struct drm_riscos_fences fe;
  memset (&fe, 0, sizeof fe);
  int r = ioctl_ (DRM_IOCTL_RISCOS_FENCES, &fe);
  char what[140];
  snprintf (what, sizeof what, "DRM_IOCTL_RISCOS_FENCES: area at &%08X, done at +%u, this file's tables at +%u",
	    (unsigned) fe.base, fe.done_offset, fe.syncobj_offset);
  check (r == 0 && fe.base && fe.version == 1 && fe.syncobj_count == 256 && fe.bo_count == 4096
	 && fe.bo_stride == 32, what);
  if (r)
    return;
  fences_frame (&fe, 0);
  fences_frame (&fe, 1);
}

int
main (int argc, char **argv)
{
  int hang = 0, scale = 0, frag = 0;
  unsigned wide = 0, quads = 0, variant = 0, creates = 0, ckb = 0, cwait = 0, creserve = 0;
  const char *replay = 0;
  for (int i = 1; i < argc; i++)
    if (!strcmp (argv[i], "hang"))
      hang = 1;
    else if (!strcmp (argv[i], "scale"))
      scale = 1;			/* (0.38) test 14 only */
    else if (!strcmp (argv[i], "scale1"))
      scale = 1, scale_one = 1;		/* (0.40) its first case only, drawn */
    else if (!strcmp (argv[i], "csd") && i + 1 < argc)
      {
	wide = (unsigned) atoi (argv[++i]);	/* (0.46) test 8 alone, n workgroups */
	if (i + 1 < argc && argv[i + 1][0] >= '0' && argv[i + 1][0] <= '9')
	  {
	    csd_nops = (unsigned) atoi (argv[++i]);	/* (0.47) and that many no-ops first */
	    if (i + 1 < argc && argv[i + 1][0] >= '1' && argv[i + 1][0] <= '9')
	      csd_sg = (unsigned) atoi (argv[++i]), csd_sg = csd_sg > 15 ? 15 : csd_sg;
	  }
      }
    else if (!strcmp (argv[i], "quads") && i + 2 < argc)
      quads = (unsigned) atoi (argv[i + 1]), variant = (unsigned) strtoul (argv[i + 2], 0, 0), i += 2;
    else if (!strcmp (argv[i], "creates") && i + 3 < argc)	/* (0.48) test 19 alone */
      {
	creates = (unsigned) atoi (argv[i + 1]), ckb = (unsigned) atoi (argv[i + 2]);
	cwait = (unsigned) atoi (argv[i + 3]), i += 3;
	if (i + 1 < argc && argv[i + 1][0] >= '0' && argv[i + 1][0] <= '9')
	  creserve = (unsigned) atoi (argv[++i]);	/* (0.49) and a RESERVE first */
	if (i + 1 < argc && argv[i + 1][0] >= '1' && argv[i + 1][0] <= '9')
	  creates_rounds = (unsigned) atoi (argv[++i]);	/* (0.51) rounds */
      }
    else if (!strcmp (argv[i], "frag"))
      frag = 1;				/* (0.39) test 16 only */
    else if (!strcmp (argv[i], "replay") && i + 1 < argc)
      replay = argv[++i];
    else if (!strcmp (argv[i], "show"))
      replay_show = 1;
    else if (!strcmp (argv[i], "-o") && i + 1 < argc)
      results = fopen (results_path = argv[++i], "a");	/* add to the file */
  unsigned ver, v3d, hz;
  const char *e = sys_info (&ver, &v3d, &hz);
  if (e)
    {
      printf ("V3DRender isn't loaded: %s\n", e);
      return 1;
    }
  printf ("V3DJob: V3DRender %u.%02u, V3D %u.%u\n", ver / 100, ver % 100, v3d / 10, v3d % 10);
  e = sys_open (&file);
  if (e)
    {
      printf ("V3DRender_Open: %s\n", e);
      return 1;
    }
  sys_info (&ver, &v3d, &hz);
  printf ("Clock with a file open: %u MHz\n", hz / 1000000);
  /* (0.36) what the counters were when this run started: other
     programs' interrupts and errors before it aren't this run's */
  uint32_t empty0 = stats ()[ST_IRQS_EMPTY], mmu0 = stats ()[ST_MMU_ERRORS];
  struct drm_syncobj_create sc = { 0, 0 };
  ioctl_ (DRM_IOCTL_SYNCOBJ_CREATE, &sc);
  sync = sc.handle;

  if (creates)
    {
      printf ("\n19. Buffers made one after another (0.48)\n");
      test_creates (creates, ckb, cwait, creserve);
      struct drm_syncobj_destroy sd = { sync, 0 };
      ioctl_ (DRM_IOCTL_SYNCOBJ_DESTROY, &sd);
      sys_close (file);
      printf (fails ? "\n%d failed.\n" : "\nAll passed.\n", fails);
      if (results)
	fclose (results);
      return fails != 0;
    }
  if (quads)
    {
      printf ("\n18. Quads drawn, for the counters (0.47)\n");
      test_quads (quads, variant);
      struct drm_syncobj_destroy sd = { sync, 0 };
      ioctl_ (DRM_IOCTL_SYNCOBJ_DESTROY, &sd);
      sys_close (file);
      printf (fails ? "\n%d failed.\n" : "\nAll passed.\n", fails);
      if (results)
	fclose (results);
      return fails != 0;
    }
  if (wide)
    {
      /* (0.46) one compute job of a known size, for reading the GPU's
	 performance counters around it: n threads of 12 instructions */
      if (wide > 65535)
	wide = 65535;
      printf ("\n8. Compute on every QPU: %u workgroups (%u instructions each)\n", wide, 12 + csd_nops);
      test_csd_wide (wide);
      struct drm_syncobj_destroy sd = { sync, 0 };
      ioctl_ (DRM_IOCTL_SYNCOBJ_DESTROY, &sd);
      sys_close (file);
      printf (fails ? "\n%d failed.\n" : "\nAll passed.\n", fails);
      if (results)
	fclose (results);
      return fails != 0;
    }
  if (frag)
    {
      printf ("\n16. Buffers in Mesa's sizes (0.39): the area fills, and grows\n");
      test_frag ();
      uint32_t const *st = stats ();
      check (st[ST_IRQS_EMPTY] == empty0 && st[ST_MMU_ERRORS] == mmu0,
	     "no stray interrupts and no MMU errors in all that");
      struct drm_syncobj_destroy sd = { sync, 0 };
      ioctl_ (DRM_IOCTL_SYNCOBJ_DESTROY, &sd);
      sys_close (file);
      printf (fails ? "\n%d failed.\n" : "\nAll passed.\n", fails);
      if (results)
	fclose (results);
      status ();
      return fails != 0;
    }

  if (scale)
    {
      printf ("\n14. Scaled presents (0.38): the GPU's compute job samples the frame\n");
      test_scale ();
      printf ("\n15. Where a scaled present's time goes (0.38)\n");
      struct sys_screen scr;
      if (scale_one)
	printf ("  (skipped: scale1)\n");
      else if (sys_screen (&scr))
	printf ("  (skipped: not on the Pi)\n");	/* (the build machine's GPU runs only csd_prog) */
      else
	{
	  test_qpu_spread ();
	  test_scale_time ();
	}
      uint32_t const *st = stats ();
      check (st[ST_IRQS_EMPTY] == empty0 && st[ST_MMU_ERRORS] == mmu0,
	     "no stray interrupts and no MMU errors in all that");
      struct drm_syncobj_destroy sd = { sync, 0 };
      ioctl_ (DRM_IOCTL_SYNCOBJ_DESTROY, &sd);
      sys_close (file);
      printf (fails ? "\n%d failed.\n" : "\nAll passed.\n", fails);
      if (results)
	fclose (results);
      status ();
      return fails != 0;
    }

  if (replay)
    {
      printf ("\n9. Replaying the job in %s\n", replay);
      if (replay_load (replay) == 0)
	for (int change = NO_CHANGE; change <= LAST_CHANGE; change++)
	  replay_run (change);
      else
	check (0, "the job loaded");
      struct drm_syncobj_destroy sd = { sync, 0 };
      ioctl_ (DRM_IOCTL_SYNCOBJ_DESTROY, &sd);
      sys_close (file);
      printf (fails ? "\n%d failed.\n" : "\nAll passed.\n", fails);
      if (results)
	fclose (results);
      status ();
      return fails != 0;
    }

  struct frame f;
  if (!hang)
    {
      printf ("\n1. A 128x128 frame cleared to &44332211\n");
      if (frame_new (&f, 128, 128, 0))
	return 1;
      fill (&f, 0xDEADBEEF);
      unsigned t0 = now_cs ();
      int r = frame_submit (&f, 0x44332211);
      check (r == 0, "SUBMIT_CL accepted");
      r = wait_sync (200);
      printf ("    wait: %d after %u cs\n", r, now_cs () - t0);
      check (r == 0, "the GPU finished it (within 2 s)");
      check (now_cs () - t0 < 40, "in well under half a second (its interrupt came: no reset)");
      check (frame_check (&f, 0x44332211, 0xDEADBEEF), "every pixel cleared, nothing else touched");
      frame_free (&f);

      printf ("\n2. 1920x1080 frames\n");
      if (frame_new (&f, 1920, 1080, 0))
	return 1;
      fill (&f, 0x5A5A5A5A);
      r = frame_submit (&f, 0xFF0000FF);
      check (r == 0 && wait_sync (200) == 0, "one frame, cleared to red");
      check (frame_check (&f, 0xFF0000FF, 0x5A5A5A5A), "every pixel red");
      unsigned frames = 200, t = now_cs (), ok = 1;
      for (unsigned i = 0; i < frames && ok; i++)
	ok = frame_submit (&f, i & 1 ? 0xFF00FF00 : 0xFFFF0000) == 0 && wait_sync (200) == 0;
      t = now_cs () - t;
      check (ok, "200 frames, each waited for");
      check (frame_check (&f, 0xFF00FF00, 0x5A5A5A5A), "the last one green");
      if (t)
	printf ("    %u frames in %u cs: %u frames a second, %u MB/s written\n",
		frames, t, frames * 100 / t, (unsigned) ((uint64_t) frames * 1920 * 1080 * 4 / 1048576 * 100 / t));
      frame_free (&f);

      printf ("\n4. The TFU (texture formatting: Mesa's mipmaps and blits)\n");
      test_tfu ("lineartile", 64, 4, 3, 0);
      test_tfu ("UIF", 128, 128, 6, 1);
      test_tfu ("UIF with XOR", 256, 256, 7, 2);
      printf ("\n5. A compute job (CSD: GLES 3.1 compute shaders)\n");
      test_csd ();
      printf ("\n8. Compute on every QPU: 64, then 4096 workgroups\n");
      test_csd_wide (64);
      test_csd_wide (4096);
      printf ("\n11. Frames the CPU reads back: uncached, cached, and in its own memory (0.11)\n");
      test_cached_frame ("1920x1080, uncached (as before)", 1920, 1080, 0);
      test_cached_frame ("1920x1080, DRM_RISCOS_BO_CPU_CACHED", 1920, 1080, 1);
      test_cached_frame ("1920x1080, the program's own memory (IMPORT_MEMORY)", 1920, 1080, 2);
      printf ("\n12. Where the GPU's memory is: above 1 GB, out of the VideoCore's way (0.12)\n");
      test_where ();
      printf ("\n13. GPU time per program, and imports the CPU doesn't cache (0.13)\n");
      test_stats ();
      printf ("\n17. Imports the CPU only lets the GPU write and the display read (0.40)\n");
      test_promised ();
      printf ("\n20. Fences a program reads without a SWI (0.59)\n");
      test_fences ();
      printf ("\n7. Through RISC3D\n");
      test_risc3d ();
      uint32_t const *st = stats ();
      check (st[ST_IRQS_EMPTY] == empty0 && st[ST_MMU_ERRORS] == mmu0,
	     "no stray interrupts and no MMU errors in all that");
    }
  else
    {
      printf ("\n3. A job that never ends (the reset test)\n");
      if (frame_new (&f, 128, 128, 1))
	return 1;
      unsigned t0 = now_cs ();
      int r = frame_submit (&f, 0);
      check (r == 0, "SUBMIT_CL accepted");
      r = wait_sync (300);
      printf ("    wait: %d after %u cs\n", r, now_cs () - t0);
      check (r == 0, "V3DRender ended it (the GPU was reset)");
      frame_free (&f);
      printf ("   then a normal frame:\n");
      if (frame_new (&f, 128, 128, 0))
	return 1;
      fill (&f, 0xDEADBEEF);
      r = frame_submit (&f, 0x80402010);
      check (r == 0 && wait_sync (200) == 0, "the GPU works after the reset");
      check (frame_check (&f, 0x80402010, 0xDEADBEEF), "every pixel right");
      frame_free (&f);

      printf ("\n10. Recovering at once: V3DRender_Reset (*V3DReset)\n");
      struct frame h, q;
      if (frame_new (&h, 128, 128, 1) || frame_new (&q, 128, 128, 0))
	return 1;
      fill (&q, 0xDEADBEEF);
      check (frame_submit (&h, 0) == 0, "a job that never ends");
      check (frame_submit (&q, 0x10203040) == 0, "and a frame queued behind it");
      t0 = now_cs ();
      check (sys_reset (0) == 0, "V3DRender_Reset");
      r = wait_sync (100);
      char what[80];
      snprintf (what, sizeof what, "both ended at once (%u cs), not after the hang check",
		now_cs () - t0);
      check (r == 0 && now_cs () - t0 < 30, what);
      check (frame_check (&q, 0xDEADBEEF, 0xDEADBEEF), "the queued frame wasn't run");
      frame_free (&h);
      frame_free (&q);
      if (frame_new (&f, 128, 128, 0))
	return 1;
      fill (&f, 0xDEADBEEF);
      r = frame_submit (&f, 0x55667788);
      check (r == 0 && wait_sync (200) == 0, "the GPU works afterwards");
      check (frame_check (&f, 0x55667788, 0xDEADBEEF), "every pixel right");
      frame_free (&f);
    }

  struct drm_syncobj_destroy sd = { sync, 0 };
  ioctl_ (DRM_IOCTL_SYNCOBJ_DESTROY, &sd);
  sys_close (file);
  printf (fails ? "\n%d failed.\n" : "\nAll passed.\n", fails);
  if (results)
    fclose (results);
  status ();
  return fails != 0;
}
