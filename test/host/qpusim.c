/* qpusim.c: see qpusim.h.

   What it holds the programs to, beyond decoding:
   - an instruction it doesn't know (op, unpack, pack, condition, flags,
     signal) is an error, not ignored;
   - two uniform reads in one instruction, or both ALUs writing the same
     register, are errors;
   - every memory access must be inside a buffer the test made (the mem
     callback), so a wrong address fails;
   - a lookup needs both configuration words first; a write's type and
     op must be ones V3DRender uses (16 or 32 bits, regular);
   - the program must end with thrsw and its two delay slots, within 2048
     instructions;
   - (four threads a QPU) only rf0-31; the accumulators are scrambled at
     each thread switch (they aren't kept across one); two lookups (four
     result words) in flight at most; a thrsw no nearer than three
     instructions to the last; the last switch before the end marked by a
     second thrsw straight after it, and the end being the thrsw after
     that.

   SPDX-License-Identifier: GPL-2.0-or-later
   Copyright (c) 2026 Andrew Youll */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "qpu_instr.h"
#include "qpu_disasm.h"
#include "qpusim.h"

static const struct v3d_device_info dev = { .ver = 42 };

#define L 16

union fu { float f; uint32_t u; };

static float
as_f (uint32_t u)
{
  union fu x = { .u = u };
  return x.f;
}

static uint32_t
as_u (float f)
{
  union fu x = { .f = f };
  return x.u;
}

uint16_t
qpusim_f32_to_f16 (float f)
{
  uint32_t x = as_u (f), sign = (x >> 16) & 0x8000;
  int e = (int) ((x >> 23) & 0xFF) - 127 + 15;
  uint32_t m = x & 0x7FFFFF;
  if (((x >> 23) & 0xFF) == 0xFF)
    return (uint16_t) (sign | 0x7C00 | (m ? 0x200 : 0));
  if (e >= 31)
    return (uint16_t) (sign | 0x7C00);
  if (e <= 0)
    {
      if (e < -10)
	return (uint16_t) sign;
      m |= 0x800000;
      uint32_t shift = (uint32_t) (14 - e);
      uint32_t h = m >> shift, rest = m & ((1u << shift) - 1), half = 1u << (shift - 1);
      if (rest > half || (rest == half && (h & 1)))
	h++;
      return (uint16_t) (sign | h);
    }
  uint32_t h = (uint32_t) e << 10 | m >> 13, rest = m & 0x1FFF;
  if (rest > 0x1000 || (rest == 0x1000 && (h & 1)))
    h++;
  return (uint16_t) (sign | h);
}

float
qpusim_f16_to_f32 (uint16_t h)
{
  uint32_t sign = (uint32_t) (h & 0x8000) << 16, e = (h >> 10) & 31, m = h & 0x3FF;
  if (e == 31)
    return as_f (sign | 0x7F800000u | m << 13);
  if (!e)
    {
      float v = (float) m / 1024.0f / 16384.0f;
      return sign ? -v : v;
    }
  return as_f (sign | (e - 15 + 127) << 23 | m << 13);
}

uint32_t
qpusim_uif_offset (uint32_t cpp, uint32_t padded_h, uint32_t x, uint32_t y, int do_xor)
{
  uint32_t utile_w = cpp == 2 ? 8 : 4, utile_h = 4;
  uint32_t log2_mb_w = cpp == 2 ? 4 : 3, log2_mb_h = 3;
  uint32_t mb_x = x >> log2_mb_w, mb_y = y >> log2_mb_h;
  uint32_t px = x - (mb_x << log2_mb_w), py = y - (mb_y << log2_mb_h);
  if (do_xor && (mb_x / 4) & 1)
    mb_y ^= 0x10;
  uint32_t mb_h = ((padded_h + 7) & ~7u) >> log2_mb_h;
  uint32_t mb_id = ((mb_x / 4) * ((mb_h - 1) * 4)) + mb_x + mb_y * 4;
  uint32_t top = py < utile_h, left = px < utile_w;
  return mb_id * 256 + (!top) * 128 + (!left) * 64
	 + (px & (utile_w - 1)) * cpp + (py & (utile_h - 1)) * utile_w * cpp;
}

static uint64_t
bits (const uint8_t *b, uint32_t start, uint32_t size)
{
  uint64_t v = 0;
  for (uint32_t i = 0; i < size; i++)
    v |= (uint64_t) ((b[(start + i) / 8] >> ((start + i) % 8)) & 1) << i;
  return v;
}

struct thread
{
  uint32_t rf[64][L], acc[6][L];
  uint32_t unif;			/* the next uniform's address */
  uint32_t cfg[4], ncfg;		/* lookup configuration (wrtmuc) */
  float t[L];				/* TMUT */
  uint32_t ret[L][64], nret, rret;	/* lookup results, per lane */
  uint32_t inflight;			/* lookups not yet read */
  uint32_t data[L][4], ndata;		/* TMUD */
};

struct run
{
  int threads;				/* 1 or 4 a QPU */
  qpusim_mem mem;
  struct qpusim_stats *st;
  char *why;
  unsigned why_len;
  int bad;
};

static void
fail (struct run *r, const char *what, uint32_t pc)
{
  if (!r->bad)
    snprintf (r->why, r->why_len, "%s (instruction %u)", what, pc);
  r->bad = 1;
}

static uint32_t
uniform (struct run *r, struct thread *t, uint32_t pc)
{
  uint8_t *p = r->mem (t->unif, 4);
  if (!p)
    {
      fail (r, "uniform outside the buffers", pc);
      return 0;
    }
  t->unif += 4;
  uint32_t v;
  memcpy (&v, p, 4);
  return v;
}

/* a texel's channels, 0..1 */
static void
texel (const uint8_t *m, uint32_t type, float c[4])
{
  if (type == 4)
    for (int i = 0; i < 4; i++)
      c[i] = m[i] / 255.0f;
  else
    {
      /* widened to 8 bits by repeating the top bits, as the Pi's texture
	 unit does (V3DJob, 0.38: 3 reads as 24, not 25) */
      uint32_t v = m[0] | m[1] << 8, r = v >> 11, g = (v >> 5) & 63, b = v & 31;
      c[0] = (float) (r << 3 | r >> 2) / 255.0f, c[1] = (float) (g << 2 | g >> 4) / 255.0f;
      c[2] = (float) (b << 3 | b >> 2) / 255.0f, c[3] = 1;
    }
}

/* one lane's lookup at (s, t) */
static int
lookup (struct run *r, struct thread *th, int lane, float s, float tt, uint32_t pc)
{
  uint32_t p0 = th->cfg[0], p1 = th->cfg[1];
  uint8_t *tsr = r->mem (p0 & ~0xFu, 24), *smp = r->mem (p1 & ~7u, 24);
  if (!tsr || !smp)
    {
      fail (r, "texture or sampler record outside the buffers", pc);
      return -1;
    }
  uint32_t base = (uint32_t) bits (tsr, 0, 32) & ~63u;
  uint32_t w = (uint32_t) bits (tsr, 58, 14), h = (uint32_t) bits (tsr, 72, 14);
  uint32_t type = (uint32_t) bits (tsr, 100, 7);
  uint32_t swz[4] = { (uint32_t) bits (tsr, 108, 3), (uint32_t) bits (tsr, 111, 3),
		      (uint32_t) bits (tsr, 114, 3), (uint32_t) bits (tsr, 117, 3) };
  uint32_t ub_pad = (uint32_t) bits (tsr, 128, 4), xor = (uint32_t) bits (tsr, 132, 1);
  if ((type != 4 && type != 6) || !bits (tsr, 134, 1) || !bits (tsr, 107, 1)
      || bits (tsr, 0, 6) || bits (tsr, 32, 26) || bits (tsr, 86, 14) != 1
      || bits (tsr, 120, 8) || !w || !h)
    {
      fail (r, "a texture record it doesn't take", pc);
      return -1;
    }
  int nearest = (int) bits (smp, 0, 1);
  if (bits (smp, 0, 1) != bits (smp, 1, 1) || !bits (smp, 2, 1)
      || bits (smp, 48, 3) != 1 || bits (smp, 51, 3) != 1 || (p1 & 7))
    {
      fail (r, "a sampler it doesn't take", pc);
      return -1;
    }
  uint32_t cpp = type == 4 ? 4 : 2, padded = (((h + 7) >> 3) + ub_pad) * 8;
  float c[4] = { 0, 0, 0, 0 };
  if (nearest)
    {
      int x = (int) floorf (s * (float) w), y = (int) floorf (tt * (float) h);
      x = x < 0 ? 0 : x >= (int) w ? (int) w - 1 : x;
      y = y < 0 ? 0 : y >= (int) h ? (int) h - 1 : y;
      uint8_t *m = r->mem (base + qpusim_uif_offset (cpp, padded, (uint32_t) x, (uint32_t) y, (int) xor), cpp);
      if (!m)
	{
	  fail (r, "texel outside the buffers", pc);
	  return -1;
	}
      texel (m, type, c);
    }
  else
    {
      /* bilinear: weights to 1/256, the edges clamped */
      float u = s * (float) w - 0.5f, v = tt * (float) h - 0.5f;
      int x0 = (int) floorf (u), y0 = (int) floorf (v);
      float fx = floorf ((u - (float) x0) * 256.0f) / 256.0f;
      float fy = floorf ((v - (float) y0) * 256.0f) / 256.0f;
      for (int j = 0; j < 2; j++)
	for (int i = 0; i < 2; i++)
	  {
	    int x = x0 + i, y = y0 + j;
	    x = x < 0 ? 0 : x >= (int) w ? (int) w - 1 : x;
	    y = y < 0 ? 0 : y >= (int) h ? (int) h - 1 : y;
	    uint8_t *m = r->mem (base + qpusim_uif_offset (cpp, padded, (uint32_t) x, (uint32_t) y, (int) xor), cpp);
	    if (!m)
	      {
		fail (r, "texel outside the buffers", pc);
		return -1;
	      }
	    float k[4], wt = (i ? fx : 1 - fx) * (j ? fy : 1 - fy);
	    texel (m, type, k);
	    for (int q = 0; q < 4; q++)
	      c[q] += k[q] * wt;
	  }
    }
  float o[4];
  for (int q = 0; q < 4; q++)
    o[q] = swz[q] == 0 ? 0 : swz[q] == 1 ? 1 : swz[q] <= 5 ? c[swz[q] - 2] : -1;
  if (p1 & 1)
    {
      fail (r, "32-bit lookup results", pc);
      return -1;
    }
  /* 16-bit floats, two a word: R | G << 16, B | A << 16 */
  uint32_t words[2] = {
    qpusim_f32_to_f16 (o[0]) | (uint32_t) qpusim_f32_to_f16 (o[1]) << 16,
    qpusim_f32_to_f16 (o[2]) | (uint32_t) qpusim_f32_to_f16 (o[3]) << 16,
  };
  uint32_t n = 0;
  for (int q = 0; q < 2; q++)
    if (p0 & (1u << q))
      th->ret[lane][th->nret + n++] = words[q];
  if (p0 & 0xC)
    {
      fail (r, "more than two words back from a 16-bit lookup", pc);
      return -1;
    }
  return (int) n;
}

static int
float_op_unpack (enum v3d_qpu_input_unpack u)
{
  return u == V3D_QPU_UNPACK_NONE || u == V3D_QPU_UNPACK_L || u == V3D_QPU_UNPACK_H;
}

static float
fin (uint32_t v, enum v3d_qpu_input_unpack u)
{
  if (u == V3D_QPU_UNPACK_L)
    return qpusim_f16_to_f32 ((uint16_t) v);
  if (u == V3D_QPU_UNPACK_H)
    return qpusim_f16_to_f32 ((uint16_t) (v >> 16));
  return as_f (v);
}

static void
operand (struct thread *t, const struct v3d_qpu_instr *in, enum v3d_qpu_mux mux,
	 uint32_t simm, uint32_t out[L])
{
  for (int l = 0; l < L; l++)
    out[l] = mux <= V3D_QPU_MUX_R5 ? t->acc[mux][l]
	     : mux == V3D_QPU_MUX_A ? t->rf[in->raddr_a][l]
	     : in->sig.small_imm_b ? simm : t->rf[in->raddr_b][l];
}

static int
run_thread (struct run *r, const uint32_t cfg[7], uint32_t wx, uint32_t wy)
{
  static struct thread th;
  struct thread *t = &th;
  memset (t, 0, sizeof *t);
  for (int l = 0; l < L; l++)
    t->rf[0][l] = wx | wy << 16;		/* payload: workgroup x | y << 16 */
  t->unif = cfg[6];
  uint32_t code = cfg[5] & ~7u;
  int switch_at = -1, switch_ends = 0, last_found = 0, thrsw_pc = -10, prev_thrsw = -10;
  int single = (cfg[5] & 2) != 0;
  r->st->threads++;
  for (uint32_t pc = 0; pc < 2048; pc++)
    {
      uint8_t *p = r->mem (code + pc * 8, 8);
      uint64_t word;
      struct v3d_qpu_instr in;
      if (!p)
	{
	  fail (r, "program runs outside the buffers", pc);
	  return -1;
	}
      memcpy (&word, p, 8);
      if (!v3d_qpu_instr_unpack (&dev, word, &in) || in.type != V3D_QPU_INSTR_TYPE_ALU)
	{
	  fail (r, "not an ALU instruction", pc);
	  return -1;
	}
      r->st->instructions++;
      const struct v3d_qpu_sig *sg = &in.sig;
      if (sg->ldunifa || sg->ldunifarf || sg->ldvary || sg->ldvpm || sg->ldtlb || sg->ldtlbu
	  || sg->ucb || sg->rotate || sg->small_imm_a || sg->small_imm_c || sg->small_imm_d
	  || in.flags.ac || in.flags.mc || in.flags.apf || in.flags.mpf || in.flags.auf || in.flags.muf
	  || in.alu.add.output_pack || in.alu.mul.output_pack)
	{
	  fail (r, "a signal, condition, flag or pack it doesn't take", pc);
	  return -1;
	}
      if (r->threads == 4)
	{
	  /* the register file entries it reads (through a mux in use) and
	     writes: all below 32 */
	  int nsa = in.alu.add.op != V3D_QPU_A_NOP ? v3d_qpu_add_op_num_src (in.alu.add.op) : 0;
	  int nsm = in.alu.mul.op != V3D_QPU_M_NOP ? v3d_qpu_mul_op_num_src (in.alu.mul.op) : 0;
	  enum v3d_qpu_mux used[4];
	  int nu = 0;
	  if (nsa > 0) used[nu++] = in.alu.add.a.mux;
	  if (nsa > 1) used[nu++] = in.alu.add.b.mux;
	  if (nsm > 0) used[nu++] = in.alu.mul.a.mux;
	  if (nsm > 1) used[nu++] = in.alu.mul.b.mux;
	  int bad_rf = 0;
	  for (int q = 0; q < nu; q++)
	    bad_rf |= (used[q] == V3D_QPU_MUX_A && in.raddr_a >= 32)
	      || (used[q] == V3D_QPU_MUX_B && !sg->small_imm_b && in.raddr_b >= 32);
	  bad_rf |= in.alu.add.op != V3D_QPU_A_NOP && !in.alu.add.magic_write && in.alu.add.waddr >= 32;
	  bad_rf |= in.alu.mul.op != V3D_QPU_M_NOP && !in.alu.mul.magic_write && in.alu.mul.waddr >= 32;
	  bad_rf |= (sg->ldunifrf || sg->ldtmu) && !in.sig_magic && in.sig_addr >= 32;
	  if (bad_rf)
	    {
	      fail (r, "rf32 or above with four threads a QPU", pc);
	      return -1;
	    }
	}
      uint32_t simm = 0;
      if (sg->small_imm_b && !v3d_qpu_small_imm_unpack (&dev, in.raddr_b, &simm))
	{
	  fail (r, "small immediate", pc);
	  return -1;
	}
      int unifs = sg->ldunif + sg->ldunifrf + sg->wrtmuc
	+ (in.alu.mul.op == V3D_QPU_M_MOV && in.alu.mul.magic_write && in.alu.mul.waddr == V3D_QPU_WADDR_TMUAU)
	+ (in.alu.add.op != V3D_QPU_A_NOP && in.alu.add.magic_write && in.alu.add.waddr == V3D_QPU_WADDR_TMUAU);
      if (unifs > 1)
	{
	  fail (r, "two uniform reads in one instruction", pc);
	  return -1;
	}

      /* the ALUs, from the registers as they were */
      uint32_t ares[L], mres[L], a[L], b[L];
      int awrite = 0, mwrite = 0;
      enum v3d_qpu_add_op aop = in.alu.add.op;
      if (aop != V3D_QPU_A_NOP)
	{
	  int nsrc = v3d_qpu_add_op_num_src (aop);
	  if (nsrc > 0)
	    operand (t, &in, in.alu.add.a.mux, simm, a);
	  if (nsrc > 1)
	    operand (t, &in, in.alu.add.b.mux, simm, b);
	  int isf = aop == V3D_QPU_A_FADD;
	  if ((isf && (!float_op_unpack (in.alu.add.a.unpack) || !float_op_unpack (in.alu.add.b.unpack)))
	      || (!isf && (in.alu.add.a.unpack || in.alu.add.b.unpack)))
	    {
	      fail (r, "an unpack it doesn't take", pc);
	      return -1;
	    }
	  awrite = 1;
	  for (int l = 0; l < L; l++)
	    switch (aop)
	      {
	      case V3D_QPU_A_ADD: ares[l] = a[l] + b[l]; break;
	      case V3D_QPU_A_SUB: ares[l] = a[l] - b[l]; break;
	      case V3D_QPU_A_SHL: ares[l] = a[l] << (b[l] & 31); break;
	      case V3D_QPU_A_SHR: ares[l] = a[l] >> (b[l] & 31); break;
	      case V3D_QPU_A_AND: ares[l] = a[l] & b[l]; break;
	      case V3D_QPU_A_OR: ares[l] = a[l] | b[l]; break;
	      case V3D_QPU_A_MIN: ares[l] = (int32_t) a[l] < (int32_t) b[l] ? a[l] : b[l]; break;
	      case V3D_QPU_A_UMIN: ares[l] = a[l] < b[l] ? a[l] : b[l]; break;
	      case V3D_QPU_A_EIDX: ares[l] = (uint32_t) l; break;
	      case V3D_QPU_A_ITOF: ares[l] = as_u ((float) (int32_t) a[l]); break;
	      case V3D_QPU_A_FTOIN: ares[l] = (uint32_t) (int32_t) nearbyintf (as_f (a[l])); break;
	      case V3D_QPU_A_FTOIZ: ares[l] = (uint32_t) (int32_t) truncf (as_f (a[l])); break;
	      case V3D_QPU_A_FADD:
		ares[l] = as_u (fin (a[l], in.alu.add.a.unpack) + fin (b[l], in.alu.add.b.unpack));
		break;
	      case V3D_QPU_A_TMUWT: awrite = 0; break;
	      default:
		fail (r, "an add op it doesn't take", pc);
		return -1;
	      }
	}
      enum v3d_qpu_mul_op mop = in.alu.mul.op;
      if (mop != V3D_QPU_M_NOP)
	{
	  int nsrc = v3d_qpu_mul_op_num_src (mop);
	  if (nsrc > 0)
	    operand (t, &in, in.alu.mul.a.mux, simm, a);
	  if (nsrc > 1)
	    operand (t, &in, in.alu.mul.b.mux, simm, b);
	  int isf = mop == V3D_QPU_M_FMUL || mop == V3D_QPU_M_FMOV;
	  if ((isf && (!float_op_unpack (in.alu.mul.a.unpack) || !float_op_unpack (in.alu.mul.b.unpack)))
	      || (!isf && (in.alu.mul.a.unpack || in.alu.mul.b.unpack)))
	    {
	      fail (r, "an unpack it doesn't take", pc);
	      return -1;
	    }
	  mwrite = 1;
	  for (int l = 0; l < L; l++)
	    switch (mop)
	      {
	      case V3D_QPU_M_MOV: mres[l] = a[l]; break;
	      case V3D_QPU_M_FMOV: mres[l] = as_u (fin (a[l], in.alu.mul.a.unpack)); break;
	      case V3D_QPU_M_FMUL:
		mres[l] = as_u (fin (a[l], in.alu.mul.a.unpack) * fin (b[l], in.alu.mul.b.unpack));
		break;
	      case V3D_QPU_M_UMUL24: mres[l] = (a[l] & 0xFFFFFF) * (b[l] & 0xFFFFFF); break;
	      default:
		fail (r, "a mul op it doesn't take", pc);
		return -1;
	      }
	}
      if (awrite && mwrite && in.alu.add.magic_write == in.alu.mul.magic_write
	  && in.alu.add.waddr == in.alu.mul.waddr && in.alu.add.waddr != V3D_QPU_WADDR_NOP)
	{
	  fail (r, "both ALUs write one register", pc);
	  return -1;
	}

      /* the writes */
      for (int k = 0; k < 2; k++)
	{
	  int w = k ? mwrite : awrite;
	  if (!w)
	    continue;
	  uint32_t *res = k ? mres : ares, waddr = k ? in.alu.mul.waddr : in.alu.add.waddr;
	  int magic = k ? in.alu.mul.magic_write : in.alu.add.magic_write;
	  if (!magic)
	    {
	      memcpy (t->rf[waddr], res, sizeof t->rf[0]);
	      continue;
	    }
	  switch (waddr)
	    {
	    case V3D_QPU_WADDR_NOP:
	      break;
	    case V3D_QPU_WADDR_R0: case V3D_QPU_WADDR_R1: case V3D_QPU_WADDR_R2:
	    case V3D_QPU_WADDR_R3: case V3D_QPU_WADDR_R4: case V3D_QPU_WADDR_R5:
	      memcpy (t->acc[waddr - V3D_QPU_WADDR_R0], res, sizeof t->acc[0]);
	      break;
	    case V3D_QPU_WADDR_TMUT:
	      for (int l = 0; l < L; l++)
		t->t[l] = as_f (res[l]);
	      break;
	    case V3D_QPU_WADDR_TMUB:
	      break;				/* (the level: 0, the only one there is) */
	    case V3D_QPU_WADDR_TMUS:
	    case V3D_QPU_WADDR_TMUSLOD:
	      {
		if (t->ncfg < 2)
		  {
		    fail (r, "a lookup without both configuration words", pc);
		    return -1;
		  }
		/* one thread: its TMU input FIFO takes 16 (two a lookup,
		   as Mesa counts them) and its results 16 words */
		if ((t->nret - t->rret) + 2 > (r->threads == 4 ? 4u : 16u) || t->inflight >= 8)
		  {
		    fail (r, "too many lookups in flight", pc);
		    return -1;
		  }
		t->inflight++;
		int n = 0;
		for (int l = 0; l < L; l++)
		  if ((n = lookup (r, t, l, as_f (res[l]), t->t[l], pc)) < 0)
		    return -1;
		t->nret += (uint32_t) n;
		t->ncfg = 0;
		r->st->lookups++;
		break;
	      }
	    case V3D_QPU_WADDR_TMUD:
	      if (t->ndata >= 4)
		{
		  fail (r, "too many TMU data words", pc);
		  return -1;
		}
	      for (int l = 0; l < L; l++)
		t->data[l][t->ndata] = res[l];
	      t->ndata++;
	      break;
	    case V3D_QPU_WADDR_TMUA:
	    case V3D_QPU_WADDR_TMUAU:
	      {
		uint32_t c = waddr == V3D_QPU_WADDR_TMUAU ? uniform (r, t, pc) : ~0u;
		uint32_t type = c & 7, op = (c >> 3) & 15;
		/* 16 or 32 bits, or 2-4 words (vec2-vec4) */
		uint32_t words = type >= 2 && type <= 4 ? type : 1;
		if (r->bad || t->ndata != words || op != 15 || !(c & 0x80) || (c >> 8) != 0xFFFFFF
		    || (type != 7 && type != 6 && (type < 2 || type > 4)))
		  {
		    fail (r, "a TMU write it doesn't take", pc);
		    return -1;
		  }
		uint32_t n = type == 6 ? 2 : 4 * words;
		for (int l = 0; l < L; l++)
		  {
		    /* aligned to its words (2 bytes for 16 bits, else 4) */
		    uint8_t *m = (res[l] & (type == 6 ? 1u : 3u)) ? 0 : r->mem (res[l], n);
		    if (!m)
		      {
			char w[96];
			snprintf (w, sizeof w, "a TMU write outside the buffers (or unaligned): lane %d at &%08X", l, res[l]);
			fail (r, w, pc);
			return -1;
		      }
		    if (type == 6)
		      memcpy (m, &t->data[l][0], 2);
		    else
		      for (uint32_t w2 = 0; w2 < words; w2++)
			memcpy (m + 4 * w2, &t->data[l][w2], 4);
		  }
		t->ndata = 0;
		r->st->writes++;
		break;
	      }
	    default:
	      fail (r, "a magic register it doesn't take", pc);
	      return -1;
	    }
	}

      /* the signals */
      if (sg->ldunif || sg->ldunifrf)
	{
	  uint32_t v = uniform (r, t, pc);
	  if (r->bad)
	    return -1;
	  if (sg->ldunif)
	    for (int l = 0; l < L; l++)
	      t->acc[5][l] = v;
	  else if (in.sig_magic || in.sig_addr >= 64)
	    {
	      fail (r, "ldunifrf to a magic register", pc);
	      return -1;
	    }
	  else
	    for (int l = 0; l < L; l++)
	      t->rf[in.sig_addr][l] = v;
	}
      if (sg->wrtmuc)
	{
	  if (t->ncfg >= 4)
	    {
	      fail (r, "too many configuration words", pc);
	      return -1;
	    }
	  t->cfg[t->ncfg++] = uniform (r, t, pc);
	  if (r->bad)
	    return -1;
	}
      if (sg->ldtmu)
	{
	  if (t->rret >= t->nret || in.sig_magic)
	    {
	      fail (r, "ldtmu with nothing back (or to a magic register)", pc);
	      return -1;
	    }
	  for (int l = 0; l < L; l++)
	    t->rf[in.sig_addr][l] = t->ret[l][t->rret];
	  t->rret++;
	  if (!(t->rret & 1) && t->inflight)
	    t->inflight--;			/* (two words a lookup) */
	}
      if (sg->thrsw)
	{
	  if (prev_thrsw == (int) pc - 1 && !single)
	    {
	      if (last_found)
		{
		  fail (r, "two last-thrsw signals", pc);
		  return -1;
		}
	      last_found = 1;			/* the marker: the switch before it was the last */
	    }
	  else
	    {
	      if ((int) pc - thrsw_pc < 3)
		{
		  fail (r, "thrsw too near the last", pc);
		  return -1;
		}
	      thrsw_pc = (int) pc;
	      switch_at = (int) pc + 2;
	      switch_ends = single || last_found;
	    }
	  prev_thrsw = (int) pc;
	}
      if ((int) pc == switch_at)
	{
	  switch_at = -1;
	  if (switch_ends)
	    {
	      if (t->rret != t->nret || t->ndata)
		{
		  fail (r, "ends with lookup results unread or data unwritten", pc);
		  return -1;
		}
	      if (!single && !last_found)
		{
		  fail (r, "thread switches without a last-thrsw", pc);
		  return -1;
		}
	      return 0;
	    }
	  /* another thread runs: the accumulators aren't this one's after */
	  for (int a2 = 0; a2 < 6; a2++)
	    for (int l = 0; l < L; l++)
	      t->acc[a2][l] = 0xBADBAD00u + (uint32_t) (a2 * 16 + l);
	}
    }
  fail (r, "no end within 2048 instructions", 2048);
  return -1;
}

int
qpusim_csd (const uint32_t cfg[7], qpusim_mem mem, struct qpusim_stats *st,
	    char *why, unsigned why_len)
{
  struct run r = { (cfg[5] & 1) ? 4 : 1, mem, st, why, why_len, 0 };
  uint32_t nx = cfg[0] >> 16, ny = cfg[1] >> 16, nz = cfg[2] >> 16;
  /* what V3DRender asks for: 16 a workgroup, one a supergroup, one batch
     each; single segment, no threading */
  /* 16 a workgroup (a batch each), 1-15 workgroups a supergroup */
  uint32_t wgs = (cfg[3] >> 8) & 0xF;
  if ((cfg[3] & 0xFF) != 16 || !wgs || ((cfg[3] >> 12) & 0xFF) != wgs - 1 || (cfg[3] >> 20)
      || nz != 1 || !nx || !ny || cfg[4] != nx * ny - 1 || ((cfg[5] & 7) != 6 && (cfg[5] & 7) != 5)
      || (cfg[0] & 0xFFFF) || (cfg[1] & 0xFFFF) || (cfg[2] & 0xFFFF))
    {
      fail (&r, "a dispatch it doesn't take", 0);
      return -1;
    }
  for (uint32_t y = 0; y < ny; y++)
    for (uint32_t x = 0; x < nx; x++)
      if (run_thread (&r, cfg, x, y))
	return -1;
  return 0;
}

/* (0.40) one lookup outside a program, for the host test's draw: the
   configurations p0 and p1 as a program writes them */
int
qpusim_lookup (uint32_t p0, uint32_t p1, float s, float t, qpusim_mem mem,
	       uint32_t words[2], char *why, unsigned why_len)
{
  struct run r;
  memset (&r, 0, sizeof r);
  r.mem = mem;
  r.why = why;
  r.why_len = why_len;
  static struct thread th;
  memset (&th, 0, sizeof th);
  th.cfg[0] = p0;
  th.cfg[1] = p1;
  int n = lookup (&r, &th, 0, s, t, 0);
  if (n != 2 || r.bad)
    return -1;
  words[0] = th.ret[0][0];
  words[1] = th.ret[0][1];
  return 0;
}
