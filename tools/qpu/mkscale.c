/* mkscale.c: assembles PRESENT's scaling program (0.38) with Mesa's own
   QPU packer (mesa/, MIT licence), checking each word with Mesa's
   disassembler. Writes core/v3d_scale_prog.h.

   A compute program (V3D 4.2, one thread, single segment). Each
   workgroup is 16 pixels of one row of a rectangle of the scaled frame:
   workgroup (x, y), lane e is pixel i = min(16x + e, w - 1) of row y (the
   lanes past the rectangle's right edge write its last pixel again, with
   the same value). It samples the source as a texture at the pixel's
   centre in the scaled frame, ((sx + i + 0.5) / SW, (sy + y + 0.5) / SH),
   nearest or bilinear as the sampler says; packs R, G and B for the
   screen, round(c * scale) << shift each, ORed with a constant (alpha);
   and writes it to the screen through the TMU, 16 or 32 bits as the
   write's configuration says.

   Uniforms, in order:
     0 w - 1          1 sx               2 sy
     3 1/SW (float)   4 1/SH (float)
     5 the screen address of the rectangle's first pixel
     6 the screen's bytes a row          7 log2 of its bytes a pixel
     8-10 red, green, blue scale (float: 255, 31 or 63)
     11-13 red, green, blue shift        14 the constant ORed in
     15 TMU config 0 (texture state address | 3: two words)
     16 TMU config 1 (sampler state address)
     17 the write's TMU configuration
   Payload: rf0 = workgroup x | y << 16 (Mesa's cs_payload[0] on 4.x).

   SPDX-License-Identifier: GPL-2.0-or-later
   Copyright (c) 2026 Andrew Youll */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "qpu_instr.h"
#include "qpu_disasm.h"

static struct v3d_device_info dev = { .ver = 42 };

/* operands */
enum kind { NONE, ACC, RF, IMM };
struct opnd { enum kind k; uint32_t v; enum v3d_qpu_input_unpack up; };
#define acc(n) ((struct opnd) { ACC, (n), V3D_QPU_UNPACK_NONE })
#define rf(n) ((struct opnd) { RF, (n), V3D_QPU_UNPACK_NONE })
#define rfl(n) ((struct opnd) { RF, (n), V3D_QPU_UNPACK_L })
#define rfh(n) ((struct opnd) { RF, (n), V3D_QPU_UNPACK_H })
#define imm(n) ((struct opnd) { IMM, (uint32_t) (n), V3D_QPU_UNPACK_NONE })
#define none ((struct opnd) { NONE, 0, V3D_QPU_UNPACK_NONE })

/* destinations: rf n, or an accumulator / magic register */
struct dest { int magic; uint32_t a; };
#define D_RF(n) ((struct dest) { 0, (n) })
#define D_R(n) ((struct dest) { 1, V3D_QPU_WADDR_R0 + (n) })
#define D_M(w) ((struct dest) { 1, (w) })

static struct v3d_qpu_instr prog[2048];
static int n;

static struct v3d_qpu_instr
nop (void)
{
  struct v3d_qpu_instr i;
  memset (&i, 0, sizeof i);
  i.type = V3D_QPU_INSTR_TYPE_ALU;
  i.alu.add.op = V3D_QPU_A_NOP;
  i.alu.mul.op = V3D_QPU_M_NOP;
  i.alu.add.waddr = V3D_QPU_WADDR_NOP;
  i.alu.mul.waddr = V3D_QPU_WADDR_NOP;
  i.alu.add.magic_write = true;
  i.alu.mul.magic_write = true;
  return i;
}

static void
fail (const char *why)
{
  fprintf (stderr, "mkscale: instruction %d: %s\n", n, why);
  exit (1);
}

/* an operand onto a mux: accumulators direct, the first register file
   read on raddr_a, a second (or a small immediate) on raddr_b */
static void
place (struct v3d_qpu_instr *i, struct opnd o, struct v3d_qpu_input *in, int *a_used, int *b_used)
{
  in->unpack = o.up;
  switch (o.k)
    {
    case NONE:
      in->mux = V3D_QPU_MUX_R0;
      return;
    case ACC:
      in->mux = V3D_QPU_MUX_R0 + o.v;
      return;
    case RF:
      if (*a_used && i->raddr_a == o.v)
	in->mux = V3D_QPU_MUX_A;
      else if (*b_used && !i->sig.small_imm_b && i->raddr_b == o.v)
	in->mux = V3D_QPU_MUX_B;
      else if (!*a_used)
	*a_used = 1, i->raddr_a = (uint8_t) o.v, in->mux = V3D_QPU_MUX_A;
      else if (!*b_used)
	*b_used = 1, i->raddr_b = (uint8_t) o.v, in->mux = V3D_QPU_MUX_B;
      else
	fail ("three register file reads");
      return;
    case IMM:
      {
	uint32_t packed;
	if (*b_used || !v3d_qpu_small_imm_pack (&dev, o.v, &packed))
	  fail ("small immediate");
	*b_used = 1;
	i->sig.small_imm_b = true;
	i->raddr_b = (uint8_t) packed;
	in->mux = V3D_QPU_MUX_B;
	return;
      }
    }
}

static struct v3d_qpu_instr *
add (enum v3d_qpu_add_op op, struct dest d, struct opnd a, struct opnd b)
{
  struct v3d_qpu_instr i = nop ();
  int au = 0, bu = 0;
  i.alu.add.op = op;
  i.alu.add.waddr = (uint8_t) d.a;
  i.alu.add.magic_write = d.magic;
  place (&i, a, &i.alu.add.a, &au, &bu);
  place (&i, b, &i.alu.add.b, &au, &bu);
  if (n >= 2048)
    fail ("too long");
  prog[n] = i;
  return &prog[n++];
}

static struct v3d_qpu_instr *
mul (enum v3d_qpu_mul_op op, struct dest d, struct opnd a, struct opnd b)
{
  struct v3d_qpu_instr i = nop ();
  int au = 0, bu = 0;
  i.alu.mul.op = op;
  i.alu.mul.waddr = (uint8_t) d.a;
  i.alu.mul.magic_write = d.magic;
  place (&i, a, &i.alu.mul.a, &au, &bu);
  place (&i, b, &i.alu.mul.b, &au, &bu);
  if (n >= 2048)
    fail ("too long");
  prog[n] = i;
  return &prog[n++];
}

/* both ALUs in one instruction: the add op, then the mul op (sharing
   the register file reads) */
static struct v3d_qpu_instr *
pair (enum v3d_qpu_add_op aop, struct dest ad, struct opnd aa, struct opnd ab,
      enum v3d_qpu_mul_op mop, struct dest md, struct opnd ma, struct opnd mb)
{
  struct v3d_qpu_instr i = nop ();
  int au = 0, bu = 0;
  i.alu.add.op = aop;
  i.alu.add.waddr = (uint8_t) ad.a;
  i.alu.add.magic_write = ad.magic;
  place (&i, aa, &i.alu.add.a, &au, &bu);
  place (&i, ab, &i.alu.add.b, &au, &bu);
  i.alu.mul.op = mop;
  i.alu.mul.waddr = (uint8_t) md.a;
  i.alu.mul.magic_write = md.magic;
  place (&i, ma, &i.alu.mul.a, &au, &bu);
  place (&i, mb, &i.alu.mul.b, &au, &bu);
  if (n >= 2048)
    fail ("too long");
  prog[n] = i;
  return &prog[n++];
}

static struct v3d_qpu_instr *
plain (void)
{
  if (n >= 2048)
    fail ("too long");
  prog[n] = nop ();
  return &prog[n++];
}

/* a uniform into rf r */
static void
ldunifrf (uint32_t r)
{
  struct v3d_qpu_instr *i = plain ();
  i->sig.ldunifrf = true;
  i->sig_addr = (uint8_t) r;
}

/* a TMU result into rf r */
static void
ldtmu (uint32_t r)
{
  struct v3d_qpu_instr *i = plain ();
  i->sig.ldtmu = true;
  i->sig_addr = (uint8_t) r;
}

static int emit (FILE *f, const char *name);

/* what a program does: all of it, or (for V3DJob's timings) without the
   lookups, without the writes, or nothing */
enum mode { FULL, NO_LOOKUP, NO_WRITE, EMPTY };
static int lod0;			/* lookups at level 0 given (TMUSLOD), not worked out */

/* The program for `rows` rows a thread (a multiple of 4), in groups of
   four: each group's four lookups are started together, then each row
   is packed and written while the next row's result is loaded. */
static void
gen (int rows, enum mode mode)
{
  n = 0;
  if (mode == EMPTY)
    {
      plain ()->sig.thrsw = true;
      plain ();
      plain ();
      return;
    }
  /* rf1 w-1, rf3 h-1, rf4 sx, rf5 sy, rf6 1/SW, rf7 1/SH, rf8 screen
     address, rf9 stride, rf10 log2 bytes a pixel, rf11-13 scales,
     rf14-16 shifts, rf17 the constant */
  for (uint32_t r = 1; r <= 17; r++)
    if (r != 2)				/* (rf2: the second payload word) */
      ldunifrf (r);
  plain ();					/* (the last load lands) */

  /* i = min ((wg x & 0xFFFF) * 16 + eidx, w - 1) in r0; wg y in r1 */
  add (V3D_QPU_A_SHL, D_R (0), rf (0), imm (-16));	/* (shifts use 5 bits: 16) */
  add (V3D_QPU_A_SHR, D_R (0), acc (0), imm (12));
  add (V3D_QPU_A_EIDX, D_R (1), none, none);
  add (V3D_QPU_A_ADD, D_R (0), acc (0), acc (1));
  add (V3D_QPU_A_MIN, D_R (0), acc (0), rf (1));
  add (V3D_QPU_A_SHR, D_R (1), rf (0), imm (-16));
  /* s = (itof (sx + i) + 0.5) / SW in rf19; the row's address part,
     base + (i << log2 bpp), in rf20; the first row, wg y * rows, in rf21 */
  pair (V3D_QPU_A_ADD, D_R (2), rf (4), acc (0), V3D_QPU_M_MOV, D_RF (18), acc (0), none);
  add (V3D_QPU_A_ITOF, D_R (2), acc (2), none);
  add (V3D_QPU_A_FADD, D_R (2), acc (2), imm (0x3F000000));	/* 0.5 */
  mul (V3D_QPU_M_FMUL, D_RF (19), acc (2), rf (6));
  add (V3D_QPU_A_SHL, D_R (0), rf (18), rf (10));
  add (V3D_QPU_A_ADD, D_RF (20), acc (0), rf (8));
  int log2rows = 0;
  while ((1 << log2rows) < rows)
    log2rows++;
  add (V3D_QPU_A_SHL, D_RF (21), acc (1), imm ((uint32_t) log2rows));

  for (int g = 0; g < rows / 4; g++)
    {
      if (g)
	add (V3D_QPU_A_ADD, D_RF (21), rf (21), imm (4));	/* the group's first row */
      /* its four rows, y = min (first + k, h - 1), in rf22-25; their
	 lookups started together (the TMU works on them at once) */
      for (int k = 0; k < 4; k++)
	{
	  add (V3D_QPU_A_ADD, D_R (3), rf (21), imm ((uint32_t) k));
	  add (V3D_QPU_A_MIN, D_RF (22 + k), acc (3), rf (3));
	  if (mode == NO_LOOKUP)
	    continue;
	  add (V3D_QPU_A_ADD, D_R (3), rf (5), rf (22 + k));
	  add (V3D_QPU_A_ITOF, D_R (3), acc (3), none);
	  add (V3D_QPU_A_FADD, D_R (3), acc (3), imm (0x3F000000));
	  mul (V3D_QPU_M_FMUL, D_R (3), acc (3), rf (7));
	  plain ()->sig.wrtmuc = true;		/* configuration 0 */
	  plain ()->sig.wrtmuc = true;		/* configuration 1 */
	  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TMUT), acc (3), none);
	  if (lod0)
	    {
	      mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TMUB), imm (0), none);	/* level 0 */
	      mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TMUSLOD), rf (19), none);
	    }
	  else
	    mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TMUS), rf (19), none);	/* starts it */
	}
      /* meanwhile, each row's address: rf20 + y * stride, in rf26-29 */
      for (int k = 0; k < 4; k++)
	{
	  mul (V3D_QPU_M_UMUL24, D_R (0), rf (22 + k), rf (9));
	  add (V3D_QPU_A_ADD, D_RF (26 + k), acc (0), rf (20));
	}
      /* each row's texel (two words of 16-bit floats: R | G << 16, B | A
	 << 16, in rf30+2k and rf31+2k), packed for the screen:
	 round (c * scale) << shift for R, G and B, ORed with the
	 constant, then written. The next row's results are loaded during
	 this row's packing. */
      if (mode == NO_LOOKUP)
	{
	  /* (timing) a constant colour: the constant */
	  for (int k = 0; k < 4; k++)
	    {
	      add (V3D_QPU_A_OR, D_M (V3D_QPU_WADDR_TMUD), rf (17), rf (17));
	      mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TMUAU), rf (26 + k), none);
	    }
	  continue;
	}
      ldtmu (30);
      ldtmu (31);
      plain ();
      for (int k = 0; k < 4; k++)
	{
	  uint32_t A = 30 + 2 * k, B = 31 + 2 * k;
	  mul (V3D_QPU_M_FMUL, D_R (0), rfl (A), rf (11));
	  pair (V3D_QPU_A_FTOIN, D_R (0), acc (0), none, V3D_QPU_M_FMUL, D_R (1), rfh (A), rf (12));
	  pair (V3D_QPU_A_FTOIN, D_R (1), acc (1), none, V3D_QPU_M_FMUL, D_R (2), rfl (B), rf (13));
	  add (V3D_QPU_A_SHL, D_R (0), acc (0), rf (14));
	  add (V3D_QPU_A_FTOIN, D_R (2), acc (2), none);
	  struct v3d_qpu_instr *i = add (V3D_QPU_A_SHL, D_R (1), acc (1), rf (15));
	  if (k < 3)
	    i->sig.ldtmu = true, i->sig_addr = (uint8_t) (A + 2);	/* the next row's */
	  i = add (V3D_QPU_A_OR, D_R (0), acc (0), acc (1));
	  if (k < 3)
	    i->sig.ldtmu = true, i->sig_addr = (uint8_t) (B + 2);
	  add (V3D_QPU_A_SHL, D_R (2), acc (2), rf (16));
	  add (V3D_QPU_A_OR, D_R (0), acc (0), acc (2));
	  if (mode == NO_WRITE)
	    {
	      ldunifrf (18);			/* (the write's configuration, unused) */
	      continue;
	    }
	  add (V3D_QPU_A_OR, D_M (V3D_QPU_WADDR_TMUD), acc (0), rf (17));
	  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TMUAU), rf (26 + k), none);
	}
    }

  /* the end: wait for the writes (TMUWT: a thread that ended with
     writes in flight hung the GPU now and then on the Pi, 0.38; Mesa
     waits too), then the last thread switch and its two delay slots */
  if (mode == FULL || mode == NO_LOOKUP)
    add (V3D_QPU_A_TMUWT, D_M (V3D_QPU_WADDR_NOP), none, none);
  plain ()->sig.thrsw = true;
  plain ();
  plain ();
}

/* (0.38, second form) Four threads to a QPU, as Mesa runs its shaders:
   while one thread waits for its lookups, the others run. Each thread
   has 32 registers (rf0-31), loses its accumulators at each thread
   switch, and may have two lookups (four result words) in flight. Rows
   go two at a time: both lookups started, a thread switch, then both
   rows packed and written. The last switch before the end is marked by
   a second thrsw straight after it (Mesa's "last thrsw"); the program
   isn't single-segment. */
static void
gen4 (int rows)
{
  n = 0;
  /* rf1 w-1, rf3 h-1, rf4 sx, rf5 sy, rf6 1/SW, rf7 1/SH, rf8 screen
     address, rf9 stride, rf10 log2 bytes a pixel, rf11-13 scales,
     rf14-16 shifts, rf17 the constant */
  for (uint32_t r = 1; r <= 17; r++)
    if (r != 2)
      ldunifrf (r);
  plain ();

  add (V3D_QPU_A_SHL, D_R (0), rf (0), imm (-16));
  add (V3D_QPU_A_SHR, D_R (0), acc (0), imm (12));
  add (V3D_QPU_A_EIDX, D_R (1), none, none);
  add (V3D_QPU_A_ADD, D_R (0), acc (0), acc (1));
  add (V3D_QPU_A_MIN, D_R (0), acc (0), rf (1));
  add (V3D_QPU_A_SHR, D_R (1), rf (0), imm (-16));
  /* s in rf19, the row's address part in rf20, the first row in rf21 */
  pair (V3D_QPU_A_ADD, D_R (2), rf (4), acc (0), V3D_QPU_M_MOV, D_RF (18), acc (0), none);
  add (V3D_QPU_A_ITOF, D_R (2), acc (2), none);
  add (V3D_QPU_A_FADD, D_R (2), acc (2), imm (0x3F000000));
  mul (V3D_QPU_M_FMUL, D_RF (19), acc (2), rf (6));
  add (V3D_QPU_A_SHL, D_R (0), rf (18), rf (10));
  add (V3D_QPU_A_ADD, D_RF (20), acc (0), rf (8));
  int log2rows = 0;
  while ((1 << log2rows) < rows)
    log2rows++;
  add (V3D_QPU_A_SHL, D_RF (21), acc (1), imm ((uint32_t) log2rows));

  for (int g = 0; g < rows / 2; g++)
    {
      /* two rows: y = min (first + k, h - 1); each one's address in
	 rf22+k; its lookup started */
      for (int k = 0; k < 2; k++)
	{
	  add (V3D_QPU_A_ADD, D_R (3), rf (21), imm ((uint32_t) k));
	  add (V3D_QPU_A_MIN, D_R (3), acc (3), rf (3));
	  pair (V3D_QPU_A_ADD, D_R (2), rf (5), acc (3), V3D_QPU_M_UMUL24, D_R (0), acc (3), rf (9));
	  pair (V3D_QPU_A_ITOF, D_R (2), acc (2), none, V3D_QPU_M_NOP, D_M (V3D_QPU_WADDR_NOP), none, none);
	  add (V3D_QPU_A_ADD, D_RF (22 + k), acc (0), rf (20));
	  add (V3D_QPU_A_FADD, D_R (2), acc (2), imm (0x3F000000));
	  mul (V3D_QPU_M_FMUL, D_R (2), acc (2), rf (7));
	  plain ()->sig.wrtmuc = true;		/* configuration 0 */
	  plain ()->sig.wrtmuc = true;		/* configuration 1 */
	  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TMUT), acc (2), none);
	  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TMUS), rf (19), none);
	}
      /* the switch while the TMU works; its two delay slots move the
	 first row on. The last group's switch is doubled (the last
	 thrsw). */
      int last = g == rows / 2 - 1;
      plain ()->sig.thrsw = true;
      if (last)
	plain ()->sig.thrsw = true;		/* (a thrsw can't share an instruction
					   with a small immediate) */
      add (V3D_QPU_A_ADD, D_RF (21), rf (21), imm (2));
      if (!last)
	plain ();
      /* the results: R | G << 16 and B | A << 16 for each row, in
	 rf24-27 */
      ldtmu (24);
      ldtmu (25);
      ldtmu (26);
      ldtmu (27);
      for (int k = 0; k < 2; k++)
	{
	  uint32_t A = 24 + 2 * k, B = 25 + 2 * k;
	  mul (V3D_QPU_M_FMUL, D_R (0), rfl (A), rf (11));
	  pair (V3D_QPU_A_FTOIN, D_R (0), acc (0), none, V3D_QPU_M_FMUL, D_R (1), rfh (A), rf (12));
	  pair (V3D_QPU_A_FTOIN, D_R (1), acc (1), none, V3D_QPU_M_FMUL, D_R (2), rfl (B), rf (13));
	  add (V3D_QPU_A_SHL, D_R (0), acc (0), rf (14));
	  add (V3D_QPU_A_FTOIN, D_R (2), acc (2), none);
	  add (V3D_QPU_A_SHL, D_R (1), acc (1), rf (15));
	  add (V3D_QPU_A_OR, D_R (0), acc (0), acc (1));
	  add (V3D_QPU_A_SHL, D_R (2), acc (2), rf (16));
	  add (V3D_QPU_A_OR, D_R (0), acc (0), acc (2));
	  add (V3D_QPU_A_OR, D_M (V3D_QPU_WADDR_TMUD), acc (0), rf (17));
	  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TMUAU), rf (22 + k), none);
	}
    }
  /* the end: wait for the writes, then the last thread switch */
  add (V3D_QPU_A_TMUWT, D_M (V3D_QPU_WADDR_NOP), none, none);
  plain ()->sig.thrsw = true;
  plain ();
  plain ();
}

/* (V3DJob's timings) Four pixels a lane, 64 a thread across: each
   row's four lookups a lane, then one 16-byte write a lane (TMU vec4),
   a quarter of the write requests. look: 0 for writes only. One thread
   a QPU. Uniforms: the 16 constants, then for each row its 4 lookups'
   configurations (unless look is 0) and its write's. */
static void
gen_v4 (int rows, int look)
{
  n = 0;
  for (uint32_t r = 1; r <= 17; r++)
    if (r != 2)
      ldunifrf (r);
  plain ();
  /* i0 = min (wg x * 64 + eidx * 4, w - 4): rf1 is w - 1, so w - 4 is
     rf1 - 3 */
  add (V3D_QPU_A_SHL, D_R (0), rf (0), imm (-16));
  add (V3D_QPU_A_SHR, D_R (0), acc (0), imm (10));		/* wg x * 64 */
  add (V3D_QPU_A_EIDX, D_R (1), none, none);
  add (V3D_QPU_A_SHL, D_R (1), acc (1), imm (2));
  add (V3D_QPU_A_ADD, D_R (0), acc (0), acc (1));
  add (V3D_QPU_A_SUB, D_R (2), rf (1), imm (3));
  add (V3D_QPU_A_MIN, D_RF (18), acc (0), acc (2));
  /* s for its four pixels in rf19-22 */
  for (int j = 0; j < 4; j++)
    {
      add (V3D_QPU_A_ADD, D_R (2), rf (4), rf (18));
      if (j)
	add (V3D_QPU_A_ADD, D_R (2), acc (2), imm ((uint32_t) j));
      add (V3D_QPU_A_ITOF, D_R (2), acc (2), none);
      add (V3D_QPU_A_FADD, D_R (2), acc (2), imm (0x3F000000));
      mul (V3D_QPU_M_FMUL, D_RF (19 + j), acc (2), rf (6));
    }
  /* the row's address part in rf23; the first row in rf21... (rf24) */
  add (V3D_QPU_A_SHL, D_R (0), rf (18), rf (10));
  add (V3D_QPU_A_ADD, D_RF (23), acc (0), rf (8));
  add (V3D_QPU_A_SHR, D_R (1), rf (0), imm (-16));
  int log2rows = 0;
  while ((1 << log2rows) < rows)
    log2rows++;
  add (V3D_QPU_A_SHL, D_RF (24), acc (1), imm ((uint32_t) log2rows));
  for (int r = 0; r < rows; r++)
    {
      if (r)
	add (V3D_QPU_A_ADD, D_RF (24), rf (24), imm (1));
      add (V3D_QPU_A_MIN, D_R (3), rf (24), rf (3));
      mul (V3D_QPU_M_UMUL24, D_R (0), acc (3), rf (9));
      add (V3D_QPU_A_ADD, D_RF (25), acc (0), rf (23));
      if (!look)
	{
	  for (int j = 0; j < 4; j++)
	    add (V3D_QPU_A_OR, D_M (V3D_QPU_WADDR_TMUD), rf (17), rf (17));
	  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TMUAU), rf (25), none);
	  continue;
	}
      add (V3D_QPU_A_ADD, D_R (2), rf (5), acc (3));
      add (V3D_QPU_A_ITOF, D_R (2), acc (2), none);
      add (V3D_QPU_A_FADD, D_R (2), acc (2), imm (0x3F000000));
      mul (V3D_QPU_M_FMUL, D_RF (26), acc (2), rf (7));
      for (int j = 0; j < 4; j++)
	{
	  plain ()->sig.wrtmuc = true;
	  plain ()->sig.wrtmuc = true;
	  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TMUT), rf (26), none);
	  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TMUS), rf (19 + j), none);
	}
      /* the results, two words a pixel, in rf30-37... (rf27-34) */
      for (int j = 0; j < 8; j++)
	ldtmu (27 + j);
      plain ();
      for (int j = 0; j < 4; j++)
	{
	  uint32_t A = 27 + 2 * j, B = 28 + 2 * j;
	  mul (V3D_QPU_M_FMUL, D_R (0), rfl (A), rf (11));
	  pair (V3D_QPU_A_FTOIN, D_R (0), acc (0), none, V3D_QPU_M_FMUL, D_R (1), rfh (A), rf (12));
	  pair (V3D_QPU_A_FTOIN, D_R (1), acc (1), none, V3D_QPU_M_FMUL, D_R (2), rfl (B), rf (13));
	  add (V3D_QPU_A_SHL, D_R (0), acc (0), rf (14));
	  add (V3D_QPU_A_FTOIN, D_R (2), acc (2), none);
	  add (V3D_QPU_A_SHL, D_R (1), acc (1), rf (15));
	  add (V3D_QPU_A_OR, D_R (0), acc (0), acc (1));
	  add (V3D_QPU_A_SHL, D_R (2), acc (2), rf (16));
	  add (V3D_QPU_A_OR, D_R (0), acc (0), acc (2));
	  add (V3D_QPU_A_OR, D_M (V3D_QPU_WADDR_TMUD), acc (0), rf (17));
	}
      mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TMUAU), rf (25), none);
    }
  add (V3D_QPU_A_TMUWT, D_M (V3D_QPU_WADDR_NOP), none, none);
  plain ()->sig.thrsw = true;
  plain ();
  plain ();
}

/* (V3DJob's diagnosis, 0.38) Lookups only, 16 rows a thread, four at a
   time, the results read and dropped; the uniforms as PRESENT's (the
   writes' configurations read and dropped). how:
     0 SAME: every lane at the source's middle (the TMU's own rate)
     1 QUAD: lanes as a 4x4 block (2x2 quads, as fragment shaders),
       4 rows of blocks a thread: 4 across, 16 down
     2 OUT32: as PRESENT's, 32-bit results (four words: the sampler's
       configuration | 1, the texture's | 15)
     3 ONE: as PRESENT's, one lookup at a time */
static void
gen_diag (int how)
{
  n = 0;
  for (uint32_t r = 1; r <= 17; r++)
    if (r != 2)
      ldunifrf (r);
  plain ();
  if (how == 1)
    {
      /* x = wg x * 4 + (eidx & 3), y0 = wg y * 16 + (eidx >> 2) */
      add (V3D_QPU_A_SHL, D_R (0), rf (0), imm (-16));
      add (V3D_QPU_A_SHR, D_R (0), acc (0), imm (14));	/* wg x * 4 */
      add (V3D_QPU_A_EIDX, D_R (1), none, none);
      add (V3D_QPU_A_AND, D_R (2), acc (1), imm (3));
      add (V3D_QPU_A_ADD, D_R (0), acc (0), acc (2));
      add (V3D_QPU_A_MIN, D_R (0), acc (0), rf (1));
      add (V3D_QPU_A_SHR, D_R (1), acc (1), imm (2));		/* eidx >> 2 */
      add (V3D_QPU_A_SHR, D_R (3), rf (0), imm (-16));
      add (V3D_QPU_A_SHL, D_R (3), acc (3), imm (4));		/* wg y * 16 */
      add (V3D_QPU_A_ADD, D_RF (21), acc (3), acc (1));
    }
  else
    {
      add (V3D_QPU_A_SHL, D_R (0), rf (0), imm (-16));
      add (V3D_QPU_A_SHR, D_R (0), acc (0), imm (12));
      add (V3D_QPU_A_EIDX, D_R (1), none, none);
      add (V3D_QPU_A_ADD, D_R (0), acc (0), acc (1));
      add (V3D_QPU_A_MIN, D_R (0), acc (0), rf (1));
      add (V3D_QPU_A_SHR, D_R (1), rf (0), imm (-16));
      add (V3D_QPU_A_SHL, D_RF (21), acc (1), imm (4));
    }
  /* s in rf19 */
  add (V3D_QPU_A_ADD, D_R (2), rf (4), acc (0));
  add (V3D_QPU_A_ITOF, D_R (2), acc (2), none);
  add (V3D_QPU_A_FADD, D_R (2), acc (2), imm (0x3F000000));
  mul (V3D_QPU_M_FMUL, D_RF (19), acc (2), rf (6));
  if (how == 0)
    mul (V3D_QPU_M_MOV, D_RF (19), imm (0x3F000000), none);	/* 0.5 */
  int words = how == 2 ? 4 : 2, batch = how == 3 ? 1 : 4;
  int step = how == 1 ? 4 : 1;			/* rows of lanes a lookup */
  for (int g = 0; g < 16 / step / batch; g++)
    {
      for (int k = 0; k < batch; k++)
	{
	  int row = (g * batch + k) * step;
	  add (V3D_QPU_A_ADD, D_R (3), rf (21), imm ((uint32_t) (row < 16 ? row : 0)));
	  if (row >= 16)
	    add (V3D_QPU_A_ADD, D_R (3), acc (3), imm ((uint32_t) (row - 15)));
	  add (V3D_QPU_A_MIN, D_R (3), acc (3), rf (3));
	  add (V3D_QPU_A_ADD, D_R (3), rf (5), acc (3));
	  add (V3D_QPU_A_ITOF, D_R (3), acc (3), none);
	  add (V3D_QPU_A_FADD, D_R (3), acc (3), imm (0x3F000000));
	  mul (V3D_QPU_M_FMUL, D_R (3), acc (3), rf (7));
	  if (how == 0)
	    mul (V3D_QPU_M_MOV, D_R (3), imm (0x3F000000), none);
	  plain ()->sig.wrtmuc = true;
	  plain ()->sig.wrtmuc = true;
	  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TMUT), acc (3), none);
	  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TMUS), rf (19), none);
	}
      for (int k = 0; k < batch * words; k++)
	ldtmu (30 + (k & 7));
      for (int k = 0; k < batch; k++)
	ldunifrf (18);			/* (the write's configuration) */
    }
  plain ()->sig.thrsw = true;
  plain ();
  plain ();
}

/* (V3DJob's diagnosis, 0.38) Which QPUs run the workgroups: each one
   writes its thread's TIDX (unique to a thread on the whole GPU) to
   base + 4 * (wg y * across + wg x). Uniforms: across, the base. */
static void
gen_tidx (void)
{
  n = 0;
  ldunifrf (1);
  ldunifrf (3);
  plain ();
  add (V3D_QPU_A_SHR, D_R (0), rf (0), imm (-16));
  mul (V3D_QPU_M_UMUL24, D_R (0), acc (0), rf (1));
  add (V3D_QPU_A_SHL, D_R (1), rf (0), imm (-16));
  add (V3D_QPU_A_SHR, D_R (1), acc (1), imm (-16));
  add (V3D_QPU_A_ADD, D_R (0), acc (0), acc (1));
  add (V3D_QPU_A_SHL, D_R (0), acc (0), imm (2));
  add (V3D_QPU_A_ADD, D_R (0), acc (0), rf (3));
  add (V3D_QPU_A_TIDX, D_R (1), none, none);
  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TMUD), acc (1), none);
  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TMUA), acc (0), none);
  add (V3D_QPU_A_TMUWT, D_M (V3D_QPU_WADDR_NOP), none, none);
  plain ()->sig.thrsw = true;
  plain ();
  plain ();
}

/* PRESENT's program: rows a thread, threads a QPU (V3DJob's timings,
   0.38) */
#define ROWS 16
#define THREADS 1

/* ---- (0.40) PRESENT's scaling as a draw ------------------------------

   The scaled frame drawn as one rectangle (a triangle strip of four
   vertices) with the source as its texture, so the screen is written
   through the tile buffer as whole tiles, as a plain present's stores
   are, instead of the TMU's writes (0.38: about twice a plain present).
   Three programs, one thread; the coordinate and vertex shaders single
   segment (no thread switch before the end), the fragment shader with
   its last thread switch before its tile buffer writes:

   The vertices come already placed (V3DRender works them out): attribute
   0 is Xs, Ys (ints, 1/256 pixel, in the frame), attribute 1 is the
   texture's s, t. The VPM's input and output share one segment, rows in
   order: the coordinate shader reads Xs, Ys (rows 0, 1) and writes the
   clip position (0, 0, 0, 1: clipping is off), then Xs, Ys (rows 0-5);
   the vertex shader reads Xs, Ys, s, t (rows 0-3) and writes Xs, Ys, Zs
   (0), 1/Wc (1), then the two varyings s, t (rows 0-5). (Mesa's layout,
   v3d_nir_lower_io.c.) Both wait for their VPM writes (GFXH-1684).

   The fragment shader: s and t from the varyings (Mesa's perspective
   form, vary * W + C; W is 1), one lookup (uniforms 0 and 1: the
   texture's state and sampler, as the compute program's), and its two
   16-bit words straight to the tile buffer (TLB, F16, the default
   configuration all ones: per pixel, render target 0, swapped halves,
   four channels, Mesa's for an 8-bit target). */
static void
end_prog (void)
{
  plain ()->sig.thrsw = true;
  plain ();
  plain ();
}

/* A fragment shader always switches thread before its tile buffer
   writes, the last switch (two in a row) taking it into its final
   section, where it holds the tile's scoreboard (Mesa:
   vir_emit_last_thrsw; only non-fragment shaders may start there). Its
   third slot is a nop. On the Pi, a fragment shader started in the final
   section had its writes dropped: nothing drawn. */
static void
last_thrsw (void)
{
  plain ()->sig.thrsw = true;
  plain ()->sig.thrsw = true;
  plain ();
}

static int with_marker;
static void marker (void);

static void
gen_draw_cs (void)
{
  n = 0;
  if (with_marker)
    marker ();
  add (V3D_QPU_A_LDVPMV_IN, D_RF (1), imm (0), none);
  add (V3D_QPU_A_LDVPMV_IN, D_RF (2), imm (1), none);
  mul (V3D_QPU_M_MOV, D_RF (3), imm (0x3F800000), none);	/* 1.0 */
  mul (V3D_QPU_M_MOV, D_RF (4), imm (0), none);
  add (V3D_QPU_A_STVPMV, D_M (V3D_QPU_WADDR_NOP), imm (0), rf (4));	/* Xc */
  add (V3D_QPU_A_STVPMV, D_M (V3D_QPU_WADDR_NOP), imm (1), rf (4));	/* Yc */
  add (V3D_QPU_A_STVPMV, D_M (V3D_QPU_WADDR_NOP), imm (2), rf (4));	/* Zc */
  add (V3D_QPU_A_STVPMV, D_M (V3D_QPU_WADDR_NOP), imm (3), rf (3));	/* Wc */
  add (V3D_QPU_A_STVPMV, D_M (V3D_QPU_WADDR_NOP), imm (4), rf (1));	/* Xs */
  add (V3D_QPU_A_STVPMV, D_M (V3D_QPU_WADDR_NOP), imm (5), rf (2));	/* Ys */
  add (V3D_QPU_A_VPMWT, D_M (V3D_QPU_WADDR_NOP), none, none);
  end_prog ();
}

static void
gen_draw_vs (void)
{
  n = 0;
  if (with_marker)
    marker ();
  add (V3D_QPU_A_LDVPMV_IN, D_RF (1), imm (0), none);
  add (V3D_QPU_A_LDVPMV_IN, D_RF (2), imm (1), none);
  add (V3D_QPU_A_LDVPMV_IN, D_RF (5), imm (2), none);
  add (V3D_QPU_A_LDVPMV_IN, D_RF (6), imm (3), none);
  mul (V3D_QPU_M_MOV, D_RF (3), imm (0x3F800000), none);
  mul (V3D_QPU_M_MOV, D_RF (4), imm (0), none);
  add (V3D_QPU_A_STVPMV, D_M (V3D_QPU_WADDR_NOP), imm (0), rf (1));	/* Xs */
  add (V3D_QPU_A_STVPMV, D_M (V3D_QPU_WADDR_NOP), imm (1), rf (2));	/* Ys */
  add (V3D_QPU_A_STVPMV, D_M (V3D_QPU_WADDR_NOP), imm (2), rf (4));	/* Zs */
  add (V3D_QPU_A_STVPMV, D_M (V3D_QPU_WADDR_NOP), imm (3), rf (3));	/* 1/Wc */
  add (V3D_QPU_A_STVPMV, D_M (V3D_QPU_WADDR_NOP), imm (4), rf (5));	/* s */
  add (V3D_QPU_A_STVPMV, D_M (V3D_QPU_WADDR_NOP), imm (5), rf (6));	/* t */
  add (V3D_QPU_A_VPMWT, D_M (V3D_QPU_WADDR_NOP), none, none);
  end_prog ();
}

static void
gen_draw_fs (void)
{
  n = 0;
  /* payload: rf0 W, rf1 centroid W, rf2 Z. ldvary writes its register
     now and r5 (the C coefficient) an instruction later. */
  struct v3d_qpu_instr *i = plain ();
  i->sig.ldvary = true, i->sig_addr = 3;			/* s's */
  plain ();
  pair (V3D_QPU_A_OR, D_RF (5), acc (5), acc (5),		/* its C */
	V3D_QPU_M_FMUL, D_RF (4), rf (3), rf (0));
  i = add (V3D_QPU_A_FADD, D_RF (7), rf (4), rf (5));		/* s */
  i->sig.ldvary = true, i->sig_addr = 6;			/* t's */
  plain ();
  pair (V3D_QPU_A_OR, D_RF (9), acc (5), acc (5),
	V3D_QPU_M_FMUL, D_RF (8), rf (6), rf (0));
  add (V3D_QPU_A_FADD, D_RF (10), rf (8), rf (9));		/* t */
  plain ()->sig.wrtmuc = true;		/* configuration 0: the texture */
  plain ()->sig.wrtmuc = true;		/* configuration 1: the sampler */
  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TMUT), rf (10), none);
  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TMUS), rf (7), none);	/* starts it */
  /* a thread switch before the results, as Mesa does: a 2-way threaded
     fragment shader that waited at ldtmu without one hung the GPU on
     the Pi (0.40) */
  plain ()->sig.thrsw = true;
  plain ();
  plain ();
  ldtmu (11);
  ldtmu (12);
  if (with_marker)
    marker ();
  last_thrsw ();
  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TLB), rf (11), none);
  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TLB), rf (12), none);
  end_prog ();
}

/* (0.40, for finding faults on the Pi) a marker: uniforms address,
   value, write configuration; the value written there through the TMU */
static void
marker (void)
{
  ldunifrf (20);
  ldunifrf (21);
  add (V3D_QPU_A_OR, D_M (V3D_QPU_WADDR_TMUD), rf (21), rf (21));
  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TMUAU), rf (20), none);
  add (V3D_QPU_A_TMUWT, D_M (V3D_QPU_WADDR_NOP), none, none);
}

/* (0.40, for finding faults on the Pi) the fragment shader writing its
   two uniforms to the tile buffer: a constant colour, no lookup */
static void
gen_draw_fs_const (void)
{
  n = 0;
  ldunifrf (11);
  ldunifrf (12);
  last_thrsw ();
  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TLB), rf (11), none);
  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TLB), rf (12), none);
  end_prog ();
}

/* (0.40, faults) the varyings only: s, t as the colour's R, G (f16),
   B and A from a uniform */
static void
vary_st (void)
{
  struct v3d_qpu_instr *i = plain ();
  i->sig.ldvary = true, i->sig_addr = 3;
  plain ();
  pair (V3D_QPU_A_OR, D_RF (5), acc (5), acc (5), V3D_QPU_M_FMUL, D_RF (4), rf (3), rf (0));
  i = add (V3D_QPU_A_FADD, D_RF (7), rf (4), rf (5));
  i->sig.ldvary = true, i->sig_addr = 6;
  plain ();
  pair (V3D_QPU_A_OR, D_RF (9), acc (5), acc (5), V3D_QPU_M_FMUL, D_RF (8), rf (6), rf (0));
  add (V3D_QPU_A_FADD, D_RF (10), rf (8), rf (9));
}

static void
gen_draw_fs_vary (void)
{
  n = 0;
  vary_st ();
  add (V3D_QPU_A_VFPACK, D_RF (11), rf (7), rf (10));
  ldunifrf (12);
  last_thrsw ();
  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TLB), rf (11), none);
  mul (V3D_QPU_M_MOV, D_M (V3D_QPU_WADDR_TLB), rf (12), none);
  end_prog ();
}

int
main (int argc, char **argv)
{
  if (argc < 3)
    return 2;
  FILE *f = fopen (argv[1], "w");
  if (!f)
    return 1;
  fprintf (f, "/* v3d_scale_prog.h: made by tools/qpu/mkscale (Mesa's QPU packer),\n"
	      "   V3D 4.2. PRESENT's scaling program (0.38); its uniforms are listed\n"
	      "   in tools/qpu/mkscale.c and built by v3d_scale.h. */\n"
	      "#define V3D_SCALE_ROWS %d\n#define V3D_SCALE_GROUP %d\n#define V3D_SCALE_THREADS %d\n",
	   ROWS, THREADS == 4 ? 2 : 4, THREADS);
  if (THREADS == 4)
    gen4 (ROWS);
  else
    gen (ROWS, FULL);
  if (emit (f, "v3d_scale_prog"))
    return 1;
  fclose (f);

  /* V3DJob's timings: 4 and 16 rows a thread, and the parts on their own */
  f = fopen (argv[2], "w");
  if (!f)
    return 1;
  fprintf (f, "/* scale_progs.h: made by tools/qpu/mkscale: PRESENT's scaling program\n"
	      "   (0.38) and parts of it, for V3DJob's timings. */\n");
  static const struct { int rows; enum mode mode; int lod; const char *name; } v[] = {
    { 4, FULL, 0, "scale_full4" }, { 16, FULL, 0, "scale_full16" }, { 32, FULL, 0, "scale_full32" },
    { 16, NO_LOOKUP, 0, "scale_nolookup16" }, { 16, NO_WRITE, 0, "scale_nowrite16" },
    { 16, NO_WRITE, 1, "scale_nowrite16_lod" }, { 16, FULL, 1, "scale_full16_lod" },
    { 16, EMPTY, 0, "scale_empty" },
  };
  for (unsigned k = 0; k < sizeof v / sizeof v[0]; k++)
    {
      lod0 = v[k].lod;
      gen (v[k].rows, v[k].mode);
      lod0 = 0;
      if (emit (f, v[k].name))
	return 1;
    }
  /* the diagnosis */
  static const char *dn[4] = { "scale_diag_same", "scale_diag_quad", "scale_diag_out32", "scale_diag_one" };
  for (int k = 0; k < 4; k++)
    {
      gen_diag (k);
      if (emit (f, dn[k]))
	return 1;
    }
  gen_tidx ();
  if (emit (f, "scale_tidx"))
    return 1;
  /* four pixels a lane, 16-byte writes */
  gen_v4 (16, 0);
  if (emit (f, "scale_v4_writes16"))
    return 1;
  gen_v4 (8, 1);
  if (emit (f, "scale_v4_full8"))
    return 1;
  /* four threads a QPU: 8, 16 and 32 rows a thread */
  static const struct { int rows; const char *name; } t4[] = {
    { 8, "scale4t_8" }, { 16, "scale4t_16" }, { 32, "scale4t_32" },
  };
  for (unsigned k = 0; k < sizeof t4 / sizeof t4[0]; k++)
    {
      gen4 (t4[k].rows);
      if (emit (f, t4[k].name))
	return 1;
    }
  fclose (f);

  /* (0.40) the draw's three programs */
  if (argc > 3)
    {
      f = fopen (argv[3], "w");
      if (!f)
	return 1;
      fprintf (f, "/* v3d_draw_prog.h: made by tools/qpu/mkscale (Mesa's QPU packer),\n"
		  "   V3D 4.2. PRESENT's scaling as a draw (0.40): the coordinate,\n"
		  "   vertex and fragment shaders, described in tools/qpu/mkscale.c. */\n");
      gen_draw_cs ();
      if (emit (f, "v3d_draw_cs"))
	return 1;
      gen_draw_vs ();
      if (emit (f, "v3d_draw_vs"))
	return 1;
      gen_draw_fs ();
      if (emit (f, "v3d_draw_fs"))
	return 1;
      gen_draw_fs_const ();
      if (emit (f, "v3d_draw_fs_const"))
	return 1;
      with_marker = 1;
      gen_draw_cs ();
      if (emit (f, "v3d_draw_cs_mark"))
	return 1;
      gen_draw_vs ();
      if (emit (f, "v3d_draw_vs_mark"))
	return 1;
      gen_draw_fs ();
      if (emit (f, "v3d_draw_fs_mark"))
	return 1;
      with_marker = 0;
      gen_draw_fs_vary ();
      if (emit (f, "v3d_draw_fs_vary"))
	return 1;
      fclose (f);
    }
  return 0;
}

/* (0.40) a threaded fragment shader must switch threads between starting
   a lookup and reading its results: waiting at ldtmu without a switch hung
   the GPU on the Pi (the host simulator doesn't run fragment shaders) */
static int
check_fs (const char *name)
{
  int pending = 0;
  for (int k = 0; k < n; k++)
    {
      const struct v3d_qpu_instr *i = &prog[k];
      if (i->sig.thrsw)
	pending = 0;
      if (i->sig.ldtmu && pending)
	{
	  fprintf (stderr, "mkscale: %s: instruction %d: ldtmu with no thread switch "
		   "since the lookup\n", name, k);
	  return 1;
	}
      if ((i->alu.add.op != V3D_QPU_A_NOP && i->alu.add.magic_write
	   && v3d_qpu_magic_waddr_is_tmu (&dev, i->alu.add.waddr))
	  || (i->alu.mul.op != V3D_QPU_M_NOP && i->alu.mul.magic_write
	      && v3d_qpu_magic_waddr_is_tmu (&dev, i->alu.mul.waddr)))
	pending = 1;
    }
  return 0;
}

static int
emit (FILE *f, const char *name)
{
  if (strstr (name, "_fs") && check_fs (name))
    return 1;
  fprintf (f, "static const uint64_t %s[] = {\n", name);
  for (int k = 0; k < n; k++)
    {
      uint64_t w;
      if (!v3d_qpu_instr_pack (&dev, &prog[k], &w))
	{
	  fprintf (stderr, "mkscale: %s: instruction %d won't pack\n", name, k);
	  return 1;
	}
      struct v3d_qpu_instr back;
      if (!v3d_qpu_instr_unpack (&dev, w, &back))
	{
	  fprintf (stderr, "mkscale: %s: instruction %d won't unpack\n", name, k);
	  return 1;
	}
      fprintf (f, "  0x%016llxull,\t/* %s */\n", (unsigned long long) w, v3d_qpu_disasm (&dev, w));
    }
  fprintf (f, "};\n");
  return 0;
}
