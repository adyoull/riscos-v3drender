/* module.c: V3DRender, the RISC OS module.

   SWIs (chunk &5AFC0, allocated 18 Nov 2026; 0.15 and before: &C3D40):
     V3DRender_Info   -> r0 = version * 100, r1 = V3D version (42),
			 r2 = HUB_IDENT1, r3 = clock (Hz), r4 = buffer
			 memory (bytes), r5 = of which in use, r6 = files
			 open, r7 -> the DRM driver's name ("v3d"),
			 r8 -> the statistics (struct v3d_stats in
			 core/v3d.h: words, read only, for tests)
     V3DRender_Open   r0 = flags (0) -> r0 = file (from 1)
     V3DRender_Close  r0 = file
     V3DRender_Ioctl  r0 = file, r1 = request, r2 -> its structure
			 -> r0 = 0, or a Linux errno negated (no error is
			 raised for those: libdrm gives them to Mesa)
     V3DRender_Reset  resets the GPU (jobs running are lost)

   A file is what Linux calls an open DRM file: its own BO handles and
   sync objects. Files are closed when the Wimp task that opened them
   ends, and RISC3D's contexts on this driver are files too.

   RISC3D: the module registers as a driver of the "DRM device" kind
   (RISC3D_Register r4 bit 0): a context is a file here, and the
   program's Mesa (its v3d driver, through libdrm) sends the work
   straight to V3DRender_Ioctl, without RISC3D's command stream.

   The interrupt handling follows Rob Heaton's V3DDriver
   (github.com/robheaton/riscos-v3d, GPL-2.0-or-later, v3d_irq.c):
   device 10 claimed with the module's private word as r12, and
   HAL_IRQClear found once with OS_Hardware 1 and called directly from
   the handler with its static base, not as a SWI; so does the refusal
   to load beside V3DDriver. (0.26) Keeping RISC OS memory calls out of
   GraphicsV (v3d_later, callback_c) follows a finding in his
   development log: they froze V3DDriver with the Task Manager open.

   SPDX-License-Identifier: GPL-2.0-or-later
   Copyright (c) 2026 Andrew Youll; the work it follows (C) 2026 Rob
   Heaton */
#include "cmodule.h"
#include "v3d.h"
#include "v3d_regs.h"
#include "r3d_stats.h"		/* (0.44) RISC3D's, MIT */
#include "plat_pi4.h"
#include "twod.h"

#define VERSION 66		/* 0.66 */
#define SWI_BASE 0x5AFC0
#ifndef OS_SetVarVal
#define OS_SetVarVal		0x24
#endif
#define OS_ClaimDeviceVector	0x4B
#define OS_ReleaseDeviceVector	0x4C
#define OS_AddCallBack		0x54
#define OS_CallEvery		0x3C	/* (0.48) */
#define OS_RemoveTickerEvent	0x3D
#define OS_RemoveCallBack	0x5F
#define OS_UpCall		0x33	/* (0.52) */
#define OS_SetCallBack		0x1B
#define Wimp_ReadSysInfo	0x400F2
#define OS_SWINumberFromString	0x39
#define OS_Args			0x09
#define OS_GBPB			0x0C
#define OS_Find			0x0D
#define OS_ReadMonotonicTime	0x42
#ifndef OS_Memory
#define OS_Memory		0x68
#endif
#define IRQ_DEVICE 10				/* iDev_GPU_VC3D */
#define HAL_IRQEnable 1
#define HAL_IRQDisable 2
#define HAL_IRQClear 3

void irq_entry (void);
void driver_entry (void);
void call_hal (unsigned arg, void *routine, unsigned sb);
const char *v3d_axi_client (uint32_t id);

static struct v3d_dev *dev;
static int inited;			/* (0.24) v3d_init succeeded */
static int twod_wanted;			/* (0.17) 2D at load: TWOD_* */
static void *private_word;
/* (0.27) the start-up log and the diagnostic load options */
static char log_path[200];
static int no_irq, no_risc3d;			/* (0.27) NoIRQ, NoRISC3D */
static int early;				/* (0.35) Early: the GPU's memory at load */
static oserror *gpu_up (void);
static volatile int first_irq, first_irq_due;
static volatile uint32_t first_core_sts, first_hub_sts, first_active;	/* (0.34) */
static void log_text (const char *text);
static char *put_str (char *b, char *end, const char *s);
static char *put_dec (char *b, char *end, uint32_t v);
static char *put_hex (char *b, char *end, uint32_t v);
/* (0.33) after start-up, each kind of event is logged the first time it
   happens, so a machine that stops later in its boot (Chris Hughes's CM4)
   shows how far it got; never in page-moving service calls */
static uint32_t logged_once;
/* (0.62) the screen a file last presented to or probed (RISC3D 0.17's
   -ESTALE): the framestore, its bank, size, format and line length.
   0: none yet. */
static uint32_t screen_seen[V3D_MAX_FILES];
/* (0.64) each file's YUV scratch BO (its handle) and size */
static uint32_t yuv_scratch[V3D_MAX_FILES];	/* the scratch BO's handle in the file */
static uint32_t yuv_scratch_bytes[V3D_MAX_FILES];
static uint16_t yuv_scratch_bo[V3D_MAX_FILES];	/* (0.66) which BO it was: the program could close it */

static void
log_once (uint32_t bit, const char *text)
{
  if (logged_once & bit)
    return;
  logged_once |= bit;
  log_text (text);
}
static uint32_t div32 (uint32_t a, uint32_t b);
/* (0.42) a signed number */
static void
write_sdec (int32_t v)
{
  if (v < 0)
    write0 ("-"), v = -v;
  write_dec ((uint32_t) v);
}

/* (0.42) *V3DRender presents: the last presents asked for, oldest first:
   the program's file, the source's handle, size and flags, how many
   rectangles and the first four (destination, size, source), and the
   result (0, or a negative errno) */
static void
show_presents (void)
{
  const struct v3d_present *p = &dev->present;
  uint32_t n = p->log_n, first = n > V3D_PRESENT_LOG ? n - V3D_PRESENT_LOG : 0;
  write0 ("Presents asked for: ");
  write_dec (n);
  write0 (" (the last ");
  write_dec (n - first);
  write0 (", oldest first)");
  newline ();
  for (uint32_t k = first; k < n; k++)
    {
      const struct v3d_present_log *l = &p->log[k % V3D_PRESENT_LOG];
      write0 ("  ");
      write_dec (l->n);
      write0 (": file ");
      write_dec (l->file + 1);		/* (as V3DRender_Open gave it) */
      write0 (", handle ");
      write_dec (l->handle);
      write0 (", ");
      write_dec (l->width);
      write0 ("x");
      write_dec (l->height);
      write0 (", flags ");
      write_dec (l->flags);
      write0 (", result ");
      write_sdec ((int32_t) l->result);
      write0 (", ");
      write_dec (l->rect_count);
      write0 (l->rect_count == 1 ? " rectangle" : " rectangles");
      for (uint32_t i = 0; i < V3D_PRESENT_LOG_RECTS && i < l->rect_count; i++)
	{
	  write0 (i ? "; " : ": ");
	  write_sdec (l->r[i].width);
	  write0 ("x");
	  write_sdec (l->r[i].height);
	  write0 (" at ");
	  write_sdec (l->r[i].dst_x);
	  write0 (",");
	  write_sdec (l->r[i].dst_y);
	  write0 (" from ");
	  write_sdec (l->r[i].src_x);
	  write0 (",");
	  write_sdec (l->r[i].src_y);
	}
      newline ();
    }
}

/* (0.42) GET_THROTTLED's four bits, by name (no table: unrelocated) */
static void
throttle_bits (uint32_t b)
{
  if (!(b & 15))
    write0 (" none");
  if (b & 1)
    write0 (" under-voltage");
  if (b & 2)
    write0 (" ARM clock capped");
  if (b & 4)
    write0 (" throttled");
  if (b & 8)
    write0 (" soft temperature limit");
}
/* (0.41, finding YSFlight's lock-up on 0.40) *V3DRender trace on|off:
   page claims and a line every 2048 ioctls go to the log (V3DRender$Log
   or the Log option), each written and closed at once so the last line
   survives a lock-up. Never from interrupts or page-moving services
   (claims don't happen there). */
static int trace_on;
static uint32_t trace_ioctls;
void
pi4_trace (const char *what, uint32_t a, uint32_t b)
{
  if (!trace_on || !log_path[0])
    return;
  char buf[120], *e = buf + sizeof buf - 1, *p = buf;
  p = put_str (p, e, what);
  p = put_str (p, e, " ");
  p = put_dec (p, e, a);
  p = put_str (p, e, " ");
  p = put_dec (p, e, b);
  *p = 0;
  log_text (buf);
}

/* (0.26) the driver's memory work that couldn't be done inside a
   GraphicsV call (v3d->page_work_due), done from a transient callback,
   when RISC OS next leaves SVC mode */
extern void callback_entry (void);
static int callback_pending;
/* (0.66) one at a time, asked and noted with interrupts off: two could be
   added (the interrupt's between them), and only one was removed when
   V3DRender was killed */
static int
add_callback (void)
{
  unsigned s = plat_irq_off ();
  if (!callback_pending)
    {
      regs r = {{ (unsigned) callback_entry, (unsigned) private_word }};
      callback_pending = !swix_regs (OS_AddCallBack, &r);
    }
  int ok = callback_pending;
  plat_irq_restore (s);
  return ok;
}
/* (0.48) the reserve: a ticker every 5 cs asks for a callback when a
   chunk of pages is due to be claimed ahead (v3d_pool_ahead_due: no
   program has called for a while); the callback claims it */
extern void tick_entry (void);
static int ticker_on;
static volatile int ahead_due;

void
callback_c (void)
{
  callback_pending = 0;
  if (first_irq_due)
    {
      first_irq_due = 0;
      /* (0.27; 0.34 with what it was for) */
      char buf[96], *b = buf, *end = buf + sizeof buf - 1;
      b = put_str (b, end, "first GPU interrupt: core ");
      b = put_hex (b, end, first_core_sts);
      b = put_str (b, end, ", hub ");
      b = put_hex (b, end, first_hub_sts);
      b = put_str (b, end, first_active ? ", a job running" : ", no job running");
      *b = 0;
      log_text (buf);
    }
  if (dev && inited && !dev->no_page_ops)
    {
      v3d_service (dev);
      if (ahead_due)
	{
	  ahead_due = 0;
	  v3d_pool_ahead (dev);		/* (0.48) */
	}
    }
}

/* (0.48) the ticker (from tick_entry: SVC mode, interrupts off) */
void
tick_c (void)
{
  if (dev && inited && dev->sleepers)
    v3d_sleep_deadlines (dev);		/* (0.52) */
  if (!dev || !inited || callback_pending || ahead_due || !v3d_pool_ahead_due (dev))
    return;
  if (add_callback ())
    ahead_due = 1;
}

/* (0.56) 64-bit by 32-bit division without libgcc (no __aeabi_uldivmod
   in this freestanding module) */
static uint64_t
div64 (uint64_t n, uint32_t d)
{
  uint64_t q = 0, r = 0;
  if (!d)
    return 0;
  for (int i = 63; i >= 0; i--)
    {
      r = (r << 1) | ((n >> i) & 1);
      if (r >= d)
	{
	  r -= d;
	  q |= (uint64_t) 1 << i;
	}
    }
  return q;
}

static void
req_name (int k)
{
  switch (k)			/* a switch: no tables of pointers here */
    {
    case V3D_REQ_SUBMIT_CL: write0 ("SUBMIT_CL     "); break;
    case V3D_REQ_WAIT_BO: write0 ("WAIT_BO       "); break;
    case V3D_REQ_CREATE_BO: write0 ("CREATE_BO     "); break;
    case V3D_REQ_MMAP_BO: write0 ("MMAP_BO       "); break;
    case V3D_REQ_GET_PARAM: write0 ("GET_PARAM     "); break;
    case V3D_REQ_GET_BO_OFFSET: write0 ("GET_BO_OFFSET "); break;
    case V3D_REQ_SUBMIT_TFU: write0 ("SUBMIT_TFU    "); break;
    case V3D_REQ_SUBMIT_CSD: write0 ("SUBMIT_CSD    "); break;
    case V3D_REQ_GEM_CLOSE: write0 ("GEM_CLOSE     "); break;
    case V3D_REQ_SYNCOBJ_WAIT: write0 ("SYNCOBJ_WAIT  "); break;
    case V3D_REQ_SYNCOBJ: write0 ("SYNCOBJ_other "); break;
    case V3D_REQ_SYNC_FILE: write0 ("SYNC_FILE     "); break;
    case V3D_REQ_IMPORT: write0 ("IMPORT_MEMORY "); break;
    case V3D_REQ_PRESENT: write0 ("PRESENT       "); break;
    case V3D_REQ_RESERVE: write0 ("RESERVE       "); break;
    default: write0 ("other         "); break;
    }
}

/* tenths of a millisecond from ns, as "12.3" */
static void
write_ms (uint64_t ns)
{
  uint64_t t = div64 (ns, 100000);
  write_dec ((unsigned) div64 (t, 10));
  write0 (".");
  write_dec ((unsigned) (t - div64 (t, 10) * 10));
}

/* (0.57) the GPU's busy time since load or `requests zero` */
static uint64_t req_zero_ns, req_zero_busy[V3D_NQ], req_zero_gpu;

static void
requests_zero (void)
{
  req_zero_ns = plat_time_ns ();
  for (int q = 0; q < V3D_NQ; q++)
    req_zero_busy[q] = dev->stats.busy_ns[q];
  req_zero_gpu = dev->stats.gpu_busy_ns;
}

static void
write_pct (uint64_t part, uint64_t whole)
{
  if (whole < 1000000)
    whole = 1000000;
  write_dec ((unsigned) div64 (div64 (part, 1000) * 100, (uint32_t) div64 (whole, 1000)));
  write0 ("%");
}

/* (0.56) *V3DRender requests [zero]: programs' requests by kind */
static void
show_requests (void)
{
  struct v3d_stats *st = &dev->stats;
  /* (0.57) how busy the GPU was over the same time */
  {
    uint64_t now = plat_time_ns ();
    unsigned irq = plat_irq_off ();
    uint64_t gpu = st->gpu_busy_ns + (dev->busy_since ? now - dev->busy_since : 0);
    plat_irq_restore (irq);
    uint64_t span = now - req_zero_ns;
    write0 ("GPU busy (any engine): ");
    write_ms (gpu - req_zero_gpu);
    write0 (" ms of ");
    write_ms (span);
    write0 (" ms, ");
    write_pct (gpu - req_zero_gpu, span);
    write0 ("; bin ");
    write_ms (st->busy_ns[V3D_BIN] - req_zero_busy[V3D_BIN]);
    write0 (", render ");
    write_ms (st->busy_ns[V3D_RENDER] - req_zero_busy[V3D_RENDER]);
    write0 (" (");
    write_pct (st->busy_ns[V3D_RENDER] - req_zero_busy[V3D_RENDER], span);
    write0 ("), TFU ");
    write_ms (st->busy_ns[V3D_TFU] - req_zero_busy[V3D_TFU]);
    write0 (", compute ");
    write_ms (st->busy_ns[V3D_CSD] - req_zero_busy[V3D_CSD]);
    write0 (" ms");
    newline ();
  }
  write0 ("Requests from programs since load (or zero): calls, ms in V3DRender, of which waiting for the GPU, us each");
  newline ();
  for (int k = 0; k < V3D_REQS; k++)
    if (st->req_calls[k])
      {
	write0 ("  ");
	req_name (k);
	write_dec (st->req_calls[k]);
	write0 (" calls, ");
	write_ms (st->req_ns[k]);
	write0 (" ms (waiting ");
	write_ms (st->req_wait_ns[k]);
	write0 (" ms), ");
	write_dec ((unsigned) div64 (div64 (st->req_ns[k], 1000), st->req_calls[k]));
	write0 (" us each");
	newline ();
      }
  write0 ("  GPU waits that made OS_UpCall 6: ");
  write_dec (st->sleeps_asked);
  write0 (", claimed ");
  write_dec (st->sleeps_claimed);
  write0 ("; waits inside them (MWC serving) ended with EINTR: ");
  write_dec (st->nested_eintr);		/* (0.58) */
  newline ();
  write0 ("  RISC3D_Wait not done when asked: ");	/* (0.62) */
  write_dec (st->risc3d_waits);
  write0 (", timed out ");
  write_dec (st->risc3d_wait_timeouts);
  write0 ("; presents given -ESTALE (the screen changed): ");
  write_dec (st->stale_presents);
  newline ();
  write0 ("  RISC3D_CPURead: ");		/* (0.63) */
  write_dec (st->cpu_reads);
  write0 (" calls, ");
  write_dec (st->cpu_read_kb);
  write0 (" KB invalidated");
  newline ();
  /* (0.59) */
  uint32_t pubs = 0;
  for (int f = 0; f < V3D_MAX_FILES; f++)
    pubs += dev->files[f].used && dev->files[f].pub_on;
  write0 ("Published fences: ");
  write_dec (pubs);
  write0 (pubs == 1 ? " file; " : " files; ");
  write0 ("done[] held for cache work ");
  write_dec (st->pub_held);
  write0 (" times, buffers invalidated for every core ");
  write_dec (st->pub_shared_invals);
  newline ();
}

/* (0.52) sleeping waits: *V3DRender sleep on|off (off by default:
   a program on a !MesaLibs before 27test11 doesn't ask again after
   EINTR). (0.53) also RISC3D reason 8's key "sleep" (0/1, -1 the
   default: off) */
static int sleep_wanted, set_sleep = -1;

static void
sleep_setting (int v)
{
  set_sleep = v;
  sleep_wanted = v > 0;
  if (dev && inited)
    {
      dev->sleep_on = sleep_wanted;
      if (!sleep_wanted)
	{
	  unsigned st = plat_irq_off ();
	  v3d_sleep_wake (dev, -1);
	  plat_irq_restore (st);
	}
    }
}

int
plat_sleep (volatile uint32_t *word, int ends)
{
  /* UpCall_Sleep, r1 the poll word; (0.56) r2 "V3DR" (&52443356): it's
     V3DRender's GPU wait (MWC serves forwarded SWIs inside it, UnixLib
     claims only these for its workers); r3 1 if a claim ends the
     request with EINTR (sleep on), 0 if the wait just carries on */
  regs r = {{ 6, (unsigned) word, 0x52443356u, (unsigned) ends }};
  if (swix_regs (OS_UpCall, &r))
    return 0;
  return r.r[0] == 0;			/* claimed */
}

/* (from the interrupt too: irq_c runs in SVC mode, 0.34) */
void
plat_wake (void)
{
  regs r = {{ 0 }};
  swix_regs (OS_SetCallBack, &r);
}

void
v3d_later (void)
{
  /* (0.59) or done[] waits for cache work */
  if (!dev || !(dev->page_work_due || dev->pub_due))
    return;
  add_callback ();
}
static void *hal_irqclear;
static unsigned hal_sb;
static int vector_claimed, registered, mapped_up, clock_raised;
static uint32_t clock_before;

ERROR_BLOCK (err_swi, 0x1E6, "SWI value out of range for module V3DRender");
ERROR_BLOCK (err_file, 0x823E00, "Not a V3DRender file");
ERROR_BLOCK (err_notpi4, 0x823E01, "V3DRender needs a Raspberry Pi 4, Pi 400 or Compute Module 4");
ERROR_BLOCK (err_v3ddriver, 0x823E02, "V3DDriver is loaded: V3DRender can't share the GPU with it (*RMKill V3DDriver first)");
ERROR_BLOCK (err_nogpu, 0x823E03, "The GPU didn't answer as a V3D 4.2");
ERROR_BLOCK (err_files, 0x823E04, "Too many V3DRender files are open");
ERROR_BLOCK (err_mem, 0x823E05, "Not enough memory for V3DRender");
ERROR_BLOCK (err_syntax, 0x823E0B, "Syntax: *V3DRender [2D on|async|off]");
ERROR_BLOCK (err_2d, 0x823E0C, "V3DRender couldn't start the desktop's 2D on the GPU");
ERROR_BLOCK (err_2dmode, 0x823E0D, "RISC3D asked for a desktop 2D state V3DRender doesn't know");
ERROR_BLOCK (err_pctr_event, 0x823E0E, "There's no GPU performance counter event of that number");
ERROR_BLOCK (err_setting_key, 0x823E10, "V3DRender has no setting of that name (keep, ahead)");
ERROR_BLOCK (err_setting_range, 0x823E11, "That value is outside the setting's range");
ERROR_BLOCK (err_pctr_select, 0x823E0F, "Up to 32 GPU performance counter events can be counted, each one V3DRender knows");
ERROR_BLOCK (err_sync, 0x823E06, "V3DRender takes its work through V3DRender_Ioctl, not RISC3D_Sync");

static unsigned
this_task (void)
{
  regs r = {{ 5 }};
  return swix_regs (Wimp_ReadSysInfo, &r) ? 0 : r.r[0];
}

/* (0.59) from the core: v3d_service again soon (a callback) */
void
plat_later (void)
{
  v3d_later ();
}

/* (0.59) the program that opened file f is the one running now: its
   application slot is the one mapped */
int
plat_file_is_caller (struct v3d_dev *v3d, int f)
{
  return this_task () == v3d->files[f].owner;
}

static oserror *
hal (unsigned entry)
{
  regs r = {{ IRQ_DEVICE, 0, 0, 0, 0, 0, 0, 0, 0, entry }};
  return swix_regs (OS_Hardware, &r);
}


/* the interrupt (from irq_entry) */
void
irq_c (void)
{
  if (!first_irq && log_path[0])
    {
      /* (0.27) noted in the log, from a callback (no files in here) */
      first_irq = 1;
      first_irq_due = 1;
      if (dev && inited)
	{
	  first_core_sts = v3d_rd (dev, V3D_BANK_CORE0, V3D_CTL_INT_STS);
	  first_hub_sts = v3d_rd (dev, V3D_BANK_HUB, V3D_HUB_INT_STS);
	  first_active = 0;
	  for (int q = 0; q < V3D_HW_QUEUES; q++)
	    first_active |= dev->active[q] != 0;
	}
      add_callback ();
    }
  if (dev && inited)
    {
      v3d_irq (dev);
      /* (0.39) the binner took overflow memory: top the pool up from a
	 callback, not at the next SWI (David Sharp's resets in Doom 3's
	 level loads, when the program makes no calls for a while) */
      if (dev->page_work_due || dev->pub_due)
	v3d_later ();			/* (0.59) pub_due too */
    }
  if (hal_irqclear)
    call_hal (IRQ_DEVICE, hal_irqclear, hal_sb);
}

/* (0.22) why the screen can't be used, as text (a switch: the module
   isn't relocated, so no tables of pointers) */
static const char *
twod_why_text (uint32_t why)
{
  switch (why)
    {
    case 1: return "VDU variables unreadable";
    case 2: return "screen not 16 or 32bpp";
    case 3: return "screen geometry inconsistent";
    case 4: return "no framestore from GraphicsV 9";
    case 5: return "VDU and display banks differ";
    case 6: return "framestore not mappable";
    case 7: return "screen cached by the CPU";
    }
  return "?";
}

/* (0.12) BO pages (not imported ones) above and below 1 GB, and in
   1 MB and 64 KB GPU MMU entries */
static void
count_pages (uint32_t *high, uint32_t *low, uint32_t *big, uint32_t *super)
{
  *high = *low = *big = *super = 0;
  for (int bo = 1; bo < (int) dev->nbos; bo++)
    {
      struct v3d_bo *b = &dev->bos[bo];
      if (!b->used || b->imported)
	continue;
      for (uint32_t i = 0; i < b->npages; i++)
	{
	  uint32_t pte = dev->pt[b->first + i];
	  if (!(pte & (1u << 28)))
	    continue;
	  if ((pte & 0x0FFFFFFFu) >= 0x40000u)	/* page frame of 1 GB */
	    (*high)++;
	  else
	    (*low)++;
	  *super += (pte >> 31) & 1;		/* (0.13) in 1 MB entries */
	  *big += (pte >> 30) & 1;		/* and 64 KB ones */
	}
    }
}

/* (0.20) RISC3D's reason 4, "hardware": lines of label TAB value LF,
   for Configure's RISC3D window (RISC3D 0.09, DRIVER-GUIDE §5) */
struct text
{
  char *p, *end;
  uint32_t need;
};

static void
tput (struct text *t, const char *s)
{
  for (; *s; s++)
    {
      if (t->p < t->end)
	*t->p++ = *s;
      t->need++;
    }
}

static void
tdec (struct text *t, uint32_t v)
{
  char n[12];
  int i = 11;
  n[i] = 0;
  do
    {
      n[--i] = (char) ('0' + v % 10);
      v /= 10;
    }
  while (v && i);
  tput (t, n + i);
}

/* (0.29) Z-layer complex overlays: BCMVideo makes VideoOverlay's
   overlays Z-Order (in firmware layers behind the desktop, seen through
   its alpha) when the desktop mode is 32bpp with alpha, and it offers
   such modes only when config.txt has framebuffer_ignore_alpha=0.
   0 not this kind of mode (not 32bpp RGB), 1 on, 2 off but an alpha
   mode is available, 3 off: needs framebuffer_ignore_alpha=0 and a
   restart. */
#define OS_ReadModeVariable	0x35
#define OS_CheckModeValid	0x3F
#define MODEFLAG_ALPHA		0x8000
#define MODEFLAG_FAMILY		0x3000

static int
overlay_state (void)
{
  uint32_t v[5];
  static const unsigned vars[5] = { 9, 0, 11, 12, 3 };	/* Log2BPP, ModeFlags, X/YWindLimit, NColour */
  for (int i = 0; i < 5; i++)
    {
      regs r = {{ 0xFFFFFFFF, vars[i] }};
      if (swix_regs (OS_ReadModeVariable, &r))
	return 0;
      v[i] = r.r[2];
    }
  if (v[0] != 5 || (v[1] & MODEFLAG_FAMILY))
    return 0;
  if (v[1] & MODEFLAG_ALPHA)
    return 1;
  uint32_t sel[10] = { 1, v[2] + 1, v[3] + 1, 5, 0xFFFFFFFF,
		       0, v[1] | MODEFLAG_ALPHA, 3, v[4], 0xFFFFFFFF };
  regs c = {{ (unsigned) sel }};
  if (swix_regs (OS_CheckModeValid, &c) || (int) c.r[0] < 0)
    return 3;
  return 2;
}

static void
hardware_text (char *buf, uint32_t size, uint32_t *need)
{
  struct text t = { buf, buf + (size ? size - 1 : 0), 0 };
  tput (&t, "GPU\tV3D ");
  tdec (&t, (unsigned) dev->ver / 10);
  tput (&t, ".");
  tdec (&t, (unsigned) dev->ver % 10);
  tput (&t, ", revision ");
  tdec (&t, (unsigned) dev->rev);
  tput (&t, " (the Pi 4's VideoCore VI)\n");
  uint32_t hz = 0, max = 0;
  if (!pi4_clock (&hz, &max))
    {
      tput (&t, "Clock\t");
      tdec (&t, hz / 1000000);
      tput (&t, " MHz now (up to ");
      tdec (&t, max / 1000000);
      tput (&t, " MHz, raised while programs draw)\n");
    }
  uint32_t high, low, big, super;
  count_pages (&high, &low, &big, &super);
  tput (&t, "GPU memory\t");
  if (!inited)
    {
      /* (0.35) */
      tput (&t, "none yet: taken when a program first uses the GPU (up to ");
      tdec (&t, pi4_area_mb);
      tput (&t, " MB)\n");
      goto memory_done;
    }
  tdec (&t, dev->pages_used * 4);
  tput (&t, " KB in use");
  if (!low)
    tput (&t, ", all above 1 GB");
  else
    {
      tput (&t, " (");
      tdec (&t, low * 4);
      tput (&t, " KB below 1 GB)");
    }
  if (dev->pool_pages)
    {
      tput (&t, ", ");
      tdec (&t, dev->pool_pages * 4);
      tput (&t, " KB kept for reuse");
    }
  tput (&t, ", of up to ");
  tdec (&t, dev->area_pages / 256);
  tput (&t, " MB\n");
memory_done:
  tput (&t, "Largest image\t4096 x 4096 (textures and render targets)\n");
  tput (&t, "Desktop 2D\t");
  tput (&t, twod.mode == TWOD_OFF ? "off (*V3DRender 2D on)" : twod.mode == TWOD_ASYNC
	? "on, not waited for" : "on: window moves, scrolls and fills on the GPU");
  tput (&t, "\n");
  switch (overlay_state ())		/* (0.29) */
    {
    case 0:
      tput (&t, "Z-layer complex overlays\toff: needs a 16 million colour desktop\n");
      break;
    case 1:
      tput (&t, "Z-layer complex overlays\ton: video overlays behind the desktop, under its windows and menus\n");
      break;
    case 2:
      tput (&t, "Z-layer complex overlays\toff: available in this mode's alpha form (C16M LABGR)\n");
      break;
    case 3:
      tput (&t, "Z-layer complex overlays\toff: needs framebuffer_ignore_alpha=0 in config.txt and a restart\n");
      break;
    }
  if (size)
    *t.p = 0;
  *need = t.need + 1;
}

/* ---- RISC3D ---- */

/* (0.16) RISC3D_Register is found by name: RISC3D's chunk moved from
   the provisional &C3D00 to its allocated &5AF80, and either RISC3D may
   be loaded. The number used to register is kept for deregistering. */
static unsigned risc3d_register;

static void
register_risc3d (void)
{
  if (registered)
    return;
  regs n = {{ 0, (unsigned) "RISC3D_Register" }};
  if (swix_regs (OS_SWINumberFromString, &n))
    return;				/* RISC3D isn't loaded */
  risc3d_register = n.r[0];
  /* flags: bit 0 a DRM device; (0.20) bit 3 answers reason 4, hardware */
  regs r = {{ 0, (unsigned) driver_entry, 0, (unsigned) "V3DRender (the Pi 4's GPU)",
	      1 | 8 | 16 | 32 | 64 | 128 | 256 | 512 | 1024, SWI_BASE + 3, (unsigned) "v3d" }};	/* (0.44) bit 5: reason 6; (0.45) bit 6: 7; (0.51) bit 7: 8; (0.61) bit 8: 9-11; (0.62) bit 9: 12-14; (0.63) bit 10: 15 */
  log_once (1u << 0, "registering with RISC3D");
  registered = !swix_regs (risc3d_register, &r);
  log_once (1u << 1, registered ? "registered with RISC3D" : "RISC3D refused the registration");
}

static void
deregister_risc3d (void)
{
  if (!registered)
    return;
  regs r = {{ 1, (unsigned) driver_entry, 0 }};
  swix_regs (risc3d_register, &r);
  registered = 0;
}

static oserror *
file_open (unsigned *handle)
{
  if (!(logged_once & (1u << 6)) && dev)
    {
      /* (0.34) with how many interrupts came before it (none expected) */
      char buf[96], *b = buf, *end = buf + sizeof buf - 1;
      b = put_str (b, end, "first program opening the GPU; interrupts so far ");
      b = put_dec (b, end, dev->stats.irqs);
      b = put_str (b, end, ", with nothing to do ");
      b = put_dec (b, end, dev->stats.irqs_empty);
      *b = 0;
      log_once (1u << 6, buf);
    }
  oserror *e = gpu_up ();		/* (0.35) the first use */
  if (e)
    return e;
  v3d_service (dev);
  int f = v3d_open (dev, this_task ());
  if (f < 0)
    return f == -V3D_ENOMEM ? ERR (err_mem) : ERR (err_files);
  /* full speed while anything is open (Linux raises the clock while
     jobs run, and lowers it after a while idle) */
  if (!clock_raised && v3d_idle (dev))
    {
      uint32_t now;
      if (!pi4_clock (&clock_before, 0) && !pi4_set_clock (0, &now))
	clock_raised = 1;
    }
  screen_seen[f] = 0;			/* (0.62) */
  yuv_scratch[f] = yuv_scratch_bytes[f] = 0;	/* (0.64) */
  *handle = (unsigned) f + 1;
  return 0;
}

static void
file_close (int f)
{
  if (f >= 0 && f < V3D_MAX_FILES)
    {
      screen_seen[f] = 0;		/* (0.62) */
      yuv_scratch[f] = yuv_scratch_bytes[f] = 0;	/* (0.64) freed with the file's BOs */
    }
  v3d_close (dev, f);
  for (int i = 0; i < V3D_MAX_FILES; i++)
    if (dev->files[i].used && !v3d_internal_file (dev, i))
      return;
  if (clock_raised && clock_before && v3d_idle (dev))
    {
      uint32_t now;
      pi4_set_clock (clock_before, &now);
      clock_raised = 0;
    }
}

/* (0.10) Recovery after a program failed: the GPU reset, every queued
   and running job ended (their fences signalled as failed), and with
   all, every file closed with its buffers and sync objects. */
static oserror *
recover (int all, int report)
{
  if (!inited)
    {
      if (report)
	{
	  write0 ("The GPU hasn't been used since V3DRender was loaded: nothing to reset.");
	  newline ();
	}
      return 0;
    }
  v3d_cancel_all (dev);
  int closed = 0;
  if (all)
    {
      for (int f = 0; f < V3D_MAX_FILES; f++)
	if (dev->files[f].used)
	  {
	    closed += !v3d_internal_file (dev, f);
	    file_close (f);
	  }
      twod_files_closed ();		/* (0.17) its own file again */
    }
  if (report)
    {
      write0 ("The GPU was reset and its work ended.");
      if (all)
	{
	  write0 (" Files closed: ");
	  char n[12];
	  int i = 11;
	  n[i] = 0;
	  do
	    n[--i] = (char) ('0' + closed % 10);
	  while ((closed /= 10) && i);
	  write0 (n + i);
	}
      newline ();
    }
  return 0;
}

/* RISC3D's calls: r0 = 0 open -> r0 = our file; 1 close r1 = file;
   2 sync: not for this kind of driver; 3 describe (RISC3D 0.03, asked
   only of drivers registered with flags bit 1): r0 = 0, on a GPU;
   4 hardware (0.20; RISC3D 0.09, flags bit 3): r1 -> buffer, r2 = size
   -> r2 = size needed, the text ended with a 0;
   5 desktop 2D (0.28; RISC3D 0.10, flags bit 4): r1 = -1 read, 0 off,
   1 on, 2 not waited for -> r0 = the state now (as *V3DRender 2D) */
/* (0.28) The desktop's 2D on the GPU off, on or not waited for: one
   path for *V3DRender 2D off|on|async and RISC3D's reason 5, so they
   always agree. An error if it was asked for and didn't start. */
static oserror *
desktop_2d (int mode)
{
  if (mode == twod.mode && mode != TWOD_OFF)
    return 0;				/* (off again releases GraphicsV after a stop) */
  if (mode != TWOD_OFF)
    {
      oserror *u = gpu_up ();		/* (0.35) the first use */
      if (u)
	return u;
    }
  if (mode != TWOD_OFF && twod.mode != TWOD_OFF)
    twod_set (TWOD_OFF);		/* (from on to async, or back) */
  oserror *e = twod_set (mode);
  if (!e && twod.mode != mode)
    e = ERR (err_2d);
  return e;
}

/* (0.51) The memory kept for programs' next buffers and how much of it is
   claimed ahead, in MB: one path for *V3DRender pool <MB> reserve <MB>
   and RISC3D's reason 8, so a machine's settings live in RISC3D's
   Configure window (saved with its Choices) rather than in programs'
   launchers. -1 leaves one as it is; ahead 0: none. Before the GPU's
   first use they're kept for it (and the defaults by RAM aren't
   applied over them). */
/* As RISC3D 0.14 asked (30 Nov 2026): named settings, -1 = not set, the
   driver's default. keep/ahead hold the values set; the defaults are by
   RAM (more than 1.5 GB: 32 and 32, else 16 and 8). */
static int set_keep = -1, set_ahead = -1;

static int
ram_big (void)
{
  regs m = {{ 8 | 1 << 8 }};		/* OS_Memory 8: DRAM pages */
  return !swix_regs (OS_Memory, &m) && (m.r[1] >> 8) > 1536;
}

static int
keep_in_use (void)
{
  return set_keep >= 0 ? set_keep : ram_big () ? 32 : 16;
}

static int
ahead_in_use (void)
{
  return set_ahead >= 0 ? set_ahead : ram_big () ? 32 : 8;
}

static int
settings_most (void)
{
  return (int) (inited ? dev->area_pages / 256 : pi4_area_mb);
}

/* the settings onto the device (at first use, and whenever one is set) */
static void
apply_settings (void)
{
  int keep = keep_in_use (), ahead = ahead_in_use (), most = settings_most ();
  dev->pool_max = (uint32_t) (keep > most ? most : keep) * 256;
  dev->pool_reserve = ahead ? (uint32_t) ahead * 256 : V3D_RESERVE_NONE;
  if (inited)
    v3d_pool_trim (dev, v3d_pool_keep (dev));
}

static void
memory_settings (int kept_mb, int ahead_mb)
{
  if (kept_mb >= -1)
    set_keep = kept_mb;
  if (ahead_mb >= -1)
    set_ahead = ahead_mb;
  apply_settings ();
}

/* (0.51) RISC3D reason 8: r1 = 0 describe setting r2; 1 set r2 -> key
   to r3 (-1: the default again) */
static int
key_is (const char *k, const char *want)
{
  int i = 0;
  while (want[i] && k[i] == want[i])
    i++;
  return !want[i] && !k[i];
}

static oserror *
settings_call (regs *r)
{
  if (r->r[1] == 0)
    {
      int i = (int) r->r[2];
      if (i < 0 || i > 2)
	{
	  r->r[0] = 0;			/* past the last */
	  return 0;
	}
      if (i == 2)
	{
	  /* (0.53) a tick box in Configure: unit "", 0 to 1 */
	  r->r[0] = (unsigned) "sleep";
	  r->r[1] = (unsigned) "Let other threads run during GPU waits";
	  r->r[2] = (unsigned) "";
	  r->r[3] = 0;
	  r->r[4] = 1;
	  r->r[5] = (unsigned) set_sleep;
	  r->r[6] = (unsigned) sleep_wanted;
	  return 0;
	}
      /* (no tables of pointers: the module isn't relocated) */
      r->r[0] = (unsigned) (i ? "ahead" : "keep");
      r->r[1] = (unsigned) (i ? "Memory claimed ahead" : "Memory kept for programs");
      r->r[2] = (unsigned) "MB";
      r->r[3] = 0;
      r->r[4] = (unsigned) settings_most ();
      r->r[5] = (unsigned) (i ? set_ahead : set_keep);
      r->r[6] = (unsigned) (i ? ahead_in_use () : keep_in_use ());
      return 0;
    }
  if (r->r[1] == 1)
    {
      const char *k = (const char *) r->r[2];
      int v = (int) r->r[3], keep = key_is (k, "keep");
      if (key_is (k, "sleep"))
	{
	  if (v < -1 || v > 1)
	    return ERR (err_setting_range);
	  sleep_setting (v);
	  r->r[0] = (unsigned) sleep_wanted;
	  return 0;
	}
      if (!keep && !key_is (k, "ahead"))
	return ERR (err_setting_key);
      if (v < -1 || v > settings_most ())
	return ERR (err_setting_range);
      if (keep)
	memory_settings (v, -2);
      else
	memory_settings (-2, v);
      r->r[0] = (unsigned) (keep ? keep_in_use () : ahead_in_use ());
      return 0;
    }
  return ERR (err_syntax);
}

/* (0.44) RISC3D reason 6: struct r3d_stats (r3d_stats.h, RISC3D's) for
   monitors such as !GPUTop: as much as fits in size bytes; returns the
   size the whole block needs. Called from a SWI, perhaps twice a second:
   counters are read with interrupts off, nothing waits for the GPU and
   nothing is claimed. The ARM's clock and temperature are asked of the
   firmware (a mailbox call each). */
static void
engine_name (char *n, int q)
{
  const char *s;
  switch (q)
    {
    case V3D_BIN: s = "bin"; break;
    case V3D_RENDER: s = "render"; break;
    case V3D_TFU: s = "TFU"; break;
    case V3D_CSD: s = "compute"; break;
    default: s = "cache"; break;
    }
  for (int i = 0; i < 11 && s[i]; i++)
    n[i] = s[i];
}

static void
task_name28 (uint32_t task, char *n)
{
  if (!task)
    return;
  regs r = {{ task }};
  if (swix_regs (0x42680, &r) || !r.r[0])	/* TaskManager_TaskNameFromHandle */
    return;
  const char *s = (const char *) r.r[0];
  for (int i = 0; i < 27 && s[i] >= ' '; i++)
    n[i] = s[i];
}

static uint32_t
statistics (uint8_t *buf, uint32_t size)
{
  struct r3d_stats st;
  memset (&st, 0, sizeof st);
  uint32_t head = (uint32_t) sizeof st, need = head;
  st.version = R3D_STATS_VERSION;
  st.flags = R3D_STATS_MEMORY | R3D_STATS_CLOCK | R3D_STATS_CLIENTS | R3D_STATS_PRESENTS
    | R3D_STATS_DESKTOP2D | R3D_STATS_RESETS;
  st.now_ns = plat_time_ns ();
  uint32_t hz = 0, max = 0;
  pi4_clock (&hz, &max);
  st.clock_mhz = hz / 1000000, st.clock_max_mhz = max / 1000000;
  uint32_t meas = 0, tc = 0, tmax = 0, thr = 0;
  if (!pi4_arm_health (&meas, &tc, &tmax, &thr))
    {
      st.flags |= R3D_STATS_TEMPERATURE | R3D_STATS_ARM_CLOCK;
      st.temp_mc = (int32_t) tc;
      st.arm_mhz = meas / 1000000;
    }
  st.desktop2d_ops = twod.claimed + twod.fills_claimed;
  uint32_t nclients = 0;
  if (dev)
    {
      unsigned s = plat_irq_off ();
      st.mem_used = (uint64_t) dev->pages_used * V3D_PAGE;
      st.mem_limit = inited ? (uint64_t) dev->area_pages * V3D_PAGE : (uint64_t) pi4_area_mb << 20;
      st.resets = dev->stats.resets, st.timeouts = dev->stats.timeouts;
      st.presents = dev->present.presents;
      st.nengines = V3D_CACHE_CLEAN + 1;
      for (int q = 0; q <= V3D_CACHE_CLEAN; q++)
	{
	  st.engine[q].jobs = dev->stats.jobs[q];
	  st.engine[q].busy_ns = dev->stats.busy_ns[q];
	}
      plat_irq_restore (s);
      for (int q = 0; q <= V3D_CACHE_CLEAN; q++)
	engine_name (st.engine[q].name, q);
      for (int f = 0; f < V3D_MAX_FILES; f++)
	nclients += dev->files[f].used && !v3d_internal_file (dev, f);
    }
  need += nclients * (uint32_t) sizeof (struct r3d_client);
  uint32_t fit = size < head ? 0 : (size - head) / (uint32_t) sizeof (struct r3d_client);
  if (fit > nclients)
    fit = nclients;
  st.nclients = fit;
  st.size = head + fit * (uint32_t) sizeof (struct r3d_client);
  memcpy (buf, &st, size < head ? size : head);
  if (size < head)
    return need;
  struct r3d_client *cl = (struct r3d_client *) (void *) (buf + head);
  uint32_t k = 0;
  for (int f = 0; f < V3D_MAX_FILES && k < fit; f++)
    {
      struct v3d_file *file = &dev->files[f];
      if (!file->used || v3d_internal_file (dev, f))
	continue;
      struct r3d_client c;
      memset (&c, 0, sizeof c);
      c.task = file->owner;
      task_name28 (file->owner, c.name);
      unsigned s = plat_irq_off ();
      for (int q = 0; q < V3D_NQ; q++)
	c.jobs += file->done[q], c.busy_ns += file->busy_ns[q];
      plat_irq_restore (s);
      uint64_t pages = 0;
      for (uint32_t h = 1; h < file->nhandles; h++)
	if (file->handles[h] && !dev->bos[file->handles[h]].imported)
	  pages += dev->bos[file->handles[h]].npages;
      c.mem_bytes = pages * V3D_PAGE;
      memcpy (&cl[k++], &c, sizeof c);
    }
  return need;
}

/* (0.45) RISC3D reason 7: the GPU's performance counters, for a monitor.
   r1 = 0: list: r2 = event number -> r0 -> its name, r1 -> its
     description (static, 0-terminated); an error past the last.
   r1 = 1: select: r2 -> r3 words, event numbers (r3 <= 32; 0 stops);
     counted for every job from now, until the next select or the
     selecting task ends. One selection for everyone: the last wins.
   r1 = 2: read: r2 -> a buffer, r3 = its size (400 bytes): the block
     { u32 count; u32 events[32]; u32 task; u64 now_ns; u64 values[32] }
     (task: the selecting one; values: since the select) -> r3 = 400.
   Nothing is read or programmed while nothing is selected. */
#include "v3d_pctr_names.h"

static const char *
pctr_name (uint32_t ev)
{
  const char *p = v3d_pctr_names;
  for (uint32_t k = 0; k < 2 * ev; k++)
    while (*p++)
      ;
  return p;
}

/* (0.45) *V3DRender counters: each selected event's name and total */
static void
show_counters (void)
{
  if (!dev || !inited || !dev->pctr.n)
    {
      write0 ("No GPU performance counters are selected (*V3DRender counters <event> ..., 0 to 86)");
      newline ();
      return;
    }
  v3d_pctr_sample (dev);
  uint64_t ms = (v3d_now_ns () - dev->pctr.since_ns) / 1000000u;
  write0 ("GPU performance counters, for ");
  write_dec ((uint32_t) ms);
  write0 (" ms:");
  newline ();
  for (uint32_t i = 0; i < dev->pctr.n; i++)
    {
      write0 ("  ");
      write_dec (dev->pctr.ev[i]);
      write0 (" ");
      write0 (pctr_name (dev->pctr.ev[i]));
      write0 (": ");
      uint64_t v = dev->pctr.total[i];
      char d[24];
      int k = 0;
      do
	d[k++] = (char) ('0' + (int) (v % 10u)), v /= 10u;
      while (v && k < 23);
      while (k)
	{
	  char c[2] = { d[--k], 0 };
	  write0 (c);
	}
      newline ();
    }
}

static oserror *
counters (regs *r)
{
  switch (r->r[1])
    {
    case 0:
      if (r->r[2] >= V3D_PCTR_EVENTS)
	return ERR (err_pctr_event);
      r->r[0] = (unsigned) pctr_name (r->r[2]);
      {
	const char *d = pctr_name (r->r[2]);
	while (*d++)
	  ;
	r->r[1] = (unsigned) d;
      }
      return 0;
    case 1:
      {
	if (r->r[3] > V3D_PCTR_SLOTS)
	  return ERR (err_pctr_select);
	oserror *e = gpu_up ();		/* (the first use) */
	if (e)
	  return e;
	if (v3d_pctr_select (dev, (const uint32_t *) r->r[2], r->r[3], this_task ()))
	  return ERR (err_pctr_select);
	return 0;
      }
    case 2:
      {
	uint8_t blk[400];
	memset (blk, 0, sizeof blk);
	if (dev && inited)
	  {
	    v3d_service (dev);		/* (samples) */
	    v3d_pctr_sample (dev);
	    uint32_t n = dev->pctr.n, w;
	    memcpy (blk, &n, 4);
	    for (uint32_t i = 0; i < n; i++)
	      w = dev->pctr.ev[i], memcpy (blk + 4 + 4 * i, &w, 4);
	    memcpy (blk + 132, &dev->pctr.owner, 4);
	    uint64_t now = v3d_now_ns ();
	    memcpy (blk + 136, &now, 8);
	    unsigned s = plat_irq_off ();
	    memcpy (blk + 144, dev->pctr.total, 8 * n);
	    plat_irq_restore (s);
	  }
	uint32_t size = r->r[3] < sizeof blk ? r->r[3] : (uint32_t) sizeof blk;
	memcpy ((void *) r->r[2], blk, size);
	r->r[3] = sizeof blk;
	return 0;
      }
    }
  return ERR (err_sync);
}

/* (0.62) RISC3D 0.17's fence: the present's last job, the queue in the
   top 3 bits and its number's low 29 below. A present's last job is on
   the render queue (1) or the cache clean (4), so it is never 0. */
static uint32_t
pack_fence (struct v3d_fence fc)
{
  return fc.q << 29 | (fc.seq & 0x1FFFFFFFu);
}

static uint32_t
screen_sig (const struct v3d_screen *s)
{
  uint32_t h = 2166136261u;
  uint32_t v[8] = { (uint32_t) s->fs_pa, (uint32_t) (s->fs_pa >> 32), s->off, s->stride,
		    s->width, s->height, s->kind, s->rb_swap };
  for (int i = 0; i < 8; i++)
    h = (h ^ v[i]) * 16777619u;
  return h ? h : 1;
}

/* (0.64) YUV presents (RISC3D's YUV design, 21 Dec): the TFU converts
   the decoder's planes to RGBA8888 in a UIF scratch buffer of the
   file's, then the ordinary UIF present (copy, or the compute scaler)
   shows it. The present's jobs follow the TFU job through the scratch
   buffer (implicit dependencies), so nothing waits on the CPU.
   The TFU's YUV input types aren't published; TFUProbe found them on the
   Pi (21 Dec 2026), every pixel checked: input format 3 is two planes (Y,
   then interleaved CbCr: NV12); type 40 converts BT.601 video range, 39
   BT.709 video range, 41 BT.601 full range. No format or type read three
   planes (I420), and none BT.709 full range: those are refused. */
#define FOURCC_YU12 0x32315559u		/* I420: Y, then U and V planes */
#define FOURCC_NV12 0x3231564Eu		/* Y, then interleaved U and V */
#define TFU_ICFG_2PLANE 3u		/* the input format: Y, then CbCr */
/* (0.65) Input format 1 is SAND128 (IIS the column height), but the TFU
   reads each 32-byte chunk byte-reversed, so it can't take the HEVC
   block's frames: layout 10 stays refused. And format 3 ignores IIS: rows
   are the width apart, so a frame is converted pitch wide (below). */
#define TFU_TTYPE_601 40u		/* BT.601, video range (16-235) */
#define TFU_TTYPE_709 39u		/* BT.709, video range */
#define TFU_TTYPE_601_FULL 41u		/* BT.601, full range (JPEG's) */
#define TFU_IOA_UIF 6u			/* the TFU's output: UIF, no XOR */


static int
yuv_bo (int f, uint32_t h, uint32_t *gpu, uint64_t *bytes)
{
  struct v3d_file *fl = &dev->files[f];
  if (!h || h >= fl->nhandles || !fl->handles[h])
    return -V3D_EINVAL;
  struct v3d_bo *b = &dev->bos[fl->handles[h]];
  *gpu = b->first * V3D_PAGE;
  *bytes = (uint64_t) b->npages * V3D_PAGE;
  return 0;
}

static int yuv_tfu_present (int f, uint32_t *w, uint32_t ttype, uint32_t icfg, uint32_t iia,
			    uint32_t iis, uint32_t ica);

/* w: the block's 18 words (checked: size >= 72, format YU12 or NV12) */
static int
yuv_present (int f, uint32_t *w)
{
  int nv12 = w[2] == FOURCC_NV12;
  uint32_t width = w[5], height = w[6], pitch = w[4];
  uint32_t cpitch = nv12 ? pitch : pitch / 2;
  if (!nv12 || w[3] != 0)		/* NV12 in linear planes only */
    return -V3D_EINVAL;
  uint32_t ttype = (w[7] & 128) ? TFU_TTYPE_601_FULL : (w[7] & 64) ? TFU_TTYPE_709 : TFU_TTYPE_601;
  if ((w[7] & (64 | 128)) == (64 | 128))
    return -V3D_EOPNOTSUPP;		/* BT.709 full range: no type for it */
  uint32_t ch = (height + 1) / 2;
  if (!width || !height || width > 4096 || height > 4096 || (nv12 && w[17]))
    return -V3D_EINVAL;
  if (pitch < width || (pitch & 1) || (w[14] && w[14] != cpitch))
    return -V3D_EINVAL;
  uint32_t src_gpu;
  uint64_t bytes;
  int e = yuv_bo (f, w[1], &src_gpu, &bytes);
  if (e)
    return e;
  if ((uint64_t) pitch * height > bytes
      || (uint64_t) w[16] + (uint64_t) cpitch * ch > bytes
      || (!nv12 && (uint64_t) w[17] + (uint64_t) cpitch * ch > bytes)
      || (w[16] & 15) || (w[17] & 15) || (src_gpu & 15))
    return -V3D_EINVAL;
  /* (0.65) the TFU's two-plane input takes its rows the width apart
     (IIS is ignored): convert the frame pitch wide, then show its width */
  return yuv_tfu_present (f, w, ttype, TFU_ICFG_2PLANE << 18, src_gpu, pitch, src_gpu + w[16]);
}

/* the TFU job (icfg: the input format and its bits), then the present */
static int
yuv_tfu_present (int f, uint32_t *w, uint32_t ttype, uint32_t icfg, uint32_t iia, uint32_t iis,
		 uint32_t ica)
{
  uint32_t width = w[5], height = w[6], tw = iis;	/* the TFU converts iis pixels a row */
  int e;
  if (!w[10])
    return 0;				/* a check of the source: done */
  if (tw > 4096)
    return -V3D_EINVAL;
  /* the scratch: RGBA8888, UIF without XOR, padded to UIF columns */
  uint32_t ph = (height + 7) & ~7u, need = ((tw + 31) & ~31u) * ph * 4;
  /* (0.66) its handle is in the program's list: closed there? */
  if (yuv_scratch[f] && v3d_lookup_bo (dev, f, yuv_scratch[f]) != yuv_scratch_bo[f])
    yuv_scratch[f] = yuv_scratch_bytes[f] = 0;
  if (yuv_scratch_bytes[f] < need)
    {
      if (yuv_scratch[f])
	{
	  struct drm_gem_close c = { .handle = yuv_scratch[f] };
	  v3d_ioctl (dev, f, DRM_IOCTL_GEM_CLOSE, &c);
	  yuv_scratch[f] = yuv_scratch_bytes[f] = 0;
	}
      struct drm_v3d_create_bo c;
      memset (&c, 0, sizeof c);
      c.size = need;
      e = v3d_ioctl (dev, f, DRM_IOCTL_V3D_CREATE_BO, &c);
      if (e)
	return e;
      yuv_scratch[f] = c.handle;
      yuv_scratch_bo[f] = (uint16_t) v3d_lookup_bo (dev, f, c.handle);
      yuv_scratch_bytes[f] = need;
    }
  uint32_t scr_gpu;
  uint64_t scr_bytes;
  e = yuv_bo (f, yuv_scratch[f], &scr_gpu, &scr_bytes);
  if (e)
    return e;
  struct drm_v3d_submit_tfu t;
  memset (&t, 0, sizeof t);
  t.icfg = icfg | (ttype << 9);
  t.iia = iia;
  t.iis = iis;
  t.ica = ica;
  t.iua = 0;
  t.ioa = scr_gpu | (TFU_IOA_UIF << 3);
  t.ios = (height << 16) | tw;
  t.bo_handles[0] = yuv_scratch[f];
  t.bo_handles[1] = w[1];
  t.in_sync = w[12];			/* (or IN_FENCE, through dev->in_fence) */
  e = v3d_ioctl (dev, f, DRM_IOCTL_V3D_SUBMIT_TFU, &t);
  if (e)
    return e;
  dev->stats.yuv_presents++;
  struct drm_riscos_present a;
  memset (&a, 0, sizeof a);
  a.handle = yuv_scratch[f];
  a.format = DRM_FORMAT_XBGR8888;	/* R, G, B, A bytes */
  a.flags = DRM_RISCOS_PRESENT_SRC_UIF
    | (w[7] & 2 ? DRM_RISCOS_PRESENT_SCALE : 0)
    | (w[7] & 4 ? DRM_RISCOS_PRESENT_LINEAR : 0);
  a.uif_height_or_stride = ph;
  a.width = width;
  a.height = height;
  a.scaled_width = w[8];
  a.scaled_height = w[9];
  a.rect_count = w[10];
  a.rects = w[11];
  a.out_sync = w[13];
  return v3d_ioctl (dev, f, DRM_IOCTL_RISCOS_PRESENT, &a);
}

/* (0.63) a fence word back to the job it names: its queue's whole
   number, from the last finished one (29 bits compared wrapping).
   Fences are GPU-wide: the job numbers are the GPU's, not a file's.
   -EINVAL: no such queue, or a job not yet given out. *fc.seq 0: done
   (or fence 0). */
static int
unpack_fence (uint32_t fw, struct v3d_fence *fc)
{
  uint32_t q = fw >> 29;
  fc->q = 0;
  fc->seq = 0;
  if (!fw)
    return 0;
  if (q >= V3D_NQ)
    return -V3D_EINVAL;
  uint32_t c = dev->completed[q], e = dev->emitted[q];
  int32_t d = (int32_t) ((c - (fw & 0x1FFFFFFFu)) << 3) >> 3;
  uint32_t seq = c - (uint32_t) d;
  if ((int32_t) (seq - e) > 0)
    return -V3D_EINVAL;			/* from the future */
  fc->q = q;
  fc->seq = d >= 0 ? 0 : seq;		/* done: nothing to wait for */
  if (d >= 0 && seq && dev->lost[q] == seq)
    return -V3D_EIO;			/* done, but a reset lost it */
  return 0;
}

/* (0.62) RISC3D_GPUCaps (reason 13): struct r3d_gpu_caps, whole words
   only, never past the buffer. Needs no file and doesn't touch the GPU. */
static uint32_t
gpu_caps (uint32_t *buf, uint32_t size)
{
  const uint32_t caps[10] = {
    40,					/* size */
    0x7,				/* layouts: linear, UIF, UIF XOR */
    0x5F,				/* formats: all five; (0.64) bit 6 NV12 */
    0xFE,				/* present flags: scale, bilinear, CPU_WROTE, FENCE,
					   (0.63) IN_FENCE; (0.64) BT709, FULL_RANGE
					   (NV12; not both) */
    1 | 1u << 16,			/* align_x 1, align_y 1 */
    1,					/* src_rows */
    1,					/* src_pitch_align */
    4096,				/* page */
    0x1BE,				/* features: sync objects, FENCE + Wait,
					   Import + Release, -ESTALE, -EBUSY;
					   (0.63) 7 IN_FENCE, fences GPU-wide;
					   8 CPURead */
    DRM_RISCOS_PRESENT_MAX_RECTS,	/* max_rects */
  };
  uint32_t words = (size > sizeof caps ? (uint32_t) sizeof caps : size) / 4;
  if (!buf)
    words = 0;
  for (uint32_t i = 0; i < words; i++)
    buf[i] = caps[i];
  if (words)
    buf[0] = words * 4;
  return words * 4;
}

/* (0.61) RISC3D 0.16's GPU calls, reasons 9-11 (flags bit 8): present,
   reserve and import, from RISC3D_Present/_Reserve/_Import in the
   program's own context. Each becomes the 'R' ioctl that does the same
   (4, 5, 2) through v3d_ioctl, so both routes run one piece of code and
   are counted alike. r1 = the file as V3DRender_Open gave it. The result
   is an errno in r0, with V clear.
   (0.62) RISC3D 0.17's (flags bit 9): 12 wait, 13 caps, 14 release. */
static int
gpu_call (regs *r)
{
  if (r->r[0] == 13)			/* (0.62) caps: r1 file or 0 */
    {
      if (r->r[1] && !v3d_file_valid (dev, (int) r->r[1] - 1))
	return -V3D_EINVAL;
      uint32_t n = gpu_caps ((uint32_t *) r->r[2], r->r[3]);
      r->r[2] = n;
      r->r[3] = n;
      return 0;
    }
  int f = (int) r->r[1] - 1;
  if (!v3d_file_valid (dev, f))
    return -V3D_EINVAL;
  if (pi4_poll)
    {
      unsigned p = plat_irq_off ();	/* (0.27) NoIRQ: what finished */
      v3d_irq (pi4_poll);
      plat_irq_restore (p);
    }
  switch (r->r[0])
    {
    case 9:				/* present: struct r3d_present */
      {
	const uint32_t *blk = (const uint32_t *) r->r[2];
	if (!blk)
	  return -V3D_EINVAL;
	uint32_t w[18] = { 0 };
	uint32_t size = blk[0];
	if (size < 48)			/* up to out_sync */
	  return -V3D_EINVAL;
	for (uint32_t i = 0; i < 18 && i * 4 < size; i++)
	  w[i] = blk[i];
	/* (0.64) a YUV source: 72 bytes, the chroma planes in words 16, 17 */
	int yuv = w[1] && (w[2] == FOURCC_YU12 || w[2] == FOURCC_NV12);
	if (yuv && size < 72)
	  return -V3D_EINVAL;
	/* word 7: (0.62) 8 CPU_WROTE: V3DRender cleans a CPU-cached
	   source at every submit anyway, so it changes nothing; 16 FENCE:
	   the last job's fence into word 15 (offset 60) */
	if (!w[1] && !w[10])
	  w[2] = w[3] = w[4] = w[5] = w[6] = 0;	/* (0.62) a probe: only "this screen?" */
	if (w[3] > 2 || (w[7] & ~(yuv ? 255u : 63u)) || (w[14] && !yuv))
	  return -V3D_EINVAL;
	/* (0.63) 32 IN_FENCE: in_sync is a fence (any file's): every job of
	   this present waits for it on the GPU, in queue order. A fence a
	   reset lost: -EIO, nothing presented */
	struct v3d_fence in_fence = { 0, 0 };
	if (w[7] & 32)
	  {
	    int e = unpack_fence (w[12], &in_fence);
	    if (e)
	      return e;
	    w[12] = 0;
	  }
	if (size >= 64)
	  ((uint32_t *) blk)[15] = 0;	/* fence: none, unless asked for and work done */
	/* (0.62) -ESTALE: a drawing present to a screen not the one this
	   file last saw gives it once, noting the new one; a probe only
	   notes it */
	int unusable = 0;		/* (0.66) why the screen can't be drawn to now */
	if (dev->present_screen)
	  {
	    struct v3d_screen sc;
	    memset (&sc, 0, sizeof sc);
	    unusable = dev->present_screen (dev, &sc);
	    if (!unusable)
	      {
		if (sc.cached)
		  unusable = -V3D_EBUSY;
		uint32_t sig = screen_sig (&sc), was = screen_seen[f];
		screen_seen[f] = sig;
		if (w[10] && was && was != sig)
		  {
		    dev->stats.stale_presents++;
		    return -V3D_ESTALE;
		  }
	      }
	  }
	if (yuv)
	  {
	    if (unusable && w[10])
	      return unusable;		/* (0.66) before the conversion, not after */
	    uint32_t jobs = dev->present.jobs;
	    dev->in_fence = in_fence;
	    int ret = yuv_present (f, w);
	    dev->in_fence.seq = 0;
	    if (size >= 64 && (w[7] & 16) && dev->present.jobs != jobs)
	      ((uint32_t *) blk)[15] = pack_fence (dev->present.slot_fence[dev->present.slot]);
	    return ret;
	  }
	struct drm_riscos_present a;
	memset (&a, 0, sizeof a);
	a.handle = w[1];
	a.format = w[2];
	a.flags = (w[3] == 1 ? DRM_RISCOS_PRESENT_SRC_UIF : 0)
	  | (w[3] == 2 ? DRM_RISCOS_PRESENT_SRC_UIF_XOR : 0)
	  | (w[7] & 1 ? DRM_RISCOS_PRESENT_VSYNC : 0)
	  | (w[7] & 2 ? DRM_RISCOS_PRESENT_SCALE : 0)
	  | (w[7] & 4 ? DRM_RISCOS_PRESENT_LINEAR : 0);
	a.uif_height_or_stride = w[4];
	a.width = w[5];
	a.height = w[6];
	a.scaled_width = w[8];
	a.scaled_height = w[9];
	a.rect_count = w[10];
	a.rects = w[11];
	a.in_sync = w[12];
	a.out_sync = w[13];
	uint32_t jobs = dev->present.jobs;
	dev->in_fence = in_fence;		/* (0.63) taken by each job's deps */
	int ret = v3d_ioctl (dev, f, DRM_IOCTL_RISCOS_PRESENT, &a);
	dev->in_fence.seq = 0;
	if (size >= 64 && (w[7] & 16) && dev->present.jobs != jobs)
	  ((uint32_t *) blk)[15] = pack_fence (dev->present.slot_fence[dev->present.slot]);
	return ret;
      }
    case 12:				/* (0.62) wait: r2 fence, r3 timeout (cs; 0 polls, -1 for ever) */
      {
	struct v3d_fence fc;
	int ret = unpack_fence (r->r[2], &fc);
	if (!ret && fc.seq)
	  {
	    int32_t cs = (int32_t) r->r[3];
	    int64_t deadline = cs < 0 ? INT64_MAX : v3d_now_ns () + (int64_t) cs * 10000000;
	    dev->stats.risc3d_waits++;
	    ret = v3d_wait_fences_carry_on (dev, f, &fc, 1, deadline);
	    if (ret == -V3D_ETIME)
	      {
		dev->stats.risc3d_wait_timeouts++;
		ret = -V3D_ETIMEDOUT;
	      }
	    else if (!ret && dev->lost[fc.q] == fc.seq)
	      ret = -V3D_EIO;
	  }
	/* (0.63) as at the end of every request of the file (v3d_ioctl):
	   its cached and imported buffers that jobs wrote are invalidated
	   before it returns, for the CPU to read. 0.62 left them to its
	   next request. */
	if (dev->files[f].nstale || dev->retired)
	  {
	    v3d_service (dev);
	    v3d_file_caches (dev, f, 1);
	  }
	return ret;
      }
    case 15:				/* (0.63) CPURead: r2 address, r3 length */
      {
	/* The CPU is about to read bytes the GPU wrote: clean and
	   invalidate them by address, which reaches every core's caches
	   (MWC workers too); the whole-cache operation would be this
	   core's only. Every page must be mapped in the caller's context. */
	uintptr_t p = r->r[2];
	uint32_t n = r->r[3];
	if (!n)
	  return 0;
	if (p + n < p)
	  return -V3D_EFAULT;		/* (0.64) -EFAULT, as RISC3D's spec */
	for (uintptr_t pg = p & ~4095u; pg < p + n && pg >= (p & ~4095u); pg += 4096)
	  if (!plat_virt_pa (pg))
	    return -V3D_EFAULT;
	dev->stats.cpu_reads++;
	dev->stats.cpu_read_kb += (n + 1023) >> 10;
	plat_cache_inval_shared ((const void *) p, n);
	return 0;
      }
    case 14:				/* (0.62) release: r2 = RISC3D_Import's handle */
      {
	struct drm_gem_close a;
	memset (&a, 0, sizeof a);
	a.handle = r->r[2];
	return v3d_ioctl (dev, f, DRM_IOCTL_GEM_CLOSE, &a);
      }
    case 10:				/* reserve */
      {
	struct drm_riscos_reserve a;
	memset (&a, 0, sizeof a);
	a.bytes = r->r[2];
	a.flags = r->r[3];
	int ret = v3d_ioctl (dev, f, DRM_IOCTL_RISCOS_RESERVE, &a);
	r->r[1] = a.ready_kb;
	return ret;
      }
    default:				/* 11, import */
      {
	struct drm_riscos_import_memory a;
	memset (&a, 0, sizeof a);
	a.address = r->r[2];
	a.size = r->r[3];
	a.flags = r->r[4];
	int ret = v3d_ioctl (dev, f, DRM_IOCTL_RISCOS_IMPORT_MEMORY, &a);
	r->r[1] = ret ? 0 : a.handle;
	r->r[2] = ret ? 0 : a.offset;
	return ret;
      }
    }
}

oserror *
driver_call (regs *r)
{
  if (r->r[0] < 8)
    {
      char buf[48], *b = buf, *end = buf + sizeof buf - 1;
      b = put_str (b, end, "RISC3D's first call, reason ");
      b = put_dec (b, end, r->r[0]);
      *b = 0;
      log_once (1u << (8 + r->r[0]), buf);
    }
  switch (r->r[0])
    {
    case 0:
      {
	unsigned h;
	oserror *e = file_open (&h);
	if (e)
	  return e;
	r->r[0] = h;
	r->r[1] = 0;
	r->r[2] = 0;
	return 0;
      }
    case 1:
      file_close ((int) r->r[1] - 1);
      return 0;
    case 3:				/* describe (RISC3D 0.03): on a GPU */
      r->r[0] = 0;
      return 0;
    case 4:				/* (0.20) hardware (RISC3D 0.09) */
      {
	uint32_t need;
	v3d_service (dev);
	hardware_text ((char *) r->r[1], r->r[2], &need);
	r->r[2] = need;
	return 0;
      }
    case 7:				/* (0.45) performance counters (flags bit 6) */
      return counters (r);
    case 8:				/* (0.51) settings (RISC3D 0.14, flags bit 7) */
      return settings_call (r);
    case 6:				/* (0.44) statistics (RISC3D 0.12, flags bit 5) */
      r->r[2] = statistics ((uint8_t *) r->r[1], r->r[2]);
      return 0;
    case 9:				/* (0.61) present (RISC3D 0.16, flags bit 8) */
    case 10:				/* (0.61) reserve */
    case 11:				/* (0.61) import */
    case 12:				/* (0.62) wait (RISC3D 0.17, flags bit 9) */
    case 13:				/* (0.62) caps */
    case 14:				/* (0.62) release */
    case 15:				/* (0.63) CPURead (RISC3D 0.18, flags bit 10) */
      r->r[0] = (unsigned) gpu_call (r);
      return 0;
    case 5:				/* (0.28) desktop 2D (RISC3D 0.10, flags bit 4) */
      {
	int want = (int) r->r[1];
	if (want < -1 || want > TWOD_ASYNC)
	  return ERR (err_2dmode);
	oserror *e = want < 0 ? 0 : desktop_2d (want);
	r->r[0] = (unsigned) twod.mode;
	return e;
      }
    }
  return ERR (err_sync);
}

/* ---- the module ---- */

/* (0.23) Pages the OS is moving (Service_PagesUnsafe(64) / PagesSafe(64)):
   page blocks of 3 words (page number, logical, physical) or 5 (page
   number, logical low/high, physical low/high). A 64-bit pair surrounds
   the 32-bit one, which then lists only some of the same pages. */
static int in64;

static uint64_t
block_pa (const uint32_t *e, int words)
{
  return words == 5 ? (uint64_t) e[3] | (uint64_t) e[4] << 32 : (uint64_t) e[2];
}

/* (0.60) in pieces, through static buffers: no RMA claim here, since
   claiming memory while RISC OS is moving pages could move more */
#define PAGES_PIECE 64
static uint64_t pages_a[PAGES_PIECE], pages_b[PAGES_PIECE];

static void
pages_unsafe (const uint32_t *blk, uint32_t n, int words)
{
  if (!n || !blk)
    return;
  for (uint32_t i0 = 0; i0 < n; i0 += PAGES_PIECE)
    {
      uint32_t k = n - i0 < PAGES_PIECE ? n - i0 : PAGES_PIECE;
      for (uint32_t i = 0; i < k; i++)
	pages_a[i] = block_pa (blk + (i0 + i) * words, words);
      if (v3d_pages_unsafe (dev, pages_a, k))
	return;				/* held: the rest needn't be looked at */
    }
}

static void
pages_safe (const uint32_t *before, const uint32_t *after, uint32_t n, int words)
{
  if (!n || !before || !after)
    {
      v3d_pages_safe (dev, 0, 0, 0);	/* at least start jobs again */
      return;
    }
  for (uint32_t i0 = 0; i0 < n; i0 += PAGES_PIECE)
    {
      uint32_t k = n - i0 < PAGES_PIECE ? n - i0 : PAGES_PIECE;
      for (uint32_t i = 0; i < k; i++)
	{
	  pages_a[i] = block_pa (before + (i0 + i) * words, words);
	  pages_b[i] = block_pa (after + (i0 + i) * words, words);
	}
      v3d_pages_moved (dev, pages_a, pages_b, k);
    }
  v3d_pages_safe (dev, 0, 0, 0);	/* then jobs start again */
}

oserror *
mod_swi (unsigned number, regs *r)
{
  int f = (int) r->r[0] - 1;
  switch (number)
    {
    case 0:
      {
	uint32_t hz = 0;
	pi4_clock (&hz, 0);
	int n = 0;
	for (int i = 0; i < V3D_MAX_FILES; i++)
	  n += dev->files[i].used && !v3d_internal_file (dev, i);
	r->r[0] = VERSION;
	r->r[1] = (unsigned) dev->ver;
	r->r[2] = dev->ident[1];
	r->r[3] = hz;
	r->r[4] = inited ? dev->area_pages * V3D_PAGE : pi4_area_mb << 20;	/* (0.35) to be asked for */
	r->r[5] = dev->pages_used * V3D_PAGE;
	r->r[6] = (unsigned) n;
	r->r[7] = (unsigned) "v3d";
	r->r[8] = (unsigned) &dev->stats;	/* read only: struct v3d_stats */
	return 0;
      }
    case 1:
      return file_open (&r->r[0]);
    case 2:
      if (!v3d_file_valid (dev, f))
	return ERR (err_file);
      file_close (f);
      return 0;
    case 3:
      if (!v3d_file_valid (dev, f))
	return ERR (err_file);
      if (pi4_poll)
	{
	  unsigned p = plat_irq_off ();	/* (0.27) NoIRQ: what finished */
	  v3d_irq (pi4_poll);
	  plat_irq_restore (p);
	}
      if (trace_on && !(++trace_ioctls & 2047))	/* (0.41) a heartbeat */
	pi4_trace ("ioctls, jobs", trace_ioctls, dev->stats.jobs[V3D_RENDER]);
      r->r[0] = (unsigned) v3d_ioctl (dev, f, r->r[1], (void *) r->r[2]);
      return 0;
    case 4:
      /* V3DRender_Reset (0.10): every job ended and the GPU reset;
	 r0 bit 0 set: every file closed too (what *V3DReset all does) */
      return recover ((r->r[0] & 1) != 0, 0);
    case 5:
      /* V3DRender_Debug (0.07): r0 = 0: r1 = GPU address -> r0 = its PTE
	 (0: none); r0 = 1: -> r0 = VA width, r1 = PA width (bits) */
      if (r->r[0] == 0)
	{
	  uint32_t page = r->r[1] >> V3D_MMU_PAGE_SHIFT;
	  r->r[0] = inited && page < dev->area_pages ? dev->pt[page] : 0;
	  return 0;
	}
      if (r->r[0] == 1)
	{
	  r->r[0] = (unsigned) dev->va_width;
	  r->r[1] = (unsigned) dev->pa_width;
	  return 0;
	}
      if (r->r[0] == 2)
	{
	  /* (0.13) r1 = a GPU address: the next BO made starts there if
	     that space is free (the kit's replay of a *V3DDump) */
	  dev->place_at = r->r[1] >> V3D_MMU_PAGE_SHIFT;
	  return 0;
	}
      return ERR (err_swi);
    }
  return ERR (err_swi);
}

static int module_present (const char *name);

/* (0.66) MWC: programs' threads on the other cores (plat_pi4.c's
   cache_whole) */
static void
look_for_mwc (void)
{
  pi4_mwc = module_present ("MWC");
}

void
mod_service (regs *r)
{
  if (!dev)
    return;
  switch (r->r[1])
    {
    case 0x53:				/* Service_WimpCloseDown: r2 = task */
      /* (0.36) r0 = 0: the task is ending (Wimp_CloseDown). Otherwise it
	 is starting a program within itself (*Run from a task, or the
	 Filer booting an application) and goes on afterwards: its GPU
	 files stay */
      if (r->r[0] != 0)
	break;
      log_once (1u << 2, "first Service_WimpCloseDown");
      if (dev->pctr.n && dev->pctr.owner && dev->pctr.owner == r->r[2])	/* (0.45) its counters stop */
	v3d_pctr_select (dev, 0, 0, 0);
      for (int f = 0; f < V3D_MAX_FILES; f++)
	if (dev->files[f].used && dev->files[f].owner && dev->files[f].owner == r->r[2])
	  file_close (f);
      break;
    case 0x45:				/* Service_PreReset */
      v3d_irq_disable (dev);
      break;
    case 0xE3:				/* (0.23) Service_PagesUnsafe64 */
      if (inited)
	pages_unsafe ((const uint32_t *) r->r[2], r->r[3], 5);
      in64 = 1;
      break;
    case 0x8E:				/* Service_PagesUnsafe: inside a 64 one, a subset */
      if (!in64 && inited)
	pages_unsafe ((const uint32_t *) r->r[2], r->r[3], 3);
      break;
    case 0x8F:				/* Service_PagesSafe */
      if (!in64 && inited)
	pages_safe ((const uint32_t *) r->r[3], (const uint32_t *) r->r[4], r->r[2], 3);
      break;
    case 0xE4:				/* Service_PagesSafe64 */
      if (inited)
	pages_safe ((const uint32_t *) r->r[3], (const uint32_t *) r->r[4], r->r[2], 5);
      in64 = 0;
      break;
    case 0x4D:				/* Service_PreModeChange (0.17) */
      log_once (1u << 3, "first mode change starting");
      twod_mode_changing ();
      break;
    case 0x46:				/* Service_ModeChange */
      twod_mode_changed ();
      log_once (1u << 4, "first mode change done");
      break;
    case 0xDA:				/* Service_ModulePostInit: r2 -> title */
      {
	const char *t = (const char *) r->r[2], *want = "RISC3D";
	int i = 0;
	while (t && want[i] && t[i] == want[i])
	  i++;
	if (t && !want[i] && t[i] < ' ')
	  {
	    log_once (1u << 5, "RISC3D loaded (again): registering");
	    registered = 0;			/* a new RISC3D knows nothing of us */
	    register_risc3d ();
	  }
	look_for_mwc ();		/* (0.66) */
	break;
      }
    case 0xDB:				/* (0.66) Service_ModulePostFinal */
      look_for_mwc ();
      break;
    }
}

static int
module_present (const char *name)
{
  regs r = {{ 18, (unsigned) name }};
  return !swix_regs (OS_Module, &r);
}

/* (0.24) How far start-up got, in V3DRender$Step: if a machine stops
   during start-up (a CM4 at boot), *Show V3DRender$Step afterwards says
   which step it was. Ends as "ready". */
/* (0.27) Each step is also added to a text file, if `Log <file>` was a
   load option or V3DRender$Log names one: opened, written and closed
   each time, so the last line is there after a crash and a restart
   without !RISC3D. Every start-up adds to it. */

static uint32_t
str_len (const char *s)
{
  uint32_t n = 0;
  while (s[n])
    n++;
  return n;
}

static char *
put_str (char *b, char *end, const char *s)
{
  while (*s && b < end)
    *b++ = *s++;
  return b;
}

static char *
put_hex (char *b, char *end, uint32_t v)
{
  b = put_str (b, end, "&");
  for (int i = 28; i >= 0 && b < end; i -= 4)
    *b++ = "0123456789ABCDEF"[(v >> i) & 15];
  return b;
}

static char *
put_dec (char *b, char *end, uint32_t v)
{
  char t[12];
  int n = 0;
  do
    {
      uint32_t q = div32 (v, 10);
      t[n++] = (char) ('0' + (v - q * 10));
      v = q;
    }
  while (v && n < 11);
  while (n && b < end)
    *b++ = t[--n];
  return b;
}

static void
log_text (const char *text)
{
  if (!log_path[0])
    return;
  char buf[240], *b = buf, *end = buf + sizeof buf - 1;
  regs t = {{ 0 }};
  swix_regs (OS_ReadMonotonicTime, &t);
  b = put_dec (b, end, t.r[0]);
  b = put_str (b, end, " cs  V3DRender 0.");
  b = put_dec (b, end, VERSION);
  b = put_str (b, end, ": ");
  b = put_str (b, end, text);
  *b++ = 10;
  int created = 0;
  regs o = {{ 0xC0 | 8 | 3, (unsigned) log_path }};	/* OpenUp, must exist, no path */
  if (swix_regs (OS_Find, &o) || !o.r[0])
    {
      o.r[0] = 0x80 | 3;				/* OpenOut */
      o.r[1] = (unsigned) log_path;
      if (swix_regs (OS_Find, &o) || !o.r[0])
	return;
      created = 1;
    }
  unsigned h = o.r[0];
  regs x = {{ 2, h }};				/* OS_Args 2: its extent */
  swix_regs (OS_Args, &x);
  regs w = {{ 1, h, (unsigned) buf, (unsigned) (b - buf), x.r[2] }};
  swix_regs (OS_GBPB, &w);
  regs c = {{ 0, h }};
  swix_regs (OS_Find, &c);
  if (created)
    {
      regs f = {{ 18, (unsigned) log_path, 0xFFF }};	/* Text */
      swix_regs (OS_File, &f);
    }
}

static void
step (const char *what)
{
  regs r = {{ (unsigned) "V3DRender$Step", (unsigned) what, str_len (what), 0, 0 }};
  swix_regs (OS_SetVarVal, &r);
  log_text (what);
}

oserror *
mod_final (int fatal)
{
  log_text (fatal ? "final (fatal)" : "final");	/* (0.27) */
  pi4_poll = 0;
  deregister_risc3d ();
  twod_final ();			/* (0.17) GraphicsV released first */
  if (ticker_on)
    {
      regs t = {{ (unsigned) tick_entry, (unsigned) private_word }};
      swix_regs (OS_RemoveTickerEvent, &t);
      ticker_on = 0;
    }
  if (callback_pending)
    {
      regs r = {{ (unsigned) callback_entry, (unsigned) private_word }};
      swix_regs (OS_RemoveCallBack, &r);
      callback_pending = 0;
    }
  if (dev && inited)
    {
      v3d_fini (dev);			/* (it needs the interrupt to finish jobs) */
      /* the next driver (V3DDriver, say) may expect the MMU off */
      v3d_wr (dev, V3D_BANK_HUB, V3D_MMU_CTL, 0);
      v3d_wr (dev, V3D_BANK_HUB, V3D_MMUC_CONTROL, 0);
    }
  else if (dev)
    v3d_irq_disable (dev);		/* (0.24) a start that failed part way: no v3d_fini on it */
  inited = 0;
  if (vector_claimed)
    {
      hal (HAL_IRQDisable);
      regs r = {{ IRQ_DEVICE, (unsigned) irq_entry, (unsigned) private_word }};
      swix_regs (OS_ReleaseDeviceVector, &r);
      vector_claimed = 0;
    }
  if (dev && clock_raised && clock_before)
    {
      uint32_t now;
      pi4_set_clock (clock_before, &now);
    }
  pi4_memory_free ();
  pi4_dump_free ();
  pi4_pub_free ();			/* (0.59) */
  plat_free (dev);
  dev = 0;
  return 0;
}

static uint32_t parse_dec (const char *s);

/* a / b without the library's division (it needs raise) */
static uint32_t
div32 (uint32_t a, uint32_t b)
{
  uint32_t q = 0, r = 0;
  if (!b)
    return 0;
  for (int i = 31; i >= 0; i--)
    {
      r = r << 1 | ((a >> i) & 1);
      if (r >= b)
	{
	  r -= b;
	  q |= 1u << i;
	}
    }
  return q;
}

/* (0.27) t starts with the word w (any case), followed by a space, an
   = or the end */
static int
word_is (const char *t, const char *w)
{
  while (*w)
    if ((*t++ | 32) != *w++)
      return 0;
  return *t <= ' ' || *t == '=';
}

static oserror *init (const char *tail, void *pw);

/* (0.27) why start-up failed, in the log (once) */
static int failure_logged;

static void
log_failure (oserror *e)
{
  if (failure_logged)
    return;
  failure_logged = 1;
  char buf[200], *b = buf, *end = buf + sizeof buf - 1;
  b = put_str (b, end, "failed: ");
  b = put_hex (b, end, e->errnum);
  b = put_str (b, end, " ");
  b = put_str (b, end, e->errmess);
  *b = 0;
  log_text (buf);
}

oserror *
mod_init (const char *tail, int instance, void *pw)
{
  (void) instance;
  private_word = pw;
  failure_logged = 0;
  oserror *e = init (tail, pw);
  if (e)
    log_failure (e);
  return e;
}

/* (0.39) the area's size: the Size option, else V3DRender$Size, else
   1 GB; read at load and again at first use (when the area is made), so
   it can be set until a program first uses the GPU. Only address space,
   and now taken in pieces as BOs need it. */
static int size_option;

static void
area_size (void)
{
  if (!size_option)
    {
      char buf[16];
      pi4_area_mb = 0;
      regs r = {{ (unsigned) "V3DRender$Size", (unsigned) buf, sizeof buf - 1, 0, 0 }};
      if (!swix_regs (OS_ReadVarVal, &r))
	{
	  buf[r.r[2] < sizeof buf ? r.r[2] : sizeof buf - 1] = 0;
	  pi4_area_mb = parse_dec (buf);
	}
    }
  if (!pi4_area_mb)
    pi4_area_mb = 1024;
  if (pi4_area_mb < 16)
    pi4_area_mb = 16;
  if (pi4_area_mb > 2048)
    pi4_area_mb = 2048;
}

static oserror *
init (const char *tail, void *pw)
{
  while (tail && *tail == ' ')
    tail++;
  /* load options (0.09): NoWFI, Size <MB>; else V3DRender$Size (MB).
     (0.27) Whole words now (0.09-0.26 took any word starting "no" as
     NoWFI). For diagnosis: NoIRQ (the interrupt isn't claimed; waits
     poll the GPU), NoRISC3D (not registered with RISC3D), LowMem (no
     pages asked for above 1 GB), Log <file> (or V3DRender$Log). */
  /* (0.33) no options given: V3DRender$Options, so the diagnostic
     options can be had when RISC3D's !Boot loads V3DRender at start-up
     (Chris Hughes's CM4 fails only then) */
  static char opt_var[128];
  int any = 0;
  for (const char *t = tail; t && *t >= ' '; t++)
    any |= *t > ' ';
  if (!any)
    {
      regs r = {{ (unsigned) "V3DRender$Options", (unsigned) opt_var, sizeof opt_var - 1, 0, 3 }};
      if (!swix_regs (OS_ReadVarVal, &r) && r.r[2] < sizeof opt_var)
	{
	  opt_var[r.r[2]] = 0;
	  tail = opt_var;
	}
    }
  pi4_no_wfi = 0;
  pi4_low_mem = 0;
  pi4_free_only = 1;			/* (0.50) the default: never move another's pages */
  early = 0;
  pi4_poll = 0;
  no_irq = no_risc3d = 0;
  first_irq = first_irq_due = 0;
  logged_once = 0;
  log_path[0] = 0;
  pi4_area_mb = 0;
  pi4_piece_mb = 0;
  twod_wanted = TWOD_OFF;
  for (const char *t = tail; t && *t >= ' ';)
    {
      while (*t == ' ')
	t++;
      if (*t == '-')
	t++;
      if (word_is (t, "nowfi"))
	pi4_no_wfi = 1;
      else if (word_is (t, "noirq"))
	no_irq = 1;
      else if (word_is (t, "norisc3d"))
	no_risc3d = 1;
      else if (word_is (t, "lowmem"))
	pi4_low_mem = 1;
      else if (word_is (t, "early"))
	early = 1;			/* (0.35) memory at load, as before */
      else if (word_is (t, "piece"))	/* (0.39) Piece <MB>: the area's pieces (16-128) */
	{
	  t += 5;
	  while (*t == ' ' || *t == '=')
	    t++;
	  pi4_piece_mb = parse_dec (t);
	}
      else if (word_is (t, "freeonly"))
	pi4_free_only = 1;		/* (0.35) never move another module's pages;
					   (0.50) the default */
      else if (word_is (t, "movepages"))
	pi4_free_only = 0;		/* (0.50) 0.35-0.49's default: named pages above
					   1 GB even if in use (RISC OS moves them) */
      else if (t[0] == '2' && (t[1] | 32) == 'd')
	twod_wanted = (t[2] | 32) == 'a' || (t[3] | 32) == 'a' ? TWOD_ASYNC : TWOD_ON;
      else if (word_is (t, "log") || ((t[0] | 32) == 'l' && (t[1] | 32) == 'o' && (t[2] | 32) == 'g' && t[3] == '='))
	{
	  t += 3;
	  while (*t == ' ' || *t == '=')
	    t++;
	  uint32_t n = 0;
	  while (t[n] > ' ' && n < sizeof log_path - 1)
	    {
	      log_path[n] = t[n];
	      n++;
	    }
	  log_path[n] = 0;
	}
      else if ((t[0] | 32) == 's' && (t[1] | 32) == 'i' && (t[2] | 32) == 'z' && (t[3] | 32) == 'e')
	{
	  t += 4;
	  while (*t == ' ' || *t == '=')
	    t++;
	  pi4_area_mb = parse_dec (t);
	}
      while (*t > ' ')
	t++;
    }
  if (!log_path[0])
    {
      regs r = {{ (unsigned) "V3DRender$Log", (unsigned) log_path, sizeof log_path - 1, 0, 3 }};
      if (!swix_regs (OS_ReadVarVal, &r))
	log_path[r.r[2] < sizeof log_path ? r.r[2] : sizeof log_path - 1] = 0;
      else
	log_path[0] = 0;
    }
  size_option = pi4_area_mb != 0;
  area_size ();
  if (!twod_wanted)
    {
      /* (0.17) V3DRender$2D: on, async or off */
      char buf[8];
      regs r = {{ (unsigned) "V3DRender$2D", (unsigned) buf, sizeof buf - 1, 0, 0 }};
      if (!swix_regs (OS_ReadVarVal, &r))
	{
	  buf[r.r[2] < sizeof buf ? r.r[2] : sizeof buf - 1] = 0;
	  twod_wanted = (buf[0] | 32) == 'a' ? TWOD_ASYNC
	    : (buf[0] | 32) == 'o' && (buf[1] | 32) == 'n' ? TWOD_ON : TWOD_OFF;
	}
    }

  step ("1 checks");
  if (log_path[0])
    {
      char buf[200], *b = buf, *end = buf + sizeof buf - 1;
      b = put_str (b, end, "options:");
      if (pi4_no_wfi) b = put_str (b, end, " NoWFI");
      if (no_irq) b = put_str (b, end, " NoIRQ");
      if (no_risc3d) b = put_str (b, end, " NoRISC3D");
      if (pi4_low_mem) b = put_str (b, end, " LowMem");
      if (!pi4_free_only) b = put_str (b, end, " MovePages");
      if (early) b = put_str (b, end, " Early");
      b = put_str (b, end, " Size ");
      b = put_dec (b, end, pi4_area_mb);
      b = put_str (b, end, " MB; ");
      regs m = {{ 8 | 1 << 8 }};		/* OS_Memory 8: DRAM pages */
      if (!swix_regs (OS_Memory, &m))
	{
	  b = put_dec (b, end, m.r[1] >> 8);
	  b = put_str (b, end, " MB of RAM");
	}
      *b = 0;
      log_text (buf);
    }
  if (module_present ("V3DDriver"))
    return ERR (err_v3ddriver);
  if (pi4_soc () != 3)
    return ERR (err_notpi4);
  step ("2 map");
  oserror *e = pi4_map ();
  if (e)
    return e;
  step ("3 power");
  e = pi4_power_on (&mapped_up);
  if (e)
    return e;

  step ("4 probe");
  dev = plat_alloc (sizeof *dev);
  if (!dev)
    return ERR (err_mem);
  dev->ver = V3D_GEN_42;
  dev->stats.first_hang.q = dev->stats.last_hang.q = ~0u;	/* (0.35) none yet, before v3d_init too */
  if (v3d_hw_probe (dev))
    {
      plat_free (dev);
      dev = 0;
      return ERR (err_nogpu);
    }
  pi4_cache_init ();
  look_for_mwc ();
  /* (0.35) The GPU's memory (its 256 MB area, the page table and the
     binner's reserve) and its interrupt are taken when it is first used
     (a program opening it, or the desktop's 2D), not at load: RISC OS's
     start-up isn't disturbed, and machines that never draw on the GPU
     give nothing up. Early takes them at load, as before. */
  if (early)
    {
      e = gpu_up ();
      if (e)
	goto fail;
    }

  if (no_risc3d)
    step ("8 not registered with RISC3D (NoRISC3D)");
  else
    {
      step ("8 RISC3D");
      register_risc3d ();
    }
  twod_init (dev, pw);
  if (twod_wanted != TWOD_OFF && !gpu_up ())
    twod_set (twod_wanted);		/* (0.17) the desktop's copies (0.35: the GPU taken for them now) */
  step ("ready");
  return 0;

fail:
  log_failure (e);
  mod_final (1);
  return e;
}

/* (0.35) the GPU's memory and interrupt, on first use (see init) */
static oserror *
gpu_up (void)
{
  if (inited)
    return 0;
  if (!dev)
    return ERR (err_nogpu);
  step ("5 memory");
  area_size ();				/* (0.39) as it is now */
  oserror *e = pi4_memory (dev);
  if (e)
    goto fail;
  /* (0.48) how much is kept and claimed ahead, by the RAM: on a Pi
     with more than 1.5 GB, 32 MB of each (Strada's first page load
     makes about 30 MB of buffers); else 16 kept, 8 ahead. Set before
     v3d_init (which takes the core's defaults where these are 0), and
     not if *V3DRender pool has set them */
  apply_settings ();			/* (0.51) as set, else the defaults by RAM */
  {
    regs m = {{ 8 | 1 << 8 }};		/* OS_Memory 8: DRAM pages */
    if (!swix_regs (OS_Memory, &m))
      dev->keep_cap = m.r[1] / 4;	/* (0.51) programs' peaks: a quarter of the RAM at most */
  }
  step ("6 init");
  if (v3d_init (dev))
    {
      e = ERR (err_mem);
      goto fail;
    }
  inited = 1;
  dev->sleep_on = sleep_wanted;		/* (0.52) */
  requests_zero ();			/* (0.57) the GPU's busy time from here */
  apply_settings ();			/* (0.51) again: v3d_init takes 0 as "its default" */
  if (!ticker_on)
    {
      regs t = {{ 4, (unsigned) tick_entry, (unsigned) private_word }};	/* every 5 cs */
      ticker_on = !swix_regs (OS_CallEvery, &t);
    }
  if (no_irq)
    {
      step ("7 interrupt not claimed (NoIRQ): waits poll the GPU");
      pi4_poll = dev;
      step ("GPU ready");
      return 0;
    }
  step ("7 interrupt");
  regs h = {{ 0, 0, 0, 0, 0, 0, 0, 0, 1, HAL_IRQClear }};	/* OS_Hardware 1 */
  e = swix_regs (OS_Hardware, &h);
  if (!e && !h.r[0])
    e = ERR (err_nogpu);		/* (0.24) no HAL_IRQClear: never call 0 */
  if (e)
    goto fail_irq;
  hal_irqclear = (void *) h.r[0];
  hal_sb = h.r[1];
  if (log_path[0])
    {
      char buf[80], *b = buf, *end = buf + sizeof buf - 1;
      b = put_str (b, end, "HAL_IRQClear at ");
      b = put_hex (b, end, h.r[0]);
      b = put_str (b, end, ", static base ");
      b = put_hex (b, end, h.r[1]);
      *b = 0;
      log_text (buf);
    }
  regs c = {{ IRQ_DEVICE, (unsigned) irq_entry, (unsigned) private_word }};
  e = swix_regs (OS_ClaimDeviceVector, &c);
  if (e)
    goto fail_irq;
  vector_claimed = 1;
  e = hal (HAL_IRQEnable);
  if (e)
    goto fail_irq;
  step ("GPU ready");
  return 0;

fail_irq:
  /* polled instead: the GPU still works, more slowly */
  log_failure (e);
  if (vector_claimed)
    {
      regs rel = {{ IRQ_DEVICE, (unsigned) irq_entry, (unsigned) private_word }};
      swix_regs (OS_ReleaseDeviceVector, &rel);
      vector_claimed = 0;
    }
  pi4_poll = dev;
  step ("7 interrupt failed: waits poll the GPU");
  return 0;

fail:
  log_failure (e);
  pi4_memory_free ();
  dev->pt = 0;				/* (nothing taken: v3d_service stays idle) */
  dev->area = 0;
  dev->area_pages = 0;
  return e;
}

/* ---- *commands ---- */

/* (0.39) a file's owner for *V3DRender: the Wimp task's name, if it is
   still running */
static void
write_task (uint32_t task)
{
  if (!task)
    {
      write0 ("not a Wimp task");
      return;
    }
  regs r = {{ task }};
  if (!swix_regs (0x42680, &r) && r.r[0])	/* TaskManager_TaskNameFromHandle */
    {
      char name[40];
      const char *n = (const char *) r.r[0];
      uint32_t i = 0;
      while (i < sizeof name - 1 && n[i] >= ' ')
	{
	  name[i] = n[i];
	  i++;
	}
      name[i] = 0;
      write0 (name);
      return;
    }
  write0 ("task &");
  write_hex8 (task);
  write0 (", no longer running");
}


static void
line (const char *label, uint32_t v)
{
  write0 (label);
  write_dec (v);
  newline ();
}

static void
hex (const char *label, uint32_t v)
{
  write0 (label);
  write0 ("&");
  write_hex8 (v);
}

/* the registers when a job was found hung (0.05) */
static void
show_hang (const char *what, const struct v3d_hang *h)
{
  if (h->q == ~0u)
    return;
  write0 (what);
  write0 (": ");
  /* (a switch, not a table of pointers: the module isn't relocated) */
  switch (h->q)
    {
    case V3D_BIN: write0 ("bin"); break;
    case V3D_RENDER: write0 ("render"); break;
    case V3D_TFU: write0 ("TFU"); break;
    case V3D_CSD: write0 ("compute"); break;
    default: write0 ("?"); break;
    }
  write0 (" job");
  if (h->start || h->end)
    {
      hex (", list ", h->start);
      hex (" to ", h->end);
    }
  newline ();
  hex ("  CT0 CS ", h->ct0cs); hex (" CA ", h->ct0ca); hex (" EA ", h->ct0ea); hex (" RA ", h->ct0ra);
  newline ();
  hex ("  CT1 CS ", h->ct1cs); hex (" CA ", h->ct1ca); hex (" EA ", h->ct1ea); hex (" RA ", h->ct1ra);
  newline ();
  hex ("  PCS ", h->pcs); hex (" BFC ", h->bfc); hex (" RFC ", h->rfc); hex (" ERR_STAT ", h->err_stat);
  newline ();
  hex ("  FDBGO ", h->fdbgo); hex (" FDBGB ", h->fdbgb); hex (" FDBGR ", h->fdbgr); hex (" FDBGS ", h->fdbgs);
  newline ();
  hex ("  BPCA ", h->bpca); hex (" BPCS ", h->bpcs); hex (" BPOA ", h->bpoa); hex (" BPOS ", h->bpos);
  newline ();
  if (h->words_at)
    {
      hex ("  at ", h->words_at);
      write0 (":");
      for (int i = 0; i < 8; i++)
	hex (" ", h->words[i]);
      newline ();
    }
}

static const char *
skip0 (const char *s)
{
  while (*s)
    s++;
  return s + 1;
}

static uint32_t
parse_dec (const char *s)
{
  uint32_t v = 0;
  while (*s == ' ')
    s++;
  while (*s >= '0' && *s <= '9')
    v = v * 10 + (uint32_t) (*s++ - '0');
  return v;
}

oserror *
mod_command (int index, const char *tail, int argc)
{
  if (!dev)
    return 0;
  if (index == 0 && argc > 0)
    {
      while (*tail == ' ')
	tail++;
      if ((tail[0] | 32) == 'r' && (tail[1] | 32) == 'e' && (tail[2] | 32) == 'q')
	{
	  /* (0.56) requests [zero] */
	  while (*tail > ' ')
	    tail++;
	  while (*tail == ' ')
	    tail++;
	  if ((tail[0] | 32) == 'z' && inited)
	    {
	      unsigned st = plat_irq_off ();
	      memset (dev->stats.req_calls, 0, sizeof dev->stats.req_calls);
	      memset (dev->stats.req_ns, 0, sizeof dev->stats.req_ns);
	      memset (dev->stats.req_wait_ns, 0, sizeof dev->stats.req_wait_ns);
	      dev->stats.sleeps_asked = dev->stats.sleeps_claimed = 0;
	      dev->stats.nested_eintr = 0;
	      dev->stats.risc3d_waits = dev->stats.risc3d_wait_timeouts = 0;	/* (0.62) */
	      dev->stats.stale_presents = 0;
	      dev->stats.cpu_reads = dev->stats.cpu_read_kb = 0;	/* (0.63) */
	      dev->stats.pub_held = dev->stats.pub_shared_invals = 0;	/* (0.59) */
	      plat_irq_restore (st);
	      requests_zero ();			/* (0.57) */
	      return 0;
	    }
	  show_requests ();
	  return 0;
	}
      if ((tail[0] | 32) == 'p' && (tail[1] | 32) == 'r')	/* (0.42) presents */
	{
	  show_presents ();
	  return 0;
	}
      if ((tail[0] | 32) == 'p')		/* (0.25) pool <MB>: 0 keeps none */
	{
	  while (*tail > ' ')
	    tail++;
	  while (*tail == ' ')
	    tail++;
	  if (*tail < '0' || *tail > '9')
	    return ERR (err_syntax);
	  int kept = (int) parse_dec (tail), ahead = -2;	/* (-2: left as it is) */
	  /* (0.48) *V3DRender pool <MB> reserve <MB>: how much of it is
	     claimed ahead (no more than the pool; 0: none) */
	  while (*tail >= '0' && *tail <= '9')
	    tail++;
	  while (*tail == ' ')
	    tail++;
	  if ((tail[0] | 32) == 'r')
	    {
	      while (*tail > ' ')
		tail++;
	      while (*tail == ' ')
		tail++;
	      if (*tail < '0' || *tail > '9')
		return ERR (err_syntax);
	      ahead = (int) parse_dec (tail);
	    }
	  memory_settings (kept, ahead);	/* (0.51) as RISC3D's reason 8 */
	  return 0;
	}
      /* (0.45) *V3DRender counters [<event> ...|off]: the performance
	 counters selected (as RISC3D reason 7, the last select wins);
	 with nothing after it, the totals so far */
      if ((tail[0] | 32) == 'c' && (tail[1] | 32) == 'o')
	{
	  while (*tail > ' ')
	    tail++;
	  while (*tail == ' ')
	    tail++;
	  if (*tail < ' ')
	    {
	      show_counters ();
	      return 0;
	    }
	  uint32_t ev[V3D_PCTR_SLOTS], n = 0;
	  if ((tail[0] | 32) != 'o')
	    while (*tail >= '0' && *tail <= '9')
	      {
		if (n == V3D_PCTR_SLOTS)
		  return ERR (err_pctr_select);
		ev[n++] = parse_dec (tail);
		while (*tail > ' ')
		  tail++;
		while (*tail == ' ')
		  tail++;
	      }
	  oserror *e = n ? gpu_up () : 0;
	  if (e)
	    return e;
	  /* (no owner: a command's selection counts until it's changed or
	     stopped, not until whichever task was current ends) */
	  if (inited && v3d_pctr_select (dev, ev, n, 0))
	    return ERR (err_pctr_select);
	  return 0;
	}
      /* (0.41) *V3DRender trace on|off; claim batch <n> | small on|off */
      if ((tail[0] | 32) == 't')
	{
	  while (*tail > ' ')
	    tail++;
	  while (*tail == ' ')
	    tail++;
	  trace_on = (tail[1] | 32) == 'n';
	  log_text (trace_on ? "trace on" : "trace off");
	  return 0;
	}
      if ((tail[0] | 32) == 'c' && (tail[1] | 32) == 'l')
	{
	  while (*tail > ' ')
	    tail++;
	  while (*tail == ' ')
	    tail++;
	  if ((tail[0] | 32) == 'b')
	    {
	      while (*tail > ' ')
		tail++;
	      while (*tail == ' ')
		tail++;
	      uint32_t n = parse_dec (tail);
	      pi4_claim_batch = n < 1 ? 1 : n > 1024 ? 1024 : n;
	    }
	  else if ((tail[0] | 32) == 's')
	    {
	      while (*tail > ' ')
		tail++;
	      while (*tail == ' ')
		tail++;
	      pi4_claim_small = (tail[1] | 32) == 'n';
	    }
	  else if ((tail[0] | 32) == 'f')
	    {
	      /* (0.48) *V3DRender claim free on|off: the FreeOnly option
		 while running, to compare the claims' cost */
	      while (*tail > ' ')
		tail++;
	      while (*tail == ' ')
		tail++;
	      pi4_free_only = (tail[1] | 32) == 'n';
	    }
	  else
	    return ERR (err_syntax);
	  pi4_trace ("claim batch, small", pi4_claim_batch, (uint32_t) pi4_claim_small);
	  return 0;
	}
      /* (0.52) *V3DRender sleep on|off: waits a program asks for let
	 UnixLib run its other threads (OS_UpCall 6) */
      if ((tail[0] | 32) == 's' && (tail[1] | 32) == 'l')
	{
	  while (*tail > ' ')
	    tail++;
	  while (*tail == ' ')
	    tail++;
	  if ((tail[0] | 32) != 'o' || ((tail[1] | 32) != 'n' && (tail[1] | 32) != 'f'))
	    return ERR (err_syntax);
	  sleep_setting ((tail[1] | 32) == 'n');
	  return 0;
	}
      /* (0.66) *V3DRender cache auto|whole|address (plat_pi4.c) */
      if (word_is (tail, "cache"))
	{
	  tail += 5;
	  while (*tail == ' ')
	    tail++;
	  int m = word_is (tail, "auto") ? 0 : word_is (tail, "whole") ? 1 : word_is (tail, "address") ? 2 : -1;
	  if (m < 0)
	    return ERR (err_syntax);
	  pi4_cache_mode = m;
	  return 0;
	}
      /* (0.40) *V3DRender scale draw|compute: how PRESENT scales */
      if ((tail[0] | 32) == 's')
	{
	  while (*tail > ' ')
	    tail++;
	  while (*tail == ' ')
	    tail++;
	  if ((tail[0] | 32) == 'd')
	    {
	      dev->present.draw = 1;
	      while (*tail > ' ')
		tail++;
	      while (*tail == ' ')
		tail++;
	      if (*tail >= '0' && *tail <= '9')	/* (variants: see v3d_present.c) */
		dev->present.draw_debug = parse_dec (tail);
	    }
	  else if ((tail[0] | 32) == 'c')
	    dev->present.draw = 0;
	  else
	    return ERR (err_syntax);
	  return 0;
	}
      /* *V3DRender 2D on|async|off (0.17) */
      if (tail[0] != '2' || (tail[1] | 32) != 'd')
	return ERR (err_syntax);
      tail += 2;
      while (*tail == ' ')
	tail++;
      if ((tail[0] | 32) == 'a' && (tail[1] | 32) == 'l')	/* 2D alongside on|off (0.21) */
	{
	  while (*tail > ' ')
	    tail++;
	  while (*tail == ' ')
	    tail++;
	  if ((tail[0] | 32) != 'o' || ((tail[1] | 32) != 'n' && (tail[1] | 32) != 'f'))
	    return ERR (err_syntax);
	  twod.alongside = (tail[1] | 32) == 'n';
	  return 0;
	}
      if ((tail[0] | 32) == 'z')		/* 2D zero: the counters (0.19) */
	{
	  twod_zero ();
	  return 0;
	}
      if ((tail[0] | 32) == 'l')		/* 2D limits [5 numbers] (0.18) */
	{
	  uint32_t v[5];
	  int n = 0;
	  while (*tail > ' ')
	    tail++;
	  for (;;)
	    {
	      while (*tail == ' ')
		tail++;
	      if (*tail < '0' || *tail > '9')
		break;
	      if (n == 5)
		return ERR (err_syntax);
	      v[n++] = parse_dec (tail);
	      while (*tail > ' ')
		tail++;
	    }
	  if (*tail >= ' ' || (n != 0 && n != 5))
	    return ERR (err_syntax);
	  twod_limits (v, n);
	  return 0;
	}
      if ((tail[0] | 32) == 'f')		/* 2D fills on|off */
	{
	  while (*tail > ' ')
	    tail++;
	  while (*tail == ' ')
	    tail++;
	  if ((tail[0] | 32) != 'o' || ((tail[1] | 32) != 'n' && (tail[1] | 32) != 'f'))
	    return ERR (err_syntax);
	  twod.fills = (tail[1] | 32) == 'n';
	  return 0;
	}
      int mode = (tail[0] | 32) == 'a' ? TWOD_ASYNC
	: (tail[0] | 32) == 'o' && (tail[1] | 32) == 'n' ? TWOD_ON
	: (tail[0] | 32) == 'o' && (tail[1] | 32) == 'f' ? TWOD_OFF : -1;
      if (mode < 0)
	return ERR (err_syntax);
      return desktop_2d (mode);		/* (0.28) as RISC3D's reason 5 */
    }
  if (index == 2)
    {
      /* *V3DDump <file>: the first hung job's dump (0.06) */
      uint32_t bytes;
      void *d = pi4_dump (&bytes);
      if (!d)
	{
	  write0 ("No job has hung since V3DRender was loaded.");
	  newline ();
	  return 0;
	}
      regs r = {{ 10, (unsigned) tail, 0xFFD, 0, (unsigned) d, (unsigned) d + bytes }};
      return swix_regs (OS_File, &r);
    }
  if (index == 4)
    {
      /* *V3DReset [all] (0.10) */
      int all = argc > 0 && (tail[0] | 32) == 'a';
      return recover (all, 1);
    }
  if (index == 3)
    {
      /* *V3DPower [cycle] (0.08) */
      if (argc > 0)
	{
	  int open = 0;
	  for (int i = 0; i < V3D_MAX_FILES; i++)
	    open += dev->files[i].used && !v3d_internal_file (dev, i);
	  if (open || !v3d_idle (dev))
	    {
	      write0 ("The GPU is in use: close the programs using it first.");
	      newline ();
	      return 0;
	    }
	  oserror *e = pi4_power_cycle ();
	  if (e)
	    return e;
	  if (inited)
	    v3d_gpu_reset_now (dev);		/* the reset, gates, MMU and interrupts */
	  write0 ("The V3D's power domain was turned off and on again.");
	  newline ();
	}
      uint32_t dom, g = pi4_pm_grafx ();
      oserror *e = pi4_domain (&dom);
      write0 ("Firmware V3D power domain: ");
      write0 (e ? e->errmess : dom == 1 ? "on" : dom == 0 ? "off" : "not known to the firmware");
      newline ();
      hex ("PM_GRAFX ", g);
      static const char names[] = "POWUP\0POWOK\0ISPOW\0MEMREP\0MRDONE\0ISFUNC\0RSTN\0";
      const char *n = names;
      write0 (":");
      for (int b = 0; b < 7; b++, n = skip0 (n))
	if (g & (1u << b))
	  {
	    write0 (" ");
	    write0 (n);
	  }
      if (g & (1u << 12))
	write0 (" ENAB");
      newline ();
      return 0;
    }
  if (index == 1)
    {
      uint32_t hz, max = 0;
      if (argc > 0)
	{
	  if (!v3d_idle (dev))
	    return 0;
	  oserror *e = pi4_set_clock (parse_dec (tail) * 1000000, &hz);
	  if (e)
	    return e;
	  clock_raised = 0;
	}
      oserror *e = pi4_clock (&hz, &max);
      if (e)
	return e;
      write0 ("V3D clock: ");
      write_dec (hz / 1000000);
      write0 (" MHz (maximum ");
      write_dec (max / 1000000);
      write0 (" MHz)");
      newline ();
      return 0;
    }

  v3d_service (dev);
  struct v3d_stats *s = &dev->stats;
  write0 ("V3D ");
  write_dec ((unsigned) dev->ver / 10);
  write0 (".");
  write_dec ((unsigned) dev->ver % 10);
  write0 (" rev ");
  write_dec ((unsigned) dev->rev);
  write0 (", HUB_IDENT1 &");
  write_hex8 (dev->ident[1]);
  write0 (mapped_up ? " (already running at load)" : " (powered up at load)");
  newline ();
  uint32_t hz = 0;
  pi4_clock (&hz, 0);
  line ("Clock (MHz):           ", hz / 1000000);
  uint32_t arm = 0, arm_max = 0;
  if (!pi4_arm_clock (&arm, &arm_max))
    {
      write0 ("ARM clock (MHz):       ");
      write_dec (arm / 1000000);
      write0 (" (the firmware's most: ");
      write_dec (arm_max / 1000000);
      write0 (")");
      uint32_t meas = 0, tc = 0, tmax = 0, thr = 0;
      if (!pi4_arm_health (&meas, &tc, &tmax, &thr))
	{
	  write0 ("; measured ");		/* (0.42) */
	  write_dec (meas / 1000000);
	  newline ();
	  write0 ("Temperature (C):       ");
	  write_dec (tc / 1000);
	  write0 (" (the firmware throttles at ");
	  write_dec (tmax / 1000);
	  write0 ("); throttling now:");
	  throttle_bits (thr);
	  write0 ("; since start-up:");
	  throttle_bits (thr >> 16);
	}
      newline ();
    }
  write0 ("Buffer memory (KB):    ");
  if (!inited)
    {
      /* (0.35) */
      write0 ("none yet: taken when a program first uses the GPU (up to ");
      write_dec (pi4_area_mb * 1024);
      write0 (")");
      newline ();
      goto memory_done;
    }
  /* (0.39) the area grows in pieces as buffers need it */
  {
    uint32_t kb, pieces = pi4_area_made (&kb);
    write0 ("up to ");
    write_dec (dev->area_pages * 4);
    write0 ("; address space taken now ");
    write_dec (kb);
    write0 (" in ");
    write_dec (pieces);
    write0 (pieces == 1 ? " piece" : " pieces");
    /* (0.55) the first piece is asked for at 64 MB at most */
    uint32_t asked = dev->area_pages < (1u << dev->seg_shift) ? dev->area_pages : 1u << dev->seg_shift;
    if (asked > 16384)
      asked = 16384;
    if (dev->seg_shift && dev->seg_base[0] && dev->seg_pages[0] < asked)
      {
	write0 (" (RISC OS gave less than the ");
	write_dec (asked * 4);
	write0 (" asked for)");
      }
    if (dev->stats.segs_grown)
      {
	write0 (" (");
	write_dec (dev->stats.segs_grown);
	write0(" added as buffers needed them, ");
	write_dec (dev->stats.segs_shrunk);
	write0(" given back)");
      }
    if (dev->stats.segs_failed)		/* (0.43) */
      {
	write0 ("; ");
	write_dec (dev->stats.segs_failed);
	write0 (" times RISC OS wouldn't make another piece");
      }
    newline ();
  }
  /* (0.30) the BO table, and buffers refused */
  write0 ("  buffers (BOs):       ");
  {
    uint32_t used = 0;
    for (uint32_t b = 1; b < dev->nbos; b++)
      used += dev->bos[b].used;
    write_dec (used);
    write0 (" of ");
    write_dec (dev->nbos - 1);
    write0 (" (grows to 65535)");
  }
  newline ();
  if (dev->stats.bo_refused)
    {
      write0 ("  refused:             ");
      write_dec (dev->stats.bo_refused);
      write0 (" (no handle ");
      write_dec (dev->stats.refused_handles);
      write0 (", BO table full ");
      write_dec (dev->stats.refused_table);
      write0 (", no room in the area ");
      write_dec (dev->stats.refused_space);
      write0 (", no memory from RISC OS ");
      write_dec (dev->stats.refused_memory);
      write0 ("); the last was ");
      write_dec (dev->stats.refused_last_bytes);
      write0 (" bytes");
      newline ();
    }
  /* (0.39) whose: a program that ended without closing the GPU (one
     that isn't a Wimp task, or that died) keeps its buffers until
     *V3DReset all or a restart, so "in use" counts them (David Sharp) */
  line ("  in use (KB):         ", dev->pages_used * 4);
  for (int f = 0; f < V3D_MAX_FILES; f++)
    {
      struct v3d_file *file = &dev->files[f];
      if (!file->used)
	continue;
      uint32_t pages = 0;
      for (uint32_t h = 1; h < file->nhandles; h++)
	if (file->handles[h] && !dev->bos[file->handles[h]].imported)
	  pages += dev->bos[file->handles[h]].npages;
      write0 ("    file ");
      write_dec ((unsigned) f);
      if (v3d_internal_file (dev, f))
	write0 (f == dev->present.file ? " (PRESENT's own)" : " (desktop 2D's own)");
      else
	{
	  write0 (" (");
	  write_task (file->owner);
	  write0 (")");
	}
      write0 (": ");
      write_dec (pages * 4);
      write0 (" KB");
      if (file->reserve)
	{
	  write0 (file->keep_only ? ", keep up to " : ", expects ");	/* (0.49, 0.51) RESERVE */
	  write_dec (file->reserve * 4);
	  write0 (" KB");
	}
      if (file->peak > file->pages)
	{
	  write0 (", most ");		/* (0.51) kept for it up to its peak */
	  write_dec (file->peak * 4);
	  write0 (" KB");
	}
      newline ();
    }
  /* (0.25) freed BOs' pages kept for the next */
  write0 ("  kept for reuse (KB): ");
  write_dec (dev->pool_pages * 4);
  write0 (" (up to ");
  write_dec (dev->pool_max * 4);
  write0 (", kept between programs too); claimed ahead: ");	/* (0.48) */
  write_dec (v3d_ahead_target (dev) * 4);	/* (0.49) with programs' reserves */
  write0 (" KB, ");
  write_dec (dev->stats.pages_ahead * 4);
  write0 (" KB so far");
  newline ();
  /* (0.12) how much of it is above 1 GB, out of the VideoCore's reach */
  uint32_t high, low, big, super;
  count_pages (&high, &low, &big, &super);
  line ("  above 1 GB (KB):     ", high * 4);
  line ("  below 1 GB (KB):     ", low * 4);
  line ("  in 1 MB entries (KB):", super * 4);
  line ("  in 64 KB entries (KB):", big * 4);
  uint64_t pt = pi4_pt_pa ();
  write0 ("Page table at:         &");
  if (pt >> 32)
    {
      write_hex8 ((uint32_t) (pt >> 32));
      write0 ("_");
    }
  write_hex8 ((uint32_t) pt);
  write0 (pt >= 0x40000000u ? " (above 1 GB)" : " (below 1 GB)");
  if (pi4_pt_moved)
    write0 ("; pages in use were moved to make it (no free 4 MB)");	/* (0.54) */
  newline ();
  if (pi4_free_only)
    line ("Free pages only: runs passed over (in use): ", pi4_free_skips);	/* (0.35; 0.50 default) */
memory_done:;
  int n = 0;
  for (int i = 0; i < V3D_MAX_FILES; i++)
    n += dev->files[i].used && !v3d_internal_file (dev, i);
  line ("Files open:            ", (unsigned) n);
  /* (0.52) */
  write0 (sleep_wanted ? "Sleeping waits:        on; " : "Sleeping waits:        off; ");
  write_dec (s->sleeps_asked);
  write0 (" asked, ");
  write_dec (s->sleeps_claimed);
  write0 (" taken");
  newline ();
  line ("Bin jobs:              ", s->jobs[V3D_BIN]);
  line ("Render jobs:           ", s->jobs[V3D_RENDER]);
  line ("TFU jobs:              ", s->jobs[V3D_TFU]);
  line ("Compute jobs:          ", s->jobs[V3D_CSD]);
  /* (0.13) time on the GPU, as Linux's fdinfo */
  write0 ("GPU time (ms):         bin ");
  write_dec ((uint32_t) (s->busy_ns[V3D_BIN] / 1000000u));
  write0 (", render ");
  write_dec ((uint32_t) (s->busy_ns[V3D_RENDER] / 1000000u));
  write0 (", TFU ");
  write_dec ((uint32_t) (s->busy_ns[V3D_TFU] / 1000000u));
  write0 (", compute ");
  write_dec ((uint32_t) (s->busy_ns[V3D_CSD] / 1000000u));
  newline ();
  line ("Interrupts:            ", s->irqs);
  line ("  with nothing to do:  ", s->irqs_empty);
  line ("Binner overflows:      ", s->overflows);
  line ("  with no memory left: ", s->overflow_misses);
  line ("  given late:          ", s->overflow_late);	/* (0.39) */
  line ("Timeouts:              ", s->timeouts);
  line ("Resets:                ", s->resets);
  line ("  jobs run again after:", s->requeued);
  /* (0.15) the CPU's cache work for cached and imported BOs */
  write0 ("Cache maintenance:     ");
  write_dec (s->cache_cleans);
  write0 (" cleans, ");
  write_dec (s->cache_invals);
  write0 (" invalidates (");
  write_dec (s->cache_deferred);
  write0 (" put off), ");
  write_dec ((uint32_t) (s->cache_ns / 1000000u));
  write0 (" ms; whole cache ");
  write_dec (pi4_cache_whole);
  write0 (" times (from ");
  write_dec (pi4_cache_threshold () / 1024);
  write0 (" KB); ");
  write_dec (s->cache_skipped);		/* (0.40) */
  write0 (" not needed (promised at an import), ");
  write_dec (s->read_only_skips);	/* (0.66) */
  write0 (" (only read)");
  newline ();
  write0 ("  big buffers:         ");	/* (0.66) */
  write0 (pi4_cache_mode == 1 ? "the whole cache at once (set)" : pi4_cache_mode == 2 ? "by address (set)"
	  : pi4_mwc ? "by address, for every core (MWC is loaded)" : "the whole cache at once");
  write0 ("; presents cleaned ");
  write_dec (s->present_cleans);
  write0 (", ");
  write_dec (s->present_clean_kb);
  write0 (" KB");
  newline ();
  /* (0.17) the desktop's copies and fills */
  write0 ("Desktop copies (2D):   ");
  write0 (twod.mode == TWOD_OFF ? (twod.stopped ? "off (stopped after the GPU failed)" : "off")
	  : twod.mode == TWOD_ASYNC ? "on, not waited for" : "on");
  if (twod.mode != TWOD_OFF && !twod.fills)
    write0 (", fills off");
  if (twod.mode != TWOD_OFF && twod.alongside)
    write0 (", alongside programs");
  if (twod.mode != TWOD_OFF && twod.screen_ok && twod.screen_why)
    {
      write0 (" (not used: ");
      write0 (twod_why_text (twod.screen_why));
      write0 (")");
    }
  newline ();
  if (twod.offered || twod.fills_offered)
    {
      write0 ("  copies by the GPU:   ");
      write_dec (twod.claimed);
      write0 (" of ");
      write_dec (twod.offered);
      write0 (" (");
      write_dec (twod.scrolls);
      write0 (" scrolls; ");
      write_dec (twod.small);
      write0 (" small)");
      newline ();
      write0 ("  fills by the GPU:    ");
      write_dec (twod.fills_claimed);
      write0 (" of ");
      write_dec (twod.fills_offered);
      write0 (" (");
      write_dec (twod.fills_small);
      write0 (" small, ");
      write_dec (twod.fills_pattern);
      write0 (" patterned)");
      newline ();
      write0 ("  GPU work:            ");
      write_dec (dev->twod.tiles);
      write0 (" tiles, ");
      write_dec ((uint32_t) (dev->twod.ns / 1000000u));
      write0 (" ms; waited ");
      write_dec (dev->twod.waits);
      write0 (" times; ");
      write_dec (twod.bank_flips);
      write0 (" bank changes");
      newline ();
      /* (0.19) where an op's time goes, in microseconds an op */
      {
	uint32_t n = twod.claimed + twod.fills_claimed, gpu_us = 0;
	if (n)
	  {
	    write0 ("  us an op (claimed):  ");
	    write_dec (div32 (twod.us_claimed, n));
	    write0 (" in GraphicsV: list ");
	    write_dec (div32 (dev->twod.us_build, n));
	    write0 (", submit ");
	    write_dec (div32 (dev->twod.us_submit, n));
	    write0 (", wait ");
	    write_dec (div32 (dev->twod.us_wait, n));
	    (void) gpu_us;
	    newline ();
	  }
	uint32_t left = twod.offered + twod.fills_offered - n;
	if (left)
	  {
	    write0 ("  us an op (left):     ");
	    write_dec (div32 (twod.us_left, left));
	    newline ();
	  }
      }
      if (twod.lim[0] != 1024 || twod.lim[1] != 8 || twod.lim[2] != 4096
	  || twod.lim[3] != 16 || twod.lim[4] != 0)
	{
	  write0 ("  limits (changed):    copies ");
	  write_dec (twod.lim[0]);
	  write0 (" bytes, ");
	  write_dec (twod.lim[1]);
	  write0 (" rows; fills ");
	  write_dec (twod.lim[2]);
	  write0 (" bytes, ");
	  write_dec (twod.lim[3]);
	  write0 (" rows, ");
	  write_dec (twod.lim[4]);
	  write0 (" a tile");
	  newline ();
	}
      write0 ("  left to the CPU:     ");
      write_dec (dev->twod.busy);
      write0 (" GPU busy with 3D, ");
      write_dec (twod.no_screen);
      write0 (" screen, ");
      write_dec (twod.disabled);
      write0 (" acceleration off, ");
      write_dec (twod.irqs_off);
      write0 (" interrupts off, ");
      write_dec (twod.prog_open);
      write0 (" a program using the GPU, ");
      write_dec (twod.errors);
      write0 (" errors");
      newline ();
    }
  /* (0.25) CREATE_BO's cost */
  if (s->bo_creates)
    {
      write0 ("Buffers made:          ");
      write_dec (s->bo_creates);
      write0 (" (");
      write_dec (s->bo_from_pool);
      write0 (" all from kept pages); ");
      write_dec (s->pages_reused);
      write0 (" pages reused, ");
      write_dec (s->pages_claimed);
      write0 (" claimed from RISC OS");
      newline ();
      write0 ("  time each (us):      ");
      write_dec ((uint32_t) (s->create_ns / 1000u / s->bo_creates));
      write0 (" (zeroing ");
      write_dec ((uint32_t) (s->zero_ns / 1000u / s->bo_creates));
      write0 (", finding pages ");		/* (0.40) */
      write_dec ((uint32_t) (pi4_find_ns / 1000u / s->bo_creates));
      write0 (", claiming them ");
      write_dec ((uint32_t) (pi4_claim_ns / 1000u / s->bo_creates));
      write0 (", of which mapping ");
      write_dec ((uint32_t) (pi4_map_ns / 1000u / s->bo_creates));
      write0 (")");
      newline ();
      write0 ("  small, the kernel's pages: ");	/* (0.40) */
      write_dec (pi4_small_quick);
      write0 (" (");
      write_dec (pi4_small_low);
      write0 (" given back: below 1 GB); claims of up to ");
      write_dec (pi4_claim_batch);		/* (0.41) */
      write0 (pi4_claim_small ? " pages a call, small on" : " pages a call, small off");
      write0 (pi4_free_only ? ", free pages only" : ", moving pages in use");	/* (0.48; 0.50) */
      write0 (trace_on ? ", traced" : "");
      newline ();
    }
  /* (0.31) DRM_IOCTL_RISCOS_PRESENT */
  const struct v3d_present *pr = &dev->present;
  if (pr->presents || pr->probes || pr->refused)
    {
      write0 ("Presents:              ");
      write_dec (pr->presents);
      write0 (" (");
      write_dec (pr->rects);
      write0 (" rectangles, ");
      write_dec (pr->jobs);
      write0 (" jobs, ");
      write_dec (pr->direct);
      write0 (" UIF straight, ");
      write_dec (pr->edges);
      write0 (" UIF edges, ");
      write_dec (pr->untiled);
      write0 (" UIF frames untiled, ");
      write_dec (pr->scaled);
      write0 (" scaled, ");
      write_dec (pr->drawn_rects);	/* (0.40) */
      write0 (pr->draw ? " rectangles drawn, scaling by drawing); " : " rectangles drawn, scaling by compute); ");
      write_dec (pr->probes);
      write0 (" checks");
      newline ();
      if (pr->clipped_away)
	line ("  rectangles off screen:", pr->clipped_away);
      if (pr->refused)
	{
	  write0 ("  refused:            ");
	  write_dec (pr->refused);
	  write0 (" (last error ");
	  write_dec (pr->last_error);
	  write0 (")");
	  newline ();
	}
    }
  if (s->page_moves)
    {
      write0 ("Pages moved by the OS: ");
      write_dec (s->pages_moved);
      write0 (" imported pages, ");
      write_dec (s->page_moves);
      write0 (" times (the GPU waited)");
      newline ();
    }
  if (s->import_waits)			/* (0.60) */
    {
      write0 ("Imported memory let go of while the GPU used it: ");
      write_dec (s->import_waits);
      write0 (" times (waited for its jobs; ");
      write_dec (s->import_wait_timeouts);
      write0 (" over 2 s, its program's jobs ended)");	/* (0.66) */
      newline ();
    }
  if (dev->pctr.n)			/* (0.45) */
    {
      write0 ("Performance counters:  ");
      write_dec (dev->pctr.n);
      write0 (dev->pctr.n == 1 ? " event counted, " : " events counted, ");
      if (dev->pctr.owner)
	{
	  write0 ("for ");
	  write_task (dev->pctr.owner);
	}
      else
	write0 ("from *V3DRender counters");
      write0 ("; ");
      write_dec (dev->pctr.samples);
      write0 (" samples");
      newline ();
    }
  line ("MMU errors:            ", s->mmu_errors);
  if (s->mmu_errors)
    {
      write0 ("  last: client ");
      write0 (v3d_axi_client (s->mmu_last_client));
      write0 (", page address &");
      write_hex8 (s->mmu_last_addr);
      write0 (", status &");
      write_hex8 (s->mmu_last_sts);
      newline ();
    }
  show_hang ("First hang", &s->first_hang);
  if (s->timeouts > 1)
    show_hang ("Last hang", &s->last_hang);
  for (unsigned i = pi4_log_next > PI4_LOG ? pi4_log_next - PI4_LOG : 0; i < pi4_log_next; i++)
    {
      write0 ("Log: ");
      write0 (pi4_log[i % PI4_LOG].msg);
      write0 (" &");
      write_hex8 (pi4_log[i % PI4_LOG].value);
      newline ();
    }
  return 0;
}
