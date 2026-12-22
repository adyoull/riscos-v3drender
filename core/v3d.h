/* v3d.h: the V3D driver's core, shared by the RISC OS module and the
   host test.

   The core follows Linux's v3d driver (drivers/gpu/drm/v3d): the same
   hardware sequences (power-up checks, MMU, caches, interrupts, job
   start, reset), the same request interface (v3d_drm.h, unchanged) and
   the same rules for when a job may run (one job at a time on each of
   the bin, render, TFU and CSD queues; a render job after its bin job; a
   job after the earlier jobs on the buffers it uses; the sync objects it
   was given). What Linux gets from its kernel (the GPU scheduler, fences,
   GEM, shmem pages) is written here in a small fixed-size form, for a
   machine with one CPU core and no threads:

   - Fences are (queue, number): each queue numbers its jobs from 1 and
     records the last one finished. A fence is done when that count has
     reached it.
   - Jobs are started from the interrupt handler as soon as the last one
     on the queue finishes and the new one's fences are done, and from
     the SWI that submits them.
   - Buffers (BOs) are pages in one memory area that the CPU and the GPU
     see at the same offset: a BO's GPU address is its offset in the area.
     Freeing waits for the GPU (a BO is held by the jobs that use it).
   - Work that can't be done with interrupts off (freeing memory,
     replacing binner overflow memory, resetting a hung GPU) is done at
     the next call into the driver ("v3d_service").

   Hardware access goes through the platform's v3d_rd/v3d_wr (v3d_plat.h).

   SPDX-License-Identifier: GPL-2.0-or-later
   Copyright (C) 2014-2018 Broadcom (the Linux driver this follows)
   Copyright (c) 2026 Andrew Youll */
#ifndef V3D_H
#define V3D_H

#include <stdint.h>
#include <stddef.h>
#include "drm/drm.h"
#include "drm/v3d_drm.h"

void *memset (void *d, int c, size_t n);
void *memcpy (void *d, const void *s, size_t n);

/* queues: v3d_drm.h's enum v3d_queue (V3D_BIN .. V3D_CACHE_CLEAN; the
   CPU queue isn't supported yet) */
#define V3D_NQ (V3D_CACHE_CLEAN + 1)
#define V3D_HW_QUEUES 4			/* BIN..CSD run on the GPU */

enum v3d_bank { V3D_BANK_HUB, V3D_BANK_CORE0, V3D_BANK_SMS, V3D_BANK_BRIDGE, V3D_NBANKS };

#define V3D_GEN_33 33
#define V3D_GEN_41 41
#define V3D_GEN_42 42
#define V3D_GEN_71 71

#define V3D_PAGE 4096u
#define V3D_MMU_PAGE_SHIFT 12

/* Sizes (fixed tables: nothing is allocated with interrupts off) */
#define V3D_MAX_FILES 32
#define V3D_SLEEP_SLOTS 32
#define V3D_REQS 16		/* (0.56) kinds of request counted: */
enum { V3D_REQ_SUBMIT_CL, V3D_REQ_WAIT_BO, V3D_REQ_CREATE_BO, V3D_REQ_MMAP_BO,
       V3D_REQ_GET_PARAM, V3D_REQ_GET_BO_OFFSET, V3D_REQ_SUBMIT_TFU,
       V3D_REQ_SUBMIT_CSD, V3D_REQ_GEM_CLOSE, V3D_REQ_SYNCOBJ_WAIT,
       V3D_REQ_SYNCOBJ, V3D_REQ_SYNC_FILE, V3D_REQ_IMPORT, V3D_REQ_PRESENT,
       V3D_REQ_RESERVE, V3D_REQ_OTHER };	/* (0.53) poll words a file (a bit each in sleep_mask) */
/* (0.30) BOs and each file's handles are tables that grow (doubling,
   in SVC, swapped in with interrupts off) up to these: indices are 16
   bits. 0.29 had fixed tables of 4096 handles a file and 8192 BOs;
   Doom 3 makes about 5,300. */
#define V3D_MAX_HANDLES 65536		/* per file (handles 1..65535) */
#define V3D_FIRST_HANDLES 1024
#define V3D_MAX_SYNCOBJS 256		/* per file */
/* (0.59) the published fences' area (DRM_IOCTL_RISCOS_FENCES): a page of
   header (done[] at 64), then each file's syncobj entries (8 bytes) and
   BO entries (32 bytes, for handles below V3D_PUB_BOS) */
#define V3D_PUB_VERSION 1
#define V3D_PUB_DONE 64
#define V3D_PUB_FILE0 4096
#define V3D_PUB_BOS 4096
#define V3D_PUB_BO_STRIDE 32
#define V3D_PUB_SYNC_BYTES (V3D_MAX_SYNCOBJS * 8)
#define V3D_PUB_FILE_BYTES ((V3D_PUB_SYNC_BYTES + V3D_PUB_BOS * V3D_PUB_BO_STRIDE + 4095) & ~4095)
#define V3D_PUB_MAX (V3D_PUB_FILE0 + V3D_MAX_FILES * V3D_PUB_FILE_BYTES)
#define V3D_MAX_BOS 65536		/* BOs 1..65535 */
#define V3D_FIRST_BOS 1024
#define V3D_MAX_JOBS 256
#define V3D_MAX_JOB_BOS 4096
#define V3D_JOB_FEW_BOS 48		/* BO lists this short are kept in the job */
#define V3D_MAX_SYNC_FILES 256
#define V3D_OVERFLOW_BYTES (256u * 1024)	/* as Linux */
#define V3D_OVERFLOW_POOL 16
#define V3D_MAX_SEGS 16		/* (0.39) the area's segments */
#define V3D_JOB_OVERFLOWS 32		/* (0.39) 8 MB; was 8 (2 MB) */
#define V3D_TIMEOUT_CS 50		/* as Linux's 500 ms */
/* (0.10) Linux lets a job that keeps moving (its list address changes)
   run for ever; a list or shader that loops would never be reset. A job
   on the GPU this long is reset whatever it is doing. */
#define V3D_HARD_TIMEOUT_CS 500

struct v3d_fence { uint32_t q, seq; };	/* seq 0: no wait */

struct v3d_job
{
  struct v3d_job *next;
  uint8_t q, failed, started, skip;	/* skip: its bin job failed */
  uint8_t guilty;			/* timed out: the reset is its doing */
  uint32_t seq;
  uint32_t dep[V3D_NQ];			/* fences that must be done first */
  uint32_t start_cs, timedout_ctca, timedout_ctra;
  uint32_t first_cs;			/* when the hang check first saw it (0.10) */
  uint64_t start_ns;			/* (0.13) put on the GPU: for the busy time */
  int file;
  union
  {
    struct { uint32_t start, end, qma, qms, qts, bstart, bend; struct v3d_job *render; } cl;
    struct drm_v3d_submit_tfu tfu;
    struct drm_v3d_submit_csd csd;
  } a;
  uint16_t *bos;			/* BOs held (references) */
  uint16_t few[V3D_JOB_FEW_BOS];	/* (0.17) bos, when that's enough: no RMA claim */
  uint32_t nbos;
  uint32_t nwritten;			/* (0.66) it may write bos[0..nwritten-1]; the
					   rest it only reads: nothing to invalidate */
  uint16_t overflow[V3D_JOB_OVERFLOWS];	/* binner overflow BOs (render jobs) */
  uint32_t noverflow;
};

struct v3d_bo
{
  uint32_t first, npages;		/* pages in the area; GPU address = first * 4096 */
  uint32_t refs;			/* handles + jobs */
  uint32_t last[V3D_NQ];		/* the last job on each queue to use it */
  uint8_t used, overflow;
  /* (0.11) cached for the CPU, or memory imported from the program;
     both need cache maintenance around jobs */
  uint8_t cached, imported, stale;	/* stale: invalidate before the file sees it */
  uint8_t nocache;			/* (0.13) imported memory the CPU doesn't cache */
  uint8_t no_cpu_writes, no_cpu_reads;	/* (0.40) promised at the import */
  int16_t file;				/* the file that made it (-1: V3DRender's) */
  uint16_t handle;			/* (0.59) its handle in that file (0: none) */
  uint8_t task_local;			/* (0.59) imported from the application slot */
  uintptr_t cpu;			/* imported: the program's address */
  uint64_t *pa;				/* imported: each page's physical address */
};

struct v3d_syncobj { uint8_t used, has_fence; struct v3d_fence f; };

struct v3d_file
{
  int used;
  uint32_t owner;			/* the platform's: a Wimp task, say */
  uint32_t resets;			/* resets its jobs caused */
  uint32_t nstale;			/* its BOs waiting for a cache invalidate (0.11) */
  uint16_t *handles;			/* handle (from 1) -> BO */
  uint32_t nhandles;			/* (0.30) its size; grows */
  uint64_t busy_ns[V3D_NQ];		/* (0.13) its jobs' time on the GPU */
  uint32_t done[V3D_NQ];		/* and how many finished */
  struct v3d_syncobj *syncobjs;		/* handle (from 1) */
  uint32_t pages;			/* (0.49) its BOs' pages (not imported) */
  uint32_t reserve;			/* (0.49) DRM_IOCTL_RISCOS_RESERVE, in pages */
  uint32_t peak;			/* (0.51) the most pages its BOs have held */
  int keep_only;			/* (0.51) DRM_RISCOS_RESERVE_KEEP_ONLY */
  int pub_on;				/* (0.59) its fences are published */
};

/* (V3DRender_Info r8 points at this: its layout is part of the
   interface for tests; add to the end only) */
/* What the GPU was doing when a job was found hung (0.05), read just
   before the reset: which queue, the job's list, the control list
   executors' registers, the error and debug registers, and the list
   words around the hung queue's current address (0 where no buffer). */
struct v3d_hang
{
  uint32_t q, start, end;		/* q: V3D_BIN.. (~0: none yet) */
  uint32_t ct0cs, ct0ca, ct0ea, ct0ra, ct1cs, ct1ca, ct1ea, ct1ra;
  uint32_t pcs, bfc, rfc, err_stat, fdbgo, fdbgb, fdbgr, fdbgs;
  uint32_t bpca, bpcs, bpoa, bpos;	/* the binner's memory */
  uint32_t words_at;			/* GPU address of words[0] */
  uint32_t words[8];			/* CA - 16 .. CA + 16 */
};

/* V3DRender_Info r8 points here: add to the end only */
struct v3d_stats
{
  uint32_t jobs[V3D_NQ], irqs, irqs_empty, overflows, overflow_misses;
  uint32_t mmu_errors, mmu_last_addr, mmu_last_client, mmu_last_sts;
  uint32_t resets, timeouts, gmp_violations;
  struct v3d_hang first_hang, last_hang;	/* 0.05 */
  uint32_t requeued;			/* (0.13) innocent jobs run again after a reset */
  uint32_t pad;
  uint64_t busy_ns[V3D_NQ];		/* (0.13) time on the GPU, per queue */
  uint64_t cache_ns;			/* (0.15) CPU time in cache maintenance */
  uint32_t cache_cleans, cache_invals;	/* and how many BOs, each way */
  uint32_t cache_deferred;		/* invalidates put off: more jobs to come */
  uint32_t pad2;
  uint32_t page_moves, pages_moved;	/* (0.23) the OS moved imported pages */
  /* (0.25) CREATE_BO: how many, how many pages came from the pool or
     from RISC OS, and the time they took (zeroing their pages, part of it) */
  uint32_t bo_creates, bo_from_pool, pages_reused, pages_claimed;
  uint64_t create_ns, zero_ns;
  /* (0.30) CREATE_BOs refused, and why: no handle, no BO slot, no room
     in the area's address space, RISC OS gave no memory; and the size of
     the last one refused */
  uint32_t bo_refused, refused_handles, refused_table, refused_space,
    refused_memory, refused_last_bytes;
  /* (0.39) overflow memory a waiting bin job got late (after the pool
     was topped up); the area's segments made after the first, and given
     back */
  uint32_t overflow_late, segs_grown, segs_shrunk, segs_failed;	/* (0.43) was pad3 */
  /* (0.40) cleans and invalidates not done, as promised at an import */
  uint32_t cache_skipped;
  uint32_t pages_ahead;			/* (0.48) was pad4: claimed ahead, for the reserve */
  /* (0.52) waits that asked UnixLib to run other threads (UpCall 6),
     and how many it took (the request then ended with EINTR) */
  uint32_t sleeps_asked, sleeps_claimed;
  /* (0.56) per kind of request (V3D_REQ_*): calls, time inside V3DRender
     and the part of it spent waiting for the GPU (WFI or UpCall 6),
     programs' files only. A wait's time includes anything served inside
     it (MWC 0.19 at the UpCall). */
  uint32_t req_calls[V3D_REQS];
  uint64_t req_ns[V3D_REQS], req_wait_ns[V3D_REQS];
  /* (0.57) time any of the GPU's engines (bin, render, TFU, compute) had
     a job: the union, not the sum of the queues' busy_ns */
  uint64_t gpu_busy_ns;
  /* (0.58) waits made inside another wait's UpCall 6 (a forwarded SWI
     MWC served there) that weren't done: ended with EINTR at once */
  uint32_t nested_eintr, pad5;
  uint32_t pub_held, pub_shared_invals;	/* (0.59) */
  uint32_t import_waits, import_wait_timeouts;	/* (0.60) */
  /* (0.62) RISC3D 0.17: RISC3D_Wait calls that weren't done when made,
     those that timed out, and drawing presents given -ESTALE */
  uint32_t risc3d_waits, risc3d_wait_timeouts, stale_presents, pad6;
  uint32_t cpu_reads, cpu_read_kb;	/* (0.63) RISC3D_CPURead */
  uint32_t yuv_presents, pad7;		/* (0.64) YUV presents (TFU, then present) */
  /* (0.66) presents of memory the CPU caches: how many were cleaned, and
     how much, in KB; BOs a job only read, so not invalidated after it */
  uint32_t present_cleans, present_clean_kb, read_only_skips;
  uint32_t import_ended;		/* (0.66) files whose jobs were ended to let imported memory go */
};

/* (0.31) the screen as PRESENT finds it */
#define V3D_PRESENT_SLOTS 4
enum { V3D_SCREEN_RGBA8, V3D_SCREEN_565, V3D_SCREEN_5551 };
struct v3d_screen
{
  uint64_t fs_pa;			/* the framestore (GraphicsV 9) */
  uint32_t fs_bytes;
  uint32_t off;				/* where the VDU writes (its bank), from fs_pa */
  uint32_t stride, width, height;	/* bytes a row; pixels */
  uint32_t kind;			/* V3D_SCREEN_* */
  uint32_t rb_swap;			/* the GPU's R/B swap is wanted storing to it */
  int cached;				/* the CPU caches it just now: -EBUSY */
};

struct v3d_dev
{
  /* set by the platform before v3d_init */
  void *plat;
  int ver;				/* from the platform's match (42, 71) */
  uint32_t *pt;				/* 4 MB page table, CPU address */
  uint64_t pt_pa;
  uint64_t scratch_pa;			/* a page for illegal addresses */
  uint32_t area_pages;			/* BO pages the area can hold */
  uint8_t *area;			/* CPU address of page 0 (seg_shift 0) */
  /* (0.39) The area in segments, made as BOs need them (plat_area_grow)
     and given back when empty with no program using the GPU
     (plat_area_shrink): segment s holds pages s << seg_shift on, for
     seg_pages[s] pages, at CPU address seg_base[s] (0: not made). A BO
     never crosses from one to the next. seg_shift 0: one segment, made,
     at `area`, of area_pages. */
  uint32_t seg_shift, nsegs;
  uint8_t *seg_base[V3D_MAX_SEGS];
  uint32_t seg_pages[V3D_MAX_SEGS];

  /* from the hardware */
  int rev, cores, va_width, pa_width;
  uint32_t ident[4];

  /* queues and jobs */
  struct v3d_job *active[V3D_HW_QUEUES];
  struct v3d_job *head[V3D_NQ], *tail[V3D_NQ];	/* waiting, oldest first */
  volatile uint32_t completed[V3D_NQ];
  uint32_t lost[V3D_NQ];		/* (0.62) the last job a reset lost, per queue */
  struct v3d_fence in_fence;		/* (0.63) RISC3D's IN_FENCE: every job of the present now waits for it */
  uint32_t emitted[V3D_NQ];
  struct v3d_job jobs[V3D_MAX_JOBS];
  struct v3d_job *free_jobs;
  struct v3d_job *volatile retired;	/* finished, BOs not yet released */
  volatile int reset_needed;
  uint32_t last_check_cs;

  /* buffers */
  struct v3d_bo *bos;			/* [0] unused; (0.30) grows */
  uint32_t nbos, bo_hint;
  uint32_t *page_map;			/* a bit per page: in use */
  uint32_t pages_used;
  /* (0.25) the page pool: a bit per page claimed from RISC OS (and
     mapped for the CPU), and whether that mapping is cacheable. A freed
     BO's pages stay claimed, in place, up to pool_max of them, while a
     program has the GPU open; the next BO that fits uses them with no
     OS_Memory call */
  uint32_t *page_backed, *page_backed_cached;
  uint32_t pool_pages, pool_max;
  /* (0.48) kept pages stay between programs (up to pool_max), and
     pool_reserve of them are claimed ahead, a chunk at a time, while
     no program has called for a while (v3d_pool_ahead, from the
     platform's ticker); last_call_cs is when one last did */
  uint32_t pool_reserve, last_call_cs, ahead_retry_cs;
  int program_seen;			/* (0.48) none ahead until a program has used the GPU */
  uint32_t keep_cap;			/* (0.51) most pages kept for programs' peaks
					   and statements (0: a quarter of the area) */
  /* (0.26) set by the platform while it is inside a call where RISC OS
     memory mustn't be claimed or given back (GraphicsV: each claim or
     release tells the Wimp memory moved, in the middle of its redraw;
     this froze Rob Heaton's V3DDriver). Pages that would have gone back
     stay pooled, the binner's memory isn't topped up, and page_work_due
     asks the platform to call v3d_service again from somewhere safe. */
  int no_page_ops, page_work_due;
  /* (0.59) published fences (DRM_IOCTL_RISCOS_FENCES): the area (0
     until a program asks), its size so far; a queue whose finished
     jobs left cache work is held (done[] not moved on) until v3d_service
     has done it (pub_due) */
  uint8_t *pub;
  uint32_t pub_bytes;
  uint8_t pub_hold[V3D_NQ];
  volatile int pub_due;
  volatile int oom_waiting;		/* (0.39) the binner waits for overflow memory */
  uint16_t overflow_pool[V3D_OVERFLOW_POOL];
  volatile uint32_t noverflow_pool;

  struct v3d_file files[V3D_MAX_FILES];
  struct v3d_fence sync_files[V3D_MAX_SYNC_FILES];
  uint8_t sync_file_used[V3D_MAX_SYNC_FILES];	/* 1 in use; (0.66) 2 its program has gone */
  int8_t sync_file_file[V3D_MAX_SYNC_FILES];	/* (0.66) the file that made it */

  struct v3d_stats stats;
  /* (0.52) sleeping waits (OS_UpCall 6, UnixLib's threads). (0.53) A
     poll word per WAIT, not per file: each wait takes the next of the
     file's V3D_SLEEP_SLOTS words (one not marked, if there is one), and
     only that wait ever clears it. 0.52's one word a file was cleared
     by a second thread's wait after a job had set it for a first,
     parked thread (Strada, two GPU threads: ~50 ms lost wake-ups). A
     marked word is set when any job finishes, its wait's deadline
     passes, or the file closes. */
  int sleep_on;				/* *V3DRender sleep on|off (off by default) */
  uint64_t wait_ns;			/* (0.56) time in the wait loop, all waits */
  uint64_t busy_since;			/* (0.57) when the GPU last went from idle to busy */
  /* (0.58) a wait of this file is inside its UpCall 6 (where MWC may
     serve this program's forwarded SWIs; a TaskWindow running another
     task there has another file) */
  uint8_t in_upcall[V3D_MAX_FILES];
  uint32_t opened[V3D_MAX_FILES];	/* (0.66) times the slot was opened or closed: a wait
					   that comes back to another program's file ends */
  volatile uint32_t events;		/* (0.66) GPU interrupts, for plat_wait */
  int sleepers;				/* words marked, all files */
  uint32_t sleep_mask[V3D_MAX_FILES];	/* marked words, a bit each */
  uint8_t sleep_next[V3D_MAX_FILES];
  int64_t sleep_deadline[V3D_MAX_FILES][V3D_SLEEP_SLOTS];
  volatile uint32_t poll[V3D_MAX_FILES][V3D_SLEEP_SLOTS];
  int dumped;				/* the first hang's dump is taken */
  int reset_asked;			/* v3d_cancel_all's reset (0.10): for the log */
  int hold;				/* (0.23) pages are moving: start no job */
  uint32_t place_at;			/* (0.13) the next BO's first page, for the kit's replay (0: none) */
  struct v3d_2d
  {
    int file;				/* (0.17) the desktop's copies: its own file, -1 none */
    uint32_t cl_handle, cl_gpu, cl_bytes;
    uint8_t *cl_cpu;
    uint32_t scr_handle, scr_gpu;	/* the framestore, mapped for the GPU */
    uint64_t scr_pa;			/* its first byte (scr_gpu's) */
    uint32_t scr_bytes;
    uint32_t pending;			/* jobs left running (async), up to V3D_2D_SLOTS */
    uint32_t slot;			/* the next list's part of the buffer */
    uint32_t copies, scrolls, fills, tiles, busy, failed, waits;
    uint32_t us_build, us_submit, us_wait;	/* (0.19) where the time goes */
    uint64_t ns;			/* CPU time from submit to done */
  } twod;
  /* (0.31) DRM_IOCTL_RISCOS_PRESENT (v3d_present.c): its own file for the
     lists, the screen's mapping and the staging buffer UIF frames are
     untiled into; the jobs go on the presenting program's file */
#define V3D_PCTR_SLOTS 32		/* (0.45) the counters */
#define V3D_PCTR_EVENTS 87		/* V3D 4.2's events */
#define V3D_PRESENT_LOG 32
#define V3D_PRESENT_LOG_RECTS 4
  /* (0.45) the performance counters, counted for every job (a monitor:
     RISC3D reason 7): n events selected (0: none), the selecting task,
     each counter's last raw value and its 64-bit total since the select */
  struct
  {
    uint32_t n, owner;
    uint8_t ev[V3D_PCTR_SLOTS];
    uint32_t last[V3D_PCTR_SLOTS];
    uint64_t total[V3D_PCTR_SLOTS];
    uint64_t since_ns;
    uint32_t samples, pad;
  } pctr;
  struct v3d_present
  {
    int file;				/* -1: none yet */
    uint32_t cl_handle, cl_gpu;
    uint8_t *cl_cpu;
    uint32_t slot, at;			/* the part of the list buffer in use, and how far */
    struct v3d_fence slot_fence[V3D_PRESENT_SLOTS];	/* each part's last job */
    uint32_t scr_handle, scr_gpu, scr_bytes;
    uint64_t scr_pa;
    uint32_t stage_handle, stage_gpu, stage_bytes;
    uint32_t presents, rects, jobs, probes, refused, clipped_away, untiled;
    uint32_t direct, edges;		/* (0.37) UIF rectangles straight to the
					   screen; their edges untiled first */
    uint32_t code_handle, code_gpu;	/* (0.38) the scaling program */
    uint32_t scaled, scaled_rects;	/* (0.38) scaled presents, and their rectangles */
    /* (0.40) scaling drawn (bin and render jobs, v3d_draw_prog.h's
       shaders) instead of computed: the shaders, the binner's memory, the
       last draw's render job (the next one's bin job waits for it), and
       the rectangles drawn; draw: 1 to draw (the default), 0 to compute */
    uint32_t draw_code_handle, draw_code_gpu, bin_handle, bin_gpu, bin_bytes;
    struct v3d_fence draw_last;
    uint32_t drawn_rects;
    int draw;
    uint32_t draw_debug;		/* (0.40) variants for the Pi: see v3d_present.c */
    uint32_t grid_key[4];		/* (0.47) the grid's vertices written: bin buffer, w, h, cell */
    uint32_t last_error;
    /* (0.42) the last V3D_PRESENT_LOG presents, as asked, for
       *V3DRender presents: n counts them all, log[n % size] is the next */
    uint32_t log_n;
    struct v3d_present_log
    {
      uint32_t n, file, handle, flags, width, height, rect_count, result;
      struct drm_riscos_present_rect r[V3D_PRESENT_LOG_RECTS];
    } log[V3D_PRESENT_LOG];
  } present;
  /* (0.31) the screen PRESENT draws to, read afresh each call (the
     platform's; 0: PRESENT isn't offered, -ENOTTY) */
  int (*present_screen) (struct v3d_dev *v3d, struct v3d_screen *s);
};

/* Errors are Linux's errno values, negated. */
#define V3D_EPERM 1
#define V3D_ENOENT 2
#define V3D_EINTR 4
#define V3D_EIO 5
#define V3D_E2BIG 7
#define V3D_EAGAIN 11
#define V3D_ENOMEM 12
#define V3D_EFAULT 14
#define V3D_EBUSY 16
#define V3D_EINVAL 22
#define V3D_ENOSPC 28
#define V3D_ENOTTY 25
#define V3D_ETIME 62
#define V3D_EOPNOTSUPP 95
#define V3D_ETIMEDOUT 110		/* (0.62) RISC3D_Wait's */
#define V3D_ESTALE 116			/* (0.62) RISC3D_Present: the screen changed */

/* v3d_hw.c: the hardware (from Linux's v3d_drv.c, v3d_gem.c, v3d_mmu.c,
   v3d_irq.c and v3d_sched.c) */
int v3d_hw_probe (struct v3d_dev *v3d);	/* identify; 0 or -errno */
void v3d_init_hw_state (struct v3d_dev *v3d);
int v3d_mmu_set_page_table (struct v3d_dev *v3d);
int v3d_mmu_flush_all (struct v3d_dev *v3d);
void v3d_invalidate_caches (struct v3d_dev *v3d);
void v3d_clean_caches (struct v3d_dev *v3d);
void v3d_irq_enable (struct v3d_dev *v3d);
void v3d_irq_disable (struct v3d_dev *v3d);
int v3d_irq (struct v3d_dev *v3d);	/* the interrupt: 1 if it was ours */
void v3d_reset (struct v3d_dev *v3d);
void v3d_record_hang (struct v3d_dev *v3d, struct v3d_job *job);
void v3d_cancel_all (struct v3d_dev *v3d);	/* (0.10) every job ended, the GPU reset */
void v3d_end_file_jobs (struct v3d_dev *v3d, int f);	/* (0.66) one file's */
void v3d_end_bo_jobs (struct v3d_dev *v3d, int bo);	/* (0.66) those waiting that hold it */
/* (0.23) The OS is about to move physical pages (Service_PagesUnsafe):
   1 if any imported BO uses one of them, in which case no job starts
   until v3d_pages_safe, and the running ones have been waited for.
   pa: the pages' physical addresses. */
int v3d_pages_unsafe (struct v3d_dev *v3d, const uint64_t *pa, uint32_t n);
/* (Service_PagesSafe) they moved: imported BOs' pages at old[i] are now at
   new_[i]; their GPU page table entries follow, and jobs start again */
void v3d_pages_safe (struct v3d_dev *v3d, const uint64_t *old, const uint64_t *new_, uint32_t n);
void v3d_pages_moved (struct v3d_dev *v3d, const uint64_t *old, const uint64_t *new_, uint32_t n);	/* (0.60) */
void v3d_dump_hang (struct v3d_dev *v3d, struct v3d_job *job);

/* The dump of the first hung job (0.06), what *V3DDump saves: words.
   "V3DD" "UMP1", header words (V3D_DUMP_HEAD), the queue, the list
   start and end, the bin list start and end, qma, qms, qts, the number
   of BOs, the words of struct v3d_hang, then per BO (the job's, then
   its binner overflow BOs): GPU address, bytes, contents. */
#define V3D_DUMP_HEAD 12
void v3d_idle_sms (struct v3d_dev *v3d);
void v3d_power_off_sms (struct v3d_dev *v3d);
void v3d_run_job (struct v3d_dev *v3d, struct v3d_job *job);
int v3d_job_progressing (struct v3d_dev *v3d, struct v3d_job *job);
void v3d_overflow_supply (struct v3d_dev *v3d);
const char *v3d_axi_client (uint32_t id);
int v3d_mmu_insert_ptes (struct v3d_dev *v3d, int bo);	/* (0.66) -1: a page with no address */
void v3d_mmu_remove_ptes (struct v3d_dev *v3d, int bo);

/* v3d_sched.c: queues, fences, sync objects */
int v3d_fence_done (struct v3d_dev *v3d, struct v3d_fence f);
void v3d_pump (struct v3d_dev *v3d);	/* interrupts off */
void v3d_job_done (struct v3d_dev *v3d, int q, int failed);	/* interrupts off */
struct v3d_job *v3d_job_alloc (struct v3d_dev *v3d);
void v3d_push_job (struct v3d_dev *v3d, struct v3d_job *job);
void v3d_service (struct v3d_dev *v3d);	/* interrupts on, not in an interrupt */
void v3d_sleep_wake (struct v3d_dev *v3d, int file);
void v3d_sleep_deadlines (struct v3d_dev *v3d);
int v3d_wait_fences (struct v3d_dev *v3d, const struct v3d_fence *f, int n,
		     int all, int64_t deadline_ns, int *first);
/* (0.52) the same, for a wait a program asked for on its file: may ask
   the platform to run the program's other threads (plat_sleep), and
   then ends with -V3D_EINTR, to be asked again */
int v3d_wait_fences_file (struct v3d_dev *v3d, int file,
			  const struct v3d_fence *f, int n, int all,
			  int64_t deadline_ns, int *first);
int v3d_wait_fences_carry_on (struct v3d_dev *v3d, int file,
			      const struct v3d_fence *f, int n, int64_t deadline_ns);	/* (0.62) */
int v3d_idle (struct v3d_dev *v3d);
int v3d_bo_busy (struct v3d_dev *v3d, int bo);	/* (0.60) a job still uses it */
void v3d_gpu_reset_now (struct v3d_dev *v3d);
int64_t v3d_now_ns (void);

/* v3d_bo.c: buffers */
int v3d_bo_create (struct v3d_dev *v3d, uint32_t bytes, int *bo_out);
int v3d_bo_create_cached (struct v3d_dev *v3d, uint32_t bytes, int cached, int *bo_out);
uint32_t v3d_bo_align (uint32_t n);
int v3d_bo_import (struct v3d_dev *v3d, uintptr_t cpu, uint32_t bytes, int *bo_out);
int v3d_bo_import_phys (struct v3d_dev *v3d, uint64_t pa, uint32_t bytes, int *bo_out);

/* (0.31) DRM_IOCTL_RISCOS_PRESENT (v3d_present.c) */
struct drm_riscos_present;
int v3d_present (struct v3d_dev *v3d, int f, struct drm_riscos_present *args);
void v3d_present_stop (struct v3d_dev *v3d);	/* waits, closes its file */
void v3d_present_screen_going (struct v3d_dev *v3d);	/* (0.66) before a mode change */

void v3d_present_files_closed (struct v3d_dev *v3d);	/* (*V3DReset all) */
uint32_t v3d_present_rcl (uint8_t *cl, uint32_t cap, uint32_t tile_list,
			  uint32_t src, uint64_t load_g, uint32_t dst, uint64_t store_g,
			  uint32_t width, uint32_t height, uint32_t col0, uint32_t row0,
			  uint32_t rows);
/* the internal files (2D's, PRESENT's): no program's */
static inline int
v3d_internal_file (const struct v3d_dev *v3d, int f)
{
  return f == v3d->twod.file || f == v3d->present.file;
}
/* (0.31) a render job on file f's queue, from the core: the list at
   start..end, holding BOs bos[0..n-1] (indices, referenced here), after
   in_sync and earlier jobs on the BOs; its fence goes to out_sync and
   *fence */
int v3d_submit_render (struct v3d_dev *v3d, int f, uint32_t start, uint32_t end,
		       const uint16_t *bos, uint32_t n, uint32_t in_sync,
		       uint32_t out_sync, struct v3d_fence *fence);
/* (0.38) a compute job likewise (cfg as DRM_V3D_SUBMIT_CSD's); with
   clean, a cache-clean job after it carries the fences */
uint32_t v3d_f32_ratio (uint32_t a, uint32_t b);	/* (0.40) a / b as a float's bits */
int v3d_submit_draw (struct v3d_dev *v3d, int f, uint32_t bcl_start, uint32_t bcl_end,
		     uint32_t qma, uint32_t qms, uint32_t qts, uint32_t rcl_start, uint32_t rcl_end,
		     const uint16_t *bos, uint32_t n, uint32_t in_sync, uint32_t out_sync,
		     struct v3d_fence after, struct v3d_fence *fence);	/* (0.40) */
int v3d_submit_compute (struct v3d_dev *v3d, int f, const uint32_t cfg[7],
			const uint16_t *bos, uint32_t n, uint32_t in_sync,
			uint32_t out_sync, int clean, struct v3d_fence *fence);
int v3d_lookup_bo (struct v3d_dev *v3d, int f, uint32_t handle);	/* 0: none */
void v3d_signal_syncobj (struct v3d_dev *v3d, int f, uint32_t handle);	/* done now */

/* (0.17) the desktop's rectangle copies (v3d_2d.c) */
#define V3D_2D_COLS_DESCENDING 1u	/* tile order, for overlapping copies */
#define V3D_2D_ROWS_DESCENDING 2u
struct v3d_2d_copy
{
  uint32_t src, dst;			/* byte offsets from the mapped framestore's start */
  uint32_t stride;			/* bytes a row */
  uint32_t width, height;		/* pixels */
  uint32_t bytes_pp;			/* 4 (RGBA8) or 2 (BGR565) */
  uint32_t order;			/* V3D_2D_*_DESCENDING */
  int wait;				/* 0: leave it running (async) */
};
struct v3d_2d_fill
{
  uint32_t dst, stride, width, height, bytes_pp;
  uint32_t pixel;			/* the screen's pixel value (32 or 16 bits) */
  int wait;
};
#define V3D_2D_SLOTS 4u			/* lists in flight at once (async) */
int v3d_2d_start (struct v3d_dev *v3d);
void v3d_2d_stop (struct v3d_dev *v3d);
int v3d_2d_screen (struct v3d_dev *v3d, uint64_t pa, uint32_t bytes);
void v3d_2d_forget_screen (struct v3d_dev *v3d);
int v3d_2d_copy (struct v3d_dev *v3d, const struct v3d_2d_copy *c);
int v3d_2d_sync (struct v3d_dev *v3d);
int v3d_2d_fill (struct v3d_dev *v3d, const struct v3d_2d_fill *f);
uint32_t v3d_2d_copy_rcl (uint8_t *cl, uint32_t cap, uint32_t gpu_base, uint32_t tile_list,
			  uint32_t src, uint32_t dst, uint32_t stride,
			  uint32_t width, uint32_t height, uint32_t format, uint32_t order);
uint32_t v3d_2d_fill_rcl (uint8_t *cl, uint32_t cap, uint32_t tile_list, uint32_t dst,
			  uint32_t stride, uint32_t width, uint32_t height, uint32_t format,
			  uint32_t rgba);
uint32_t v3d_2d_rgba (uint32_t pixel, uint32_t bytes_pp);	/* the clear colour */
uint64_t v3d_bo_page_pa (struct v3d_dev *v3d, int bo, uint32_t i);
int v3d_bo_at (struct v3d_dev *v3d, uint32_t gpu);	/* the BO holding a GPU address, or 0 */
void v3d_bo_cpu_clean (struct v3d_dev *v3d, int bo);	/* before a job (0.11) */
void v3d_bo_cpu_clean_rows (struct v3d_dev *v3d, int bo, uint32_t off, uint32_t bytes,
			    uint32_t stride, uint32_t rows);	/* (0.66) part of it */
/* invalidates its stale BOs: (0.59) caller 1 from the file's own
   request (memory in the application slot too, if the program calling
   is the file's), 0 from anywhere (only memory every task sees, by
   address for every core) */
void v3d_file_caches (struct v3d_dev *v3d, int f, int caller);
void v3d_pub_sync (struct v3d_dev *v3d, int f, uint32_t h);	/* (0.59) */
void v3d_pub_bo (struct v3d_dev *v3d, int bo);
int v3d_page_used (struct v3d_dev *v3d, uint32_t page);
/* (0.11/0.13) the CPU's caches need looking after for this BO */
static inline int v3d_bo_cpu_cached (const struct v3d_bo *b)
{ return b->cached || (b->imported && !b->nocache); }
void v3d_bo_get (struct v3d_dev *v3d, int bo);
void v3d_bo_put (struct v3d_dev *v3d, int bo);	/* not with interrupts off */
/* (0.25) the page pool's pages back to RISC OS, down to `keep` */
void v3d_pool_trim (struct v3d_dev *v3d, uint32_t keep);
int v3d_programs_open (struct v3d_dev *v3d);
int v3d_pool_ahead_due (struct v3d_dev *v3d);
void v3d_pool_ahead (struct v3d_dev *v3d);
uint32_t v3d_pool_keep (struct v3d_dev *v3d);
uint32_t v3d_ahead_target (struct v3d_dev *v3d);
int v3d_reserve (struct v3d_dev *v3d, int f, struct drm_riscos_reserve *args);
/* (0.30) a free BO slot or a file's free handle, growing the table if
   need be (0 if none can be had); and a refusal counted and logged */
int v3d_bo_slot (struct v3d_dev *v3d);
uint32_t v3d_handle_slot (struct v3d_dev *v3d, int file);
enum { V3D_REFUSED_HANDLES, V3D_REFUSED_TABLE, V3D_REFUSED_SPACE, V3D_REFUSED_MEMORY };
void v3d_bo_refused (struct v3d_dev *v3d, int why, uint64_t bytes);	/* other than the desktop's 2D */
#define V3D_POOL_DEFAULT 4096u		/* pages: 16 MB */
#define V3D_RESERVE_DEFAULT 2048u	/* (0.48) pages claimed ahead: 8 MB */
#define V3D_RESERVE_NONE 0xFFFFFFFFu	/* (*V3DRender pool <MB> reserve 0) */
#define V3D_AHEAD_CHUNK 64u		/* (0.48) pages a chunk (about 7 ms of claims) */
#define V3D_AHEAD_IDLE_CS 5u		/* (0.48) no call for this long: claim a chunk */
int v3d_bo_init (struct v3d_dev *v3d);
void v3d_bo_fini (struct v3d_dev *v3d);
static inline uint32_t v3d_bo_offset (struct v3d_dev *v3d, int bo)
{ return v3d->bos[bo].first << V3D_MMU_PAGE_SHIFT; }
/* (0.39) the CPU address of the area's page p (0 if its segment isn't made) */
static inline uint8_t *v3d_page_cpu (struct v3d_dev *v3d, uint32_t p)
{
  if (!v3d->seg_shift)
    return v3d->area + ((uintptr_t) p << V3D_MMU_PAGE_SHIFT);
  uint8_t *b = v3d->seg_base[p >> v3d->seg_shift];
  return b ? b + ((uintptr_t) (p & ((1u << v3d->seg_shift) - 1)) << V3D_MMU_PAGE_SHIFT) : 0;
}
static inline void *v3d_bo_cpu (struct v3d_dev *v3d, int bo)
{
  return v3d->bos[bo].imported ? (void *) v3d->bos[bo].cpu
    : v3d_page_cpu (v3d, v3d->bos[bo].first);
}
void v3d_area_shrink (struct v3d_dev *v3d);	/* (0.39) empty segments back */
uint32_t v3d_area_made_pages (struct v3d_dev *v3d);	/* (0.39) in made segments */

/* v3d_ioctl.c: the request interface */
int v3d_init (struct v3d_dev *v3d);	/* after the platform's power-on */
void v3d_fini (struct v3d_dev *v3d);
int v3d_open (struct v3d_dev *v3d, uint32_t owner);	/* -> file, or -errno */
void v3d_close (struct v3d_dev *v3d, int file);
int v3d_ioctl (struct v3d_dev *v3d, int file, uint32_t request, void *arg);
int v3d_file_valid (struct v3d_dev *v3d, int file);

/* (0.45) performance counters (v3d_hw.c) */
int v3d_pctr_select (struct v3d_dev *v3d, const uint32_t *ev, uint32_t n, uint32_t owner);
void v3d_pctr_sample (struct v3d_dev *v3d);
void v3d_pctr_program (struct v3d_dev *v3d);
#include "v3d_plat.h"
#endif
