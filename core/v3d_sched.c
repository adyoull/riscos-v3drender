/* v3d_sched.c: queues, fences and the hang check.

   Linux's v3d driver uses the DRM GPU scheduler: one entity per client
   and queue, jobs that wait for their dependencies' fences, one job at a
   time on the hardware per queue, a timeout that resets the GPU when a
   job stops making progress. This is the same, for one CPU with no
   threads:

   - A fence is (queue, number). Each queue numbers its jobs from 1 in the
     order they are submitted and finishes them in that order, so
     "completed[q] >= n" says whether job n on queue q is done.
   - v3d_pump starts every job that can start: the head of each queue,
     when the queue's hardware is free and the job's dependencies are
     done. It runs from the interrupt handler when a job finishes, and
     from the SWI that submits. Cache-clean jobs (after compute) run in
     v3d_pump itself, as Linux runs them on the CPU.
   - Finished jobs go on a list; v3d_service, at the next call into the
     driver with interrupts on, lets go of their buffers and checks for
     hangs (Linux's timeout: 500 ms without progress).
   - Jobs from all clients share each queue in submission order (Linux:
     FIFO between entities; one entity per client).

   SPDX-License-Identifier: GPL-2.0-or-later
   Copyright (C) 2018 Broadcom (the Linux scheduler this follows)
   Copyright (c) 2026 Andrew Youll */
#include "v3d.h"

int
v3d_fence_done (struct v3d_dev *v3d, struct v3d_fence f)
{
  return f.seq == 0 || (int32_t) (v3d->completed[f.q] - f.seq) >= 0;
}

static int
deps_done (struct v3d_dev *v3d, const struct v3d_job *job)
{
  for (int q = 0; q < V3D_NQ; q++)
    if (job->dep[q] && (int32_t) (v3d->completed[q] - job->dep[q]) < 0)
      return 0;
  return 1;
}

static struct v3d_job *
pop (struct v3d_dev *v3d, int q)
{
  struct v3d_job *job = v3d->head[q];
  v3d->head[q] = job->next;
  if (!job->next)
    v3d->tail[q] = 0;
  job->next = 0;
  return job;
}

/* (0.59) done[] in the published area */
static void
pub_done (struct v3d_dev *v3d, int q, uint32_t seq)
{
  plat_barrier ();			/* what the job's finish means is visible first */
  ((volatile uint32_t *) (v3d->pub + V3D_PUB_DONE))[q] = seq;
}

/* (0.59) whether a finished job leaves CPU cache work that a reader of
   done[] relies on: a BO the CPU caches and reads, in memory every task
   sees (the application slot's is the file's own requests' work, and
   programs with such memory don't read done[]), of a file that asked
   for the area (others keep 0.58's cache work, in their own requests) */
static int
needs_shared_caches (struct v3d_dev *v3d, const struct v3d_job *job)
{
  for (uint32_t i = 0; i < job->nbos && i < job->nwritten; i++)
    {
      const struct v3d_bo *b = &v3d->bos[job->bos[i]];
      if (v3d_bo_cpu_cached (b) && !b->no_cpu_reads && !b->task_local && b->file >= 0
	  && v3d->files[b->file].pub_on)	/* (only programs that read done[]) */
	return 1;
    }
  return 0;
}

static void
retire (struct v3d_dev *v3d, struct v3d_job *job)
{
  v3d->completed[job->q] = job->seq;
  if (job->failed)
    v3d->lost[job->q] = job->seq;	/* (0.62) RISC3D_Wait's -EIO */
  if (v3d->pub)
    {
      /* (0.59) published at once, unless cache work must come first
	 (then v3d_service, soon, from a callback) */
      if (!v3d->pub_hold[job->q] && needs_shared_caches (v3d, job))
	{
	  v3d->pub_hold[job->q] = 1;
	  v3d->stats.pub_held++;
	}
      if (v3d->pub_hold[job->q])
	v3d->pub_due = 1;
      else
	pub_done (v3d, job->q, job->seq);
    }
  v3d->stats.jobs[job->q]++;
  job->next = v3d->retired;
  v3d->retired = job;
  if (v3d->sleepers)
    v3d_sleep_wake (v3d, -1);		/* (0.52) any job: fences may be shared */
}

/* (0.52) Interrupts off. Sets the marked poll words of a file (or of
   every file, file -1) and unmarks them. */
void
v3d_sleep_wake (struct v3d_dev *v3d, int file)
{
  int woke = 0;
  for (int f = 0; f < V3D_MAX_FILES; f++)
    if ((file < 0 || f == file) && v3d->sleep_mask[f])
      {
	uint32_t m = v3d->sleep_mask[f];
	for (int i = 0; i < V3D_SLEEP_SLOTS; i++)
	  if (m & (1u << i))
	    {
	      v3d->poll[f][i] = 1;
	      v3d->sleepers--;
	    }
	v3d->sleep_mask[f] = 0;
	woke = 1;
      }
  if (woke)
    plat_wake ();
}

/* (0.52) From the ticker, interrupts off: wakes the waits that have
   passed their deadlines. */
void
v3d_sleep_deadlines (struct v3d_dev *v3d)
{
  if (!v3d->sleepers)
    return;
  int64_t now = v3d_now_ns ();
  int woke = 0;
  for (int f = 0; f < V3D_MAX_FILES; f++)
    for (int i = 0; v3d->sleep_mask[f] && i < V3D_SLEEP_SLOTS; i++)
      if (v3d->sleep_mask[f] & (1u << i) && v3d->sleep_deadline[f][i] != INT64_MAX
	  && now >= v3d->sleep_deadline[f][i])
	{
	  v3d->poll[f][i] = 1;
	  v3d->sleep_mask[f] &= ~(1u << i);
	  v3d->sleepers--;
	  woke = 1;
	}
  if (woke)
    plat_wake ();
}

/* (0.53) a word for this wait: the next one not marked (a marked one is
   a parked thread's; all marked: share the next, as all are set at once) */
static int
sleep_slot (struct v3d_dev *v3d, int file)
{
  unsigned s = plat_irq_off ();
  int i = v3d->sleep_next[file] % V3D_SLEEP_SLOTS;
  for (int n = 0; n < V3D_SLEEP_SLOTS; n++, i = (i + 1) % V3D_SLEEP_SLOTS)
    if (!(v3d->sleep_mask[file] & (1u << i)))
      break;
  v3d->sleep_next[file] = (uint8_t) ((i + 1) % V3D_SLEEP_SLOTS);
  plat_irq_restore (s);
  return i;
}

static void
sleep_mark (struct v3d_dev *v3d, int file, int slot, int64_t deadline_ns)
{
  unsigned s = plat_irq_off ();
  v3d->poll[file][slot] = 0;
  if (!(v3d->sleep_mask[file] & (1u << slot)))
    {
      v3d->sleep_mask[file] |= 1u << slot;
      v3d->sleepers++;
    }
  v3d->sleep_deadline[file][slot] = deadline_ns;
  plat_irq_restore (s);
}

static void
sleep_unmark (struct v3d_dev *v3d, int file, int slot)
{
  unsigned s = plat_irq_off ();
  if (v3d->sleep_mask[file] & (1u << slot))
    {
      v3d->sleep_mask[file] &= ~(1u << slot);
      v3d->sleepers--;
    }
  plat_irq_restore (s);
}

/* Interrupts off. */
void
v3d_job_done (struct v3d_dev *v3d, int q, int failed)
{
  struct v3d_job *job = v3d->active[q];
  if (!job)
    return;
  v3d->active[q] = 0;
  job->failed = (uint8_t) failed;
  /* (0.13) its time on the GPU, as Linux's v3d_job_update_stats */
  uint64_t now = plat_time_ns ();
  uint64_t ns = now - job->start_ns;
  /* (0.57) the last engine going idle ends a busy stretch */
  int others = 0;
  for (int i = 0; i < V3D_HW_QUEUES; i++)
    others |= v3d->active[i] != 0;
  if (!others && v3d->busy_since)
    {
      v3d->stats.gpu_busy_ns += now - v3d->busy_since;
      v3d->busy_since = 0;
    }
  v3d->stats.busy_ns[q] += ns;
  if (job->file >= 0 && job->file < V3D_MAX_FILES && v3d->files[job->file].used)
    {
      v3d->files[job->file].busy_ns[q] += ns;
      v3d->files[job->file].done[q]++;
    }
  /* A render job whose bin job failed isn't run: its tile lists aren't
     there (Linux: the bin fence's error ends the render job unrun). */
  if (failed && q == V3D_BIN && job->a.cl.render)
    job->a.cl.render->skip = 1;
  retire (v3d, job);
}

/* Interrupts off. Starts everything that can start. */
void
v3d_pump (struct v3d_dev *v3d)
{
  int progress;
  if (v3d->hold)
    return;				/* (0.23) pages are moving */
  do
    {
      progress = 0;
      for (int q = 0; q < V3D_HW_QUEUES; q++)
	if (!v3d->active[q] && v3d->head[q] && deps_done (v3d, v3d->head[q]))
	  {
	    struct v3d_job *job = pop (v3d, q);
	    if (job->skip)
	      {
		job->failed = 1;
		retire (v3d, job);
		progress = 1;
		continue;
	      }
	    job->started = 1;
	    job->start_cs = 0;		/* v3d_service sets it */
	    job->start_ns = plat_time_ns ();
	    if (!v3d->busy_since)	/* (0.57) the GPU goes from idle to busy */
	      v3d->busy_since = job->start_ns ? job->start_ns : 1;
	    v3d->active[q] = job;
	    plat_barrier ();
	    v3d_run_job (v3d, job);
	    progress = 1;
	  }
      while (v3d->head[V3D_CACHE_CLEAN]
	     && deps_done (v3d, v3d->head[V3D_CACHE_CLEAN]))
	{
	  struct v3d_job *job = pop (v3d, V3D_CACHE_CLEAN);
	  uint64_t t0 = plat_time_ns ();
	  v3d_clean_caches (v3d);
	  uint64_t ns = plat_time_ns () - t0;
	  v3d->stats.busy_ns[V3D_CACHE_CLEAN] += ns;
	  if (job->file >= 0 && job->file < V3D_MAX_FILES && v3d->files[job->file].used)
	    {
	      v3d->files[job->file].busy_ns[V3D_CACHE_CLEAN] += ns;
	      v3d->files[job->file].done[V3D_CACHE_CLEAN]++;
	    }
	  retire (v3d, job);
	  progress = 1;
	}
    }
  while (progress);
}

struct v3d_job *
v3d_job_alloc (struct v3d_dev *v3d)
{
  for (;;)
    {
      unsigned s = plat_irq_off ();
      struct v3d_job *job = v3d->free_jobs;
      if (job)
	v3d->free_jobs = job->next;
      plat_irq_restore (s);
      if (job)
	{
	  memset (job, 0, sizeof *job);
	  job->file = -1;
	  job->nwritten = ~0u;		/* (0.66) all of its BOs, unless told */
	  return job;
	}
      /* all in use: wait for some to finish. (0.66) Finished ones are
	 taken back before asking whether any are left to wait for: if
	 the last finished just then, the submit failed */
      uint32_t seen = v3d->events;
      v3d_service (v3d);
      if (v3d->free_jobs || v3d->retired)
	continue;
      if (v3d_idle (v3d))
	return 0;			/* (can't happen) */
      plat_wait (&v3d->events, seen);
    }
}

/* Gives the job its number and queues it. Interrupts off. */
void
v3d_push_job (struct v3d_dev *v3d, struct v3d_job *job)
{
  job->seq = ++v3d->emitted[job->q];
  if (job->seq == 0)			/* (after 2^32 jobs: 0 means "none") */
    job->seq = ++v3d->emitted[job->q];
  job->next = 0;
  if (v3d->tail[job->q])
    v3d->tail[job->q]->next = job;
  else
    v3d->head[job->q] = job;
  v3d->tail[job->q] = job;
}

static void
release_job (struct v3d_dev *v3d, struct v3d_job *job)
{
  for (uint32_t i = 0; i < job->nbos; i++)
    {
      /* (0.11) the CPU's copy of a cached or imported BO is invalidated
	 before its file next sees it (v3d_file_caches, in its context) */
      struct v3d_bo *b = &v3d->bos[job->bos[i]];
      if (v3d_bo_cpu_cached (b) && i >= job->nwritten)
	v3d->stats.read_only_skips++;	/* (0.66) unchanged by this job */
      else if (v3d_bo_cpu_cached (b) && b->no_cpu_reads)
	v3d->stats.cache_skipped++;	/* (0.40) promised */
      else if (v3d_bo_cpu_cached (b) && !b->stale && b->file >= 0
	  && v3d->files[b->file].used)
	{
	  b->stale = 1;
	  v3d->files[b->file].nstale++;
	}
      v3d_bo_put (v3d, job->bos[i]);
    }
  if (job->bos != job->few)
    plat_free (job->bos);
  /* binner overflow memory goes back to the pool (Linux frees it with
     the render job) */
  for (uint32_t i = 0; i < job->noverflow; i++)
    {
      unsigned s = plat_irq_off ();
      if (v3d->noverflow_pool < V3D_OVERFLOW_POOL)
	{
	  v3d->overflow_pool[v3d->noverflow_pool++] = job->overflow[i];
	  job->overflow[i] = 0;
	}
      plat_irq_restore (s);
      if (job->overflow[i])
	v3d_bo_put (v3d, job->overflow[i]);
    }
  unsigned s = plat_irq_off ();
  job->next = v3d->free_jobs;
  v3d->free_jobs = job;
  plat_irq_restore (s);
}

/* A hang: Linux's v3d_gpu_reset_for_timeout. The guilty job (the one
   that hung) is ended as failed. Since 0.13 the innocent ones, on the
   other queues, go back to the front of their queues and run again
   (Linux: drm_sched_resubmit_jobs): a render job's hang no longer loses
   the next frame's bin job too. A reset asked for (v3d_cancel_all) ends
   every job, as before. */
void
v3d_gpu_reset_now (struct v3d_dev *v3d)
{
  /* the first hung job's BOs, before anything is released (0.06) */
  for (int q = 0; q < V3D_HW_QUEUES; q++)
    if (v3d->active[q] && v3d->active[q]->guilty)
      v3d_dump_hang (v3d, v3d->active[q]);
  v3d_pctr_sample (v3d);		/* (0.45) a reset clears the counters */
  unsigned s = plat_irq_off ();
  v3d->reset_needed = 0;
  v3d_reset (v3d);
  for (int q = 0; q < V3D_HW_QUEUES; q++)
    if (v3d->active[q])
      {
	/* Linux counts the reset against the file whose job hung (its
	   CONTEXT_RESET_COUNTER), and against everyone (GLOBAL) */
	struct v3d_job *job = v3d->active[q];
	if (job->guilty && job->file >= 0 && job->file < V3D_MAX_FILES
	    && v3d->files[job->file].used)
	  v3d->files[job->file].resets++;
	if (!job->guilty && !v3d->reset_asked)
	  {
	    v3d->active[q] = 0;		/* innocent: again, from the start */
	    job->started = 0;
	    job->start_cs = job->first_cs = 0;
	    job->next = v3d->head[q];
	    v3d->head[q] = job;
	    if (!v3d->tail[q])
	      v3d->tail[q] = job;
	    v3d->stats.requeued++;
	    continue;
	  }
	v3d_job_done (v3d, q, 1);
      }
  v3d_pump (v3d);
  plat_irq_restore (s);
}

/* (0.10) Recovery: every queued job is ended unrun and every running one
   by a GPU reset, so that whatever programs left behind (a job that never
   ends, work queued behind it) is gone. Their fences are signalled, as
   failed. Interrupts on. */
void
v3d_cancel_all (struct v3d_dev *v3d)
{
  struct v3d_job *queued[V3D_NQ];
  unsigned s = plat_irq_off ();
  for (int q = 0; q < V3D_NQ; q++)
    {
      queued[q] = v3d->head[q];
      v3d->head[q] = v3d->tail[q] = 0;
    }
  plat_irq_restore (s);
  v3d->reset_asked = 1;
  v3d_gpu_reset_now (v3d);		/* ends the running jobs */
  v3d->reset_asked = 0;
  s = plat_irq_off ();
  for (int q = 0; q < V3D_NQ; q++)
    while (queued[q])
      {
	struct v3d_job *job = queued[q];
	queued[q] = job->next;
	job->next = 0;
	job->failed = 1;
	retire (v3d, job);			/* in order: after the running one */
      }
  plat_irq_restore (s);
  v3d_service (v3d);			/* lets go of their buffers */
}

/* (0.66) A program's jobs ended, others' left alone: the waiting ones
   aren't run (each is passed over when its turn comes), a running one is
   ended by a reset, as a hung one is. For imported memory that must go
   back while a long job still uses it. Interrupts on. */
void
v3d_end_file_jobs (struct v3d_dev *v3d, int f)
{
  int running = 0;
  unsigned s = plat_irq_off ();
  for (int q = 0; q < V3D_NQ; q++)
    {
      for (struct v3d_job *job = v3d->head[q]; job; job = job->next)
	if (job->file == f)
	  job->skip = 1;
      if (q < V3D_HW_QUEUES && v3d->active[q] && v3d->active[q]->file == f)
	{
	  v3d->active[q]->guilty = 1;
	  running = 1;
	}
    }
  plat_irq_restore (s);
  if (running)
    v3d_gpu_reset_now (v3d);
}

/* (0.66) The waiting jobs that hold a BO aren't run. */
void
v3d_end_bo_jobs (struct v3d_dev *v3d, int bo)
{
  unsigned s = plat_irq_off ();
  for (int q = 0; q < V3D_NQ; q++)
    for (struct v3d_job *job = v3d->head[q]; job; job = job->next)
      for (uint32_t i = 0; i < job->nbos; i++)
	if (job->bos[i] == bo)
	  job->skip = 1;
  plat_irq_restore (s);
}

/* With interrupts on, at each call into the driver. */
void
v3d_service (struct v3d_dev *v3d)
{
  if (!v3d->pt)
    return;				/* (0.35) the GPU's memory not taken yet */
  v3d_pctr_sample (v3d);		/* (0.45) only if counters are selected */
  unsigned s = plat_irq_off ();
  struct v3d_job *done = v3d->retired;
  v3d->retired = 0;
  /* (0.59) the held queues' finished jobs so far: their BOs are marked
     stale by release_job below, then invalidated, then published */
  uint32_t target[V3D_NQ];
  int due = v3d->pub && v3d->pub_due;
  if (due)
    {
      v3d->pub_due = 0;
      for (int q = 0; q < V3D_NQ; q++)
	target[q] = v3d->completed[q];
    }
  plat_irq_restore (s);
  while (done)
    {
      struct v3d_job *next = done->next;
      release_job (v3d, done);
      done = next;
    }
  if (due)
    {
      for (int f = 0; f < V3D_MAX_FILES; f++)
	if (v3d->files[f].used && v3d->files[f].pub_on && v3d->files[f].nstale)
	  v3d_file_caches (v3d, f, 0);
      s = plat_irq_off ();
      for (int q = 0; q < V3D_NQ; q++)
	if (v3d->pub_hold[q])
	  {
	    pub_done (v3d, q, target[q]);
	    if (v3d->completed[q] == target[q])
	      v3d->pub_hold[q] = 0;	/* nothing newer: published as they come again */
	    else
	      v3d->pub_due = 1;		/* newer ones finished meanwhile: again */
	  }
      int again = v3d->pub_due;
      plat_irq_restore (s);
      if (again)
	plat_later ();
    }

  /* (0.26) not where RISC OS memory can't be claimed or given back:
     then the platform calls in again from somewhere it can */
  if (v3d->no_page_ops)
    {
      if (v3d->noverflow_pool < V3D_OVERFLOW_POOL / 2)
	v3d->page_work_due = 1;
    }
  else if (v3d->page_work_due)
    {
      v3d->page_work_due = 0;
      v3d_pool_trim (v3d, v3d_pool_keep (v3d));	/* (0.48) kept with no program too */
    }

  /* (0.39) segments emptied by jobs released after the last program
     went */
  if (v3d->seg_shift && !v3d->no_page_ops && !v3d_programs_open (v3d))
    v3d_area_shrink (v3d);

  /* keep the binner's overflow memory topped up */
  while (!v3d->no_page_ops && v3d->noverflow_pool < V3D_OVERFLOW_POOL / 2)
    {
      int bo;
      if (v3d_bo_create (v3d, V3D_OVERFLOW_BYTES, &bo))
	break;
      v3d->bos[bo].overflow = 1;
      s = plat_irq_off ();
      v3d->overflow_pool[v3d->noverflow_pool++] = (uint16_t) bo;
      plat_irq_restore (s);
    }
  /* (0.39) a bin job that found the pool empty is still waiting */
  if (v3d->oom_waiting && v3d->noverflow_pool)
    {
      s = plat_irq_off ();
      if (v3d->oom_waiting && v3d->active[V3D_BIN])
	{
	  v3d->stats.overflow_late++;
	  v3d_overflow_supply (v3d);
	}
      v3d->oom_waiting = 0;
      plat_irq_restore (s);
    }

  /* the hang check, every 10 cs at most */
  uint32_t now = plat_time_cs ();
  if (now - v3d->last_check_cs >= 10)
    {
      v3d->last_check_cs = now;
      s = plat_irq_off ();
      for (int q = 0; q < V3D_HW_QUEUES; q++)
	{
	  struct v3d_job *job = v3d->active[q];
	  if (!job)
	    continue;
	  if (!job->start_cs)
	    job->start_cs = job->first_cs = now | 1;
	  else if (now - job->start_cs >= V3D_TIMEOUT_CS)
	    {
	      if (v3d_job_progressing (v3d, job)
		  && now - job->first_cs < V3D_HARD_TIMEOUT_CS)
		job->start_cs = now | 1;	/* skip the reset; re-arm */
	      else
		{
		  v3d->stats.timeouts++;
		  v3d_record_hang (v3d, job);
		  job->guilty = 1;
		  v3d->reset_needed = 1;
		}
	    }
	}
      plat_irq_restore (s);
    }
  if (v3d->reset_needed)
    v3d_gpu_reset_now (v3d);
}

int64_t
v3d_now_ns (void)
{
  return (int64_t) plat_time_cs () * 10000000;
}

/* Waits until all (or, all = 0, any) of the fences are done, or the
   deadline passes (INT64_MAX: never; 0 or past: just look). 0 or
   -V3D_ETIME; *first = the first done, for "any". */
static int
fences_done (struct v3d_dev *v3d, const struct v3d_fence *f, int n, int all,
	     int *first)
{
  int done = 0, firstdone = -1;
  for (int i = 0; i < n; i++)
    if (v3d_fence_done (v3d, f[i]))
      {
	done++;
	if (firstdone < 0)
	  firstdone = i;
      }
  if (first)
    *first = firstdone < 0 ? 0 : firstdone;
  return all ? done == n : (done > 0 || n == 0);
}

/* (0.62) carry_on: a claimed UpCall never ends the wait with EINTR (as
   with sleep off): RISC3D_Wait's rule, where the caller sees only done,
   timed out or a real error */
static int
wait_fences (struct v3d_dev *v3d, int file, const struct v3d_fence *f, int n,
	     int all, int64_t deadline_ns, int *first, int carry_on)
{
  /* (0.56) every wait a program asked for makes the UpCall, marked as
     V3DRender's, so MWC can serve forwarded SWIs inside it; `sleep`
     says only whether a claim ends the request with EINTR */
  int may_sleep = file >= 0 && file < V3D_MAX_FILES;
  int ends = v3d->sleep_on && !carry_on;
  int slot = may_sleep ? sleep_slot (v3d, file) : 0;
  uint32_t opened = may_sleep ? v3d->opened[file] : 0;
  for (;;)
    {
      uint32_t seen = v3d->events;	/* (0.66) before looking */
      v3d_service (v3d);
      /* (0.52) marked before looking, so a job finishing from here on
	 sets the word */
      if (may_sleep)
	sleep_mark (v3d, file, slot, deadline_ns);
      if (fences_done (v3d, f, n, all, first))
	{
	  if (may_sleep)
	    sleep_unmark (v3d, file, slot);
	  return 0;
	}
      if (deadline_ns != INT64_MAX && v3d_now_ns () >= deadline_ns)
	{
	  if (may_sleep)
	    sleep_unmark (v3d, file, slot);
	  return -V3D_ETIME;
	}
      /* (0.58) A wait made from inside another wait's UpCall 6 (MWC 0.19
	 serves forwarded SWIs there) mustn't block: the outer wait can't
	 return until it does, and its GPU work may depend on what the
	 outer thread does next (Strada: 150-230 ms waits). End it at once
	 with EINTR; libdrm asks again later, from user mode. */
      if (may_sleep && v3d->in_upcall[file])
	{
	  sleep_unmark (v3d, file, slot);
	  v3d->stats.nested_eintr++;
	  return -V3D_EINTR;
	}
      uint64_t t = plat_time_ns ();	/* (0.56) the counter, not centiseconds */
      if (may_sleep)
	{
	  v3d->stats.sleeps_asked++;
	  v3d->in_upcall[file]++;
	  int taken = plat_sleep (&v3d->poll[file][slot], ends);
	  if (v3d->opened[file] != opened)
	    {
	      /* (0.66) the file was closed in there (and perhaps opened by
		 another program): nothing of it is this wait's any more */
	      v3d->wait_ns += plat_time_ns () - t;
	      return -V3D_EINVAL;
	    }
	  v3d->in_upcall[file]--;
	  if (taken)
	    {
	      v3d->stats.sleeps_claimed++;
	      /* A handler that slept here itself (TaskWindow) comes back
		 with the word set: look again. UnixLib's comes back at
		 once: the file stays marked, so the word is set when a
		 job finishes, and the program asks again. */
	      v3d_service (v3d);
	      if (fences_done (v3d, f, n, all, first))
		{
		  v3d->wait_ns += plat_time_ns () - t;
		  sleep_unmark (v3d, file, slot);
		  return 0;
		}
	      if (ends)
		{
		  v3d->wait_ns += plat_time_ns () - t;
		  return -V3D_EINTR;
		}
	      /* (0.56) sleep off: the wait carries on here */
	    }
	}
      plat_wait (&v3d->events, seen);
      v3d->wait_ns += plat_time_ns () - t;
    }
}

int
v3d_wait_fences_file (struct v3d_dev *v3d, int file,
		      const struct v3d_fence *f, int n, int all,
		      int64_t deadline_ns, int *first)
{
  return wait_fences (v3d, file, f, n, all, deadline_ns, first, 0);
}

int
v3d_wait_fences_carry_on (struct v3d_dev *v3d, int file,
			  const struct v3d_fence *f, int n, int64_t deadline_ns)
{
  return wait_fences (v3d, file, f, n, 1, deadline_ns, 0, 1);
}

int
v3d_wait_fences (struct v3d_dev *v3d, const struct v3d_fence *f, int n,
		 int all, int64_t deadline_ns, int *first)
{
  return v3d_wait_fences_file (v3d, -1, f, n, all, deadline_ns, first);
}

int
v3d_idle (struct v3d_dev *v3d)
{
  for (int q = 0; q < V3D_NQ; q++)
    if ((q < V3D_HW_QUEUES && v3d->active[q]) || v3d->head[q])
      return 0;
  return 1;
}
