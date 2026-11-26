/* v3d_scale.h: what the scaling program (v3d_scale_prog.h, made by
   tools/qpu/mkscale) is given (0.38): the texture's records, the screen's
   packing and the uniform stream. Shared by v3d_present.c, the host
   tests and V3DJob's timings, so all three build them alike. No floating
   point (the module is built -mgeneral-regs-only): floats are made as
   bits.

   Copyright (C) 2026 Andrew Youll. GNU GPL version 2 or later. */
#ifndef V3D_SCALE_H
#define V3D_SCALE_H
#include <stdint.h>

/* 1/n as a 32-bit float's bits, rounded to nearest */
static inline uint32_t
v3d_recip_f32 (uint32_t n)
{
  if (!n)
    return 0x7F800000u;			/* (not asked for) */
  uint32_t e = 31;
  while (!(n >> e))
    e--;				/* 2^e <= n < 2^(e+1) */
  /* 1/n = 2^-(e+1) * m, m = 2^(e+1)/n in (1, 2]: 25 bits of m by long
     division (24 for the float, one to round with) */
  uint32_t q = 0;
  uint64_t r = 1ull << (e + 1);
  for (int i = 0; i < 25; i++)
    {
      q <<= 1;
      if (r >= n)
	r -= n, q |= 1;
      r <<= 1;
    }
  int exp = -(int) (e + 1);
  if (q >> 25)
    exp += 1, r = r | (q & 1), q >>= 1;	/* m == 2: n a power of two */
  uint32_t round = q & 1, mant = q >> 1;
  if (round && (r || (mant & 1)))
    mant++;
  if (mant >> 24)
    mant >>= 1, exp++;
  return (uint32_t) (exp + 127) << 23 | (mant & 0x7FFFFF);
}

static inline void
v3d_put_bits (uint8_t *b, uint32_t start, uint32_t size, uint64_t v)
{
  for (uint32_t i = 0; i < size; i++)
    if ((v >> i) & 1)
      b[(start + i) / 8] |= (uint8_t) (1u << ((start + i) % 8));
}

/* The texture's records: the source as a 2D texture (UIF, level 0 only:
   type 4 RGBA8 or 6 RGB565; bgr: R and B swapped) and its sampler
   (clamped to the edge; nearest or bilinear); 24 bytes each, as Mesa's
   v3d_packet.xml (V3D 4.1+) lays them out */
static inline void
v3d_scale_records (uint8_t *tsr, uint8_t *sampler, uint32_t base, uint32_t width,
		   uint32_t height, uint32_t padded_height, uint32_t type,
		   int xor, int bgr, int linear)
{
  for (int i = 0; i < 24; i++)
    tsr[i] = sampler[i] = 0;
  v3d_put_bits (tsr, 0, 32, base);	/* (64-byte aligned: the flags below it 0) */
  v3d_put_bits (tsr, 58, 14, width);
  v3d_put_bits (tsr, 72, 14, height);
  v3d_put_bits (tsr, 86, 14, 1);	/* depth */
  v3d_put_bits (tsr, 100, 7, type);
  v3d_put_bits (tsr, 107, 1, 1);	/* extended (strictly UIF) */
  v3d_put_bits (tsr, 108, 3, bgr ? 4 : 2);	/* swizzle R: blue or red */
  v3d_put_bits (tsr, 111, 3, 3);	/* G */
  v3d_put_bits (tsr, 114, 3, bgr ? 2 : 4);	/* B */
  v3d_put_bits (tsr, 117, 3, 1);	/* A: one */
  uint32_t ub_pad = (padded_height >> 3) - ((height + 7) >> 3);
  v3d_put_bits (tsr, 128, 4, ub_pad);
  v3d_put_bits (tsr, 132, 1, xor ? 1 : 0);
  v3d_put_bits (tsr, 134, 1, 1);	/* level 0 is strictly UIF */
  if (!linear)
    v3d_put_bits (sampler, 0, 3, 7);	/* mag, min and mip nearest */
  else
    v3d_put_bits (sampler, 2, 1, 1);	/* mip nearest (one level) */
  v3d_put_bits (sampler, 20, 12, 1);	/* max LOD 1/256 (Mesa's, no mipmaps) */
  v3d_put_bits (sampler, 48, 3, 1);	/* wrap S, T, R: clamp to the edge */
  v3d_put_bits (sampler, 51, 3, 1);
  v3d_put_bits (sampler, 54, 3, 1);
}

/* The screen's packing: per channel, the scale (a float's bits) and
   shift; the constant ORed in (alpha); 16 or 32-bit writes.
   kind: 0 RGBA8, 1 5:6:5 (R at the top), 2 1:5:5:5 (R at the bottom);
   swap: R and B the other way round */
struct v3d_scale_pack { uint32_t scale[3], shift[3], or, log2bpp, tmu_cfg; };

static inline void
v3d_scale_pack (int kind, int swap, struct v3d_scale_pack *k)
{
  const uint32_t F255 = 0x437F0000u, F31 = 0x41F80000u, F63 = 0x427C0000u;
  int sw = swap != 0;
  if (kind == 0)
    {
      k->scale[0] = k->scale[1] = k->scale[2] = F255;
      k->shift[0] = sw ? 16 : 0, k->shift[1] = 8, k->shift[2] = sw ? 0 : 16;
      k->or = 0xFF000000u, k->log2bpp = 2, k->tmu_cfg = 0xFFFFFFFFu;	/* 32 bits */
    }
  else if (kind == 1)
    {
      k->scale[0] = k->scale[2] = F31, k->scale[1] = F63;
      k->shift[0] = sw ? 0 : 11, k->shift[1] = 5, k->shift[2] = sw ? 11 : 0;
      k->or = 0, k->log2bpp = 1, k->tmu_cfg = 0xFFFFFFFEu;		/* 16 bits */
    }
  else
    {
      k->scale[0] = k->scale[1] = k->scale[2] = F31;
      k->shift[0] = sw ? 10 : 0, k->shift[1] = 5, k->shift[2] = sw ? 0 : 10;
      k->or = 0x8000u, k->log2bpp = 1, k->tmu_cfg = 0xFFFFFFFEu;
    }
}

/* The uniform stream for one rectangle (w x h of the scaled frame from
   (sx, sy), its first pixel at screen address dst): the 16 constants;
   then for each of `groups` groups, its `nlook` lookups' configurations
   (the texture's record with two words back, the sampler's) and its
   `nwrite` writes' configuration (wcfg). Its length in words. */
#define V3D_SCALE_UNIFORMS(rows) (16 + 3 * (rows))

static inline uint32_t
v3d_scale_uniforms_g (uint32_t *u, int groups, int nlook, int nwrite, uint32_t wcfg,
		      uint32_t w, uint32_t h, uint32_t sx, uint32_t sy, uint32_t sw, uint32_t sh,
		      uint32_t dst, uint32_t stride, const struct v3d_scale_pack *k,
		      uint32_t tsr, uint32_t sampler)
{
  uint32_t n = 0;
  u[n++] = w - 1, u[n++] = h - 1, u[n++] = sx, u[n++] = sy;
  u[n++] = v3d_recip_f32 (sw), u[n++] = v3d_recip_f32 (sh);
  u[n++] = dst, u[n++] = stride, u[n++] = k->log2bpp;
  for (int c = 0; c < 3; c++)
    u[n++] = k->scale[c];
  for (int c = 0; c < 3; c++)
    u[n++] = k->shift[c];
  u[n++] = k->or;
  for (int g = 0; g < groups; g++)
    {
      for (int r = 0; r < nlook; r++)
	u[n++] = tsr | 3, u[n++] = sampler;
      for (int r = 0; r < nwrite; r++)
	u[n++] = wcfg;
    }
  return n;
}

/* PRESENT's: `rows` rows a thread looked up `group` at a time (4 with
   one thread a QPU, 2 with four), one write a row */
static inline uint32_t
v3d_scale_uniforms (uint32_t *u, int rows, int group, uint32_t w, uint32_t h, uint32_t sx, uint32_t sy,
		    uint32_t sw, uint32_t sh, uint32_t dst, uint32_t stride,
		    const struct v3d_scale_pack *k, uint32_t tsr, uint32_t sampler)
{
  return v3d_scale_uniforms_g (u, rows / group, group, group, k->tmu_cfg, w, h, sx, sy, sw, sh,
			       dst, stride, k, tsr, sampler);
}

#ifndef V3D_SCALE_WGS
#define V3D_SCALE_WGS 15u		/* workgroups a supergroup (1-15; 15: 3.5 ms on the Pi) */
#endif

/* the dispatch: 16 pixels across and `rows` down a workgroup; threads:
   1 (single segment) or 4 to a QPU */
static inline void
v3d_scale_cfg_w (uint32_t cfg[7], int across, int rows, int threads, uint32_t w, uint32_t h,
		 uint32_t code, uint32_t unif);

static inline void
v3d_scale_cfg (uint32_t cfg[7], int rows, int threads, uint32_t w, uint32_t h, uint32_t code,
	       uint32_t unif)
{
  v3d_scale_cfg_w (cfg, 16, rows, threads, w, h, code, unif);
}

/* (V3DJob's timings) `across` pixels a workgroup: 16, or 64 with four a
   lane */
static inline void
v3d_scale_cfg_w (uint32_t cfg[7], int across, int rows, int threads, uint32_t w, uint32_t h,
		 uint32_t code, uint32_t unif)
{
  uint32_t l2 = 0;
  while ((1 << l2) < rows)
    l2++;				/* (rows: a power of two; no division in the module) */
  uint32_t gx = across == 64 ? (w + 63) >> 6 : across == 4 ? (w + 3) >> 2 : (w + 15) >> 4;
  uint32_t gy = (h + (uint32_t) rows - 1) >> l2;
  cfg[0] = gx << 16, cfg[1] = gy << 16, cfg[2] = 1u << 16;
  /* (0.38) V3D_SCALE_WGS workgroups (a batch each) a supergroup: with
     one, the Pi's GPU ran the threads nearly one at a time (22 ms for
     1600x1000; 12 a supergroup: 4 ms; 15: 3.5 ms). Mesa 20.3.5 notes the same
     ("should increase that when possible"). */
  cfg[3] = (V3D_SCALE_WGS << 8) | ((V3D_SCALE_WGS - 1) << 12) | 16;
  cfg[4] = gx * gy - 1;			/* batches - 1 */
  cfg[5] = code | 4 | (threads == 4 ? 1 : 2);	/* propagate NaNs; 4 threads or single segment */
  cfg[6] = unif;
}
#endif
