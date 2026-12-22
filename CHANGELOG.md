# Changelog

## 0.66: the review of 0.65 fixed: frames drawn on another core, presents cleaned once, waits, and programs that end badly (22 December 2026)

- **Why:** a code and performance review of 0.65 (22 December). The owner asked for its fixes.
- **Cache work:**
  - **Frames drawn by a thread on another core (MWC) are shown right.** Buffers of 1 MB or more were cleaned with the whole-cache operation, which reaches this core's cache and the shared one, not another core's. What a worker had just drawn could still be in its own cache, so the GPU read old pixels. While MWC is loaded, big buffers are now cleaned and invalidated by address, which reaches every core. Without MWC, the whole-cache operation stays.
  - **A present cleans its source once,** and only the part its rectangles read. 0.31–0.65 cleaned the whole buffer again for every rectangle. A tiled source, or an RGB565 one that has to be swapped, is still cleaned whole, once.
  - **A buffer a job only reads isn't invalidated after it** (a present's source, the TFU's inputs).
  - **New command: `*V3DRender cache auto|whole|address`,** to compare the two ways. `*V3DRender` shows which is in use, and how much presents cleaned.
- **Waits:** an interrupt between the look at the GPU and the processor's sleep is no longer slept through, until the next one up to 10 ms later.
- **Programs that end badly:**
  - **Imported memory** let go of while a job still used it after 2 s (a job may run for 5) was given back with the GPU still using it. That program's jobs are now ended first; other programs' run on.
  - **Sync files** a program didn't close are used again when no others are free. After 256, every export failed until V3DRender was loaded again.
  - **A program killed inside a GPU wait** no longer leaves the next one in its slot with every wait ended at once.
- **Mode changes:** presents already asked for are finished before the mode changes. If they don't finish in a second, those not started aren't run.
- **Smaller ones:**
  - a present after a scaled one waits for its cache clean too;
  - a submit with every job in use no longer fails if they all finish while it waits;
  - a page RISC OS gives no address for is refused, not mapped to address 0;
  - an import reads its pages' addresses last, after anything that could move them;
  - unloading resets a GPU still at work before giving its memory back;
  - a YUV present finds that the screen can't be drawn to before converting, not after, and survives the program closing its scratch buffer;
  - only one callback is ever outstanding.
- **Kit 68:** kit 67's tests, loading 0.66, and **CacheTest** (`Cache`): what presents cost with a CPU-cached source, frames drawn on another core read back from the screen, and 2,000 waits. It runs with older V3DRenders too.
- **Tests:** host 11,451 (5,649 new, among them one for each finding the model can show), emulator 593,802, all passed. Module md5 41e0711271f73d947e91bd61c4c02e70.
- **Pi 4** (MWC loaded, RISC3D release 0.47), CacheTest with the installed 0.64 and then 0.66:

| | 0.64 | 0.66 |
|---|---|---|
| 40 frames drawn on another core | 40 had wrong pixels | none |
| One 64×64 rectangle, to the end of the wait | 159 µs | 46 µs |
| 64 rectangles of 32×16 | 3,388 µs | 355 µs |
| — cache work in it | 3,136 µs | 29 µs |
| A whole 1920×1080 frame | 3,246 µs | 3,360 µs |
| — cache work in it | 111 µs | 305 µs |

  - **The cost:** with MWC loaded, cleaning a whole big buffer takes about 0.2 ms more, because it has to be done by address. A program whose own GPU jobs use a big cached buffer pays that for each job.
  - V3DJob and YUVTest passed. V3DJob's test 12 (1 MB entries) failed in the first run, straight after CacheTest, where its buffer came from kept pages; it passed on 0.64 and on 0.66 loaded afresh.
  - **Not tried on the Pi:** a mode change with presents waiting, ending a program's jobs, and the killed program. The model tests cover those.
  - The installed 0.64 was loaded back afterwards, with 2D on.

## 0.65: NV12 pictures narrower than their pitch fixed; SAND128 probed and left refused (21 December 2026)

- **Why:** ReelHWAccel showed NV12 frames from the Pi's VideoCore through 0.64. A 426×240 picture (Y and CbCr rows 448 bytes apart) came out about 123 out on average (`ReelHWAccel/handoffs/2026-12-21-reelhwaccel-to-v3drender-pi-gpu-way-works-odd-width-sand-answer.md`).
- **The cause, found with TFUProbe's new NV12 map** (each Y byte names its place) **on the Pi:**
  - the TFU's two-plane input (format 3) ignores IIS, and steps its rows by the width it converts;
  - exact whenever pitch = width, wrong for any picture narrower than its pitch;
  - 0.64's YUVTest never checked such a picture's pixels (its 321×181 case only checked the result).
- **0.65:** a YUV present converts `pitch` pixels a row (IOS), into a scratch buffer as wide, and shows the picture's width from it.
  - It costs a few per cent more TFU work, only for padded pictures.
  - A pitch over 4096 gives -EINVAL.
- **SAND128 (layout 10), asked for by ReelHWAccel for the Pi 4 HEVC block's frames, was probed and is still refused:**
  - **What works:** TFU input format 1 reads 128-byte columns, with IIS the column height and ICA the CbCr rows. Rows, columns, heights up to 1632, the CbCr gap, 1920×1080 and any base alignment down to 128 bytes are all right.
  - **The problem:** each 32-byte chunk is read byte-reversed. ICFG bits 16–17 only swap bytes inside each 32-bit word; no bit found reorders the eight words.
  - **The HEVC block's frames are in plain order** (ReelHWAccel's `hevcdec_conv.c`, checked against FFmpeg), so the TFU alone can't convert them.
  - A build taking layout 10 failed YUVTest on the Pi and wasn't delivered.
  - **Options for later:** a QPU compute pass reading SAND directly, or one that re-orders the chunks before the TFU. ReelHWAccel confirms hevcdec can write nothing but SAND.
- **Kit 67:**
  - kit 66's tests, loading 0.65;
  - **YUVTest** adds a 426×240 picture with rows 1920 apart, checked on every pixel for the three conversions;
  - **TFUProbe** gains SAND (`-S` with `-ch`, `-co`, `-sw`, `-sh`, `-so`, `-V`), byte maps (`-M`, with `-nw`, `-np` for NV12), single layouts (`-L`) and extra ICFG/IOA bits (`-X`, `-O`).
- **Tests:**
  - **New emulator checks:** a 426-wide picture with pitch 640 gives a TFU job 640 wide; layout 10 gives -EINVAL; a pitch over 4096 gives -EINVAL.
  - **Totals:** host 5,802, emulator 588,395, all passed. Module md5 040d8b5dec8219008ec0188912c551ea.
- **Pi 4,** with RISC3D 0.19 (release 0.47, V3DRender 0.64 installed):
  - **Before:** YUVTest's new check failed on 0.64 (57,541 of 57,600 pixels wrong).
  - **With 0.65:** every check passed. All three conversions of the 426-wide picture were within 1 on all 57,600 pixels; 1080p frames took 6 ms; 0 MMU errors.
  - **ReelHWAccel's own HWVTest 0.1.23** (`-N -P 0x0`, `ReelHWAccel$GPUAnyWidth` set) on the 426×240 clip: 30 pictures by the GPU, 0.6 ms each. On the screen they were a mean 0.10 out against the ARM's conversion; every picture is as FFmpeg's.
  - **Afterwards:** the installed 0.64 was loaded back, with 2D on.

## 0.64: YUV presents (NV12, converted by the TFU); CPURead's -EFAULT (21 December 2026)

- **Why:** RISC3D's YUV video design (`2026-12-21-risc3d-yuv-video-gpu-design-proposal.md`, agreed with EtnaRender, riscos-mesa and V3DRender, with the last points in `…-yuv-design-last-points.md`): a present whose source is a decoder's YUV frame, converted and shown on the GPU. The owner said go on 21 Dec.
- **The TFU's YUV registers aren't published.** Linux and Mesa only pass ICFG and the coefficient registers through. A new kit tool, TFUProbe, tried the input types and formats on the Pi against a test image of known colours, checking every pixel. Results:
  - **ICFG input format 3:** two planes (Y, then interleaved CbCr: NV12).
  - **Type 40:** BT.601 video range. **Type 39:** BT.709 video range. **Type 41:** BT.601 full range.
  - **Types 39 and 40 with format 0 (raster)** convert, but take the chroma from the Y plane.
  - **No format or type reads three planes (I420),** and none converts BT.709 full range.
  - **Side effect:** some of the formats tried read past the test buffer: 63 GPU MMU errors, all recovered, with no timeouts or resets.
- **0.64:**
  - **Reason 9 takes NV12** (`'NV12'`) with a 72-byte block. Word 16 is the CbCr plane's offset, word 17 is 0. `pitch` covers both planes.
    - The TFU converts the frame into a UIF RGBA8888 scratch buffer of the file's, kept and grown as needed and freed with the file.
    - The ordinary UIF present then copies or scales it. Its jobs follow the TFU job through the scratch buffer (implicit dependencies), so the CPU doesn't wait.
    - Flags 64 (BT.709) and 128 (full range) pick the type; both together give -EOPNOTSUPP.
    - Fence, IN_FENCE (the TFU job takes it too), sync objects, the probe and -ESTALE work as for RGB.
  - **Refused with -EINVAL:** I420 (`'YU12'`); a block under 72 bytes; a tiled layout; an odd pitch or one below the width; a plane outside the buffer or not 16-byte aligned; a size of 0 or over 4096.
  - **Caps:** formats 0x5F (bit 6, NV12); present_flags 0xFE.
  - **Reason 15 (CPURead)** gives -EFAULT (-14) for a range that isn't mapped, or wraps, as RISC3D's spec says (0.63 gave -EINVAL).
  - The statistics count YUV presents.
- **Kit 66:**
  - kit 65's tests, loading 0.64;
  - **YUV:** YUVTest, NV12 through RISC3D_Present on the screen;
  - **TFUProbe.**
  - build.sh builds both new programs.
- **Tests:**
  - **New emulator checks:**
    - the TFU job's ICFG for each colour flag (format 3, types 40/39/41), its CbCr address and size;
    - BT.709 full range -EOPNOTSUPP;
    - I420, a 64-byte block, a plane outside, an odd pitch, a tiled layout, a misaligned plane: all -EINVAL;
    - a check with no rectangles submits no TFU job;
    - the caps;
    - CPURead's -EFAULT.
  - **Totals:** host 5,802, emulator 588,066, all passed. check-pic: 470 GOT entries, 467 moved. Module md5 8ee41bad8658780a51101dc5178e6fce. Kit 66 md5 cc73a19941f92053dbf1b58e9030b4f1.
- **Pi 4**, with RISC3D 0.17 (release 0.46) installed, and this module loaded from `$.Test.V64`. YUVTest passed every check:
  - **Caps:** formats &5F, present flags &FE.
  - **A 1920×1080 NV12 frame,** imported from the program's memory: 320×180 rectangles of it, for BT.601 video, BT.709 video and BT.601 full range, were each within 1 of the CPU's conversion on all 57,600 pixels.
  - **The refusals:** I420 -22, BT.709 full -95, a 64-byte block -22, a plane outside -22; a check gave 0.
  - **Others:** scaled 1920×1080 → 640×360 bilinear: 0. A 321×181 frame: 0.
  - **Speed:** 30 whole 1080p frames, each waited for, took 19 cs, **6 ms a frame**.
  - **GPU errors:** 0 MMU errors, timeouts and resets.
  - **Afterwards:** the installed 0.62 was loaded back from `!RISC3D.GPU`, with 2D on.
- **Not yet:**
  - the convert (reason 16, RISC3D 0.19);
  - SAND (layout 10), when ReelHWAccel says its frames use it;
  - BT.709 full range through the coefficient registers.

## 0.63: IN_FENCE, RISC3D_CPURead (reason 15), and RISC3D_Wait invalidating as every wait does (20 December 2026)

- **Why:** Strada asked to present a frame that Mesa's render is still drawing without waiting for it on the CPU. RISC3D settled how (`2026-12-20-risc3d-in-fence-settled-cpuread-0.18.md`):
  - a present flag `IN_FENCE` (32), carrying a fence in `in_sync`;
  - fences good from any file on the GPU;
  - a new call for the CPU reading what the GPU wrote, `RISC3D_CPURead` (RISC3D 0.18, driver reason 15, flags bit 10).
- **0.63:**
  - Registers with flags 2041 (bit 10 added).
  - **Fences are GPU-wide,** as they already were: job numbers are the GPU's, one counter per queue. A fence for a job not yet given out is now -EINVAL, in both reason 12 and IN_FENCE.
  - **Reason 9, flag 32 (`IN_FENCE`):** `in_sync` is a fence. Every job of the present depends on it on the GPU, through the scheduler's dependencies (a new `in_fence` in the device, added to each job's deps alongside its sync object's). It works whichever queue the fence is on. The module doesn't wait, and never gives -EBUSY for it.
    - Fence 0: nothing to wait for.
    - A fence a reset lost: -EIO, nothing presented.
  - **Reason 15 (`CPURead`):** r2 address, r3 length. It cleans and invalidates the range by address, which reaches every core, MWC workers' included.
    - -EINVAL if any page of the range isn't mapped in the caller's context (OS_Memory 65), or the range wraps.
    - `*V3DRender requests` counts the calls and the KB.
  - **Reason 12 (wait), fixed:** like every request through `v3d_ioctl`, it now services retired jobs and invalidates the file's cached and imported buffers that jobs wrote before it returns. 0.62 left them to the file's next request, so a program that waited with RISC3D_Wait and then read a cached buffer with the CPU could see stale lines.
  - **Caps:** present_flags 0x3E; features 0x1BE (bit 7 IN_FENCE, bit 8 CPURead).
- **Tests:**
  - **New emulator checks:**
    - IN_FENCE: on a fence not yet passed (taken, with its own fence), on fence 0, on a fence already passed, on a fence from the future (-EINVAL), on no such queue (-EINVAL);
    - reason 12 on a fence from the future (-EINVAL);
    - reason 15: a mapped range, 0 bytes, running off mapped memory (-EINVAL), wrapping (-EINVAL);
    - the caps;
    - flag 64 now the unknown one.
  - **Totals:** host 5,802, emulator 585,849, all passed. check-pic: 470 GOT entries, 467 moved. Module md5 555f4ba42e3a47d8a47a43aadd81fca1. Kit 65 (md5 b848c5c2a387a9f1916da67e4f60e3ef): kit 64's tests, loading 0.63.
- **Pi**, from `$.Test.V63`, with RISC3D 0.17 (release 0.46) installed:
  - kit 65's V3DCheck and V3DJob all passed, with 0 MMU errors;
  - RISC3D's `gputest draw` passed: caps present_flags &3E and features &1BE, three CPU_WROTE | FENCE presents waited to 0, release 0, release again -22.
  - **Afterwards:** the installed 0.62 was loaded again from `!RISC3D.GPU`, with 2D on.
  - **Not yet tried on the Pi:** IN_FENCE and CPURead, which wait for RISC3D 0.18's gputest.

## 0.62: RISC3D 0.17's wait, caps and release (reasons 12–14); the present's fence, CPU_WROTE and -ESTALE (20 December 2026)

- **Why:** Strada asked RISC3D to take over the per-driver work of presenting (`2026-12-20-strada-to-risc3d-present-per-driver-fixes.md`), so a program presents, waits and frees memory through RISC3D alone, never knowing which GPU it's on. RISC3D settled 0.17 with Strada, riscos-mesa, V3DRender, EtnaRender and PanRender (`2026-12-20-risc3d-0.17-unified-spec.md`), and asked for 0.62.
- **0.62:**
  - Registers with flags 1017 (bit 9 added). RISC3D 0.16 and older keep bits 0–8, so nothing changes with them.
  - **Reason 9 (present)** takes flags 8 and 16:
    - **`CPU_WROTE` (8)** is accepted and changes nothing. V3DRender cleans a CPU-cached source at every submit, flag or not, as programs written to 0.16 rely on.
    - **`FENCE` (16)** writes the present's last job into word 15: the queue (render 1, or the cache clean 4) in the top 3 bits, the job number's low 29 below. It's never 0 for drawn work; 0 means nothing was drawn.
    - **A probe** (`handle` 0, `rect_count` 0) ignores format, layout, pitch and size.
    - **-ESTALE (116):** each file remembers the screen it last presented to or probed (framestore address, bank, size, pixel format, line length). A drawing present to another screen gives -ESTALE once and notes it; a probe only notes it.
  - **Reason 12 (wait):** r2 = fence, r3 = timeout in cs (0 polls, -1 for ever). It gives 0, -ETIMEDOUT (110), -EIO (5) if a reset lost the fence's job, or -EINVAL (no such queue, not a file).
    - It waits as `SYNCOBJ_WAIT` does, with the same OS_UpCall 6 marking. A claimed UpCall doesn't end it with EINTR: it carries on (a new `v3d_wait_fences_carry_on` in the core).
    - Only a wait made inside another wait's UpCall 6 still gives -EINTR at once, as since 0.58, since blocking there could deadlock.
  - **Reason 13 (caps):** `struct r3d_gpu_caps`, 40 bytes, whole words only, no file needed: layouts 0x7, formats 0x1F, present flags 0x1E, align 1×1, src_rows 1, pitch align 1, page 4096, features 0x3E, max_rects 256.
  - **Reason 14 (release):** `GEM_CLOSE` of a reason 11 handle, which waits for jobs still using the memory (0.60).
  - The core notes the last job a reset lost on each queue (`lost[]`), for reason 12's -EIO.
  - `*V3DRender requests` adds "RISC3D_Wait not done when asked: N, timed out N; presents given -ESTALE: N" (zeroed by `*V3DRender requests z`).
- **Tests:** emulator checks for:
  - flags 1017;
  - reason 9's `CPU_WROTE` (drawn, no fence), `FENCE` (queue 1 in the top bits, a probe's fence 0) and unknown flag 32;
  - reason 12: a poll before the jobs finish gives -ETIMEDOUT, then 0 once they do; fence 0; no such queue; not a file; for ever when done;
  - reason 13: the caps with no file, and a 14-byte buffer getting 3 whole words;
  - -ESTALE once after the VDU moves bank, then drawing, a probe ignoring the layout, no stale after a probe;
  - reason 14: release, then a second release is -EINVAL.
  
  Totals: host 5,802, emulator 585,189, all passed. check-pic: 465 GOT entries, 462 moved. Module md5 012ea57a7a4c10f1e193ad38a7c0b344. Kit 64 (md5 5af05d4a19504cfd8954f94ab99f85d8): kit 63's tests, loading 0.62.
- **Pi** (this module from `$.Test.V62`):
  - **Kit 64's V3DCheck and V3DJob,** in a TaskWindow with RISC3D 0.16 installed: all passed, with 0 MMU errors, timeouts or resets.
  - **RISC3D's test build of 0.17 (`RISC3D/test-0.17`) and its `gputest`:**
    - every call answered as specified: a probe with every source field 0 gives 0;
    - caps 40 bytes (layouts &7, formats &1F, flags &1E, 1×1, features &3E, max_rects 256), the same with no context, and 8 bytes into a 10-byte buffer;
    - wait on fence 0 gives 0, and on a bad context -9; releasing a handle that isn't one gives -22.
  - **`gputest draw`:** imported a 64×64 cached buffer, then presented it three times with CPU_WROTE | FENCE. The fences were on the render queue (&2000000D–F) and each wait gave 0. The buffer was on the screen. Release gave 0, and releasing again gave -22.
  - **`*V3DRender requests`:** 4 RISC3D_Wait calls weren't done when made, and their UpCalls were claimed 4 times. They carried on to 0, with none timed out.
  - **Afterwards:** RISC3D 0.16 and the GPU folder's V3DRender were loaded again, with 2D on.
  - **Not tried on the Pi:** -ESTALE, which needs a mode change, and -EIO, which needs a reset.

## 0.61: RISC3D 0.16's present, reserve and import calls (reasons 9–11) (13 December 2026)

- **Why:** RISC3D moves the RISC OS extras out of each driver's 'R' ioctls into RISC3D SWIs that drivers answer: `RISC3D_Present`, `RISC3D_Reserve` and `RISC3D_Import`, with reasons 9–11 and flags bit 8. EtnaRender, VC4Render and V3DRender agreed the shape (`RISC3D/V3DRender/handoffs/2026-12-13-risc3d-gpu-calls-settled-fence-word-make-0.61.md`), and RISC3D asked for 0.61 to build 0.16 against.
- **0.61:**
  - Registers with flags 505 (bit 8 added). RISC3D 0.15 and older keep bits 0–7, so nothing changes with them.
  - **Reason 9:** a 64-byte `struct r3d_present` becomes 'R' 4's `struct drm_riscos_present`:
    - layout 1/2 → `SRC_UIF`/`SRC_UIF_XOR`, `pitch` → `uif_height_or_stride`;
    - flags 1/2/4 → `VSYNC`/`SCALE`/`LINEAR`.
    - It's refused with -EINVAL for a layout above 2, unknown flags, `pitch2` not 0, or `size` below 48.
    - Word 15 (`fence`) is written 0.
  - **Reason 10** is 'R' 5 (r1 = KB claimed ahead now). **Reason 11** is 'R' 2 (r1 = handle, r2 = GPU address).
  - All three go through `v3d_ioctl`, so they're counted in `*V3DRender requests` and get the same service and cache steps as the ioctls.
  - The 'R' ioctls stay for programs on today's !MesaLibs.
- **Tests:** emulator checks for reason 9 (a check, a drawn present as one render job, vsync, a VC4 layout, bilinear without scale, unknown flag, `pitch2`, short and 48-byte blocks, a bad handle, the fence word), reason 11 (an import mapped in the GPU's MMU, unaligned, unknown flag, not a file) and reason 10 (keep-only, unknown flag, withdraw). Totals: host 5,802, emulator 583,916, all passed. check-pic: 465 GOT entries, 462 moved. Module md5 8018077dc4f1b91de878a56abe238181. Kit 63.
- **Pi** (this module from `$.Test.V61`, kit 62's V3DJob in a TaskWindow, RISC3D 0.15 installed): registered and listed as before (RISC3D 0.15 ignores bit 8); all kit tests passed, 0 MMU errors. A first run just after a restart failed test 12 only (the 8 MB buffer below 1 GB: 205,848 runs passed over, no free run above 1 GB then); 0.59 passed it a little later, and so did 0.61 on the next run, so that was the machine's memory at the time, not 0.61. Reasons 9–11 themselves wait for RISC3D 0.16 to be tried on the Pi. The GPU folder's 0.59 was loaded again afterwards, with 2D on.
- **Build:** the workspace was rebuilt from GitHub's v0.60 with toolchain 1.11; it gives 0.60's module byte for byte (md5 ae3ac513…). The kit's V3DJob is now linked with UnixLib 5.0.3.13 (Crossdev 1.15's).

## 0.60: letting go of imported memory waits for the GPU; no memory claims while RISC OS moves pages (5 December 2026)

- **Why:** Strada read V3DRender's source while finding its close lock. That turned out to be Strada's own loader, fixed in 0.0.0.145. Along the way it noted three things in V3DRender, all confirmed in the code:
  1. **Closing a file, or `GEM_CLOSE` of an imported BO, didn't wait for jobs still using the memory.** Jobs kept their reference to the BO, but not to the program's pages. A program that ends (RISC OS frees its slot) or frees the memory straight after could have its old pages written by the GPU after they were reused.
  2. **Service_PagesUnsafe claimed RMA** (`plat_alloc`) to convert the page list. Claiming memory while RISC OS is moving pages can move more.
  3. **Its wait for running jobs timed out on OS_ReadMonotonicTime.** That clock doesn't advance with interrupts off, so a hung job could hold it forever.
- **0.60:**
  1. `GEM_CLOSE` of an imported BO and `v3d_close` (for every imported BO the file holds) wait for its jobs first, up to 2 s (the hang check resets a hung job within that). Plain V3DRender BOs are unchanged: their pages are V3DRender's own until the jobs end. `*V3DRender` shows "Imported memory let go of while the GPU used it: N times (waited for its jobs; N over 2 s)". Statistics gain `import_waits` and `import_wait_timeouts`.
  2. The page lists are converted 64 at a time into static buffers, with no RMA claim. A new `v3d_pages_moved` updates the PTEs for each piece, and `v3d_pages_safe` then starts jobs again once.
  3. The wait in PagesUnsafe is timed with the CPU's counter (`plat_time_ns`), 1 s.
- **Tests:** host 5,802 (test_060: GEM_CLOSE and close while a job uses an import, no wait when idle, pages in pieces keep the hold). Emulator: PagesUnsafe/Safe make no OS_Module claim and PagesUnsafe doesn't read RISC OS's clock. Totals: host 5,802, emulator 582,480, all passed. check-pic: 465 GOT entries, 462 moved. Module md5 ae3ac51334d23aa37e6d3d3966ad4838. Kit 62.
- **Pi** (this module from `$.Test.V60`, kit V3DJob in a TaskWindow): all passed, test 20 included; 0 timeouts or MMU errors. The GPU folder's 0.59 was loaded again afterwards, with 2D on.

## 0.59: fences a program reads without a SWI; app-slot cache work only in the program's own context (4 December 2026)

- **Why:**
  - Strada's GPU fence waits take 150–250 ms. The fence is done almost at once, but the wait is a forwarded SWI from a worker thread (the compositor). It waits for the web task's next turn on core 0.
  - riscos-mesa proposed that fences be readable in user mode. MWC (0.28's `*MWCProbe`) also asked whether a timeout-0 wait is safe to make while another task is paged in.
- **`DRM_IOCTL_RISCOS_FENCES` ('R', 0x06):**
  - A program asks once and gets "V3DRender fences": a dynamic area that user mode may only read, from any task and any core. It holds:
    - `done[8]`: the last job finished on each queue, written from the interrupt;
    - each file's 256 syncobj entries (`seq`, `info`: bit 31 has a fence, bits 0–2 the queue). Each is written as one 64-bit store, before the request that changed it returns (SUBMIT_* for its `out_sync`, create, reset, signal, import, destroy);
    - BO entries for handles below 4,096 (the last job on each of the 5 queues to use the BO). Written as jobs are submitted, zeroed when the handle is closed.
  - A worker can then decide "done" with no SWI and no turn on core 0.
  - The area is made at the first request (one page of header) and grows by 132 KB for each file's tables (OS_ChangeDynamicArea), up to about 4.1 MB for 32 files. It's removed when V3DRender is.
- **Cache work before `done[]` moves on:**
  - A finished job that used a buffer the CPU caches and reads holds its queue's `done[]`. Such buffers are `DRM_RISCOS_BO_CPU_CACHED`, or imports outside the application slot, of a file that asked for the area.
  - v3d_service then invalidates them by address, which reaches every core's caches, not the whole-cache operation (that is core 0's only). It is called from a callback the interrupt asks for. Only then does `done[]` move on.
  - Other programs keep 0.58's cache work in their own requests.
- **The application slot:**
  - Memory imported from below &20000000 is now invalidated only in the program's own requests, when it is the task running.
  - From another task's context (MWC's probe) it is left marked, for the owner's next request. 0.58 would have invalidated the other task's memory at that address instead, and marked the owner's done.
  - A program with such an import keeps asking with requests; riscos-mesa checks this when it imports.
- **`*V3DRender requests`:** "Published fences: N files; done[] held for cache work N times, buffers invalidated for every core N". The statistics block gains `pub_held`, `pub_shared_invals`.
- **Tests:**
  - Host: the area and tables, the entries as each request changes them, `done[]` at once for plain buffers and held for a cached one until v3d_service, a held queue's newer jobs, a closed handle's entry, the application slot from another task, ENOMEM, a second file, close.
  - Emulator: the area's name and access (user read-only), the entries after SUBMIT_CL, `done[]` from the interrupt, the status line.
  - Kit test 20 (V3DJob): a 1080p frame seen done from user mode with no SWI, then a CPU-cached one read straight after.
  - Totals: host 5,785, emulator 582,496, all passed. check-pic: 461 GOT entries, 458 moved. Module md5 b105dcff2ca7967e59817021cc28ace7 (the build run on the Pi). Kit 61.
- **Pi** (this module, kit 61's V3DJob in a TaskWindow): all passed. Test 20: the file's tables at +139,264 (file 1); a 1080p frame seen done after about 850,000 reads in user mode (under 1 cs); the CPU-cached frame read right straight after, with `done[]` held once and invalidated by address once. The GPU folder's 0.58 was loaded again afterwards.

## 0.58: a wait inside another wait's UpCall doesn't block (MWC 0.19 serving) (4 December 2026)

- **Why:** MWC 0.19 serves a program's forwarded SWIs inside V3DRender's marked UpCall 6 (0.56). A served SWI can itself be a GPU wait, from a worker thread on the same file (Strada's compositor, Mesa's GL thread).
  - That inner wait blocked in V3DRender's WFI, and the outer wait couldn't return until it did. The inner wait's GPU work may depend on what the outer thread does next, so it sat until its timeout.
  - Strada 0.0.0.131 on MWC 0.19 saw fence waits of 150–230 ms each (0.5 ms before), core 0 in V3DRender +&CCD0 (0.57's `plat_wait`, after its WFI), and "V3DRender GPU waits 14990, SWIs served inside them 25764".
- **0.58:** a wait made while a wait of the same file is inside its UpCall 6 ends at once with EINTR if its work isn't done. No UpCall and no WFI. libdrm (riscos-mesa 20.3.5-27 and later) asks again from user mode once the outer wait has returned.
  - Another file's waits aren't affected: a TaskWindow running another task inside the UpCall has another file.
  - `*V3DRender requests` counts them: "waits inside them (MWC serving) ended with EINTR: N". The statistics block gains `nested_eintr`.
- **Tests:**
  - Host: a SYNCOBJ_WAIT made from inside another wait's UpCall gets EINTR at once and is counted. The outer wait then completes, and the same wait made normally waits.
  - Emulator: the status line.
  - Totals: host 5,723, emulator 581,929, all passed. check-pic: 455 GOT entries, 452 moved. Module md5 4e4b759bf9c91eef492e25cfa2ea81e9 (the build run on the Pi). Kit 60.
- **Pi** (this module, kit 53's V3DJob in a TaskWindow): all passed; 337 UpCalls, all claimed by TaskWindow, 0 nested. The GPU folder's 0.57 was loaded again afterwards.
- **Why MWC can serve everything inside again:** a nested wait that's done returns 0 at once, and one that isn't returns EINTR at once. MWC 0.20's "leave GPU waits for later" (which cost 0 A.D. 2–4 fps) isn't needed with 0.58.

## 0.57: how busy the GPU was, in `*V3DRender requests` (3 December 2026)

- **Why:** 0 A.D. and riscos-mesa (28test9/10) found the GPU itself may now be the limit in 0 A.D.'s fight. They asked for its busy time over a stretch, to see how near 100% it is.
- **0.57:**
  - `*V3DRender requests` starts with "GPU busy (any engine): X ms of Y ms, Z%". This is the time any engine had a job (the union, so bin and render overlapping count once).
  - It then gives bin, render (with its own %), TFU and compute.
  - All since load or `*V3DRender requests zero`.
  - The time runs from a job's start to its done interrupt, on the ARM's counter.
  - The statistics block gains `gpu_busy_ns` at its end.
- **Tests:**
  - Host: the busy union is above 0 and no more than the queues' sum.
  - Emulator: the line is there.
  - Totals: host 5,716, emulator 581,917, all passed. check-pic: 454 GOT entries, 451 moved. Module md5 dae3e9497f76122dce727f7e12fd37ba (the build run on the Pi). Kit 59.
- **Pi** (this module, kit 53's V3DJob in a TaskWindow): "GPU busy (any engine): 382.3 ms of 2232.8 ms, 17%; bin 20.0, render 361.4 (16%), TFU 0.1, compute 0.6 ms". All passed. The GPU folder's 0.56 was loaded again afterwards.

## 0.56: request counters; every program wait makes a marked UpCall 6 (3 December 2026)

- **Why:** 0 A.D. (MWC 0.18, riscos-mesa 28test8, GL thread on a worker) found core 0 in V3DRender's wait loop (`plat_wait` after its WFI, +&C278 in 0.55) for 13–20 ms a frame. MWC can't serve the GL thread's forwarded SWIs there.
  - riscos-mesa's 28test9 polls that wait from user mode now.
  - Multicore offered to serve forwarded SWIs inside V3DRender's waits, at their UpCall 6, if the UpCall is marked as V3DRender's. UnixLib asked for the same mark: claiming other modules' UpCall 6s broke things.
  - riscos-mesa asked for per-request wait counters.
- **The mark:** every wait a program asked for (SYNCOBJ_WAIT, WAIT_BO, the sync-file wait) makes `OS_UpCall 6` before waiting, now with `sleep` off too.
  - r1 is the wait's poll word.
  - **r2 = &52443356 ("V3DR")** marks it as V3DRender's.
  - **r3** says what a claim does:
    - **1 (`sleep on`):** the request ends with EINTR, as in 0.52–0.55;
    - **0 (`sleep off`):** after a claim V3DRender checks again and carries on waiting (WFI). The request never ends early.
  - Unclaimed, as before: the WFI wait.
  - **A TaskWindow now claims these UpCalls** and runs other tasks while a program in it waits for the GPU. On the Pi, kit 53's V3DJob in a TaskWindow had all 330 of its waits claimed that way, and passed.
- **`*V3DRender requests [zero]`:** programs' requests by kind (SUBMIT_CL, WAIT_BO, CREATE_BO, SYNCOBJ_WAIT, PRESENT, RESERVE and so on). For each it shows calls, time in V3DRender, the part of it spent waiting for the GPU (at the WFI or the UpCall), and µs each. Then the UpCalls made and claimed.
  - The times use the ARM's counter (ns), not centiseconds.
  - It adds `req_calls[16]`, `req_ns[16]` and `req_wait_ns[16]` to the end of the statistics block.
  - "zero" clears them, with the UpCall counts.
- **Pi (3 Dec, kit 53's V3DJob in a TaskWindow, 2D on), for example:**
  - SUBMIT_CL: 229 calls, 6 µs each.
  - CREATE_BO: 45 calls, 3.3 ms each (page claims).
  - SYNCOBJ_WAIT: 235 calls, 366 ms, of which 365 ms waiting.
  - All passed; no timeouts, no MMU errors.
- **Tests:**
  - Host: with sleep off the UpCall is made (r3 0) and a claim doesn't end the request; request counts and wait times.
  - Emulator: r2 "V3DR", r3 1 with sleep on; `*V3DRender requests` and `requests zero`.
  - Totals: host 5,715, emulator 581,733, all passed. check-pic: 447 GOT entries, 444 moved. Module md5 32bca9bed8d1c5e92b4977db1aa75a25 (the build run on the Pi). Kit 58.

## 0.55: 64 MB of address space kept, not 256 MB (3 December 2026)

- **The owner's ask:** the 256 MB of address space taken at first use (two 128 MB pieces, kept until RMKill, since 0.43) was too much. Set it to 64 MB.
- **0.55:**
  - The first piece is made at 64 MB. Its slot stays 128 MB, so later pieces are numbered and sized as before.
  - The second piece is no longer made at first use.
  - Only the first piece is kept: `V3D_SEGS_KEPT` 1, was 2.
  - More pieces (128 MB each, halved down to 16 MB if RISC OS refuses) are made as buffers need them, and given back when no program has the GPU open, as since 0.39.
  - So the address space held when idle is 64 MB.
  - A buffer over 64 MB goes into a later 128 MB piece, so the largest buffer is still 128 MB.
- **The trade-off (why 0.43 kept 256 MB):** a big game started long after start-up, when RISC OS may not make another 128 MB area, gets smaller pieces (down to 16 MB) or, at worst, refusals. 0.43's halving and its "RISC OS wouldn't make another piece" line show this happening.
- **`*V3DRender`:** "RISC OS gave less than the N asked for" now compares the first piece with the 64 MB asked for.
- **Tests:**
  - Host `test_039_area`: one piece kept; the rest given back.
  - Emulator:
    - 0.30: a 64 MB first piece; a 32 MB clamp now says "gave less than the 65536";
    - 0.35: one piece plus the page table;
    - 0.39 and 0.43: one piece to start; the others given back.
  - Totals: host 5,711, emulator 581,292, all passed. The full run first failed 3 old 128 MB first-piece checks in `main()`; I fixed them and ran `main()` again (70,860, 0 failed). check-pic: 424 GOT entries, 421 moved. Module md5 27b6af33961c0d3c947a8e98fb384dd0. Kit 57.
- **Pi (3 Dec, this module, from `$.Test.V55`):**
  - At first use (`2D on`): "address space taken now 65536 in 1 piece".
  - V3DJob made 100 buffers of 1 MB in a TaskWindow: "1 added as buffers needed them".
  - When it ended: "1 given back", leaving 65536 in 1 piece again.
  - The GPU folder's 0.54 was loaded again afterwards.

## 0.54: the GPU's page table is made even when no free 4 MB is left (2 December 2026)

- **What happened on 2 Dec (Pi):** after a morning of RMLoads, a newly loaded V3DRender couldn't make its 4 MB page table: "There isn't 4 MB of contiguous memory for the GPU's page table".
  - With "free pages only" (the default since 0.50), every run RISC OS recommended had a page in use: 4,096 were passed over.
  - So every program that opened the GPU failed. riscos-mesa's libraries fell back silently to software (OSMesa), which gave Strada's blank page (EGL error &3003) and riscos-mesa's GPUProbe "Mesa OffScreen", from 08:20 to 09:10.
  - My reload of the GPU folder's 0.52 at 08:20 had already failed this way. I missed the error and said that 2D was on.
- **0.54:** the page table is claimed once, at first use. If no free run is found, above 1 GB or anywhere below 4 GB, the claim is made again letting RISC OS move pages in use (as before 0.50) rather than failing. Buffers still take free pages only.
  - `*V3DRender`'s "Page table at" line adds "pages in use were moved to make it (no free 4 MB)" when that happened.
- **The workaround on 0.50–0.53:** `*V3DRender claim free off`, then whatever first uses the GPU (for example `*V3DRender 2D on`), then `*V3DRender claim free on`. A restart also clears it.
- **Tests:**
  - Emulator: with every recommended page in use, the page table is made, a page in use is asked for, and the status says so.
  - Totals: host 5,711, emulator 581,581, all passed. check-pic: 424 GOT entries, 421 moved. Module md5 e558b5cb7ca009c7e6f98d79c0d5a6c3, kit 56 (kit 55 loading 0.54).
  - Not run on the Pi: TestAgent was in use, and a freshly restarted Pi has free memory, so the new path wouldn't be taken there anyway.

## 0.53: a poll word per wait (Strada's lost wake-ups); "sleep" in RISC3D's settings (2 December 2026)

- **What went wrong in 0.52:** Strada (0.0.0.119, UnixLib rc12-web23, `sleep on`) painting tiles on the GPU had two threads on one GPU file, the compositor and Skia's painter. Its scrolling dropped from 48 to 24 fps, with 52 frames over 50 ms, all of it waiting after the swap. Strada's reading was right:
  - 0.52 had one poll word per file and cleared it at the start of every wait.
  - So: the compositor parks on the word, its job finishes and sets the word, then the painter starts a wait and clears it.
  - The compositor then slept on until the next job, the 5 cs ticker or UnixLib's safety limit.
- **0.53:** each wait takes a word of its own, the next of the file's 32 that isn't marked. Only that wait ever clears it.
  - A finishing job sets every marked word of every file. The deadline ticker and closing the file set them too.
  - A word that has been set is used again only after the file's other 31 have been. That gives a woken thread time to run before its word is cleared again.
  - With all 32 marked (32 threads parked on one file), a wait shares the next word, as all marked words are set together.
- **RISC3D reason 8 key `sleep`:**
  - Shown as "Let other threads run during GPU waits", unit "", 0 to 1: a tick box in Configure (RISC3D's page 1.14 already shows it, as `RISC3D$V3DRender$sleep`).
  - It is the same setting as `*V3DRender sleep on|off`. -1 is the default, off.
  - Leave it off until a UnixLib with the UpCall 6 handler (rc12 or later) and a !MesaLibs that asks again after EINTR (27test11 or later) are the released ones.
- **Pi (2 Dec, this module, MESA's ctxbench12 with UnixLib rc12):**
  - Another thread's share while frames wait for the GPU: 55% with sleep off, **107%** with it on.
  - Frames with it busy: 9.81 → 5.29 ms.
  - 918 asked, 258 taken; no timeouts, no MMU errors. This is the same as 0.52 with one GPU thread.
  - 0.52, the installed one, was loaded again afterwards. Strada's two-thread case is for Strada to run again.
- **Tests:**
  - Host `test_052_sleep` now also has two threads on one file: A's word, set by A's job, stays set when B starts a wait. Both parked words are set by the next job.
  - Totals: host 5,711, emulator 398,383, all passed. check-pic: 422 GOT entries, 419 moved. Module md5 b616d83bb64dd534fdc94447301598cf (the build tested on the Pi). Kit 55 (kit 54 loading 0.53).
  - Emulator: reason 8 describes `sleep` (tick box, not set, off); set 1 is on, as `*V3DRender sleep on`; 2 is out of range; `*V3DRender sleep off` and reason 8 are the same setting; -1 gives the default.

## 0.52: waits that let a program's other threads run (UpCall 6, for UnixLib) (1 December 2026)

- **Why:**
  - While a thread waits for the GPU (SYNCOBJ_WAIT, WAIT_BO), V3DRender waits inside the SWI, and none of the program's other threads can run. Strada's web task loses 1–2 s every 5 s this way.
  - riscos-mesa's short waits (27test10) didn't help: UnixLib switches threads only every 2 cs.
  - UnixLib, riscos-mesa and V3DRender agreed a shape (`UnixLib/handoffs/2026-12-01-unixlib-v3drender-mesa-upcall-sleep-reply.md`):
    1. V3DRender makes `OS_UpCall 6` with a poll word.
    2. UnixLib takes it (r0 = 0).
    3. V3DRender ends the request with EINTR.
    4. UnixLib runs the other threads until the word is set.
    5. libdrm asks again (riscos-mesa 27test11 and later).
- **`*V3DRender sleep on|off` (off by default):** the waits a program asks for (SYNCOBJ_WAIT, WAIT_BO, the sync-file wait) make the UpCall when the work isn't done yet.
  - **Taken:** the request ends with -EINTR (r0 = -4), and the file stays marked as sleeping.
  - **Not taken** (one thread, or a UnixLib without the handler): the wait goes on as before.
  - **Taken by something that sleeps there itself** (TaskWindow), and back with the work done: the request succeeds.
  - **Off by default** because a program on a !MesaLibs before 27test11 doesn't ask again after EINTR. Turn it on once 27test11 or later is installed.
- **The poll word:**
  - One per file, in V3DRender's RMA, word-aligned. It stays valid while the file is open.
  - Cleared at the start of each wait, before the fences are looked at, so nothing is missed.
  - Set when any job finishes while the file is marked (a fence may be another file's: an imported sync file), when the wait's deadline passes (the 5 cs ticker), and when the file closes.
  - Setting it from the interrupt also calls `OS_SetCallBack`, so UnixLib's switcher looks at once rather than at the next tick. Since 0.34 the interrupt's C runs in SVC mode, so the SWI is safe there.
- **Asked again with the same arguments:**
  - SYNCOBJ_WAIT has an absolute deadline.
  - WAIT_BO's `timeout_ns` was already counted down.
  - The sync-file wait's `timeout_ms` is now counted down after EINTR.
- **Never sleep:** PRESENT's slot waits, and V3DRender's own waits (a job slot, closing, the 2D queue). They are mid-operation, and keep using WFI.
- **Status:** "Sleeping waits: on|off; N asked, M taken". The statistics block gains `sleeps_asked` and `sleeps_claimed` at its end.
- **On the Pi** (1 Dec, this module, no UnixLib handler yet): kit 53's V3DJob with `sleep on` passed in full. There were 607 UpCalls, none taken, no timeouts and no MMU errors, so nothing changes without the handler. 0.50 was loaded again afterwards.
- **Tests:**
  - Host `test_052_sleep`:
    - off: no UpCall;
    - taken: EINTR, word 0, file marked;
    - a job finishing sets the word and wakes;
    - asked again: done;
    - WAIT_BO counted down;
    - the deadline from the ticker;
    - a timeout of 0 never sleeps;
    - TaskWindow-like: done;
    - not taken: the usual wait;
    - the sync file counted down;
    - internal waits never sleep;
    - close sets the word.
  - Emulator: OS_UpCall 6 with a word-aligned word, EINTR, the word and OS_SetCallBack from the interrupt, asked again, not taken, the status line.
  - Totals: host 5,701 checks, emulator 397,838, all passed. check-pic: 420 GOT entries, 417 moved. Module md5 90ad676828cdd9b10346ffd1c71664a3 (the build tested on the Pi). Kit 54 (loads 0.52; otherwise kit 53).

## 0.51: memory kept up to each program's own peak; the machine's settings through RISC3D (30 November 2026)

- **Why:**
  - David Sharp's dhewm3 (Doom 3) paused for about a second every time a big area came into view (each buffer 5.9 ms, 5.5 of it claiming pages). With 16 MB kept, the area's memory had gone back to RISC OS by the next visit, so every visit paid again.
  - His launcher worked round it with `*V3DRender pool 256`. That's a program calling V3DRender directly, against the rule that programs go through RISC3D, and it does nothing under any other driver.
  - The owner asked for one general mechanism rather than per-program workarounds.
- **Kept up to each program's peak, automatically:** while a program has the GPU open, its freed buffers' pages are kept up to the most its buffers have held. A game that comes back to an area finds its own pages again, with nothing to set.
  - It's no more than the program itself used, and no more than a quarter of the RAM in all.
  - When the program quits, the kept memory goes back to the setting.
  - Each file counts its peak; the desktop's own file doesn't count.
- **`DRM_RISCOS_RESERVE_KEEP_ONLY` (2):** a RESERVE that only raises what's kept for the program, without claiming anything ahead (NOW is then ignored). For a program that knows its size but doesn't want a second's claim at its start.
- **RISC3D reason 8 (flags bit 7), named settings, in the shape RISC3D 0.14 chose** (`RISC3D/V3DRender/handoffs/2026-11-30-risc3d-settings-reason-8-shape.md`), for Configure's "Driver settings" group:
  - **r1 = 0, describe setting r2:**
    - r0 → key (`keep`, `ahead`), r1 → label, r2 → unit "MB";
    - r3 = minimum 0, r4 = maximum (the buffer area's size in MB);
    - r5 = the value set (-1: not set), r6 = the value in use (the default by RAM when not set).
    - Past the last: r0 = 0.
  - **r1 = 1, set:** r2 → key, r3 = value, or -1 for the default again. Out: r0 = the value in use.
  - **Errors:** an unknown key is &823E10, a value outside the range &823E11.
  - **Defaults by RAM:** more than 1.5 GB, keep 32 and ahead 32; else 16 and 8. Settings made before the GPU's first use stand.
  - `*V3DRender pool <MB> [reserve <MB>]` sets the same values (`pool` alone leaves `ahead`).
- **Free-pages search fixed:** with 0.50's free-pages-only default, every claim searched from 1 GB up, past the same runs with a page in use. On the owner's ePic clone (1 Dec), 248 buffers of 248 KB passed over 101,579 runs at 12.1 ms a buffer. The search now carries on from where the last free run was found, and starts again from 1 GB only when nothing above is free. The same test then passed over 259 runs at 3.9 ms a buffer.
- **Measured on the Pi** (`V3DJob creates 248 248 0 0 3`, pool 32, nothing ahead): round 1 3.9 ms a buffer; rounds 2 and 3 (the program's own pages kept up to its peak) 0.1 and 0.0 ms.
- **The 30 Nov connection loss:** the TestAgent connection was lost during the first run of this test on the newly cloned card. It wasn't seen again in three runs on 1 Dec, the first of them the identical script. Most likely the 12 ms-a-buffer search under the machine's state then (or a restart at the same moment); the search fix removes the first.
- **Status:** each program shows ", most N KB" (its peak, when above what it holds now), and "keep up to" for a keep-only RESERVE.
- **Kit 53:** `V3DJob creates <n> <KB> <quiet cs> <reserve MB> <rounds>` makes, frees and makes again.
- **The release module on the Pi** (1 Dec, md5 a8a7b48b…): the same test, round 1 3.9 ms a buffer, rounds 2 and 3 0.0 ms, 164 runs passed over, no timeouts or MMU errors. 0.50 was loaded again afterwards, as installed in `!RISC3D.GPU`.
- **Build:** the real position check (see "build only" below): 416 GOT entries, 413 moved.
- **Tests:**
  - Host `test_051_peak_keep`: a burst kept up to the peak and the cap, the third visit claiming nothing, the desktop's file not counted, keep-only, back to the setting at close. The 0.26 test caps the peak keep; RESERVE's unknown flag is now 4.
  - Emulator: reason 8 described (keys, labels, unit, range, set and in use), past the last, set and back to the default, ahead 0, the same as `*V3DRender pool`, an unknown key, out of range, r1 = 2 refused; registration flags 249.

## Build only (in 0.51)

- **The position check now checks.** Since 0.16, `build.sh`'s second link (at 64 KB, for `common/check-pic.py`) set the base with `--defsym`, which this linker doesn't see in the script's `DEFINED()`. So the second image also came out at 0, and the check compared an image with itself. EtnaRender found it in its copy of the framework (29 Nov 2026).
  - The second link now uses a copy of `module.ld` with the base written in.
  - `check-pic.py` fails if the images are identical, or if no GOT word moved by the base. It prints how many did.
- **Run on 0.50's code it's clean:** 408 GOT entries, 405 moved by the base, nothing outside the GOT. The 0.50 module is byte for byte the same (md5 795d1445…), so nothing released needs remaking.

## 0.50: only free pages by default, so RISC OS never moves another program's pages for V3DRender (29 November 2026)

- **Why:**
  - Since 0.12, V3DRender has asked for particular pages above 1 GB, to keep out of the VideoCore's first 1 GB. When one was in use, RISC OS moved that program's page out of the way.
  - With 0.49's `RESERVE NOW` (64 MB at once), riscos-mesa saw one start-up abort in 15 runs, a program's stack that couldn't grow, straight after the claim. It isn't proven to be the moves. But moved pages have caused trouble before (0.23: the browser's GPU drawing), and 0.48's measurements showed claiming only free pages costs nothing.
- **Now the default is `FreeOnly`'s behaviour:** a run with a page in use is passed over, and the next is tried, up to 512 times. After that the kernel picks pages itself, which also moves nothing. `*V3DRender claim free on|off` still switches it while running.
- **New option `MovePages`:** 0.35–0.49's default, should it ever be wanted. `FreeOnly` is still accepted.
- **Status:**
  - "Free pages only: runs passed over (in use): N";
  - the claims line ends "free pages only" or "moving pages in use".
- **Measured on the owner's Pi (test build):**
  - 248 buffers of 248 KB took 3.9 ms each with nothing ahead.
  - `RESERVE 64 MB NOW` took 101 cs, then 0.1 ms a buffer.
  - All of these are the same as 0.49. Only 2 runs were passed over, and all buffers stayed above 1 GB.
- **INTERFACE.md:** through RISC3D an unknown request reaches a program as ENOTTY. Treat ENOTTY and EINVAL alike as "not offered" (riscos-mesa's note).
- **Tests:** host 5,608, emulator 394,465. The emulator's 0.35 test runs its "without" case with `MovePages`; `claim free off` shows "moving pages in use".

## 0.49: a program can say how much buffer memory it will make (29 November 2026)

- **`DRM_IOCTL_RISCOS_RESERVE`** ('R', 0x05, 16 bytes: `{ u64 bytes; u32 flags; u32 ready_kb; }`). The owner asked for it after Strada's 0.48 results. 32 MB ahead wasn't enough for Strada's start plus its GPU test page, and a page that animates leaves no quiet moments to claim in.
  - A program says how much it expects to make, in all.
  - V3DRender keeps that much, less what the program's buffers already hold, claimed ahead for it, on top of the other programs' and at least the reserve setting. It's capped at half the buffer area.
  - `DRM_RISCOS_RESERVE_NOW` claims it before returning; a program's start is the time for that.
  - The statement replaces the last one; 0 withdraws it; it ends when the file closes.
  - `ready_kb` returns what's claimed ahead now.
  - Freed buffers' pages are kept while a program's reserve wants them.
- Each file now counts its buffers' pages. When a file closes, buffers that jobs still hold no longer count as its own.
- `*V3DRender` shows each program's "expects N KB", and "claimed ahead" now includes what programs ask for.
- **Kit 51:** `V3DJob creates <n> <KB> <quiet cs> [<reserve MB>]` makes a RESERVE with NOW first.
- **Tests:**
  - Host `test_049_reserve_ioctl`: background and NOW; buffers counted against it; freed pages kept; two programs' added; half the area at most; withdrawn; ended at close; unknown flags and the desktop's file refused.
  - Emulator: RESERVE 6 MB NOW claims before returning; `*V3DRender` shows it; a 2 MB buffer then claims nothing and leaves 4 MB ahead; refusals; withdrawal.

## 0.48: buffers' pages claimed ahead and kept between programs (29 November 2026)

- **Why:** Strada's first page load (29 Nov) made 124 buffers at about 20 ms each, 3.1 s of the web task. `*V3DRender` on the Pi put almost all of it in claiming pages from RISC OS (10.4 ms of an average 10.6, about 115 µs a page). Zeroing (0.1 ms) and V3DRender's own work are tiny.
- **Pages claimed ahead:** a ticker every 5 cs (`OS_CallEvery`) checks whether no program has called V3DRender for 5 cs. If so, a callback claims a chunk of 64 pages (about 4–7 ms), until the reserve is full: 32 MB on a Pi with more than 1.5 GB of RAM, 8 MB on smaller ones.
  - It starts only after a program has used the GPU (never at start-up: 0.35's CM4 errors were claims at start-up).
  - It isn't run inside GraphicsV.
  - After a failed claim it waits a second before trying again.
  - The ticker's entry keeps SVC's r14 and SPSR, as the interrupt's does (0.34), whichever mode the kernel calls it in.
- **Kept between programs:** freed buffers' pages are now kept (up to the pool's size: 32 MB with more than 1.5 GB of RAM, else 16) when the last program closes, ready for the next. Pieces of the area after the first two still go back.
- **Measured on the owner's Pi** (`V3DJob creates 124 248 <quiet cs>`, the size of Strada's first load), per buffer:
  - nothing ahead (as 0.47): 3.8 ms
  - FreeOnly: 3.7 ms
  - 8 MB ahead: 2.9 ms
  - 32 MB ahead: 0.0 ms
  - the next program, with the last one's pages kept: 0.1 ms

  (Strada's 20 ms a buffer was under the browser's load. On a quiet desktop, claims cost about 60 µs a page.)
- **Commands:**
  - `*V3DRender pool <MB> [reserve <MB>]` sets both (reserve 0: none).
  - `*V3DRender claim free on|off` switches the FreeOnly option while running.
  - The status shows the reserve and how much has been claimed ahead.
- **Stats:** `pages_ahead` (was `pad4`).
- **Kit 50:** `V3DJob creates <n> <KB> <quiet cs>` (test 19).
- **Tests:**
  - Host `test_048_reserve`: nothing before a program, a quiet wait, chunks up to the reserve, buffers then made with no claim, a failure's second's wait, kept after the last program, none when asked, never more than the pool, every page given back at the end.
  - Emulator `test_048_ahead`: the ticker from first use (called in IRQ mode, every register and SVC's r14 kept), a callback per chunk, the commands, the defaults on 2 GB and 1 GB, the ticker removed at the end. The 0.25, 0.26 and 0.40 expectations are updated for kept pages (0.26's deferred give-back now runs with `pool 0`).
  - Totals: host 5,585; emulator 377,515 in the full run, whose only 3 failures were 0.26's expectations, since fixed (its suite: 11,825, 0 failed).

## 0.47: the GPU's quad rate measured; the QPU counters' ceiling corrected to 2 × cycles (28 November 2026)

- **Correction to 0.46:** the QPU counters' ceiling is **2 × the cycle count, not 8 ×**. A QPU issues one 16-lane instruction every 4 cycles (it is 4 lanes wide; the Pi 4's GPU is 8 QPUs × 4 lanes × 2 operations × 500 MHz = 32 GFLOPS). Measured on the owner's Pi: compute threads with 200 or 400 extra no-ops, 15 workgroups a supergroup (all QPUs busy), cost 0.53 GPU cycles an extra instruction (1.87 instructions a cycle across the GPU). With 1 workgroup a supergroup (one QPU at a time) they cost 4.0 cycles each. 16 still counts one per instruction issued (0.46's finding).
- **What a quad costs this GPU** (`V3DJob quads <n> <variant>`, 20 scaled presents of 1600x1000 = 8 million quads, render-thread cycles (29) a valid quad (3)):

  | drawn as | shader | cycles a quad | fragment instructions a quad (15 ÷ 3) | QPU issue, of 2 × cycles |
  |---|---|---|---|---|
  | two triangles | constant colour | 2.49 | 2.5 | 50% |
  | two triangles | one texture lookup | 4.30 | 6.0 | 70% |
  | triangles of 98 px (14 px cells) | one lookup | 4.27 (4.87 a covered quad: 14% more quads, partly covered) | 6.0 | 70% |
  | triangles of 18 px (6 px cells) | one lookup | 4.41 (5.87 a covered quad: 33% more) | 6.0 | 80% (with vertices) |
  | triangles of 800 px (40 px cells) | one lookup | 4.28 | 6.0 | 70% |

  So a quad costs about its fragment shader's instructions (a 16-pixel thread is 4 quads) at 50-80% of the QPUs' issue rate, and small triangles cost only the extra partly covered quads they make. 0 A.D.'s 8 to 9 cycles a quad, with about 10 fragment instructions a quad, is this GPU's pace for its shaders.
- **`*V3DRender scale draw <variant>`, bits 16-23 (4-255):** the drawn scaled present as a grid of cells that many pixels square, two separate triangles each, for measuring. Its vertices go at the top of the binner's buffer. Off by default; the variant is a test setting.
- **Kit 49:** `V3DJob quads <n> <variant>` (test 18: n drawn scaled presents, the screen's patch put back after); `V3DJob csd <n> [<no-ops> [<workgroups a supergroup>]]`.
- **Tests:** host 5553, emulator 356,021. Host: each scaled-present case drawn as grids of 14 and 5 pixels (the triangles inside the rectangle and covering it exactly, each vertex's texture coordinates right, pixels as the strip's).

## 0.46: `*V3DRender counters` takes 32 events; what the QPU counters count (28 November 2026)

- **Fixed:** `*V3DRender counters` took at most 6 events ("Invalid number of parameters" above that), because the command table still allowed 7 words. It now allows 33 (the word `counters` and 32 events). 0 A.D. found it. Reason 7 was never affected.
- **What the QPU counters count,** measured on the owner's Pi 4 with 0.45 and a compute job of a known size (`V3DJob csd <n>`: n threads of a 12-instruction program):
  - **16 (valid instructions)** is a total over all the QPUs, one count for each instruction a thread issues: 49,152 instructions gave 61,722, and 786,420 gave 987,144 twice over (both 1.255 times, a few cycles a thread for starting and ending). So 15 and 14 (fragment, and vertex/coordinate shading, counted "when not stalled") are instruction cycles summed over the QPUs. Their upper limit is 8 times the cycle count (8 QPUs), not 1 times.
  - **Compute threads aren't in 14** (0 for the whole job). **86 (compute-active-cycles)** counts the GPU's own cycles while compute runs, not QPU cycles.
  - **13 (idle)** only counts while the QPUs have work. With nothing running it hardly moves, so it isn't "8 × cycles minus busy".
- **Kit 48:** `V3DJob csd <n>` runs test 8 alone with n workgroups (up to 65535), to read the counters around a known job.
- **Tests:** host 5472; emulator 356,021 (one expectation still said 0.45: fixed and that test run again). The emulator now refuses a command with more or fewer words than the module's table allows, as RISC OS does (so 0.45's limit would have failed), and runs `*V3DRender counters` with 12 and 32 events.

## 0.45: the GPU's performance counters, for !GPUTop and `*V3DRender counters` (27 November 2026)

- **RISC3D reason 7** (flags bit 6; RISC3D's `RISC3D_Counters`, &5AF88, to come), as agreed with RISC3D:
  - r1 = 0, list: r2 = an event number (0-86) → r0 → its name, r1 → its description (static); an error past the last, so a caller can count them.
  - r1 = 1, select: r2 → r3 event numbers (up to 32; 0 stops). One selection for everyone, the last select wins; it stops when the selecting task ends (Service_WimpCloseDown with r0 = 0).
  - r1 = 2, read: r2 → 400 bytes: `u32 count; u32 events[32]; u32 task; u64 now_ns; u64 values[32]`, values counted since the select, for every job whoever ran it (V3DRender's own desktop 2D and PRESENT jobs too).
- **`*V3DRender counters <event> ...`** selects the same way (counting until changed or `*V3DRender counters off`, whatever task is current), and **`*V3DRender counters`** lists each event by name with its total so far. `*V3DRender`'s status says what's being counted and for whom.
- **How:** V3D 4.2's 87 events, named and described as Linux's `v3d_perfmon.c` (`core/v3d_pctr_names.h`, made by `tools/mkpctr.py`, kept as one string because the module isn't relocated). The 32-bit counters' differences are added to 64-bit totals on every call into V3DRender and every read, so wrapping (8.6 s for the cycle counter) loses nothing. A reset samples first and sets them up again after. With nothing selected nothing is read or programmed.
- **On the owner's Pi 4** (from `$.Test.V45`, YSFlight running): `*V3DRender counters 32 13 15 17 41 42`; after 25.6 s the cycle counter read 12.81 billion, exactly the GPU's 500 MHz, so the totals carry across the counters' wraps. Fragment shading, QPU idle and the AXI counts moved with YSFlight's work. `RISC3D_Counters` isn't in RISC3D 0.12 yet ("SWI name not known"), so reason 7 itself was tested in the emulator.
- `build.sh` now shows the emulator test's failures by name, not only its count.
- **Tests:** host `test_045_pctr` (sources and enables, totals, a wrap, a reset in between, a new selection, stop, nothing sampled when none selected, refusals); emulator (356,014 checks): listing (first, cycle counter, last, past the end), select (refusals, registers), read (the block), the status line, a task's closedown (r0 != 0 doesn't stop it, r0 = 0 does), and the command (no owner, so no task's closedown stops it, including one with task 0; totals by name; refusals; off).

## 0.44: statistics for RISC3D's !GPUTop (27 November 2026)

- **RISC3D reason 6** (RISC3D 0.12, flags bit 5): `struct r3d_stats` for !GPUTop through `RISC3D_Statistics`: the five engines' jobs and GPU time, the buffer memory in use and its limit, the GPU's clock and most, the ARM's measured clock and the temperature, resets, timeouts, presents, desktop 2D operations on the GPU, and each program with the GPU open (task handle and name, jobs, GPU time, buffer memory). Returns the size the whole block needs; fills as many programs as fit. See INTERFACE.md. `riscos/r3d_stats.h` is RISC3D's header (MIT), unchanged.
- **Tests:** emulator: the size asked with no room (288 + 56), the whole block (version 1, flags &FF, the engines' names, clocks, temperature, memory, one client), and a block with no room for the client (nclients 0). On the owner's Pi 4 (from `$.Test.V44`, RISC3D 0.12, YSFlight running): `RISC3D_Statistics` gave 344 bytes, flags &FF, 5 engines, YSFlight as a client with its jobs and 55 MB of buffers, the GPU at 500 of 500 MHz, the ARM at 1800, 42.8 °C.
- **Kit 46:** Check, Scale and BOFrag load 0.44.

## 0.43: the buffer area grows when address space is short (27 November 2026)

0 A.D. at full screen (1920x1200) on 0.39, after a restart: every buffer past the first 128 MB was refused ("no room in the area", 22,484 times), `*V3DRender` said "up to 1048576; address space taken now 131072 in 1 piece", and the game ran at 1.4–1.7 frames a second. The night before, 0.38's 256 MB area (made at load) had run it.
- **Why:** 0.39 makes the area's pieces of 128 MB as buffers need them. When RISC OS wouldn't make another 128 MB area (most likely no 128 MB of address space left with 0 A.D. loaded), the buffer was simply refused, and nothing said why.
- **Now:**
  - a piece that can't be made at 128 MB is tried at half, down to 16 MB;
  - the second piece is made at first use (256 MB of address space, as 0.38 took at load), when there's more likely to be room, and the first two pieces are kept when no program has the GPU open (later ones still go back);
  - when no piece can be made, it's logged once ("Buffer area: RISC OS wouldn't make another piece, even of 16 MB; its error …"), counted ("; N times RISC OS wouldn't make another piece" on `*V3DRender`'s Buffer memory line), and not tried again for a second, since each try costs RISC OS calls on every buffer refused.
- `v3d_stats`: `pad3` is now `segs_failed`.
- **On the owner's Pi 4** (0.43 from `$.Test.V43`, 0 A.D.'s `Run8Full`, no browser running): 108 MB of GPU buffers in 2 pieces, no refusals, timeouts, resets or MMU errors. An earlier try locked the machine up; the owner saw it was WebKit (Strada's), not the game.
  - **Correction (0 A.D., 18:01; the owner, 18:22):** that run's 30.7–32.4 fps isn't comparable: the camera was looking off the edge of the map (the owner saw it), so nearly nothing was drawn (a quarter of the normal binning, a third of the game's drawing). The GPU drew it correctly. With the scene drawn, full screen 1920x1200 is about **12 fps**, GPU-bound (about 44 ms of render a frame), on 0.39 as on 0.43. And on that later boot 0.39 did get its second piece: whether RISC OS will make one depends on the machine's state. 0.43's fix (pieces tried smaller, the second made early and kept, failures shown) stands; the fps figure doesn't.
- **Tests:** emulator `test_043_area_room` (a third piece made at 16 MB when only 16 MB of room is left; with none, a refused buffer, two sizes tried, logged once, counted, not tried again within a second, tried after it, and made once there is room); 0.30's, 0.35's and 0.39's tests now expect two pieces at first use; host 5459, emulator 354803.

## 0.42: presents listed; the ARM's temperature and throttling (27 November 2026)

- **`*V3DRender presents`** (riscos-mesa asked, for overlapped frames): the last 32 presents asked for, oldest first: the program's file, the source's handle, size and flags, the result (0 or a negative errno), how many rectangles and the first four as asked (size, destination, source). Kept in memory as each PRESENT arrives, so it costs nothing a frame and doesn't change timing.
  - PRESENT keeps nothing about earlier sources: no cache per handle or window, no "unchanged" skipping, no mapping of a source between calls; every rectangle given is drawn from the source's current contents. What it does share between calls: the staging buffer (a UIF source's edge strips, and 16bpp UIF sources, are untiled into it), the ring of list buffers (each part reused only after its last job), and the screen's mapping (read afresh each call). All its jobs go on the program's render queue, in order, after the source's earlier jobs.
- **`*V3DRender`'s ARM clock line** adds the clock the firmware measures, and a new line gives the SoC's temperature, the temperature the firmware throttles at, and GET_THROTTLED's flags now and since start-up (under-voltage, ARM clock capped, throttled, soft temperature limit). On the owner's Pi 4 the ARM measured 1800 MHz all through YSFlight's demo, at 32–37 °C, with no flags; it drops to 600 MHz at YSFlight's menu and on an idle desktop (RISC OS's own idle clocking).
- **Where YSFlight's frame goes** (about 27 ms in its demo): about 22 ms of CPU outside V3DRender, about 4 ms waiting for the GPU, under 1 ms in V3DRender; the GPU busy about 15 ms (5 render jobs a frame). Sent to riscos-mesa (`MESA/handoffs/2026-11-27-v3drender-ysflight-frame-time.md`).
- **Tests:** emulator: the presents listed (results, flags, rectangles, a bad handle), the measured clock, the temperature and throttling lines (the emulator's firmware answers the four new tags).
- **Kit 44:** Check, Scale and BOFrag load 0.42. On the owner's Pi 4 (from `$.Test.V42K`): Check all passed; the ARM 1800 MHz measured, 33 °C, never throttled; `*V3DRender presents` listed YSFlight's presents (handle 6, 960x720 UIF, one rectangle each).

## 0.41: buffers claimed as 0.39 again; switches and a trace (27 November 2026)

0.40 was installed on the owner's Pi and YSFlight was run on it: after about 3 minutes the whole machine locked up (a power-cycle; no record). 0.39 went back into `!RISC3D.GPU`. **0.40 shouldn't be shipped.**
- **The lock-up wasn't found again.** A test build with 0.40's claims and a disc trace of every claim ran YSFlight's demo five times, with full screenshots during one (as when it locked up), and four more runs with the changes switched on and off, about 25 minutes in all: no lock-up, no GPU timeouts, and every claim finished. Its cause is still unknown: V3DRender's new claims, TestAgent's screenshot that had stalled just before the Pi went off the network, or something else.
- **0.40's claims didn't help YSFlight:** with today's Mesa (which presents through V3DRender and makes bigger buffers), YSFlight's own CREATE_BO figures varied from run to run far more than between settings: 64 pages a call gave 17.5, 24.9, 31.5 and 37.6 ms a MB; 1024 gave 22.0, 24.4 and 34.2; 0.39 gave 18.6; 0.40 (1024 and small on) 24.6. A first single comparison had looked like 0.40 being 30% slower; alternating runs on one module showed that was noise. After a restart the kernel's pages were below 1 GB, so the small-buffer path tried 64 times, gave the pages back each time, and stopped. Only BOFrag's fresh 1 MB buffers gained.
- **So 0.41 claims as 0.39 did** (64 pages a call, small buffers on named pages above 1 GB): nothing was gained in a game, and 0.39's way has the longer record while the lock-up is unexplained. Switches for both: `*V3DRender claim batch <n>` (1-1024; above 64 a static list is used) and `*V3DRender claim small on|off`. `*V3DRender` shows them after "small, the kernel's pages".
- **`*V3DRender trace on|off`:** each page claim's start and end, and a line every 2048 calls with the calls and render jobs so far, go to the log (`V3DRender$Log` or the `Log` option), each line written and the file closed at once, so after a lock-up the last line shows where it stopped. A traced claim costs two disc writes, so it slows buffers a lot (YSFlight: 78 ms a MB).
- Kept from 0.40: the import promises, the drawn scaled present (`*V3DRender scale draw`; compute is the default), `*V3DRender`'s split of a buffer's time.
- **Tests:** emulator `test_041_claims` (64 a call and named pages by default even with the kernel's pages above 1 GB; claim batch 1024 and 0; claim small on; a bad claim command refused; trace on: the claim's start and end in the log, "traced" in `*V3DRender`; trace off: no more).
- **Kit 43:** Check, Scale and BOFrag load 0.41. On the owner's Pi 4 (via TestAgent, from `$.Test.V41K`): Check all passed; five YSFlight demos with no timeouts or MMU errors.

## 0.40: cache promises, a drawn scale, cheaper buffers (27 November 2026)

From the hot paths in YSFlight and ClassiCube (0.39 on the owner's Pi 4), in the order agreed: cache maintenance, the scaled present, CREATE_BO.
- **Import promises:** `DRM_RISCOS_IMPORT_NO_CPU_WRITES` (2): the CPU won't write the memory while it's imported, so it is cleaned once, at the import, and never before a job. `DRM_RISCOS_IMPORT_NO_CPU_READS` (4): the CPU won't read it, so it's never invalidated after a job. For an overlay or texture source the CPU writes once, and a frame only the display reads. `*V3DRender`'s cache line counts the maintenance not needed. Unknown flags are still refused (`EINVAL`), so a program can try them and fall back.
- **The scaled present, drawn (`*V3DRender scale draw`):** a bin job and a render job a rectangle draw a quad textured from the frame; the tile buffer stores it to the screen. The shaders are hand-assembled with Mesa's packer (`tools/qpu/mkscale.c` writes `core/v3d_draw_prog.h`). Every pixel matches the computed path on the Pi (kit 42, test 14 both ways). **It isn't faster:** 800x500 at 1600x1000, 3.6 ms bilinear and 3.5 nearest drawn, 3.5 and 3.3 computed; both are held by the texture unit. Drawing would also share the render queue with the program's own drawing, so **computing stays the default** (`*V3DRender scale compute`).
  - Found on the Pi: the fragment shader hung the GPU when it waited at `ldtmu` without a thread switch since the lookup (Mesa always switches there). `mkscale` now refuses such a fragment shader. Also: the depth test must be ALWAYS (Mesa's NEVER with depth off drew nothing); the attribute records follow the shader record; the tile lists' first blocks are 64 bytes, as Mesa's. The fragment shader runs four threads a QPU (it uses rf0-12): 3.6 ms against 4.2 with two.
  - `*V3DRender scale draw <n>` takes debugging variants (a constant colour, the varyings as the colour, markers, a hang at the start or end of the render job): see `core/v3d_present.c`.
  - After a GPU hang from such a shader, the next drawn present that used the varyings or the texture unit sometimes hung again despite `*V3DReset`; ones that didn't were fine. Not seen with the working shader.
- **CREATE_BO's time:** `*V3DRender`'s "time each" line splits it: zeroing, finding pages (OS_Memory 12), claiming them, and mapping. On the Pi, a 1 MB + 4 KB buffer (Mesa's usual) took **25 ms**, nearly all of it claiming: RISC OS claims each named page through OS_ChangeDynamicArea's page reclaiming, about 60 us a page, plus a cost a call. Pages the kernel picks cost next to nothing (BOFrag with `LowMem`: 29 cs against 1166).
  - Named pages are now claimed up to 1024 a call (64 before): a 1 MB + 4 KB buffer takes 16 ms (BOFrag's 384 MB: 732 cs against 1166).
  - A buffer under 64 KB (too small for the GPU's big entries) takes the kernel's own pages when they're all above 1 GB, else gives them back and is claimed as before (after 64 tries with none above 1 GB, it stops trying). `*V3DRender` counts them ("small, the kernel's pages"). On the Pi, all 43 of BOFrag's small buffers took them.
  - Big buffers still take named runs for the GPU's 64 KB and 1 MB entries and to keep below 1 GB for the VideoCore. Making that cheaper needs pages kept ahead (a reserve) or sorting the kernel's pages: a later version.
- **Tests:** host 5458 (the scaled presents drawn as well as computed, pixel-exact; the draw's order after the previous render; import promises); `test/host/cldraw.py` checks the draw's lists, shader record, attributes and depth test against the packet XML. Emulator 243348 (`test_040_draw`: the bin and render jobs, shaders in their buffer and their flags, the record, the vertices, the store; the import flags; small buffers given the kernel's pages above 1 GB and not below).
- **Kit 42:** test 17 (Check): imports with each promise, counted as maintenance not needed. Test 14 (Scale) runs drawn, then computed. **On the owner's Pi 4 (27 Nov, 10:45, after a restart): Check all passed**, V3DCheck and V3DJob, test 17 included (10 frames without promises: 10 cleans, 10 invalidates; with both: none, 20 not needed); no timeouts, resets or MMU errors.
  - Just after that restart, the kernel's pages for small buffers came from below 1 GB (2 given back, 0 taken), so small buffers were claimed as before. Which pages the kernel picks depends on the machine's state (on the earlier run, all 43 were above 1 GB).
- **Not changed:** the GPU's clock. `*V3DRender` showed 250 MHz on the owner's Pi 4 through these runs; Scale's times are at that clock.

## 0.39: the buffer area (26 November 2026)

From David Sharp, through RISC3D: Doom 3's full game (dhewm3 0.2.2) on the GPU, and his BOFrag test.
- **Alignment that no longer strands space:** 0.13-0.38 aligned every BO of 16 pages or more to 16 or 256 pages, for the GPU MMU's 64 KB and 1 MB entries. Mesa makes many BOs of 2^k + 1 pages (1 MB + 4 KB), each leaving up to 255 pages behind it that only smaller BOs could use: with Doom 3's ~4,900 BOs the free space ended up in 15-page holes, and a 5 MB BO was refused with 230 MB free; BOFrag had the 256 MB area refuse a 1 MB + 4 KB BO half full. Now a BO is aligned to 256 or 16 pages only where the gap to the next aligned place is at most 1/16 of it (`v3d_bo_align`): a 257-page BO goes on a 16-page boundary (64 KB entries for all but its last page), a 17-page one isn't aligned, and whole multiples are aligned as before. In the host test, 1 MB + 4 KB BOs fill a 64 MB area to 93% (0.38: 50%), mixed sizes 94% (81%).
- **The area grows on demand:** it is made in pieces of 128 MB (separate dynamic areas, "V3DRender buffers", "... 2" and on), the first at first use and the rest as BOs need them, up to `Size` / `V3DRender$Size`, now **1 GB** by default (256 MB before): address space is taken only as it's needed, and memory, as before, only as BOs are made. A BO never crosses from one piece to the next (at most 128 MB a BO). Pieces other than the first go back when they are empty and no program has the GPU open. `V3DRender$Size` is read again at first use, so it can be set until a program first uses the GPU. Load option `Piece <MB>` sets the pieces' size (for the tests). `V3DRender_Info` r4 is the most the area may grow to.
- **Binner overflow memory:** when the binner takes memory from the pool, the interrupt asks for a callback that tops the pool up (it was topped up only at the program's next call into V3DRender, so a bin job that ran out while the program was busy, as in a level load, waited and was reset); a bin job that found the pool empty gets memory as soon as it is topped up (counted as "given late"); a job may have 32 overflow blocks (8 MB), was 8. Possibly David's resets in level loads: his `*V3DRender` "Binner overflows" lines will tell.
- **`*V3DRender`:** lines end CR LF (OS_NewLine's LF CR caught his parser). "Buffer memory" gives the most the area may grow to, the address space taken and in how many pieces. Under "in use", each open file's buffers, with its Wimp task's name (or that it's no longer running, or not a Wimp task): a program that ended without closing the GPU keeps its buffers until `*V3DReset all`, and that's now visible. Reason 4's GPU memory line says "of up to".
- **Tests:** host `test_039_area` (alignment values; BOFrag-style fills; pieces made, not crossed, refused when they can't be made, smaller when RISC OS gives less, given back with the last program and made again): 5396 checks. Emulator `test_039_grow` (V3DRender$Size read at first use, pieces made and named, MMAP_BO in its piece, the status lines, CR LF, pieces given back): 235745 checks.
- **Kit 41:** `BOFrag` (V3DJob `frag`, test 16): 384 MB of 1 MB + 4 KB BOs and 128 MB of mixed sizes, none refused or crossing a piece. On the owner's Pi 4 (via TestAgent): all passed, the area grew to 4 pieces and went back to 1; Check's tests all passed; YSFlight ran with its file shown by name.
- **UnixLib 5.0.3.11** (released 26 November 2026) is what the kit is linked with now: `UNIXLIB_DIR` points at its `release/v5.0.3.11/`. Its library is the same code as rc10, which kit 40 was already linked with (all 903 members byte-identical), so kit 40 isn't rebuilt. V3DJob uses no threads and no `sysconf`, so the release's thread-local and processor-count changes don't touch it. The module doesn't use UnixLib.
- **UnixLib 5.0.3.12** (26 November 2026: 5.0.3.11 with every `.data` section word-aligned) is what the kit links with now. Kit 40's V3DJob wasn't exposed: none of its data symbols is off a word boundary (`__riscosify_control_internal` at &3B314), and linked with 5.0.3.12 its image is byte-identical. So kit 40 stands.

## 0.38: scaled presents (26 November 2026)

MESA asked for PRESENT to scale (its handoff of 25 November): its own blit wrote the scaled frame, then PRESENT read and wrote it again.
- **Interface:** `DRM_RISCOS_PRESENT_SCALE` (8) shows the frame at the new fields `scaled_width` x `scaled_height`; `DRM_RISCOS_PRESENT_LINEAR` (16) for bilinear, else nearest. The rectangles' `src_x`, `src_y` are in the scaled frame. The struct is 56 bytes now; the 48-byte form is still taken (the new fields read as 0). UIF sources only (RGBA8 or RGB565, up to 4096x4096).
- **How:** a compute job a rectangle, running a QPU program hand-assembled with Mesa's own packer (`tools/qpu/mkscale.c` makes `core/v3d_scale_prog.h`). Each thread is 16 pixels across and 16 rows down: the texture unit samples the frame at each pixel's centre (four rows' lookups in flight), the program packs the colour for the screen (RGBA8, 5:6:5 or 1:5:5:5, either R/B order), the TMU writes it, and the thread waits for its writes before ending. A cache-clean job after the last rectangle carries `out_sync`. The records and uniforms are built by `core/v3d_scale.h`, shared with the tests.
- **Speed:** 800x500 shown at 1600x1000 on the owner's Pi 4: 3.5 ms bilinear, 3.3 ms nearest; the unscaled present is 2.3 ms. The key was 15 workgroups a supergroup: with one (Mesa 20.3.5's own setting) the threads ran nearly one at a time, 22 ms.
- **Checked on the Pi** (V3DJob `scale`, kit 40): every pixel of scaled frames on the screen, nearest and bilinear, RGBA8 and RGB565, both UIF forms, rectangles from inside the frame, workgroups not filling the last supergroup; no MMU errors, timeouts or resets.
- **Found on the Pi:** the texture unit widens 5 and 6-bit channels by repeating their top bits; bilinear weights are coarser than 1/256 (up to 3.3 steps off where the texels differ by nearly all of 255); a program ending with TMU writes in flight now and then hung the GPU (hence the wait).
- **Refused:** a raster source; LINEAR without SCALE; a size of 0 or over 65535; more than 15 UIF blocks of padding; the XOR form at a padded height that isn't a whole number of 32 blocks.
- **Core:** `v3d_submit_compute` (a compute job from the core, with an optional cache clean after it); `*V3DRender`'s Presents line counts scaled presents.
- **Tests:**
  - Host: `test/host/qpusim.c`, a QPU interpreter (Mesa's unpacker; the instructions, uniforms and TMU the programs use; it holds them to 4-thread register limits, thread switches, lookups in flight and alignment) runs the program in the simulated GPU; every pixel checked against a reference, in nine cases and every timing variant; 5371 checks. Deliberate faults (a channel's place, the padding, the clamp, the XOR form) are caught.
  - Emulator: the module's compute jobs, their dispatch, uniforms, records and program; refusals; 180883 checks.
  - Kit 40: `Scale` (tests 14 and 15). V3DJob is linked with UnixLib 5.0.3.11-rc10 (`UNIXLIB_DIR` in `build.sh`): the toolchain's UnixLib stopped it at start-up now and then ("EMT trap", in `fopen`); 20 of 20 starts were clean with rc10.

## 0.37: a UIF frame presented in one pass (25 November 2026)

From MESA's figures (V3DRender 0.35, `presenttest`, 1600x1000 window): GPU present 149 fps against 176 for the CPU's plot, about 5 ms of GPU time a present.
- **The cause:** a UIF source (Mesa's tiled layout) was untiled, whole, into the staging buffer, then copied from there to the screen. That's two full passes, each reading and writing the whole frame: about 25.6 MB at 1600x1000, which is close to what the Pi 4's memory gives.
- **Now:** each rectangle of a 32bpp UIF source is drawn from the image's own tile grid straight to the screen.
  - The store's address is moved so that source tile (x, y) lands where the rectangle puts it; the frame ends at the rectangle's right and bottom edges, where the store stops.
  - Only tiles starting inside the rectangle go that way (a tile reaching left of or above it would be written there too). The edge strips above and left of the first whole tile (under 64 pixels deep) are untiled into the staging buffer, only their tiles, then copied as before.
  - A window drawn from (0, 0) of its frame, the usual case, has no edge: one pass, half the memory traffic.
  - The store's base can lie before the screen (a window above the screen's top or left); no pixel written does.
  - A 16bpp UIF source still goes the old way.
- **`v3d_present_rcl`** takes the first tile column as well as the first row.
- **`*V3DRender`'s Presents line** also counts UIF rectangles straight to the screen and the edges untiled.
- **Scaling in the present (MESA's ask):** not in this version. Sampling the source at another size needs a shader draw; V3DRender's lists are load/store only. See the reply in MESA/handoffs.
- **Tests:** host 5285 (a 300x200 UIF frame, six rectangles from anywhere in it, onto 32bpp, 5:6:5 and 1:5:5:5 screens, pixel-exact; the store's base before the screen; lists from a column); cl2d checks the direct UIF list; emulator 173629.

## 0.36: Service_WimpCloseDown's r0; the kit's stray-interrupt check (24 November 2026)

- **Service_WimpCloseDown:** V3DRender closed a task's GPU files whatever r0 said.
  - r0 = 0 means the task is ending (Wimp_CloseDown). Otherwise the task is starting a program within itself (`*Run` from a task, `system()`, or the Filer booting an application such as !DigitalCD's SelectRes and BootTypes) and carries on afterwards.
  - Now only r0 = 0 closes the files.
  - Found reading !DigitalCD for Chris Hughes's CM4. It's not his crash: the Filer has no GPU files.
- **Kit (V3DJob):** the closing "no stray interrupts and no MMU errors" check counted since V3DRender loaded, so it failed after any program's empty interrupts (the owner's browser left 73,363). It now counts only this run.
- **Tests:** emulator 173605 (test_036_closedown; the emulator's Wimp_ReadSysInfo 5 can now give a task); host 5271.
- **Kit 39.**

## 0.35: the GPU's memory on first use; FreeOnly (24 November 2026)

Chris Hughes's 4 GB CM4 (0.34 log):
- **The log:** start-up, the desktop, then Configure using the GPU 2.5 minutes later, with **no GPU interrupt** before then. So the errors he sees at start-up aren't V3DRender's interrupt.
- **The suspects:** what V3DRender does at load, on a machine with most of its RAM above 1 GB:
  - OS_Memory 12 runs above 1 GB, which RISC OS empties by moving other modules' pages;
  - the 256 MB address-space reservation.
- **The owner's choice:** take them only when needed ("default is 2"), and add free-pages-only claiming as well.

- **First use (the default):**
  - At load: checks, power, probe, RISC3D registration, as before.
  - The buffer area, the page table, the binner's reserve and the interrupt (steps 5–7 of the log, then "GPU ready") are taken by `gpu_up`: on the first open (V3DRender_Open or RISC3D's reason 0), or when the desktop's 2D is turned on (`*V3DRender 2D`, RISC3D reason 5, `2D` option or `V3DRender$2D`).
  - Before then:
    - `*V3DRender` and reason 4 say "none yet: taken when a program first uses the GPU (up to N MB)";
    - V3DRender_Info r4 is the size that will be asked for;
    - `*V3DReset` has nothing to reset;
    - Debug 0 gives no PTE;
    - Service_PagesUnsafe/Safe are ignored.
  - Once taken, they're kept until V3DRender is killed.
  - If the interrupt can't be claimed at that point, V3DRender polls, as with NoIRQ, rather than failing the program.
- **`Early`:** everything at load, as before.
- **`FreeOnly`:** a run recommended by OS_Memory 12 is taken only if every page is in the free pool. The kernel's RecommendPage passes over only unavailable, required and reserved pages, so pages in use are recommended too, and claiming them makes RISC OS move them.
  - How it checks: OS_DynamicArea 25 (PMP_GetPages) by physical page on area 6, the free pool. A page that isn't the pool's keeps PMP index -1.
  - Otherwise the search starts again just past the page in use (its PA from OS_Memory 64), up to 512 times. Then any free page is taken (above 1 GB or not); for the page table, any free run below 4 GB.
  - `*V3DRender` shows "FreeOnly: runs passed over (in use)".
- **The page table's fallback** (no run above 1 GB) is now the same search from 0, below 4 GB as before.
- **The log's first-interrupt line** printed "&&" before each status (0.34). Fixed.
- **Tests:**
  - Emulator 167766: test_035_first_use covers nothing at load, the steps, Info, the status, `*V3DReset`, Debug, the first open, 2D on, finalising unused, and FreeOnly against pages in use with and without the option.
  - The earlier tests load with `Early`.
  - Host 5271.
- **Kit 38:** as kit 37, needing 0.35.

## 0.34: no SWIs in IRQ mode (Chris Hughes's CM4 boot) (24 November 2026)

Chris's 0.33 start-up log, two boots:
- **With the interrupt claimed:** start-up went through "ready", the first Service_WimpCloseDown and the first mode change, then the machine stopped. No "first GPU interrupt" line was written.
- **With NoIRQ:** it booted. Later a program opened the GPU through RISC3D, which made reasons 0, 1 and 4, and the module was finalised normally. So the fault needs V3DRender's interrupt.

- **Cause found:** irq_c (the device-vector handler) runs in IRQ mode, and it made SWIs there:
  - OS_AddCallBack, to note the first interrupt in the log (since 0.27);
  - OS_ReadMonotonicTime, if `plat_time_ns` ever fell back to centiseconds.

  A SWI from IRQ mode overwrites SVC mode's r14 and SPSR. If the interrupt stopped SVC code (as at boot, where most of the work is in SWIs), that code later returned through the wrong r14: "abort on instruction fetch at &0", "trap while in trap handler".

  With the log turned on that explains the first boot exactly: the crash came before the callback could write its line. Before 0.27 the handler made no SWI on these paths, so the crash Chris had before then may have another cause. The next log will show.
- **Fix:** `irq_entry` switches to SVC mode (interrupts still off), keeping SVC's r14 and SPSR on its stack, runs irq_c there, and puts them back before returning in IRQ mode. Any SWI on the interrupt path is now safe.
- **More in the log:**
  - The first GPU interrupt's line gives the GPU's core and hub status and whether a job was running, read in the handler before they're cleared.
  - "First program opening the GPU" gives how many interrupts came before it, and how many had nothing to do. None are expected before a program.
- **Tests:**
  - The emulator now fails any SWI made in IRQ mode, and checks SVC's r14 and stack across every interrupt. 0.33 fails these: 2 failures, both on the logged first interrupt.
  - Emulator 149295, host 5271.
- **Kit 37:** as kit 36, needing 0.34.

## 0.33: the start-up log and diagnostic options at boot (23 November 2026)

Chris Hughes's CM4 Ne.X.T: V3DRender works when turned on from Configure's RISC3D window, and turns off cleanly, but the machine still stops ("trap while in trap handler") when V3DRender loads at boot. No log from it yet.

- **`V3DRender$Options`:** read when V3DRender is loaded with no options, as RISC3D's !Boot loads it. So NoIRQ, NoRISC3D, LowMem, NoWFI, Size and Log can be given at boot. Options in the command tail still win.
- **The log goes on past "ready":** after start-up, each of these is logged the first time it happens:
  - registering with RISC3D, and its answer;
  - RISC3D loaded again;
  - RISC3D's first call for each reason;
  - the first program opening the GPU;
  - the first mode change (starting and done);
  - the first Service_WimpCloseDown;
  - the first GPU interrupt (as in 0.27).

  Nothing is written from page-moving service calls. A machine that stops later in its boot now shows how far it got.
- **Tests:** emulator 101832 (the variable used only with no command tail; the later events logged once each). Host 5271.
- **Kit 36:** as kit 35, needing 0.33.

## 0.32: PRESENT's red and blue in 64K-colour modes (23 November 2026)

From MESA's first Pi test of 0.31 (riscos-mesa `tests/presenttest.c`, owner's Pi 4):
- **What worked:** 16M colours and 32K colours were right. The menu stayed on top. The rate was 565 frames a second against 66 with the CPU plot. 16,225 presents, no MMU errors, timeouts or resets.
- **What didn't:** in `C64K` (5:6:5, ModeFlags bit 7, bit 14 clear) red and blue were swapped. Blue came out as &001F, where it should be &F800.

- **Cause:** the GPU doesn't swap R and B for a 3-channel format.
  - 0.31 asked for the swap on the store to the 5:6:5 screen (BGR565), and the hardware ignored it.
  - Mesa's v3dv says the same ("we can't swap R/B on 3-channel images", commit 7f3e79ef9f1).
  - The format itself was right: BGR565 has red at the top, as Vulkan's R5G6B5_PACK16.
- **Fix:** the source's swap and the screen's are combined and done on a load in RGBA8 (4 channels), never on a store.
  - An RGB565 source that needs a swap is first copied whole into the staging buffer as RGBA8, as a UIF source is.
  - No store asks for a swap any more, for any screen.
- **Tests:**
  - The host model now ignores R/B swap on format 7, as the hardware does.
  - The 5:6:5 TBGR case is checked with an ABGR source, and with MESA's exact pixel (blue gives &F800). 0.31's code fails these.
  - cl2d's 1:5:5:5 TRGB list now expects no swap on the load or the store, as the two cancel.
  - Host 5271; emulator 92557.
- **Kit 35:** as kit 34, needing 0.32.

## 0.31: DRM_IOCTL_RISCOS_PRESENT, EGL's swap on the GPU (23 November 2026)

Asked for by MESA (EGL's window swap) and agreed by RISC3D: the GPU copies a program's finished frame to the screen, instead of EGL plotting a sprite with the CPU.

- **The ioctl:** `DRM_IOCTL_RISCOS_PRESENT`, `'R'` nr 4, `_IOC_WRITE`, 48 bytes. The struct is MESA's suggestion, with the padding before `rects` made explicit (`pad`, must be 0), and a third flag, `SRC_UIF_XOR`. In `include/drm/drm.h`; described in docs/INTERFACE.md.
- **Rectangles:**
  - Up to 256 a call, in screen pixels from the top left, each with its source pixel.
  - Each is clipped to the screen and to the source.
  - Each becomes one render job of 64x64 tiles: each tile is loaded from the source and stored to the screen, with no shaders and no binning, as the desktop's copies are. A frame too big for one list is split into bands of tile rows, each a job with the whole frame's header.
- **Formats:**
  - Sources: ABGR/XBGR8888 and ARGB/XRGB8888, raster or UIF (Mesa's tiled layout, plain or XOR); RGB565.
  - Screens: 32bpp TBGR/TRGB (alpha or not); 16bpp 5:6:5 (ModeFlags bit 7) and 1:5:5:5, each TBGR/TRGB.
  - The conversion is done by the load's and the store's own formats and R/B swaps. Alpha is forced to 1.
  - Other screens: -EINVAL.
- **UIF sources** can only be loaded from their start. So a UIF frame is first untiled whole into a raster staging buffer (kept, grown in MB), and the rectangles are copied from there.
- **The screen is read each call:**
  - the mode from the VDU variables;
  - the framestore from GraphicsV 9;
  - where the VDU writes from VDU variable 148, turned into a physical address with OS_Memory 65, so the bank OS_Byte 112 chose is followed.
  - A screen the CPU caches gives -EBUSY.
- **Ordering:**
  - The jobs go on the calling program's render queue, after its earlier jobs on the source (implicit) and after `in_sync`. `out_sync` is signalled when the last one finishes.
  - All rectangles clipped away: `out_sync` is signalled at once.
- **Other answers:**
  - `rect_count` 0 checks the screen (and the source, given a handle) without drawing.
  - `VSYNC`: -EOPNOTSUPP. It couldn't be done without waiting; EGL uses OS_Byte 19 itself.
  - -ENOTTY where it isn't offered.
- **Independent of desktop 2D:**
  - PRESENT has its own internal file: its lists (256 KB in four parts, each part reused once its last job has finished), its own mapping of the framestore (remapped when the framestore moves) and the staging buffer.
  - It's closed with the last program.
  - Internal files are no longer counted as programs anywhere: open files, `*V3DPower`, 2D's "program open" rule, and the pool.
- **The core:** `v3d_submit_render` (a render job from the core, with BOs by index) and `v3d_present_rcl` (v3d_2d.c, the per-tile list with separate load and store words).
- **`*V3DRender`** shows a "Presents:" line: rectangles, jobs, UIF frames untiled, checks, rectangles off the screen, and refusals with the last error.
- **Tests:**
  - Host 5268. The lists are carried out as the GPU would (formats, raster and UIF layouts, swaps, alpha) into a stand-in screen, and compared with one drawn pixel by pixel. Covered:
    - partial, off-screen and over-the-edge rectangles;
    - a second bank;
    - ARGB onto TRGB, XBGR onto TRGB, RGB565 onto 5:6:5 both orders, and onto 1:5:5:5 both orders;
    - a 100x70 UIF frame;
    - the errors, `out_sync` and `in_sync` ordering, the parts of the list buffer, a framestore move, and the file closed with the last program.
  - cl2d.py checks a 1:5:5:5 present list and a UIF untiling list against Mesa's packet XML (formats 45 and 27, memory format 4, height 9 UIF blocks, R/B swap, alpha 1).
  - Emulator 92557, through the module: the screen read from the VDU variables, GraphicsV 9 and OS_Memory 65, with the jobs started. Covered:
    - 32bpp, 5:6:5 and 1:5:5:5 TRGB;
    - 4K colours and 8bpp refused;
    - VSYNC, a cached screen, the VDU outside the framestore and a bad handle;
    - the status line;
    - no file left open.
- **Not checked on the Pi yet.** 16bpp UIF follows the same rule as 32bpp but has no model in the tests.
- **Kit 34:** as kit 33, needing 0.31.

## 0.30: the 128 MB area clamp; BO and handle tables that grow; refused buffers counted (23 November 2026)

From RISC3D, passing on David Sharp's ports (ioquake3, Mupen64Plus, dhewm3) on a Pi 4 with RISC OS 5.30 and V3DRender 0.26. Both claims checked against the code first.

- **The buffer area's real size.**
  - *Claim:* on RISC OS 5.30, unless DAClamp has run first, the area stops at 128 MB, and BOs past it fail with "claim any failed: OS error &1D1"; `*V3DRender` still shows 262,144 KB.
  - *Confirmed:* `pmp_create` took the size it asked for as the size it got. OS_DynamicArea 0 returns the clamped maximum in R5, which was ignored, so `area_pages` covered address space the area didn't have.
  - *Fixed:*
    - The area's size is now R5.
    - The clamp for areas with a given maximum (OS_DynamicArea 8, R2) is lifted just while V3DRender makes its area, then put back to what it was. Nothing else in the system changes.
    - If it can't be lifted (an older OS), V3DRender uses what it got.
    - `*V3DRender`'s "Buffer memory" says when RISC OS gave less than was asked for. V3DRender_Info r4 is the real size.
- **4,096 handles a file and 8,192 BOs.**
  - *Claim:* Doom 3 makes about 5,300 BOs; CREATE_BO returns -ENOSPC past 4,096 handles, and the game crashes.
  - *Confirmed:* fixed tables, `V3D_MAX_HANDLES` 4096, `V3D_MAX_BOS` 8192.
  - *Fixed:* both are now tables that start at 1,024 and double as needed, up to 65,535 (indices are 16 bits).
    - Growing is done in SVC: a new table, the old copied in, then the pointer swapped with interrupts off (the interrupt handler reads BOs) and the old freed.
    - A free-slot hint keeps finding a BO cheap with thousands in use.
- **Refused CREATE_BOs are counted and logged.**
  - Each is counted by reason: no handle, BO table full, no room in the area, or no memory from RISC OS. The first of each kind goes in the log, and the size of the last refusal is kept.
  - `*V3DRender` shows the BO table ("buffers (BOs): N of M (grows to 65535)") and a "refused" line when there are any.
  - Statistics gain `bo_refused, refused_handles, refused_table, refused_space, refused_memory, refused_last_bytes` at the end.
- **Tests:**
  - Host 5142: 1,500 BOs in one file, so both tables grow from 1,024 to 2,048 with every BO and its contents still where they were; refusals counted for a BO too big for the area, for RISC OS giving no memory, and for a file with no handle left.
  - Emulator 86752: RISC OS 5.30's 128 MB clamp emulated; the area gets its 256 MB and the clamp is put back; with a 64 MB clamp V3DRender can't lift, it uses 64 MB and says so in `*V3DRender` and Info r4.
- **Kit 33:** as kit 32, needing 0.30.

## 0.29: "Z-layer complex overlays" in Configure's RISC3D window (23 November 2026)

The owner asked for overlays layered as on Linux, in a way that stays compatible with VideoOverlay. On the native Pi this was already in the OS: BCMVideo (`s/GVOverlay`) creates VideoOverlay's overlays as firmware (dispmanx) layers.
- In a 32bpp alpha desktop mode they are Z-Order: at layer -192 and below, under the desktop (which the firmware puts at -127), seen through VideoOverlay's transparent hole. GraphicsV 28 orders several.
- Otherwise they are Basic, at layer 1024 over everything.
- BCMVideo offers alpha modes only with `framebuffer_ignore_alpha=0` in config.txt.
- Tested on the owner's Pi 4 through TestAgent, with config.txt backed up first:
  - before: Basic;
  - with the line, after a restart, in `C16M LABGR`: colour bars in a window, covered properly by a menu and a Filer window, and the desktop drawn correctly.
- The owner named it "Enable z-layer complex overlays".

- **Reason 4's hardware text gains a line**, so Configure's RISC3D window shows the real state:
  - `Z-layer complex overlays`, with one of:
    - "on: video overlays behind the desktop, under its windows and menus" (the desktop mode has the alpha flag);
    - "off: available in this mode's alpha form" (OS_CheckModeValid accepts the current mode with ModeFlags bit 15);
    - "off: needs framebuffer_ignore_alpha=0 in config.txt and a restart";
    - "off: needs a 16 million colour desktop".
  - From OS_ReadModeVariable and OS_CheckModeValid; nothing is changed.
- Turning it on and off is RISC3D's part (a handoff): the config.txt line and the alpha mode. V3DRender has no part in display overlays.
- **Tests:** emulator 77477 (all four states; the alpha form asked of OS_CheckModeValid is the current mode with &8000 added). Host 2129 (unchanged).
- **Kit 32:** as kit 31, needing 0.29.

## 0.28: desktop 2D switched from Configure's RISC3D window (23 November 2026)

From RISC3D, at the owner's request: turn the desktop's 2D on and off in Configure's RISC3D window rather than with a command (RISC3D 0.10, !RISC3DSetup 1.07, DRIVER-GUIDE "Desktop 2D").

- **Registers with flags bit 4** (`1 | 8 | 16`): "can do the desktop's 2D on the GPU and switch it while running". RISC3D 0.09 and older ignore the bit.
- **Driver reason 5, desktop 2D:**
  - In: r1 = -1 to read, 0 off, 1 on, 2 on without waiting.
  - Out: r0 = the state now (0, 1 or 2).
  - On failure, V set with an error: &823E0C if 2D was asked for and didn't start; &823E0D for a state it doesn't know, which changes nothing.
  - RISC3D calls it from RISC3D_Desktop2D in the window's task, and from a transient callback after V3DRender registers, with the saved `RISC3D$2D`.
- **One path:** `*V3DRender 2D off|on|async` and reason 5 now share `desktop_2d`, so `*V3DRender` and the window always agree.
  - `*V3DRender 2D on` (or `async`) now gives an error if 2D couldn't be started. Before, it silently stayed off.
  - Asking for the state already in force does nothing, except that `off` always releases GraphicsV, as after a GPU failure.
- `V3DRender$2D` and the `2D`/`2DAsync` load options are unchanged. A saved `RISC3D$2D` arrives later, so it wins.
- **Tests:** emulator 77472: registration flags 25; reason 5 reads off; on and async are claimed and agree with `*V3DRender`; `*V3DRender 2D off` is read back as off by reason 5; an unknown state gives an error and changes nothing; off after a GPU stop releases GraphicsV. Host 2129 (unchanged).
- **Kit 31:** as kit 30, needing 0.28.

## 0.27: a start-up log that survives a crash; diagnostic load options (23 November 2026)

From RISC3D: Chris Hughes's CM4 (R-Comp Ne.X.T) still gives "Internal error, trap while in trap handler: abort on instruction fetch at &00000000" at start-up with V3DRender 0.24. The earlier test build gave the same. RISC3D asked for a log that survives the crash and an option to skip the interrupt.

- **`Log <file>`, or `V3DRender$Log`:**
  - Each start-up step goes into the file as it begins: 1 checks, 2 map, 3 power, 4 probe, 5 memory, 6 init, 7 interrupt, 8 RISC3D, ready.
  - The file is opened, written and closed for each line, so it is complete up to the moment of a crash, and can be read after restarting without !RISC3D.
  - Each line has the monotonic time and the version. The file is created as Text and added to at every start-up.
  - It also records the load options and the RAM (OS_Memory 8), HAL_IRQClear's address and static base, and a failure's error number and text, before the clean-up. It records the first GPU interrupt, from a callback, since files can't be touched in the handler, and "final" when the module is killed.
- **`NoIRQ`:** the device vector isn't claimed and HAL_IRQEnable isn't called. Waits, and every V3DRender_Ioctl, poll the GPU's interrupt status instead, so programs still work. This separates an interrupt problem from a power or memory one.
- **`NoRISC3D`:** V3DRender doesn't register with RISC3D.
- **`LowMem`:** no OS_Memory 12 requests for pages above 1 GB; buffers and the page table come from anywhere.
- **Options are whole words.** 0.09-0.26 took any word starting "no" as NoWFI.
- **Tests:** emulator 77366:
  - every step, the options and RAM, and HAL_IRQClear in a Text file, appended;
  - the first interrupt noted once, and "final";
  - `V3DRender$Log`; a start-up failing at step 5 logs its error before the clean-up's "final (fatal)";
  - no file unless asked for;
  - NoIRQ: no vector, and a job that finishes with no interrupt is seen by polling;
  - NoRISC3D: RISC3D not called;
  - LowMem: no range request above 1 GB.
  - Host 2129 (unchanged).
- **Kit 30:** as kit 29, needing 0.27.

## 0.26: no memory calls inside GraphicsV; GFXH-1897 (22 November 2026)

From Rob Heaton's V3DDriver development log, read against V3DRender.

- **Nothing inside a GraphicsV call claims or gives back RISC OS memory.**
  - Each `OS_DynamicArea` 21/22 call tells the Wimp memory has moved (Service_MemoryMoved). Inside a GraphicsV call, the Wimp is still in the middle of its redraw. Rob found this was what froze V3DDriver whenever the Task Manager was open.
  - V3DRender's 2D buffers were always claimed at `*V3DRender 2D on`. But the desktop's copies and fills go through the driver's ordinary submit path, and its housekeeping could still claim or release memory: topping up the binner's overflow memory, giving back a finished program's buffers, and (0.25) giving back kept pages to make room for a new screen mapping.
  - Now, while V3DRender is inside GraphicsV (`no_page_ops`):
    - freed pages stay kept even past the pool's limit;
    - a new screen mapping goes only where no kept pages are, and if there is no such place the operation is left to the CPU;
    - nothing is claimed;
    - the binner's memory isn't topped up.
  - The postponed work runs from a transient callback (`OS_AddCallBack`) as RISC OS leaves SVC mode, or at a program's next call into V3DRender, whichever comes first. The callback is removed on `*RMKill`.
  - 0.21's rule (no desktop 2D while a program has the GPU open) hid most of this. Without this change, relaxing that rule would have exposed it.
- **GFXH-1897:** on V3D before 7.1, writing L2TCACTL while an L2T flush is still pending clobbers the flush. Cleaning the GPU's caches (after a compute job, and for the cache-clean queue) now waits for any pending L2T flush first. This is the same change as Linux's "drm/v3d: Wait for pending L2T flush before cleaning caches" (Igalia, May 2026, in a series to fix Pi 4 freezes). Rob made it in V3DDriver too. The series' other patches are for Linux's runtime power management, which V3DRender doesn't have.
- **Checked against Rob's log and already right:**
  - core and hub interrupts both acknowledged on the one level-triggered line, and the device vector always claimed;
  - a running V3D recognised from the hardware, not the firmware's clock flag (which always reads off);
  - the VDU write address forgotten at GraphicsV 2 and Service_PreModeChange;
  - one-pass scrolls in his per-axis order;
  - buffer pages mapped Normal non-cacheable (bit 5 alone);
  - a DSB before each job starts, and only SLCACTL's documented bits written.
  - Not needed: his 510-tile bands (a V3DRender list holds about 4,000 tiles; a 4K screen is 2,040).
- **Tests:**
  - Host 2129: inside GraphicsV a close past the limit keeps its pages; a BO needing claims is refused with nothing claimed or released, while one that fits kept pages is made; an import goes clear of kept pages; the overflow memory isn't topped up and trimming waits; outside, it is all done; the last program closing inside leaves its pages until outside. Also a simulated pending L2T flush that the clean must wait for. Removing either fix fails the tests.
  - Emulator 54154: a closed program's finished job, released by the desktop's next fill, makes no OS_DynamicArea call during the fill. One callback is asked for, not repeated while pending; it preserves every register and gives the pages back. Without the GraphicsV guard, 4 checks fail.
- **Kit 29:** as kit 28, needing 0.26.
- **Release notes** (`release-notes/v0.26.md`, after the tag; the module is unchanged): everything since 0.16, the last published release, with the owner's RISCOSmark results (Rectangle Copy 519 with 2D off, 3,679 with it on, at 1920x1200). The README's status is brought up to 0.26.
- **Credit to Rob Heaton** (after the tag; the module builds byte-for-byte the same): `riscos/module.c`'s header now says its interrupt handling (device 10 with the private word, HAL_IRQClear called directly) and the refusal to load beside V3DDriver follow V3DDriver, and that 0.26's GraphicsV rule comes from his log. NOTICE item 3 says the same. The other files taken from his work already said so: `riscos/plat_pi4.c`, `core/v3d_2d.c` and `riscos/twod.c`.

## 0.25: freed GPU memory kept for the next buffer (22 November 2026)

From riscos-mesa and the web browser (Strada's profile on the Pi, 22 Nov). About 5% of the web page task's busy time was in `DRM_IOCTL_V3D_CREATE_BO`, the largest item in the GPU library. WebKit and Skia make and drop textures and render targets all the time while a page scrolls.

- **Why each one cost so much:** every CREATE_BO claimed its pages from RISC OS (`OS_Memory 12` for runs above 1 GB, then `OS_DynamicArea` 21/22 claim and map), and every GEM_CLOSE gave them back. Those specific-page claims are also what makes RISC OS move other memory's pages: the "Pages moved by the OS" that 0.23 follows, each of which makes the GPU wait.
- **The page pool:**
  - A freed BO's pages now stay claimed and mapped where they are, up to 16 MB, while a program other than the desktop's 2D has the GPU open. Their GPU page-table entries are still removed.
  - The next BO of the same kind (cached for the CPU or not) that fits in kept pages uses them, with no OS call. The search tries 1 MB- and 64 KB-aligned places first for big BOs, then any.
  - Kept pages of the other kind in a BO's place are given back and claimed again with the right mapping.
  - New places and imported memory go clear of the kept pages where there is room.
  - If RISC OS can't supply a BO's pages, the kept pages go back and the claim is tried once more.
  - When the last program closes, everything kept goes back. `*V3DRender pool <MB>` sets the limit (0 keeps none).
- **Zeroing:** a new BO still starts all zeroes, as on Linux. The pages are now written in 64-byte STM bursts, which suit the uncached (bufferable) mapping better than memset's single words.
- **A BO still used by a queued or running job** already kept its pages and PTEs until that job was released (since 0.01: jobs hold references). Mesa's third suggestion needed no change.
- **`*V3DRender` shows:**
  - "kept for reuse (KB)" and its limit;
  - "Buffers made": how many, how many came wholly from kept pages, pages reused and claimed;
  - the average CREATE_BO time and its zeroing part.
  - Configure's RISC3D window (reason 4) adds the kept amount to "GPU memory".
  - The statistics block gains `bo_creates, bo_from_pool, pages_reused, pages_claimed, create_ns, zero_ns` at its end.
- **Tests:**
  - Host 2103: reuse in place with no claim and zeroed; a smaller BO in a bigger freed one; cached and uncached kept apart; the limit; a failed claim gives the pool back and succeeds on the retry; two failures give ENOMEM with nothing kept; nothing kept with only the 2D file open; everything back at close.
  - Emulator 54122: GEM_CLOSE keeps the pages, and the next BO gets them zeroed with no claim; nothing kept after the last close; `*V3DRender pool`.
- **Kit 28:** as kit 27, needing 0.25.

## 0.24: start-up that says how far it got; safer when it fails (22 November 2026)

For the Compute Module 4 in an R-Comp Ne.X.T (Chris Hughes, via RISC3D). At start-up with !RISC3D it reports "Internal error, trap while in trap handler: ... abort on instruction fetch at &00000000". It probably has PackMan's V3DRender 0.15 or 0.16, from before 0.20's power-domain fix.

- **`V3DRender$Step`:** start-up sets it as it goes: `1 checks`, `2 map`, `3 power`, `4 probe`, `5 memory`, `6 init`, `7 interrupt`, `8 RISC3D`, `ready`. If a machine stops during start-up, `*Show V3DRender$Step` afterwards says which step it was.
- **A start that fails part way no longer tears down a GPU it never set up.** If the buffer area or page table couldn't be made, older versions ran the full shutdown (v3d_fini) on a device that was never initialised. Now only the V3D's interrupts are turned off.
- **The interrupt handler** runs V3DRender's code only once the device is set up, and never calls a null HAL routine. If `OS_Hardware` gives no HAL_IRQClear, start-up stops with an error rather than jumping to 0 at the first interrupt.
- **Tests:** emulator 54119:
  - V3DRender$Step follows every step to "ready";
  - with no buffer area at all, start-up fails at "5 memory", returns the error, and leaves nothing claimed (no device vector, no areas).

## 0.23: imported memory follows pages the OS moves (21 November 2026)

- **The likely cause of the web browser's broken GPU drawing** (render jobs hanging, frames lost, MMU errors, and with 2D off too):
  - RISC OS can move a physical page of any memory that isn't locked. It copies the page and remaps its logical address, for example to give a dynamic area the specific pages it asked for. V3DRender's own `OS_Memory 12` claims for buffers above 1 GB ask for exactly that.
  - Memory a program imports (`DRM_IOCTL_RISCOS_IMPORT_MEMORY`, the browser's EGL_RISCOS_image_memory) is used by the GPU through the physical pages it had at import. After a move, the GPU kept writing the old pages, which now belonged to someone else.
  - On the owner's Pi, a hung render list was found overwritten with pixel words (&FFFFFEFF ...): a later V3DRender buffer had been given a page the browser's frames still mapped.
- **The fix: Service_PagesUnsafe / PagesSafe**, the OS's own notice for anything doing DMA, and their 64-bit forms &E3 / &E4.
  - On *Unsafe*, if any imported BO uses one of the pages, no new job starts. The jobs running are waited for (the interrupt polled, up to 1 s).
  - On *Safe*, those BOs' pages take their new physical addresses, their GPU page table entries are rewritten, and jobs start again.
  - Inside a 64-bit pair, the 32-bit calls are ignored: they list only some of the same pages.
  - `*V3DRender` shows "Pages moved by the OS" when it has happened.
- **Tests:** emulator 54105, with an imported page moved by Unsafe64 and Safe64:
  - a job submitted in between doesn't start until Safe64;
  - the 32-bit Safe inside the pair changes nothing;
  - the moved page's PTE points at its new place and the others stay;
  - the counter.
- **Kit 26:** as kit 25, needing 0.23.

## 0.22: `*V3DRender` could abort when showing an MMU error (21 November 2026)

- **The fault:** the MMU error line's client name ("L2T", "TLB", ...) and the 2D line's reason why the screen can't be used came from tables of string pointers. The module isn't relocated, so those pointers were link-time addresses.
  - Printing one read whatever memory that was: on the owner's Pi the browser report showed "client d ãitã=".
  - Once the browser had closed and that memory was unmapped, `*V3DRender` aborted in OS_Write0: "Internal error: abort on data transfer at &FC033AD8".
- **The fix:** both are switches now, and no other tables of pointers are left in the module.
- **Tests:** emulator 54099, including an MMU error (PTI, client 3, page &1234) shown as "client TLB". The old module, given the same test, reads unmapped memory.
- **Kit 25:** as kit 24, needing 0.22.

## 0.21: no desktop 2D on the GPU while a program has it open (21 November 2026)

- The web browser (Strada, WebKit compositing on the GPU into imported memory) reported that with `*V3DRender 2D on`, its GPU drawing went wrong:
  - render jobs hung and were reset (8 timeouts, 7 resets);
  - there were MMU errors at GPU page 0;
  - frames were lost: missing and stale regions, tiles of noise.
  - With 2D off, the same build drew right.
  - The 2D work was 407 fills on the GPU, never declined for 3D work ("0 GPU busy with 3D"). In waited-for mode a 2D job runs alone between the browser's jobs, so the cause isn't simply two jobs on the GPU at once, and it isn't found yet.
- **Until it is found, the desktop's copies and fills stay on the CPU while any program has a V3DRender file open.** V3DRender's own 2D file doesn't count. `*V3DRender` counts these as "a program using the GPU".
- `*V3DRender 2D alongside on|off` (default off) allows 2D beside programs again, for finding the cause.
- **Tests:** emulator 54094: with a program's file open a fill is left to the CPU; alongside on, it's claimed; after the program closes, it's claimed; the counter.

## 0.20: hardware facts for Configure's RISC3D window; V3D power domain first (21 November 2026)

- **RISC3D reason 4, "hardware"** (RISC3D 0.09, DRIVER-GUIDE §5). The owner asked that Configure's RISC3D window report what the GPU supports without a program running.
  - The GL figures come from riscos-mesa's GPUProbe.
  - V3DRender registers with flags bit 3 and answers reason 4 with lines of `label TAB value LF`:
    ```
    GPU            V3D 4.2, revision 14 (the Pi 4's VideoCore VI)
    Clock          250 MHz now (up to 500 MHz, raised while programs draw)
    GPU memory     2048 KB in use, all above 1 GB, of 256 MB
    Largest image  4096 x 4096 (textures and render targets)
    Desktop 2D     off (*V3DRender 2D on)
    ```
  - r1 points to a buffer and r2 is its size; r2 comes back as the size needed. The text is cut to fit and always ends with a 0. RISC3D 0.08 and older ignore flags bit 3.
- **The firmware's V3D power domain is turned on before any V3D register is read.**
  - RISC3D passed on a report (Chris Hughes, Compute Module 4): "Internal abort" at various locations at start-up with !RISC3D, and no V3DDriver installed.
  - 0.19 and older first read the core's IDENT0 to see whether the V3D was already running. They turned the domain on only after that, and only if it wasn't. If the firmware leaves the reset released and the bus gates open but the domain off, that read can end in an asynchronous external abort, reported later wherever the CPU happens to be.
  - Now a domain the firmware reports off is turned on first. V3DRender leaves it on, so on a reload it is already on and nothing changes. A firmware without the domain interface answers ~0, and nothing changes there either.
  - This is a likely cause of the CM4 abort, but it isn't confirmed.
- **Tests:** emulator 54082 checks:
  - registration flags 9;
  - reason 4's size query, its full text, and a 20-byte cut with nothing written past it;
  - a V3D whose domain is off, with the reset released and the gates open: 0.19 read its registers 34 times before turning the domain on; 0.20 reads none.
- **Kit 23:** as kit 22, needing 0.20.

## 0.19: 2D measured on the Pi; limits from the measurements (20 November 2026)

Measured on the owner's Pi 4 through TestAgent: native RISC OS 5, 1920x1200 at 32bpp, ARM at 1800 MHz.

- **Where an op's time goes.** V3DRender's own cost is about 5 us an op: building the list under 1 us, submitting 1 us, the checks the rest. A GPU job costs about 5 us plus about 4 us a 64x64 tile; the clock (250 or 500 MHz) makes no difference. Large copies and fills are memory-bound, and the GPU is 1.3 to 2 times the CPU, which copies the screen at about 4 GB/s itself.
- **Not waited for (async):** a claimed op costs the caller 4 to 7 us, whatever its size.
- **New default limits, from the measurements.** The GPU is level with the CPU at 16x16 and ahead from there, so:
  - copies from 1,024 bytes and 8 rows (Rob's V3DDriver used 2,048 and 16);
  - fills from 4,096 bytes and 16 rows, with no rule per tile (Rob's used 16,384, 32, and `bytes + 15 x rows >= 4,500 x tiles`).
  - `*V3DRender 2D limits` with no numbers now goes back to these.
- **`*V3DRender`** shows the time per claimed op: in GraphicsV, list, submit and wait, in microseconds. It also shows the time per op left to the CPU. The core keeps `us_build`, `us_submit` and `us_wait`.
- **`*V3DRender 2D zero`** sets the 2D counters and times back to 0.
- **Kit 22:**
  - Time2D (Obey, runs Time2DProg) times 15 sizes of copy and fill on the CPU and on the GPU, with the limits off, plus three not waited for. It writes the wall time per op and V3DRender's split to Time2DOut.
  - Draw2D's labels no longer say which sizes the CPU takes.
  - Check, Desk2D and Time2D need 0.19.
- **Tests:** emulator 49443 checks:
  - a 32x32 copy is claimed under the new limits and a 15x15 one isn't;
  - the timing line;
  - `2D zero`.

## 0.18: faster desktop 2D (20 November 2026)

The owner asked for the 2D work to be optimised wherever possible.

- **Command lists written a word at a time.** Each tile's commands are built once and copied for every tile, changing only its position. The list buffer isn't cached by the CPU, so this means a quarter as many memory writes. A copy's tile is 32 bytes, eight word writes. A fill's tile is padded with a NOP to 20 bytes, and its clearing tile to 24, so every tile stays word-aligned. A list built at an unaligned address is still built byte by byte, and the tests check both give the same list.
- **Bank flips are cheap.** A program that flips between two screen banks each frame tells the driver through GraphicsV 6. Before, each flip made the next copy read the VDU variables, ask GraphicsV 9 and check the screen mapping again. Now only the write position moves; the cached check on dynamic area 2 is still made. The framestore is remembered from the last full check, and a flip to the same bank costs nothing. `*V3DRender` counts bank changes.
- **`*V3DRender 2D limits [copy-bytes copy-rows fill-bytes fill-rows fill-bytes-a-tile]`** sets the sizes below which the CPU does the work; with no numbers it goes back to Rob's. `*V3DRender` shows the limits when they aren't Rob's. This is for finding where the GPU starts to win on this driver, whose fills cost half the GPU commands of Rob's.
- **Kit 21:** Draw2D adds part 4, which turns Rob's limits off and times small copies and fills (32x16 up to 256x128 and thin strips) 500 times each. It shows microseconds per operation for the CPU and the GPU; those figures will set new limits. Times now show microseconds each. Check and Desk2D need 0.18.
- **Tests:**
  - sim 2063: the padded lists are the same built aligned and unaligned, and too small a buffer gives 0;
  - cl2d.py: the fill's NOP padding;
  - emulator 49435: three bank flips with no GraphicsV 9 call, each reading its own bank; a cached screen noticed at a bank change; lowered limits taking a 10x10 copy, three numbers refused, and the reset.

## 0.17: the desktop's copies and fills on the GPU (20 November 2026)

The owner asked for Rob Heaton's V3DDriver 2D acceleration inside V3DRender, since the two can't share the GPU. V3DRender now does it itself, written again after V3DDriver (GPL-2.0-or-later; see NOTICE 3), through V3DRender's own queues. **Off by default.**

- **GraphicsV 13 (Render), op 1, copies:** window moves, scrolls and `OS_Plot` block copies. Each one is a single render job: for each 64x64 tile, load the tile buffer from the source and store it to the destination. There's no binning and no shaders. Overlapping copies (scrolls) take one pass, visiting the tiles ahead of the move first (Rob's order).
- **Op 2, solid fills:** taken when every ECF line's OR is all ones and every EOR is the same, which is how `GCOL 0` fills look. The tile buffer is cleared to the colour once, on the first tile (Rob's clear packets); every tile then only stores it. With nothing loaded, the buffer keeps the colour, so this needs half the packets of V3DDriver's clear-and-store for each tile. Patterned fills and other GCOL actions are left to the CPU.
- **Rob's measured limits:**
  - copies need 2,048 bytes and 16 rows;
  - fills need 16,384 bytes, 32 rows, and `bytes + 15 x rows >= 4,500 x tiles`;
  - anything smaller is left to the CPU, which is quicker there.
  - 32bpp is RGBA8 (format 27); the Pi's 16bpp is BGR565 (format 7). At 16bpp a fill colour is widened to 8 bits a channel the way Rob does it, which narrows back exactly.
- **Through V3DRender's scheduler:** a copy or fill never meets a program's 3D job on the hardware. While a program has GPU work queued or running, the desktop work is left to the CPU rather than waiting behind it. The framestore (GraphicsV 9) is mapped into the GPU's MMU once a mode, from its 1 MB boundary, so it uses 1 MB entries. The lists go into one 128 KB buffer kept for good, so nothing is claimed or zeroed per copy.
- **Left to the CPU** when:
  - hardware acceleration is turned off (`OS_ScreenMode 4` bit 2);
  - the screen is cached by the CPU (dynamic area 2 is cacheable): the GPU would miss what is still in the cache;
  - the VDU draws to a bank the display isn't showing, unless GraphicsV 6 said where;
  - interrupts are off, or the screen isn't 16 or 32bpp.
  The mapping is forgotten at GraphicsV 2 and `Service_PreModeChange`. The bank is followed through GraphicsV 6 (R0 = 3). Driver 0, head 0 only. A GPU failure turns 2D off, as V3DDriver does: everything is passed on from then. GraphicsV is released only by `*V3DRender 2D off` or finalisation, not inside its own call while the kernel walks its claimants.
- **Turning it on:**
  - `*V3DRender 2D on` waits for each copy;
  - `*V3DRender 2D async` doesn't wait, and honours GraphicsV's "synchronise" flags. Experimental: a program that reads the screen directly without asking could see it before the GPU is done.
  - `*V3DRender 2D off`; `*V3DRender 2D fills on|off`.
  - At load: the option `2D` or `2DAsync`, or `V3DRender$2D` set to `on` or `async`.
- **Not waited for, four lists in flight:** the buffer is split in four, so up to four copies and fills queue on the GPU while the CPU goes on. A fifth waits for the first four. A list too big for a quarter (a screen of more than about 1,000 tiles) waits for all of them and uses the whole buffer.
- **`*V3DRender`** shows the 2D state and the reason the screen can't be used, if any. It shows the copies and fills by the GPU out of those offered (scrolls, small, patterned), the GPU's tiles, time and waits, and what was left to the CPU and why.
- **Faster submits for every program:** a job's list of BOs is kept in the job itself when there are up to 48 of them, so most submits no longer claim and free RMA (Mesa's jobs usually have fewer than 48 BOs).
- The 2D file belongs to V3DRender: it isn't counted in `V3DRender_Info` r6, `*V3DPower cycle`'s check or the "Files open" line. `*V3DReset all` closes it with the rest, and it is opened again.
- **Tests:**
  - **sim 2060 checks:**
    - mapping (1 MB entries) and bounds;
    - the job is render-only;
    - 800 random copies at both depths and 600 random fills, carried out tile by tile and compared with the CPU's result, so overlapping copies must equal memmove in every direction;
    - every 16bpp colour survives the widening;
    - the four-list ring, a fifth waiting, and a list bigger than a quarter;
    - declined while a 3D job runs; a reset fails the wait.
  - **`test/host/cl2d.py`** decodes the copy, scroll, 16bpp and fill lists with Mesa's `v3d_packet.xml` and checks every packet, tile order and address.
  - **Emulator 49411:**
    - GraphicsV claimed and released;
    - small copies, head 1 and other reasons passed on, and claims return with r4 = 0;
    - the list in the buffer reads the framestore through the GPU's MMU;
    - both banks, a cached screen and acceleration off;
    - `Service_PreModeChange` unmaps;
    - solid, patterned, partial and small fills;
    - a copy the GPU hangs on: reset, 2D stops itself and passes everything on, with GraphicsV still claimed until `*V3DRender 2D off`;
    - the commands and the status lines.
- **Kit 20:** `Desk2D` (which runs the BASIC `Draw2D`) draws each copy and fill on part of the screen twice, with acceleration off (the CPU) and with 2D on. It checks the two are the same, times both 100 times, and does the same not waited for. It writes `Results2D`. Check loads 0.17.

## 0.16: allocated SWI chunk and error block (18 November 2026)

RISC OS Open allocated V3DRender's numbers. This is the only change.

- **SWI chunk &5AFC0** (was the provisional &C3D40): `V3DRender_Info` &5AFC0, `_Open` &5AFC1, `_Close` &5AFC2, `_Ioctl` &5AFC3, `_Reset` &5AFC4, `_Debug` &5AFC5. The names are unchanged.
- **Error block &823E00** (was &81D340): each error keeps its offset (&823E00 "Not a V3DRender file" … &823E0A).
- **RISC3D_Register is found by name** (OS_SWINumberFromString). RISC3D's own chunk moves from the provisional &C3D00 to its allocated &5AF80, and V3DRender registers with either. The number it registered with is kept for deregistering.
- Reserved names (module, `*V3DRender`, `*V3DClock`, `*V3DDump`, `*V3DPower`, `*V3DReset`) are the ones V3DRender already uses.
- Programs are unaffected: they take the ioctl SWI from `RISC3D_Info` r5.
- **Kit 18:** V3DJob calls V3DRender's and RISC3D's SWIs by name, so it works with old and new chunks of either. Test 7 checks the ioctl SWI RISC3D reports is `V3DRender_Ioctl`'s number, whatever it is. BASIC V3DCheck already used names.
- **Tests:** emulator 44412 (the module's chunk word; registration through the name; new error numbers in the refusal tests).
- **Kit 19** (same module): the kit's RISC3D is now 0.05, the one with the allocated numbers (&5AF80; built unchanged from RISC3D's 204bca7), and Check needs RISC3D 0.05. RISC3D asked for this (`2026-11-18-risc3d-allocated-chunk-5AFC0-register-5AF81.md`): RISC3D 0.05 answers only its new numbers. V3DRender 0.16 already registers at &5AF81 through the name.

## 0.15: cache work that no longer costs YSFlight its frames (16 November 2026)

YSFlight's log with `V3DM$Stats` (owner, MesaLibs gpu7, V3DRender 0.13/0.14) showed where its frames went. In each 5 s:

- the GPU was busy for about 350 ms (bin about 12 ms, render about 340 ms, for about 140 jobs);
- but `SUBMIT_CL` took 2.5–3.2 s (about 20 ms each), and `WAIT_BO` 1.3–2.2 s (about 2000 calls).

So about 4.5 s of every 5 s were spent inside V3DRender, and nearly all of it was cache maintenance. YSFlight draws into an imported, cached colour buffer (its window's sprite). That buffer is in every one of its roughly 9 jobs a frame, and was cleaned by address at each submit and invalidated by address after each job. A big window is hundreds of thousands of cache lines each time, and each line costs a trip through L2.

- **The whole data cache, above the kernel's threshold:** `plat_cache_clean` and `plat_cache_inval` now use the kernel's own ARMops (OS_MMUControl 2): `Cache_CleanAll` and `Cache_CleanInvalidateAll`. They are used when the range is at least the kernel's `Cache_RangeThreshold` (1 MB if it gives none), working by set/way through the Pi 4's L1 and L2 (about 17,000 lines) instead of line by line. Smaller ranges stay by address. Without OS_MMUControl 2 (before RISC OS 5.23), it's line by line as before.
- **An invalidate waits for the BO's last job:** a stale BO that another queued or running job will write again isn't invalidated yet. That happens once that job is done, at the file's next request. YSFlight's 9 invalidates a frame become about 1. The CPU can't be reading it meanwhile, because it waits for the job first, and the wait's request does the invalidate.
- **`*V3DRender`** shows the cache work: BOs cleaned and invalidated, invalidates put off, CPU time spent, and how many times the whole cache was done (and from what size).
- **Statistics block** (appended): `cache_ns`, `cache_cleans`, `cache_invals`, `cache_deferred`.
- **Tests:** sim 2012 checks (a cached BO in two queued jobs: cleaned twice, the invalidate put off until the second finishes, then once). Emulator 44411 (the kernel's ARMops stubbed: by address under 1 MB; a 1 MB cached BO cleaned with Cache_CleanAll, at create and at submit, and Cache_CleanInvalidateAll after the job; the status line). Mutations caught.
- **Kit 17:** as kit 16. Test 11's 8 MB cached and imported frames now go through the whole-cache path, and still check every pixel and guard.

## 0.14: clean and invalidate after jobs; the ARM's clock; kit 16 (16 November 2026)

- **Cache maintenance after a job is now clean and invalidate (DCCIMVAC), not invalidate (DCIMVAC).** riscos-mesa asked whether a cached screen imported without `DRM_RISCOS_IMPORT_UNCACHED` is safe. It wasn't quite: while the GPU draws, other tasks can write elsewhere on that screen through the cache, and an invalidate would throw away those writes if they were still in the cache. Clean and invalidate keeps them; lines the GPU wrote are clean since the submit, so they are only invalidated, as before. The same applies to cached BOs and imported sprites. Costs the same per line.
- **`*V3DRender` shows the ARM's clock** and the firmware's most for it, since frame rates on one core depend on it (Linux on a Pi 4 usually runs at 1.8 GHz).
- **Kit 16:** test 11 also times the CPU writing each kind of frame memory (memset, 10 times over 1080p): Mesa writes its vertex data, uniforms and lists into ordinary BOs with the CPU.
- Tests: emulator 43627 (version 0.14; the module has DCCIMVAC and no DCIMVAC; the ARM clock line).

## 0.13: riscos-mesa's four requests; refusing to start, tested (16 November 2026)

riscos-mesa compared V3DRender with Linux's v3d (`MESA/handoffs/2026-11-16-mesa-v3drender-linux-comparison.md`) and asked for four things, in order of value. RISC3D asked that V3DRender refuse to start where there's no V3D, before it goes in RISC3D's one package for every machine.

- **Uncached imports:** `drm_riscos_import_memory.pad` is now `flags`. `DRM_RISCOS_IMPORT_UNCACHED` (1) marks memory the CPU doesn't cache (screen memory, screen banks), and V3DRender then skips the clean at submit and the invalidate after the job. At 1920x1080 that was about 131,000 cache-line operations each way per frame. Other bits are refused with EINVAL; 0.11 and 0.12 already refuse any nonzero `pad`, so a program can try the flag and drop it.
- **Big pages, as Linux:** BOs of 1 MB or more get a 1 MB-aligned GPU address, and BOs of 64 KB or more a 64 KB-aligned one (Linux's `v3d_bo_create_finish`), placed from the top of the area down, so small BOs (first fit from the bottom) don't break up the aligned space. The Pi 4 layer asks OS_Memory 12 for physical runs aligned the same (2^20 or 2^16), falling back to 4 KB. The GPU's MMU then uses 1 MB and 64 KB entries (`v3d_mmu_insert_ptes`, unchanged). Imported BOs keep first fit.
- **GPU time:** each job's time on the GPU (put on it to its interrupt, from the ARM's generic timer, CNTVCT/CNTFRQ; centiseconds if CNTFRQ is unset), per queue, per file and for everyone, as Linux's fdinfo engine statistics. `DRM_IOCTL_RISCOS_FILE_STATS` ('R', 3) returns the file's and everyone's. `*V3DRender` shows everyone's in ms. Cache-clean jobs are timed on the CPU, where they run.
- **After a hang, the innocent jobs run again** (Linux's `drm_sched_resubmit_jobs`): the job that hung is ended as failed; jobs then running on other queues go back to the front of their queues and start again. A render job's hang no longer loses the next frame's bin job too. `*V3DReset` still ends everything. `*V3DRender`: "jobs run again after" resets. Statistics block: `requeued` and `busy_ns[5]` appended.
- **Refusing to start** (RISC3D's ask) was already there: the board revision through BCMSupport's mailbox (an error from the SWI where there's no BCMSupport), and the V3D's identity registers. Now tested: on a Pi 3B+, a Pi 1, a machine without BCMSupport, and a BCM2711 whose V3D doesn't answer, initialisation returns an error, claims nothing, and (but for the last) maps and touches no hardware and asks the firmware nothing but the board revision.
- **`*V3DRender`** also shows how much buffer memory is in 1 MB and 64 KB entries.
- **`V3DRender_Debug` 2** (r1 = GPU address): the next BO made starts there, if that space is free. The kit's replay uses it to put a *V3DDump's BOs back at their addresses whatever the layout (older modules: fillers, as before, with BOs over 64 KB made of smaller parts).
- **Tests:** sim 1999 checks (alignment and big/super entries; per-file and global stats; uncached import with no cache work, flag 2 refused; a render hang with the next bin job running: the bin job rerun, its render job then runs, only the guilty file's reset counter moves; `v3d_cancel_all` still ends both). Emulator 43424 (version; 1 MB BO in a 1 MB entry, 64 KB BO in 64 KB entries; the status lines; four refusals). Debug 2. Seven core mutations and two module mutations caught. Replay of the owner's MesaJob dump still places all 9 BOs at their addresses. build.sh's dump check follows the new layout (tile alloc at &1000).
- **Kit 15:** V3DJob test 12 also counts 1 MB and 64 KB entries and checks the 8 MB buffer is all in 1 MB entries; test 13 prints this program's and everyone's GPU time per queue, and checks the uncached import flag is accepted and an unknown one refused.

## 0.12: memory above 1 GB first, leaving the VideoCore's memory free (16 November 2026)

RISC3D now loads V3DRender at start-up, so it is always there when ReelHWAccel runs. The VideoCore can reach only the first 1 GB of RAM, and ReelHWAccel's H.264 decoder and encoder (and VCHIQ) need contiguous memory there. The V3D's MMU reaches all of it, so V3DRender now keeps out of that 1 GB where it can (the owner's request).

- **Buffers:** pages are claimed as runs of contiguous pages between 1 GB and 4 GB (OS_Memory 12 with a range, RISC OS 5.29+). A run that can't be had is halved, down to 64 KB (16 pages; smaller BOs ask for their own size); only what is left after that comes from the kernel's choice, as before. Contiguous runs also give the GPU's MMU more 64 KB and 1 MB entries.
- **The page table** (4 MB, contiguous) comes from above 1 GB too, else from anywhere as before.
- **No change** on a 1 GB Pi (nothing above 1 GB) or a RISC OS before 5.29 (which ignores the range), except one extra OS_Memory 12 call per BO.
- **`*V3DRender`** shows the buffer memory in use above and below 1 GB, and the page table's physical address.
- **Kit 14:** V3DJob test 12 (Check) makes an 8 MB buffer, reads every page's entry from the GPU's page table, and checks all of it is above 1 GB when the Pi has more than 1 GB (OS_Memory 8).
- **Tests (emulator, now with physical page numbers as on a Pi):** the page table above 1 GB and contiguous, with OS_Memory 12 asked from 1 GB; a 5-page and a 1 MB BO above 1 GB in one run; with room for only 40 pages above 1 GB, a 100-page BO gets 25 there and the rest from the kernel, whole and zeroed; `*V3DRender`'s figures; a 1 GB Pi and a RISC OS before 5.29 both still load and make BOs. Three mutations (no range asked, no high runs, the page table not high) caught.

## 0.11: cached BOs and imported memory, for frames read back (15 November 2026)

This answers riscos-mesa's `2026-11-15-mesa-v3drender-cached-reads-and-import.md`. Their EGL/OSMesa draw on the GPU in about 1 ms a frame at 640x480, then spend about 5.5 ms reading it from an uncached BO, at about 215 MB/s.

- **`DRM_RISCOS_BO_CPU_CACHED`** (CREATE_BO flag `0x80000000`): the CPU's mapping is cacheable.
  - The BO is cleaned when a job lists it.
  - It is invalidated, after the job, before the owning file's next request returns.
  - BOs remember their file; a reaped job marks its cached BOs stale, and the file's next request invalidates them in its own context.
- **`DRM_IOCTL_RISCOS_IMPORT_MEMORY`**: the program's own page-aligned memory as a BO.
  - Area pages are taken for the GPU addresses only.
  - The MMU points at the memory's physical pages (OS_Memory 65).
  - MMAP_BO returns the program's address.
  - Cache maintenance as above.
  - GEM_CLOSE unmaps it after its jobs.
  - Hang records and dumps never read an imported BO.
- **Cache maintenance** by address to the point of coherency (DCCMVAC/DCIMVAC, the line size from CTR), in `riscos/header.s`.
- **Tests:**
  - sim (1954 checks): the cached flag, clean at submit, one invalidate at the next request, no work for ordinary BOs, an unknown flag refused; an import's PTEs, MMAP_BO, unaligned/zero sizes refused, and an import kept while a job uses it, then unmapped, using no area memory.
  - Emulator: a cached BO's pages mapped cacheable and locked (ordinary ones still not cacheable); an import's PTE and MMAP_BO, with no area page taken; a job using both, and GEM_CLOSE unmapping the import.
  - V3DJob test 11 (Check): a 1080p frame drawn into an uncached BO, a cached BO and imported memory, after the CPU has read the old contents into its cache. Every pixel is checked, a second frame is drawn on the same memory, and the CPU's read-back speed is printed.

## 0.10: recovering after a failed run (15 November 2026)

The owner found V3DRender stuck after a failed run, and asked for a way to reset the GPU and recover.

- **`*V3DReset [all]`** (and `V3DRender_Reset`, with r0 bit 0 = all):
  - Every job waiting in a queue is ended unrun.
  - Every running job is ended by a GPU reset.
  - Their fences are signalled as failed, so waiting programs carry on, and their buffers are let go.
  - `all` also closes every V3DRender file, with its buffers and sync objects. It is meant for command-line programs that stop without closing (Alt-Break, an error); Wimp tasks are already closed on Service_WimpCloseDown.
  - Before 0.10, `V3DRender_Reset` reset the GPU but left queued jobs, and nothing closed a file whose program had gone.
- **A hard limit:** a job is reset after 5 s on the GPU even if its list keeps moving. Like Linux, the 0.5 s hang check skips the reset while CA/RA change, so a looping list would otherwise run for ever.
- **The log** says "Resetting GPU on request" for a reset that was asked for.
- **Tests:**
  - The simulated GPU checks the hard limit, `v3d_cancel_all` with a hung job and two queued behind it (all fences done, the BO freed after GEM_CLOSE), the same with nothing to do, and that the GPU works afterwards (1929 checks).
  - The emulator test checks `*V3DReset`, `*V3DReset all` closing a file left open, and `V3DRender_Reset` r0 = 1.
  - V3DJob's hang run (HangTest) adds test 10: a job that never ends and a frame queued behind it, ended at once by V3DRender_Reset; the queued frame isn't run, and the next frame is right.

## Documentation (15 November 2026)

- docs/INTERFACE.md now states the owner's rule: programs use V3DRender only through RISC3D (`RISC3D_Info`, `RISC3D_Open`, and the ioctl SWI that RISC3D names). The direct SWIs are for V3DRender's own tools and kits, and for RISC3D.
- riscos-mesa's libdrm layer works that way since 15 November. On the Pi, ES 2.0 at 1920x1080 ran 100 frames in 37 cs through RISC3D.

## 0.09: the buffer area's size can be set (15 November 2026)

Until now the buffer area was 1 GB, or the biggest of 512, 256 or 128 MB that fitted. It is address space only, but 1 GB of a 32-bit RISC OS's address space is a lot to keep for a whole session. Since 0.09:

- The size is the load option `Size <MB>` (or `Size=<MB>`, `-size`), else the system variable `V3DRender$Size` (MB), else **256 MB**. It is limited to 16-2048 MB, and halved down to 16 MB while the address space can't take it.
- `NoWFI` is now read as one of several words in any order.
- `*V3DRender` and `V3DRender_Info` r4 show the size in use.
- The emulator test checks the default (256 MB), `Size 64`, `Size=128`, the variable, the option over the variable, and the fallback when 1 GB doesn't fit.

A size that follows the RAM (BOs not all mapped for the CPU, the GPU's own 4 GB address space) is a later, bigger change: the owner chose a settable size for now.

## Kit 10 (V3DRender 0.08, unchanged) (15 November 2026)

Kit 9 on the Pi:
- Loading colour, or Z+stencil, into the tile (TLB reads) finishes.
- Storing Z (9), Z+stencil (11) or stencil (10) hangs, every time.

The Z store's Output Image Format is 0, srgb8_alpha8, a colour format. Mesa's v3d format table gives a depth surface d24s8 (43) for S8_UINT_Z24_UNORM, and gives 0 only for a format it has no row for. So V3DTri's depth buffer is probably a format the v3d driver doesn't render to (Z24_UNORM_S8_UINT, say). Replay adds two runs: the Z store in format 43, and Z+stencil in format 43.

## Kit 9 (V3DRender 0.08, unchanged) (15 November 2026)

Kit 8 on the Pi:
- The firmware's V3D domain read "off" at first. PM_GRAFX was &1040 (RSTN, ENAB; on the 2711 the firmware owns the power bits).
- `*V3DPower cycle` worked (the domain then read "on"), but the replay was unchanged: the Z store still hangs into any memory.

Mesa stores Z only (Buffer to Store 9) into a Z24S8 UIF buffer, which may need a read of memory to keep the stencil bits. V3DJob's tests have never made the TLB read memory. Replay adds four runs:
- the Z store as Z+stencil (11);
- the Z store as stencil (10);
- a Load Tile Buffer General of colour before End of Loads, with no Z store;
- a Load Tile Buffer General of Z+stencil before End of Loads, with no Z store.

The loads come from a new generic tile list, 512 bytes on in the same BO, which the RCL is re-pointed to. `V3DJob replay FILE show` prints each run's generic tile list without running it; the build machine checked them against the Mesa dump. Load general is opcode 30 (V3DJob had 0x1C).

## 0.08 and kit 8: the firmware's V3D power domain (15 November 2026)

Kit 7's replay on the Pi:
- the Z store hangs into the Z buffer's memory, into the colour buffer's, and into a new BO;
- the colour store into the Z buffer's memory works;
- every page is below 2^35, the MMU's physical width.

So it isn't the memory: storing the Z/stencil tile buffer never finishes.

Linux has the firmware power the V3D's domain (raspberrypi-power, RPI_POWER_DOMAIN_V3D = 10) before v3d probes. V3DRender, after Rob's driver, only turned on the clock and pulsed the reset.

- **At load**, if the GPU isn't already running, V3DRender asks the firmware for domain 10 on: GET_DOMAIN_STATE (&30030), then SET_DOMAIN_STATE (&38030) if it is off.
- **`*V3DPower`** shows the firmware's domain state and PM_GRAFX with its bits named.
- **`*V3DPower cycle`** works only while nothing uses the GPU. The firmware turns the domain off and on, then V3DRender turns the clock on and resets the GPU (gates, MMU, interrupts).
- **Replay (kit 8)** runs the job set, then `*V3DPower cycle`, then the set again.
- **Tests:** the emulator test answers the domain tags, and checks the domain request at load, `*V3DPower` and `*V3DPower cycle`.

## 0.07 and kit 7: is it the Z buffer's memory? (15 November 2026)

Kit 6's replay on the Pi: Mesa's first job finished at once **without
its Z store**, and hung in every other form:
- as sent;
- without the colour store;
- without primitives (no shading at all);
- with the FS not 4-way threadable;
- with the scoreboard off;
- with no stores at all (a tile with no store at all may not be valid).

So it isn't the shaders or the threads: the GPU's store of the Z tile buffer to &244000 (UIF, Z/stencil) never completes.

- **V3DRender_Debug (&C3D45)**, new: r0 = 0 returns the GPU page-table entry for the GPU address in r1. r0 = 1 returns the MMU's virtual and physical address widths.
- **CT1QCFG** is set to 0 (its reset value: no empty-tile filtering) at load and after every reset, for a V3D that was already running.
- **Replay (kit 7):**
  - It now prints each BO's physical range and its 64 KB / 1 MB page entries from the GPU's page table, and flags any page beyond the MMU's physical width.
  - It adds three runs: the Z store into the colour buffer's memory; the colour store into the Z buffer's memory (with no Z store); and the Z store into a new BO.
  - These separate "the memory at &244000" from "storing Z".

## Kit 6 (V3DRender 0.06, unchanged) (15 November 2026)

Kit 5 passed on the Pi: 64 and 4096 workgroups, every one wrote its number. So all QPUs run threads, and the idea that some QPUs never finish is ruled out.

The owner's *V3DDump of V3DTri's first hang, decoded with tools/v3ddump.py, matches what riscos-mesa's OutDebug showed:
- the BCL, the RCL, the generic tile list, the shader and attribute records, and the binner's tile lists (16 tiles, 128-byte first blocks, PTB chunks to &38B000);
- the render stops in tile (1,0), after row 0.

Kit 6 replays that job without Mesa (`V3DJob replay <dump>`, the Obey file Replay, the dump as MesaJob):
- BOs are made in address order, with fillers for the gaps, so they get the same GPU addresses (first fit).
- Every BO is copied back before each run.
- The job runs as sent, then once each without the Z store, without the colour store, without either, without its primitives, with the FS not 4-way threadable, and with the scoreboard off.
- Each run reports whether it finished, or the render CA and RA at the reset.

The simulated GPU runs replay's mechanics on its own hang dump.

## Kit 5 (V3DRender 0.06, unchanged) (15 November 2026)

riscos-mesa's test 4 on the Pi: Mesa's first job decodes as it should.
- The RCL has the four Tile Rendering Mode Cfg sub-ids and 4x4 supertiles; the generic tile list stores colour (UIF) and Z.
- The GL shader state record has the fragment shader 4-way threadable and not single segment, and the clear shader is `thrsw; thrsw; tlbu; thrsw`, as on Linux.
- With every shader limited to 2 threads it still hangs, so thread switching is not the cause.
- The render job stops at supertile (1,0): RA is &38D075, after the fifth Supertile Coordinates.

Kit 4's compute job used one QPU. Kit 5's test 8 sends 64, then 4096 workgroups of a program (`csd_wide`, from Mesa's packer in `tools/qpu/mkcsd`) that writes each workgroup's number (rf0, Mesa's cs_payload[0] on 4.2) at base + 4 * number, so that every QPU runs threads. The simulated GPU in jobhost runs it too.

`tools/v3ddump.py` now decodes the GL Shader State record and attribute records that the bin list names, and reads Mesa's field starts given in bytes ("3b").

## 0.06: *V3DDump, the first hung job's buffers (15 November 2026)

0.05's registers from V3DTri: every render job stops in Mesa's generic
tile list, just after End of Loads, with the pixel stage holding quads
for the shader processors. About 2.5 tiles of the first frame are drawn.
To see the lists, shaders and tile lists as the GPU had them:

- When the first job hangs after loading, before the reset, V3DRender
  copies every BO the job held into a "V3DRender hang dump" dynamic area,
  along with the registers and the job's lists, tile alloc and tile
  state. That covers the shaders, uniforms, vertex data, the
  binner-written tile lists, the tile state and any overflow BOs. A bin
  job's BOs are the ones its render job holds. BOs bigger than 16 MB
  are only listed.
- `*V3DDump <file>` saves it (type &FFD). `tools/v3ddump.py` prints it:
  - which BO each of CA, RA and BPCA is in;
  - the render list, the generic tile list it names, and the bin list,
    decoded with Mesa's v3d_packet.xml (addresses unpacked as Mesa
    does);
  - a hex dump around CA, and each tile's first block in tile alloc.
  `-x DIR` writes out each BO.
- Render jobs keep their bin list, qma, qms and qts for the dump.
- Tests:
  - The emulator test hangs a bin job and checks the dump's header and
    the BO's contents, and that `*V3DDump` saves the right size.
  - build.sh runs v3ddump.py on the simulated hang's dump.

## 0.05: what the GPU was doing when a job hung (15 November 2026)

riscos-mesa's first Mesa program on V3DRender (V3DTri, Mesa 26.1.6's v3d
driver) had every request accepted, but each of its 102 frames, even the
first one, which only clears, hung on the GPU and was reset, with one
interrupt a frame. 0.04 only logged ERR_STAT.

- When a job is found hung, the registers are kept before the reset
  (`struct v3d_hang`, at the end of the statistics, so also through
  `V3DRender_Info` r8): which queue, the job's list, CT0/CT1 CS/CA/EA/RA,
  PCS, BFC, RFC, ERR_STAT, FDBGO/B/R/S, the binner's memory registers
  (BPCA/BPCS/BPOA/BPOS), and 8 words of the list around the hung
  queue's current address. The first and the last hang since loading
  are kept, and `*V3DRender` shows them.
- Check and HangTest load 0.05.

## Kit 4 (V3DRender 0.04, unchanged) (15 November 2026)

Kit 3 on the owner's Pi 4: the TFU (lineartile, UIF, UIF with XOR) and
RISC3D (listed as a DRM device, a frame drawn on a file from
RISC3D_Open) passed. Two tests failed, both because of the test:

- Compute: the job never ended and was reset after about 1 s. csd_prog's
  only thrsw is its end, so the job must be started in the final segment
  (`V3D_CSD_CFG5_SINGLE_SEG`, bit 1 of cfg[5], as Mesa sets for programs
  with no earlier thrsw). V3DJob sets it now. The simulated GPU in
  `test/host/jobhost.c` now hangs a compute job without it (checked: the
  old V3DJob fails there).
- Binner overflow: a cleared 1080p frame given 8 KB of binner memory
  didn't run out. A frame with no primitives never grows its tile lists,
  so overflow needs drawn triangles (shaders). The test was removed; the
  simulated GPU no longer runs such a frame out of memory.

## 0.04: kit 3, the rest of the GPU's job types (15 November 2026)

Kit 2 passed on the owner's Pi 4 (0.02): cleared frames through the
queues, the GPU's MMU and its interrupt, 1080p at 555 frames a second,
404 interrupts for 404 jobs, and the reset after a hung job.

- RISC3D's describe call (reason 3, RISC3D 0.03) is answered "on a GPU"
  (r0 = 0). RISC3D only asks drivers registered with flags bit 1, which
  V3DRender isn't, so this is for safety.
- `V3DRender_Info` r8 points to the statistics (`struct v3d_stats`,
  read only), so test programs can check the counters.
- Kit 3 (`V3DRenderTest-3.zip`), V3DJob tests 4-7:
  - TFU: a raster image converted into lineartile, UIF and UIF with XOR,
    as Mesa's v3dX(tfu) sets the job up, every pixel checked against
    Mesa's tiling functions (`kit/src/tiling.h`).
  - Compute: one workgroup of 16 runs a program made with Mesa's own QPU
    packer (`tools/qpu`, `kit/src/csd_prog.h`) that stores a value from
    its uniforms at an address from its uniforms.
  - Binner overflow: a 1080p frame given 8 KB of binner memory.
  - Through RISC3D: RISC3D 0.03 lists V3DRender as a DRM device, and a
    frame drawn on the file from RISC3D_Open is right.
- Tests on the build machine: Mesa's 45 disassembler test vectors pass
  through the copy of its packer used here. The emulator test calls the
  module's RISC3D entry (open, describe, sync refused, close) and reads
  the statistics block. V3DJob's new tests run against the core with a
  simulated GPU that carries out TFU, compute and overflow.

## 0.03: the reset counters current Mesa asks for (13 November 2026)

- GET_PARAM answers `DRM_V3D_PARAM_GLOBAL_RESET_COUNTER` (every reset)
  and `DRM_V3D_PARAM_CONTEXT_RESET_COUNTER` (resets caused by this file's
  jobs, counted against the job that timed out), as newer Linux kernels
  do; current Mesa's v3d driver reads them (robustness: whether a reset
  was the program's doing). `include/drm/v3d_drm.h` is now the copy
  current Mesa carries, which adds those two names; nothing else in it
  differs.
- For RISC3D's two-Mesa plan (riscos-mesa adds a newer Mesa with only
  the v3d driver, on V3DRender): checked against current Mesa's v3d
  driver, which needs nothing else from V3DRender for a first version.
  Kit 2 (0.02) is unchanged; this changes nothing it tests.

## 0.02: the GPU's first jobs (12 November 2026)

0.01 passed on the owner's Pi 4: power-up, V3D 4.2 rev 14, a 1 GB buffer
area, buffers made, used from a program and freed, the clock raised and
restored, and a reload onto the running GPU ("already running at load")
with no freeze. No GPU work had been sent.

- A render job whose bin job failed (a reset) is ended without being run,
  as Linux does: its tile lists aren't there. (Found writing the hang
  test; the host test has the case.)
- The second Pi kit (`V3DRenderTest-2.zip`): V3DJob, the GPU's first
  jobs. Frames that are only cleared, built as Mesa's v3d driver builds
  them (`kit/src/clbuild.c`, packets from Mesa's v3d_packet.xml): a
  128x128 frame with every pixel and the memory either side checked, a
  1920x1080 frame, 200 more timed; HangTest: a bin job that waits for a
  semaphore for ever, for the first reset on hardware.
- Tests on the build machine: the control lists decoded against Mesa's
  v3d_packet.xml (`test/host/cldecode.py`); V3DJob itself run against the
  core with a simulated GPU that carries out the frames it is sent
  (`test/host/jobhost.c`), the hang test included.
- V3DCheck: the version printed as 0.02 (not 9.99999999984E-3), and line
  numbers (no "Program renumbered").

## 0.01: first build (12 November 2026)

Not yet run on a Pi.

- The core, after Linux's v3d driver (rpi-6.12.y): power-up checks, MMU
  and page table, cache flush and clean, interrupts with binner overflow,
  bin, render, TFU and CSD jobs, the 500 ms hang check and reset; V3D 4.2
  and 7.1. Linux's v3d request interface, its generic sync objects, and
  RISC OS sync files.
- The scheduler, for one CPU and no threads: fences as (queue, number),
  jobs started from the interrupt handler, buffers let go and hangs
  handled at the next call.
- The Pi 4 under RISC OS: Rob Heaton's power-up and reset sequences,
  device 10, BOs in a physical memory pool (locked pages, not cached but
  bufferable, user read/write), a 4 MB contiguous page table.
- RISC3D: registers as a driver of the new "DRM device" kind (RISC3D
  0.02).
- Refuses to load beside V3DDriver.
- Tests: the core with a simulated V3D (1,896 checks, with the address
  and undefined-behaviour checkers); the built module in Unicorn with a
  stand-in Pi 4 (12,399 checks, deepest SVC stack 1,772 bytes).
- The first Pi test: `V3DRenderTest.zip` (Check, V3DCheck, ReadMe).
