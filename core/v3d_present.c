/* v3d_present.c: DRM_IOCTL_RISCOS_PRESENT (0.31)

   EGL's swap for a window on the RISC OS desktop: the program's finished
   frame (a BO) copied to the screen by the GPU, rectangle by rectangle
   (the Wimp's redraw rectangles), as render jobs on the program's own
   queue, so they run after its frame and before its next. No shaders,
   no binning: as the desktop's copies (v3d_2d.c), each 64x64 tile is
   loaded from the source (Load Tile Buffer General) and stored to the
   screen (Store Tile Buffer General); the formats are changed on the
   way (the load's and the store's own formats and R/B swaps).

   A raster source is loaded from any pixel. A UIF source (Mesa's tiled
   layout) can only be loaded a whole tile at a time, addressed from its
   start. (0.37) So a rectangle of it is drawn from the image's own tile
   grid, straight to the screen: the store's address is moved so that
   source tile (x, y) lands where the rectangle puts it, and the frame
   ends at the rectangle's right and bottom edges, where the store stops.
   Only the rectangle's tiles that start inside it can go that way: a
   tile reaching left of or above the rectangle would be written there
   too. Those edges (under 64 pixels deep) are untiled into a raster
   staging buffer first and copied from there. A window drawn from
   (0, 0) of its frame, the usual case, has no such edge: one pass.
   (0.31-0.36 untiled the whole frame first, then copied: twice the
   memory traffic.)

   Independent of the desktop's 2D (*V3DRender 2D): its own file for its
   lists, its own mapping of the screen and its staging buffer, closed
   with the last program.

   (0.38) Scaled (DRM_RISCOS_PRESENT_SCALE): a compute job instead, one
   a rectangle. A QPU program (v3d_scale_prog.h, made by tools/qpu/mkscale
   with Mesa's packer) runs a 16-lane thread for each 16 pixels across
   and V3D_SCALE_ROWS rows down (four rows' lookups at a time): the texture unit samples the source at each pixel's
   centre in the scaled frame (nearest or bilinear, by the sampler
   record; the four rows' lookups in flight together), the program packs
   the colour for the screen, and the TMU writes it there. A cache-clean job after the last rectangle makes
   the writes reach memory; it carries out_sync.

   Copyright (C) 2026 Andrew Youll. GNU GPL version 2 or later. */

#include "v3d.h"
#include "v3d_scale.h"
#include "v3d_scale_prog.h"
#include "v3d_draw_prog.h"

#define CL_BYTES (256u * 1024u)
#define SLOT_BYTES ((CL_BYTES - 64u) / V3D_PRESENT_SLOTS & ~63u)
#define TILE 64u
#define TILE_BYTES 32u			/* a tile's packets (v3d_2d.c's COPY_TILE) */
#define HEAD_BYTES 64u			/* the frame's header (52) and the end */

/* the Load/Store General word's fields (Mesa's v3d_packet.xml) */
#define G_SWAP (1ull << 20)
#define G_ALPHA_1 (1ull << 18)		/* (load) alpha forced to 1 */
#define G_FORMAT(f) ((uint64_t) ((f) & 0x3F) << 12)
#define G_MEMORY(m) ((uint64_t) ((m) & 7) << 4)
#define G_STRIDE(s) ((uint64_t) ((s) & 0xFFFFF) << 28)	/* or height in UIF blocks */
#define MEM_RASTER 0
#define MEM_UIF 4
#define MEM_UIF_XOR 5
#define FMT_RGBA8 27
#define FMT_BGR565 7
#define FMT_RGBA5551 45

/* a / b without libgcc's divide (whose division by zero wants raise()) */
static uint32_t
udiv (uint32_t a, uint32_t b)
{
  uint32_t q = 0;
  while (a >= b)
    {
      uint32_t d = b, bit = 1;
      while (!(d & 0x80000000u) && (d << 1) <= a)
	d <<= 1, bit <<= 1;
      a -= d;
      q |= bit;
    }
  return q;
}

static int
ioctl_ (struct v3d_dev *v3d, int f, uint32_t request, void *arg)
{
  return v3d_ioctl (v3d, f, request, arg);
}

static void
copy_prog (uint8_t *to, const uint64_t *prog, uint32_t bytes)
{
  const uint8_t *from = (const uint8_t *) prog;
  for (uint32_t i = 0; i < bytes; i++)
    to[i] = from[i];
}

static int
start (struct v3d_dev *v3d)
{
  struct v3d_present *p = &v3d->present;
  if (p->file >= 0)
    return 0;
  int f = v3d_open (v3d, 0);		/* owner 0: no task closes it */
  if (f < 0)
    return f;
  struct drm_v3d_create_bo c = { .size = CL_BYTES };
  int ret = ioctl_ (v3d, f, DRM_IOCTL_V3D_CREATE_BO, &c);
  if (ret)
    {
      v3d_close (v3d, f);
      return ret;
    }
  p->file = f;
  p->cl_handle = c.handle;
  p->cl_gpu = c.offset;
  p->cl_cpu = v3d_bo_cpu (v3d, v3d->files[f].handles[c.handle]);
  p->slot = 0;
  p->at = 0;
  for (int i = 0; i < V3D_PRESENT_SLOTS; i++)
    p->slot_fence[i].seq = 0;
  p->scr_handle = p->stage_handle = 0;
  p->scr_bytes = p->stage_bytes = 0;
  /* (0.38) the scaling program, in its own buffer */
  struct drm_v3d_create_bo k = { .size = 4096 };
  ret = ioctl_ (v3d, f, DRM_IOCTL_V3D_CREATE_BO, &k);
  if (ret)
    {
      p->file = -1;
      v3d_close (v3d, f);
      return ret;
    }
  uint8_t *code = v3d_bo_cpu (v3d, v3d->files[f].handles[k.handle]);
  const uint8_t *from = (const uint8_t *) v3d_scale_prog;
  for (uint32_t i = 0; i < sizeof v3d_scale_prog; i++)
    code[i] = from[i];
  plat_barrier ();
  p->code_handle = k.handle;
  p->code_gpu = k.offset;
  /* (0.40) the scaling draw's shaders: coordinate at 0, vertex at 256,
     fragment at 512 */
  struct drm_v3d_create_bo d = { .size = 4096 };
  ret = ioctl_ (v3d, f, DRM_IOCTL_V3D_CREATE_BO, &d);
  if (ret)
    {
      p->file = -1;
      v3d_close (v3d, f);
      return ret;
    }
  code = v3d_bo_cpu (v3d, v3d->files[f].handles[d.handle]);
  copy_prog (code, v3d_draw_cs, sizeof v3d_draw_cs);
  copy_prog (code + 256, v3d_draw_vs, sizeof v3d_draw_vs);
  copy_prog (code + 512, v3d_draw_fs, sizeof v3d_draw_fs);
  copy_prog (code + 768, v3d_draw_fs_const, sizeof v3d_draw_fs_const);
  copy_prog (code + 1024, v3d_draw_cs_mark, sizeof v3d_draw_cs_mark);
  copy_prog (code + 1280, v3d_draw_vs_mark, sizeof v3d_draw_vs_mark);
  copy_prog (code + 1536, v3d_draw_fs_mark, sizeof v3d_draw_fs_mark);
  copy_prog (code + 1792, v3d_draw_fs_vary, sizeof v3d_draw_fs_vary);
  plat_barrier ();
  p->draw_code_handle = d.handle;
  p->draw_code_gpu = d.offset;
  p->bin_handle = p->bin_bytes = 0;
  p->draw_last.seq = 0;
  return 0;
}

static void
forget (struct v3d_present *p)
{
  p->file = -1;
  p->cl_cpu = 0;
  p->code_handle = 0;
  p->draw_code_handle = p->bin_handle = p->bin_bytes = 0;	/* (0.40) */
  p->grid_key[0] = 0;
  p->draw_last.seq = 0;
  p->scr_handle = p->stage_handle = 0;
  p->scr_bytes = p->stage_bytes = 0;
}

/* the last program closed: the jobs still running hold what they use */
void
v3d_present_stop (struct v3d_dev *v3d)
{
  struct v3d_present *p = &v3d->present;
  int f = p->file;
  if (f < 0)
    return;
  forget (p);
  v3d_close (v3d, f);
}

/* every file was closed (*V3DReset all) */
void
v3d_present_files_closed (struct v3d_dev *v3d)
{
  forget (&v3d->present);
}

/* every job PRESENT has queued finished (up to a second) */
static int
drain (struct v3d_dev *v3d)
{
  struct v3d_present *p = &v3d->present;
  int64_t deadline = v3d_now_ns () + 1000000000ll;
  return v3d_wait_fences (v3d, p->slot_fence, V3D_PRESENT_SLOTS, 1, deadline, 0);
}

/* (0.66) The screen mode is about to change: presents already asked for
   are finished first, so none draws at the old screen's address with the
   old row length afterwards. If they take over a second (they wait for
   the programs' own drawing), those not started aren't run. */
void
v3d_present_screen_going (struct v3d_dev *v3d)
{
  struct v3d_present *p = &v3d->present;
  if (p->file < 0 || !p->scr_handle || !drain (v3d))
    return;
  v3d_end_bo_jobs (v3d, v3d_lookup_bo (v3d, p->file, p->scr_handle));
}

static void
close_handle (struct v3d_dev *v3d, uint32_t *handle)
{
  if (*handle)
    {
      struct drm_gem_close g = { .handle = *handle };
      ioctl_ (v3d, v3d->present.file, DRM_IOCTL_GEM_CLOSE, &g);
      *handle = 0;
    }
}

/* the framestore mapped for the GPU (from the 1 MB boundary below it, as
   2D's), kept until the screen moves */
static int
map_screen (struct v3d_dev *v3d, const struct v3d_screen *s)
{
  struct v3d_present *p = &v3d->present;
  if (p->scr_handle && s->fs_pa == p->scr_pa && s->fs_bytes <= p->scr_bytes)
    return 0;
  if (p->scr_handle)
    {
      drain (v3d);			/* nothing left writing to the old one */
      close_handle (v3d, &p->scr_handle);
      p->scr_bytes = 0;
    }
  uint64_t from = s->fs_pa & ~(uint64_t) 0xFFFFF;
  uint64_t to = (s->fs_pa + s->fs_bytes + 0xFFFF) & ~(uint64_t) 0xFFFF;
  if (to - from > 0x40000000u)
    return -V3D_EINVAL;
  uint32_t h = v3d_handle_slot (v3d, p->file);
  if (!h)
    return -V3D_ENOMEM;
  int bo, ret = v3d_bo_import_phys (v3d, from, (uint32_t) (to - from), &bo);
  if (ret)
    return ret;
  v3d->bos[bo].file = (int16_t) p->file;
  v3d->files[p->file].handles[h] = (uint16_t) bo;
  p->scr_handle = h;
  p->scr_gpu = v3d_bo_offset (v3d, bo) + (uint32_t) (s->fs_pa - from);
  p->scr_pa = s->fs_pa;
  p->scr_bytes = s->fs_bytes;
  return 0;
}

/* the staging buffer, at least `bytes` (grown in MB) */
static int
staging (struct v3d_dev *v3d, uint32_t bytes)
{
  struct v3d_present *p = &v3d->present;
  if (p->stage_handle && bytes <= p->stage_bytes)
    return 0;
  close_handle (v3d, &p->stage_handle);	/* (jobs using it keep it) */
  p->stage_bytes = 0;
  struct drm_v3d_create_bo c = { .size = (bytes + 0xFFFFF) & ~0xFFFFFu };
  int ret = ioctl_ (v3d, p->file, DRM_IOCTL_V3D_CREATE_BO, &c);
  if (ret)
    return ret;
  p->stage_handle = c.handle;
  p->stage_gpu = c.offset;
  p->stage_bytes = c.size;
  return 0;
}

/* Room for a list of up to `need` bytes: its offset in the list buffer.
   The next part of the buffer is taken when this one is full, once its
   last job has finished. */
static int
room (struct v3d_dev *v3d, uint32_t need, uint32_t *off)
{
  struct v3d_present *p = &v3d->present;
  if (need > SLOT_BYTES)
    return -V3D_E2BIG;
  if (p->at + need > SLOT_BYTES)
    {
      p->slot = (p->slot + 1) % V3D_PRESENT_SLOTS;
      p->at = 0;
      int64_t deadline = v3d_now_ns () + 2000000000ll;
      int ret = v3d_wait_fences (v3d, &p->slot_fence[p->slot], 1, 1, deadline, 0);
      if (ret)
	return ret;
      p->slot_fence[p->slot].seq = 0;
    }
  *off = p->slot * SLOT_BYTES + p->at;
  return 0;
}

struct clipped
{
  uint32_t dx, dy, sx, sy, w, h;
};

struct frame
{
  uint32_t src, dst;			/* GPU addresses of the frame's origin */
  uint64_t lg, sg;			/* the load's and the store's General words */
  uint32_t width, height;
  uint32_t col0, row0;			/* (0.37) the first tile drawn */
  uint16_t bos[4];
  uint32_t nbos;
};

/* a frame's jobs, as many as its tiles need, on file f */
static int
frame_jobs (struct v3d_dev *v3d, int f, const struct frame *fr,
	    uint32_t in_sync, uint32_t out_sync)
{
  struct v3d_present *p = &v3d->present;
  uint32_t tx = (fr->width + TILE - 1) / TILE, ty = (fr->height + TILE - 1) / TILE;
  if (fr->col0 >= tx || fr->row0 >= ty)
    return -V3D_EINVAL;
  uint32_t cols = tx - fr->col0;
  uint32_t per = udiv ((SLOT_BYTES - HEAD_BYTES) / TILE_BYTES, cols);	/* tile rows a job */
  if (!per)
    return -V3D_E2BIG;
  for (uint32_t row = fr->row0; row < ty; row += per)
    {
      uint32_t rows = ty - row < per ? ty - row : per;
      uint32_t off, need = HEAD_BYTES + cols * rows * TILE_BYTES;
      int ret = room (v3d, need, &off);
      if (ret)
	return ret;
      uint32_t len = v3d_present_rcl (p->cl_cpu + off, need, p->cl_gpu + CL_BYTES - 64,
				      fr->src, fr->lg, fr->dst, fr->sg,
				      fr->width, fr->height, fr->col0, row, rows);
      if (!len)
	return -V3D_EINVAL;
      plat_barrier ();			/* the list in memory */
      ret = v3d_submit_render (v3d, f, p->cl_gpu + off, p->cl_gpu + off + len,
			       fr->bos, fr->nbos, in_sync, out_sync, &p->slot_fence[p->slot]);
      if (ret)
	return ret;
      p->at += (len + 63) & ~63u;
      p->jobs++;
    }
  return 0;
}

/* (0.66) The source, if the CPU caches it, cleaned to memory once a
   present (0.31-0.65: all of it again for every rectangle's job): only
   the rows and columns the rectangles read when they're loaded straight
   from it, else all of it. Overlapping rectangles that add up to more
   than the whole have it cleaned whole. */
static int clip (const struct drm_riscos_present_rect *r, uint32_t sw, uint32_t sh,
		 const struct v3d_screen *s, struct clipped *c);
static void
clean_source (struct v3d_dev *v3d, int bo, const struct drm_riscos_present *a,
	      const struct v3d_screen *s, const struct drm_riscos_present_rect *r,
	      uint32_t sbpp, int whole)
{
  const struct v3d_bo *b = &v3d->bos[bo];
  if (!v3d_bo_cpu_cached (b))
    return;
  struct clipped c;
  uint64_t bytes = 0, all = (uint64_t) b->npages * V3D_PAGE;
  if (!whole && !b->no_cpu_writes)
    for (uint32_t i = 0; i < a->rect_count; i++)
      if (clip (&r[i], a->width, a->height, s, &c))
	bytes += (uint64_t) c.w * sbpp * c.h;
  if (whole || b->no_cpu_writes || bytes >= all)
    {
      v3d_bo_cpu_clean (v3d, bo);	/* (or counted as promised) */
      bytes = b->no_cpu_writes ? 0 : all;
    }
  else
    for (uint32_t i = 0; i < a->rect_count; i++)
      if (clip (&r[i], a->width, a->height, s, &c))
	v3d_bo_cpu_clean_rows (v3d, bo, c.sy * a->uif_height_or_stride + c.sx * sbpp,
			       c.w * sbpp, a->uif_height_or_stride, c.h);
  if (bytes)
    {
      v3d->stats.present_cleans++;
      v3d->stats.present_clean_kb += (uint32_t) ((bytes + 1023) >> 10);
    }
}

/* the source's format: bytes a pixel, the GPU's format, R/B swap */
static int
source_format (uint32_t fourcc, uint32_t *bpp, uint32_t *fmt, uint32_t *swap)
{
  switch (fourcc)
    {
    case DRM_FORMAT_ABGR8888:
    case DRM_FORMAT_XBGR8888:
      *bpp = 4, *fmt = FMT_RGBA8, *swap = 0;
      return 0;
    case DRM_FORMAT_ARGB8888:
    case DRM_FORMAT_XRGB8888:
      *bpp = 4, *fmt = FMT_RGBA8, *swap = 1;
      return 0;
    case DRM_FORMAT_RGB565:
      *bpp = 2, *fmt = FMT_BGR565, *swap = 0;	/* R in the top bits, as BGR565 */
      return 0;
    }
  return -V3D_EINVAL;
}

static int64_t
min64 (int64_t a, int64_t b)
{
  return a < b ? a : b;
}

/* a rectangle clipped to the source (sw x sh) and the screen: 0 if
   nothing is left */
static int
clip (const struct drm_riscos_present_rect *r, uint32_t sw, uint32_t sh,
      const struct v3d_screen *s, struct clipped *c)
{
  int64_t dx = r->dst_x, dy = r->dst_y, sx = r->src_x, sy = r->src_y;
  int64_t w = r->width, h = r->height;
  if (sx < 0) dx -= sx, w += sx, sx = 0;
  if (sy < 0) dy -= sy, h += sy, sy = 0;
  if (dx < 0) sx -= dx, w += dx, dx = 0;
  if (dy < 0) sy -= dy, h += dy, dy = 0;
  w = min64 (w, min64 ((int64_t) s->width - dx, (int64_t) sw - sx));
  h = min64 (h, min64 ((int64_t) s->height - dy, (int64_t) sh - sy));
  if (w <= 0 || h <= 0)
    return 0;
  c->dx = (uint32_t) dx, c->dy = (uint32_t) dy, c->sx = (uint32_t) sx, c->sy = (uint32_t) sy;
  c->w = (uint32_t) w, c->h = (uint32_t) h;
  return 1;
}

/* (0.37) A 32bpp UIF source, rectangle by rectangle. Its inner part
   (from the first whole tile across and down) is loaded from the image's
   own tiles and stored straight to the screen; the edge strips left of
   and above it are untiled into the staging buffer (only their tiles)
   and copied from there. */
static int
present_uif (struct v3d_dev *v3d, int f, const struct drm_riscos_present *a,
	     const struct v3d_screen *s, const struct drm_riscos_present_rect *r,
	     uint32_t src_gpu, int bo, int cl_bo, int scr_bo, uint32_t scr,
	     uint32_t dbpp, uint64_t sg, uint32_t swap)
{
  struct v3d_present *p = &v3d->present;
  uint64_t ulg = G_FORMAT (FMT_RGBA8) | G_ALPHA_1
    | G_MEMORY ((a->flags & DRM_RISCOS_PRESENT_SRC_UIF_XOR) ? MEM_UIF_XOR : MEM_UIF)
    | G_STRIDE (a->uif_height_or_stride >> 3);
  uint32_t sstride = a->width * 4u;
  uint64_t slg = G_FORMAT (FMT_RGBA8) | G_STRIDE (sstride) | (swap ? G_SWAP : 0);
  int stage_bo = 0, ret;
  struct clipped c;
  for (uint32_t i = 0; i < a->rect_count; i++)
    {
      if (!clip (&r[i], a->width, a->height, s, &c))
	continue;
      uint32_t ex = c.sx + c.w, ey = c.sy + c.h;
      uint32_t ax = (c.sx + TILE - 1) & ~(TILE - 1), ay = (c.sy + TILE - 1) & ~(TILE - 1);
      /* the inner part: tile (x, y) of the image to the screen at
         (dx - sx + x, dy - sy + y); the base may lie before the screen,
         but no pixel written does */
      if (ax < ex && ay < ey)
	{
	  struct frame fr = {
	    .src = src_gpu,
	    .dst = scr + c.dy * s->stride + c.dx * dbpp - c.sy * s->stride - c.sx * dbpp,
	    .lg = ulg | (swap ? G_SWAP : 0), .sg = sg, .width = ex, .height = ey,
	    .col0 = ax / TILE, .row0 = ay / TILE,
	    .bos = { (uint16_t) cl_bo, (uint16_t) scr_bo, (uint16_t) bo }, .nbos = 3,
	  };
	  ret = frame_jobs (v3d, f, &fr, a->in_sync, a->out_sync);
	  if (ret)
	    return ret;
	  p->direct++;
	}
      /* the edges: the strip above (rows sy to ay, the whole width), and
         the one to the left (columns sx to ax, below ay) */
      struct { uint32_t x0, y0, x1, y1; } e[2] = {
	{ c.sx, c.sy, ex, ay < ey ? ay : ey },
	{ c.sx, ay, ax < ex ? ax : ex, ey },
      };
      for (int k = 0; k < 2; k++)
	{
	  if (e[k].x0 >= e[k].x1 || e[k].y0 >= e[k].y1)
	    continue;
	  if (!stage_bo)
	    {
	      ret = staging (v3d, sstride * a->height);
	      if (ret)
		return ret;
	      stage_bo = v3d_lookup_bo (v3d, p->file, p->stage_handle);
	    }
	  /* its tiles untiled to the same place in the staging buffer */
	  uint32_t tw = ((e[k].x1 + TILE - 1) & ~(TILE - 1)), th = ((e[k].y1 + TILE - 1) & ~(TILE - 1));
	  struct frame un = {
	    .src = src_gpu, .dst = p->stage_gpu, .lg = ulg,
	    .sg = G_FORMAT (FMT_RGBA8) | G_STRIDE (sstride),
	    .width = tw < a->width ? tw : a->width, .height = th < a->height ? th : a->height,
	    .col0 = e[k].x0 / TILE, .row0 = e[k].y0 / TILE,
	    .bos = { (uint16_t) cl_bo, (uint16_t) bo, (uint16_t) stage_bo }, .nbos = 3,
	  };
	  ret = frame_jobs (v3d, f, &un, a->in_sync, 0);
	  if (ret)
	    return ret;
	  /* then copied, as from a raster source */
	  uint32_t dx = c.dx + (e[k].x0 - c.sx), dy = c.dy + (e[k].y0 - c.sy);
	  struct frame fr = {
	    .src = p->stage_gpu + e[k].y0 * sstride + e[k].x0 * 4u,
	    .dst = scr + dy * s->stride + dx * dbpp,
	    .lg = slg, .sg = sg, .width = e[k].x1 - e[k].x0, .height = e[k].y1 - e[k].y0,
	    .bos = { (uint16_t) cl_bo, (uint16_t) scr_bo, (uint16_t) stage_bo }, .nbos = 3,
	  };
	  ret = frame_jobs (v3d, f, &fr, a->in_sync, a->out_sync);
	  if (ret)
	    return ret;
	  p->edges++;
	}
      p->rects++;
    }
  p->presents++;
  return 0;
}

#define SCALE_JOB_BYTES 512u		/* records 0-63, sampler 64-127, uniforms 128- */

/* (0.38) a scaled frame, rectangle by rectangle: one compute job each,
   the last followed by the cache clean that carries out_sync */
static int
present_scaled (struct v3d_dev *v3d, int f, const struct drm_riscos_present *a,
		const struct v3d_screen *s, const struct drm_riscos_present_rect *r,
		uint32_t src_gpu, int bo, int cl_bo, int scr_bo, uint32_t scr,
		uint32_t sfmt_tex, int bgr)
{
  struct v3d_present *p = &v3d->present;
  int code_bo = v3d_lookup_bo (v3d, p->file, p->code_handle);
  if (!code_bo)
    return -V3D_EINVAL;
  struct v3d_scale_pack k;
  v3d_scale_pack (s->kind == V3D_SCREEN_RGBA8 ? 0 : s->kind == V3D_SCREEN_565 ? 1 : 2,
		  s->rb_swap, &k);
  if ((scr | s->stride) & ((1u << k.log2bpp) - 1))
    return -V3D_EINVAL;			/* the TMU writes whole, aligned pixels */
  uint32_t sw = a->scaled_width, sh = a->scaled_height;
  struct clipped c;
  uint32_t left = 0, done = 0;
  for (uint32_t i = 0; i < a->rect_count; i++)
    left += clip (&r[i], sw, sh, s, &c);
  for (uint32_t i = 0; i < a->rect_count; i++)
    {
      if (!clip (&r[i], sw, sh, s, &c))
	continue;
      uint32_t off;
      int ret = room (v3d, SCALE_JOB_BYTES, &off);
      if (ret)
	return ret;
      uint8_t *m = p->cl_cpu + off;
      uint32_t at = p->cl_gpu + off;
      v3d_scale_records (m, m + 64, src_gpu, a->width, a->height, a->uif_height_or_stride,
			 sfmt_tex, (a->flags & DRM_RISCOS_PRESENT_SRC_UIF_XOR) != 0, bgr,
			 (a->flags & DRM_RISCOS_PRESENT_LINEAR) != 0);
      uint32_t u[V3D_SCALE_UNIFORMS (V3D_SCALE_ROWS)];
      uint32_t nu = v3d_scale_uniforms (u, V3D_SCALE_ROWS, V3D_SCALE_GROUP, c.w, c.h, c.sx, c.sy, sw, sh,
					scr + c.dy * s->stride + (c.dx << k.log2bpp), s->stride,
					&k, at, at + 64);
      volatile uint32_t *uw = (volatile uint32_t *) (void *) (m + 128);
      for (uint32_t j = 0; j < nu; j++)
	uw[j] = u[j];
      plat_barrier ();
      uint32_t cfg[7];
      v3d_scale_cfg (cfg, V3D_SCALE_ROWS, V3D_SCALE_THREADS, c.w, c.h, p->code_gpu, at + 128);
      int last = ++done == left;
      uint16_t bos[4] = { (uint16_t) cl_bo, (uint16_t) code_bo, (uint16_t) bo, (uint16_t) scr_bo };
      ret = v3d_submit_compute (v3d, f, cfg, bos, 4, a->in_sync, last ? a->out_sync : 0,
				last, &p->slot_fence[p->slot]);
      if (ret)
	return ret;
      p->at += SCALE_JOB_BYTES;
      p->jobs++;
      p->rects++;
      p->scaled_rects++;
    }
  p->presents++;
  p->scaled++;
  return 0;
}

/* ---- (0.40) scaling drawn ------------------------------------------

   0.38's compute job writes the screen through the TMU, which on the Pi
   4 runs at about half the speed of the tile buffer's stores (writes
   only: 2 ms for 1600x1000, the plain present's loads and stores 2.3 ms
   together), and its lookups and writes don't overlap. So the scaled
   rectangle is drawn instead, as Mesa draws: a bin job puts one
   rectangle (a triangle strip of four vertices, placed here) into the
   tiles, and a render job shades it with the source as a texture (the
   same texture and sampler records as the compute job's) and stores
   each tile to the screen as a plain present does. The frame is the
   rectangle; the store stops at its edges. The shaders, made by
   tools/qpu/mkscale, are in v3d_draw_prog.h.

   One bin buffer (tile state, then tile memory) serves every draw, so
   each bin job waits for the last draw's render job. */

#define DRAW_JOB_BYTES 2048u
#define DRAW_BLOCK 64u			/* the tile lists' first blocks (Mesa's: 64 bytes) */

struct pk { uint8_t *p; uint32_t n; };
struct pf { uint32_t start, size; uint64_t value; };

/* a packet: the opcode, then its fields at their bits (as Mesa's
   packers, v3d_packet.xml; minus_one fields given already less one) */
static void
pk (struct pk *c, uint8_t op, uint32_t bytes, const struct pf *f, int nf)
{
  uint8_t b[16];
  b[0] = op;
  for (uint32_t i = 1; i < bytes; i++)
    b[i] = 0;
  for (int k = 0; k < nf; k++)
    for (uint32_t i = 0; i < f[k].size; i++)
      if ((f[k].value >> i) & 1)
	b[1 + (f[k].start + i) / 8] |= (uint8_t) (1u << ((f[k].start + i) % 8));
  for (uint32_t i = 0; i < bytes; i++)
    c->p[c->n + i] = b[i];
  c->n += bytes;
}
#define PK(c, op, bytes, ...) \
  do { const struct pf _f[] = { { 0, 0, 0 }, __VA_ARGS__ }; \
       pk (c, op, bytes, _f, (int) (sizeof _f / sizeof _f[0])); } while (0)
#define PK0(c, op) pk (c, op, 1, 0, 0)

static void
put32 (uint8_t *p, uint32_t v)
{
  p[0] = (uint8_t) v, p[1] = (uint8_t) (v >> 8), p[2] = (uint8_t) (v >> 16), p[3] = (uint8_t) (v >> 24);
}

/* a / b as a float's bits, rounded to nearest (a < 2^24, 0 < b < 2^24;
   no floating point in the module) */
uint32_t
v3d_f32_ratio (uint32_t a, uint32_t b)
{
  if (!a || !b)
    return 0;
  /* q = a * 2^k / b with 2^24 <= q < 2^25 (one bit more, for rounding) */
  int k = 0;
  uint64_t num = a, den = b;
  while (num < den << 24)
    num <<= 1, k++;
  while (num >= den << 25)
    den <<= 1, k--;
  uint64_t q = 0, r = num;
  for (int i = 25; i >= 0; i--)
    if (r >= den << i)
      r -= den << i, q |= 1ull << i;
  /* q has 25 significant bits: round to 24 */
  uint32_t m = (uint32_t) ((q + 1) >> 1);
  int e = 24 - k;			/* a / b = m * 2^(1-k) = 1.f * 2^(24-k) */
  if (m >= 1u << 24)
    m >>= 1, e++;
  return (uint32_t) (e + 127) << 23 | (m & 0x7FFFFF);
}

/* the binner's buffer, at least `bytes` (grown in MB; jobs using the
   old one keep it, and the next bin job waits for the last render) */
static int
bin_buffer (struct v3d_dev *v3d, uint32_t bytes)
{
  struct v3d_present *p = &v3d->present;
  if (p->bin_handle && bytes <= p->bin_bytes)
    return 0;
  close_handle (v3d, &p->bin_handle);
  p->bin_bytes = 0;
  struct drm_v3d_create_bo c = { .size = (bytes + 0xFFFFF) & ~0xFFFFFu };
  int ret = ioctl_ (v3d, p->file, DRM_IOCTL_V3D_CREATE_BO, &c);
  if (ret)
    return ret;
  p->bin_handle = c.handle;
  p->bin_gpu = c.offset;
  p->bin_bytes = c.size;
  p->grid_key[0] = 0;			/* (0.47) a new buffer: the grid isn't in it */
  return 0;
}

/* one rectangle's lists, records and data into m (GPU address at): the
   bin list's and render list's extents, or 0 if they don't fit */
struct draw
{
  uint32_t w, h;			/* the rectangle (the frame) */
  uint32_t s0, s1, t0, t1;		/* the texture's coordinates at its edges (float bits) */
  uint32_t screen;			/* its first pixel on the screen */
  uint64_t sg64;			/* the store's General word */
  uint32_t code, tile_alloc, tile_state;
  uint32_t bcl, bcl_end, rcl, rcl_end;
  uint32_t debug;			/* *V3DRender scale draw <n>: DRAW_* */
  uint32_t grid;			/* (0.47) DRAW_GRID's vertices: Xs, Ys, then s, t */
};

static uint32_t grid_vertices (uint32_t w, uint32_t h, uint32_t g);

/* (0.47) the grid's vertices at cpu (GPU address gpu): XY in 1/256
   pixels (ints), then s, t (floats) for the same points, the texture's
   coordinates over the rectangle as the strip's */
static void
grid_write (uint8_t *cpu, uint32_t w, uint32_t h, uint32_t g, uint32_t sx, uint32_t sy,
	    uint32_t sw, uint32_t sh)
{
  uint32_t nv = grid_vertices (w, h, g), k = 0;
  for (uint32_t y = 0; y < h; y += g)
    for (uint32_t x = 0; x < w; x += g)
      {
	uint32_t x1 = x + g < w ? x + g : w, y1 = y + g < h ? y + g : h;
	uint32_t px[6] = { x, x1, x, x1, x1, x }, py[6] = { y, y, y1, y, y1, y1 };
	for (int i = 0; i < 6; i++, k++)
	  {
	    put32 (cpu + 8 * k, px[i] << 8);
	    put32 (cpu + 8 * k + 4, py[i] << 8);
	    put32 (cpu + 8 * nv + 8 * k, v3d_f32_ratio (sx + px[i], sw));
	    put32 (cpu + 8 * nv + 8 * k + 4, v3d_f32_ratio (sy + py[i], sh));
	  }
      }
}

/* variants, to find faults on the Pi: a constant colour instead of the
   lookup (magenta); the viewport's centre at the frame's (Mesa's, the
   vertices about it) with clipping on; clipping on alone */
#define DRAW_CONST 1u
#define DRAW_CENTRED 2u
#define DRAW_CLIP 4u
#define DRAW_HANG 16u			/* the render job waits for ever: reset, *V3DDump */
#define DRAW_MARK 32u			/* each shader writes a marker at +0x7C0 (C5, 5E, F5) */
#define DRAW_HANG_END 64u		/* the render job waits at its end: reset, *V3DDump */
#define DRAW_VARY 128u			/* fragment: the varyings as the colour */
#define DRAW_2WAY 256u			/* fragment: two threads a QPU, not four */
/* (0.47) bits 16-23: the rectangle drawn as a grid of cells this many
   pixels square, two triangles each (separate triangles, as a game's
   meshes), to measure what small triangles cost the GPU against two big
   ones. The vertices go after the binner's memory in its buffer. */
#define DRAW_GRID(d) ((((d) >> 16) & 0xFFu) >= 4 ? ((d) >> 16) & 0xFFu : 0u)	/* 4 to 255 */

/* the grid's vertex count and bytes (two arrays of 8 bytes a vertex) */
static uint32_t
grid_vertices (uint32_t w, uint32_t h, uint32_t g)
{
  return udiv (w + g - 1, g) * udiv (h + g - 1, g) * 6;
}

static int
draw_lists (uint8_t *m, uint32_t at, struct draw *d)
{
  /* (the attribute records follow the shader record's 36 bytes
     straight on, as Mesa emits them) */
  enum { TSR = 0, SAMPLER = 64, REC = 128, ATTR = REC + 36, DEFAULTS = 224, XY = 256, ST = 288,
	 UNIF = 320, GEN = 384, BCL = 448, RCL = 640 };
  uint32_t tx = (d->w + TILE - 1) / TILE, ty = (d->h + TILE - 1) / TILE;

  /* the shader record (GL Shader State Record, 4.1/4.2): two varyings;
     each shader's VPM segments one sector, shared input and output; the
     coordinate and vertex shaders single segment (start in the final
     thread section), the fragment shader not; NaNs propagated (Mesa's) */
  uint8_t *r = m + REC;
  for (int i = 0; i < 128; i++)		/* the records and the default attributes */
    r[i] = 0;
  r[3] = 2;				/* varyings in the fragment shader */
  r[4] = 1, r[5] = 1, r[6] = 1, r[7] = 1;	/* CS out, CS in, VS out, VS in: one sector */
  put32 (r + 8, at + DEFAULTS);
  if (d->debug & (DRAW_CENTRED | DRAW_CLIP))
    r[0] = 2;				/* enable clipping */
  int mk = (d->debug & DRAW_MARK) != 0;
  put32 (r + 12, (d->code + (mk ? 1536 : (d->debug & DRAW_CONST) ? 768
			     : (d->debug & DRAW_VARY) ? 1792 : 512)) | 4
	 | ((d->debug & (DRAW_2WAY | DRAW_MARK)) ? 0 : 1));	/* fragment: NaNs, four threads (it
					   uses rf0-12; the marker rf20-21 needs two); not its final section: see mkscale */
  put32 (r + 16, at + UNIF);
  put32 (r + 20, (d->code + (mk ? 1280 : 256)) | 6);	/* vertex */
  put32 (r + 24, at + UNIF + 20);
  put32 (r + 28, (d->code + (mk ? 1024 : 0)) | 6);	/* coordinate */
  put32 (r + 32, at + UNIF + 32);
  if (mk)				/* the markers' uniforms: address, value, write */
    {
      static const uint32_t v[3] = { 0xC5C5C5C5u, 0x5E5E5E5Eu, 0xF5F5F5F5u };
      for (int i = 0; i < 3; i++)	/* (the fragment shader's after its lookup's two) */
	{
	  uint8_t *u = m + UNIF + (i == 0 ? 32 : i == 1 ? 20 : 8);
	  put32 (u, at + 0x7C0 + 4 * (uint32_t) i);
	  put32 (u + 4, v[i]);
	  put32 (u + 8, 0xFFFFFFFFu);
	  put32 (m + 0x7C0 + 4 * i, 0);
	}
    }
  /* the attributes: 0 Xs, Ys (ints, read by both), 1 s, t (floats, the
     vertex shader's) */
  uint8_t *a = m + ATTR;
  uint32_t gc = DRAW_GRID (d->debug), nv = gc ? grid_vertices (d->w, d->h, gc) : 4;
  put32 (a, gc ? d->grid : at + XY);
  a[4] = 2 | 6 << 2 | 1 << 5 | 1 << 7;	/* vec2, int, signed, read as int */
  a[5] = 2 | 2 << 4;
  put32 (a + 8, 8);
  put32 (a + 12, 0xFFFFFF);
  put32 (a + 16, gc ? d->grid + nv * 8 : at + ST);
  a[20] = 2 | 2 << 2;			/* vec2, float */
  a[21] = 0 | 2 << 4;
  put32 (a + 24, 8);
  put32 (a + 28, 0xFFFFFF);
  /* the vertices: a strip, top left, top right, bottom left, bottom right */
  uint32_t X = d->w << 8, Y = d->h << 8, x0 = 0, y0 = 0;
  if (d->debug & DRAW_CENTRED)
    x0 = -(d->w << 7), y0 = -(d->h << 7), X += x0, Y += y0;
  uint32_t xy[8] = { x0, y0, X, y0, x0, Y, X, Y };
  uint32_t st[8] = { d->s0, d->t0, d->s1, d->t0, d->s0, d->t1, d->s1, d->t1 };
  for (int i = 0; i < 8; i++)
    {
      put32 (m + XY + 4 * i, xy[i]);
      put32 (m + ST + 4 * i, st[i]);
    }
  /* the fragment shader's uniforms: the lookup's two configurations */
  put32 (m + UNIF, (at + TSR) | 3);	/* two words back (16-bit RGBA) */
  put32 (m + UNIF + 4, at + SAMPLER);
  if (d->debug & DRAW_CONST)
    put32 (m + UNIF, 0x3C00u), put32 (m + UNIF + 4, 0x3C003C00u);	/* R 1, G 0; B 1, A 1 */
  if (d->debug & DRAW_VARY)
    put32 (m + UNIF, 0x3C003C00u);	/* B 1, A 1 */

  /* the generic tile list (v3d_rcl_emit_generic_per_tile_list) */
  struct pk g = { m + GEN, 0 };
  PK0 (&g, 125);			/* Tile Coordinates Implicit */
  PK0 (&g, 26);				/* End of Loads: the rectangle covers the tile */
  PK (&g, 56, 2, { 0, 6, 2 });		/* Prim List Format: triangles */
  PK (&g, 54, 5, { 0, 32, 0 });		/* Set InstanceID */
  PK (&g, 21, 2, { 0, 8, 0 });		/* Branch to Implicit Tile List */
  PK (&g, 29, 13, { 0, 32, (uint32_t) d->sg64 }, { 32, 32, (uint32_t) (d->sg64 >> 32) },
      { 64, 32, d->screen });		/* Store Tile Buffer General: the screen */
  PK0 (&g, 27);				/* End of Tile Marker */
  PK0 (&g, 18);				/* Return from Sub-list */
  if (g.n > BCL - GEN)
    return 0;

  /* the bin list (v3d_start_binning, v3d_emit_state, the draw) */
  struct pk b = { m + BCL, 0 };
  PK (&b, 119, 2, { 0, 8, 0 });		/* Number of Layers: 1 */
  PK (&b, 120, 9, { 2, 2, 0 }, { 4, 2, 0 }, { 8, 4, 0 }, { 12, 2, 0 },
      { 32, 16, d->w - 1 }, { 48, 16, d->h - 1 });	/* Tile Binning Mode Cfg */
  PK0 (&b, 19);				/* Flush VCD Cache */
  PK (&b, 92, 5, { 0, 32, 0 });		/* Occlusion Query Counter: none */
  PK0 (&b, 6);				/* Start Tile Binning */
  PK (&b, 107, 9, { 0, 16, 0 }, { 16, 16, 0 }, { 32, 16, d->w }, { 48, 16, d->h });	/* Clip Window */
  /* Cfg Bits: both faces; the depth test ALWAYS (Mesa's with depth off:
     0, NEVER, failed every fragment on the Pi, though nothing is
     written to depth) */
  PK (&b, 96, 4, { 0, 1, 1 }, { 1, 1, 1 }, { 12, 3, 7 });
  if (d->debug & DRAW_CENTRED)		/* Viewport Offset: the centre, in 1/256 */
    PK (&b, 108, 9, { 0, 22, d->w << 7 }, { 32, 22, d->h << 7 });
  else
    PK (&b, 108, 9, { 0, 32, 0 });	/* Viewport Offset 0, 0 */
  PK (&b, 110, 9, { 0, 32, v3d_f32_ratio (d->w << 7, 1) }, { 32, 32, v3d_f32_ratio (d->h << 7, 1) });
  PK (&b, 111, 9, { 0, 32, 0x3F000000 }, { 32, 32, 0x3F000000 });	/* Z scale, offset 0.5 */
  PK (&b, 109, 9, { 0, 32, 0 }, { 32, 32, 0x3F800000 });	/* Z min 0, max 1 */
  PK (&b, 83, 2, { 0, 8, 0 });		/* Blend Enables: none */
  PK (&b, 87, 5, { 0, 32, 0 });		/* Color Write Masks: all written */
  PK0 (&b, 97);				/* Zero All Flat Shade Flags */
  PK0 (&b, 99);				/* Zero All Non-perspective Flags */
  PK0 (&b, 88);				/* Zero All Centroid Flags */
  PK (&b, 91, 5, { 0, 4, 0xF }, { 16, 16, 0x3F80 });	/* Sample State: all, coverage 1 */
  PK (&b, 71, 2, { 0, 4, 2 }, { 4, 4, 2 });	/* VCM Cache Size */
  PK (&b, 64, 5, { 0, 32, (at + REC) | 2 });	/* GL Shader State: two attributes */
  if (gc)				/* Vertex Array Prims: the grid's triangles */
    PK (&b, 36, 10, { 0, 8, 4 }, { 8, 32, nv }, { 40, 32, 0 });
  else					/* or a strip of 4 */
    PK (&b, 36, 10, { 0, 8, 5 }, { 8, 32, 4 }, { 40, 32, 0 });
  PK0 (&b, 4);				/* Flush */
  if (b.n > RCL - BCL)
    return 0;
  d->bcl = at + BCL;
  d->bcl_end = at + BCL + b.n;

  /* the render list (v3d_emit_rcl): one 32bpp 8-bit render target */
  struct pk c = { m + RCL, 0 };
  if (d->debug & DRAW_HANG)
    PK0 (&c, 8);			/* Wait on Semaphore */
  PK (&c, 121, 9, { 0, 4, 0 }, { 4, 4, 0 }, { 8, 16, d->w }, { 24, 16, d->h },
      { 40, 2, 0 }, { 46, 1, 1 });	/* Tile Rendering Mode Cfg: common; early Z off */
  PK (&c, 121, 9, { 0, 4, 3 }, { 4, 4, 0 }, { 8, 32, 0 });	/* clear colours */
  PK (&c, 121, 9, { 0, 4, 1 }, { 4, 2, 0 }, { 6, 4, 2 }, { 10, 2, 0 });	/* colour: RGBA8 */
  PK (&c, 121, 9, { 0, 4, 2 }, { 8, 8, 0 }, { 16, 32, 0x3F800000 });	/* Z/S clear values */
  PK (&c, 126, 2, { 0, 2, 0 }, { 2, 1, 1 });	/* first blocks 64 bytes, auto-chained */
  PK (&c, 123, 5, { 6, 26, d->tile_alloc >> 6 });
  uint32_t sw = 1, sh = 1, fw, fh;
  for (;;)
    {
      fw = udiv (tx + sw - 1, sw);
      fh = udiv (ty + sh - 1, sh);
      if (fw < 256 && fh < 256 && fw * fh <= 256)
	break;
      if (sw < sh)
	sw++;
      else
	sh++;
    }
  PK (&c, 122, 9, { 0, 8, sw - 1 }, { 8, 8, sh - 1 }, { 16, 8, fw }, { 24, 8, fh },
      { 32, 12, tx }, { 44, 12, ty }, { 61, 3, 0 });
  for (int i = 0; i < 2; i++)		/* the initial clear, twice (GFXH-1742) */
    {
      PK (&c, 124, 4, { 0, 12, 0 }, { 12, 12, 0 });
      PK0 (&c, 26);
      PK (&c, 29, 13, { 0, 4, 8 });	/* store: none */
      if (!i)
	PK (&c, 25, 2, { 0, 1, 1 }, { 1, 1, 1 });
      PK0 (&c, 27);
    }
  PK0 (&c, 19);				/* Flush VCD Cache */
  PK (&c, 20, 9, { 0, 32, at + GEN }, { 32, 32, at + GEN + g.n });
  if (RCL + c.n + fw * fh * 3 + 1 > DRAW_JOB_BYTES)
    return 0;
  for (uint32_t y = 0; y < fh; y++)
    for (uint32_t x = 0; x < fw; x++)
      PK (&c, 23, 3, { 0, 8, x }, { 8, 8, y });	/* Supertile Coordinates */
  if (d->debug & DRAW_HANG_END)
    PK0 (&c, 8);			/* Wait on Semaphore */
  PK0 (&c, 13);				/* End of Rendering */
  d->rcl = at + RCL;
  d->rcl_end = at + RCL + c.n;
  return 1;
}

static int
present_drawn (struct v3d_dev *v3d, int f, const struct drm_riscos_present *a,
	       const struct v3d_screen *s, const struct drm_riscos_present_rect *r,
	       uint32_t src_gpu, int bo, int cl_bo, int scr_bo, uint32_t scr,
	       uint32_t sfmt_tex, int bgr, uint32_t dfmt, uint32_t dbpp)
{
  struct v3d_present *p = &v3d->present;
  int code_bo = v3d_lookup_bo (v3d, p->file, p->draw_code_handle);
  if (!code_bo)
    return -V3D_EINVAL;
  uint32_t sw = a->scaled_width, sh = a->scaled_height;
  struct clipped c;
  uint32_t left = 0, done = 0, gc = DRAW_GRID (p->draw_debug), gall = 0, goff = 0;
  for (uint32_t i = 0; i < a->rect_count; i++)
    if (clip (&r[i], sw, sh, s, &c))
      left++, gall += gc ? grid_vertices (c.w, c.h, gc) * 16 : 0;
  for (uint32_t i = 0; i < a->rect_count; i++)
    {
      if (!clip (&r[i], sw, sh, s, &c))
	continue;
      uint32_t tiles = ((c.w + TILE - 1) / TILE) * ((c.h + TILE - 1) / TILE);
      uint32_t state = (tiles * 256 + 4095) & ~4095u;
      uint32_t alloc = ((tiles * DRAW_BLOCK + 4095) & ~4095u) + 8192 + 256 * 1024;
      /* (0.47) a grid's vertices at the top of the binner's buffer,
	 above its tile memory, each rectangle's in its own place */
      uint32_t gbytes = gc ? grid_vertices (c.w, c.h, gc) * 16 : 0;
      int ret = bin_buffer (v3d, state + alloc + gall);
      if (ret)
	return ret;
      int bin_bo = v3d_lookup_bo (v3d, p->file, p->bin_handle);
      uint32_t off;
      ret = room (v3d, DRAW_JOB_BYTES, &off);
      if (ret)
	return ret;
      uint8_t *m = p->cl_cpu + off;
      uint32_t at = p->cl_gpu + off;
      v3d_scale_records (m, m + 64, src_gpu, a->width, a->height, a->uif_height_or_stride,
			 sfmt_tex, (a->flags & DRM_RISCOS_PRESENT_SRC_UIF_XOR) != 0, bgr,
			 (a->flags & DRM_RISCOS_PRESENT_LINEAR) != 0);
      struct draw d = {
	.w = c.w, .h = c.h,
	.s0 = v3d_f32_ratio (c.sx, sw), .s1 = v3d_f32_ratio (c.sx + c.w, sw),
	.t0 = v3d_f32_ratio (c.sy, sh), .t1 = v3d_f32_ratio (c.sy + c.h, sh),
	.screen = scr + c.dy * s->stride + c.dx * dbpp,
	.sg64 = G_FORMAT (dfmt) | G_STRIDE (s->stride),
	.code = p->draw_code_gpu,
	.tile_state = p->bin_gpu, .tile_alloc = p->bin_gpu + state,
	.debug = p->draw_debug,
	.grid = p->bin_gpu + p->bin_bytes - gall + goff,
      };
      /* (0.47) written when the rectangles change: a test's repeated
	 presents (what DRAW_GRID is for) rewrite nothing while an earlier
	 draw may still be reading them */
      if (gc && (p->grid_key[0] != d.grid || p->grid_key[1] != (c.w | c.h << 16)
		 || p->grid_key[2] != (gc | c.sx << 8 | c.sy << 20) || p->grid_key[3] != (sw | sh << 16)))
	{
	  uint8_t *gcpu = (uint8_t *) v3d_bo_cpu (v3d, bin_bo) + (d.grid - p->bin_gpu);
	  grid_write (gcpu, c.w, c.h, gc, c.sx, c.sy, sw, sh);
	  plat_barrier ();
	  if (left == 1)		/* (one key: only a single rectangle's is kept) */
	    {
	      p->grid_key[0] = d.grid, p->grid_key[1] = c.w | c.h << 16;
	      p->grid_key[2] = gc | c.sx << 8 | c.sy << 20, p->grid_key[3] = sw | sh << 16;
	    }
	}
      goff += gbytes;
      if (!draw_lists (m, at, &d))
	return -V3D_E2BIG;
      plat_barrier ();
      int last = ++done == left;
      uint16_t bos[5] = { (uint16_t) cl_bo, (uint16_t) code_bo, (uint16_t) bo,
			  (uint16_t) scr_bo, (uint16_t) bin_bo };
      ret = v3d_submit_draw (v3d, f, d.bcl, d.bcl_end, p->bin_gpu + state, alloc, p->bin_gpu,
			     d.rcl, d.rcl_end, bos, 5, a->in_sync, last ? a->out_sync : 0,
			     p->draw_last, &p->slot_fence[p->slot]);
      if (ret)
	return ret;
      p->draw_last = p->slot_fence[p->slot];
      p->at += DRAW_JOB_BYTES;
      p->jobs++;
      p->rects++;
      p->scaled_rects++;
      p->drawn_rects++;
    }
  p->presents++;
  p->scaled++;
  return 0;
}

static int
present (struct v3d_dev *v3d, int f, struct drm_riscos_present *a)
{
  struct v3d_present *p = &v3d->present;
  if (!v3d->present_screen)
    return -V3D_ENOTTY;
  if (a->flags & ~(DRM_RISCOS_PRESENT_SRC_UIF | DRM_RISCOS_PRESENT_VSYNC
		   | DRM_RISCOS_PRESENT_SRC_UIF_XOR | DRM_RISCOS_PRESENT_SCALE
		   | DRM_RISCOS_PRESENT_LINEAR) || a->pad)
    return -V3D_EINVAL;
  /* (0.38) scaled: a UIF source up to 4096 square, to a size the screen
     could take; LINEAR only with SCALE. Shown at its own size and
     nearest, it is a plain present. */
  int scale = (a->flags & DRM_RISCOS_PRESENT_SCALE) != 0;
  if (!scale && (a->flags & DRM_RISCOS_PRESENT_LINEAR))
    return -V3D_EINVAL;
  if (scale)
    {
      if (!(a->flags & (DRM_RISCOS_PRESENT_SRC_UIF | DRM_RISCOS_PRESENT_SRC_UIF_XOR))
	  || !a->scaled_width || !a->scaled_height
	  || a->scaled_width > 0xFFFF || a->scaled_height > 0xFFFF
	  || a->width > 4096 || a->height > 4096 || v3d->ver < V3D_GEN_41)
	return -V3D_EINVAL;
      if (a->scaled_width == a->width && a->scaled_height == a->height
	  && !(a->flags & DRM_RISCOS_PRESENT_LINEAR))
	scale = 0;
    }
  if (a->flags & DRM_RISCOS_PRESENT_VSYNC)
    return -V3D_EOPNOTSUPP;		/* not without waiting */
  if (a->rect_count > DRM_RISCOS_PRESENT_MAX_RECTS)
    return -V3D_EINVAL;

  /* the screen, as it is now */
  struct v3d_screen s;
  memset (&s, 0, sizeof s);
  int ret = v3d->present_screen (v3d, &s);
  if (ret)
    return ret;
  uint32_t dbpp, dfmt;
  switch (s.kind)
    {
    case V3D_SCREEN_RGBA8: dbpp = 4, dfmt = FMT_RGBA8; break;
    case V3D_SCREEN_565: dbpp = 2, dfmt = FMT_BGR565; break;
    case V3D_SCREEN_5551: dbpp = 2, dfmt = FMT_RGBA5551; break;
    default: return -V3D_EINVAL;
    }
  if (!s.width || !s.height || s.width > 0xFFFF || s.height > 0xFFFF
      || (uint64_t) s.width * dbpp > s.stride || s.stride > 0xFFFFF
      || (uint64_t) s.off + (uint64_t) s.height * s.stride > s.fs_bytes)
    return -V3D_EINVAL;
  if (s.cached)
    return -V3D_EBUSY;			/* the CPU's to do, this time */

  /* the source */
  int uif = (a->flags & (DRM_RISCOS_PRESENT_SRC_UIF | DRM_RISCOS_PRESENT_SRC_UIF_XOR)) != 0;
  uint32_t sbpp = 0, sfmt = 0, sswap = 0;
  int bo = 0;
  if (a->handle || a->rect_count)
    {
      bo = v3d_lookup_bo (v3d, f, a->handle);
      if (!bo)
	return -V3D_ENOENT;
      if (source_format (a->format, &sbpp, &sfmt, &sswap)
	  || !a->width || !a->height || a->width > 0xFFFF || a->height > 0xFFFF)
	return -V3D_EINVAL;
      uint64_t bytes = (uint64_t) v3d->bos[bo].npages * V3D_PAGE, need;
      uint32_t v = a->uif_height_or_stride;
      if (uif)
	{
	  /* padded to whole UIF blocks (8 rows) and columns (4 blocks:
	     32 pixels at 4 bytes, 64 at 2) */
	  uint32_t col = sbpp == 4 ? 32 : 64;
	  if (v < a->height || (v & 7) || (v >> 3) > 0xFFFFF)
	    return -V3D_EINVAL;
	  if (scale && (v >> 3) - ((a->height + 7) >> 3) > 15)
	    return -V3D_EINVAL;		/* (0.38) the texture's UB_PAD is 4 bits */
	  /* (0.38) the XOR form only at a whole number of page-cache rows
	     (32 UIF blocks), as Mesa makes it: else the texture unit's XOR
	     reaches past the image */
	  if (scale && (a->flags & DRM_RISCOS_PRESENT_SRC_UIF_XOR) && ((v >> 3) & 31))
	    return -V3D_EINVAL;
	  need = (uint64_t) ((a->width + col - 1) & ~(col - 1)) * v * sbpp;
	}
      else
	{
	  if ((uint64_t) a->width * sbpp > v || v > 0xFFFFF)
	    return -V3D_EINVAL;
	  need = (uint64_t) (a->height - 1) * v + (uint64_t) a->width * sbpp;
	}
      if (need > bytes)
	return -V3D_EINVAL;
    }
  if (!a->rect_count)
    {
      p->probes++;
      return 0;
    }

  const struct drm_riscos_present_rect *r =
    (const struct drm_riscos_present_rect *) (uintptr_t) a->rects;
  struct clipped c;
  uint32_t left = 0;
  uint32_t cw = scale ? a->scaled_width : a->width, ch = scale ? a->scaled_height : a->height;
  for (uint32_t i = 0; i < a->rect_count; i++)
    if (clip (&r[i], cw, ch, &s, &c))
      left++;
    else
      p->clipped_away++;
  if (!left)
    {
      v3d_signal_syncobj (v3d, f, a->out_sync);	/* nothing to draw: done */
      p->presents++;
      return 0;
    }

  ret = start (v3d);
  if (!ret)
    ret = map_screen (v3d, &s);
  if (ret)
    return ret;
  int cl_bo = v3d_lookup_bo (v3d, p->file, p->cl_handle);
  int scr_bo = v3d_lookup_bo (v3d, p->file, p->scr_handle);
  uint32_t src_gpu = v3d_bo_offset (v3d, bo), src_stride = a->uif_height_or_stride;
  /* (0.32) R/B swap only on a load in RGBA8. The GPU doesn't swap a
     3-channel format (BGR565) at all: Mesa's v3dv says so, and 0.31's
     store swap into a 5:6:5 TBGR screen did nothing (MESA's Pi test). So
     the source's swap and the screen's are combined and done on a load
     of 4 channels; an RGB565 source that needs one goes through the
     staging buffer first, as a UIF source does. */
  uint32_t swap = sswap ^ s.rb_swap;
  uint64_t lg = G_FORMAT (sfmt) | G_ALPHA_1;
  uint64_t sg = G_FORMAT (dfmt) | G_STRIDE (s.stride);
  uint32_t scr = p->scr_gpu + s.off;
  int src_bo = bo;
  /* (0.66) here, once: an RGB565 source to swap is read whole */
  clean_source (v3d, bo, a, &s, r, sbpp, uif || (sfmt == FMT_BGR565 && swap));
  /* (0.38) scaled: the texture's format (RGBA8 4, RGB565 6, R in its top
     bits as DRM's), B and R swapped for ARGB/XRGB */
  if (scale && p->draw)		/* (0.40) drawn; the texture swizzles for the screen */
    return present_drawn (v3d, f, a, &s, r, src_gpu, bo, cl_bo, scr_bo, scr,
			  sbpp == 4 ? 4u : 6u, (sbpp == 4 && sswap) ^ (s.rb_swap != 0), dfmt, dbpp);
  if (scale)
    return present_scaled (v3d, f, a, &s, r, src_gpu, bo, cl_bo, scr_bo, scr,
			   sbpp == 4 ? 4u : 6u, sbpp == 4 && sswap);
  /* (0.37) a 32bpp UIF source: each rectangle straight from it */
  if (uif && sbpp == 4)
    return present_uif (v3d, f, a, &s, r, src_gpu, bo, cl_bo, scr_bo, scr, dbpp, sg, swap);

  /* UIF (16bpp), or RGB565 to swap: copied whole to the staging buffer
     as RGBA8 (alpha forced on the way in); the rectangles come from
     there */
  if (uif || (sfmt == FMT_BGR565 && swap))
    {
      ret = staging (v3d, a->width * 4u * a->height);
      if (ret)
	return ret;
      int stage_bo = v3d_lookup_bo (v3d, p->file, p->stage_handle);
      struct frame fr = {
	.src = src_gpu, .dst = p->stage_gpu,
	.lg = lg | (uif ? G_MEMORY ((a->flags & DRM_RISCOS_PRESENT_SRC_UIF_XOR) ? MEM_UIF_XOR : MEM_UIF)
		    | G_STRIDE (src_stride >> 3) : G_STRIDE (src_stride)),
	.sg = G_FORMAT (FMT_RGBA8) | G_STRIDE (a->width * 4u),
	.width = a->width, .height = a->height,
	.bos = { (uint16_t) cl_bo, (uint16_t) bo, (uint16_t) stage_bo }, .nbos = 3,
      };
      ret = frame_jobs (v3d, f, &fr, a->in_sync, 0);
      if (ret)
	return ret;
      p->untiled++;
      src_gpu = p->stage_gpu;
      src_stride = a->width * 4u;
      sbpp = 4;
      lg = G_FORMAT (FMT_RGBA8);
      src_bo = stage_bo;
    }
  lg |= G_STRIDE (src_stride) | (swap ? G_SWAP : 0);

  for (uint32_t i = 0; i < a->rect_count; i++)
    {
      if (!clip (&r[i], a->width, a->height, &s, &c))
	continue;
      struct frame fr = {
	.src = src_gpu + c.sy * src_stride + c.sx * sbpp,
	.dst = scr + c.dy * s.stride + c.dx * dbpp,
	.lg = lg, .sg = sg, .width = c.w, .height = c.h,
	.bos = { (uint16_t) cl_bo, (uint16_t) scr_bo, (uint16_t) src_bo }, .nbos = 3,
      };
      ret = frame_jobs (v3d, f, &fr, a->in_sync, a->out_sync);
      if (ret)
	return ret;
      p->rects++;
    }
  p->presents++;
  return 0;
}

int
v3d_present (struct v3d_dev *v3d, int f, struct drm_riscos_present *args)
{
  v3d_service (v3d);
  int ret = present (v3d, f, args);
  /* (0.42) kept for *V3DRender presents: which source, flags, and the
     first rectangles, as asked (before clipping), and the result */
  struct v3d_present *p = &v3d->present;
  struct v3d_present_log *l = &p->log[p->log_n % V3D_PRESENT_LOG];
  l->n = ++p->log_n;
  l->file = (uint32_t) f, l->handle = args->handle, l->flags = args->flags;
  l->width = args->width, l->height = args->height;
  l->rect_count = args->rect_count, l->result = (uint32_t) ret;
  const struct drm_riscos_present_rect *rr =
    (const struct drm_riscos_present_rect *) (uintptr_t) args->rects;
  for (uint32_t i = 0; i < V3D_PRESENT_LOG_RECTS; i++)
    if (i < args->rect_count && rr && args->rect_count <= DRM_RISCOS_PRESENT_MAX_RECTS)
      l->r[i] = rr[i];
    else
      l->r[i].width = l->r[i].height = 0;
  if (ret && ret != -V3D_ENOTTY)
    {
      v3d->present.refused++;
      v3d->present.last_error = (uint32_t) -ret;
    }
  return ret;
}
