# V3DRender's request interface

`V3DRender_Ioctl` (r0 = file, r1 = request, r2 -> structure) takes
Linux's request numbers and structures, so that Mesa's v3d driver and
libdrm work as they do on Linux with a small layer:

```c
int drmIoctl (int fd, unsigned long request, void *arg)
{
  int r;
  _swix (V3DRender_Ioctl, _INR (0, 2) | _OUT (0), fd, request, arg, &r);
  if (r < 0) { errno = -r; return -1; }
  return 0;
}
```

where `fd` is the file from `V3DRender_Open` (or `RISC3D_Open` r1). The
request number carries the structure's size: a shorter structure (older
Mesa) has the rest taken as zero; only the caller's length is written
back. The result is 0 or a Linux errno, negated; no RISC OS error is
raised for those.

## Requests

| Request | As Linux? | Notes |
|---|---|---|
| `DRM_IOCTL_V3D_GET_PARAM` | yes | identity registers; TFU, CSD, cache flush 1; perfmon, multisync, CPU queue, super pages 0; `GLOBAL_RESET_COUNTER` (resets so far) and `CONTEXT_RESET_COUNTER` (resets this file's jobs caused), which current Mesa uses for robustness |
| `DRM_IOCTL_V3D_CREATE_BO` | yes | `offset` = GPU address. Zeroed. |
| `DRM_IOCTL_V3D_MMAP_BO` | differs | `offset` is the BO's address: already mapped, readable and writable by the program. libdrm's `mmap (0, size, ..., fd, offset)` returns it as it is; `munmap` does nothing. |
| `DRM_IOCTL_V3D_GET_BO_OFFSET` | yes | |
| `DRM_IOCTL_V3D_WAIT_BO` | yes | `timeout_ns` is relative and counted down |
| `DRM_IOCTL_V3D_SUBMIT_CL` | yes | flag `FLUSH_CACHE`; extensions and `perfmon_id` refused |
| `DRM_IOCTL_V3D_SUBMIT_TFU` | yes | V3D 7.1's `v71.ioc` |
| `DRM_IOCTL_V3D_SUBMIT_CSD` | yes | followed by a cache clean |
| `DRM_IOCTL_GEM_CLOSE` | yes | the BO goes when the GPU has finished with it |
| `DRM_IOCTL_GET_CAP` | `DRM_CAP_SYNCOBJ` only | |
| `DRM_IOCTL_SYNCOBJ_CREATE`, `_DESTROY`, `_RESET`, `_SIGNAL` | yes | |
| `DRM_IOCTL_SYNCOBJ_WAIT` | yes | `timeout_nsec` is absolute on V3DRender's clock: `OS_ReadMonotonicTime * 10,000,000` ns; `INT64_MAX` for ever. `WAIT_FOR_SUBMIT` on a sync object with no fence waits until the timeout (jobs are submitted at once, so none will come). |
| `DRM_IOCTL_SYNCOBJ_HANDLE_TO_FD` | sync files only | `EXPORT_SYNC_FILE`: the "fd" is a number from 1. 256 at once; (0.66) those of programs that have gone are used again when no others are free |
| `DRM_IOCTL_SYNCOBJ_FD_TO_HANDLE` | sync files only | `IMPORT_SYNC_FILE` |
| `DRM_IOCTL_RISCOS_SYNC_FILE_WAIT` | RISC OS | for libsync's `sync_wait (fd, ms)`; ms -1 for ever |
| `DRM_IOCTL_RISCOS_SYNC_FILE_CLOSE` | RISC OS | for `close (fd)` on a sync file |
| performance monitors, `SUBMIT_CPU` | not yet | `-EINVAL` |

`V3DRender_Info` r4 is the most the buffer area may grow to, in bytes
(load option `Size <MB>` or `V3DRender$Size`; 1 GB by default since
0.39, 256 MB in 0.09-0.38). Since 0.39 the area is made in pieces of 128
MB as BOs need them (0.55: the first is 64 MB, and only it is kept; 0.43-0.54
kept the first two, 256 MB, from first use) (each BO fits in one piece, so a BO can be at most
128 MB), and pieces other than the first are given back when they are
empty and no program has the GPU open. `V3DRender$Size` is read at load
and again at first use. Since 0.35 the area is made when the GPU is first used:
before that, r4 is the size that will be asked for and r5 (in use) is 0. r8 points to the statistics, `struct v3d_stats` in
`core/v3d.h` (words, read only, added to at the end only), for tests.

The structures for the RISC OS requests are in `include/drm/drm.h`.

## Files

A file is a client: its BO handles and sync objects. `V3DRender_Close`
closes one; files opened by a Wimp task are closed when it ends
(Service_WimpCloseDown), and RISC3D closes its contexts' files.

## Through RISC3D

**The owner's rule: programs reach V3DRender only through RISC3D.** They
find it with `RISC3D_Info`, open it with `RISC3D_Open`, and send every
request to the ioctl SWI that RISC3D names. They never call V3DRender's
SWIs by number. riscos-mesa's libdrm layer does exactly this since
15 November 2026, and it has been checked on the Pi with no measurable
cost: 100 1080p ES 2.0 frames in 37 cs. V3DRender's own SWIs
(`V3DRender_Info`, `_Open`, `_Close`, `_Reset`, `_Debug`) are for its
own tools and test kits (V3DCheck, V3DJob, Replay) and for RISC3D.

RISC3D (0.02) lists V3DRender as a driver of the "DRM device" kind
(`RISC3D_Register` r4 bit 0, r5 = `V3DRender_Ioctl`, r6 -> "v3d").
Since 0.16, V3DRender's SWIs are in the allocated chunk &5AFC0
(`V3DRender_Ioctl` = &5AFC3), and it finds `RISC3D_Register` by name, so it
registers with RISC3D in either its provisional (&C3D00) or allocated
(&5AF80) chunk. Programs never see the change: they take the ioctl SWI
from `RISC3D_Info` r5.
Mesa's EGL can then:

1. `RISC3D_Info`: r3 non-zero, r4 bit 0 set: the driver is a DRM device,
   its ioctl SWI is r5, and Mesa's driver for it is named by r6 ("v3d").
2. `RISC3D_Open`: r1 is the file to give libdrm.
3. Run Mesa's v3d gallium driver on that file (as riscos-mesa-v3d does on
   the older module), with the layer above in place of libdrm's.
4. `RISC3D_Close` when the display is terminated.

## Frames the CPU reads back (0.11)

riscos-mesa reads every finished frame back from its BO into a sprite or
screen memory. Normal BOs are mapped non-cacheable for the CPU, so those
reads run at about 210-220 MB/s. Since 0.11 there are two ways round that.
Both are RISC OS only, in `include/drm/drm.h`.

**`DRM_RISCOS_BO_CPU_CACHED`** (`0x80000000`) in `drm_v3d_create_bo.flags`:

- The BO is mapped cacheable (write-back) for the CPU.
- V3DRender cleans its lines from the CPU's caches when a job that lists
  it is submitted.
- (0.66) Threads on other cores (MWC) may draw into it: with MWC loaded,
  buffers of any size are cleaned by address, which reaches every core.
  Before 0.66, buffers of 1 MB or more could miss another core's last writes.
- After such a job, it cleans and invalidates them (0.11-0.13: invalidated
  only) before the file's next request returns. So once a wait has seen the job finish, the CPU reads what the
  GPU wrote.
- Put the BO in the job's `bo_handles`, as Mesa does for every BO a job
  uses.

**`DRM_IOCTL_RISCOS_IMPORT_MEMORY`** (`'R'`, nr 2, `struct
drm_riscos_import_memory { __u64 address; __u32 size, handle, offset, flags;
}`; `flags` was `pad` in 0.11 and 0.12):

- Memory the program already has (a sprite, screen memory) becomes a BO.
  `address` and `size` must be multiples of 4 KB. It returns `handle` and
  `offset` (the GPU address).
- V3DRender looks up each page's physical address (OS_Memory 65) and maps
  them in the GPU's MMU. Nothing is copied or zeroed.
- `MMAP_BO` gives back the program's own address.
- (0.60) **Letting go waits for the GPU:** `GEM_CLOSE` of an imported BO,
  or closing the file, first waits (up to 2 s) for jobs still using it;
  (0.66) after that, the file's jobs are ended (as failed) before it returns. The
  program may then free the memory, or end and have RISC OS reuse its pages,
  at once (Linux pins such pages instead). `*V3DRender` counts these waits.
- The caches are kept as for a cached BO, unless `flags` has
  **`DRM_RISCOS_IMPORT_UNCACHED`** (1, since 0.13): the CPU doesn't cache
  this memory (screen memory, screen banks), so V3DRender does no cache
  maintenance for it. That saves a clean and an invalidate of every line
  of the frame on every job (8 MB at 1920x1080). Don't set it for memory
  the CPU caches (a sprite in the program's heap): the CPU would then read
  stale lines.
- **Promises (0.40)**, for memory the GPU only reads or only writes:
  - **`DRM_RISCOS_IMPORT_NO_CPU_WRITES`** (2): the CPU won't write this
    memory while it is imported (a texture or overlay source written
    before the import). It is cleaned from the CPU's cache once, at the
    import, and never again before a job.
  - **`DRM_RISCOS_IMPORT_NO_CPU_READS`** (4): the CPU won't read it while
    it is imported (a frame the GPU writes and the display shows). It is
    never invalidated after a job.
  - Both together: no cache maintenance after the import, as with
    `UNCACHED`, for memory the CPU does cache.
  - Breaking a promise gives stale data, not an error. `*V3DRender`'s
    cache line counts the maintenance not needed.
- Other `flags` bits are refused with `EINVAL`. 0.11 and 0.12 refuse any
  `flags` (as `pad`) with `EINVAL`, so a program can try the flag and,
  if refused, import again without it.
- `GEM_CLOSE` takes it out of the GPU's address space once no job uses it.
- **The memory must stay where it is until then:** the same logical and
  physical pages. It must also be mapped when the program calls V3DRender,
  because the cache maintenance is done by address in the program's
  context (application space included).
- V3DRender doesn't follow pages that RISC OS moves (Service_PagesUnsafe).
  Sprite areas, application space and screen memory don't move while in
  use.
- A `*V3DDump` lists imported BOs without their contents.

Mesa's v3d driver makes a render target from a GEM handle
(`resource_from_handle`, raster with a stride), so an imported sprite or
the screen can be drawn into directly.

## GPU time (0.13)

**`DRM_IOCTL_RISCOS_FILE_STATS`** (`'R'`, nr 3, read only, `struct
drm_riscos_file_stats { struct drm_riscos_queue_stats file[5], all[5]; }`,
each `{ __u64 busy_ns; __u32 jobs, pad; }`), as Linux's fdinfo engine
statistics:

- Per queue, in v3d_drm.h's order: bin, render, TFU, CSD, cache clean.
- `file`: the calling file's jobs that finished and their time on the GPU
  (from being put on it to its interrupt). `all`: everyone's since
  V3DRender started.
- The time comes from the ARM's generic timer (54 MHz on a Pi 4). Bin and
  render jobs of one frame overlap, so their times add up to more than the
  wall-clock time.
- `*V3DRender` shows everyone's, in ms.

A program that compares its GPU time with its frame time sees whether it
is waiting for the GPU or the GPU for it.

## Presenting a frame to the screen (0.31)

**`DRM_IOCTL_RISCOS_PRESENT`** (`'R'`, nr 4, write only,
`_IOC(_IOC_WRITE, 'R', 0x04, 56)`; 0.31-0.37's 48-byte form is still taken):
the GPU copies a program's finished frame (a BO) to the screen. This is
EGL's swap for a window on the RISC OS desktop.

```c
struct drm_riscos_present_rect { __s32 dst_x, dst_y, width, height, src_x, src_y; };
struct drm_riscos_present
{
  __u32 handle, format, flags;
  __u32 width, height;            /* the source's, pixels */
  __u32 uif_height_or_stride;
  __u32 rect_count, pad;          /* pad: 0 */
  __u64 rects;                    /* rect_count rectangles, at most 256 */
  __u32 in_sync, out_sync;        /* sync objects, 0: none */
  __u32 scaled_width, scaled_height; /* (0.38) with SCALE */
};
#define DRM_RISCOS_PRESENT_SRC_UIF     1u
#define DRM_RISCOS_PRESENT_VSYNC       2u
#define DRM_RISCOS_PRESENT_SRC_UIF_XOR 4u
#define DRM_RISCOS_PRESENT_SCALE       8u   /* (0.38) */
#define DRM_RISCOS_PRESENT_LINEAR     16u   /* (0.38) bilinear */
```

- **Rectangles:**
  - In screen pixels from the top left. Each has the source pixel it starts from.
  - Each is clipped to the screen and to the source. Parts outside either are left alone.
- **Source:** the BO `handle` and a `format`:
  - `DRM_FORMAT_ABGR8888` or `XBGR8888` (bytes R, G, B, A);
  - `ARGB8888` or `XRGB8888` (bytes B, G, R, A);
  - `RGB565` (R in the top 5 bits).
- **Source layout:**
  - Raster: `uif_height_or_stride` is bytes a row.
  - UIF, with `SRC_UIF`, or `SRC_UIF_XOR` for the XOR form: `uif_height_or_stride` is the padded height in pixels (Mesa's slice `padded_height`, a multiple of 8). It is given to the GPU in UIF blocks (8 rows). (0.37) A 32bpp UIF source is copied straight to the screen from its own tiles; only a rectangle's edges that don't start on a 64-pixel tile of the source (above and left of its first whole tile) are untiled into a raster staging buffer first. A rectangle from (0, 0) of the frame takes one pass. A 16bpp UIF source is untiled whole first, as before.
  - 32bpp UIF is checked against a model of the layout in the host test. 16bpp UIF (RGB565) follows the same rule, but no model checks it yet; the first Pi test will show whether it's right.
- **Scaling (0.38):** with `SCALE`, the frame is shown at `scaled_width` x `scaled_height` (1 to 65535 each).
  - The rectangles' `src_x`, `src_y` are then in the scaled frame, and they are clipped to it.
  - Each screen pixel takes the source at the pixel's centre in the scaled frame: nearest, or bilinear with `LINEAR` (`LINEAR` without `SCALE`: `-EINVAL`).
  - The source must be UIF (`SRC_UIF` or `SRC_UIF_XOR`), RGBA8 or RGB565, at most 4096x4096. The padding may be at most 15 UIF blocks (120 rows) past the height, and the XOR form needs a padded height of a whole number of 32 blocks (256 rows), as Mesa makes it.
  - Shown at its own size with nearest, it's an ordinary present.
  - Done by a compute job a rectangle: the GPU's texture unit samples the frame and its TMU writes the screen. A cache-clean job after the last rectangle carries `out_sync`.
  - (0.40) Or drawn, after `*V3DRender scale draw`: a bin job and a render job a rectangle, a quad textured from the frame, stored to the screen by the tile buffer. The pixels are the same. It isn't faster (800x500 at 1600x1000 on the owner's Pi 4: 3.6 ms bilinear, 3.5 nearest, against 3.5 and 3.3 computed: both wait on the texture unit), and it would share the render queue with the program's own drawing, so computing stays the default (`*V3DRender scale compute`).
  - On the owner's Pi 4: 800x500 shown at 1600x1000 takes 3.5 ms of GPU time bilinear, 3.3 ms nearest (unscaled 1600x1000: 2.3 ms).
  - The texture unit widens 5 and 6-bit channels by repeating their top bits (5-bit 3 reads as 24 of 255). Bilinear is within a step and 1/64 of the four texels' spread of the exact value.
  - Older V3DRenders refuse `SCALE` with `-EINVAL`, so a check (`rect_count` 0) with it tells whether it's offered.
- **Alpha:** always taken as 1. In 32bpp modes the top byte is written as FF.
- **R/B order (0.32):** the swap is done when loading as RGBA8, as the GPU can't swap a 3-channel format (BGR565). An RGB565 source going to a screen in the other order is first copied to the staging buffer, as a UIF one is.
- **Screen:** read afresh on each call:
  - the current mode (VDU variables);
  - the framestore (GraphicsV 9);
  - where the VDU writes now (VDU variable 148, so the bank OS_Byte 112 chose).
- **Screens taken:**
  - 32bpp TBGR or TRGB, with or without alpha;
  - 16bpp 5:6:5 (C64K) and 1:5:5:5 (C32K), TBGR or TRGB.
  - Any other screen (4K colours, 8bpp and below, 24bpp packed, YCbCr): `-EINVAL`.
- **Order:**
  - The jobs go on the calling program's render queue (scaled: its compute queue, then a cache clean; drawn, 0.40: its bin and render queues).
  - They run after the program's earlier jobs that used the source BO, and after `in_sync`.
  - `out_sync` is signalled when the last of them has finished.
  - When every rectangle is clipped away, nothing is drawn and `out_sync` is signalled at once.
- **Independent of desktop 2D.** `*V3DRender 2D` and RISC3D's switch don't affect it.
- **Return values:**
  - `rect_count` 0 checks the screen (and the source, if `handle` isn't 0) without drawing: 0 if a present would be taken.
  - `-EOPNOTSUPP`: `VSYNC` was set. V3DRender can't present on vertical sync without waiting, so it doesn't offer it.
  - `-EBUSY`: the CPU caches the screen just now. Copy it with the CPU this time.
  - `-EINVAL`: the screen, source, format, flags or a size isn't taken.
  - `-ENOENT`: no such BO.
  - `-ENOTTY`: not offered (an older V3DRender, or none). EGL falls back to its own copy.
- **Statistics:** `*V3DRender` shows presents, rectangles, jobs, UIF rectangles straight to the screen, UIF edges untiled, UIF frames untiled, scaled presents, checks and refusals.

## Memory layout (0.13)

As Linux, BOs of 1 MB or more get a 1 MB-aligned GPU address and BOs of
64 KB or more a 64 KB-aligned one (placed from the top of the area down;
smaller ones first fit from the bottom), and V3DRender asks for physical runs
aligned the same way. The GPU's MMU then uses 1 MB and 64 KB entries for
them (fewer TLB misses on big textures and frames). `*V3DRender` shows how
much is in each. Nothing changes for programs: `DRM_V3D_PARAM_SUPPORTS_SUPER_PAGES`
isn't read by Mesa.

## Freed pages kept for reuse (0.25)

Nothing changes in the requests. When a program closes a BO
(`DRM_IOCTL_GEM_CLOSE`, or the last job using it is released), its pages stay
claimed and mapped where they were, up to 16 MB. They stay only while a
program other than the desktop's 2D has the GPU open. The next
`DRM_IOCTL_V3D_CREATE_BO` of the same kind (cached for the CPU or not) that
fits in them uses them with no `OS_Memory` or `OS_DynamicArea` call. It is
zeroed as before, so a new BO still starts all zeroes, as on Linux.

- New places and imported memory are put clear of the kept pages where there
  is room, so the pool stays usable.
- If RISC OS can't give a CREATE_BO its pages, the kept pages are given back
  and the claim is tried once more.
- When the last program closes its file, the kept pages go back to RISC OS.
- `*V3DRender pool <MB>` sets the limit (0 keeps none). `*V3DRender` shows
  how much is kept, how many BOs were made and how many came wholly from kept
  pages, and the average time of a CREATE_BO (and of its zeroing).
- The statistics (`struct v3d_stats`, r8 of `V3DRender_Info`) gain
  `bo_creates, bo_from_pool, pages_reused, pages_claimed` (`__u32`) and
  `create_ns, zero_ns` (`__u64`) at the end.

## Z-layer complex overlays (0.29)

Reason 4 adds a `Z-layer complex overlays` line: on (the desktop mode is 32bpp
with the alpha flag, so BCMVideo's overlays are Z-Order, behind the desktop);
off but available (the current mode's alpha form is valid); off, needing
`framebuffer_ignore_alpha=0` and a restart; or off, needing a 16 million
colour desktop. V3DRender only reports it.

## Desktop 2D through RISC3D (0.28)

V3DRender registers with RISC3D flags bit 4 and answers driver reason 5:
r1 = -1 reads, 0 turns the desktop's 2D off, 1 on, 2 on without waiting;
r0 returns the state now. It is the same code as `*V3DRender 2D off|on|async`.
RISC3D's window uses it, and RISC3D calls it from a callback after
registration with the saved `RISC3D$2D`.

## No memory calls inside GraphicsV (0.26)

While V3DRender is handling a GraphicsV call (the desktop's copies and fills),
it claims and frees no RISC OS memory: each such call issues
Service_MemoryMoved to the Wimp in the middle of its redraw. Freed pages stay
kept, the binner's memory isn't topped up, and that work is done from a
transient callback, or at a program's next call into V3DRender. Nothing
changes for programs.

## After a hang (0.13)

As Linux (`drm_sched_resubmit_jobs`), only the job that hung is ended as
failed. Jobs then running on the other queues (for example the next
frame's bin job while a render job hangs) go back to the front of their
queues and run again from the start. `*V3DReset` still ends every job.

## The desktop's copies and fills (0.17)

Nothing changes in the requests. When the desktop's 2D work is on
(`*V3DRender 2D on`), V3DRender itself submits render jobs, from a file
of its own, for the desktop's copies and fills. A program's job may then
wait behind up to four of them (each a few hundred microseconds at most),
and their GPU time is in everyone's figures (`DRM_IOCTL_RISCOS_FILE_STATS`),
not the program's. The desktop's work never waits for a program's: while
a program has jobs queued or running, it is left to the CPU.

## DRM_IOCTL_RISCOS_RESERVE: a program's buffer memory, claimed ahead (0.49)

`_IOC(_IOC_READ | _IOC_WRITE, 'R', 0x05, 16)`, `struct drm_riscos_reserve { __u64 bytes; __u32 flags; __u32 ready_kb; }`. Through RISC3D's ioctl SWI as any other.
- `bytes`: how much buffer memory the program expects to make, in all. It replaces the file's last statement; 0 withdraws it; it ends when the file is closed.
- V3DRender keeps `bytes` less what the file's buffers already hold claimed ahead (added to other programs', at least `*V3DRender pool`'s reserve, at most half the buffer area). It fills it while no program is calling, and keeps freed pages while reserves want them.
- `flags`: `DRM_RISCOS_RESERVE_NOW` (1) claims it before returning (about 60 µs a page on a quiet desktop: 64 MB takes about a second), so a program's first buffers cost nothing. Other bits: -EINVAL.
- `ready_kb` (out): the KB claimed ahead now, for any program.
- Older V3DRender: an unknown request. Through RISC3D that reaches the program as ENOTTY (riscos-mesa, 0.46); straight from V3DRender_Ioctl it's -EINVAL. Treat both as "not offered": nothing else changes, so a program can always try it.

- **`DRM_RISCOS_RESERVE_KEEP_ONLY` (2, 0.51):** `bytes` only raises what's kept for the program when it frees buffers; nothing is claimed ahead for it, and NOW is ignored.
- **Without any RESERVE (0.51):** a program's freed pages are kept up to the most its buffers have held, while it has the GPU open (no more than a quarter of the RAM in all).

## DRM_IOCTL_RISCOS_FENCES: fences a program reads without a SWI (0.59)

`_IOC (_IOC_READ | _IOC_WRITE, 'R', 0x06, 40)`, `struct drm_riscos_fences` in `include/drm/drm.h`. Asked for once; the answer gives the area's address and this file's tables:

| field | value |
|---|---|
| `base` | the area "V3DRender fences": an ordinary dynamic area, user mode may only read it, any task, any core. Its address doesn't change while V3DRender is loaded. |
| `done_offset` | 64: `u32 done[8]`, the last job finished on each queue (0 bin, 1 render, 2 TFU, 3 compute, 4 cache clean) |
| `syncobj_offset`, `syncobj_count` | 256 entries of 8 bytes, by syncobj handle: `u32 seq, u32 info` (info bit 31 `DRM_RISCOS_FENCE_HAS`: has a fence; bits 0–2: its queue) |
| `bo_offset`, `bo_count`, `bo_stride` | 4,096 entries of 32 bytes, by BO handle: `u32 last[5]`, the last job on each queue to use the BO (0: none) |
| `version` | 1 |

- **Done:** a syncobj with a fence is done if `seq == 0` or `(int32_t) (done[q] - seq) >= 0`; a BO is idle if each `last[q]` is 0 or done that way. Read the entry, then (after a DMB) `done[]`.
- **No entry** (no fence, or a handle at or above the counts): ask with the usual request.
- **When they're written:** a syncobj entry as one 64-bit store (STRD), before the request that changed it returns (SUBMIT_* for its `out_sync`, create, reset, signal, import, destroy). A BO entry as each job that lists it is submitted; zeroed when its handle is closed. `done[]` from the interrupt as jobs finish.
- **Cache work first:** a job that used a BO the CPU caches and reads (`DRM_RISCOS_BO_CPU_CACHED`, or an import outside the application slot) holds its queue's `done[]` until V3DRender has invalidated it, by address so every core's caches see it, from a callback soon after the interrupt.
- **The application slot (below &20000000):** memory imported from there is invalidated only in the program's own requests, when it is the task running (0.59: not when another task's context calls, such as MWC's probe). So a program with such an import must keep asking with requests; riscos-mesa checks this when it imports.
- A closed file's tables are zeroed. An internal file gets -EINVAL; if RISC OS won't give the area (or more of it), -ENOMEM. Through RISC3D on an older V3DRender: -ENOTTY.
- `*V3DRender requests` shows "Published fences: N files; done[] held for cache work N times, buffers invalidated for every core N".

## Waits that let other threads run: OS_UpCall 6 (0.52)

With `*V3DRender sleep on` or RISC3D reason 8 key `sleep` = 1 (0.53; off by default), SYNCOBJ_WAIT, WAIT_BO and the sync-file wait (`'R'` SYNC_FILE_WAIT) make `OS_UpCall 6` (UpCall_Sleep) when the work isn't done:
- **(0.56) Made at every such wait, sleep on or off:** r2 = &52443356 ("V3DR") marks it as V3DRender's GPU wait; r3 = 1 if a claim ends the request with EINTR (sleep on), 0 if V3DRender then simply carries on waiting (sleep off). MWC may serve forwarded SWIs inside it; UnixLib may claim it for its own threads.
- **The UpCall:** r0 = 6, r1 = a poll word, from SVC mode with interrupts on. Never from GraphicsV, a callback or an interrupt.
  - The word is the wait's own (0.53: one of 32 per V3DRender file; 0.52 had one per file, which a second thread's wait could clear before a parked thread saw it). It is in V3DRender's RMA, word-aligned, and valid while the file is open.
  - V3DRender sets it to 1 when any job finishes while the file waits, when the wait's deadline passes (within 5 cs), and when the file closes. On setting it from the interrupt it calls `OS_SetCallBack`.
  - V3DRender clears it itself, at the start of each wait. A handler mustn't.
- **Claimed (r0 = 0 on return):** if the work is done by then, the request succeeds. Otherwise it ends with -EINTR (r0 = -4 from V3DRender_Ioctl, passed through by RISC3D), and the program asks again with the same arguments:
  - SYNCOBJ_WAIT: the deadline is absolute.
  - WAIT_BO: `timeout_ns` is counted down on return.
  - The sync-file wait: `timeout_ms` is counted down after EINTR.
  - libdrm in riscos-mesa 20.3.5-27test11 and later asks again on EINTR and EAGAIN.
- **Not claimed:** the wait goes on as before (WFI until the next interrupt).
- **RISC3D reason 8 key `sleep` (0.53):** label "Let other threads run during GPU waits", unit "", minimum 0, maximum 1 (a tick box), -1 the default (off).
- **(0.58) A wait inside another's UpCall:** if MWC (or anything) makes a V3DRender wait on the same file while a wait of that file is inside its UpCall 6, and the work isn't done, it ends at once with EINTR, so it can't hold the outer wait. libdrm asks again.
- **Never sleep:** V3DRender's own waits (PRESENT's slots, job slots, closing, the desktop's 2D). They are mid-operation.

## RISC3D: YUV presents (0.64, the YUV design of 21 Dec 2026)

A present (reason 9) whose `format` is NV12 (`'NV12'`, 0x3231564E) shows a decoder's frame. The block is 72 bytes:
- word 16, `plane1`: the CbCr plane's offset from the buffer's start;
- word 17, `plane2`: 0.

`pitch` is the bytes a row of both planes. `pitch2` is 0, or the same as `pitch`.

**How it works:** the TFU converts the frame to RGBA8888 in a UIF scratch buffer of the file's (kept, and grown when needed). Then the ordinary UIF present shows it: a copy, or the compute scaler with `SCALE` (and bilinear). The present's jobs follow the TFU job through the scratch buffer, so the CPU never waits. The fence (flag 16), IN_FENCE, `in_sync`/`out_sync`, the probe and -ESTALE work as for RGB presents.

- **Colour flags:**

| Flags | TFU type | Conversion |
|---|---|---|
| none | 40 | BT.601, video range (16–235) |
| 64 (`BT709`) | 39 | BT.709, video range |
| 128 (`FULL_RANGE`) | 41 | BT.601, full range |
| 64 \| 128 | | -EOPNOTSUPP |

- **The TFU's YUV values aren't published.** TFUProbe (in the kit) found them on the Pi, checking every pixel: ICFG input format 3 means two planes (Y, then interleaved CbCr).
  - No format or type reads three planes, so **I420 (`'YU12'`) gives -EINVAL**.
  - No type converts BT.709 full range.
- **-EINVAL:**
  - a block shorter than 72 bytes;
  - a layout other than linear (SAND is reserved, as layout 10);
  - a size of 0 or over 4096;
  - an odd pitch, or a pitch smaller than the width;
  - a plane outside the buffer;
  - a plane or the buffer not 16-byte aligned.
- **A frame of odd size is taken.** The CbCr plane then has ceil(h/2) rows.
- **(0.65) A picture narrower than its pitch** (a decoder's padded rows, such as 426 wide with 448-byte rows) is converted `pitch` pixels wide and shown at its width. The TFU's two-plane input steps its rows by the width it converts, and ignores its stride register; 0.64 converted only `width` pixels a row, so such pictures came out wrong. `pitch` is at most 4096.
- **(0.65) SAND128 (layout 10) stays -EINVAL.** The TFU's input format 1 reads 128-byte columns (IIS the column height), but with each 32-byte chunk byte-reversed. ICFG bits 16–17 only swap bytes within each 32-bit word. So the HEVC block's frames, in plain order, can't be converted by the TFU alone.
- **Caps:** `formats` bit 6 (0x5F); `present_flags` 0xFE (64 and 128 added).
- **Measured on the Pi 4:**
  - A 1920×1080 frame takes 6 ms to the screen, convert and copy, waited for each time.
  - The three conversions are within 1 of the CPU's on every pixel.
- The statistics (V3DRender_Info r8) count YUV presents.

## RISC3D: IN_FENCE and reason 15, CPURead (0.63, RISC3D 0.18)

From `2026-12-20-risc3d-in-fence-settled-cpuread-0.18.md`. V3DRender registers with flags bit 10 (flags 2041).

- **Fences are GPU-wide.** A fence is `queue << 29 | job & 0x1FFFFFFF`, and job numbers are the GPU's, one counter per queue, not a file's. So any file can wait on any file's fence (reason 12), or present after it (IN_FENCE). A fence for a job not yet given out is -EINVAL.
- **Present flag 32, `IN_FENCE`:** `in_sync` (word 12) is then a fence, not a sync object.
  - Every job of the present depends on it on the GPU: the scheduler holds them until the fence's queue reaches it, whichever queue that is. The module doesn't wait, and never gives -EBUSY for it.
  - Fence 0: nothing to wait for.
  - A fence whose job a reset lost (the last lost on its queue): -EIO, and nothing is presented.
- **Reason 15, CPURead:** r1 file, r2 address, r3 length → r0 = 0, or -EFAULT (-14; -EINVAL in 0.63) if any page of the range isn't mapped in the caller's context (OS_Memory 65), or the range wraps.
  - It cleans and invalidates the range by address. That reaches every core's caches, MWC workers' included; the whole-cache operation would be this core's only.
  - It's for bytes the GPU wrote that the CPU is about to read, after a wait has seen the fence pass.
- **Reason 12, wait (fixed in 0.63):** like every request of the file, it now invalidates the file's cached and imported buffers that jobs wrote before it returns. 0.62 left them to the file's next request.
- **Caps:** present_flags 0x3E (32 added); features 0x1BE: bit 7 IN_FENCE and GPU-wide fences, bit 8 CPURead.

## RISC3D reasons 12–14: wait, caps and release; present's new flags (0.62, RISC3D 0.17)

RISC3D 0.17 (`2026-12-20-risc3d-0.17-unified-spec.md`) adds `RISC3D_Wait` (&5AF8D), `RISC3D_GPUCaps` (&5AF8E) and `RISC3D_Release` (&5AF8F), so a program presents, waits and frees memory through RISC3D alone. V3DRender registers with flags bit 9 (flags 1017). As for 9–11, r1 is the file, and the result is 0 or a negative Linux errno in r0, with V clear.

| r0 | Reason | In | Out |
|---|---|---|---|
| 12 | wait | r2 = fence (from a present), r3 = timeout in cs (0 polls, -1 for ever) | r0: 0, -ETIMEDOUT (110), -EIO (a reset lost the job), -EINVAL (no such queue, not a file) |
| 13 | caps | r1 = file or 0, r2 → buffer, r3 = size | r0 = 0; r2 (and r3) = bytes filled |
| 14 | release | r2 = a handle from reason 11 | r0: 0, or -EINVAL (no such handle) |

- **The fence** (present word 15, with flag 16): the present's last job, `queue << 29 | (job number & 0x1FFFFFFF)`. The queue is render (1) or the cache clean (4), so a fence is never 0. 0 means nothing was drawn (a probe, or every rectangle clipped away).
  - Reason 12 compares the 29 bits wrapping against the queue's last finished job, as V3DRender's own waits do.
  - It waits as `SYNCOBJ_WAIT` does, with the same OS_UpCall 6 marking. A claimed UpCall doesn't end it with EINTR: it carries on until done or the timeout.
  - The one exception is a wait made inside another wait's UpCall 6 (MWC serving a forwarded SWI there). It can't block without risking a deadlock, so it gives -EINTR (4) at once, as since 0.58; the caller asks again.
  - A GPU reset completes a lost job's fence, so a wait never hangs. If the fence's own job was lost (the last one lost on its queue), the wait gives -EIO (5).
- **Present word 7, flags:** 1 vsync (-EOPNOTSUPP), 2 scale, 4 bilinear, 8 `CPU_WROTE`, 16 `FENCE`.
  - `CPU_WROTE` is accepted and changes nothing: V3DRender cleans a CPU-cached source at every present, flag or not. (0.66) Once a present, and only the rows and columns its rectangles read; a tiled source whole.
- **A probe** (`handle` 0 and `rect_count` 0) ignores format, layout, pitch and size.
- **-ESTALE (116):** each file remembers the screen it last presented to or probed: the framestore's physical address, the bank, the size, the pixel format and the line length.
  - A drawing present (`rect_count` > 0) to another screen gives -ESTALE once and notes the new one, so the next present draws.
  - A probe only notes it. `*V3DRender requests` counts both stale presents and waits.
- **Reason 13's `struct r3d_gpu_caps`** (40 bytes, whole words only, never past the buffer; no file needed, and the GPU isn't touched):

| Offset | Field | V3DRender |
|---|---|---|
| 0 | size | 40 (or the whole words that fit) |
| 4 | layouts | 0x7: linear, UIF, UIF XOR |
| 8 | formats | 0x1F: all five |
| 12 | present_flags | 0x1E: scale, bilinear, CPU_WROTE, FENCE |
| 16 | align_x, align_y | 1, 1 |
| 20 | src_rows | 1 |
| 24 | src_pitch_align | 1 |
| 28 | page | 4096 |
| 32 | features | 0x3E: sync objects, FENCE + Wait, Import + Release, -ESTALE, -EBUSY |
| 36 | max_rects | 256 |

- Reason 14 is `GEM_CLOSE`: it waits for jobs still using the memory first (0.60).

## RISC3D reasons 9–11: present, reserve and import (0.61, RISC3D 0.16)

RISC3D 0.16's `RISC3D_Present` (&5AF8A), `RISC3D_Reserve` (&5AF8B) and `RISC3D_Import` (&5AF8C) call the driver behind a program's RISC3D context with these reasons. V3DRender registers with flags bit 8 (flags 505). Each reason runs the same code as the 'R' ioctl beside it, in the program's own context. r1 is the file as V3DRender_Open gave it. The result is a negative errno (or 0) in r0, with V clear.

| r0 | Reason | In | Out | Same as |
|---|---|---|---|---|
| 9 | present | r2 → `struct r3d_present` (RISC3D's `lib/r3d_gpu.h`, 64 bytes) | r0 | 'R' 4 |
| 10 | reserve | r2 = bytes, r3 = flags (1 now, 2 keep only) | r0; r1 = KB claimed ahead now | 'R' 5 |
| 11 | import | r2 = address, r3 = size (both page-aligned), r4 = flags (1 uncached, 2 no CPU writes, 4 no CPU reads) | r0; r1 = handle, r2 = GPU address | 'R' 2 |

- **The present block, word by word:**
  - 0 `size`: at least 48; fields past it are taken as 0.
  - 1 `handle`, 2 `format` (the five fourccs).
  - 3 `layout`: 0 linear, 1 UIF, 2 UIF XOR (the 'R' 4 flags `SRC_UIF` and `SRC_UIF_XOR`).
  - 4 `pitch`: bytes a row (linear), or the padded height in pixels (UIF).
  - 5–6 the source's `width` and `height`.
  - 7 `flags`: 1 vsync, 2 scale, 4 bilinear; (0.62) 8 CPU_WROTE, 16 FENCE.
  - 8–9 the scaled size.
  - 10 `rect_count`, 11 `rects`.
  - 12 `in_sync`, 13 `out_sync`.
  - 14 `pitch2`: must be 0.
  - 15 `fence`: an output. V3DRender writes 0 there, if `size` covers it, unless flag 16 asks for one (0.62); it always signals `out_sync`.
- **-EINVAL:** a layout above 2, flags other than 1/2/4 (1–16 from 0.62), `pitch2` not 0, `size` below 48, an unknown format, bilinear without scale, scale from a linear source, more than 256 rectangles, a file that isn't one.
- **-EOPNOTSUPP:** vsync. **-EBUSY:** the CPU caches the screen just now.
- `out_sync`'s queue is the same as for 'R' 4: render (unscaled, drawn scale) or the cache clean (scaled by compute).

## RISC3D reason 8: settings (0.51, RISC3D 0.14's shape)

V3DRender registers with flags bit 7 and answers driver reason 8, a list of named settings that RISC3D 0.14's Configure page shows and saves (`RISC3D$V3DRender$<key>` in Choices:RISC3D.Settings), applied at registration. All values are signed 32-bit integers; -1 means "not set: the driver's default".
- **r1 = 0, describe setting r2** (0, 1, ...):
  - r0 → key, r1 → label, r2 → unit (static strings);
  - r3 = minimum, r4 = maximum;
  - r5 = the value set (-1 if not), r6 = the value in use.
  - Past the last: r0 = 0.
- **r1 = 1, set:** r2 → key, r3 = value (-1: the default again). Out: r0 = the value in use. Errors: &823E10 for an unknown key, &823E11 for a value outside the range.
- **V3DRender's settings:**
  - `keep`, "Memory kept for programs", MB, 0 to the buffer area's size: freed buffers' pages kept for programs' next ones.
  - `ahead`, "Memory claimed ahead", MB, 0 (none) to the area's size: claimed while no program is calling.
  - Defaults by RAM: more than 1.5 GB, 32 and 32; else 16 and 8.
- A setting made before the GPU's first use stands. `*V3DRender pool <MB> [reserve <MB>]` sets the same values.
- These are the machine's floor. Each program also has its freed memory kept up to its own peak while it runs, and RESERVE can ask for more.

## RISC3D reason 7: the GPU's performance counters (0.45)

V3DRender registers with RISC3D flags bit 6 and answers driver reason 7 (RISC3D's `RISC3D_Counters`, &5AF88). V3D 4.2 has 87 events (numbered as Linux's `v3d_perfmon.c`) and 32 counters.
- **r1 = 0, list:** r2 = an event number → r0 → its name, r1 → its description (static, 0-terminated). An error (&823E0E) past the last (86), so a caller can count them.
- **r1 = 1, select:** r2 → r3 words, the event numbers (r3 ≤ 32; 0 stops). An error (&823E0F) for more than 32 or an unknown event, and then nothing is counting. One selection for everyone: the last select wins. Counted for every job, whoever runs it, from the select until the next select or until the selecting task ends (Service_WimpCloseDown with r0 = 0). Takes the GPU into use if it isn't yet.
- **r1 = 2, read:** r2 → a buffer, r3 = its size; V3DRender writes up to 400 bytes and returns 400 in r3:
  `{ u32 count; u32 events[32]; u32 task; u64 now_ns; u64 values[32]; }` (task: the selecting task, 0 for `*V3DRender counters`; now_ns: the generic timer's; values: since the select).
- The hardware counters are 32 bits; V3DRender adds their differences into 64-bit totals on every call into it and every read, and samples before a reset, so totals don't wrap. With nothing selected, nothing is read or programmed.
- **Reading the QPU counters** (measured on a Pi 4, 0.46 and 0.47): 14, 15 and 16 are totals over all 8 QPUs, one count an instruction issued (a 12-instruction compute thread counts about 15). A QPU issues one instruction every 4 cycles, so their ceiling is **2 × the cycle count** (32); 0.46's note said 8 ×, which was wrong. Compute threads aren't in 14; 86 counts the GPU's own cycles while compute runs. 13 (idle) counts only while the QPUs have work.
- `*V3DRender counters <event> ...` selects too (no owning task), `*V3DRender counters` lists the totals by name, `*V3DRender counters off` stops.

## RISC3D reason 6: statistics, for !GPUTop (0.44)

V3DRender registers with RISC3D flags bit 5 and answers driver reason 6, which RISC3D 0.12's `RISC3D_Statistics` (&5AF87) passes on: r1 → a buffer (zeroed by RISC3D), r2 = its size; V3DRender fills `struct r3d_stats` (RISC3D's `r3d_stats.h`, kept in `riscos/r3d_stats.h`) as far as it fits and returns the size the whole block needs in r2 (288 bytes plus 56 a client).
- `flags` &FF: memory, clocks, temperature, clients, presents, desktop 2D, resets and the ARM's clock. Temperature and the ARM's clock are left out if the firmware doesn't answer.
- Engines 0-4: "bin", "render", "TFU", "compute", "cache", each with jobs finished and their time on the GPU (as FILE_STATS's `all[]`).
- `now_ns` is the generic timer's; `mem_used` the buffer pages in use; `mem_limit` the area's most (Info r4); the clocks in MHz (the ARM's as measured); `temp_mc` in thousandths of a degree.
- Clients: each open file but the desktop 2D's and PRESENT's own: Wimp task handle, task name, jobs and GPU time over all queues, and its buffers' memory (not imported ones).
- Counters are read with interrupts off; nothing waits for the GPU or claims memory. Every count only goes up: a monitor takes two samples and divides by `now_ns`'s difference.

## RISC3D reason 4: hardware (0.20)

V3DRender registers with RISC3D with flags 9: bit 0 marks a DRM device,
and bit 3 means it answers reason 4. For reason 4, r1 points to a buffer
and r2 is its size. On exit r2 is the size needed, including the
terminating 0; the text is cut to fit. Each line is `label TAB value` and
ends with LF. The lines are GPU, Clock, GPU memory, Largest image and
Desktop 2D. Programs read it through `RISC3D_Describe` (RISC3D 0.09).
