/* plat_pi4.c: the Raspberry Pi 4 under RISC OS: registers, power, memory
   and the interrupt for the core (v3d_plat.h).

   The power-on sequence, the check for a V3D that is already running
   (so that reloading the module never resets a working GPU) and the
   reset sequence come from Rob Heaton's V3DDriver (GPL-2.0-or-later,
   github.com/robheaton/riscos-v3d, c/module.c v3d_hw_is_up,
   v3d_stop_bridge and v3d_power_on), proven on real Pi 4s; he took the
   register offsets and the sequence from rpi4-gpu-bare-metal-examples
   (MIT, Copyright (c) 2022 Random06457) and checked them against Linux's
   bcm2835-power.c. The firmware clock calls follow his v3d_clock.c.
   The interrupt is device 10 (iDev_GPU_VC3D: the V3D is VideoCore
   interrupt 10, GIC SPI 74), as in his v3d_irq.c.

   Memory:
   - The BOs: a physical memory pool (PMP) "V3DRender buffers". A BO's
     pages are claimed from RISC OS one by one, locked so that the OS
     never moves them, and mapped where the BO sits in the area, not
     cached but bufferable (Normal non-cacheable: Linux maps v3d BOs
     write-combined), readable and writable by programs (Mesa writes its
     command lists and vertices straight into them).
   - The GPU's page table: 4 MB, physically contiguous, in its own PMP,
     plus a page that the MMU sends illegal accesses to. Not accessible
     to programs.

   SPDX-License-Identifier: GPL-2.0-or-later
   Copyright (C) 2026 Rob Heaton (the Pi 4 power and reset sequences)
   Copyright (c) 2026 Andrew Youll */
#include "cmodule.h"
#include "v3d.h"
#include "v3d_regs.h"
#include "plat_pi4.h"

#define OS_ReadMonotonicTime	0x42
#define OS_Memory		0x68
#define BCMSupport_SendTempPropertyBuffer 0x591C5

/* the Pi 4's "low peripheral" physical addresses (as V3DDriver) */
#define PERIPHERAL_BASE	0xFE000000u
#define PM_BASE		(PERIPHERAL_BASE + 0x100000u)
#define PM_GRAFX	0x10Cu			/* from PM_BASE */
#define PM_PASSWORD	0x5A000000u
#define PM_V3DRSTN	(1u << 6)
#define V3D_BASE	(PERIPHERAL_BASE + 0xC00000u)	/* hub; core 0 at +0x4000 */
#define ASB_V3D_S_CTRL	0x11008u		/* from V3D_BASE */
#define ASB_V3D_M_CTRL	0x1100Cu
#define ASB_REQ_STOP	(1u << 0)
#define ASB_ACK		(1u << 1)

/* OS_DynamicArea */
#define DA_FLAG_NOT_DRAGGABLE	(1u << 7)
#define DA_FLAG_REQUIRES_PAGES	(1u << 8)
#define DA_FLAG_IS_PMP		(1u << 20)
#define PAGE_AP_USER_RW		0u
#define PAGE_AP_PRIVILEGED	2u
#define PAGE_NOT_CACHEABLE	(1u << 5)	/* bufferable: Normal, non-cacheable */
#define PAGE_LOCK		(1u << 15)
#define PAGE_CACHED_REQ		(1u << 31)	/* ours: map cacheable (0.11) */
#define DA_CLAIM_ANY		0xFFFFFFFEu	/* -2: the kernel picks */
#define DA_RELEASE		0xFFFFFFFFu	/* -1 */

struct pi4
{
  volatile uint32_t *v3d, *pm;		/* permanent mappings */
  struct pmp seg[V3D_MAX_SEGS], pt;	/* (0.39) the BO area's segments */
  uint32_t seg_shift;
};
static struct pi4 pi4;

/* ---- registers ---- */

uint32_t
v3d_rd (struct v3d_dev *v3d, int bank, uint32_t off)
{
  (void) v3d;
  if (bank > V3D_BANK_CORE0)
    return 0;				/* no SMS or bridge on the Pi 4 */
  return pi4.v3d[(bank * 0x4000u + off) / 4];
}

void
v3d_wr (struct v3d_dev *v3d, int bank, uint32_t off, uint32_t val)
{
  (void) v3d;
  if (bank <= V3D_BANK_CORE0)
    pi4.v3d[(bank * 0x4000u + off) / 4] = val;
}

#define REG(o) (pi4.v3d[(o) / 4])

/* ---- the firmware (V3DDriver's tag_call) ---- */

static oserror *
mailbox (uint32_t tag, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t *out0, uint32_t *out1)
{
  uint32_t req[9] = { sizeof req, 0, tag, 12, 0, a0, a1, a2, 0 }, resp[9];
  regs r = {{ (unsigned) req, (unsigned) resp, 0 }};
  oserror *e = swix_regs (BCMSupport_SendTempPropertyBuffer, &r);
  if (e)
    return e;
  if (out0)
    *out0 = resp[5];
  if (out1)
    *out1 = resp[6];
  return 0;
}

#define TAG_GET_BOARD_REVISION	0x00010002u
#define TAG_GET_CLOCK_STATE	0x00030001u
#define TAG_SET_CLOCK_STATE	0x00038001u
#define TAG_GET_CLOCK_RATE	0x00030002u
#define TAG_SET_CLOCK_RATE	0x00038002u
#define TAG_GET_MAX_CLOCK_RATE	0x00030004u
#define CLOCK_V3D		5u
#define TAG_GET_DOMAIN_STATE	0x00030030u	/* Linux's raspberrypi-power */
#define TAG_SET_DOMAIN_STATE	0x00038030u
#define DOMAIN_V3D		10u		/* RPI_POWER_DOMAIN_V3D */

/* the board's processor (new-style revision codes): 3 = BCM2711 */
int
pi4_soc (void)
{
  uint32_t rev;
  if (mailbox (TAG_GET_BOARD_REVISION, 0, 0, 0, &rev, 0))
    return -1;
  if (!(rev & (1u << 23)))
    return 0;				/* old-style: a Pi 1 */
  return (int) ((rev >> 12) & 15);
}

oserror *
pi4_clock (uint32_t *hz, uint32_t *max_hz)
{
  uint32_t echo;
  oserror *e = mailbox (TAG_GET_CLOCK_RATE, CLOCK_V3D, 0, 0, &echo, hz);
  if (!e && max_hz)
    e = mailbox (TAG_GET_MAX_CLOCK_RATE, CLOCK_V3D, 0, 0, &echo, max_hz);
  return e;
}

/* (0.14) the ARM's clock, for *V3DRender: frame rates depend on it */
oserror *
pi4_arm_clock (uint32_t *hz, uint32_t *max_hz)
{
  uint32_t echo;
  oserror *e = mailbox (TAG_GET_CLOCK_RATE, 3, 0, 0, &echo, hz);
  if (!e && max_hz)
    e = mailbox (TAG_GET_MAX_CLOCK_RATE, 3, 0, 0, &echo, max_hz);
  return e;
}

/* (0.42) the firmware's view of the ARM: the clock it measures, the
   SoC's temperature (thousandths of a degree) and the most before it
   throttles, and GET_THROTTLED's bits (0 under-voltage, 1 ARM clock
   capped, 2 throttled, 3 soft temperature limit; 16-19 the same since
   start-up) */
oserror *
pi4_arm_health (uint32_t *measured_hz, uint32_t *temp_mc, uint32_t *temp_max_mc, uint32_t *throttled)
{
  uint32_t echo;
  oserror *e = mailbox (0x00030047u, 3, 0, 0, &echo, measured_hz);	/* GET_CLOCK_RATE_MEASURED */
  if (!e)
    e = mailbox (0x00030006u, 0, 0, 0, &echo, temp_mc);			/* GET_TEMPERATURE */
  if (!e)
    e = mailbox (0x0003000Au, 0, 0, 0, &echo, temp_max_mc);		/* GET_MAX_TEMPERATURE */
  if (!e)
    e = mailbox (0x00030046u, 0, 0, 0, throttled, &echo);		/* GET_THROTTLED */
  return e;
}

/* hz 0: the firmware's maximum. Only with no job running. */
oserror *
pi4_set_clock (uint32_t hz, uint32_t *now)
{
  uint32_t echo, max;
  oserror *e = mailbox (TAG_GET_MAX_CLOCK_RATE, CLOCK_V3D, 0, 0, &echo, &max);
  if (e)
    return e;
  if (!hz || (max && hz > max))
    hz = max;
  if (!hz)
    return 0;				/* the firmware didn't say: leave it */
  e = mailbox (TAG_SET_CLOCK_RATE, CLOCK_V3D, hz, 0, &echo, now);
  if (!e)
    e = mailbox (TAG_GET_CLOCK_RATE, CLOCK_V3D, 0, 0, &echo, now);
  return e;
}

/* ---- power (V3DDriver) ---- */

static void
spin (uint32_t n)
{
  for (volatile uint32_t i = 0; i < n; i++)
    ;
}

/* A powered V3D shows its reset released in PM_GRAFX, both ASB gates
   open, and the core's IDENT0 reading "V3D" (an unpowered one answers
   0xdeadbeef). The firmware's clock state can't be used: on a Pi 4 it
   reads "off" even while the V3D is running. */
int
pi4_v3d_is_up (void)
{
  if (!(pi4.pm[PM_GRAFX / 4] & PM_V3DRSTN))
    return 0;
  if ((REG (ASB_V3D_M_CTRL) | REG (ASB_V3D_S_CTRL)) & (ASB_REQ_STOP | ASB_ACK))
    return 0;
  return (REG (0x4000 + V3D_CTL_IDENT0) & 0x00FFFFFFu) == 0x00443356u;
}

ERROR_BLOCK (err_gate, 0x823E07, "A V3D bus gate didn't stop, so the GPU isn't being reset: restart the computer");
ERROR_BLOCK (err_open, 0x823E08, "The V3D's bus gates didn't open: restart the computer");

/* Stop the ASB bus gates, slave then master, before the reset is
   asserted (as Linux's bcm2835_asb_power_off). Resetting a running V3D
   behind open gates jams the slave bridge. */
static oserror *
stop_bridge (void)
{
  static const uint32_t order[2] = { ASB_V3D_S_CTRL, ASB_V3D_M_CTRL };
  if ((REG (ASB_V3D_S_CTRL) & ASB_REQ_STOP) && (REG (ASB_V3D_M_CTRL) & ASB_REQ_STOP))
    return 0;				/* already stopped: a fresh boot */
  for (int i = 0; i < 2; i++)
    {
      REG (order[i]) = PM_PASSWORD | REG (order[i]) | ASB_REQ_STOP;
      for (uint32_t n = 0; !(REG (order[i]) & ASB_ACK); n++)
	if (n > 100000u)
	  {
	    for (int j = i; j >= 0; j--)	/* put back, newest first */
	      REG (order[j]) = PM_PASSWORD | (REG (order[j]) & ~ASB_REQ_STOP);
	    return ERR (err_gate);
	  }
    }
  return 0;
}

/* Reset pulse in PM_GRAFX, then open the gates, master then slave. */
static oserror *
reset_and_open (void)
{
  oserror *e = stop_bridge ();
  if (e)
    return e;
  uint32_t v = pi4.pm[PM_GRAFX / 4];
  pi4.pm[PM_GRAFX / 4] = PM_PASSWORD | (v & ~PM_V3DRSTN);
  spin (100000);			/* no documented minimum pulse */
  v = pi4.pm[PM_GRAFX / 4];
  pi4.pm[PM_GRAFX / 4] = PM_PASSWORD | v | PM_V3DRSTN;
  REG (ASB_V3D_M_CTRL) = REG (ASB_V3D_M_CTRL) & ~ASB_REQ_STOP;
  for (uint32_t n = 0; REG (ASB_V3D_M_CTRL) & ASB_ACK; n++)
    if (n > 1000000u)
      return ERR (err_open);
  REG (ASB_V3D_S_CTRL) = REG (ASB_V3D_S_CTRL) & ~ASB_REQ_STOP;
  for (uint32_t n = 0; REG (ASB_V3D_S_CTRL) & ASB_ACK; n++)
    if (n > 1000000u)
      return ERR (err_open);
  return 0;
}

oserror *
pi4_map (void)
{
  regs r = {{ 13, V3D_BASE, 0x20000 }};
  oserror *e = swix_regs (OS_Memory, &r);
  if (e)
    return e;
  pi4.v3d = (volatile uint32_t *) r.r[3];
  regs p = {{ 13, PM_BASE, 0x1000 }};
  e = swix_regs (OS_Memory, &p);
  if (e)
    return e;
  pi4.pm = (volatile uint32_t *) p.r[3];
  return 0;
}

/* The firmware's V3D power domain (0.08), as Linux's raspberrypi-power
   driver asks for it before the v3d driver probes: *state = 1 on, 0 off,
   ~0 if the firmware doesn't know the domain. */
oserror *
pi4_domain (uint32_t *state)
{
  uint32_t echo;
  *state = ~0u;
  return mailbox (TAG_GET_DOMAIN_STATE, DOMAIN_V3D, ~0u, 0, &echo, state);
}

oserror *
pi4_set_domain (uint32_t on)
{
  uint32_t echo, state;
  return mailbox (TAG_SET_DOMAIN_STATE, DOMAIN_V3D, on, 0, &echo, &state);
}

uint32_t
pi4_pm_grafx (void)
{
  return pi4.pm[PM_GRAFX / 4];
}

/* The firmware turns the V3D's power domain off and on again (0.08),
   then the clock, the reset and the gates as at load. Idle only. */
oserror *
pi4_power_cycle (void)
{
  oserror *e = stop_bridge ();
  if (e)
    return e;
  e = pi4_set_domain (0);
  if (!e)
    {
      spin (1000000);
      e = pi4_set_domain (1);
    }
  if (e)
    return e;
  uint32_t echo, state, rate;
  e = mailbox (TAG_SET_CLOCK_STATE, CLOCK_V3D, 1, 0, &echo, &state);
  if (!e)
    e = mailbox (TAG_GET_CLOCK_RATE, CLOCK_V3D, 0, 0, &echo, &rate);
  if (!e && !rate)
    e = pi4_set_clock (0, &rate);
  return e;
}

/* Power the V3D up, unless it is up already (a reload: never reset it). */
oserror *
pi4_power_on (int *was_up)
{
  /* (0.20) The firmware's power domain BEFORE any V3D register is read.
     pi4_v3d_is_up reads the core's IDENT0, and a read from a V3D whose
     power domain is off can end in an asynchronous external abort,
     reported later at whatever code is running ("Internal abort at
     various locations": a CM4 at start-up, 21 Nov 2026). A domain the
     firmware reports off was never turned on by V3DRender (it turns it
     on at load and leaves it on), so nothing of ours is running on it
     and asking for it now is safe. A firmware without the domain
     interface answers ~0, and nothing changes. */
  uint32_t dom;
  if (!pi4_domain (&dom) && dom == 0)
    {
      pi4_set_domain (1);
      spin (100000);
    }
  *was_up = pi4_v3d_is_up ();
  if (*was_up)
    return 0;
  /* the firmware's clock first: a gated V3D takes register writes but
     its control lists never run */
  uint32_t echo, state, rate;
  oserror *e = mailbox (TAG_GET_CLOCK_STATE, CLOCK_V3D, 0, 0, &echo, &state);
  if (!e && !(state & 1))
    e = mailbox (TAG_SET_CLOCK_STATE, CLOCK_V3D, 1, 0, &echo, &state);
  if (!e)
    e = mailbox (TAG_GET_CLOCK_RATE, CLOCK_V3D, 0, 0, &echo, &rate);
  if (!e && !rate)
    e = pi4_set_clock (0, &rate);
  if (e)
    return e;
  return reset_and_open ();
}

/* the core's reset line (Linux: reset_control_reset on the pm's
   BCM2835_RESET_V3D). Interrupts are off; nothing here calls a SWI. */
void
plat_gpu_reset (struct v3d_dev *v3d)
{
  oserror *e = reset_and_open ();
  if (e)
    plat_log (v3d, e->errmess, 0);
}

/* ---- memory ---- */

/* the hang dump (0.06): an ordinary dynamic area, replaced each time */
static int dump_area;
static void *dump_base;
static uint32_t dump_size;

void *
plat_dump_buffer (uint32_t bytes)
{
  pi4_dump_free ();
  regs r = {{ 0, (unsigned) -1, bytes, (unsigned) -1, DA_FLAG_NOT_DRAGGABLE,
	      bytes, 0, 0, (unsigned) "V3DRender hang dump" }};
  if (swix_regs (OS_DynamicArea, &r))
    return 0;
  dump_area = (int) r.r[1];
  dump_base = (void *) r.r[3];
  dump_size = bytes;
  return dump_base;
}

void
pi4_dump_free (void)
{
  if (!dump_area)
    return;
  regs r = {{ 1, (unsigned) dump_area }};
  swix_regs (OS_DynamicArea, &r);
  dump_area = 0;
  dump_base = 0;
  dump_size = 0;
}

void *
pi4_dump (uint32_t *bytes)
{
  *bytes = dump_size;
  return dump_base;
}

/* (0.59) the published fences: an ordinary dynamic area, user mode may
   only read it (access 1), made at its full size of address space and
   grown as files ask (OS_ChangeDynamicArea); removed at the end */
static int pub_area;
static uint8_t *pub_base;
static uint32_t pub_size;

void *
plat_pub_area (uint32_t bytes)
{
  bytes = (bytes + 4095) & ~4095u;
  if (!pub_area)
    {
      regs r = {{ 0, (unsigned) -1, bytes, (unsigned) -1, DA_FLAG_NOT_DRAGGABLE | 1,
		  V3D_PUB_MAX, 0, 0, (unsigned) "V3DRender fences" }};
      if (swix_regs (OS_DynamicArea, &r))
	return 0;
      pub_area = (int) r.r[1];
      pub_base = (uint8_t *) r.r[3];
      pub_size = bytes;
      return pub_base;
    }
  if (bytes > pub_size)
    {
      regs r = {{ (unsigned) pub_area, bytes - pub_size }};
      if (swix_regs (0x2A, &r))		/* OS_ChangeDynamicArea */
	return 0;
      pub_size = bytes;
    }
  return pub_base;
}

void
pi4_pub_free (void)
{
  if (!pub_area)
    return;
  regs r = {{ 1, (unsigned) pub_area }};
  swix_regs (OS_DynamicArea, &r);
  pub_area = 0;
  pub_base = 0;
  pub_size = 0;
}

/* one STRD: single-copy atomic for an aligned doubleword on the A72
   (LPAE), so a reader on any core sees both words or neither */
void
plat_store64 (volatile void *p, uint32_t lo, uint32_t hi)
{
  __asm__ volatile ("mov r2, %1\n\tmov r3, %2\n\tstrd r2, r3, [%0]"
		    :: "r" (p), "r" (lo), "r" (hi) : "r2", "r3", "memory");
}

void cache_inval_range (const void *start, const void *end);

/* by address to the point of coherency, which reaches every core's
   caches (the whole-cache operation is this core's only) */
void
plat_cache_inval_shared (const void *p, uint32_t bytes)
{
  cache_inval_range (p, (const char *) p + bytes);
}

/* MWC's rule: below 512 MB is a task's own (a worker's TTBR0 covers it) */
int
plat_task_local (uintptr_t address)
{
  return address < 0x20000000u;
}

oserror *
pmp_create (struct pmp *a, const char *name, uint32_t pages)
{
  regs r = {{ 0, (unsigned) -1, 0, (unsigned) -1,
	      DA_FLAG_NOT_DRAGGABLE | DA_FLAG_REQUIRES_PAGES | DA_FLAG_IS_PMP,
	      pages * 4096, (unsigned) pmp_handler, (unsigned) -1,
	      (unsigned) name, pages }};
  oserror *e = swix_regs (OS_DynamicArea, &r);
  if (e)
    return e;
  a->area = r.r[1];
  a->base = (uint8_t *) r.r[3];
  /* (0.30) R5 is the size it really got: RISC OS clamps the maximum
     (OS_DynamicArea 8), and 0.09-0.29 assumed the size asked for */
  a->pages = r.r[5] / 4096 < pages ? r.r[5] / 4096 : pages;
  return 0;
}

void
pmp_remove (struct pmp *a)
{
  if (!a->area)
    return;
  regs r = {{ 1, a->area }};
  swix_regs (OS_DynamicArea, &r);
  a->area = 0;
}

/* entries of 3 words, in batches */
#define BATCH 64

static oserror *
pmp_op (struct pmp *a, int reason, uint32_t *list, uint32_t n)
{
  regs r = {{ (unsigned) reason, a->area, (unsigned) list, n }};
  return swix_regs (OS_DynamicArea, &r);
}

static void
pmp_unmap_release (struct pmp *a, uint32_t first, uint32_t n)
{
  uint32_t list[BATCH * 3];
  for (uint32_t done = 0; done < n;)
    {
      uint32_t k = n - done > BATCH ? BATCH : n - done;
      for (uint32_t i = 0; i < k; i++)
	{
	  list[i * 3] = first + done + i;
	  list[i * 3 + 1] = DA_RELEASE;
	  list[i * 3 + 2] = 0;
	}
      pmp_op (a, 22, list, k);		/* unmap */
      pmp_op (a, 21, list, k);		/* release */
      done += k;
    }
}

/* Claim pages first..first+n-1 (any physical pages, or from phys_page
   on if it isn't -1) and map them at the same place, in batches of
   pi4_claim_batch. The kernel claims each named page through
   OS_ChangeDynamicArea's page reclaiming, about 60 us a page on the Pi
   plus a cost a call (0.40). Above 64 a static list is used: claims
   don't nest (a callback runs only once the SWI that claims has
   returned). */
#define CLAIM_BATCH 1024
static uint32_t claim_list[CLAIM_BATCH * 3];
/* (0.41) *V3DRender claim batch <n>: pages a call (up to 1024; 64 or
   fewer uses a list on the stack); claim small on|off: small buffers on
   the kernel's pages. Both default to 0.39's way (64, off): in YSFlight
   (27 Nov, owner's Pi 4) the batch made no difference that showed
   (runs of either gave 17-38 ms a MB), the kernel's pages were below
   1 GB after a restart (so small on only wasted tries), and a lock-up
   on 0.40 hasn't been explained; only BOFrag's fresh 1 MB buffers
   gained. */
uint32_t pi4_claim_batch = BATCH;
int pi4_claim_small = 0;
oserror *
pmp_claim_map (struct pmp *a, uint32_t first, uint32_t n, uint32_t phys_page, uint32_t ap)
{
  uint32_t stack_list[BATCH * 3];
  uint32_t batch = pi4_claim_batch ? pi4_claim_batch : 1;
  if (batch > CLAIM_BATCH)
    batch = CLAIM_BATCH;
  uint32_t *list = batch <= BATCH ? stack_list : claim_list;
  for (uint32_t done = 0; done < n;)
    {
      uint32_t k = n - done > batch ? batch : n - done;
      for (uint32_t i = 0; i < k; i++)
	{
	  list[i * 3] = first + done + i;
	  list[i * 3 + 1] = phys_page == DA_RELEASE ? DA_CLAIM_ANY : phys_page + done + i;
	  list[i * 3 + 2] = PAGE_LOCK;
	}
      oserror *e = pmp_op (a, 21, list, k);
      if (!e)
	{
	  for (uint32_t i = 0; i < k; i++)
	    list[i * 3 + 1] = list[i * 3],
	      list[i * 3 + 2] = (ap & ~PAGE_CACHED_REQ)
		| ((ap & PAGE_CACHED_REQ) ? 0 : PAGE_NOT_CACHEABLE) | PAGE_LOCK;
	  uint64_t t = plat_time_ns ();
	  e = pmp_op (a, 22, list, k);
	  pi4_map_ns += plat_time_ns () - t;	/* (0.40) the mapping alone */
	}
      if (e)
	{
	  pmp_unmap_release (a, first, done + k);
	  return e;
	}
      done += k;
    }
  return 0;
}

uint64_t
pmp_pa (struct pmp *a, uint32_t page)
{
  regs r = {{ 65, (unsigned) (a->base + page * 4096) }};
  if (swix_regs (OS_Memory, &r))
    return 0;
  return r.r[0] | ((uint64_t) r.r[1] << 32);
}

/* Memory above 1 GB first (0.12). The VideoCore reaches only the first
   1 GB of RAM, so ReelHWAccel's H.264 buffers (and VCHIQ's) must come
   from there; the V3D's MMU reaches all of it. So V3DRender asks
   OS_Memory 12 for runs of contiguous pages between 1 GB and 4 GB
   (R4-R7, RISC OS 5.29+; an older RISC OS ignores the range and
   recommends from anywhere, as before), and only when there are none
   lets the kernel pick. Contiguous runs also let the GPU use 64 KB and
   1 MB pages. A Pi with 1 GB has nothing above, and gets what it had. */
#define HIGH_FROM	0x40000000u
#define HIGH_MIN_RUN	16u			/* 64 KB: smaller isn't worth a search */

int pi4_low_mem;			/* (0.27) LowMem: never ask for pages above 1 GB */

int pi4_free_only;			/* (0.35) FreeOnly: only pages nothing is using */
extern uint32_t pi4_free_skips;

/* (0.35) OS_Memory 12 recommends the first run of pages that aren't
   unavailable, required or reserved: pages another module is using are
   recommended too, and claiming those makes RISC OS move them first
   (Service_PagesUnsafe/Safe), which a module that doesn't expect it may
   not survive (Chris Hughes's 4 GB CM4?). With FreeOnly, a run is taken
   only if every page of it is in the free pool (OS_DynamicArea 25,
   PMP_GetPages, by physical page, on the free pool's area 6: a page
   that isn't the pool's comes back with PMP index -1); else the search
   goes on past the first page in use. *bad = that page. */
#define FREE_POOL_AREA 6

static int
run_free (uint32_t page, uint32_t n, uint32_t *bad)
{
  static int32_t e[64 * 4];
  for (uint32_t i = 0; i < n; i += 64)
    {
      uint32_t k = n - i < 64 ? n - i : 64;
      for (uint32_t j = 0; j < k; j++)
	{
	  e[j * 4] = -1;
	  e[j * 4 + 1] = (int32_t) (page + i + j);
	  e[j * 4 + 2] = -1;
	  e[j * 4 + 3] = 0;
	}
      regs r = {{ 25, FREE_POOL_AREA, (unsigned) e, k }};
      if (swix_regs (OS_DynamicArea, &r))
	{
	  *bad = page + i;
	  return 0;
	}
      for (uint32_t j = 0; j < k; j++)
	if (e[j * 4] == -1)
	  {
	    *bad = page + i + j;
	    return 0;
	  }
    }
  return 1;
}

/* a page's physical address (OS_Memory 64: 64-bit) */
static uint64_t
page_pa (uint32_t page)
{
  uint32_t b[5] = { page, 0, 0, 0, 0 };
  regs r = {{ 64u | 1u << 8 | 1u << 13, (unsigned) b, 1 }};
  if (swix_regs (OS_Memory, &r))
    return 0;
  return (uint64_t) b[4] << 32 | b[3];
}

/* a run of contiguous pages from physical address `from` up, recommended
   by OS_Memory 12 (and, with FreeOnly, all free) */
/* (0.51) With free pages only (0.50's default), each claim searched from
   1 GB up past every run with a page in use, and the same busy runs were
   passed over again by every claim: on the owner's ePic clone (1 Dec
   2026) 248 buffers of 248 KB passed over 101,579 runs, 12 ms a buffer.
   The search now carries on from where the last free run was found, and
   starts again from the bottom only when there's nothing free above. */
static uint64_t free_from;

static uint32_t find_run_from (uint32_t pages, uint32_t align_log2, uint64_t from);

static uint32_t
find_run (uint32_t pages, uint32_t align_log2, uint64_t from)
{
  if (!pi4_free_only || from != HIGH_FROM || free_from <= from)
    return find_run_from (pages, align_log2, from);
  uint32_t got = find_run_from (pages, align_log2, free_from);
  if (got == DA_RELEASE)
    {
      free_from = 0;			/* nothing free above: from the bottom again */
      got = find_run_from (pages, align_log2, from);
    }
  return got;
}

static uint32_t
find_run_from (uint32_t pages, uint32_t align_log2, uint64_t from)
{
  for (int tries = 0; tries < 512; tries++)
    {
      regs r = {{ 12u | 1u << 9, pages << 12, align_log2, 0,
		  (uint32_t) from, (uint32_t) (from >> 32), 0xFFFFFFFFu, 0 }};	/* below 4 GB, as before */
      if (swix_regs (OS_Memory, &r))
	return DA_RELEASE;
      uint32_t bad;
      if (!pi4_free_only || run_free (r.r[3], pages, &bad))
	{
	  if (pi4_free_only && from >= HIGH_FROM)
	    {
	      uint64_t pa = page_pa (r.r[3]);
	      if (pa)
		free_from = pa;		/* (0.51) the next search starts here */
	    }
	  return r.r[3];
	}
      uint64_t pa = page_pa (bad);
      if (!pa || pa + 4096 <= from)
	return DA_RELEASE;
      from = pa + 4096;
      pi4_free_skips++;
    }
  return DA_RELEASE;
}

uint32_t pi4_free_skips;		/* (0.35) runs passed over for a page in use */
int pi4_pt_moved;			/* (0.54) the page table needed pages in use moved */

static uint32_t
high_run (uint32_t pages, uint32_t align_log2)
{
  if (pi4_low_mem)
    return DA_RELEASE;
  return find_run (pages, align_log2, HIGH_FROM);
}

/* (0.39) the segment holding the area's page p, and p's index in it */
static struct pmp *
seg_of (uint32_t *p)
{
  uint32_t s = *p >> pi4.seg_shift;
  *p &= (1u << pi4.seg_shift) - 1;
  return &pi4.seg[s];
}

/* (0.40) A small buffer (under 64 KB, too small for the GPU's 64 KB
   entries) takes the pages the kernel picks, which costs next to nothing
   (named pages cost about 60 us each), if they're all above 1 GB;
   otherwise they go back and it's claimed as before */
uint32_t pi4_small_quick, pi4_small_low;

static int
small_quick (struct pmp *bo, uint32_t first, uint32_t n, uint32_t ap)
{
  if (pmp_claim_map (bo, first, n, DA_RELEASE, ap))
    return 0;
  for (uint32_t i = 0; i < n; i++)
    if (pmp_pa (bo, first + i) < HIGH_FROM)
      {
	pmp_unmap_release (bo, first, n);
	pi4_small_low++;
	return 0;
      }
  pi4_small_quick++;
  return 1;
}

int
plat_pages_claim (struct v3d_dev *v3d, uint32_t first, uint32_t n, int cached)
{
  (void) v3d;
  struct pmp *bo = seg_of (&first);	/* (a BO never crosses segments) */
  uint32_t ap = PAGE_AP_USER_RW | (cached ? PAGE_CACHED_REQ : 0);
  pi4_trace ("claim", n, first);	/* (0.41) */
  if (n < HIGH_MIN_RUN && !pi4_low_mem && pi4_claim_small
      && (pi4_small_quick || pi4_small_low < 64))	/* (a Pi with nothing above 1 GB) */
    {
      uint64_t t = plat_time_ns ();
      int ok = small_quick (bo, first, n, ap);
      pi4_claim_ns += plat_time_ns () - t;
      pi4_trace (ok ? "claim small: the kernel's" : "claim small: given back", n, 0);
      if (ok)
	return 0;
    }
  uint32_t done = 0, run = n, least = n < HIGH_MIN_RUN ? n : HIGH_MIN_RUN;
  while (done < n && run >= least && run)
    {
      if (run > n - done)
	run = n - done;
      /* (0.13) physically aligned as the GPU address is, so the GPU's MMU
	 can use 1 MB and 64 KB entries (the core aligns big BOs' GPU
	 addresses); else any 4 KB run */
      uint32_t at = first + done, align = 12;
      if (run >= 256 && !(at & 255))
	align = 20;
      else if (run >= 16 && !(at & 15))
	align = 16;
      uint64_t t0 = plat_time_ns ();
      uint32_t page = high_run (run, align);
      if (page == DA_RELEASE && align > 12)
	page = high_run (run, 12);
      uint64_t t1 = plat_time_ns ();
      pi4_find_ns += t1 - t0;		/* (0.40) the search */
      int bad = page == DA_RELEASE || pmp_claim_map (bo, first + done, run, page, ap);
      pi4_claim_ns += plat_time_ns () - t1;	/* (0.40) the claims and mapping */
      if (bad)
	{
	  run /= 2;				/* (a failed claim released its own) */
	  continue;
	}
      done += run;
    }
  if (done < n)
    {
      uint64_t t1 = plat_time_ns ();
      oserror *e = pmp_claim_map (bo, first + done, n - done, DA_RELEASE, ap);
      pi4_claim_ns += plat_time_ns () - t1;
      if (e)
	{
	  if (done)
	    pmp_unmap_release (bo, first, done);
	  return -1;
	}
    }
  pi4_trace ("claimed", n, done);
  return 0;
}

/* (0.11) OS_Memory 65: a logical address's physical address (64-bit) */
uint64_t
plat_virt_pa (uintptr_t va)
{
  regs r = {{ 65, (unsigned) va }};
  if (swix_regs (OS_Memory, &r))
    return 0;
  return r.r[0] | ((uint64_t) r.r[1] << 32);
}

void cache_clean_range (const void *start, const void *end);
void cache_inval_range (const void *start, const void *end);

/* (0.15) Above the kernel's own threshold (its Cache_RangeThreshold
   ARMop), the whole data cache is cleaned (and invalidated) by set/way
   with the kernel's ARMops instead of line by line: a 1080p frame is
   131,072 lines, against about 17,000 in the Pi 4's L1 and L2. YSFlight
   spent most of each frame here (0.14). Older RISC OS (no OS_MMUControl
   2): line by line, as before. */
typedef void armop_fn (void);
static armop_fn *armop_clean_all, *armop_clean_inval_all;
static uint32_t cache_threshold;
uint32_t pi4_cache_whole;		/* times the whole cache was done */

static armop_fn *
armop (unsigned index)
{
  regs r = {{ 2u | index << 8 }};
  if (swix_regs (OS_MMUControl, &r))
    return 0;
  return (armop_fn *) r.r[0];
}

void
pi4_cache_init (void)
{
  armop_fn *threshold = armop (3);
  armop_clean_all = armop (1);
  armop_clean_inval_all = armop (0);
  if (!threshold || !armop_clean_all || !armop_clean_inval_all)
    {
      armop_clean_all = armop_clean_inval_all = 0;
      return;
    }
  uint32_t (*get) (void) = (uint32_t (*) (void)) threshold;
  cache_threshold = get ();
  if (!cache_threshold || cache_threshold > (16u << 20))
    cache_threshold = 1u << 20;
}

uint32_t
pi4_cache_threshold (void)
{
  return armop_clean_all ? cache_threshold : 0;
}

/* (0.66) The whole-cache ARMops work by set and way: this core's L1 and
   the shared L2, not another core's L1. With MWC loaded, a program's
   threads run on the other cores, and what one has just written may be
   only there. Maintenance by address reaches every core. pi4_cache_mode
   (*V3DRender cache): 0 by address while MWC is loaded, whole when it
   isn't; 1 whole, 2 by address, always. */
int pi4_cache_mode, pi4_mwc;

static int
cache_whole (uint32_t bytes)
{
  return armop_clean_all && bytes >= cache_threshold
    && (pi4_cache_mode == 1 || (pi4_cache_mode == 0 && !pi4_mwc));
}

void cache_clean_rows (const void *start, uint32_t bytes, uint32_t stride, uint32_t rows);

void
plat_cache_clean_rows (const void *p, uint32_t bytes, uint32_t stride, uint32_t rows)
{
  if (cache_whole (bytes * rows))
    {
      armop_clean_all ();
      pi4_cache_whole++;
      return;
    }
  if (rows > 1 && stride - bytes < 128)	/* (all but touching: one piece) */
    bytes += (rows - 1) * stride, rows = 1;
  cache_clean_rows (p, bytes, stride, rows);
}

void
plat_cache_clean (const void *p, uint32_t bytes)
{
  if (cache_whole (bytes))
    {
      armop_clean_all ();
      pi4_cache_whole++;
      return;
    }
  cache_clean_range (p, (const char *) p + bytes);
}

/* (0.14) clean and invalidate, not just invalidate: memory imported from
   the program may be written by the CPU elsewhere while the GPU works
   (a cached screen: other tasks redraw their windows). Invalidating would
   throw those writes away; cleaning lines the GPU wrote changes nothing,
   as they are clean since the submit. */
void
plat_cache_inval (const void *p, uint32_t bytes)
{
  if (cache_whole (bytes))
    {
      armop_clean_inval_all ();
      pi4_cache_whole++;
      return;
    }
  cache_inval_range (p, (const char *) p + bytes);
}

/* (0.25) A new BO's pages zeroed in 64-byte bursts of STM: the mapping
   is usually Normal non-cacheable, where each burst goes to memory as
   whole write-buffer lines (memset's single words did not). */
void
plat_zero_pages (void *p, uint32_t bytes)
{
  uint32_t *w = p, *end = (uint32_t *) ((uint8_t *) p + bytes);
  if (!bytes)
    return;
  __asm__ volatile ("mov r2, #0\n\tmov r3, #0\n\tmov r4, #0\n\tmov r5, #0\n\t"
		    "mov r6, #0\n\tmov r7, #0\n\tmov r8, #0\n\tmov r12, #0\n"
		    "1:\tstmia %0!, {r2-r8, r12}\n\t"
		    "stmia %0!, {r2-r8, r12}\n\t"
		    "cmp %0, %1\n\t"
		    "blo 1b"
		    : "+r" (w)
		    : "r" (end)
		    : "r2", "r3", "r4", "r5", "r6", "r7", "r8", "r12", "cc", "memory");
}

void
plat_pages_release (struct v3d_dev *v3d, uint32_t first, uint32_t n)
{
  (void) v3d;
  while (n)				/* (0.39) maybe across segments */
    {
      uint32_t p = first, room = (1u << pi4.seg_shift) - (first & ((1u << pi4.seg_shift) - 1));
      uint32_t k = n < room ? n : room;
      struct pmp *a = seg_of (&p);
      pmp_unmap_release (a, p, k);
      first += k;
      n -= k;
    }
}

uint64_t
plat_page_pa (struct v3d_dev *v3d, uint32_t page)
{
  (void) v3d;
  struct pmp *a = seg_of (&page);
  return a->area ? pmp_pa (a, page) : 0;
}

/* (0.39) RISC OS 5.30 clamps areas with a given maximum to 128 MB
   unless something (DAClamp, !MesaLibs' !Boot) has lifted it. Lift it
   just for our area, and put back what it was */
static oserror *
seg_create (uint32_t s, uint32_t pages)
{
  /* (a name made here: the module isn't relocated, so no table of
     pointers; RISC OS copies the name) */
  char name[24] = "V3DRender buffers";
  if (s)
    {
      uint32_t k = 17, n = s + 1;
      name[k++] = ' ';
      if (n >= 10)
	name[k++] = (char) ('0' + n / 10);
      name[k++] = (char) ('0' + n % 10);
      name[k] = 0;
    }
  regs c = {{ 8, 0, 0xFFFFFFFF, 0 }};
  int lifted = !swix_regs (OS_DynamicArea, &c);
  oserror *e = pmp_create (&pi4.seg[s], name, pages);
  if (lifted)
    {
      regs back = {{ 8, 0, c.r[2], 0 }};
      swix_regs (OS_DynamicArea, &back);
    }
  if (lifted && !pi4_area_clamp)
    pi4_area_clamp = c.r[2];
  return e;
}

/* (0.43) A piece that can't be made at 128 MB is tried at half, down to
   16 MB: after a restart with 0 A.D. loaded, 0.39-0.42 couldn't add a
   128 MB piece (the address space was taken) and refused every buffer
   past the first piece, saying nothing. A failure is logged (the first
   time) and counted, and nothing is tried again for a second, as each
   try costs RISC OS calls on every refused buffer. */
static uint32_t grow_failed_cs;
static int grow_failed_logged;

int
plat_area_grow (struct v3d_dev *v3d, uint32_t s)
{
  uint32_t lo = s << pi4.seg_shift, pages = 1u << pi4.seg_shift;
  if (s >= V3D_MAX_SEGS || lo >= v3d->area_pages || pi4.seg[s].area)
    return -1;
  if (grow_failed_cs && plat_time_cs () - grow_failed_cs < 100)
    return -1;
  if (pages > v3d->area_pages - lo)
    pages = v3d->area_pages - lo;
  oserror *e;
  while ((e = seg_create (s, pages)) && pages / 2 >= 4096)
    pages /= 2;
  if (e || !pi4.seg[s].area)
    {
      grow_failed_cs = plat_time_cs ();
      if (!grow_failed_cs)
	grow_failed_cs = 1;
      v3d->stats.segs_failed++;
      if (!grow_failed_logged)
	{
	  grow_failed_logged = 1;
	  plat_log (v3d, "Buffer area: RISC OS wouldn't make another piece, even of 16 MB; its error",
		    e ? e->errnum : 0);
	}
      return -1;
    }
  grow_failed_cs = 0;
  v3d->seg_base[s] = pi4.seg[s].base;
  v3d->seg_pages[s] = pi4.seg[s].pages;
  return 0;
}

void
plat_area_shrink (struct v3d_dev *v3d, uint32_t s)
{
  (void) v3d;
  if (s && s < V3D_MAX_SEGS)
    pmp_remove (&pi4.seg[s]);
}

ERROR_BLOCK (err_pt, 0x823E09, "There isn't 4 MB of contiguous memory for the GPU's page table");

/* The BO area (0.09): pi4_area_mb (the Size load option or
   V3DRender$Size), only address space: pages are claimed for BOs as
   they are made. (0.39) Made in segments of 128 MB (or the whole size,
   if less), the first at first use and the rest as BOs need them (they
   go back when empty with no program using the GPU), so the size is now
   the most it may grow to: 1 GB unless set. The first segment is
   halved down to 16 MB while the address space can't take it. (0.43)
   The second is made at first use too, and the first two are kept. The page
   table: 4 MB contiguous (OS_Memory 12), and a scratch page. */
oserror *
pi4_memory (struct v3d_dev *v3d)
{
  oserror *e = 0;
  uint32_t total = pi4_area_mb * 256, shift = 15;	/* 128 MB */
  while (shift > 12 && pi4_piece_mb && (pi4_piece_mb << 8) < (1u << shift))
    shift--;				/* (the Piece option: smaller) */
  while (shift > 12 && (1u << (shift - 1)) >= total)
    shift--;
  pi4.seg_shift = shift;
  pi4_area_clamp = 0;
  uint32_t first = total < (1u << shift) ? total : 1u << shift;
  /* (0.55) the first piece is 64 MB, not 128 (owner: 256 MB of address
     space taken at start-up was too much); its slot stays 128 MB, so
     later pieces (128 MB, for buffers over 64 MB too) number as before */
  if (first > 16384)
    first = 16384;
  for (uint32_t pages = first; pages >= 4096; pages /= 2)
    if (!(e = seg_create (0, pages)))
      break;
  if (e)
    return e;
  e = pmp_create (&pi4.pt, "V3DRender page table", 1025);
  if (e)
    return e;
  /* above 1 GB if there is room (0.12), else anywhere */
  uint32_t page = high_run (1024, 12);
  if (page == DA_RELEASE)
    page = find_run (1024, 12, 0);	/* (0.35) anywhere (free only, with FreeOnly) */
  if (page == DA_RELEASE && pi4_free_only)
    {
      /* (0.54) Claimed once, at first use: rather than fail, let RISC OS
	 move pages in use, as before 0.50. (2 Dec: after many reloads no
	 free 4 MB run was left, so every program fell back to software.) */
      pi4_free_only = 0;
      page = high_run (1024, 12);
      if (page == DA_RELEASE)
	page = find_run (1024, 12, 0);
      pi4_free_only = 1;
      if (page != DA_RELEASE)
	pi4_pt_moved = 1;
    }
  if (page == DA_RELEASE)
    return ERR (err_pt);
  e = pmp_claim_map (&pi4.pt, 0, 1024, page, PAGE_AP_PRIVILEGED);
  if (!e)
    e = pmp_claim_map (&pi4.pt, 1024, 1, DA_RELEASE, PAGE_AP_PRIVILEGED);
  if (e)
    return e;
  memset (pi4.pt.base, 0, 1025 * 4096);
  v3d->pt = (uint32_t *) pi4.pt.base;
  v3d->pt_pa = pmp_pa (&pi4.pt, 0);
  v3d->scratch_pa = pmp_pa (&pi4.pt, 1024);
  /* (OS_Memory 12 promised contiguous pages: check it) */
  if (pmp_pa (&pi4.pt, 1023) != v3d->pt_pa + 1023 * 4096)
    return ERR (err_pt);
  v3d->area = pi4.seg[0].base;
  v3d->area_pages = total;
  v3d->seg_shift = shift;
  v3d->nsegs = (total + (1u << shift) - 1) >> shift;
  if (v3d->nsegs > V3D_MAX_SEGS)
    {
      v3d->nsegs = V3D_MAX_SEGS;
      v3d->area_pages = V3D_MAX_SEGS << shift;
    }
  for (uint32_t i = 0; i < V3D_MAX_SEGS; i++)
    v3d->seg_base[i] = 0, v3d->seg_pages[i] = 0;
  v3d->seg_base[0] = pi4.seg[0].base;
  v3d->seg_pages[0] = pi4.seg[0].pages;
  /* (0.43-0.54 made the second 128 MB piece here too and kept it: 256
     MB of address space from first use. (0.55) No longer: 64 MB is kept;
     more is made when buffers need it and given back afterwards.) */
  return 0;
}

void
pi4_memory_free (void)
{
  if (pi4.pt.area)
    pmp_unmap_release (&pi4.pt, 0, 1025);
  pmp_remove (&pi4.pt);
  for (uint32_t i = 0; i < V3D_MAX_SEGS; i++)
    pmp_remove (&pi4.seg[i]);
}

/* (0.39) the area's segments made, and their address space (KB) */
uint32_t
pi4_area_made (uint32_t *kb)
{
  uint32_t n = 0, k = 0;
  for (uint32_t i = 0; i < V3D_MAX_SEGS; i++)
    if (pi4.seg[i].area)
      n++, k += pi4.seg[i].pages * 4;
  if (kb)
    *kb = k;
  return n;
}

/* ---- the rest of v3d_plat.h ---- */

uint32_t
plat_time_cs (void)
{
  regs r = {{ 0 }};
  swix_regs (OS_ReadMonotonicTime, &r);
  return r.r[0];
}

/* (0.13) the ARM's generic timer (CNTVCT; 54 MHz on a Pi 4, from the
   firmware's CNTFRQ), readable with interrupts off and in the interrupt
   handler; centiseconds if CNTFRQ was never set */
uint64_t
plat_time_ns (void)
{
  static uint32_t freq;
  if (!freq)
    {
      uint32_t f;
      __asm__ volatile ("mrc p15, 0, %0, c14, c0, 0" : "=r" (f));
      freq = f ? f : ~0u;
    }
  if (freq == ~0u)
    return (uint64_t) plat_time_cs () * 10000000u;
  uint32_t lo, hi;
  __asm__ volatile ("isb\n\tmrrc p15, 1, %0, %1, c14" : "=r" (lo), "=r" (hi));
  uint64_t t = (uint64_t) hi << 32 | lo;
  return t / freq * 1000000000u + t % freq * 1000000000u / freq;
}

void
plat_barrier (void)
{
  __asm__ volatile ("dsb sy" ::: "memory");
}

unsigned
plat_irq_off (void)
{
  unsigned cpsr;
  __asm__ volatile ("mrs %0, cpsr\n\tcpsid i" : "=r" (cpsr) :: "memory");
  return cpsr;
}

void
plat_irq_restore (unsigned cpsr)
{
  if (!(cpsr & 0x80))
    __asm__ volatile ("cpsie i" ::: "memory");
}

/* Waits for an interrupt (the GPU's, or the 100 Hz timer's) with
   interrupts on. */
int pi4_no_wfi;
uint32_t pi4_area_mb = 1024;
uint32_t pi4_piece_mb;			/* (0.39) Piece <MB>, 0: 128 */
uint64_t pi4_find_ns, pi4_claim_ns, pi4_map_ns;	/* (0.40) buffers' pages: searching, claiming (and mapping) */
uint32_t pi4_area_clamp;		/* (0.30) the clamp RISC OS had (put back) */

/* where the page table is (for *V3DRender) */
uint64_t
pi4_pt_pa (void)
{
  return pi4.pt.area ? pmp_pa (&pi4.pt, 0) : 0;
}
/* (0.27) NoIRQ: the GPU's interrupt isn't claimed, so waits poll its
   status instead */
struct v3d_dev *pi4_poll;

/* (0.66) Looked at and slept on with interrupts off: a WFI ends when an
   interrupt is waiting even so, and it is taken just after. 0.65 turned
   them on first, and one taken between the caller's look and the WFI
   was slept through, until the next (the ticker's, up to 10 ms). */
void
plat_wait (const volatile uint32_t *events, uint32_t seen)
{
  if (pi4_poll)
    {
      unsigned p = plat_irq_off ();
      v3d_irq (pi4_poll);
      plat_irq_restore (p);
      return;
    }
  unsigned s = plat_irq_off ();
  if (!pi4_no_wfi && (!events || *events == seen))
    __asm__ volatile ("dsb sy\n\twfi" ::: "memory");
  __asm__ volatile ("cpsie i\n\tisb" ::: "memory");
  if (s & 0x80)
    __asm__ volatile ("cpsid i" ::: "memory");
}

void *
plat_alloc (size_t bytes)
{
  void *p = rma_claim (bytes);
  if (p)
    memset (p, 0, bytes);
  return p;
}

void
plat_free (void *p)
{
  rma_free (p);
}

/* the last few messages, for *V3DRender (safe with interrupts off) */
struct pi4_log pi4_log[PI4_LOG];
unsigned pi4_log_next;

void
plat_log (struct v3d_dev *v3d, const char *msg, uint32_t value)
{
  (void) v3d;
  struct pi4_log *l = &pi4_log[pi4_log_next++ % PI4_LOG];
  l->msg = msg;
  l->value = value;
}
