/* plat_pi4.h: the Pi 4 platform's own calls, for module.c.
   SPDX-License-Identifier: GPL-2.0-or-later
   Copyright (c) 2026 Andrew Youll */
#ifndef PLAT_PI4_H
#define PLAT_PI4_H
#include <stdint.h>

struct pmp { unsigned area; uint8_t *base; uint32_t pages; };

int pi4_soc (void);			/* 3 = BCM2711; -1 = no answer */
oserror *pi4_map (void);
oserror *pi4_power_on (int *was_up);
oserror *pi4_domain (uint32_t *state);
oserror *pi4_set_domain (uint32_t on);
oserror *pi4_power_cycle (void);
uint32_t pi4_pm_grafx (void);
int pi4_v3d_is_up (void);
oserror *pi4_memory (struct v3d_dev *v3d);
void pi4_memory_free (void);
oserror *pi4_clock (uint32_t *hz, uint32_t *max_hz);
oserror *pi4_set_clock (uint32_t hz, uint32_t *now);
void pmp_handler (void);		/* the veneer (header.s) */
struct v3d_dev;
extern int pi4_no_wfi;
extern int pi4_low_mem;
extern int pi4_free_only;		/* (0.35) */
extern uint32_t pi4_free_skips;	/* (0.35) */
extern int pi4_pt_moved;		/* (0.54) */
extern uint32_t pi4_area_clamp;		/* (0.30) */		/* (0.27) LowMem */
extern struct v3d_dev *pi4_poll;	/* (0.27) NoIRQ: waits poll this device */
extern uint32_t pi4_area_mb;	/* the BO area asked for (0.09); (0.39) the most it grows to */
uint32_t pi4_area_made (uint32_t *kb);
extern uint32_t pi4_piece_mb;
extern uint64_t pi4_find_ns, pi4_claim_ns, pi4_map_ns;
extern uint32_t pi4_small_quick, pi4_small_low;	/* (0.40) */
extern uint32_t pi4_claim_batch;		/* (0.41) */
extern int pi4_claim_small;
void pi4_trace (const char *what, uint32_t a, uint32_t b);	/* (0.41) module.c */
uint64_t pi4_pt_pa (void);
oserror *pi4_arm_clock (uint32_t *hz, uint32_t *max_hz);
oserror *pi4_arm_health (uint32_t *measured_hz, uint32_t *temp_mc, uint32_t *temp_max_mc, uint32_t *throttled);	/* (0.42) */
void pi4_cache_init (void);		/* (0.15) the kernel's whole-cache ARMops */
uint32_t pi4_cache_threshold (void);	/* 0: line by line only */
extern uint32_t pi4_cache_whole;
extern int pi4_cache_mode, pi4_mwc;	/* (0.66) */

#define PI4_LOG 8
struct pi4_log { const char *msg; uint32_t value; };
extern struct pi4_log pi4_log[PI4_LOG];
extern unsigned pi4_log_next;

/* the hang dump (0.06) */
void pi4_dump_free (void);
void pi4_pub_free (void);	/* (0.59) the published fences' area */
void *pi4_dump (uint32_t *bytes);

#endif
