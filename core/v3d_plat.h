/* v3d_plat.h: what the core needs from the machine it runs on. The
   RISC OS module (riscos/plat_pi4.c) and the host test (test/host)
   provide these.

   SPDX-License-Identifier: GPL-2.0-or-later
   Copyright (c) 2026 Andrew Youll */
#ifndef V3D_PLAT_H
#define V3D_PLAT_H

struct v3d_dev;

/* registers */
uint32_t v3d_rd (struct v3d_dev *v3d, int bank, uint32_t off);
void v3d_wr (struct v3d_dev *v3d, int bank, uint32_t off, uint32_t val);

/* BO pages: claim and map (writable by programs, not cached, bufferable)
   or unmap and release pages first .. first+n-1 of the area. */
int plat_pages_claim (struct v3d_dev *v3d, uint32_t first, uint32_t n, int cached);
/* (0.11) the physical address of the page at a logical address (0: not
   mapped); the CPU's data caches cleaned or invalidated by address */
uint64_t plat_virt_pa (uintptr_t va);
void plat_cache_clean (const void *p, uint32_t bytes);
void plat_cache_inval (const void *p, uint32_t bytes);	/* (0.14: clean and invalidate) */
void plat_pages_release (struct v3d_dev *v3d, uint32_t first, uint32_t n);
/* (0.39) make the area's segment seg (its CPU address in seg_base[seg],
   its pages in seg_pages[seg]; -1 if RISC OS won't), or give it back
   (none of its pages in use or claimed) */
int plat_area_grow (struct v3d_dev *v3d, uint32_t seg);
void plat_area_shrink (struct v3d_dev *v3d, uint32_t seg);
uint64_t plat_page_pa (struct v3d_dev *v3d, uint32_t page);	/* after claim */
/* (0.25) zero `bytes` (a multiple of 4 KB) at p, page aligned: the BO's
   CPU mapping, which is usually not cached, so in bursts */
void plat_zero_pages (void *p, uint32_t bytes);

/* the GPU's own reset line (Linux: reset_control_reset, or the bridge) */
void plat_gpu_reset (struct v3d_dev *v3d);

uint32_t plat_time_cs (void);		/* a monotonic centisecond clock */
uint64_t plat_time_ns (void);		/* (0.13) a finer one, for busy times; interrupts off too */
void plat_barrier (void);		/* the CPU's writes are in memory */
unsigned plat_irq_off (void);
void plat_irq_restore (unsigned state);
/* (0.52) asks whoever runs this program's threads to run others until
   *word isn't 0 (OS_UpCall 6): 1 if it was taken, 0 if not; and asks
   for that to be looked at soon (from the interrupt: OS_SetCallBack).
   (0.56) Marked as V3DRender's (r2 "V3DR"), made at every program wait,
   sleep on or off; `ends` (r3) says whether a claim ends the request
   with EINTR (sleep on) or the wait simply carries on (sleep off) */
int plat_sleep (volatile uint32_t *word, int ends);
void plat_wake (void);
void plat_wait (void);			/* until an interrupt, or a moment */
void *plat_alloc (size_t bytes);	/* zeroed; not with interrupts off */
void plat_free (void *p);
void plat_log (struct v3d_dev *v3d, const char *msg, uint32_t value);
/* memory for the hang dump (0.06), replacing any earlier one; 0 if none
   can be had. Not with interrupts off. */
void *plat_dump_buffer (uint32_t bytes);

#endif
