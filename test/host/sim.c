/* sim.c: the core on the build machine, with a simulated V3D.

   The "GPU" here keeps a register file per bank. Writing a queue's start
   register (CT0QEA, CT1QEA, TFU ICFG, CSD CFG0) marks that queue busy;
   the test then finishes it with sim_finish(), which sets the interrupt
   status bit as the hardware would and calls the core's interrupt
   handler. Pages get scattered "physical" addresses so that the MMU code
   has to join runs. Then the tests drive the core through v3d_ioctl as
   Mesa would.

   SPDX-License-Identifier: GPL-2.0-or-later
   Copyright (c) 2026 Andrew Youll */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "v3d.h"
#include "v3d_regs.h"
#include "../../kit/src/tiling.h"
#include "qpusim.h"
#include "v3d_scale.h"
#include "../../kit/src/scale_progs.h"

/* ---- the simulated machine ---- */

static uint32_t regs[V3D_NBANKS][0x4000 / 4];
static int busy[V3D_HW_QUEUES];
static uint32_t now_cs = 1000;
static int resets, auto_finish, logs;
static uint8_t *area;
static uint32_t area_pages = 4096;	/* 16 MB */
static uint8_t claimed[65536];
static int claim_fails, claims, releases;	/* (0.25, 0.26) */
static uint32_t pt[1 << 20];

/* (0.26) an L2T flush can be left pending for a few reads, and a TMU
   write combiner flush started while one is counts as a clobber
   (GFXH-1897) */
static int l2t_pending, l2t_clobbers;

/* (0.31) render lists carried out as they start (PRESENT's test) */
static void (*present_exec) (uint32_t start, uint32_t end);
/* (0.38) compute jobs likewise, by the QPU interpreter */
static void (*csd_exec) (const uint32_t cfg[7]);

uint32_t
v3d_rd (struct v3d_dev *v3d, int bank, uint32_t off)
{
  (void) v3d;
  if (bank == V3D_BANK_CORE0 && off == V3D_CTL_L2TCACTL && l2t_pending)
    {
      l2t_pending--;
      return regs[bank][off / 4] | V3D_L2TCACTL_L2TFLS;
    }
  return regs[bank][off / 4];
}

static void
start (int q)
{
  busy[q] = 1;
}

void
v3d_wr (struct v3d_dev *v3d, int bank, uint32_t off, uint32_t val)
{
  int ver = v3d->ver;
  if (bank == V3D_BANK_CORE0 && off == V3D_CTL_INT_CLR)
    regs[bank][V3D_CTL_INT_STS / 4] &= ~val;
  else if (bank == V3D_BANK_HUB && off == V3D_HUB_INT_CLR)
    regs[bank][V3D_HUB_INT_STS / 4] &= ~val;
  else if (bank == V3D_BANK_CORE0 && off == V3D_CLE_CT0QEA)
    start (V3D_BIN);
  else if (bank == V3D_BANK_CORE0 && off == V3D_CLE_CT1QEA)
    {
      start (V3D_RENDER);
      if (present_exec)
	present_exec (regs[V3D_BANK_CORE0][V3D_CLE_CT1QBA / 4], val);
    }
  else if (bank == V3D_BANK_HUB && off == (uint32_t) V3D_TFU_ICFG (ver))
    start (V3D_TFU);
  else if (bank == V3D_BANK_CORE0 && off == (uint32_t) V3D_CSD_QUEUED_CFG0 (ver))
    {
      start (V3D_CSD);
      if (csd_exec)
	{
	  uint32_t cfg[7] = { val };
	  for (int i = 1; i <= 6; i++)
	    cfg[i] = regs[V3D_BANK_CORE0][(V3D_CSD_QUEUED_CFG0 (ver) + 4 * i) / 4];
	  csd_exec (cfg);
	}
    }
  /* busy bits read back as done, so waits end at once */
  if (bank == V3D_BANK_HUB && off == V3D_MMUC_CONTROL)
    val &= ~V3D_MMUC_CONTROL_FLUSHING;
  if (bank == V3D_BANK_HUB && off == V3D_MMU_CTL)
    val &= ~V3D_MMU_CTL_TLB_CLEARING;
  if (bank == V3D_BANK_CORE0 && off == V3D_CTL_L2TCACTL)
    {
      if (l2t_pending && (val & V3D_L2TCACTL_TMUWCF))
	l2t_clobbers++;
      val &= ~(V3D_L2TCACTL_TMUWCF | V3D_L2TCACTL_L2TFLS);
    }
  if (bank == V3D_BANK_CORE0 && off == V3D_V4_PCTR_0_CLR)	/* (0.45) */
    for (int i = 0; i < 32; i++)
      if (val & (1u << i))
	regs[bank][V3D_PCTR_0_PCTRX (i) / 4] = 0;
  if (!(bank == V3D_BANK_CORE0 && off == V3D_CTL_INT_CLR)
      && !(bank == V3D_BANK_HUB && off == V3D_HUB_INT_CLR))
    regs[bank][off / 4] = val;
}

/* scattered pages: each group of 16 is contiguous, groups reversed; the
   first 1024 pages and the top 2048 (where aligned BOs go, 0.13) are
   contiguous runs, for the super page tests */
static uint32_t pa_none;	/* (0.66) a page with no physical address (0: none) */
uint64_t
plat_page_pa (struct v3d_dev *v3d, uint32_t page)
{
  (void) v3d;
  if (pa_none && page == pa_none)
    return 0;
  if (page < 1024)
    return 0x100000000ull + (uint64_t) page * 4096;
  if (page >= 2048)
    return 0x300000000ull + (uint64_t) page * 4096;
  uint32_t g = page / 16, i = page % 16;
  return 0x200000000ull + (uint64_t) ((1000 - g) * 16 + i) * 4096;
}

static int no_finish, all_at_once, end_in_sleep = -1;	/* (0.66) */
static uint32_t moving;
static unsigned cache_cleans, cache_invals, last_cached;
uint64_t plat_virt_pa (uintptr_t va) { return va ? 0x400000000ull + (va & ~4095ull) : 0; }
void plat_zero_pages (void *p, uint32_t n) { memset (p, 0, n); }
static uint64_t clean_bytes, inval_bytes;	/* (0.66) */
void plat_cache_clean (const void *p, uint32_t n) { (void) p; clean_bytes += n; cache_cleans++; }
void plat_cache_clean_rows (const void *p, uint32_t n, uint32_t stride, uint32_t rows)
{ (void) p; (void) stride; clean_bytes += (uint64_t) n * rows; cache_cleans++; }
void plat_cache_inval (const void *p, uint32_t n) { (void) p; inval_bytes += n; cache_invals++; }
/* (0.59) published fences */
static unsigned shared_invals, laters, store64s;
static int caller_is_owner = 1;
static uint8_t *pub_mem;
static uint32_t pub_got;
static int pub_refuse;
void *
plat_pub_area (uint32_t bytes)
{
  if (pub_refuse)
    return 0;
  if (!pub_mem)
    pub_mem = calloc (1, V3D_PUB_MAX);
  if (bytes > pub_got)
    pub_got = bytes;
  return pub_mem;
}
void
plat_store64 (volatile void *p, uint32_t lo, uint32_t hi)
{
  store64s++;
  ((volatile uint32_t *) p)[0] = lo;
  ((volatile uint32_t *) p)[1] = hi;
}
void plat_cache_inval_shared (const void *p, uint32_t n) { (void) p; (void) n; shared_invals++; }
int plat_file_is_caller (struct v3d_dev *v, int f) { (void) v; (void) f; return caller_is_owner; }
int plat_task_local (uintptr_t a) { return a < 0x20000000u; }
void plat_later (void) { laters++; }

int
plat_pages_claim (struct v3d_dev *v3d, uint32_t first, uint32_t n, int cached)
{
  last_cached = (unsigned) cached;
  (void) v3d;
  if (claim_fails)
    {
      claim_fails--;
      return -1;
    }
  claims++;
  for (uint32_t p = first; p < first + n; p++)
    {
      if (claimed[p])
	{
	  printf ("FAIL: page %u claimed twice\n", p);
	  exit (1);
	}
      claimed[p] = 1;
      memset (area + p * 4096, 0xAA, 4096);	/* not zero: the core must clear */
    }
  return 0;
}

void
plat_pages_release (struct v3d_dev *v3d, uint32_t first, uint32_t n)
{
  (void) v3d;
  releases++;
  for (uint32_t p = first; p < first + n; p++)
    claimed[p] = 0;
}

/* (0.39) the area's segments, in the one calloc'd area */
static unsigned grows, shrinks, grow_fails, grow_pages_less;
int
plat_area_grow (struct v3d_dev *v3d, uint32_t s)
{
  if (grow_fails)
    {
      grow_fails--;
      return -1;
    }
  grows++;
  v3d->seg_base[s] = area + ((size_t) s << v3d->seg_shift) * 4096;
  v3d->seg_pages[s] = (1u << v3d->seg_shift) - grow_pages_less;
  return 0;
}
void
plat_area_shrink (struct v3d_dev *v3d, uint32_t s)
{
  uint32_t lo = s << v3d->seg_shift;
  for (uint32_t p = lo; p < lo + v3d->seg_pages[s]; p++)
    if (claimed[p])
      {
	printf ("FAIL: segment %u given back with page %u claimed\n", s, p);
	exit (1);
      }
  shrinks++;
}
void plat_gpu_reset (struct v3d_dev *v3d) { (void) v3d; resets++; memset (busy, 0, sizeof busy); }
uint32_t plat_time_cs (void) { return now_cs; }
static uint64_t ns_ticks;
uint64_t plat_time_ns (void) { return (uint64_t) now_cs * 10000000u + (ns_ticks += 1000); }
void plat_barrier (void) { }
unsigned plat_irq_off (void) { return 0; }
void plat_irq_restore (unsigned s) { (void) s; }
void *plat_alloc (size_t n) { return calloc (1, n); }
void *dump_buf; uint32_t dump_bytes;
void *plat_dump_buffer (uint32_t n) { free (dump_buf); dump_bytes = n; return dump_buf = calloc (1, n); }
void plat_free (void *p) { free (p); }
void plat_log (struct v3d_dev *v3d, const char *m, uint32_t v) { (void) v3d; (void) m; (void) v; logs++; }

static struct v3d_dev *dev;

/* the GPU finishes queue q: the interrupt */
static void
sim_finish (int q)
{
  if (!busy[q])
    {
      printf ("FAIL: finishing queue %d, which isn't running\n", q);
      exit (1);
    }
  busy[q] = 0;
  static const uint32_t core_bit[] = { V3D_INT_FLDONE, V3D_INT_FRDONE, 0, 0 };
  if (q == V3D_TFU)
    regs[V3D_BANK_HUB][V3D_HUB_INT_STS / 4] |= V3D_HUB_INT_TFUC;
  else if (q == V3D_CSD)
    regs[V3D_BANK_CORE0][V3D_CTL_INT_STS / 4] |= V3D_INT_CSDDONE (dev->ver);
  else
    regs[V3D_BANK_CORE0][V3D_CTL_INT_STS / 4] |= core_bit[q];
  v3d_irq (dev);
}

/* (0.52) the UpCall 6 handler: 0 none, 1 UnixLib (takes it, back at
   once), 2 a sleeper (TaskWindow: the GPU finishes, then back) */
static int sleep_mode, sleep_calls, wakes;
static volatile uint32_t *sleep_word;
static void sim_finish (int q);
static int sleep_ends;
static int nested_mode, nested_ret, nested_file;	/* (0.58) MWC serving a wait inside */
static struct drm_syncobj_wait *nested_sw;
static int ioctl_ (int f, uint32_t req, void *arg);
int
plat_sleep (volatile uint32_t *word, int ends)
{
  sleep_calls++;
  if (end_in_sleep >= 0)
    {
      /* (0.66) the program ends here; another opens the GPU */
      int f = end_in_sleep;
      end_in_sleep = -1;
      for (int q = 0; q < V3D_HW_QUEUES; q++)
	if (busy[q])
	  sim_finish (q);
      v3d_close (dev, f);
      return 0;
    }
  sleep_ends = ends;
  if (nested_mode)
    {
      nested_mode = 0;
      nested_ret = ioctl_ (nested_file, DRM_IOCTL_SYNCOBJ_WAIT, nested_sw);
    }
  sleep_word = word;
  if (sleep_mode == 2)
    for (int q = 0; q < V3D_HW_QUEUES; q++)
      if (busy[q])
	sim_finish (q);
  return sleep_mode != 0;
}
void plat_wake (void) { wakes++; }

static unsigned waits_missed;		/* (0.66) told to sleep after an event it knew of */
static int wait_seen (const volatile uint32_t *e, uint32_t seen) { return e && *e != seen; }
static void
moment (void)
{
  now_cs++;
  if (no_finish)
    regs[V3D_BANK_CORE0][V3D_CLE_CTNCA (V3D_RENDER) / 4] = ++moving;	/* a job that keeps moving */
  if (all_at_once)
    {
      all_at_once = 0;
      for (int more = 1; more;)
	{
	  more = 0;
	  for (int q = 0; q < V3D_HW_QUEUES; q++)
	    if (busy[q])
	      sim_finish (q), more = 1;
	}
    }
  if (auto_finish)
    for (int q = 0; q < V3D_HW_QUEUES; q++)
      if (busy[q])
	sim_finish (q);
}

void
plat_wait (const volatile uint32_t *events, uint32_t seen)
{
  if (wait_seen (events, seen))
    {
      waits_missed++;
      return;
    }
  moment ();
}

/* ---- tests ---- */

static int checks, failures;
#define CHECK(c) do { checks++; if (!(c)) { failures++; \
  printf ("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

static int
ioctl_ (int f, uint32_t req, void *arg)
{
  return v3d_ioctl (dev, f, req, arg);
}

static uint32_t
bo_new (int f, uint32_t size, uint32_t *offset)
{
  struct drm_v3d_create_bo c = { .size = size };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_CREATE_BO, &c) == 0);
  if (offset)
    *offset = c.offset;
  return c.handle;
}

static uint32_t
syncobj (int f, int signalled)
{
  struct drm_syncobj_create c = { 0, signalled ? DRM_SYNCOBJ_CREATE_SIGNALED : 0 };
  CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_CREATE, &c) == 0);
  return c.handle;
}

static int
syncobj_done (int f, uint32_t h)
{
  struct drm_syncobj_wait w = { .handles = (uintptr_t) &h, .timeout_nsec = 0,
				.count_handles = 1 };
  return ioctl_ (f, DRM_IOCTL_SYNCOBJ_WAIT, &w) == 0;
}

static void
setup (int ver)
{
  memset (regs, 0, sizeof regs);
  memset (busy, 0, sizeof busy);
  memset (claimed, 0, sizeof claimed);
  resets = 0;
  if (ver == 42)
    {
      regs[V3D_BANK_HUB][V3D_HUB_IDENT0 / 4] = 0x42554856;
      regs[V3D_BANK_HUB][V3D_HUB_IDENT1 / 4] = 0x000e1124;	/* a Pi 4's */
      regs[V3D_BANK_HUB][V3D_HUB_IDENT3 / 4] = 0x00000e00;
    }
  else
    regs[V3D_BANK_HUB][V3D_HUB_IDENT1 / 4] = 0x00000117;	/* 7.1, 1 core */
  regs[V3D_BANK_HUB][V3D_MMU_DEBUG_INFO / 4] = (6 << 8) | (2 << 4);
  regs[V3D_BANK_CORE0][V3D_CTL_IDENT0 / 4] = 0x04443356;
  dev = calloc (1, sizeof *dev);
  area = calloc (area_pages, 4096);
  dev->ver = ver;
  dev->pt = pt;
  dev->pt_pa = 0x80000000ull;
  dev->scratch_pa = 0x80400000ull;
  dev->area = area;
  dev->area_pages = area_pages;
}

static void
teardown (void)
{
  v3d_fini (dev);
  int left = 0;
  for (uint32_t p = 0; p < area_pages; p++)
    left += claimed[p];
  CHECK (left == 0);			/* every page given back */
  free (area);
  free (dev);
}

static void
test_probe_and_bo (void)
{
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0);
  CHECK (dev->ver == 42 && dev->cores == 1 && dev->rev == 14);
  CHECK (dev->va_width == 32 && dev->pa_width == 36);
  CHECK (v3d_init (dev) == 0);
  CHECK (dev->noverflow_pool == V3D_OVERFLOW_POOL / 2);
  CHECK (regs[V3D_BANK_HUB][V3D_MMU_PT_PA_BASE / 4] == 0x80000);
  CHECK (regs[V3D_BANK_HUB][V3D_MMU_CTL / 4] & V3D_MMU_CTL_ENABLE);
  int f = v3d_open (dev, 77);
  CHECK (f >= 0);

  uint32_t off, h = bo_new (f, 10000, &off);
  CHECK (h == 1 && off != 0 && (off & 4095) == 0);
  struct drm_v3d_mmap_bo m = { .handle = h };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_MMAP_BO, &m) == 0);
  uint8_t *p = (uint8_t *) (uintptr_t) m.offset;
  CHECK (p == area + off);
  CHECK (p[0] == 0 && p[3 * 4096 - 1] == 0);	/* zeroed */
  uint32_t page = off >> 12;
  CHECK ((pt[page] & (1u << 28)) && (pt[page] & (1u << 29)));
  CHECK ((uint64_t) (pt[page] & 0xffffff) << 12 == plat_page_pa (dev, page));
  CHECK (pt[page + 3] == 0);			/* 3 pages only */

  struct drm_v3d_get_bo_offset o = { .handle = h };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_GET_BO_OFFSET, &o) == 0 && o.offset == off);
  struct drm_v3d_get_param gp = { .param = DRM_V3D_PARAM_V3D_HUB_IDENT1 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_GET_PARAM, &gp) == 0 && gp.value == 0x000e1124);
  gp.param = DRM_V3D_PARAM_V3D_CORE0_IDENT0;
  gp.value = 0;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_GET_PARAM, &gp) == 0 && gp.value == 0x04443356);
  gp.param = DRM_V3D_PARAM_SUPPORTS_CSD;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_GET_PARAM, &gp) == 0 && gp.value == 1);
  gp.param = 999;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_GET_PARAM, &gp) == -V3D_EINVAL);
  struct drm_v3d_create_bo bad = { .size = 4096, .flags = 1 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_CREATE_BO, &bad) == -V3D_EINVAL);

  /* a big BO over scattered pages: 4K, 64K and 1M entries */
  uint32_t off2;
  bo_new (f, 600 * 4096, &off2);
  uint32_t p2 = off2 >> 12, n4 = 0, n64 = 0, n1m = 0;
  for (uint32_t i = 0; i < 600; i++)
    {
      uint32_t e = pt[p2 + i];
      CHECK ((uint64_t) (e & 0xffffff) << 12 == plat_page_pa (dev, p2 + i));
      if (e & (1u << 31)) n1m++;
      else if (e & (1u << 30)) n64++;
      else n4++;
    }
  CHECK (n64 > 0);
  printf ("  600-page BO at page %u: %u 4K, %u 64K, %u 1M entries\n", p2, n4, n64, n1m);

  struct drm_gem_close gc = { .handle = h };
  CHECK (ioctl_ (f, DRM_IOCTL_GEM_CLOSE, &gc) == 0);
  CHECK (pt[page] == 0);
  CHECK (ioctl_ (f, DRM_IOCTL_GEM_CLOSE, &gc) == -V3D_EINVAL);
  v3d_close (dev, f);
  teardown ();
}

static void
test_cl_jobs (void)
{
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  int f = v3d_open (dev, 1);
  uint32_t tex = bo_new (f, 4096, 0), cl = bo_new (f, 8192, 0);
  uint32_t out = syncobj (f, 0), tfu_out = syncobj (f, 0);
  CHECK (!syncobj_done (f, out));

  /* a TFU job writes tex; a CL job then uses it: the render waits */
  struct drm_v3d_submit_tfu t = { .icfg = 1, .bo_handles = { tex }, .out_sync = tfu_out };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_TFU, &t) == 0);
  CHECK (busy[V3D_TFU]);
  uint32_t handles[] = { tex, cl };
  struct drm_v3d_submit_cl s = {
    .bcl_start = 0x1000, .bcl_end = 0x1100, .rcl_start = 0x2000, .rcl_end = 0x2100,
    .qma = 0x3000, .qms = 0x1000, .qts = 0x4000,
    .bo_handles = (uintptr_t) handles, .bo_handle_count = 2, .out_sync = out,
  };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  CHECK (busy[V3D_BIN]);			/* bin doesn't wait for BOs (as Linux) */
  CHECK (regs[V3D_BANK_CORE0][V3D_CLE_CT0QBA / 4] == 0x1000);
  CHECK (regs[V3D_BANK_CORE0][V3D_CLE_CT0QMA / 4] == 0x3000);
  CHECK (regs[V3D_BANK_CORE0][V3D_CLE_CT0QTS / 4] == (0x4000 | V3D_CLE_CT0QTS_ENABLE));
  CHECK (!busy[V3D_RENDER]);

  /* the binner runs out of memory: it gets the pool's */
  uint32_t pool = dev->noverflow_pool;
  regs[V3D_BANK_CORE0][V3D_CTL_INT_STS / 4] |= V3D_INT_OUTOMEM;
  v3d_irq (dev);
  CHECK (dev->noverflow_pool == pool - 1);
  CHECK (regs[V3D_BANK_CORE0][V3D_PTB_BPOS / 4] == V3D_OVERFLOW_BYTES);
  CHECK (regs[V3D_BANK_CORE0][V3D_PTB_BPOA / 4] != 0);

  sim_finish (V3D_BIN);
  CHECK (!busy[V3D_RENDER]);			/* still waiting for the TFU */
  sim_finish (V3D_TFU);
  CHECK (syncobj_done (f, tfu_out));
  CHECK (busy[V3D_RENDER]);
  CHECK (regs[V3D_BANK_CORE0][V3D_CLE_CT1QBA / 4] == 0x2000);
  CHECK (!syncobj_done (f, out));

  struct drm_v3d_wait_bo w = { .handle = cl, .timeout_ns = 0 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_WAIT_BO, &w) == -V3D_ETIME);

  /* closing a BO the GPU is using: it stays until the job is done */
  int clbo = dev->files[f].handles[cl];
  struct drm_gem_close gc = { .handle = cl };
  CHECK (ioctl_ (f, DRM_IOCTL_GEM_CLOSE, &gc) == 0);
  CHECK (dev->bos[clbo].used && pt[dev->bos[clbo].first] != 0);

  sim_finish (V3D_RENDER);
  CHECK (syncobj_done (f, out));
  w.handle = tex;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_WAIT_BO, &w) == 0);
  CHECK (dev->noverflow_pool == pool + 1);	/* overflow memory back (the
						   pool was topped up meanwhile) */
  CHECK (!dev->bos[clbo].used);			/* and the closed BO gone */

  /* a sync file: export, wait, close */
  struct drm_syncobj_handle sh = { .handle = out,
				   .flags = DRM_SYNCOBJ_HANDLE_TO_FD_FLAGS_EXPORT_SYNC_FILE };
  CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_HANDLE_TO_FD, &sh) == 0 && sh.fd > 0);
  struct drm_riscos_sync_file sf = { .fd = sh.fd, .timeout_ms = 0 };
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_SYNC_FILE_WAIT, &sf) == 0 && sf.signalled);
  uint32_t imp = syncobj (f, 0);
  struct drm_syncobj_handle ih = { .handle = imp, .fd = sh.fd,
				   .flags = DRM_SYNCOBJ_FD_TO_HANDLE_FLAGS_IMPORT_SYNC_FILE };
  CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_FD_TO_HANDLE, &ih) == 0 && syncobj_done (f, imp));
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_SYNC_FILE_CLOSE, &sf) == 0);
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_SYNC_FILE_WAIT, &sf) == -V3D_EINVAL);

  /* in_sync_bcl: a bin job waits for a sync object */
  uint32_t gate = syncobj (f, 0), out2 = syncobj (f, 0);
  struct drm_v3d_submit_tfu t2 = { .icfg = 1, .bo_handles = { tex }, .out_sync = gate };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_TFU, &t2) == 0);
  struct drm_v3d_submit_cl s2 = { .bcl_start = 1, .bcl_end = 2, .rcl_start = 3, .rcl_end = 4,
				  .in_sync_bcl = gate, .out_sync = out2,
				  .flags = DRM_V3D_SUBMIT_CL_FLUSH_CACHE };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s2) == 0);
  CHECK (!busy[V3D_BIN]);
  sim_finish (V3D_TFU);
  CHECK (busy[V3D_BIN]);
  sim_finish (V3D_BIN);
  sim_finish (V3D_RENDER);
  CHECK (syncobj_done (f, out2));		/* after the cache clean */
  CHECK (dev->stats.jobs[V3D_CACHE_CLEAN] == 1);

  /* a wait that sleeps: the GPU finishes while we wait */
  uint32_t out3 = syncobj (f, 0);
  struct drm_v3d_submit_cl s3 = { .rcl_start = 5, .rcl_end = 6, .out_sync = out3 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s3) == 0);
  CHECK (!busy[V3D_BIN] && busy[V3D_RENDER]);	/* no bin when bcl is empty */
  auto_finish = 1;
  struct drm_syncobj_wait sw = { .handles = (uintptr_t) &out3, .timeout_nsec = INT64_MAX,
				 .count_handles = 1, .flags = DRM_SYNCOBJ_WAIT_FLAGS_WAIT_ALL };
  CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_WAIT, &sw) == 0);
  auto_finish = 0;

  /* unsupported things are refused as Linux refuses them */
  s3.flags = DRM_V3D_SUBMIT_EXTENSION;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s3) == -V3D_EINVAL);
  s3.flags = 0;
  s3.pad = 1;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s3) == -V3D_EINVAL);
  uint32_t nobo = 99;
  struct drm_v3d_submit_cl s4 = { .rcl_start = 5, .rcl_end = 6,
				  .bo_handles = (uintptr_t) &nobo, .bo_handle_count = 1 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s4) == -V3D_ENOENT);
  CHECK (!busy[V3D_RENDER]);
  CHECK (ioctl_ (f, 0x12345678, &s4) == -V3D_ENOTTY);
  v3d_close (dev, f);
  teardown ();
}

/* an older (shorter) TFU structure, as Mesa 20.3 sends it: no flags,
   extensions or 7.1 fields */
struct old_tfu
{
  uint32_t icfg, iia, iis, ica, iua, ioa, ios, coef[4], bo_handles[4], in_sync, out_sync;
};

static void
test_old_struct_csd_reset (void)
{
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  int f = v3d_open (dev, 1);
  uint32_t b = bo_new (f, 4096, 0), out = syncobj (f, 0);
  struct old_tfu t = { .icfg = 5, .iia = 0x1234, .bo_handles = { b }, .out_sync = out };
  uint32_t req = _IOC (_IOC_WRITE, 'd', DRM_COMMAND_BASE + DRM_V3D_SUBMIT_TFU, sizeof t);
  CHECK (sizeof t < sizeof (struct drm_v3d_submit_tfu));
  CHECK (ioctl_ (f, req, &t) == 0);
  CHECK (regs[V3D_BANK_HUB][V3D_TFU_IIA (42) / 4] == 0x1234);
  CHECK (regs[V3D_BANK_HUB][V3D_TFU_ICFG (42) / 4] == (5 | V3D_TFU_ICFG_IOC));
  sim_finish (V3D_TFU);
  CHECK (syncobj_done (f, out));

  /* compute, then its cache clean */
  uint32_t cout = syncobj (f, 0);
  struct drm_v3d_submit_csd c = { .cfg = { 0x10000, 0x10000, 0x10000, 0, 7, 0x100, 0x200 },
				  .bo_handles = (uintptr_t) &b, .bo_handle_count = 1,
				  .out_sync = cout };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CSD, &c) == 0);
  CHECK (busy[V3D_CSD]);
  CHECK (regs[V3D_BANK_CORE0][V3D_CSD_QUEUED_CFG0 (42) / 4] == 0x10000);
  CHECK (regs[V3D_BANK_CORE0][(V3D_CSD_QUEUED_CFG0 (42) + 24) / 4] == 0x200);
  CHECK (!syncobj_done (f, cout));
  sim_finish (V3D_CSD);
  CHECK (syncobj_done (f, cout));

  /* a hang: the render job makes no progress for 500 ms */
  uint32_t hout = syncobj (f, 0);
  struct drm_v3d_submit_cl s = { .rcl_start = 0x10, .rcl_end = 0x20, .out_sync = hout };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  CHECK (busy[V3D_RENDER]);
  now_cs += 20;
  v3d_service (dev);				/* notes the start */
  now_cs += 60;
  regs[V3D_BANK_CORE0][V3D_CLE_CTNCA (1) / 4] = 0x18;	/* it moved */
  v3d_service (dev);
  CHECK (resets == 0);
  now_cs += 30;
  v3d_service (dev);
  CHECK (resets == 0);				/* not 500 ms since */
  now_cs += 30;
  v3d_service (dev);				/* and then it hadn't moved */
  CHECK (resets == 1 && dev->stats.timeouts == 1);
  CHECK (dev->stats.first_hang.q == V3D_RENDER && dev->stats.first_hang.ct1ca == 0x18
	 && dev->stats.first_hang.start == 0x10 && dev->stats.first_hang.end == 0x20
	 && dev->stats.first_hang.words_at == 0x08 && dev->stats.first_hang.words[0] == 0);
  CHECK (dev->stats.last_hang.q == V3D_RENDER);
  CHECK (syncobj_done (f, hout));		/* signalled, as failed */
  struct drm_v3d_get_param rc = { .param = DRM_V3D_PARAM_GLOBAL_RESET_COUNTER };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_GET_PARAM, &rc) == 0 && rc.value == 1);
  rc.param = DRM_V3D_PARAM_CONTEXT_RESET_COUNTER;
  rc.value = 0;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_GET_PARAM, &rc) == 0 && rc.value == 1);
  CHECK (regs[V3D_BANK_HUB][V3D_MMU_CTL / 4] & V3D_MMU_CTL_ENABLE);	/* MMU back */

  /* a bin job that hangs: its render job is never run */
  uint32_t bout = syncobj (f, 0);
  struct drm_v3d_submit_cl bh = { .bcl_start = 0x30, .bcl_end = 0x31, .rcl_start = 0x40,
				  .rcl_end = 0x50, .out_sync = bout };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &bh) == 0);
  CHECK (busy[V3D_BIN] && !busy[V3D_RENDER]);
  uint32_t rstarts = 0;
  regs[V3D_BANK_CORE0][V3D_CLE_CT1QBA / 4] = 0;
  now_cs += 20;
  v3d_service (dev);
  now_cs += 60;
  v3d_service (dev);
  CHECK (resets == 2 && dev->stats.timeouts == 2);
  CHECK (dev->stats.last_hang.q == V3D_BIN && dev->stats.last_hang.start == 0x30
	 && dev->stats.first_hang.q == V3D_RENDER);
  CHECK (!busy[V3D_RENDER] && regs[V3D_BANK_CORE0][V3D_CLE_CT1QBA / 4] != 0x40);
  CHECK (syncobj_done (f, bout));		/* the render job ended unrun */
  (void) rstarts;

  /* the GPU still works after the reset */
  uint32_t aout = syncobj (f, 0);
  s.out_sync = aout;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  sim_finish (V3D_RENDER);
  CHECK (syncobj_done (f, aout));

  /* (0.10) a job that keeps moving for ever is reset after 5 s */
  uint32_t lout = syncobj (f, 0);
  s.out_sync = lout;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  int r0 = resets;
  v3d_service (dev);				/* notes the start */
  for (int i = 0; i < 60 && resets == r0; i++)
    {
      now_cs += 10;
      regs[V3D_BANK_CORE0][V3D_CLE_CTNCA (1) / 4] += 8;	/* always moving */
      v3d_service (dev);
    }
  CHECK (resets == r0 + 1);
  CHECK (syncobj_done (f, lout));

  /* (0.10) recovery: a hung job with others queued behind it, all ended */
  uint32_t c1 = syncobj (f, 0), c2 = syncobj (f, 0), c3 = syncobj (f, 0);
  uint32_t cb = bo_new (f, 65536, 0);
  int cbo = dev->files[f].handles[cb];
  struct drm_v3d_submit_cl k1 = { .rcl_start = 0x10, .rcl_end = 0x20, .out_sync = c1,
				  .bo_handles = (uintptr_t) &cb, .bo_handle_count = 1 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &k1) == 0);
  k1.out_sync = c2;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &k1) == 0);
  k1.out_sync = c3;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &k1) == 0);
  CHECK (busy[V3D_RENDER] && !syncobj_done (f, c1) && !syncobj_done (f, c3));
  struct drm_gem_close gc = { .handle = cb };
  CHECK (ioctl_ (f, DRM_IOCTL_GEM_CLOSE, &gc) == 0);
  CHECK (dev->bos[cbo].refs > 0);		/* the jobs still hold it */
  r0 = resets;
  v3d_cancel_all (dev);
  CHECK (resets == r0 + 1);
  CHECK (syncobj_done (f, c1) && syncobj_done (f, c2) && syncobj_done (f, c3));
  CHECK (!busy[V3D_RENDER] && !dev->head[V3D_RENDER] && !dev->active[V3D_RENDER]);
  CHECK (dev->bos[cbo].refs == 0);		/* and let it go */
  v3d_cancel_all (dev);				/* with nothing to do */
  CHECK (resets == r0 + 2);
  /* and it still works */
  uint32_t c4 = syncobj (f, 0);
  s.out_sync = c4;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  sim_finish (V3D_RENDER);
  CHECK (syncobj_done (f, c4));

  /* (0.11) a cached BO: mapped cacheable, cleaned at submit, invalidated
     at the file's next request after the job */
  struct drm_v3d_create_bo cc = { .size = 8192, .flags = DRM_RISCOS_BO_CPU_CACHED };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_CREATE_BO, &cc) == 0 && last_cached == 1);
  int ccbo = dev->files[f].handles[cc.handle];
  CHECK (dev->bos[ccbo].cached && dev->bos[ccbo].file == f);
  struct drm_v3d_create_bo bad = { .size = 4096, .flags = 1 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_CREATE_BO, &bad) == -V3D_EINVAL);
  unsigned cl0 = cache_cleans, in0 = cache_invals;
  uint32_t c5 = syncobj (f, 0);
  struct drm_v3d_submit_cl k5 = { .rcl_start = 0x10, .rcl_end = 0x20, .out_sync = c5,
				  .bo_handles = (uintptr_t) &cc.handle, .bo_handle_count = 1 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &k5) == 0);
  CHECK (cache_cleans == cl0 + 1 && cache_invals == in0);
  sim_finish (V3D_RENDER);
  CHECK (syncobj_done (f, c5));			/* a request: the wait */
  CHECK (cache_invals == in0 + 1 && !dev->bos[ccbo].stale && dev->files[f].nstale == 0);
  struct drm_v3d_get_param gp = { .param = DRM_V3D_PARAM_SUPPORTS_TFU };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_GET_PARAM, &gp) == 0 && cache_invals == in0 + 1);	/* once */
  /* an ordinary BO: no cache work */
  uint32_t ob = bo_new (f, 4096, 0);
  cl0 = cache_cleans;
  k5.bo_handles = (uintptr_t) &ob;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &k5) == 0 && cache_cleans == cl0);
  sim_finish (V3D_RENDER);

  /* (0.11) importing the program's memory */
  static uint8_t mem[5 * 4096] __attribute__ ((aligned (4096)));
  struct drm_riscos_import_memory im = { .address = (uintptr_t) mem, .size = 3 * 4096 };
  uint32_t used0 = dev->pages_used;
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_IMPORT_MEMORY, &im) == 0 && im.handle && im.offset);
  int ibo = dev->files[f].handles[im.handle];
  CHECK (dev->bos[ibo].imported && dev->bos[ibo].npages == 3 && dev->pages_used == used0);
  for (uint32_t i = 0; i < 3; i++)
    CHECK ((pt[(im.offset >> 12) + i] & 0xFFFFFF)
	   == (uint32_t) ((0x400000000ull + (uintptr_t) mem + i * 4096) >> 12 & 0xFFFFFF)
	   && (pt[(im.offset >> 12) + i] & (1u << 28)));
  struct drm_v3d_mmap_bo mm = { .handle = im.handle };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_MMAP_BO, &mm) == 0 && mm.offset == (uintptr_t) mem);
  struct drm_riscos_import_memory im2 = { .address = (uintptr_t) mem + 4, .size = 4096 };
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_IMPORT_MEMORY, &im2) == -V3D_EINVAL);	/* unaligned */
  im2.address = (uintptr_t) mem;
  im2.size = 100;
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_IMPORT_MEMORY, &im2) == -V3D_EINVAL);
  im2.size = 0;
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_IMPORT_MEMORY, &im2) == -V3D_EINVAL);
  /* used by a job, then closed: (0.60) the close waits for the job, then
     it's out of the MMU */
  cl0 = cache_cleans;
  in0 = cache_invals;
  k5.bo_handles = (uintptr_t) &im.handle;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &k5) == 0 && cache_cleans == cl0 + 1);
  struct drm_gem_close gci = { .handle = im.handle };
  auto_finish = 1;
  CHECK (ioctl_ (f, DRM_IOCTL_GEM_CLOSE, &gci) == 0);
  auto_finish = 0;
  CHECK (!busy[V3D_RENDER] && dev->stats.import_waits == 1);
  v3d_service (dev);
  CHECK (!dev->bos[ibo].used && !(pt[im.offset >> 12] & (1u << 28)));
  CHECK (dev->pages_used == used0);
  /* (0.40) the promises: cleaned once at the import, then left alone */
  {
    struct drm_riscos_import_memory ip = { .address = (uintptr_t) mem, .size = 3 * 4096,
      .flags = DRM_RISCOS_IMPORT_NO_CPU_WRITES | DRM_RISCOS_IMPORT_NO_CPU_READS };
    cl0 = cache_cleans;
    in0 = cache_invals;
    uint32_t sk0 = dev->stats.cache_skipped;
    CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_IMPORT_MEMORY, &ip) == 0 && cache_cleans == cl0 + 1);
    for (int i = 0; i < 3; i++)
      {
	k5.bo_handles = (uintptr_t) &ip.handle;
	CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &k5) == 0);
	sim_finish (V3D_RENDER);
	CHECK (ioctl_ (f, DRM_IOCTL_V3D_GET_PARAM, &gp) == 0);
      }
    CHECK (cache_cleans == cl0 + 1 && cache_invals == in0 && dev->stats.cache_skipped == sk0 + 6);
    struct drm_gem_close gp2 = { .handle = ip.handle };
    CHECK (ioctl_ (f, DRM_IOCTL_GEM_CLOSE, &gp2) == 0);
    /* reads only promised: cleaned before each job, not invalidated */
    ip.flags = DRM_RISCOS_IMPORT_NO_CPU_READS;
    cl0 = cache_cleans;
    CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_IMPORT_MEMORY, &ip) == 0 && cache_cleans == cl0);
    k5.bo_handles = (uintptr_t) &ip.handle;
    CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &k5) == 0 && cache_cleans == cl0 + 1);
    sim_finish (V3D_RENDER);
    CHECK (ioctl_ (f, DRM_IOCTL_V3D_GET_PARAM, &gp) == 0 && cache_invals == in0);
    gp2.handle = ip.handle;
    CHECK (ioctl_ (f, DRM_IOCTL_GEM_CLOSE, &gp2) == 0);
    ip.flags = 8;				/* unknown */
    CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_IMPORT_MEMORY, &ip) == -V3D_EINVAL);
    v3d_service (dev);
  }

  /* a client that goes away with its jobs still running */
  int g = v3d_open (dev, 2);
  uint32_t gb = bo_new (g, 65536, 0);
  struct drm_v3d_submit_cl gs = { .rcl_start = 1, .rcl_end = 2,
				  .bo_handles = (uintptr_t) &gb, .bo_handle_count = 1 };
  CHECK (ioctl_ (g, DRM_IOCTL_V3D_SUBMIT_CL, &gs) == 0);
  v3d_close (dev, g);
  CHECK (!v3d_file_valid (dev, g));
  sim_finish (V3D_RENDER);
  v3d_close (dev, f);
  teardown ();
}

/* (0.13) riscos-mesa's four: aligned BOs for 64K/1M entries, busy time
   per file, uncached imports, innocent jobs run again after a reset */
static void
test_013 (void)
{
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  int f = v3d_open (dev, 1), g = v3d_open (dev, 2);

  /* alignment: 1 MB BOs on a 1 MB GPU address, 64 KB ones on 64 KB */
  uint32_t o4k, o1m, o64k, o20k;
  bo_new (f, 4096, &o4k);
  uint32_t h1m = bo_new (f, 1 << 20, &o1m);
  bo_new (f, 65536, &o64k);
  bo_new (f, 20480, &o20k);
  CHECK ((o1m & 0xFFFFF) == 0 && (o64k & 0xFFFF) == 0);
  CHECK (o20k < o1m);				/* small ones still fill holes */
  uint32_t p1m = o1m >> 12, p64k = o64k >> 12;
  /* the sim's first 512 pages are physically contiguous: a super page */
  CHECK (p1m >= 2048 && (pt[p1m] & (1u << 31)) && (pt[p1m + 255] & (1u << 31)));
  /* later pages are contiguous in aligned 16s: big pages */
  CHECK ((pt[p64k] & (1u << 30)) && (pt[p64k + 15] & (1u << 30)) && !(pt[p64k] & (1u << 31)));
  (void) h1m;

  /* busy time per file (DRM_IOCTL_RISCOS_FILE_STATS) */
  struct drm_riscos_file_stats st;
  memset (&st, 0xEE, sizeof st);
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_FILE_STATS, &st) == 0);
  CHECK (st.file[V3D_BIN].jobs == 0 && st.file[V3D_RENDER].busy_ns == 0);
  struct drm_v3d_submit_cl s = { .bcl_start = 0x30, .bcl_end = 0x31, .rcl_start = 0x40,
				 .rcl_end = 0x50 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  sim_finish (V3D_BIN);
  sim_finish (V3D_RENDER);
  uint32_t b = bo_new (g, 4096, 0);
  struct drm_v3d_submit_csd c = { .cfg = { 0x10000, 0x10000, 0x10000, 0, 7, 0x100, 0x200 },
				  .bo_handles = (uintptr_t) &b, .bo_handle_count = 1 };
  CHECK (ioctl_ (g, DRM_IOCTL_V3D_SUBMIT_CSD, &c) == 0);
  sim_finish (V3D_CSD);
  v3d_service (dev);
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_FILE_STATS, &st) == 0);
  CHECK (st.file[V3D_BIN].jobs == 1 && st.file[V3D_RENDER].jobs == 1
	 && st.file[V3D_BIN].busy_ns > 0 && st.file[V3D_RENDER].busy_ns > 0
	 && st.file[V3D_CSD].jobs == 0 && st.file[V3D_CSD].busy_ns == 0);
  CHECK (st.all[V3D_CSD].jobs == 1 && st.all[V3D_CACHE_CLEAN].jobs == 1
	 && st.all[V3D_CACHE_CLEAN].busy_ns > 0
	 && st.all[V3D_BIN].busy_ns == st.file[V3D_BIN].busy_ns);
  struct drm_riscos_file_stats sg;
  CHECK (ioctl_ (g, DRM_IOCTL_RISCOS_FILE_STATS, &sg) == 0);
  CHECK (sg.file[V3D_CSD].jobs == 1 && sg.file[V3D_CACHE_CLEAN].jobs == 1
	 && sg.file[V3D_CSD].busy_ns > 0 && sg.file[V3D_BIN].jobs == 0);
  CHECK (dev->stats.busy_ns[V3D_CSD] == sg.file[V3D_CSD].busy_ns);

  /* an uncached import: no cache maintenance; unknown flags refused */
  static uint8_t scr[4 * 4096] __attribute__ ((aligned (4096)));
  struct drm_riscos_import_memory im = { .address = (uintptr_t) scr, .size = sizeof scr,
					 .flags = DRM_RISCOS_IMPORT_UNCACHED };
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_IMPORT_MEMORY, &im) == 0 && im.handle);
  CHECK (dev->bos[dev->files[f].handles[im.handle]].nocache);
  unsigned cl0 = cache_cleans, in0 = cache_invals;
  struct drm_v3d_submit_cl k = { .rcl_start = 0x10, .rcl_end = 0x20,
				 .bo_handles = (uintptr_t) &im.handle, .bo_handle_count = 1 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &k) == 0);
  sim_finish (V3D_RENDER);
  v3d_service (dev);
  struct drm_v3d_get_param gp = { .param = DRM_V3D_PARAM_SUPPORTS_TFU };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_GET_PARAM, &gp) == 0);
  CHECK (cache_cleans == cl0 && cache_invals == in0 && dev->files[f].nstale == 0);
  struct drm_riscos_import_memory im2 = { .address = (uintptr_t) scr, .size = 4096, .flags = 8 };
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_IMPORT_MEMORY, &im2) == -V3D_EINVAL);
  im2.flags = 0;					/* a cached one still is */
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_IMPORT_MEMORY, &im2) == 0);
  k.bo_handles = (uintptr_t) &im2.handle;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &k) == 0 && cache_cleans == cl0 + 1);
  sim_finish (V3D_RENDER);

  /* a render job hangs while the next frame's bin job runs: the bin
     job is run again (Linux's resubmit), and its render job then runs */
  uint32_t o1 = syncobj (f, 0), o2 = syncobj (f, 0);
  s.out_sync = o1;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  sim_finish (V3D_BIN);				/* frame 1's render job starts */
  struct drm_v3d_submit_cl s2 = { .bcl_start = 0x60, .bcl_end = 0x61, .rcl_start = 0x70,
				  .rcl_end = 0x80, .out_sync = o2 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s2) == 0);
  CHECK (busy[V3D_BIN] && busy[V3D_RENDER]);	/* both on the GPU */
  regs[V3D_BANK_CORE0][V3D_CLE_CT0QBA / 4] = 0;
  int r0 = resets;
  now_cs += 20;
  v3d_service (dev);
  now_cs += 60;
  regs[V3D_BANK_CORE0][V3D_CLE_CTNCA (0) / 4] += 8;	/* the bin job is moving */
  v3d_service (dev);
  CHECK (resets == r0 + 1 && dev->stats.requeued == 1);
  CHECK (syncobj_done (f, o1) && !syncobj_done (f, o2));
  CHECK (busy[V3D_BIN] && regs[V3D_BANK_CORE0][V3D_CLE_CT0QBA / 4] == 0x60);	/* again */
  sim_finish (V3D_BIN);
  CHECK (busy[V3D_RENDER] && regs[V3D_BANK_CORE0][V3D_CLE_CT1QBA / 4] == 0x70);
  sim_finish (V3D_RENDER);
  CHECK (syncobj_done (f, o2));
  struct drm_v3d_get_param rc = { .param = DRM_V3D_PARAM_CONTEXT_RESET_COUNTER };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_GET_PARAM, &rc) == 0 && rc.value == 1);	/* the guilty one */

  /* *V3DReset (cancel_all) still ends everything, innocent or not */
  s.out_sync = o1;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  sim_finish (V3D_BIN);
  s2.out_sync = o2;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s2) == 0);
  CHECK (busy[V3D_BIN] && busy[V3D_RENDER]);
  v3d_cancel_all (dev);
  CHECK (!busy[V3D_BIN] && !busy[V3D_RENDER] && dev->stats.requeued == 1);
  CHECK (syncobj_done (f, o1) && syncobj_done (f, o2) && !dev->head[V3D_RENDER]);

  v3d_close (dev, g);
  v3d_close (dev, f);
  teardown ();
}

/* (0.15) a cached BO used by two jobs: invalidated once, after the last */
static void
test_015 (void)
{
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  int f = v3d_open (dev, 1);
  struct drm_v3d_create_bo cc = { .size = 8192, .flags = DRM_RISCOS_BO_CPU_CACHED };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_CREATE_BO, &cc) == 0);
  int bo = dev->files[f].handles[cc.handle];
  uint32_t o1 = syncobj (f, 0), o2 = syncobj (f, 0);
  struct drm_v3d_submit_cl k = { .rcl_start = 0x10, .rcl_end = 0x20, .out_sync = o1,
				 .bo_handles = (uintptr_t) &cc.handle, .bo_handle_count = 1 };
  unsigned cl0 = cache_cleans, in0 = cache_invals;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &k) == 0);
  k.out_sync = o2;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &k) == 0);	/* queued behind */
  CHECK (cache_cleans == cl0 + 2 && dev->stats.cache_cleans == 2);
  sim_finish (V3D_RENDER);				/* the first: the second starts */
  CHECK (syncobj_done (f, o1) && !syncobj_done (f, o2));
  CHECK (cache_invals == in0 && dev->bos[bo].stale && dev->files[f].nstale == 1
	 && dev->stats.cache_deferred >= 1);		/* put off */
  sim_finish (V3D_RENDER);
  CHECK (syncobj_done (f, o2));
  CHECK (cache_invals == in0 + 1 && !dev->bos[bo].stale && dev->files[f].nstale == 0
	 && dev->stats.cache_invals == 1 && dev->stats.cache_ns > 0);
  struct drm_v3d_get_param gp = { .param = DRM_V3D_PARAM_SUPPORTS_TFU };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_GET_PARAM, &gp) == 0 && cache_invals == in0 + 1);
  v3d_close (dev, f);
  teardown ();
}

/* (0.17) the desktop's copies: the framestore mapped, a copy's render
   list (dumped for test/host/cl2d.py), the job (render only), async,
   declined while 3D work is on the GPU, forget, stop */
static void
test_017 (void)
{
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  CHECK (dev->twod.file == -1);
  struct v3d_2d_copy c = { 0, 0, 7680, 100, 100, 4, 0, 0 };
  CHECK (v3d_2d_copy (dev, &c) == -V3D_EINVAL);		/* not started */
  CHECK (v3d_2d_start (dev) == 0 && dev->twod.file >= 0 && dev->twod.cl_cpu);
  CHECK (v3d_2d_copy (dev, &c) == -V3D_EINVAL);		/* no screen */
  /* a 1920x1080 32bpp framestore at a 1 MB-aligned &3E000000 + 64 KB */
  uint64_t fs = 0x3E010000ull;
  CHECK (v3d_2d_screen (dev, fs, 1920 * 1080 * 4) == 0);
  int sbo = dev->files[dev->twod.file].handles[dev->twod.scr_handle];
  CHECK (sbo && dev->bos[sbo].imported && dev->bos[sbo].nocache && !dev->bos[sbo].cpu);
  uint32_t p0 = dev->bos[sbo].first;
  CHECK ((p0 & 255) == 0 && (pt[p0] & 0xFFFFFF) == 0x3E000 && (pt[p0] & (1u << 31)));	/* 1 MB entries */
  CHECK (dev->twod.scr_gpu == p0 * 4096 + 0x10000);
  CHECK (v3d_2d_screen (dev, fs, 1920 * 1080 * 4) == 0
	 && dev->files[dev->twod.file].handles[dev->twod.scr_handle] == sbo);	/* kept */
  /* outside the framestore */
  struct v3d_2d_copy bad = { 1920 * 1079 * 4, 0, 7680, 2, 2, 4, 0, 0 };
  CHECK (v3d_2d_copy (dev, &bad) == -V3D_EINVAL);
  struct v3d_2d_copy wide = { 0, 0, 7680, 1921, 2, 4, 0, 0 };
  CHECK (v3d_2d_copy (dev, &wide) == -V3D_EINVAL);
  /* a 200x100 copy, left running */
  c = (struct v3d_2d_copy) { 10 * 7680 + 40, 300 * 7680 + 800, 7680, 200, 100, 4, 0, 0 };
  CHECK (v3d_2d_copy (dev, &c) == 0 && dev->twod.pending && busy[V3D_RENDER] && !busy[V3D_BIN]);
  CHECK (regs[V3D_BANK_CORE0][V3D_CLE_CT1QBA / 4] == dev->twod.cl_gpu);
  uint32_t len = regs[V3D_BANK_CORE0][V3D_CLE_CT1QEA / 4] - dev->twod.cl_gpu;
  CHECK (len == 52 + 4 * 2 * 32 + 1);			/* 4x2 tiles */
  FILE *o = fopen ("out/cl2d/base", "w");
  if (o)
    {
      fprintf (o, "%u\n", dev->twod.scr_gpu);
      fclose (o);
    }
  o = fopen ("out/cl2d/copy-200x100.bin", "wb");
  if (o)
    {
      fwrite (dev->twod.cl_cpu, 1, len, o);
      fclose (o);
    }
  sim_finish (V3D_RENDER);
  CHECK (v3d_2d_sync (dev) == 0 && !dev->twod.pending);
  /* a scroll down and right, waited for: tiles from the far end */
  c = (struct v3d_2d_copy) { 0, 7680 * 20 + 8 * 4, 7680, 130, 70, 4,
			     V3D_2D_COLS_DESCENDING | V3D_2D_ROWS_DESCENDING, 0 };
  CHECK (v3d_2d_copy (dev, &c) == 0);
  len = regs[V3D_BANK_CORE0][V3D_CLE_CT1QEA / 4] - dev->twod.cl_gpu;
  o = fopen ("out/cl2d/scroll-130x70.bin", "wb");
  if (o)
    {
      fwrite (dev->twod.cl_cpu, 1, len, o);
      fclose (o);
    }
  /* the next copy waits for it first (the list's buffer is reused) */
  sim_finish (V3D_RENDER);
  c = (struct v3d_2d_copy) { 0, 7680 * 200, 7680, 64, 64, 4, 0, 0 };
  CHECK (v3d_2d_copy (dev, &c) == 0 && dev->twod.copies == 3 && dev->twod.scrolls == 1);
  sim_finish (V3D_RENDER);
  CHECK (v3d_2d_sync (dev) == 0);
  /* 16bpp: BGR565 (format 7) */
  c = (struct v3d_2d_copy) { 0, 3840 * 300, 3840, 100, 64, 2, 0, 0 };
  CHECK (v3d_2d_copy (dev, &c) == 0);
  len = regs[V3D_BANK_CORE0][V3D_CLE_CT1QEA / 4] - dev->twod.cl_gpu;
  o = fopen ("out/cl2d/copy16-100x64.bin", "wb");
  if (o)
    {
      fwrite (dev->twod.cl_cpu, 1, len, o);
      fclose (o);
    }
  sim_finish (V3D_RENDER);
  CHECK (v3d_2d_sync (dev) == 0);
  /* async: lists queue behind each other in the buffer's four parts */
  c = (struct v3d_2d_copy) { 0, 7680 * 200, 7680, 64, 64, 4, 0, 0 };
  uint32_t waits = dev->twod.waits;
  CHECK (v3d_2d_copy (dev, &c) == 0 && v3d_2d_copy (dev, &c) == 0 && dev->twod.pending == 2
	 && dev->twod.slot == 2 && dev->twod.waits == waits);
  CHECK (regs[V3D_BANK_CORE0][V3D_CLE_CT1QBA / 4] == dev->twod.cl_gpu
	 && dev->head[V3D_RENDER] && dev->head[V3D_RENDER]->a.cl.start == dev->twod.cl_gpu + (128u * 1024 - 64) / 4 / 64 * 64);
  struct v3d_2d_fill fl = { 7680 * 500 + 40, 7680, 300, 200, 4, 0x00FF8040, 0 };
  CHECK (v3d_2d_fill (dev, &fl) == 0 && dev->twod.pending == 3 && dev->twod.fills == 1);
  CHECK (v3d_2d_copy (dev, &c) == 0 && dev->twod.pending == 4 && dev->twod.slot == 0);
  for (int i = 0; i < 4; i++)
    sim_finish (V3D_RENDER);
  {
    uint32_t at = 2 * ((128u * 1024 - 64) / 4 / 64 * 64);
    len = v3d_2d_fill_rcl (dev->twod.cl_cpu + 100000, 20000, dev->twod.cl_gpu + 128 * 1024 - 64,
			   dev->twod.scr_gpu + fl.dst, 7680, 300, 200, 27, 0x00FF8040);
    CHECK (len && !memcmp (dev->twod.cl_cpu + at, dev->twod.cl_cpu + 100000, len));
    o = fopen ("out/cl2d/fill-300x200.bin", "wb");
    if (o)
      {
	fwrite (dev->twod.cl_cpu + at, 1, len, o);
	fclose (o);
      }
  }
  /* a fifth waits for all four, then starts again at the first part */
  CHECK (v3d_2d_copy (dev, &c) == 0 && dev->twod.waits == waits + 1 && dev->twod.pending == 1
	 && dev->twod.slot == 1 && regs[V3D_BANK_CORE0][V3D_CLE_CT1QBA / 4] == dev->twod.cl_gpu);
  sim_finish (V3D_RENDER);
  CHECK (v3d_2d_sync (dev) == 0);
  /* a list bigger than a part: everything waited for, the whole buffer */
  CHECK (v3d_2d_screen (dev, fs, 5120 * 2048) == 0);	/* 2560x2048 at 16bpp */
  CHECK (v3d_2d_copy (dev, &c) == 0 && dev->twod.pending == 1);
  struct v3d_2d_copy big = { 0, 5120, 5120, 2560, 2047, 2, V3D_2D_ROWS_DESCENDING, 0 };
  waits = dev->twod.waits;
  sim_finish (V3D_RENDER);
  CHECK (v3d_2d_copy (dev, &big) == 0 && dev->twod.waits == waits + 1
	 && dev->twod.pending == V3D_2D_SLOTS && dev->twod.slot == 0
	 && regs[V3D_BANK_CORE0][V3D_CLE_CT1QBA / 4] == dev->twod.cl_gpu
	 && regs[V3D_BANK_CORE0][V3D_CLE_CT1QEA / 4] - dev->twod.cl_gpu == 52 + 40 * 32 * 32 + 1);
  sim_finish (V3D_RENDER);
  CHECK (v3d_2d_copy (dev, &c) == 0 && dev->twod.waits == waits + 2 && dev->twod.slot == 1);
  sim_finish (V3D_RENDER);
  CHECK (v3d_2d_sync (dev) == 0);
  sbo = dev->files[dev->twod.file].handles[dev->twod.scr_handle];
  /* a program's 3D job on the GPU: declined, nothing submitted */
  int f = v3d_open (dev, 1);
  struct drm_v3d_submit_cl k = { .rcl_start = 0x10, .rcl_end = 0x20 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &k) == 0 && busy[V3D_RENDER]);
  uint32_t qba = regs[V3D_BANK_CORE0][V3D_CLE_CT1QBA / 4];
  CHECK (v3d_2d_copy (dev, &c) == -V3D_EBUSY && dev->twod.busy == 1
	 && regs[V3D_BANK_CORE0][V3D_CLE_CT1QBA / 4] == qba);
  sim_finish (V3D_RENDER);
  v3d_service (dev);
  CHECK (v3d_2d_copy (dev, &c) == 0);
  /* the job ended by a reset: an error (the caller turns 2D off) */
  regs[V3D_BANK_CORE0][V3D_CLE_CT1CA / 4] = 0x1234;
  now_cs += 20;
  v3d_service (dev);
  now_cs += 60;
  CHECK (v3d_2d_sync (dev) == -V3D_EIO && dev->twod.failed == 1);
  /* the screen forgotten (a mode change), then stopped */
  v3d_2d_forget_screen (dev);
  CHECK (!dev->twod.scr_handle && !dev->bos[sbo].used);
  CHECK (v3d_2d_copy (dev, &c) == -V3D_EINVAL);
  int tf = dev->twod.file;
  v3d_2d_stop (dev);
  CHECK (dev->twod.file == -1 && !dev->files[tf].used);
  v3d_close (dev, f);
  teardown ();
}

/* (0.17) the copies' render lists carried out as the GPU does them: tile
   by tile, each loaded from the source and stored to the destination,
   clipped to the frame. Checked against memmove (an overlapping copy must
   look as if the source were read first), at both depths, for shifts in
   every direction, small and large. */
static uint8_t fb2d[256 * 1024], want2d[sizeof fb2d];

static int
exec_2d (const uint8_t *cl, uint32_t len, uint32_t base)
{
  uint32_t w = 0, h = 0, col = 0, row = 0, clear = 0;
  int rgba = 0;				/* the buffer holds RGBA8 (cleared), not loaded pixels */
  static uint8_t tile[64 * 64 * 4];
  for (uint32_t i = 0; i < len;)
    {
      uint8_t op = cl[i];
      uint64_t g;
      uint32_t addr, stride, bpp, fmt;
      switch (op)
	{
	case 121:
	  if ((cl[i + 1] & 15) == 0)
	    {
	      w = cl[i + 2] | cl[i + 3] << 8;
	      h = cl[i + 4] | cl[i + 5] << 8;
	    }
	  if ((cl[i + 1] & 15) == 3)
	    memcpy (&clear, cl + i + 2, 4);
	  i += 9;
	  break;
	case 25:
	  for (uint32_t k = 0; k < 64 * 64; k++)
	    memcpy (tile + 4 * k, &clear, 4);
	  rgba = 1;
	  i += 2;
	  break;
	case 122: i += 9; break;
	case 123: i += 5; break;
	case 126: i += 2; break;
	case 124:
	  col = (cl[i + 1] | cl[i + 2] << 8 | cl[i + 3] << 16) & 0xFFF;
	  row = (cl[i + 1] | cl[i + 2] << 8 | cl[i + 3] << 16) >> 12;
	  i += 4;
	  break;
	case 30:
	case 29:
	  memcpy (&g, cl + i + 1, 8);
	  memcpy (&addr, cl + i + 9, 4);
	  if (op == 29 && (g & 0xF) == 8)
	    {
	      i += 13;			/* stores nothing */
	      break;
	    }
	  if (op == 30)
	    rgba = 0;
	  fmt = (g >> 12) & 63;
	  stride = (g >> 28) & 0xFFFFF;
	  bpp = fmt == 27 ? 4 : fmt == 7 ? 2 : 0;
	  if (!bpp || (g & 0xFF) || addr < base)
	    return 0;
	  for (uint32_t y = 0; y < 64 && row * 64 + y < h; y++)
	    for (uint32_t x = 0; x < 64 && col * 64 + x < w; x++)
	      {
		uint32_t off = addr - base + (row * 64 + y) * stride + (col * 64 + x) * bpp;
		if (off + bpp > sizeof fb2d)
		  return 0;
		const uint8_t *tp = tile + (y * 64 + x) * 4;
		if (op == 30)
		  memcpy (tile + (y * 64 + x) * 4, fb2d + off, bpp);
		else if (rgba && bpp == 2)	/* RGBA8 to BGR565, rounded */
		  {
		    uint16_t v = (uint16_t) (((tp[0] * 31 + 127) / 255) << 11
					     | ((tp[1] * 63 + 127) / 255) << 5
					     | (tp[2] * 31 + 127) / 255);
		    memcpy (fb2d + off, &v, 2);
		  }
		else
		  memcpy (fb2d + off, tp, bpp);
	      }
	  i += 13;
	  break;
	case 26: case 27: case 1: i += 1; break;	/* (1: NOP, padding) */
	case 13: return i + 1 == len;
	default: return 0;
	}
    }
  return 0;
}

static void
test_017_exec (void)
{
  static uint8_t cl[128 * 1024];
  uint32_t seed = 1, bad = 0, runs = 0;
  for (int bpp = 2; bpp <= 4; bpp += 2)
    for (int t = 0; t < 400; t++)
      {
	seed = seed * 1103515245u + 12345u;
	uint32_t stride = 400 * (uint32_t) bpp, rows = sizeof fb2d / stride;
	uint32_t w = 1 + (seed >> 8) % 300, h = 1 + (seed >> 3) % 150;
	seed = seed * 1103515245u + 12345u;
	int near = t & 1;		/* half overlap: shifts under a tile */
	uint32_t sx = (seed >> 4) % (400 - w + 1), sy = (seed >> 12) % (rows - h + 1);
	seed = seed * 1103515245u + 12345u;
	int32_t ddx = near ? (int32_t) ((seed >> 5) % 81) - 40 : (int32_t) ((seed >> 5) % 400) - (int32_t) sx;
	int32_t ddy = near ? (int32_t) ((seed >> 15) % 81) - 40 : (int32_t) ((seed >> 15) % rows) - (int32_t) sy;
	int32_t dx = (int32_t) sx + ddx, dy = (int32_t) sy + ddy;
	if (dx < 0) dx = 0;
	if (dy < 0) dy = 0;
	if ((uint32_t) dx + w > 400) dx = (int32_t) (400 - w);
	if ((uint32_t) dy + h > rows) dy = (int32_t) (rows - h);
	for (uint32_t i = 0; i < sizeof fb2d; i++)
	  fb2d[i] = (uint8_t) (i * 7 + i / 255);
	memcpy (want2d, fb2d, sizeof fb2d);
	static uint8_t tmp[sizeof fb2d];
	for (uint32_t y = 0; y < h; y++)
	  memcpy (tmp + y * w * bpp, want2d + (sy + y) * stride + sx * bpp, w * bpp);
	for (uint32_t y = 0; y < h; y++)
	  memcpy (want2d + (dy + y) * stride + dx * bpp, tmp + y * w * bpp, w * bpp);
	int overlap = sx < (uint32_t) dx + w && (uint32_t) dx < sx + w && sy < (uint32_t) dy + h && (uint32_t) dy < sy + h;
	uint32_t order = overlap ? (((uint32_t) dx > sx ? V3D_2D_COLS_DESCENDING : 0)
				    | ((uint32_t) dy > sy ? V3D_2D_ROWS_DESCENDING : 0)) : 0;
	uint32_t base = 0x00400000;
	uint32_t len = v3d_2d_copy_rcl (cl, sizeof cl, 0, 0x1000, base + sy * stride + sx * bpp,
					base + (uint32_t) dy * stride + (uint32_t) dx * bpp, stride, w, h,
					bpp == 4 ? 27 : 7, order);
	runs++;
	if (!len || !exec_2d (cl, len, base) || memcmp (fb2d, want2d, sizeof fb2d))
	  {
	    if (bad++ < 5)
	      printf ("  2D copy %ux%u (%u,%u)->(%d,%d) %dbpp order %u wrong\n", w, h, sx, sy, dx, dy, bpp * 8, order);
	  }
      }
  CHECK (bad == 0);
  printf ("  2D copies carried out: %u, %u wrong\n", runs, bad);
  /* the order matters: scrolling down by 1 with the rows ascending is wrong */
  for (uint32_t i = 0; i < sizeof fb2d; i++)
    fb2d[i] = (uint8_t) i;
  uint32_t len = v3d_2d_copy_rcl (cl, sizeof cl, 0, 0x1000, 0x400000, 0x400000 + 1600, 1600,
				  100, 100, 27, 0);
  memcpy (want2d, fb2d, sizeof fb2d);
  memmove (want2d + 1600, want2d, 1600 * 100);
  CHECK (exec_2d (cl, len, 0x400000) && memcmp (fb2d, want2d, sizeof fb2d) != 0);
  /* and too small a buffer gives 0 */
  CHECK (v3d_2d_copy_rcl (cl, 100, 0, 0x1000, 0, 0, 1600, 400, 400, 27, 0) == 0);
}

/* (0.17) solid fills: the list carried out against a CPU fill, at both
   depths; every 16bpp colour survives the widening to RGBA8 and back */
static void
test_017_fill (void)
{
  static uint8_t cl[128 * 1024];
  uint32_t seed = 7, bad = 0, runs = 0;
  for (int bpp = 2; bpp <= 4; bpp += 2)
    for (int t = 0; t < 300; t++)
      {
	seed = seed * 1103515245u + 12345u;
	uint32_t stride = 400 * (uint32_t) bpp, rows = sizeof fb2d / stride;
	uint32_t w = 1 + (seed >> 8) % 400, h = 1 + (seed >> 3) % rows;
	seed = seed * 1103515245u + 12345u;
	uint32_t x = (seed >> 4) % (400 - w + 1), y = (seed >> 12) % (rows - h + 1);
	seed = seed * 1103515245u + 12345u;
	uint32_t pixel = bpp == 4 ? seed : (seed >> 9) & 0xFFFF;
	for (uint32_t i = 0; i < sizeof fb2d; i++)
	  fb2d[i] = (uint8_t) (i * 13 + 5);
	memcpy (want2d, fb2d, sizeof fb2d);
	for (uint32_t yy = 0; yy < h; yy++)
	  for (uint32_t xx = 0; xx < w; xx++)
	    memcpy (want2d + (y + yy) * stride + (x + xx) * bpp, &pixel, bpp);
	uint32_t base = 0x00400000;
	uint32_t len = v3d_2d_fill_rcl (cl, sizeof cl, 0x1000, base + y * stride + x * bpp,
					stride, w, h, bpp == 4 ? 27 : 7, v3d_2d_rgba (pixel, bpp));
	runs++;
	if (!len || !exec_2d (cl, len, base) || memcmp (fb2d, want2d, sizeof fb2d))
	  if (bad++ < 5)
	    printf ("  2D fill %ux%u at (%u,%u) %dbpp &%X wrong\n", w, h, x, y, bpp * 8, pixel);
      }
  CHECK (bad == 0);
  printf ("  2D fills carried out: %u, %u wrong\n", runs, bad);
  int exact = 1;
  for (uint32_t v = 0; v < 65536; v++)
    {
      uint32_t c = v3d_2d_rgba (v, 2);
      uint32_t r = (c & 255) * 31 + 127, g = ((c >> 8) & 255) * 63 + 127, b = ((c >> 16) & 255) * 31 + 127;
      if (((r / 255) << 11 | (g / 255) << 5 | b / 255) != v || c >> 24 != 255)
	exact = 0;
    }
  CHECK (exact);
  CHECK (v3d_2d_rgba (0x12345678, 4) == 0x12345678);
  /* a fill's list: one clearing tile, then four packets a tile */
  uint32_t len = v3d_2d_fill_rcl (cl, sizeof cl, 0x1000, 0x400000, 7680, 200, 100, 27, 0xFF00FF);
  CHECK (len == 52 + 24 + 2 * 4 * 20 + 1);
  /* (0.18) built from an odd address, byte by byte: the same list */
  static uint8_t odd[4096 + 1];
  CHECK (v3d_2d_fill_rcl (odd + 1, 4096, 0x1000, 0x400000, 7680, 200, 100, 27, 0xFF00FF) == len
	 && !memcmp (odd + 1, cl, len));
  uint32_t lc = v3d_2d_copy_rcl (cl, sizeof cl, 0, 0x1000, 0x400000, 0x500000, 7680, 300, 200, 27, 3);
  CHECK (lc == 52 + 5 * 4 * 32 + 1 && v3d_2d_copy_rcl (odd + 1, 4096, 0, 0x1000, 0x400000, 0x500000,
							7680, 300, 200, 27, 3) == lc
	 && !memcmp (odd + 1, cl, lc));
  CHECK (v3d_2d_copy_rcl (cl, lc - 1, 0, 0x1000, 0x400000, 0x500000, 7680, 300, 200, 27, 3) == 0
	 && v3d_2d_fill_rcl (cl, len - 1, 0x1000, 0x400000, 7680, 200, 100, 27, 0) == 0);
}

static void
test_v71 (void)
{
  setup (71);
  regs[V3D_BANK_SMS][V3D_SMS_TEE_CS / 4] = 0;	/* SMS idle */
  CHECK (v3d_hw_probe (dev) == 0 && dev->ver == 71);
  CHECK (v3d_init (dev) == 0);
  int f = v3d_open (dev, 1);
  uint32_t b = bo_new (f, 4096, 0), out = syncobj (f, 0);
  struct drm_v3d_submit_tfu t = { .icfg = 1, .bo_handles = { b }, .out_sync = out,
				  .v71 = { .ioc = 0x55 } };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_TFU, &t) == 0);
  CHECK (regs[V3D_BANK_HUB][V3D_V7_TFU_IOC / 4] == 0x55);
  CHECK (regs[V3D_BANK_HUB][V3D_TFU_ICFG (71) / 4] == (1 | V3D_TFU_ICFG_IOC));
  sim_finish (V3D_TFU);
  struct drm_v3d_submit_csd c = { .cfg = { 1, 2, 3, 4, 5, 6, 7 } };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CSD, &c) == 0);
  CHECK (regs[V3D_BANK_CORE0][V3D_CSD_QUEUED_CFG0 (71) / 4] == 1);
  sim_finish (V3D_CSD);
  CHECK (syncobj_done (f, out));
  v3d_close (dev, f);
  teardown ();

  /* the wrong machine: an unpowered V3D reads 0xdeadbeef */
  setup (42);
  regs[V3D_BANK_HUB][V3D_HUB_IDENT1 / 4] = 0xdeadbeef;
  CHECK (v3d_hw_probe (dev) == -V3D_EIO);
  free (area);
  free (dev);
}

static void
test_many (void)
{
  /* more jobs than the job table holds, and many BOs: slots are reused */
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  int f = v3d_open (dev, 1);
  auto_finish = 1;
  uint32_t b = bo_new (f, 4096, 0);
  for (int i = 0; i < 3 * V3D_MAX_JOBS; i++)
    {
      struct drm_v3d_submit_cl s = { .bcl_start = 1, .bcl_end = 2, .rcl_start = 3, .rcl_end = 4,
				     .bo_handles = (uintptr_t) &b, .bo_handle_count = 1 };
      CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
      if (i % 7 == 0)
	moment ();
    }
  struct drm_v3d_wait_bo w = { .handle = b, .timeout_ns = ~0ull };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_WAIT_BO, &w) == 0);
  CHECK (dev->stats.jobs[V3D_RENDER] == 3 * V3D_MAX_JOBS);
  uint32_t hs[200];
  for (int i = 0; i < 200; i++)
    hs[i] = bo_new (f, 4096 * (1 + i % 5), 0);
  for (int i = 0; i < 200; i += 2)
    {
      struct drm_gem_close gc = { .handle = hs[i] };
      CHECK (ioctl_ (f, DRM_IOCTL_GEM_CLOSE, &gc) == 0);
    }
  for (int i = 0; i < 100; i++)
    bo_new (f, 4096 * (1 + i % 3), 0);
  auto_finish = 0;
  v3d_close (dev, f);
  teardown ();
}

/* (0.25) the page pool: freed pages stay claimed, in place, for the next
   BO of their kind; given back past pool_max, when the last program
   closes, and when a claim fails */
static int
gem_close (int f, uint32_t h)
{
  struct drm_gem_close gc = { .handle = h };
  return ioctl_ (f, DRM_IOCTL_GEM_CLOSE, &gc);
}

static int
pages_claimed (void)
{
  int n = 0;
  for (uint32_t p = 0; p < area_pages; p++)
    n += claimed[p];
  return n;
}

static void
test_025_pool (void)
{
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  CHECK (dev->pool_max == V3D_POOL_DEFAULT && dev->pool_pages == 0);
  int f = v3d_open (dev, 5);
  int base = pages_claimed ();
  uint32_t off, off2, h = bo_new (f, 5 * 4096, &off);
  memset (area + off, 0x55, 5 * 4096);
  int c0 = claims;
  CHECK (gem_close (f, h) == 0);
  CHECK (dev->pool_pages == 5 && pages_claimed () == base + 5);	/* kept */
  h = bo_new (f, 5 * 4096 - 100, &off2);
  CHECK (off2 == off && claims == c0);				/* no claim */
  CHECK (dev->stats.bo_from_pool == 1 && dev->stats.pages_reused == 5);
  CHECK (area[off] == 0 && area[off + 5 * 4096 - 1] == 0);	/* zeroed again */
  CHECK (dev->pool_pages == 0 && dev->pages_used >= 5);
  /* a smaller one in the pool's pages */
  CHECK (gem_close (f, h) == 0);
  h = bo_new (f, 2 * 4096, &off2);
  CHECK (claims == c0 && off2 == off && dev->pool_pages == 3);
  /* cached: the pooled pages aren't its kind */
  uint32_t claimed0 = dev->stats.pages_claimed;
  struct drm_v3d_create_bo cc = { .size = 3 * 4096, .flags = DRM_RISCOS_BO_CPU_CACHED };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_CREATE_BO, &cc) == 0);
  CHECK (dev->stats.pages_claimed == claimed0 + 3 && last_cached == 1);
  CHECK (dev->bos[dev->files[f].handles[cc.handle]].cached == 1);
  CHECK (gem_close (f, cc.handle) == 0);
  int p_before = (int) dev->pool_pages;
  struct drm_v3d_create_bo cc2 = { .size = 3 * 4096, .flags = DRM_RISCOS_BO_CPU_CACHED };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_CREATE_BO, &cc2) == 0);
  CHECK (cc2.offset == cc.offset && (int) dev->pool_pages == p_before - 3);
  CHECK (gem_close (f, cc2.handle) == 0);
  CHECK (gem_close (f, h) == 0);
  /* the pool's limit */
  dev->pool_max = 8;
  v3d_pool_trim (dev, dev->pool_max);
  CHECK (dev->pool_pages <= 8);
  uint32_t a = bo_new (f, 6 * 4096, 0), b = bo_new (f, 6 * 4096, 0);
  CHECK (gem_close (f, a) == 0 && gem_close (f, b) == 0);
  CHECK (dev->pool_pages <= 8);
  CHECK (pages_claimed () == base + (int) dev->pool_pages);
  /* a claim that fails: the pool goes back and it's tried again */
  dev->pool_max = V3D_POOL_DEFAULT;
  uint32_t big = bo_new (f, 40 * 4096, 0);
  CHECK (gem_close (f, big) == 0 && dev->pool_pages >= 40);
  claim_fails = 1;
  uint32_t big2 = bo_new (f, 300 * 4096, 0);	/* more than the pool */
  CHECK (big2 && claim_fails == 0);
  CHECK (pages_claimed () == base + 300 + (int) dev->pool_pages);
  claim_fails = 2;
  struct drm_v3d_create_bo nope = { .size = 64 * 4096 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_CREATE_BO, &nope) == -V3D_ENOMEM);
  CHECK (dev->pool_pages == 0 && pages_claimed () == base + 300);
  claim_fails = 0;
  /* (0.48) the last program gone, its pages are kept for the next
     (up to pool_max); *V3DRender pool 0 gives them back */
  CHECK (gem_close (f, big2) == 0 && dev->pool_pages == 300);
  int f2 = v3d_open (dev, 6);
  dev->twod.file = f2;
  v3d_close (dev, f);				/* the last program */
  CHECK (dev->pool_pages == 300 && pages_claimed () == base + 300);
  dev->pool_max = 0;
  v3d_pool_trim (dev, 0);
  CHECK (dev->pool_pages == 0 && pages_claimed () == base);
  uint32_t t = bo_new (f2, 4096, 0);
  CHECK (gem_close (f2, t) == 0 && dev->pool_pages == 0);
  dev->pool_max = V3D_POOL_DEFAULT;
  dev->twod.file = -1;
  v3d_close (dev, f2);
  CHECK (dev->stats.bo_creates >= 10 && dev->stats.create_ns >= dev->stats.zero_ns);
  printf ("  pool: %u of %u BOs from the pool, %u pages reused, %u claimed\n",
	  dev->stats.bo_from_pool, dev->stats.bo_creates, dev->stats.pages_reused,
	  dev->stats.pages_claimed);
  teardown ();
}

/* (0.26) inside a GraphicsV call (no_page_ops) nothing claims or gives
   back RISC OS memory; it is done at the next v3d_service outside */
static void
test_026_no_page_ops (void)
{
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  int f = v3d_open (dev, 5);
  uint32_t a = bo_new (f, 4 * 4096, 0), b = bo_new (f, 6 * 4096, 0);
  CHECK (gem_close (f, a) == 0 && dev->pool_pages == 4);
  int base = pages_claimed ();
  dev->pool_max = 4;
  dev->keep_cap = 1;			/* (0.51: else its peak is kept for it) */
  /* a close past the limit: kept, for later */
  dev->no_page_ops = 1;
  int c0 = claims, r0 = releases;
  CHECK (gem_close (f, b) == 0);
  CHECK (releases == r0 && dev->pool_pages == 10 && dev->page_work_due);
  CHECK (pages_claimed () == base);
  /* a BO that would need claims: refused, nothing claimed or given back */
  struct drm_v3d_create_bo big = { .size = 20 * 4096 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_CREATE_BO, &big) == -V3D_ENOMEM);
  CHECK (claims == c0 && releases == r0 && dev->pool_pages == 10);
  /* one the kept pages hold: fine */
  uint32_t off;
  uint32_t k = bo_new (f, 3 * 4096, &off);
  CHECK (k && claims == c0 && releases == r0 && dev->pool_pages == 7);
  /* an import goes clear of the kept pages */
  static uint8_t mem[2 * 4096] __attribute__ ((aligned (4096)));
  struct drm_riscos_import_memory im = { .address = (uintptr_t) mem, .size = 2 * 4096 };
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_IMPORT_MEMORY, &im) == 0);
  for (uint32_t p = im.offset >> 12; p < (im.offset >> 12) + 2; p++)
    CHECK (!((dev->page_backed[p >> 5] >> (p & 31)) & 1));
  CHECK (releases == r0 && dev->pool_pages == 7);
  /* the binner's memory isn't topped up in here */
  int ob = dev->overflow_pool[--dev->noverflow_pool];
  uint32_t n0 = dev->noverflow_pool;
  dev->page_work_due = 0;
  v3d_service (dev);
  CHECK (dev->noverflow_pool == n0 && claims == c0 && dev->page_work_due);
  /* trimming asked for in here: later too */
  v3d_pool_trim (dev, 0);
  CHECK (releases == r0 && dev->pool_pages == 7);
  /* outside: the work is done */
  dev->no_page_ops = 0;
  v3d_service (dev);
  CHECK (!dev->page_work_due && dev->pool_pages <= dev->pool_max);
  CHECK (dev->noverflow_pool > n0 && claims > c0);
  v3d_bo_put (dev, ob);			/* the one taken out above */
  CHECK (gem_close (f, k) == 0 && gem_close (f, im.handle) == 0);
  dev->pool_max = V3D_POOL_DEFAULT;
  /* the last program closing inside, with nothing to be kept (0.48:
     pool 0; kept pages stay between programs otherwise): its pages
     stay until outside */
  uint32_t c = bo_new (f, 5 * 4096, 0);
  CHECK (gem_close (f, c) == 0 && dev->pool_pages >= 5);
  dev->no_page_ops = 1;
  r0 = releases;
  dev->pool_max = 0;
  v3d_close (dev, f);
  CHECK (releases == r0 && dev->pool_pages >= 5 && dev->page_work_due);
  dev->no_page_ops = 0;
  v3d_service (dev);
  CHECK (dev->pool_pages == 0 && !dev->page_work_due && releases > r0);
  dev->pool_max = V3D_POOL_DEFAULT;
  /* GFXH-1897: the clean waits for a pending L2T flush first */
  l2t_pending = 5;
  int lg = logs;
  v3d_clean_caches (dev);
  CHECK (l2t_clobbers == 0 && l2t_pending == 0 && logs == lg);
  teardown ();
}

/* (0.30) BO and handle tables grow past their first 1024; refused
   CREATE_BOs are counted by reason */
/* (0.48) pages claimed ahead while no program calls, kept between
   programs */
static void
test_048_reserve (void)
{
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  CHECK (dev->pool_reserve == V3D_RESERVE_DEFAULT);
  now_cs = 1000;
  CHECK (!v3d_pool_ahead_due (dev));		/* no program has used the GPU */
  v3d_pool_ahead (dev);
  CHECK (dev->pool_pages == 0 && dev->stats.pages_ahead == 0);
  int f = v3d_open (dev, 5);
  struct drm_v3d_get_param gp = { .param = DRM_V3D_PARAM_SUPPORTS_TFU };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_GET_PARAM, &gp) == 0);
  CHECK (dev->program_seen && dev->last_call_cs == 1000 && !v3d_pool_ahead_due (dev));
  now_cs += V3D_AHEAD_IDLE_CS - 1;
  CHECK (!v3d_pool_ahead_due (dev));		/* not quiet for long enough */
  now_cs++;
  CHECK (v3d_pool_ahead_due (dev));
  int base = pages_claimed (), c0 = claims;
  uint32_t used0 = dev->pages_used;
  v3d_pool_ahead (dev);				/* a chunk */
  CHECK (dev->pool_pages == V3D_AHEAD_CHUNK && dev->stats.pages_ahead == V3D_AHEAD_CHUNK);
  CHECK (pages_claimed () == base + (int) V3D_AHEAD_CHUNK && dev->pages_used == used0);	/* pooled, not used */
  dev->no_page_ops = 1;				/* not inside GraphicsV */
  CHECK (!v3d_pool_ahead_due (dev));
  dev->no_page_ops = 0;
  unsigned chunks = 1;
  while (v3d_pool_ahead_due (dev) && chunks < 1000)
    v3d_pool_ahead (dev), chunks++;
  CHECK (dev->pool_pages == V3D_RESERVE_DEFAULT && chunks == V3D_RESERVE_DEFAULT / V3D_AHEAD_CHUNK);
  CHECK (!v3d_pool_ahead_due (dev));		/* full */
  /* a buffer now takes them: nothing claimed */
  c0 = claims;
  uint32_t claimed0 = dev->stats.pages_claimed;
  uint32_t h = bo_new (f, 61 * 4096, 0);	/* Strada's average */
  CHECK (h && claims == c0 && dev->stats.pages_claimed == claimed0);
  CHECK (dev->pool_pages == V3D_RESERVE_DEFAULT - 61);
  /* topped up again, at the next quiet moment */
  CHECK (!v3d_pool_ahead_due (dev));		/* (just called) */
  now_cs += V3D_AHEAD_IDLE_CS;
  CHECK (v3d_pool_ahead_due (dev));
  v3d_pool_ahead (dev);
  CHECK (dev->pool_pages == V3D_RESERVE_DEFAULT);	/* just the 61 */
  /* a failed claim: not again for a second */
  CHECK (gem_close (f, h) == 0);
  dev->pool_reserve = V3D_RESERVE_DEFAULT + 128;
  now_cs += V3D_AHEAD_IDLE_CS;
  claim_fails = 1;
  v3d_pool_ahead (dev);
  CHECK (dev->pool_pages == V3D_RESERVE_DEFAULT + 61 && !v3d_pool_ahead_due (dev));
  now_cs += 99;
  CHECK (!v3d_pool_ahead_due (dev));
  now_cs += 1;
  CHECK (v3d_pool_ahead_due (dev));
  claim_fails = 0;
  /* the last program closing: kept for the next, up to pool_max */
  v3d_close (dev, f);
  CHECK (dev->pool_pages == V3D_RESERVE_DEFAULT + 61);
  int f3 = v3d_open (dev, 7);
  c0 = claims;
  h = bo_new (f3, 1024 * 4096, 0);		/* the next program's first buffer */
  CHECK (h && claims == c0);
  CHECK (gem_close (f3, h) == 0);
  /* none ahead when asked for none; never more than the pool */
  dev->pool_reserve = V3D_RESERVE_NONE;
  dev->pool_max = 3000;			/* (the test's area is 16 MB) */
  v3d_pool_trim (dev, 0);
  now_cs += 1000;
  CHECK (!v3d_pool_ahead_due (dev));
  dev->pool_reserve = 1u << 20;
  CHECK (v3d_pool_ahead_due (dev));
  while (v3d_pool_ahead_due (dev))
    v3d_pool_ahead (dev);
  CHECK (dev->pool_pages == dev->pool_max);
  v3d_close (dev, f3);
  printf ("  reserve: %u pages claimed ahead in %u chunks\n", dev->stats.pages_ahead, chunks);
  teardown ();				/* and every page given back */
}

/* (0.49) DRM_IOCTL_RISCOS_RESERVE: a program says what it will make */
static void
test_049_reserve_ioctl (void)
{
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  now_cs = 5000;
  int f = v3d_open (dev, 5);
  uint32_t own = 512;				/* (the test's area is 16 MB) */
  dev->pool_reserve = own;
  CHECK (v3d_ahead_target (dev) == own && v3d_pool_keep (dev) == V3D_POOL_DEFAULT);
  struct drm_riscos_reserve r = { .bytes = 6u << 20 };
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_RESERVE, &r) == 0 && dev->files[f].reserve == 1536);
  CHECK (v3d_ahead_target (dev) == 1536 && dev->pool_pages == 0);	/* to come, while quiet */
  r.flags = DRM_RISCOS_RESERVE_NOW;
  int c0 = claims;
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_RESERVE, &r) == 0);
  CHECK (dev->pool_pages == 1536 && r.ready_kb == 6144 && claims > c0);
  CHECK (!v3d_pool_ahead_due (dev));
  /* its buffers count against it: no more ahead as it makes them */
  c0 = claims;
  uint32_t a = bo_new (f, 1 << 20, 0), b = bo_new (f, 1 << 20, 0);
  CHECK (a && b && claims == c0 && dev->files[f].pages == 512);
  CHECK (v3d_ahead_target (dev) == 1024 && dev->pool_pages == 1024);
  now_cs += 100;
  CHECK (!v3d_pool_ahead_due (dev));
  /* freed: kept (it still expects them) */
  CHECK (gem_close (f, a) == 0 && dev->files[f].pages == 256 && dev->pool_pages == 1280);
  /* a second program's adds to it */
  int g = v3d_open (dev, 6);
  struct drm_riscos_reserve r2 = { .bytes = 2u << 20 };
  CHECK (ioctl_ (g, DRM_IOCTL_RISCOS_RESERVE, &r2) == 0);
  CHECK (v3d_ahead_target (dev) == 1280 + 512);
  /* no more than half the area */
  struct drm_riscos_reserve big = { .bytes = 1ull << 32 };
  CHECK (ioctl_ (g, DRM_IOCTL_RISCOS_RESERVE, &big) == 0 && v3d_ahead_target (dev) == dev->area_pages / 2);
  /* withdrawn; and closing ends it */
  big.bytes = 0;
  CHECK (ioctl_ (g, DRM_IOCTL_RISCOS_RESERVE, &big) == 0 && v3d_ahead_target (dev) == 1280);
  v3d_close (dev, g);
  CHECK (v3d_ahead_target (dev) == 1280);
  /* refused: unknown flags; the desktop's own file */
  struct drm_riscos_reserve bad = { .bytes = 4096, .flags = 4 };	/* (2 is keep-only since 0.51) */
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_RESERVE, &bad) == -V3D_EINVAL);
  int t = v3d_open (dev, 7);
  dev->twod.file = t;
  bad.flags = 0;
  CHECK (ioctl_ (t, DRM_IOCTL_RISCOS_RESERVE, &bad) == -V3D_EINVAL);
  dev->twod.file = -1;
  v3d_close (dev, t);
  /* closing: the reserve ends; its BO held by a job counts for no one */
  v3d_close (dev, f);
  CHECK (v3d_ahead_target (dev) == own && dev->files[f].pages == 0 && dev->files[f].reserve == 0);
  CHECK (dev->pool_pages <= V3D_POOL_DEFAULT);
  teardown ();
}

/* (0.51) freed pages kept for a program up to its own peak; RESERVE's
   keep-only form */
/* (0.52) waits that let UnixLib run other threads (OS_UpCall 6) */
static void
test_052_sleep (void)
{
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  int f = v3d_open (dev, 1);
  uint32_t out = syncobj (f, 0);
  struct drm_v3d_submit_cl s = { .rcl_start = 5, .rcl_end = 6, .out_sync = out };
  struct drm_syncobj_wait sw = { .handles = (uintptr_t) &out, .timeout_nsec = INT64_MAX,
				 .count_handles = 1, .flags = DRM_SYNCOBJ_WAIT_FLAGS_WAIT_ALL };
  /* off (the default): no UpCall, the wait waits */
  sleep_calls = 0;
  sleep_mode = 1;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  auto_finish = 1;
  /* (0.56) the UpCall is made with sleep off too (r3 0): a claim doesn't
     end the request, the wait carries on */
  CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_WAIT, &sw) == 0 && sleep_calls >= 1 && sleep_ends == 0);
  CHECK (dev->sleepers == 0);
  auto_finish = 0;
  sleep_calls = 0;
  dev->stats.sleeps_asked = dev->stats.sleeps_claimed = 0;
  /* on, UnixLib takes it: EINTR, the file stays marked, its word 0 */
  dev->sleep_on = 1;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_WAIT, &sw) == -V3D_EINTR);
  CHECK (sleep_calls == 1 && sleep_ends == 1 && *sleep_word == 0);
  CHECK (dev->sleep_mask[f] != 0 && dev->sleepers == 1);
  CHECK (dev->stats.sleeps_asked == 1 && dev->stats.sleeps_claimed == 1);
  /* the job finishes: the word is set, the file unmarked, a wake asked */
  int w0 = wakes;
  sim_finish (V3D_RENDER);
  CHECK (*sleep_word == 1 && !dev->sleep_mask[f] && dev->sleepers == 0 && wakes == w0 + 1);
  /* asked again: done */
  CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_WAIT, &sw) == 0 && sleep_calls == 1);
  CHECK (dev->sleepers == 0);
  /* (0.53) two threads on one file (Strada's compositor and Skia's
     painter): A parks; A's job sets A's word; B's wait mustn't clear it */
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_WAIT, &sw) == -V3D_EINTR);
  volatile uint32_t *wa = sleep_word;
  sim_finish (V3D_RENDER);
  CHECK (*wa == 1);
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_WAIT, &sw) == -V3D_EINTR);
  CHECK (sleep_word != wa && *wa == 1 && *sleep_word == 0);
  /* and B parked while A parks again: both words marked, both set by a job */
  volatile uint32_t *wb2 = sleep_word;
  CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_WAIT, &sw) == -V3D_EINTR);
  CHECK (sleep_word != wb2 && dev->sleepers == 2);
  sim_finish (V3D_RENDER);
  CHECK (*wb2 == 1 && *sleep_word == 1 && dev->sleepers == 0);
  CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_WAIT, &sw) == 0);
  /* WAIT_BO with a timeout: EINTR, the time counted down */
  uint32_t bo = bo_new (f, 4096, 0);
  struct drm_v3d_submit_cl s2 = { .rcl_start = 5, .rcl_end = 6,
				  .bo_handles = (uintptr_t) &bo, .bo_handle_count = 1 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s2) == 0);
  struct drm_v3d_wait_bo wb = { .handle = bo, .timeout_ns = 1000000000 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_WAIT_BO, &wb) == -V3D_EINTR);
  CHECK (wb.timeout_ns <= 1000000000 && wb.timeout_ns > 900000000);
  /* the deadline passes while asleep: the ticker sets the word */
  now_cs += 200;
  w0 = wakes;
  v3d_sleep_deadlines (dev);
  CHECK (*sleep_word == 1 && !dev->sleep_mask[f] && wakes == w0 + 1);
  /* a timeout of 0 never sleeps */
  int c0 = sleep_calls;
  wb.timeout_ns = 0;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_WAIT_BO, &wb) == -V3D_ETIME && sleep_calls == c0);
  /* a handler that sleeps itself (TaskWindow): back with the job done */
  sleep_mode = 2;
  wb.timeout_ns = 1000000000;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_WAIT_BO, &wb) == 0 && sleep_calls == c0 + 1);
  CHECK (dev->sleepers == 0);
  /* nobody takes it: the usual wait */
  sleep_mode = 0;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  auto_finish = 1;
  CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_WAIT, &sw) == 0 && sleep_calls > c0 + 1);
  auto_finish = 0;
  CHECK (dev->sleepers == 0);
  /* (0.58) a wait made inside another's UpCall (MWC serving a worker's
     SWI there) ends with EINTR at once rather than blocking */
  {
    sleep_mode = 0;
    dev->sleep_on = 0;
    CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
    uint32_t out2 = syncobj (f, 0);
    struct drm_v3d_submit_cl s3 = { .rcl_start = 5, .rcl_end = 6, .out_sync = out2 };
    CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s3) == 0);
    struct drm_syncobj_wait sw2 = sw;
    sw2.handles = (uintptr_t) &out2;
    nested_sw = &sw2;
    nested_file = f;
    nested_mode = 1;
    nested_ret = 1;
    uint32_t n0 = dev->stats.nested_eintr;
    auto_finish = 1;
    CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_WAIT, &sw) == 0);
    auto_finish = 0;
    CHECK (nested_ret == -V3D_EINTR && dev->stats.nested_eintr == n0 + 1);
    CHECK (dev->in_upcall[f] == 0 && dev->sleepers == 0);
    /* and another program's wait there (a TaskWindow's other task) isn't nested */
    CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_WAIT, &sw2) == 0);
    dev->sleep_on = 1;
  }
  /* the sync-file wait: the time left after EINTR */
  sleep_mode = 1;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  struct drm_syncobj_handle sh = { .handle = out,
				   .flags = DRM_SYNCOBJ_HANDLE_TO_FD_FLAGS_EXPORT_SYNC_FILE };
  CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_HANDLE_TO_FD, &sh) == 0 && sh.fd > 0);
  struct drm_riscos_sync_file sf = { .fd = sh.fd, .timeout_ms = 1000 };
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_SYNC_FILE_WAIT, &sf) == -V3D_EINTR);
  CHECK (sf.timeout_ms <= 1000 && sf.timeout_ms > 900);
  /* PRESENT's and other internal waits never sleep */
  struct v3d_fence never = { V3D_RENDER, dev->emitted[V3D_RENDER] };
  c0 = sleep_calls;
  CHECK (v3d_wait_fences (dev, &never, 1, 1, 0, 0) == -V3D_ETIME && sleep_calls == c0);
  /* closing the file: no one sleeps on it */
  CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_WAIT, &sw) == -V3D_EINTR && dev->sleep_mask[f]);
  sim_finish (V3D_RENDER);
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_WAIT, &sw) == -V3D_EINTR && dev->sleep_mask[f]);
  volatile uint32_t *word = sleep_word;
  auto_finish = 1;
  v3d_close (dev, f);
  auto_finish = 0;
  CHECK (*word == 1 && dev->sleepers == 0);
  /* (0.56) the requests counted, with their time waiting */
  CHECK (dev->stats.req_calls[V3D_REQ_SYNCOBJ_WAIT] >= 5 && dev->stats.req_calls[V3D_REQ_SUBMIT_CL] >= 5);
  CHECK (dev->stats.req_wait_ns[V3D_REQ_SYNCOBJ_WAIT] > 0
	 && dev->stats.req_wait_ns[V3D_REQ_SYNCOBJ_WAIT] <= dev->stats.req_ns[V3D_REQ_SYNCOBJ_WAIT]);
  CHECK (dev->stats.req_wait_ns[V3D_REQ_SUBMIT_CL] == 0 && dev->stats.req_calls[V3D_REQ_OTHER] == 0);
  /* (0.57) the GPU's busy time: the union of the engines', no more than
     their sum, and closed when the GPU is idle */
  {
    uint64_t sum = 0;
    for (int q = 0; q < V3D_HW_QUEUES; q++)
      sum += dev->stats.busy_ns[q];
    CHECK (dev->stats.gpu_busy_ns > 0 && dev->stats.gpu_busy_ns <= sum);
  }
  sleep_mode = 0;
  dev->sleep_on = 0;
  teardown ();
}

static void
test_051_peak_keep (void)
{
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  dev->pool_max = 256;				/* 1 MB kept by setting */
  dev->pool_reserve = V3D_RESERVE_NONE;
  dev->keep_cap = 0;				/* a quarter of the area: 1024 */
  int f = v3d_open (dev, 5);
  /* a burst: 8 MB of buffers, freed, made again */
  uint32_t h[8];
  for (int i = 0; i < 8; i++)
    h[i] = bo_new (f, 1 << 20, 0);
  CHECK (dev->files[f].pages == 2048 && dev->files[f].peak == 2048);
  for (int i = 0; i < 8; i++)
    CHECK (gem_close (f, h[i]) == 0);
  /* kept up to its peak, no more than the cap (a quarter of the area) */
  CHECK (dev->files[f].pages == 0 && dev->files[f].peak == 2048);
  CHECK (v3d_pool_keep (dev) == 1024 && dev->pool_pages == 1024);
  dev->keep_cap = 4096;
  CHECK (v3d_pool_keep (dev) == 2048);
  for (int i = 0; i < 8; i++)
    h[i] = bo_new (f, 1 << 20, 0);
  for (int i = 0; i < 8; i++)
    CHECK (gem_close (f, h[i]) == 0);
  CHECK (dev->pool_pages == 2048);		/* all of the second visit's kept */
  int c0 = claims;
  for (int i = 0; i < 8; i++)
    h[i] = bo_new (f, 1 << 20, 0);
  CHECK (claims == c0 && dev->pool_pages == 0);	/* the third visit claims nothing */
  for (int i = 0; i < 8; i++)
    CHECK (gem_close (f, h[i]) == 0);
  /* the desktop's own file doesn't count */
  int t = v3d_open (dev, 6);
  dev->twod.file = t;
  CHECK (v3d_pool_keep (dev) == 2048);
  dev->twod.file = -1;
  v3d_close (dev, t);
  /* keep-only: kept up to the statement, nothing claimed ahead */
  struct drm_riscos_reserve r = { .bytes = 12u << 20,
				  .flags = DRM_RISCOS_RESERVE_KEEP_ONLY | DRM_RISCOS_RESERVE_NOW };
  c0 = claims;
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_RESERVE, &r) == 0 && claims == c0);
  CHECK (dev->files[f].keep_only && v3d_ahead_target (dev) == 0 && v3d_pool_keep (dev) == 3072);
  /* closing: back to the setting */
  v3d_close (dev, f);
  CHECK (v3d_pool_keep (dev) == 256 && dev->pool_pages <= 256);
  teardown ();
}

static void
test_030_tables (void)
{
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  CHECK (dev->nbos == V3D_FIRST_BOS);
  int f = v3d_open (dev, 5);
  CHECK (dev->files[f].nhandles == V3D_FIRST_HANDLES);
  static uint32_t h[1500], off[1500];
  int ok = 1;
  for (int i = 0; i < 1500 && ok; i++)
    {
      h[i] = bo_new (f, 4096, &off[i]);
      ok = h[i] != 0;
      if (ok)
	area[off[i]] = (uint8_t) i;
    }
  CHECK (ok && dev->nbos == 2 * V3D_FIRST_BOS && dev->files[f].nhandles == 2 * V3D_FIRST_HANDLES);
  ok = 1;
  for (int i = 0; i < 1500; i++)		/* every BO still where it was */
    {
      struct drm_v3d_get_bo_offset g = { .handle = h[i] };
      ok &= ioctl_ (f, DRM_IOCTL_V3D_GET_BO_OFFSET, &g) == 0 && g.offset == off[i]
	&& area[off[i]] == (uint8_t) i;
    }
  CHECK (ok);
  CHECK (dev->stats.bo_refused == 0);
  /* too big for the area */
  struct drm_v3d_create_bo big = { .size = (uint32_t) dev->area_pages * 4096 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_CREATE_BO, &big) == -V3D_ENOMEM);
  CHECK (dev->stats.refused_space == 1 && dev->stats.refused_last_bytes == big.size);
  /* RISC OS gives nothing */
  claim_fails = 2;
  struct drm_v3d_create_bo m = { .size = 64 * 4096 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_CREATE_BO, &m) == -V3D_ENOMEM);
  claim_fails = 0;
  CHECK (dev->stats.refused_memory == 1 && dev->stats.bo_refused == 2);
  /* no handle: a file whose table can't grow */
  uint32_t keep = dev->files[f].nhandles;
  for (uint32_t i = 1; i < keep; i++)
    if (!dev->files[f].handles[i])
      dev->files[f].handles[i] = 1;		/* (taken, for this test) */
  dev->files[f].nhandles = V3D_MAX_HANDLES;	/* pretend it's at the limit */
  uint16_t *real = dev->files[f].handles;
  dev->files[f].handles = calloc (V3D_MAX_HANDLES, 2);
  for (uint32_t i = 1; i < V3D_MAX_HANDLES; i++)
    dev->files[f].handles[i] = 1;
  struct drm_v3d_create_bo nh = { .size = 4096 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_CREATE_BO, &nh) == -V3D_ENOSPC);
  CHECK (dev->stats.refused_handles == 1 && dev->stats.bo_refused == 3);
  free (dev->files[f].handles);
  dev->files[f].handles = real;
  dev->files[f].nhandles = keep;
  for (uint32_t i = 1; i < keep; i++)
    {
      int used = 0;
      for (int j = 0; j < 1500; j++)
	used |= h[j] == i;
      if (!used)
	dev->files[f].handles[i] = 0;
    }
  for (int i = 0; i < 1500; i++)
    CHECK (gem_close (f, h[i]) == 0);
  v3d_close (dev, f);
  teardown ();
}

/* (0.31) DRM_IOCTL_RISCOS_PRESENT. The render lists are carried out as
   the GPU would as each job starts (loads and stores with their formats,
   memory layouts, R/B swaps and alpha), into a stand-in screen, and the
   screen compared with one drawn here pixel by pixel from the source. */
static uint8_t pscr[4 * 1024 * 1024], pwant[sizeof pscr];
static uint32_t pscr_gpu, pscr_bytes, pjobs, pbad_list;
static struct v3d_screen psc;
static uint32_t pres[4];
static const char *pdump;		/* the next list, to this file (cl2d.py checks it) */
static int psc_ret;

static int
fake_screen (struct v3d_dev *v3d, struct v3d_screen *s)
{
  (void) v3d;
  *s = psc;
  return psc_ret;
}

static uint8_t *
gpu_ptr (uint32_t a, uint32_t n)
{
  if (a >= pscr_gpu && a - pscr_gpu + (uint64_t) n <= pscr_bytes)
    return pscr + (a - pscr_gpu);
  if ((uint64_t) a + n <= (uint64_t) area_pages * 4096)
    return area + a;
  return 0;
}

static uint32_t
x5 (uint32_t v) { return (v * 527u + 23u) >> 6; }
static uint32_t
x6 (uint32_t v) { return (v * 259u + 33u) >> 6; }

/* a pixel in memory (format fmt) to R, G, B, A and back */
static void
unpack (uint32_t fmt, const uint8_t *m, uint8_t *c)
{
  if (fmt == 27)
    memcpy (c, m, 4);
  else
    {
      uint32_t v = m[0] | m[1] << 8;
      if (fmt == 7)
	c[0] = (uint8_t) x5 (v >> 11), c[1] = (uint8_t) x6 ((v >> 5) & 63), c[2] = (uint8_t) x5 (v & 31), c[3] = 255;
      else
	c[0] = (uint8_t) x5 (v & 31), c[1] = (uint8_t) x5 ((v >> 5) & 31), c[2] = (uint8_t) x5 ((v >> 10) & 31),
	  c[3] = v >> 15 ? 255 : 0;
    }
}

static uint32_t n5 (uint32_t v) { return (v * 31 + 127) / 255; }
static uint32_t n6 (uint32_t v) { return (v * 63 + 127) / 255; }

static void
pack (uint32_t fmt, const uint8_t *c, uint8_t *m)
{
  if (fmt == 27)
    memcpy (m, c, 4);
  else
    {
      uint32_t v = fmt == 7 ? n5 (c[0]) << 11 | n6 (c[1]) << 5 | n5 (c[2])
	: n5 (c[0]) | n5 (c[1]) << 5 | n5 (c[2]) << 10 | (c[3] >= 128) << 15;
      m[0] = (uint8_t) v, m[1] = (uint8_t) (v >> 8);
    }
}

static void
swap_rb (uint8_t *c)
{
  uint8_t t = c[0];
  c[0] = c[2];
  c[2] = t;
}

static void
exec_present (uint32_t start, uint32_t end)
{
  uint8_t *cl = gpu_ptr (start, end - start);
  uint32_t w = 0, h = 0, col = 0, row = 0;
  static uint8_t tile[64 * 64 * 4];
  pjobs++;
  if (!cl)
    {
      pbad_list++;
      return;
    }
  if (pdump)
    {
      FILE *o = fopen (pdump, "wb");
      if (o)
	{
	  fwrite (cl, 1, end - start, o);
	  fclose (o);
	}
      pdump = 0;
    }
  for (uint32_t i = 0; i < end - start;)
    {
      uint8_t op = cl[i];
      uint64_t g;
      uint32_t addr;
      switch (op)
	{
	case 121:
	  if ((cl[i + 1] & 15) == 0)
	    w = cl[i + 2] | cl[i + 3] << 8, h = cl[i + 4] | cl[i + 5] << 8;
	  i += 9;
	  break;
	case 122: i += 9; break;
	case 123: i += 5; break;
	case 126: i += 2; break;
	case 124:
	  col = (cl[i + 1] | cl[i + 2] << 8 | cl[i + 3] << 16) & 0xFFF;
	  row = (cl[i + 1] | cl[i + 2] << 8 | cl[i + 3] << 16) >> 12;
	  i += 4;
	  break;
	case 30:
	case 29:
	  {
	    memcpy (&g, cl + i + 1, 8);
	    memcpy (&addr, cl + i + 9, 4);
	    uint32_t fmt = (g >> 12) & 63, mem = (g >> 4) & 7, field = (g >> 28) & 0xFFFFF;
	    uint32_t bpp = fmt == 27 ? 4 : 2;
	    /* (0.32) as the GPU: no R/B swap of a 3-channel format (BGR565) */
	    int swap = ((g >> 20) & 1) && fmt != 7, alpha1 = op == 30 && ((g >> 18) & 1);
	    if ((g & 0xF) || (fmt != 27 && fmt != 7 && fmt != 45) || (mem != 0 && mem != 4 && mem != 5)
		|| (mem && (op == 29 || bpp != 4)) || (g >> 48))
	      {
		pbad_list++;
		return;
	      }
	    for (uint32_t y = 0; y < 64 && row * 64 + y < h; y++)
	      for (uint32_t x = 0; x < 64 && col * 64 + x < w; x++)
		{
		  uint32_t px = col * 64 + x, py = row * 64 + y;
		  uint32_t off = mem ? uif_pixel_offset (field * 8, px, py, mem == 5)
		    : py * field + px * bpp;
		  uint8_t *m = gpu_ptr (addr + off, bpp), *c = tile + (y * 64 + x) * 4;
		  if (!m)
		    {
		      pbad_list++;
		      return;
		    }
		  if (op == 30)
		    {
		      unpack (fmt, m, c);
		      if (swap)
			swap_rb (c);
		      if (alpha1)
			c[3] = 255;
		    }
		  else
		    {
		      uint8_t t[4];
		      memcpy (t, c, 4);
		      if (swap)
			swap_rb (t);
		      pack (fmt, t, m);
		    }
		}
	    i += 13;
	    break;
	  }
	case 26: case 27: case 1: i += 1; break;
	case 13:
	  if (i + 1 != end - start)
	    pbad_list++;
	  return;
	default:
	  pbad_list++;
	  return;
	}
    }
  pbad_list++;
}

/* the screen as it should be: each rectangle clipped, each pixel taken
   from the source (raster or UIF, its format) and put in the screen's */
static void
want_rects (const struct drm_riscos_present *a, const uint8_t *src,
	    const struct drm_riscos_present_rect *r, uint32_t n)
{
  uint32_t sbpp = a->format == DRM_FORMAT_RGB565 ? 2 : 4;
  int sswap = a->format == DRM_FORMAT_ARGB8888 || a->format == DRM_FORMAT_XRGB8888;
  uint32_t dfmt = psc.kind == V3D_SCREEN_RGBA8 ? 27 : psc.kind == V3D_SCREEN_565 ? 7 : 45;
  uint32_t dbpp = dfmt == 27 ? 4 : 2;
  for (uint32_t k = 0; k < n; k++)
    for (int32_t y = 0; y < r[k].height; y++)
      for (int32_t x = 0; x < r[k].width; x++)
	{
	  int64_t dx = (int64_t) r[k].dst_x + x, dy = (int64_t) r[k].dst_y + y;
	  int64_t sx = (int64_t) r[k].src_x + x, sy = (int64_t) r[k].src_y + y;
	  if (dx < 0 || dy < 0 || dx >= psc.width || dy >= psc.height
	      || sx < 0 || sy < 0 || sx >= a->width || sy >= a->height)
	    continue;
	  uint32_t so = (a->flags & DRM_RISCOS_PRESENT_SRC_UIF)
	    ? uif_pixel_offset (a->uif_height_or_stride, (uint32_t) sx, (uint32_t) sy, 0)
	    : (uint32_t) sy * a->uif_height_or_stride + (uint32_t) sx * sbpp;
	  uint8_t c[4];
	  unpack (sbpp == 4 ? 27 : 7, src + so, c);
	  if (sswap)
	    swap_rb (c);
	  c[3] = 255;
	  if (psc.rb_swap)
	    swap_rb (c);
	  pack (dfmt, c, pwant + psc.off + (uint32_t) dy * psc.stride + (uint32_t) dx * dbpp);
	}
}

static int
scr_same (void)
{
  if (pbad_list)
    printf ("  bad lists: %u\n", pbad_list);
  for (uint32_t i = 0; i < sizeof pscr; i++)
    if (pscr[i] != pwant[i])
      {
	printf ("  screen differs at %u (row %u, byte %u): %02x, want %02x\n", i,
		(i - psc.off) / psc.stride, (i - psc.off) % psc.stride, pscr[i], pwant[i]);
	return 0;
      }
  return !pbad_list;
}

static int
present_ (int f, struct drm_riscos_present *a)
{
  int ret = ioctl_ (f, DRM_IOCTL_RISCOS_PRESENT, a);
  if (auto_finish)
    while (!v3d_idle (dev))
      {
	moment ();
	v3d_service (dev);
      }
  return ret;
}

static void
test_031_present (void)
{
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  CHECK (dev->present.file == -1);
  int f = v3d_open (dev, 1);
  uint32_t soff;
  uint32_t src = bo_new (f, 512 * 1024, &soff);
  uint8_t *sp = area + soff;
  for (uint32_t i = 0; i < 512 * 1024; i++)
    sp[i] = (uint8_t) (i * 13 + (i >> 9) * 7 + (i >> 17));
  struct drm_riscos_present_rect rr[5] = {
    { 100, 50, 150, 100, 10, 20 },		/* inside */
    { 600, 450, 100, 100, 0, 0 },		/* over the screen's corner */
    { -20, -10, 90, 70, 5, 5 },			/* over its top left */
    { 700, 10, 30, 30, 0, 0 },			/* off the screen */
    { 300, 300, 80, 80, 260, 150 },		/* over the source's corner */
  };
  struct drm_riscos_present a = {
    .handle = src, .format = DRM_FORMAT_ABGR8888, .width = 300, .height = 200,
    .uif_height_or_stride = 1216, .rect_count = 5, .rects = (uintptr_t) rr,
  };
  /* not offered (no screen hook): -ENOTTY, EGL falls back */
  CHECK (present_ (f, &a) == -V3D_ENOTTY && dev->present.file == -1);
  dev->present_screen = fake_screen;
  /* a 640x480 32bpp screen, stride 2600, the VDU writing to its second bank */
  psc = (struct v3d_screen) { 0x3E010000ull, sizeof pscr, 2600 * 480, 2600, 640, 480,
			      V3D_SCREEN_RGBA8, 0, 0 };
  psc_ret = 0;
  present_exec = exec_present;
  auto_finish = 1;
  for (uint32_t i = 0; i < sizeof pscr; i++)
    pscr[i] = (uint8_t) (i * 5 + 3);
  memcpy (pwant, pscr, sizeof pscr);
  uint32_t out = syncobj (f, 0);
  a.out_sync = out;
  auto_finish = 0;
  pjobs = 0;
  CHECK (present_ (f, &a) == 0 && dev->present.file >= 0 && pjobs == 1);
  pscr_gpu = dev->present.scr_gpu;		/* known once mapped */
  pscr_bytes = sizeof pscr;
  CHECK (!syncobj_done (f, out));		/* not until the jobs finish */
  CHECK (dev->present.presents == 1 && dev->present.rects == 4 && dev->present.clipped_away == 1);
  /* the first job ran before pscr_gpu was known: do it all again */
  while (busy[V3D_RENDER])
    sim_finish (V3D_RENDER);
  v3d_service (dev);
  CHECK (syncobj_done (f, out));
  memcpy (pscr, pwant, sizeof pscr);
  pjobs = 0;
  pbad_list = 0;
  auto_finish = 1;
  CHECK (present_ (f, &a) == 0 && pjobs == 4);
  want_rects (&a, sp, rr, 5);
  CHECK (scr_same ());
  /* ARGB onto a TRGB screen (two swaps), 16bpp 5:6:5 TBGR and 1:5:5:5 */
  static const struct { uint32_t fourcc, kind, swap, stride; } cases[] = {
    { DRM_FORMAT_ARGB8888, V3D_SCREEN_RGBA8, 1, 2600 },
    { DRM_FORMAT_XBGR8888, V3D_SCREEN_RGBA8, 1, 2560 },
    { DRM_FORMAT_RGB565, V3D_SCREEN_565, 1, 1280 },	/* (0.32) through the staging buffer */
    { DRM_FORMAT_ABGR8888, V3D_SCREEN_565, 1, 1280 },	/* (0.32) MESA's C64K: blue at the top */
    { DRM_FORMAT_RGB565, V3D_SCREEN_565, 0, 1300 },
    { DRM_FORMAT_ABGR8888, V3D_SCREEN_5551, 0, 1280 },
    { DRM_FORMAT_ARGB8888, V3D_SCREEN_5551, 1, 1280 },
  };
  for (unsigned k = 0; k < sizeof cases / sizeof cases[0]; k++)
    {
      psc.kind = cases[k].kind;
      psc.rb_swap = cases[k].swap;
      psc.stride = cases[k].stride;
      psc.off = k * 4096 + (k & 1) * 2;
      a.format = cases[k].fourcc;
      a.uif_height_or_stride = a.format == DRM_FORMAT_RGB565 ? 640 : 1216;
      pbad_list = 0;
      if (k == 6)
	pdump = "out/cl2d/present-5551.bin";
      CHECK (present_ (f, &a) == 0);
      if (k == 6)
	{
	  FILE *o = fopen ("out/cl2d/present", "w");
	  if (o)
	    {
	      fprintf (o, "5551 %u %u %u %u\n", soff + 20 * 1216 + 10 * 4,
		       pscr_gpu + psc.off + 50 * psc.stride + 100 * 2, 150, 100);
	      fclose (o);
	    }
	}
      want_rects (&a, sp, rr, 5);
      CHECK (scr_same ());
    }
  /* (0.32) MESA's case exactly: blue (ABGR 00 00 FF FF) onto 5:6:5 TBGR
     is &F800 (blue at the top), not &001F */
  {
    psc.kind = V3D_SCREEN_565, psc.rb_swap = 1, psc.stride = 1280, psc.off = 0;
    struct drm_riscos_present b = a;
    b.format = DRM_FORMAT_ABGR8888, b.uif_height_or_stride = 1216;
    struct drm_riscos_present_rect br[1] = { { 0, 0, 1, 1, 0, 0 } };
    b.rects = (uintptr_t) br, b.rect_count = 1;
    uint8_t keep[4];
    memcpy (keep, sp, 4);
    sp[0] = 0, sp[1] = 0, sp[2] = 0xFF, sp[3] = 0xFF;
    CHECK (present_ (f, &b) == 0 && (pscr[0] | pscr[1] << 8) == 0xF800);
    memcpy (sp, keep, 4);
    memcpy (pwant, pscr, sizeof pscr);
  }
  /* a UIF source (100x70, padded to 72 rows): (0.37) the first rectangle
     (from 0, 0) straight to the screen, the second (from 33, 21: no
     whole tile in it) its tiles untiled first */
  psc.kind = V3D_SCREEN_RGBA8, psc.rb_swap = 0, psc.stride = 2600, psc.off = 0;
  struct drm_riscos_present u = a;
  u.format = DRM_FORMAT_ABGR8888, u.flags = DRM_RISCOS_PRESENT_SRC_UIF;
  u.width = 100, u.height = 70, u.uif_height_or_stride = 72;
  struct drm_riscos_present_rect ur[2] = { { 30, 40, 100, 70, 0, 0 }, { 400, 300, 50, 30, 33, 21 } };
  u.rects = (uintptr_t) ur, u.rect_count = 2;
  pjobs = 0;
  pbad_list = 0;
  pdump = "out/cl2d/present-uif.bin";
  uint32_t untiled = dev->present.untiled, direct = dev->present.direct, edges = dev->present.edges;
  CHECK (present_ (f, &u) == 0 && pjobs == 3 && dev->present.untiled == untiled
	 && dev->present.direct == direct + 1 && dev->present.edges == edges + 1
	 && dev->present.stage_handle);
  {
    FILE *o = fopen ("out/cl2d/present", "a");
    if (o)
      {
	fprintf (o, "uif %u %u %u %u\n", soff, pscr_gpu + 40 * 2600 + 30 * 4, 100, 70);
	fclose (o);
      }
  }
  want_rects (&u, sp, ur, 2);
  CHECK (scr_same ());
  /* (0.37) a bigger UIF frame (300x200), the rectangles from anywhere in
     it: inner parts straight across, edges above and left through the
     staging buffer, one drawn above the screen's top left (the store's
     base before the screen), on each kind of screen */
  {
    struct drm_riscos_present v = u;
    v.width = 300, v.height = 200, v.uif_height_or_stride = 200;
    struct drm_riscos_present_rect vr[6] = {
      { 10, 20, 280, 170, 7, 9 },		/* inner, top and left edges */
      { 0, 0, 100, 60, 70, 80 },		/* base before the screen */
      { 500, 100, 128, 64, 64, 128 },		/* whole tiles: no edges */
      { 350, 380, 40, 30, 100, 3 },		/* an edge only */
      { 600, 420, 100, 100, 230, 150 },		/* over both corners */
      { -30, 200, 100, 100, 0, 64 },		/* off the screen's left */
    };
    v.rects = (uintptr_t) vr, v.rect_count = 6;
    static const struct { uint32_t fourcc, kind, swap, stride; } vc[] = {
      { DRM_FORMAT_ABGR8888, V3D_SCREEN_RGBA8, 0, 2600 },
      { DRM_FORMAT_ARGB8888, V3D_SCREEN_RGBA8, 0, 2560 },
      { DRM_FORMAT_XBGR8888, V3D_SCREEN_565, 1, 1280 },
      { DRM_FORMAT_ARGB8888, V3D_SCREEN_5551, 1, 1300 },
    };
    for (unsigned k = 0; k < sizeof vc / sizeof vc[0]; k++)
      {
	psc.kind = vc[k].kind, psc.rb_swap = vc[k].swap, psc.stride = vc[k].stride;
	psc.off = k * 2048 + (k & 1) * 2;
	v.format = vc[k].fourcc;
	pbad_list = 0;
	direct = dev->present.direct, edges = dev->present.edges;
	untiled = dev->present.untiled;
	CHECK (present_ (f, &v) == 0);
	CHECK (dev->present.direct == direct + 5 && dev->present.edges == edges + 8
	       && dev->present.untiled == untiled);
	want_rects (&v, sp, vr, 6);
	CHECK (scr_same ());
      }
    psc.kind = V3D_SCREEN_RGBA8, psc.rb_swap = 0, psc.stride = 2600, psc.off = 0;
  }
  u.uif_height_or_stride = 70;			/* not whole blocks */
  CHECK (present_ (f, &u) == -V3D_EINVAL);
  u.uif_height_or_stride = 64;			/* shorter than the image */
  CHECK (present_ (f, &u) == -V3D_EINVAL);
  /* checks without drawing, and refusals */
  struct drm_riscos_present q = { .handle = 0, .rect_count = 0 };
  uint32_t probes = dev->present.probes;
  pjobs = 0;
  CHECK (present_ (f, &q) == 0 && dev->present.probes == probes + 1 && pjobs == 0);
  q = a;
  q.rect_count = 0;
  CHECK (present_ (f, &q) == 0 && pjobs == 0);
  q.handle = 999;
  CHECK (present_ (f, &q) == -V3D_ENOENT);
  q = a;
  q.flags = DRM_RISCOS_PRESENT_VSYNC;
  CHECK (present_ (f, &q) == -V3D_EOPNOTSUPP);
  q.flags = 0x80;
  CHECK (present_ (f, &q) == -V3D_EINVAL);
  q = a;
  q.format = 0x34325258u + 1;
  CHECK (present_ (f, &q) == -V3D_EINVAL);
  q = a;
  q.uif_height_or_stride = 1000;		/* under width x 4 */
  CHECK (present_ (f, &q) == -V3D_EINVAL);
  q.height = 600, q.uif_height_or_stride = 1216;	/* past the BO */
  CHECK (present_ (f, &q) == -V3D_EINVAL);
  q = a;
  q.rect_count = DRM_RISCOS_PRESENT_MAX_RECTS + 1;
  CHECK (present_ (f, &q) == -V3D_EINVAL);
  psc.kind = 9;					/* a screen it doesn't take */
  CHECK (present_ (f, &a) == -V3D_EINVAL);
  psc.kind = V3D_SCREEN_RGBA8;
  psc.cached = 1;
  CHECK (present_ (f, &a) == -V3D_EBUSY);
  psc.cached = 0;
  psc_ret = -V3D_EINVAL;
  CHECK (present_ (f, &a) == -V3D_EINVAL);
  psc_ret = 0;
  CHECK (dev->present.refused >= 11);
  /* everything off the screen: nothing drawn, out_sync signalled at once */
  struct drm_riscos_present_rect off[1] = { { 2000, 0, 10, 10, 0, 0 } };
  q = a;
  q.rects = (uintptr_t) off, q.rect_count = 1;
  uint32_t out2 = syncobj (f, 0);
  q.out_sync = out2;
  pjobs = 0;
  CHECK (present_ (f, &q) == 0 && pjobs == 0 && syncobj_done (f, out2));
  /* the program's frame first: its job on the source, then the present
     after it (implicit, by the source BO), and after in_sync */
  auto_finish = 0;
  struct drm_v3d_submit_cl k = { .rcl_start = 0x10, .rcl_end = 0x20,
				 .bo_handles = (uintptr_t) &src, .bo_handle_count = 1 };
  present_exec = 0;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &k) == 0 && busy[V3D_RENDER]);
  uint32_t in = syncobj (f, 0);
  struct drm_v3d_submit_tfu tfu = { 0 };
  tfu.out_sync = in;
  tfu.ios = 1;
  tfu.iia = 0x1000;
  tfu.ioa = 0x2000;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_TFU, &tfu) == 0);
  q = a;
  q.in_sync = in;
  q.out_sync = out;
  uint32_t emitted = dev->emitted[V3D_RENDER];
  CHECK (present_ (f, &q) == 0 && dev->emitted[V3D_RENDER] == emitted + 4);
  struct v3d_job *j = dev->head[V3D_RENDER];
  CHECK (j && j->dep[V3D_RENDER] == emitted && j->dep[V3D_TFU] != 0 && !syncobj_done (f, out));
  auto_finish = 1;
  while (!syncobj_done (f, out))
    {
      moment ();
      v3d_service (dev);
    }
  /* many presents: the list buffer's parts taken in turn, each waited for */
  present_exec = exec_present;
  uint32_t slot0 = dev->present.slot;
  for (int i = 0; i < 40; i++)
    CHECK (present_ (f, &a) == 0);
  CHECK (dev->present.slot != slot0 || dev->present.jobs > 160);
  /* the list split into bands: only the asked rows, and nothing past the room */
  {
    static uint8_t cl[8192];
    uint32_t len = v3d_present_rcl (cl, sizeof cl, 0x1000, 0x2000, 0, 0x3000, 0, 640, 480, 0, 2, 3);
    CHECK (len == 52 + 10 * 3 * 32 + 1 && cl[52] == 124
	   && (cl[53] | cl[54] << 8 | cl[55] << 16) == 2u << 12);
    CHECK (v3d_present_rcl (cl, 52 + 10 * 3 * 32, 0x1000, 0x2000, 0, 0x3000, 0, 640, 480, 0, 2, 3) == 0);
    CHECK (v3d_present_rcl (cl, sizeof cl, 0x1000, 0x2000, 0, 0x3000, 0, 640, 480, 0, 7, 2) == 0);
    /* (0.37) from column 4: six tiles a row, the first at (4, 2) */
    len = v3d_present_rcl (cl, sizeof cl, 0x1000, 0x2000, 0, 0x3000, 0, 640, 480, 4, 2, 3);
    CHECK (len == 52 + 6 * 3 * 32 + 1 && (cl[53] | cl[54] << 8 | cl[55] << 16) == (4u | 2u << 12));
    CHECK (v3d_present_rcl (cl, sizeof cl, 0x1000, 0x2000, 0, 0x3000, 0, 640, 480, 10, 2, 3) == 0);
  }
  /* a mode change: the new framestore mapped, the old let go */
  int sbo = dev->files[dev->present.file].handles[dev->present.scr_handle];
  psc.fs_pa = 0x3E810000ull;
  CHECK (present_ (f, &a) == 0 && !dev->bos[sbo].used
	 && dev->files[dev->present.file].handles[dev->present.scr_handle] != sbo);
  pres[0] = dev->present.presents, pres[1] = dev->present.rects;
  pres[2] = dev->present.jobs, pres[3] = dev->present.refused;
  /* the last program closed: PRESENT's file goes too */
  present_exec = 0;
  v3d_close (dev, f);
  CHECK (dev->present.file == -1 && !v3d_programs_open (dev));
  for (int i = 0; i < V3D_MAX_FILES; i++)
    CHECK (!dev->files[i].used);
  auto_finish = 0;
  teardown ();
}

/* ---- (0.38) the scaled present: the compute program run by qpusim ---- */

static struct qpusim_stats qst;
static uint32_t csd_bad, csd_jobs;

static void
exec_csd (const uint32_t cfg[7])
{
  char why[160];
  csd_jobs++;
  if (qpusim_csd (cfg, gpu_ptr, &qst, why, sizeof why))
    {
      if (!csd_bad++)
	{
	  printf ("  scaling program: %s\n", why);
	  uint8_t *u = gpu_ptr (cfg[6], 72);
	  if (getenv ("QPUDEBUG") && u)
	    for (int i = 0; i < 18; i++)
	      printf ("    uniform %d: &%08X\n", i, u[4 * i] | u[4 * i + 1] << 8 | u[4 * i + 2] << 16 | (uint32_t) u[4 * i + 3] << 24);
	  if (getenv ("QPUDEBUG"))
	    printf ("    screen at &%08X, cfg %08X %08X %08X %08X %08X %08X %08X\n", pscr_gpu,
		    cfg[0], cfg[1], cfg[2], cfg[3], cfg[4], cfg[5], cfg[6]);
	}
    }
}

static float
as_float (uint32_t u)
{
  float f;
  memcpy (&f, &u, 4);
  return f;
}

/* the source's channels at texel (x, y), 0..1, as the format stores
   them (before any swizzle) */
static void
src_texel (const uint8_t *sp, const struct drm_riscos_present *a, uint32_t x, uint32_t y, double c[3])
{
  int is565 = a->format == DRM_FORMAT_RGB565;
  uint32_t o = qpusim_uif_offset (is565 ? 2 : 4, a->uif_height_or_stride, x, y,
				  (a->flags & DRM_RISCOS_PRESENT_SRC_UIF_XOR) != 0);
  if (is565)
    {
      /* widened to 8 bits by repeating the top bits (the Pi's texture
	 unit, V3DJob 0.38) */
      uint32_t v = sp[o] | sp[o + 1] << 8, r = v >> 11, g = (v >> 5) & 63, b = v & 31;
      c[0] = (r << 3 | r >> 2) / 255.0, c[1] = (g << 2 | g >> 4) / 255.0, c[2] = (b << 3 | b >> 2) / 255.0;
    }
  else
    {
      int bgr = a->format == DRM_FORMAT_ARGB8888 || a->format == DRM_FORMAT_XRGB8888;
      c[0] = sp[o + (bgr ? 2 : 0)] / 255.0, c[1] = sp[o + 1] / 255.0, c[2] = sp[o + (bgr ? 0 : 2)] / 255.0;
    }
}

/* the screen's channels at a pixel: R, G, B and whether the alpha bits
   are set */
static void
scr_channels (const uint8_t *m, int *v, int *alpha)
{
  uint32_t p = psc.kind == V3D_SCREEN_RGBA8 ? (uint32_t) (m[0] | m[1] << 8 | m[2] << 16 | (uint32_t) m[3] << 24)
	       : (uint32_t) (m[0] | m[1] << 8);
  int sw = psc.rb_swap != 0;
  if (psc.kind == V3D_SCREEN_RGBA8)
    {
      v[0] = (int) (p >> (sw ? 16 : 0)) & 255, v[1] = (int) (p >> 8) & 255, v[2] = (int) (p >> (sw ? 0 : 16)) & 255;
      *alpha = (p >> 24) == 255;
    }
  else if (psc.kind == V3D_SCREEN_565)
    {
      v[0] = (int) (p >> (sw ? 0 : 11)) & 31, v[1] = (int) (p >> 5) & 63, v[2] = (int) (p >> (sw ? 11 : 0)) & 31;
      *alpha = 1;
    }
  else
    {
      v[0] = (int) (p >> (sw ? 10 : 0)) & 31, v[1] = (int) (p >> 5) & 31, v[2] = (int) (p >> (sw ? 0 : 10)) & 31;
      *alpha = (p >> 15) & 1;
    }
}

/* a scaled present checked pixel by pixel: inside the rectangles, each
   channel as the source at the pixel's centre gives it (nearest: exactly;
   bilinear: within one step of the screen's channel), the alpha bits
   set; everywhere else, the screen as it was */
static uint32_t
scaled_wrong (const uint8_t *sp, const struct drm_riscos_present *a,
	      const struct drm_riscos_present_rect *r, uint32_t n, const uint8_t *before)
{
  uint32_t dbpp = psc.kind == V3D_SCREEN_RGBA8 ? 4 : 2, wrong = 0;
  static uint8_t covered[640 * 480];
  memset (covered, 0, sizeof covered);
  int lin = (a->flags & DRM_RISCOS_PRESENT_LINEAR) != 0;
  double max[3] = { 255, 255, 255 };
  if (psc.kind == V3D_SCREEN_565)
    max[0] = max[2] = 31, max[1] = 63;
  else if (psc.kind == V3D_SCREEN_5551)
    max[0] = max[1] = max[2] = 31;
  float inv_w = as_float (v3d_recip_f32 (a->scaled_width)), inv_h = as_float (v3d_recip_f32 (a->scaled_height));
  for (uint32_t k = 0; k < n; k++)
    for (int32_t y = 0; y < r[k].height; y++)
      for (int32_t x = 0; x < r[k].width; x++)
	{
	  int64_t dx = (int64_t) r[k].dst_x + x, dy = (int64_t) r[k].dst_y + y;
	  int64_t u = (int64_t) r[k].src_x + x, v = (int64_t) r[k].src_y + y;
	  if (dx < 0 || dy < 0 || dx >= psc.width || dy >= psc.height
	      || u < 0 || v < 0 || u >= a->scaled_width || v >= a->scaled_height)
	    continue;
	  covered[dy * 640 + dx] = 1;
	  /* the centre, as the program works it out (in 32-bit floats) */
	  float s = ((float) u + 0.5f) * inv_w, t = ((float) v + 0.5f) * inv_h;
	  double c[3] = { 0, 0, 0 }, alt[3][3] = { { -9 }, { -9 }, { -9 } }, spread[3] = { 0, 0, 0 };
	  if (!lin)
	    {
	      /* the texel under the centre; where the centre falls on a
		 texel's edge (to within a float's rounding), either side */
	      double fu = (double) s * a->width, fv = (double) t * a->height;
	      int tx = (int) floor (fu), ty = (int) floor (fv), ax = tx, ay = ty;
	      if (fabs (fu - floor (fu + 0.5)) < 1e-4)
		ax = (int) floor (fu + 0.5) - (tx == (int) floor (fu + 0.5));
	      if (fabs (fv - floor (fv + 0.5)) < 1e-4)
		ay = (int) floor (fv + 0.5) - (ty == (int) floor (fv + 0.5));
	      tx = tx < 0 ? 0 : tx >= (int) a->width ? (int) a->width - 1 : tx;
	      ty = ty < 0 ? 0 : ty >= (int) a->height ? (int) a->height - 1 : ty;
	      ax = ax < 0 ? 0 : ax >= (int) a->width ? (int) a->width - 1 : ax;
	      ay = ay < 0 ? 0 : ay >= (int) a->height ? (int) a->height - 1 : ay;
	      src_texel (sp, a, (uint32_t) tx, (uint32_t) ty, c);
	      if (ax != tx)
		src_texel (sp, a, (uint32_t) ax, (uint32_t) ty, alt[0]);
	      if (ay != ty)
		src_texel (sp, a, (uint32_t) tx, (uint32_t) ay, alt[1]);
	      if (ax != tx && ay != ty)
		src_texel (sp, a, (uint32_t) ax, (uint32_t) ay, alt[2]);
	    }
	  else
	    {
	      double fu = (double) s * a->width - 0.5, fv = (double) t * a->height - 0.5;
	      int x0 = (int) floor (fu), y0 = (int) floor (fv);
	      double fx = fu - x0, fy = fv - y0;
	      double lo[3] = { 9, 9, 9 }, hi[3] = { -9, -9, -9 };
	      for (int j = 0; j < 2; j++)
		for (int i = 0; i < 2; i++)
		  {
		    int xx = x0 + i, yy = y0 + j;
		    xx = xx < 0 ? 0 : xx >= (int) a->width ? (int) a->width - 1 : xx;
		    yy = yy < 0 ? 0 : yy >= (int) a->height ? (int) a->height - 1 : yy;
		    double q[3], wt = (i ? fx : 1 - fx) * (j ? fy : 1 - fy);
		    src_texel (sp, a, (uint32_t) xx, (uint32_t) yy, q);
		    for (int ch = 0; ch < 3; ch++)
		      {
			c[ch] += q[ch] * wt;
			lo[ch] = q[ch] < lo[ch] ? q[ch] : lo[ch];
			hi[ch] = q[ch] > hi[ch] ? q[ch] : hi[ch];
		      }
		  }
	      for (int ch = 0; ch < 3; ch++)
		spread[ch] = hi[ch] - lo[ch];
	    }
	  int got[3], alpha;
	  scr_channels (pscr + psc.off + (uint32_t) dy * psc.stride + (uint32_t) dx * dbpp, got, &alpha);
	  /* bilinear: within a step and 1/64 of the four texels' spread
	     (the filter's weights are fixed point: the Pi's were up to 3.3
	     off where the texels differ by nearly all of 255) */
	  int bad = !alpha;
	  for (int ch = 0; ch < 3; ch++)
	    {
	      double want = c[ch] * max[ch], tol = 1.0 + spread[ch] * max[ch] / 64.0;
	      if (lin ? (fabs (got[ch] - want) > tol) : got[ch] != (int) floor (want + 0.5))
		bad = 1;
	    }
	  for (int q = 0; q < 3 && bad && alpha; q++)
	    if (alt[q][0] >= 0)
	      {
		int ok = 1;
		for (int ch = 0; ch < 3; ch++)
		  ok &= got[ch] == (int) floor (alt[q][ch] * max[ch] + 0.5);
		bad = !ok;
	      }
	  if (bad && !wrong++)
	    printf ("  pixel (%d, %d) of rectangle %u: %d %d %d%s, want %.2f %.2f %.2f\n",
		    (int) dx, (int) dy, k, got[0], got[1], got[2], alpha ? "" : " (no alpha)",
		    c[0] * max[0], c[1] * max[1], c[2] * max[2]);
	}
  for (uint32_t y = 0; y < psc.height; y++)
    for (uint32_t x = 0; x < psc.width; x++)
      if (!covered[y * 640 + x])
	{
	  uint32_t o = psc.off + y * psc.stride + x * dbpp;
	  if (memcmp (pscr + o, before + o, dbpp) && !wrong++)
	    printf ("  pixel (%u, %u) outside the rectangles was written\n", x, y);
	}
  return wrong;
}

/* (0.39) the alignment that no longer strands space; the area in
   segments, made as BOs need them and given back when empty */
static uint32_t
fill_percent (int f, const uint32_t *sizes, int nsizes, uint32_t *made)
{
  static uint32_t hs[20000];
  uint32_t n = 0, pages = 0, free0 = dev->area_pages - dev->pages_used;	/* (the binner's pool is in) */
  for (int i = 0; n < 20000; i++)
    {
      struct drm_v3d_create_bo c = { .size = sizes[i % nsizes] * 4096 };
      if (ioctl_ (f, DRM_IOCTL_V3D_CREATE_BO, &c))
	break;
      hs[n++] = c.handle;
      pages += sizes[i % nsizes];
    }
  for (uint32_t i = 0; i < n; i++)
    {
      struct drm_gem_close g = { .handle = hs[i] };
      ioctl_ (f, DRM_IOCTL_GEM_CLOSE, &g);
    }
  *made = n;
  return (uint32_t) ((uint64_t) pages * 100 / free0);
}

/* (0.45) the performance counters: one global selection, 64-bit totals
   from the 32-bit counters' differences (wrapping too), kept across a
   reset, off when nothing is selected */
static void
test_045_pctr (void)
{
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  uint32_t *core = regs[V3D_BANK_CORE0];
  uint32_t ev[33] = { 32, 15, 3, 86, 13 };
  CHECK (v3d_pctr_select (dev, ev, 33, 1) == -V3D_EINVAL);
  uint32_t bad[1] = { 87 };
  CHECK (v3d_pctr_select (dev, bad, 1, 1) == -V3D_EINVAL && dev->pctr.n == 0);
  CHECK (v3d_pctr_select (dev, ev, 5, 0x1234) == 0 && dev->pctr.n == 5 && dev->pctr.owner == 0x1234);
  CHECK (core[V3D_V4_PCTR_0_SRC_X (0) / 4] == (32u | 15u << 8 | 3u << 16 | 86u << 24)
	 && core[V3D_V4_PCTR_0_SRC_X (1) / 4] == 13u && core[V3D_V4_PCTR_0_EN / 4] == 0x1F);
  core[V3D_PCTR_0_PCTRX (0) / 4] = 1000;
  core[V3D_PCTR_0_PCTRX (1) / 4] = 5;
  v3d_pctr_sample (dev);
  CHECK (dev->pctr.total[0] == 1000 && dev->pctr.total[1] == 5);
  core[V3D_PCTR_0_PCTRX (0) / 4] = 0xFFFFFF00u;
  v3d_pctr_sample (dev);
  core[V3D_PCTR_0_PCTRX (0) / 4] = 0x100;	/* wrapped */
  v3d_pctr_sample (dev);
  CHECK (dev->pctr.total[0] == 0xFFFFFF00ull + 0x200);
  /* a reset: sampled first, the counters cleared and set up again */
  core[V3D_PCTR_0_PCTRX (1) / 4] = 50;
  v3d_gpu_reset_now (dev);
  CHECK (dev->pctr.total[1] == 50 && core[V3D_PCTR_0_PCTRX (1) / 4] == 0
	 && core[V3D_V4_PCTR_0_EN / 4] == 0x1F);
  core[V3D_PCTR_0_PCTRX (1) / 4] = 7;
  v3d_service (dev);			/* samples */
  CHECK (dev->pctr.total[1] == 57);
  /* a new selection starts again; 0 stops */
  CHECK (v3d_pctr_select (dev, ev, 1, 0x99) == 0 && dev->pctr.total[0] == 0
	 && core[V3D_V4_PCTR_0_EN / 4] == 1);
  CHECK (v3d_pctr_select (dev, 0, 0, 0) == 0 && core[V3D_V4_PCTR_0_EN / 4] == 0
	 && dev->pctr.n == 0 && dev->pctr.owner == 0);
  uint32_t samples = dev->pctr.samples;
  v3d_service (dev);
  CHECK (dev->pctr.samples == samples);	/* nothing read when none selected */
  teardown ();
}

static void
test_039_area (void)
{
  CHECK (v3d_bo_align (1) == 1 && v3d_bo_align (15) == 1 && v3d_bo_align (16) == 16
	 && v3d_bo_align (17) == 1 && v3d_bo_align (255) == 16 && v3d_bo_align (256) == 256
	 && v3d_bo_align (257) == 16 && v3d_bo_align (272) == 16 && v3d_bo_align (513) == 16
	 && v3d_bo_align (4095) == 256 && v3d_bo_align (4097) == 256 && v3d_bo_align (4352) == 256);
  /* fragmentation, as David Sharp's BOFrag: Mesa's 2^k + 1 page sizes
     until one is refused (0.38: refused about half full) */
  uint32_t keep = area_pages;
  area_pages = 16384;			/* 64 MB */
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  dev->pool_max = 0;
  int f = v3d_open (dev, 5);
  static const uint32_t mesa1[] = { 257 }, mixed[] = { 257, 129, 65, 33, 17, 9, 5, 3, 2, 1, 513 };
  uint32_t made, pc = fill_percent (f, mesa1, 1, &made);
  printf ("  BOFrag: 1 MB + 4 KB buffers fill the area to %u%% (%u)\n", pc, made);
  CHECK (pc >= 93);
  pc = fill_percent (f, mixed, 11, &made);
  printf ("  BOFrag: mixed sizes fill it to %u%% (%u)\n", pc, made);
  CHECK (pc >= 93);
  v3d_close (dev, f);
  teardown ();

  /* segments of 4096 pages (16 MB), up to 4 */
  setup (42);
  dev->seg_shift = 12;
  dev->nsegs = 4;
  dev->seg_base[0] = area;
  dev->seg_pages[0] = 4096;
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  grows = shrinks = 0;
  f = v3d_open (dev, 5);
  uint32_t h[4], off[4];
  for (int i = 0; i < 3; i++)
    h[i] = bo_new (f, 3000 * 4096, &off[i]);
  CHECK (grows == 2 && dev->stats.segs_grown == 2);
  int across = 0, distinct = (off[0] >> 24) != (off[1] >> 24) && (off[1] >> 24) != (off[2] >> 24)
    && (off[0] >> 24) != (off[2] >> 24);
  for (int i = 0; i < 3; i++)
    across |= (off[i] >> 24) != ((off[i] + 3000 * 4096 - 1) >> 24);
  CHECK (distinct && !across);
  for (int i = 0; i < 3; i++)		/* each BO's CPU address is its own */
    {
      uint8_t *p = v3d_bo_cpu (dev, dev->files[f].handles[h[i]]);
      CHECK (p == area + off[i]);
    }
  /* a piece that can't be made: refused, nothing half done */
  grow_fails = 1;
  struct drm_v3d_create_bo c = { .size = 3000 * 4096 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_CREATE_BO, &c) == -V3D_ENOMEM);
  /* a piece RISC OS gives less than asked: its pages, no more */
  grow_pages_less = 1097;		/* 2999 pages */
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_CREATE_BO, &c) == -V3D_ENOMEM);	/* 3000 > 2999 */
  CHECK (dev->seg_base[3] && dev->seg_pages[3] == 2999);
  grow_pages_less = 0;
  struct drm_v3d_create_bo small = { .size = 2000 * 4096 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_CREATE_BO, &small) == 0 && (small.offset >> 24) == 3);
  /* bigger than a piece */
  struct drm_v3d_create_bo big = { .size = 4097 * 4096 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_CREATE_BO, &big) == -V3D_ENOMEM);
  for (int i = 0; i < 3; i++)
    {
      struct drm_gem_close g = { .handle = h[i] };
      ioctl_ (f, DRM_IOCTL_GEM_CLOSE, &g);
    }
  struct drm_gem_close g = { .handle = small.handle };
  ioctl_ (f, DRM_IOCTL_GEM_CLOSE, &g);
  CHECK (shrinks == 0);			/* a program still has it open */
  v3d_close (dev, f);
  /* (0.55) only the first piece is kept (0.43-0.54: the first two) */
  CHECK (shrinks == 3 && !dev->seg_base[1] && !dev->seg_base[2] && !dev->seg_base[3]
	 && dev->seg_base[0] == area);
  /* the kept one used again, later ones made again when needed */
  f = v3d_open (dev, 5);
  uint32_t a = bo_new (f, 3000 * 4096, 0), b = bo_new (f, 3000 * 4096, &off[1]),
    c3 = bo_new (f, 3000 * 4096, &off[2]);
  CHECK (grows == 5 && (off[1] >> 24) == 1 && (off[2] >> 24) == 2);
  (void) c3;
  (void) a; (void) b;
  v3d_close (dev, f);
  teardown ();
  area_pages = keep;
}

/* (0.40) PRESENT's scaling drawn: the render job's list and the bin
   job's (the last started) read as the GPU would for these lists: the
   frame from the render list, the store from its generic tile list, the
   vertices and the fragment shader's lookup from the bin list's shader
   record; each pixel's s and t interpolated at its centre (the strip's
   corners), looked up with the interpreter's texture unit, made 8-bit
   (the tile buffer's RGBA8) and stored in the store's format. */
static unsigned djobs, dbad, gridded;
static const char *dwhy;

static uint32_t
rd32 (const uint8_t *p)
{
  return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t) p[3] << 24;
}

static uint32_t
packet_len (uint8_t op)
{
  switch (op)
    {
    case 4: case 6: case 13: case 18: case 19: case 26: case 27: case 88: case 97: case 99: case 125:
      return 1;
    case 21: case 25: case 56: case 71: case 83: case 119: case 126:
      return 2;
    case 23: return 3;
    case 96: case 124: return 4;
    case 54: case 64: case 87: case 91: case 92: case 123: return 5;
    case 20: case 107: case 108: case 109: case 110: case 111: case 120: case 121: case 122: return 9;
    case 36: return 10;
    case 29: return 13;
    default: return 0;
    }
}

/* (0.47) a draw's pixels: the texture's s0..s1, t0..t1 over w x h (the
   strip's, or a grid's from its corners) */
static void
draw_rect (const uint8_t *u, float s0, float t0, float s1, float t1, uint32_t w, uint32_t h,
	   uint64_t sg, uint32_t dst)
{
  uint32_t fmt = (uint32_t) (sg >> 12) & 63, stride = (uint32_t) (sg >> 28) & 0xFFFFF;
  uint32_t bpp = fmt == 27 ? 4 : 2;
  for (uint32_t y = 0; y < h; y++)
    for (uint32_t x = 0; x < w; x++)
      {
	float s = s0 + (s1 - s0) * ((float) x + 0.5f) / (float) w;
	float t = t0 + (t1 - t0) * ((float) y + 0.5f) / (float) h;
	uint32_t words[2];
	char why[100];
	if (qpusim_lookup (rd32 (u), rd32 (u + 4), s, t, gpu_ptr, words, why, sizeof why))
	  {
	    dbad++, dwhy = "a lookup";
	    return;
	  }
	uint8_t c[4];
	for (int k = 0; k < 4; k++)
	  {
	    float v = qpusim_f16_to_f32 ((uint16_t) (words[k / 2] >> (16 * (k & 1))));
	    v = v < 0 ? 0 : v > 1 ? 1 : v;
	    c[k] = (uint8_t) (v * 255.0f + 0.5f);
	  }
	uint8_t *m = gpu_ptr (dst + y * stride + x * bpp, bpp);
	if (!m)
	  {
	    dbad++, dwhy = "a store outside the buffers";
	    return;
	  }
	pack (fmt, c, m);
      }
}

static void
exec_draw (uint32_t start, uint32_t end)
{
  djobs++;
  uint8_t *cl = gpu_ptr (start, end - start);
  uint32_t w = 0, h = 0, gen = 0, gen_end = 0;
  for (uint32_t i = 0; cl && i < end - start;)
    {
      uint32_t n = packet_len (cl[i]);
      if (!n)
	{
	  dbad++, dwhy = "an unknown packet in the render list";
	  return;
	}
      if (cl[i] == 121 && (cl[i + 1] & 15) == 0)
	w = cl[i + 2] | cl[i + 3] << 8, h = cl[i + 4] | cl[i + 5] << 8;
      if (cl[i] == 20)
	gen = rd32 (cl + i + 1), gen_end = rd32 (cl + i + 5);
      i += n;
    }
  uint8_t *g = gen ? gpu_ptr (gen, gen_end - gen) : 0;
  uint64_t sg = 0;
  uint32_t dst = 0;
  for (uint32_t i = 0; g && i < gen_end - gen;)
    {
      uint32_t n = packet_len (g[i]);
      if (!n)
	{
	  dbad++, dwhy = "an unknown packet in the generic tile list";
	  return;
	}
      if (g[i] == 29)
	sg = rd32 (g + i + 1) | (uint64_t) rd32 (g + i + 5) << 32, dst = rd32 (g + i + 9);
      i += n;
    }
  uint32_t bs = regs[V3D_BANK_CORE0][V3D_CLE_CT0QBA / 4], be = regs[V3D_BANK_CORE0][V3D_CLE_CT0QEA / 4];
  uint8_t *b = gpu_ptr (bs, be - bs);
  uint32_t rec = 0, nattr = 0, prims = 0, count = 0;
  for (uint32_t i = 0; b && i < be - bs;)
    {
      uint32_t n = packet_len (b[i]);
      if (!n)
	{
	  dbad++, dwhy = "an unknown packet in the bin list";
	  return;
	}
      if (b[i] == 64)
	rec = rd32 (b + i + 1) & ~31u, nattr = b[i + 1] & 31;
      if (b[i] == 36)
	prims = b[i + 1], count = rd32 (b + i + 2);
      i += n;
    }
  uint8_t *r = rec ? gpu_ptr (rec, 36 + 32) : 0;
  int grid = prims == 4;		/* (0.47) DRAW_GRID: separate triangles */
  if (!w || !h || !sg || !r || nattr != 2 || (grid ? !count || count % 6 : prims != 5 || count != 4)
      || (sg & 0x70))
    {
      dbad++, dwhy = "lists not as drawn";
      return;
    }
  uint8_t *u = gpu_ptr (rd32 (r + 16), 8), *xy = gpu_ptr (rd32 (r + 36), 8 * count),
    *st = gpu_ptr (rd32 (r + 52), 8 * count);
  if (!u || !xy || !st || r[3] != 2)
    {
      dbad++, dwhy = "the shader record or vertices";
      return;
    }
  if (grid)
    {
      /* the triangles: inside the rectangle, covering it exactly (their
	 areas add up to it), each vertex's s, t the strip's at its place;
	 then drawn as the strip would be, from the corners' s, t */
      uint64_t area2 = 0;
      int corners = 0;
      float s0 = 0, t0 = 0, s1 = 0, t1 = 0;
      for (uint32_t i = 0; i < count; i += 3)
	{
	  int64_t px[3], py[3];
	  for (int k = 0; k < 3; k++)
	    {
	      px[k] = (int32_t) rd32 (xy + 8 * (i + k)), py[k] = (int32_t) rd32 (xy + 8 * (i + k) + 4);
	      if (px[k] < 0 || py[k] < 0 || px[k] > (int64_t) w << 8 || py[k] > (int64_t) h << 8)
		{
		  dbad++, dwhy = "a grid vertex outside the rectangle";
		  return;
		}
	      float fs, ft;
	      memcpy (&fs, st + 8 * (i + k), 4), memcpy (&ft, st + 8 * (i + k) + 4, 4);
	      if (!px[k] && !py[k])
		s0 = fs, t0 = ft, corners |= 1;
	      if (px[k] == (int64_t) w << 8 && py[k] == (int64_t) h << 8)
		s1 = fs, t1 = ft, corners |= 2;
	    }
	  int64_t cr = (px[1] - px[0]) * (py[2] - py[0]) - (py[1] - py[0]) * (px[2] - px[0]);
	  area2 += (uint64_t) (cr < 0 ? -cr : cr);
	}
      if (corners != 3 || area2 != (uint64_t) 2 * w * h << 16)
	{
	  dbad++, dwhy = "the grid doesn't cover the rectangle";
	  return;
	}
      for (uint32_t i = 0; i < count; i++)
	{
	  float fs, ft;
	  memcpy (&fs, st + 8 * i, 4), memcpy (&ft, st + 8 * i + 4, 4);
	  float x = (float) (int32_t) rd32 (xy + 8 * i) / 256.0f / (float) w;
	  float y = (float) (int32_t) rd32 (xy + 8 * i + 4) / 256.0f / (float) h;
	  float es = s0 + (s1 - s0) * x - fs, et = t0 + (t1 - t0) * y - ft;
	  if (es > 1e-5f || es < -1e-5f || et > 1e-5f || et < -1e-5f)
	    {
	      dbad++, dwhy = "a grid vertex's s, t";
	      return;
	    }
	}
      gridded++;
      draw_rect (u, s0, t0, s1, t1, w, h, sg, dst);
      return;
    }
  if (rd32 (xy + 24) != w << 8 || rd32 (xy + 28) != h << 8 || rd32 (xy) || rd32 (xy + 4))
    {
      dbad++, dwhy = "the shader record or vertices";
      return;
    }
  /* the first draw's lists and records, for test/host/cldraw.py */
  static int dumped;
  const char *dir = getenv ("V3D_DRAW_DUMP");
  if (dir && !dumped++)
    {
      const struct { const char *name; const uint8_t *p; uint32_t n; } part[] = {
	{ "rcl", cl, end - start }, { "gen", g, gen_end - gen }, { "bcl", b, be - bs }, { "rec", r, 68 } };
      for (int k = 0; k < 4; k++)
	{
	  char path[256];
	  snprintf (path, sizeof path, "%s/draw-%s.bin", dir, part[k].name);
	  FILE *o = fopen (path, "wb");
	  if (o)
	    fwrite (part[k].p, 1, part[k].n, o), fclose (o);
	}
    }
  float s0, t0, s1, t1;
  memcpy (&s0, st, 4), memcpy (&t0, st + 4, 4), memcpy (&s1, st + 24, 4), memcpy (&t1, st + 28, 4);
  draw_rect (u, s0, t0, s1, t1, w, h, sg, dst);
}

/* a render job: a plain present's list, or (with a generic tile list) a draw's */
static void
exec_any (uint32_t start, uint32_t end)
{
  uint8_t *cl = gpu_ptr (start, end - start);
  for (uint32_t i = 0; cl && i < end - start;)
    {
      uint32_t n = packet_len (cl[i]);
      if (!n)
	break;
      if (cl[i] == 20)
	{
	  exec_draw (start, end);
	  return;
	}
      i += n;
    }
  exec_present (start, end);
}

static void
test_038_scale (void)
{
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  dev->present.draw = 0;
  int f = v3d_open (dev, 1);
  /* 1/n as a float: as the host's, for every size */
  {
    uint32_t bad = 0;
    for (uint32_t n = 1; n <= 65535; n++)
      {
	float want = 1.0f / (float) n;
	uint32_t w;
	memcpy (&w, &want, 4);
	bad += v3d_recip_f32 (n) != w;
      }
    CHECK (!bad);
  }
  /* the interpreter's UIF addressing is the kit's (32bpp) */
  {
    uint32_t bad = 0;
    for (uint32_t y = 0; y < 72; y++)
      for (uint32_t x = 0; x < 100; x++)
	bad += qpusim_uif_offset (4, 72, x, y, 0) != uif_pixel_offset (72, x, y, 0)
	  || qpusim_uif_offset (4, 256, x, y, 1) != uif_pixel_offset (256, x, y, 1);
    CHECK (!bad);
  }
  uint32_t soff;
  uint32_t src = bo_new (f, 1024 * 1024, &soff);
  uint8_t *sp = area + soff;
  dev->present_screen = fake_screen;
  psc = (struct v3d_screen) { 0x3E010000ull, sizeof pscr, 2600 * 480, 2600, 640, 480,
			      V3D_SCREEN_RGBA8, 0, 0 };
  psc_ret = 0;
  auto_finish = 1;
  /* map the screen with a present that draws nothing visible first */
  struct drm_riscos_present_rect one[1] = { { 0, 0, 1, 1, 0, 0 } };
  struct drm_riscos_present a = {
    .handle = src, .format = DRM_FORMAT_ABGR8888, .flags = DRM_RISCOS_PRESENT_SRC_UIF,
    .width = 300, .height = 200, .uif_height_or_stride = 200,
    .rect_count = 1, .rects = (uintptr_t) one,
  };
  present_exec = 0;
  CHECK (present_ (f, &a) == 0);
  pscr_gpu = dev->present.scr_gpu;
  pscr_bytes = sizeof pscr;
  CHECK (dev->present.code_handle != 0);
  present_exec = exec_present;
  csd_exec = exec_csd;

  static const struct
  {
    uint32_t fourcc, flags, w, h, ph, sw, sh, kind, swap, stride;
    struct drm_riscos_present_rect r[3];
    uint32_t nr;
  } cases[] = {
    /* 2x up, nearest, one rectangle over the screen's right and bottom */
    { DRM_FORMAT_ABGR8888, 0, 300, 200, 200, 600, 400, V3D_SCREEN_RGBA8, 0, 2600,
      { { 10, 20, 600, 400, 0, 0 } }, 1 },
    /* the same, bilinear */
    { DRM_FORMAT_ABGR8888, DRM_RISCOS_PRESENT_LINEAR, 300, 200, 200, 600, 400, V3D_SCREEN_RGBA8, 0, 2600,
      { { 10, 20, 600, 400, 0, 0 } }, 1 },
    /* down by 2, bilinear, ARGB onto a TRGB screen, over the screen's top left */
    { DRM_FORMAT_ARGB8888, DRM_RISCOS_PRESENT_LINEAR, 300, 200, 200, 150, 100, V3D_SCREEN_RGBA8, 1, 2560,
      { { -20, -10, 150, 100, 0, 0 } }, 1 },
    /* RGB565 with padding (UB_PAD 1), 2.5x, nearest, onto 5:6:5 TRGB,
       three rectangles (one under a "menu", one off the screen) */
    { DRM_FORMAT_RGB565, 0, 256, 200, 208, 640, 500, V3D_SCREEN_565, 1, 1300,
      { { 0, 0, 640, 100, 0, 0 }, { 0, 100, 200, 380, 0, 100 }, { 700, 0, 10, 10, 0, 0 } }, 3 },
    /* the XOR form (Mesa's at 32 UIF blocks: 256 rows, here 250 used),
       RGB565 and RGBA8, wider than a UIF column pair */
    { DRM_FORMAT_RGB565, DRM_RISCOS_PRESENT_SRC_UIF_XOR, 200, 250, 256, 600, 375, V3D_SCREEN_565, 0, 1280,
      { { 20, 30, 600, 375, 0, 0 } }, 1 },
    { DRM_FORMAT_ABGR8888, DRM_RISCOS_PRESENT_SRC_UIF_XOR | DRM_RISCOS_PRESENT_LINEAR, 200, 250, 256, 500, 400,
      V3D_SCREEN_RGBA8, 0, 2600, { { 100, 50, 500, 400, 0, 0 } }, 1 },
    /* 1.5x bilinear onto 1:5:5:5, odd offsets in the scaled frame */
    { DRM_FORMAT_XBGR8888, DRM_RISCOS_PRESENT_LINEAR, 300, 200, 200, 450, 300, V3D_SCREEN_5551, 0, 1280,
      { { 33, 17, 101, 77, 13, 7 }, { 200, 300, 250, 300, 200, 150 } }, 2 },
    /* 4x down, nearest, 32bpp TBGR */
    { DRM_FORMAT_XRGB8888, 0, 300, 200, 200, 75, 50, V3D_SCREEN_RGBA8, 0, 2600,
      { { 600, 450, 75, 50, 0, 0 } }, 1 },
  };
  static uint8_t before[sizeof pscr];
  /* (0.40) each case computed (0.38's way), then drawn; (0.47) then
     drawn as grids of triangles, 14 and 5 pixels a cell (DRAW_GRID) */
  unsigned ncases = sizeof cases / sizeof cases[0], grids0 = gridded;
  for (unsigned kk = 0; kk < 4 * ncases; kk++)
    {
      unsigned k = kk % ncases;
      int drawn = kk >= ncases;
      dev->present.draw = drawn;
      dev->present.draw_debug = kk >= 3 * ncases ? 5u << 16 : kk >= 2 * ncases ? 14u << 16 : 0;
      present_exec = drawn ? exec_any : exec_present;
      int is565 = cases[k].fourcc == DRM_FORMAT_RGB565;
      uint32_t cpp = is565 ? 2 : 4;
      int xor = (cases[k].flags & DRM_RISCOS_PRESENT_SRC_UIF_XOR) != 0;
      memset (sp, 0x5A, 1024 * 1024);
      for (uint32_t y = 0; y < cases[k].h; y++)
	for (uint32_t x = 0; x < cases[k].w; x++)
	  {
	    uint32_t o = qpusim_uif_offset (cpp, cases[k].ph, x, y, xor);
	    uint8_t c[4] = { (uint8_t) (x * 7 + y * 3), (uint8_t) ((x * 5) ^ (y * 11)),
			     (uint8_t) (x * y + 40), (uint8_t) (x + y) };
	    if (is565)
	      {
		uint32_t v = (c[0] >> 3) << 11 | (c[1] >> 2) << 5 | c[2] >> 3;
		sp[o] = (uint8_t) v, sp[o + 1] = (uint8_t) (v >> 8);
	      }
	    else
	      memcpy (sp + o, c, 4);
	  }
      psc.kind = cases[k].kind, psc.rb_swap = cases[k].swap, psc.stride = cases[k].stride;
      psc.off = k * 1024 + (cases[k].kind != V3D_SCREEN_RGBA8 ? (k & 1) * 2 : 0);
      for (uint32_t i = 0; i < sizeof pscr; i++)
	pscr[i] = (uint8_t) (i * 5 + k);
      memcpy (before, pscr, sizeof pscr);
      struct drm_riscos_present b = a;
      b.format = cases[k].fourcc;
      b.flags = (xor ? DRM_RISCOS_PRESENT_SRC_UIF_XOR : DRM_RISCOS_PRESENT_SRC_UIF)
	| DRM_RISCOS_PRESENT_SCALE | (cases[k].flags & DRM_RISCOS_PRESENT_LINEAR);
      b.width = cases[k].w, b.height = cases[k].h, b.uif_height_or_stride = cases[k].ph;
      b.scaled_width = cases[k].sw, b.scaled_height = cases[k].sh;
      b.rects = (uintptr_t) cases[k].r, b.rect_count = cases[k].nr;
      uint32_t out = syncobj (f, 0);
      b.out_sync = out;
      csd_bad = 0;
      uint32_t jobs = csd_jobs, scaled = dev->present.scaled, renders = pjobs, draws = djobs;
      CHECK (present_ (f, &b) == 0);
      if (!drawn)
	CHECK (!csd_bad && csd_jobs > jobs && pjobs == renders && dev->present.scaled == scaled + 1);
      else
	{
	  if (dbad)
	    printf ("  draw, case %u: %s\n", k, dwhy);
	  CHECK (!dbad && csd_jobs == jobs && djobs > draws && dev->present.scaled == scaled + 1);
	}
      CHECK (syncobj_done (f, out));
      CHECK (scaled_wrong (sp, &b, cases[k].r, cases[k].nr, before) == 0);
    }
  dev->present.draw_debug = 0;
  CHECK (gridded - grids0 >= 2 * ncases);	/* (0.47) every rectangle, as a grid */
  printf ("  scaled: %u compute jobs, %u threads, %u instructions, %u lookups, %u writes; %u drawn (%u as grids)\n",
	  csd_jobs, qst.threads, qst.instructions, qst.lookups, qst.writes, djobs, gridded - grids0);
  /* (0.40) a draw's order: its bin job after the program's frame (its
     in_sync) and after the last draw's render job (the shared tile
     memory); out_sync on its render job */
  {
    auto_finish = 0;
    dev->present.draw = 1;
    present_exec = 0;
    struct drm_riscos_present b = a;
    struct drm_riscos_present_rect br[1] = { { 0, 0, 64, 64, 0, 0 } };
    b.rects = (uintptr_t) br;
    b.flags |= DRM_RISCOS_PRESENT_SCALE;
    b.scaled_width = 600, b.scaled_height = 400;
    uint32_t o1 = syncobj (f, 0), o2 = syncobj (f, 0);
    b.out_sync = o1;
    CHECK (present_ (f, &b) == 0);
    struct v3d_job *b1 = dev->active[V3D_BIN];
    CHECK (b1 && busy[V3D_BIN] && dev->head[V3D_RENDER] && !syncobj_done (f, o1));
    if (b1)
      CHECK (b1->a.cl.qts == dev->present.bin_gpu && b1->a.cl.qma > b1->a.cl.qts && b1->a.cl.qms >= 8192);
    uint32_t r1 = dev->head[V3D_RENDER]->seq;
    b.out_sync = o2;
    CHECK (present_ (f, &b) == 0);
    struct v3d_job *b2 = dev->head[V3D_BIN];
    CHECK (b2 && b2 != b1 && b2->dep[V3D_RENDER] == r1);
    auto_finish = 1;
    while (!syncobj_done (f, o2))
      {
	while (busy[V3D_BIN])
	  sim_finish (V3D_BIN);
	while (busy[V3D_RENDER])
	  sim_finish (V3D_RENDER);
	v3d_service (dev);
      }
    CHECK (syncobj_done (f, o1) && !dev->head[V3D_BIN] && !dev->head[V3D_RENDER]);
  }
  dev->present.draw = 0;		/* the rest is 0.38's compute path */
  present_exec = exec_present;

  /* V3DJob's timing variants (kit/src/scale_progs.h) that draw: each run
     here as a compute job into the screen, checked as PRESENT's are */
  {
    static const struct { const uint64_t *prog; unsigned words; int rows, threads, across, nlook, nwrite;
			  uint32_t wcfg; const char *name; } v[] = {
      { scale_full4, sizeof scale_full4 / 8, 4, 1, 16, 4, 4, 0xFFFFFFFF, "full4" },
      { scale_full16, sizeof scale_full16 / 8, 16, 1, 16, 4, 4, 0xFFFFFFFF, "full16" },
      { scale_full32, sizeof scale_full32 / 8, 32, 1, 16, 4, 4, 0xFFFFFFFF, "full32" },
      { scale_full16_lod, sizeof scale_full16_lod / 8, 16, 1, 16, 4, 4, 0xFFFFFFFF, "full16_lod" },
      { scale4t_8, sizeof scale4t_8 / 8, 8, 4, 16, 2, 2, 0xFFFFFFFF, "4t_8" },
      { scale4t_16, sizeof scale4t_16 / 8, 16, 4, 16, 2, 2, 0xFFFFFFFF, "4t_16" },
      { scale4t_32, sizeof scale4t_32 / 8, 32, 4, 16, 2, 2, 0xFFFFFFFF, "4t_32" },
      { scale_v4_full8, sizeof scale_v4_full8 / 8, 8, 1, 64, 4, 1, 0xFFFFFFFC, "v4_full8" },
    };
    uint32_t coff, uoff;
    uint32_t code = bo_new (f, 32768, &coff), ub = bo_new (f, 8192, &uoff);
    (void) code, (void) ub;
    psc.kind = V3D_SCREEN_RGBA8, psc.rb_swap = 0, psc.stride = 2600, psc.off = 0;
    struct drm_riscos_present b = a;
    b.format = DRM_FORMAT_ABGR8888, b.flags = DRM_RISCOS_PRESENT_SRC_UIF;
    b.width = 300, b.height = 200, b.uif_height_or_stride = 200;
    b.scaled_width = 600, b.scaled_height = 400;
    for (uint32_t y = 0; y < 200; y++)
      for (uint32_t x = 0; x < 300; x++)
	{
	  uint8_t c[4] = { (uint8_t) (x * 7 + y * 3), (uint8_t) ((x * 5) ^ (y * 11)), (uint8_t) (x * y + 40), 255 };
	  memcpy (sp + qpusim_uif_offset (4, 200, x, y, 0), c, 4);
	}
    struct drm_riscos_present_rect vr[1] = { { 0, 0, 600, 400, 0, 0 } };
    struct v3d_scale_pack k;
    v3d_scale_pack (0, 0, &k);
    for (int lin = 0; lin < 2; lin++)
      for (unsigned i = 0; i < sizeof v / sizeof v[0]; i++)
	{
	  memcpy (area + coff, v[i].prog, v[i].words * 8);
	  v3d_scale_records (area + uoff, area + uoff + 64, soff, 300, 200, 200, 4, 0, 0, lin);
	  uint32_t u[16 + 3 * 64];
	  int groups = v[i].rows / (v[i].nwrite == 1 ? 1 : v[i].nlook);
	  uint32_t nu = v3d_scale_uniforms_g (u, groups, v[i].nlook, v[i].nwrite, v[i].wcfg, 600, 400,
					      0, 0, 600, 400, pscr_gpu, 2600, &k, uoff, uoff + 64);
	  memcpy (area + uoff + 128, u, nu * 4);
	  uint32_t cfg[7];
	  v3d_scale_cfg_w (cfg, v[i].across, v[i].rows, v[i].threads, 600, 400, coff, uoff + 128);
	  for (uint32_t q = 0; q < sizeof pscr; q++)
	    pscr[q] = (uint8_t) (q * 3);
	  static uint8_t keep[sizeof pscr];
	  memcpy (keep, pscr, sizeof pscr);
	  char why[160];
	  int bad = qpusim_csd (cfg, gpu_ptr, &qst, why, sizeof why);
	  if (bad)
	    printf ("  variant %s: %s\n", v[i].name, why);
	  b.flags = DRM_RISCOS_PRESENT_SRC_UIF | (lin ? DRM_RISCOS_PRESENT_LINEAR : 0);
	  uint32_t wrong = bad ? 1 : scaled_wrong (sp, &b, vr, 1, keep);
	  if (wrong)
	    printf ("  variant %s (%s) wrong\n", v[i].name, lin ? "bilinear" : "nearest");
	  CHECK (!wrong);
	}
  }

  /* in order: the compute job after the program's frame (by the source
     BO), the cache clean after it carrying out_sync */
  {
    auto_finish = 0;
    struct drm_v3d_submit_cl k = { .rcl_start = 0x10, .rcl_end = 0x20,
				   .bo_handles = (uintptr_t) &src, .bo_handle_count = 1 };
    csd_exec = 0;
    present_exec = 0;
    CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &k) == 0);
    uint32_t emitted = dev->emitted[V3D_RENDER];
    struct drm_riscos_present b = a;
    struct drm_riscos_present_rect br[1] = { { 0, 0, 64, 64, 0, 0 } };
    b.rects = (uintptr_t) br;
    b.flags |= DRM_RISCOS_PRESENT_SCALE;
    b.scaled_width = 600, b.scaled_height = 400;
    uint32_t out = syncobj (f, 0);
    b.out_sync = out;
    CHECK (present_ (f, &b) == 0);
    struct v3d_job *j = dev->head[V3D_CSD];
    CHECK (j && j->dep[V3D_RENDER] == emitted && !syncobj_done (f, out));
    CHECK (dev->head[V3D_CACHE_CLEAN] && dev->head[V3D_CACHE_CLEAN]->dep[V3D_CSD] == j->seq);
    auto_finish = 1;
    while (!syncobj_done (f, out))
      {
	while (busy[V3D_RENDER])
	  sim_finish (V3D_RENDER);
	while (busy[V3D_CSD])
	  sim_finish (V3D_CSD);
	v3d_service (dev);
      }
    CHECK (!dev->head[V3D_CSD] && !dev->head[V3D_CACHE_CLEAN]);
  }

  /* refusals, and the checks that take it */
  {
    struct drm_riscos_present q = a;
    q.rect_count = 0;
    q.flags |= DRM_RISCOS_PRESENT_SCALE;
    q.scaled_width = 640, q.scaled_height = 400;
    CHECK (present_ (f, &q) == 0);			/* offered */
    q.flags |= DRM_RISCOS_PRESENT_LINEAR;
    CHECK (present_ (f, &q) == 0);
    q.flags = DRM_RISCOS_PRESENT_SRC_UIF | DRM_RISCOS_PRESENT_LINEAR;
    CHECK (present_ (f, &q) == -V3D_EINVAL);		/* LINEAR without SCALE */
    q.flags = DRM_RISCOS_PRESENT_SCALE;			/* a raster source */
    q.uif_height_or_stride = 1216;
    CHECK (present_ (f, &q) == -V3D_EINVAL);
    q = a, q.rect_count = 0, q.flags |= DRM_RISCOS_PRESENT_SCALE;
    q.scaled_width = 0, q.scaled_height = 400;
    CHECK (present_ (f, &q) == -V3D_EINVAL);
    q.scaled_width = 0x10000;
    CHECK (present_ (f, &q) == -V3D_EINVAL);
    q.scaled_width = 640;
    q.uif_height_or_stride = 200 + 16 * 8;		/* UB_PAD 16: too much */
    CHECK (present_ (f, &q) == -V3D_EINVAL);
    q.uif_height_or_stride = 200 + 15 * 8;
    CHECK (present_ (f, &q) == 0);
    q.flags = DRM_RISCOS_PRESENT_SRC_UIF_XOR | DRM_RISCOS_PRESENT_SCALE;
    q.uif_height_or_stride = 208;			/* XOR, not at 32 blocks */
    CHECK (present_ (f, &q) == -V3D_EINVAL);
    q.uif_height_or_stride = 256;
    CHECK (present_ (f, &q) == 0);
    q = a, q.rect_count = 0, q.flags |= DRM_RISCOS_PRESENT_SCALE;
    q.width = 4097, q.scaled_width = 640, q.scaled_height = 400;
    CHECK (present_ (f, &q) == -V3D_EINVAL);
    /* its own size, nearest: a plain present (render jobs, no compute) */
    q = a, q.flags |= DRM_RISCOS_PRESENT_SCALE;
    q.scaled_width = 300, q.scaled_height = 200;
    present_exec = exec_present;
    csd_exec = exec_csd;
    uint32_t jobs = csd_jobs, renders = pjobs, scaled = dev->present.scaled;
    CHECK (present_ (f, &q) == 0 && csd_jobs == jobs && pjobs > renders && dev->present.scaled == scaled);
    /* the 0.31 struct (48 bytes): the scaled_ fields read as 0 */
    q = a;
    uint32_t old = _IOC (_IOC_WRITE, DRM_RISCOS_BASE, 0x04, 48);
    renders = pjobs;
    CHECK (v3d_ioctl (dev, f, old, &q) == 0);
    while (!v3d_idle (dev))
      {
	moment ();
	v3d_service (dev);
      }
    CHECK (pjobs > renders && csd_jobs == jobs);
  }
  present_exec = 0;
  csd_exec = 0;
  v3d_close (dev, f);
  CHECK (dev->present.file == -1);
  auto_finish = 0;
  teardown ();
}

/* (0.59) published fences: DRM_IOCTL_RISCOS_FENCES, the entries, done[]
   held for cache work, the application slot's memory only from its own
   program */
static void
test_059_fences (void)
{
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  int f = v3d_open (dev, 1);
  uint32_t out = syncobj (f, 0);
  uint32_t plain = bo_new (f, 4096, 0);
  struct drm_v3d_create_bo cc = { .size = 4096, .flags = DRM_RISCOS_BO_CPU_CACHED };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_CREATE_BO, &cc) == 0);
  uint32_t cached = cc.handle;
  CHECK (dev->pub == 0);
  /* asked for: the area, this file's tables filled in */
  struct drm_riscos_fences fe = { 0 };
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_FENCES, &fe) == 0);
  CHECK (fe.base && fe.version == 1 && fe.done_offset == V3D_PUB_DONE);
  CHECK (fe.syncobj_count == V3D_MAX_SYNCOBJS && fe.bo_count == V3D_PUB_BOS && fe.bo_stride == 32);
  CHECK (fe.syncobj_offset == V3D_PUB_FILE0 + (uint32_t) f * V3D_PUB_FILE_BYTES);
  CHECK (fe.bo_offset == fe.syncobj_offset + V3D_MAX_SYNCOBJS * 8);
  uint8_t *base = (uint8_t *) (uintptr_t) fe.base;
  CHECK (((uint32_t *) base)[0] == 1);
  volatile uint32_t *done = (volatile uint32_t *) (base + fe.done_offset);
  volatile uint32_t *sync = (volatile uint32_t *) (base + fe.syncobj_offset);
  volatile uint32_t *bos = (volatile uint32_t *) (base + fe.bo_offset);
  for (int q = 0; q < V3D_NQ; q++)
    CHECK (!dev->pub_hold[q]);
  CHECK (sync[out * 2] == 0 && sync[out * 2 + 1] == 0);	/* no fence yet */
  /* a job: its out_sync and BO published before the submit returns */
  struct drm_v3d_submit_cl s = { .rcl_start = 5, .rcl_end = 6, .out_sync = out,
				 .bo_handles = (uintptr_t) &plain, .bo_handle_count = 1 };
  unsigned st0 = store64s;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0 && store64s > st0);
  uint32_t seq = sync[out * 2];
  CHECK (seq && sync[out * 2 + 1] == (DRM_RISCOS_FENCE_HAS | V3D_RENDER));
  CHECK (bos[plain * 8 + V3D_RENDER] == seq && bos[plain * 8 + V3D_BIN] == 0);
  CHECK ((int32_t) (done[V3D_RENDER] - seq) < 0);		/* busy */
  /* it finishes: no cache work, done[] at once (from the interrupt) */
  sim_finish (V3D_RENDER);
  CHECK (done[V3D_RENDER] == seq);
  /* a CPU-cached BO: done[] waits for v3d_service's invalidate */
  s.bo_handles = (uintptr_t) &cached;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  uint32_t seq2 = sync[out * 2];
  CHECK (seq2 == seq + 1 && bos[cached * 8 + V3D_RENDER] == seq2);
  unsigned sh0 = shared_invals, l0 = laters;
  sim_finish (V3D_RENDER);
  CHECK (done[V3D_RENDER] == seq && dev->pub_hold[V3D_RENDER] && dev->pub_due);
  CHECK (dev->stats.pub_held == 1);
  v3d_service (dev);
  CHECK (done[V3D_RENDER] == seq2 && !dev->pub_hold[V3D_RENDER] && !dev->pub_due);
  CHECK (shared_invals == sh0 + 1 && laters == l0);
  CHECK (!dev->bos[dev->files[f].handles[cached]].stale);
  /* a job that finishes while the cache work is held runs again */
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  sim_finish (V3D_RENDER);
  s.bo_handles = (uintptr_t) &plain;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);	/* (its service publishes the held one) */
  uint32_t seq4 = sync[out * 2];
  CHECK (done[V3D_RENDER] == seq4 - 1 && !dev->pub_hold[V3D_RENDER]);
  sim_finish (V3D_RENDER);
  CHECK (done[V3D_RENDER] == seq4);
  /* signalled, reset, destroyed */
  uint32_t sig = syncobj (f, 1);
  CHECK (sync[sig * 2] == 0 && sync[sig * 2 + 1] == DRM_RISCOS_FENCE_HAS);
  struct drm_syncobj_array ra = { .handles = (uintptr_t) &sig, .count_handles = 1 };
  CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_RESET, &ra) == 0 && sync[sig * 2 + 1] == 0);
  CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_SIGNAL, &ra) == 0 && sync[sig * 2 + 1] == DRM_RISCOS_FENCE_HAS);
  struct drm_syncobj_destroy sd = { .handle = sig };
  CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_DESTROY, &sd) == 0 && sync[sig * 2 + 1] == 0);
  /* a closed BO handle: its entry zero */
  struct drm_gem_close gc = { .handle = plain };
  CHECK (ioctl_ (f, DRM_IOCTL_GEM_CLOSE, &gc) == 0);
  for (int i = 0; i < 8; i++)
    CHECK (bos[plain * 8 + i] == 0);
  /* a new BO in that handle: its own (empty) history */
  uint32_t again = bo_new (f, 4096, 0);
  CHECK (again == plain && bos[again * 8 + V3D_RENDER] == 0);
  /* (0.59) memory imported from the application slot: published at once
     (programs with it ask anyway); invalidated only from its own
     program's context */
  static uint8_t mem[2 * 4096] __attribute__ ((aligned (4096)));
  struct drm_riscos_import_memory im = { .address = (uintptr_t) mem, .size = 4096 };
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_IMPORT_MEMORY, &im) == 0);
  int ibo = dev->files[f].handles[im.handle];
  dev->bos[ibo].task_local = 1;
  s.bo_handles = (uintptr_t) &im.handle;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  uint32_t seq5 = sync[out * 2];
  sim_finish (V3D_RENDER);
  CHECK (done[V3D_RENDER] == seq5 && !dev->pub_hold[V3D_RENDER]);
  v3d_service (dev);
  CHECK (dev->bos[ibo].stale && dev->files[f].nstale == 1);	/* not from the service */
  caller_is_owner = 0;				/* a probe from another task */
  unsigned in0 = cache_invals;
  struct drm_v3d_get_param gp = { .param = DRM_V3D_PARAM_SUPPORTS_TFU };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_GET_PARAM, &gp) == 0);
  CHECK (cache_invals == in0 && dev->bos[ibo].stale && dev->files[f].nstale == 1);
  caller_is_owner = 1;				/* its own program */
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_GET_PARAM, &gp) == 0);
  CHECK (cache_invals == in0 + 1 && !dev->bos[ibo].stale && dev->files[f].nstale == 0);
  /* a second file: more area; refused, ENOMEM (it asks with SWIs) */
  int f2 = v3d_open (dev, 2);
  pub_refuse = 1;
  struct drm_riscos_fences fe2 = { 0 };
  CHECK (ioctl_ (f2, DRM_IOCTL_RISCOS_FENCES, &fe2) == -V3D_ENOMEM && !dev->files[f2].pub_on);
  pub_refuse = 0;
  CHECK (ioctl_ (f2, DRM_IOCTL_RISCOS_FENCES, &fe2) == 0 && fe2.base == fe.base);
  CHECK (fe2.syncobj_offset == fe.syncobj_offset + V3D_PUB_FILE_BYTES);
  /* closed: the file's entries zero */
  v3d_close (dev, f);
  CHECK (sync[out * 2] == 0 && sync[out * 2 + 1] == 0);
  v3d_close (dev, f2);
  teardown ();
  free (pub_mem);
  pub_mem = 0;
  pub_got = 0;
}

/* (0.60) imported memory let go of (GEM_CLOSE, or the file closed) while a
   job still uses it: V3DRender waits for the job first */
static void
test_060_import_let_go (void)
{
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  static uint8_t mem[3 * 4096] __attribute__ ((aligned (4096)));
  for (int round = 0; round < 2; round++)
    {
      int f = v3d_open (dev, 1);
      struct drm_riscos_import_memory im = { .address = (uintptr_t) mem, .size = 8192 };
      CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_IMPORT_MEMORY, &im) == 0);
      int ibo = dev->files[f].handles[im.handle];
      struct drm_v3d_submit_cl s = { .rcl_start = 5, .rcl_end = 6,
				     .bo_handles = (uintptr_t) &im.handle, .bo_handle_count = 1 };
      CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
      CHECK (v3d_bo_busy (dev, ibo));
      uint32_t w0 = dev->stats.import_waits;
      auto_finish = 1;
      if (round == 0)
	{
	  struct drm_gem_close gc = { .handle = im.handle };
	  CHECK (ioctl_ (f, DRM_IOCTL_GEM_CLOSE, &gc) == 0);
	}
      else
	v3d_close (dev, f);
      auto_finish = 0;
      CHECK (busy[V3D_RENDER] == 0 && dev->stats.import_waits == w0 + 1
	     && dev->stats.import_wait_timeouts == 0);
      if (round == 0)
	{
	  /* not busy: no wait */
	  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_IMPORT_MEMORY, &im) == 0);
	  struct drm_gem_close gc = { .handle = im.handle };
	  CHECK (ioctl_ (f, DRM_IOCTL_GEM_CLOSE, &gc) == 0 && dev->stats.import_waits == w0 + 1);
	  v3d_close (dev, f);
	}
    }
  /* (0.60) pages moved in pieces: hold kept until v3d_pages_safe */
  int f = v3d_open (dev, 1);
  struct drm_riscos_import_memory im = { .address = (uintptr_t) mem, .size = 8192 };
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_IMPORT_MEMORY, &im) == 0);
  int ibo = dev->files[f].handles[im.handle];
  uint64_t old = dev->bos[ibo].pa[1], nw = old + 0x100000;
  CHECK (v3d_pages_unsafe (dev, &old, 1) == 1 && dev->hold);
  v3d_pages_moved (dev, &old, &nw, 1);
  CHECK (dev->hold && dev->bos[ibo].pa[1] == nw);
  v3d_pages_safe (dev, 0, 0, 0);
  CHECK (!dev->hold);
  v3d_close (dev, f);
  teardown ();
}

/* (0.66) the review of 0.65: each finding, now right */
static void
start_066 (void)
{
  setup (42);
  CHECK (v3d_hw_probe (dev) == 0 && v3d_init (dev) == 0);
  dev->present_screen = fake_screen;
  psc = (struct v3d_screen) { 0x3E010000ull, sizeof pscr, 0, 2600, 640, 480, V3D_SCREEN_RGBA8, 0, 0 };
  psc_ret = 0;
}

static void
finish_066 (void)
{
  auto_finish = 1;
  while (!v3d_idle (dev))
    {
      moment ();
      v3d_service (dev);
    }
  auto_finish = 0;
  teardown ();
}

static void
test_066_files (void)
{
  /* sync files of programs that never closed them: used again */
  start_066 ();
  struct drm_syncobj_handle sh = { .flags = DRM_SYNCOBJ_HANDLE_TO_FD_FLAGS_EXPORT_SYNC_FILE };
  int first = 0;
  for (int n = 0; n < 600; n++)
    {
      int f = v3d_open (dev, 1);
      sh.handle = syncobj (f, 1);
      CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_HANDLE_TO_FD, &sh) == 0);
      if (!n)
	first = sh.fd;
      v3d_close (dev, f);
      if (n == 100)
	{
	  /* one given to another program still works after its maker went */
	  int g = v3d_open (dev, 2);
	  struct drm_riscos_sync_file sf = { .fd = first, .timeout_ms = 0 };
	  CHECK (ioctl_ (g, DRM_IOCTL_RISCOS_SYNC_FILE_WAIT, &sf) == 0);
	  v3d_close (dev, g);
	}
    }
  /* a program that is still here keeps its own: 256, then no more */
  int f = v3d_open (dev, 1), got = 0;
  sh.handle = syncobj (f, 1);
  while (got < 300 && ioctl_ (f, DRM_IOCTL_SYNCOBJ_HANDLE_TO_FD, &sh) == 0)
    got++;
  CHECK (got == V3D_MAX_SYNC_FILES);
  v3d_close (dev, f);
  finish_066 ();

  /* a program that ends inside a wait's UpCall: the next in its slot */
  start_066 ();
  f = v3d_open (dev, 1);
  uint32_t out = syncobj (f, 0);
  struct drm_v3d_submit_cl s = { .rcl_start = 5, .rcl_end = 6, .out_sync = out };
  struct drm_syncobj_wait w = { .handles = (uintptr_t) &out, .timeout_nsec = INT64_MAX, .count_handles = 1 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  end_in_sleep = f;
  CHECK (ioctl_ (f, DRM_IOCTL_SYNCOBJ_WAIT, &w) == -V3D_EINVAL);
  CHECK (dev->in_upcall[f] == 0 && dev->sleepers == 0);
  dev->in_upcall[f] = 1;			/* killed there: it never came back */
  int g = v3d_open (dev, 2);
  CHECK (g == f && dev->in_upcall[g] == 0);
  out = syncobj (g, 0);
  s.out_sync = out;
  CHECK (ioctl_ (g, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  auto_finish = 1;
  CHECK (ioctl_ (g, DRM_IOCTL_SYNCOBJ_WAIT, &w) == 0);
  auto_finish = 0;
  v3d_close (dev, g);
  finish_066 ();
}

static void
test_066_jobs (void)
{
  /* imported memory let go of while a long job uses it: the job ended,
     the other program's not */
  static uint8_t mem[8192] __attribute__ ((aligned (4096)));
  for (int round = 0; round < 2; round++)
    {
      start_066 ();
      int f = v3d_open (dev, 1), g = v3d_open (dev, 2);
      struct drm_riscos_import_memory im = { .address = (uintptr_t) mem, .size = 8192 };
      CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_IMPORT_MEMORY, &im) == 0);
      uint32_t page = dev->bos[dev->files[f].handles[im.handle]].first;
      struct drm_v3d_submit_cl s = { .rcl_start = 5, .rcl_end = 6,
				     .bo_handles = (uintptr_t) &im.handle, .bo_handle_count = 1 };
      CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
      CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
      uint32_t out = syncobj (g, 0);
      struct drm_v3d_submit_cl o = { .rcl_start = 7, .rcl_end = 8, .out_sync = out };
      CHECK (ioctl_ (g, DRM_IOCTL_V3D_SUBMIT_CL, &o) == 0);
      no_finish = 1;
      uint32_t t0 = now_cs;
      if (round)
	v3d_close (dev, f);
      else
	{
	  struct drm_gem_close gc = { .handle = im.handle };
	  CHECK (ioctl_ (f, DRM_IOCTL_GEM_CLOSE, &gc) == 0);
	}
      no_finish = 0;
      CHECK (now_cs - t0 >= 199 && now_cs - t0 < 210 && resets == 1);
      CHECK (!dev->pt[page] && dev->stats.import_ended == 1);
      /* what runs now is the other program's, and it finishes */
      CHECK (busy[V3D_RENDER] && dev->active[V3D_RENDER]->file == g);
      sim_finish (V3D_RENDER);
      CHECK (syncobj_done (g, out) && dev->lost[V3D_RENDER] == dev->completed[V3D_RENDER] - 1);
      if (!round)
	v3d_close (dev, f);
      v3d_close (dev, g);
      finish_066 ();
    }

  /* every job in use, and all finish while a submit waits for one */
  start_066 ();
  int f = v3d_open (dev, 1);
  struct drm_v3d_submit_cl s = { .rcl_start = 5, .rcl_end = 6 };
  for (int n = 0; n < V3D_MAX_JOBS; n++)
    CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  all_at_once = 1;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  finish_066 ();

  /* a page RISC OS gives no address for: refused, nothing at address 0 */
  start_066 ();
  f = v3d_open (dev, 1);
  uint32_t off, h = bo_new (f, 65536, &off);
  struct drm_gem_close gc = { .handle = h };
  CHECK (ioctl_ (f, DRM_IOCTL_GEM_CLOSE, &gc) == 0);
  pa_none = (off >> 12) + 3;
  uint32_t used = dev->pages_used;
  struct drm_v3d_create_bo c = { .size = 65536 };
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_CREATE_BO, &c) == -V3D_ENOMEM && dev->pages_used == used);
  pa_none = 0;
  for (uint32_t p = 0; p < area_pages; p++)
    CHECK (!(dev->pt[p] & (1u << 28)) || (dev->pt[p] & 0xFFFFFF));
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_CREATE_BO, &c) == 0);
  finish_066 ();

  /* stopped with a job that never ends: a reset before its memory goes */
  start_066 ();
  f = v3d_open (dev, 1);
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_IMPORT_MEMORY, &(struct drm_riscos_import_memory) {
		 .address = (uintptr_t) mem, .size = 8192 }) == 0);
  h = 1;
  s.bo_handles = (uintptr_t) &h;
  s.bo_handle_count = 1;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0 && ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  no_finish = 1;
  uint32_t t0 = now_cs;
  int r0 = resets;
  teardown ();
  no_finish = 0;
  CHECK (resets == r0 + 1 && now_cs - t0 < 110);
}

static void
test_066_presents (void)
{
  static uint8_t mem[2560 * 480] __attribute__ ((aligned (4096)));
  /* a cached import: only what the rectangles read is cleaned, once, and
     nothing is invalidated after */
  start_066 ();
  int f = v3d_open (dev, 1);
  struct drm_riscos_import_memory im = { .address = (uintptr_t) mem, .size = sizeof mem };
  CHECK (ioctl_ (f, DRM_IOCTL_RISCOS_IMPORT_MEMORY, &im) == 0);
  struct drm_riscos_present_rect rr[64];
  for (int i = 0; i < 64; i++)
    rr[i] = (struct drm_riscos_present_rect) { i % 8 * 70, i / 8 * 50, 16, 16, i % 8 * 70, i / 8 * 50 };
  struct drm_riscos_present a = { .handle = im.handle, .format = DRM_FORMAT_XRGB8888, .width = 640,
				  .height = 480, .uif_height_or_stride = 2560, .rects = (uintptr_t) rr };
  struct drm_v3d_get_param gp = { .param = DRM_V3D_PARAM_SUPPORTS_TFU };
  for (int n = 1; n <= 64; n *= 8)
    {
      a.rect_count = (uint32_t) n;
      clean_bytes = inval_bytes = 0;
      auto_finish = 1;
      CHECK (present_ (f, &a) == 0);
      auto_finish = 0;
      CHECK (ioctl_ (f, DRM_IOCTL_V3D_GET_PARAM, &gp) == 0);
      CHECK (clean_bytes == (uint64_t) n * 16 * 16 * 4 && inval_bytes == 0);
      CHECK (dev->files[f].nstale == 0);
    }
  /* clipped by the screen; and overlapping ones no more than the whole */
  rr[0] = (struct drm_riscos_present_rect) { 630, 470, 100, 100, 0, 0 };
  a.rect_count = 1;
  clean_bytes = 0;
  auto_finish = 1;
  CHECK (present_ (f, &a) == 0 && clean_bytes == 10 * 10 * 4);
  rr[0] = rr[1] = (struct drm_riscos_present_rect) { 0, 0, 640, 480, 0, 0 };
  a.rect_count = 2;
  clean_bytes = 0;
  CHECK (present_ (f, &a) == 0 && clean_bytes == sizeof mem);
  auto_finish = 0;
  CHECK (dev->stats.present_cleans == 5 && dev->stats.read_only_skips >= 5);
  /* a job of the program's own that may write it: invalidated as before */
  struct drm_v3d_submit_cl s = { .rcl_start = 5, .rcl_end = 6,
				 .bo_handles = (uintptr_t) &im.handle, .bo_handle_count = 1 };
  auto_finish = 1;
  inval_bytes = 0;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
  moment ();
  auto_finish = 0;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_GET_PARAM, &gp) == 0 && inval_bytes == sizeof mem);
  /* the TFU: the first is written, the rest only read */
  uint32_t dst = bo_new (f, 65536, 0);
  struct drm_v3d_submit_tfu t = { .bo_handles = { dst, im.handle } };
  inval_bytes = 0;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_TFU, &t) == 0);
  sim_finish (V3D_TFU);
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_GET_PARAM, &gp) == 0 && inval_bytes == 0);
  t.bo_handles[0] = im.handle;
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_TFU, &t) == 0);
  sim_finish (V3D_TFU);
  CHECK (ioctl_ (f, DRM_IOCTL_V3D_GET_PARAM, &gp) == 0 && inval_bytes == sizeof mem);
  finish_066 ();

  /* a mode change: queued presents finish first; if what they wait for
     doesn't, they never run */
  for (int round = 0; round < 2; round++)
    {
      start_066 ();
      f = v3d_open (dev, 1);
      uint32_t src = bo_new (f, sizeof mem, 0);
      a.handle = src;
      a.rect_count = 1;
      s.bo_handles = (uintptr_t) &src;
      CHECK (ioctl_ (f, DRM_IOCTL_V3D_SUBMIT_CL, &s) == 0);
      CHECK (present_ (f, &a) == 0 && !v3d_idle (dev));
      auto_finish = !round;
      no_finish = round;
      v3d_present_screen_going (dev);
      auto_finish = no_finish = 0;
      if (!round)
	CHECK (v3d_idle (dev));
      else
	{
	  sim_finish (V3D_RENDER);		/* the program's own drawing */
	  CHECK (!busy[V3D_RENDER] && v3d_idle (dev)
		 && dev->lost[V3D_RENDER] == dev->completed[V3D_RENDER]);
	}
      finish_066 ();
    }

  /* a plain present after a scaled one waits for its cache clean */
  start_066 ();
  f = v3d_open (dev, 1);
  uint32_t src = bo_new (f, 2 << 20, 0);
  struct drm_riscos_present b = { .handle = src, .format = DRM_FORMAT_XBGR8888, .width = 256, .height = 256,
				  .uif_height_or_stride = 256, .rect_count = 1, .rects = (uintptr_t) rr,
				  .flags = DRM_RISCOS_PRESENT_SRC_UIF | DRM_RISCOS_PRESENT_SCALE,
				  .scaled_width = 400, .scaled_height = 400 };
  CHECK (present_ (f, &b) == 0);
  b.flags = DRM_RISCOS_PRESENT_SRC_UIF;
  CHECK (present_ (f, &b) == 0);
  struct v3d_job *j = dev->head[V3D_RENDER];
  CHECK (j && j->dep[V3D_CACHE_CLEAN] && j->dep[V3D_CACHE_CLEAN] == dev->emitted[V3D_CACHE_CLEAN]);
  finish_066 ();

  /* an interrupt between the look and the sleep isn't slept through */
  waits_missed = 0;
  volatile uint32_t ev = 7;
  uint32_t t0 = now_cs;
  plat_wait (&ev, 6);
  CHECK (waits_missed == 1 && now_cs == t0);
  plat_wait (&ev, 7);
  CHECK (now_cs == t0 + 1);
}

int
main (void)
{
  test_probe_and_bo ();
  test_cl_jobs ();
  test_old_struct_csd_reset ();
  test_v71 ();
  test_013 ();
  test_015 ();
  test_017 ();
  test_017_exec ();
  test_017_fill ();
  test_many ();
  test_025_pool ();
  test_026_no_page_ops ();
  test_048_reserve ();
  test_049_reserve_ioctl ();
  test_051_peak_keep ();
  test_052_sleep ();
  test_059_fences ();
  test_060_import_let_go ();
  test_030_tables ();
  test_031_present ();
  test_038_scale ();
  test_039_area ();
  test_045_pctr ();
  test_066_files ();
  test_066_jobs ();
  test_066_presents ();
  printf ("  present: %u presents, %u rectangles, %u jobs, %u refused\n", pres[0], pres[1], pres[2], pres[3]);
  printf ("%d checks, %d failed\n", checks, failures);
  return failures != 0;
}
