# OutRun 2006: Coast 2 Coast on Nintendo Switch (homebrew)

## Install

1. Copy your OutRun 2006: Coast 2 Coast installation (Steam version) to a
   folder on the SD card, for example `sdmc:/switch/outrun2/`.
2. Put `OutRun2006-NX.nro` in that same folder.
3. Start it from the Homebrew Menu (full-memory mode: hold R while starting
   a game).

The first launch reads your `OR2006C2C.EXE`, checks it and saves the
prepared data there as `OR2006C2C.cache` (text screen with the steps).
Later launches start directly. The game files are only read.

Everything the port reads or writes stays in the folder of
`OutRun2006-NX.nro` (any folder works): `options.ini`, `SaveGame/`, the
cache, `outrun2006.log` (Options > Settings > LOG FILE on only), `crash.txt` and the optional `arcade/` and `textures/`
folders (what goes in them: "Optional files from other versions" in the main
README). Nothing is written outside it.

## Render-resolution screenshots

Y changes the gameplay camera. Aspect ratio is selected in the video settings;
camera input does not toggle it. Diagnostic `audit status` reports the active
aspect and render rectangle for camera-cycle verification.

Press Minus + X to save one JPEG in `captures/` inside the game's resolved
user directory. Minus alone toggles the performance panel. Captures use the
actual scene rectangle before upscaling: a 1920 x 1080 render produces a
1920 x 1080 JPEG; a 960 x 540 render produces a 960 x 540 JPEG. The native
scene capture precedes the full-output HUD and diagnostic panel. Menus, movies
and loading screens use the output image after the native 2D layer instead.
There is no second file.

Encoding uses libjpeg-turbo at quality 85, directly from the RGBA rows, with
the fast integer transform and no optimized-Huffman or progressive pass.
Readback and encoding run only when a capture is requested. A capture can
pause a frame while the GPU finishes and the image is written to the SD card.

## Experimental antialiasing comparison

Hold ZL and press Minus to open the four-row antialiasing tuning panel. The panel
consumes its navigation keys before the game receives them; Plus remains
available to pause/unpause. Use a paused race for a fixed-camera comparison.

- D-pad Left/Right selects a parameter; Up/Down changes its value.
- Preset selects Off, the current FXAA with its early exit, FXAA Console, Quality 10 or
  Quality 12, SMAA 1x Medium or CMAA2 Medium. ZL + right-stick click toggles
  Early/Console for direct A/B comparison. FXAA Early remains the default implementation;
  neither morphological trial is selected at startup.
- Subpixel filtering offers 0, 0.25, 0.50, 0.75 and 1.00, for Quality only.
  Larger values filter more subpixel contrast and can soften details; this
  parameter primarily changes appearance rather than shader work.
- Edge contrast offers 0.063, 0.125, 0.166, 0.250 and 0.333. Dark cutoff
  offers 0.0078, 0.0156, 0.0312, 0.0625 and 0.0833. Higher thresholds allow
  earlier exits and can leave more edges untreated. Actual GPU savings depend
  on the scene and hardware.
- X restores the current FXAA, subpixel 0.50, edge contrast 0.125 and dark
  cutoff 0.0312. B or ZL + Minus closes the panel. Changes are not saved;
  startup retains the current FXAA implementation and its default thresholds.

The panel displays the existing whole-scene GPU timestamp and CPU timing in
milliseconds, not electrical power or an isolated shader cost. It uses the
existing compact overlay and font; no new textures or scene passes are added.
This last resource statement applies to the FXAA variants. SMAA and CMAA2
allocate their own working buffers only while selected. SMAA uses a compact
scene copy, an RG8 edge image, an RGBA8 blend-weight image and the upstream
area/search tables, followed by three graphics passes. CMAA2 uses a compact
scene copy, packed R8 edges, R32 list heads and full-capacity candidate/blend
lists, followed by five compute dispatches and final composition. Both run
before the full-output HUD. These are explicit additional costs, not assumed
performance improvements. FXAA-specific sliders are inactive in these modes.
Returning to FXAA or Off releases the working allocations after GPU completion.
The existing 64 KiB shader-code block is reused for all variants.
When CMAA2 is available, the render queue must support both graphics and
compute. Queue-internal compute storage is separate from the reported AA
working bytes; FXAA records no compute dispatches. A queue-configuration change
requires a fresh native baseline measurement.
After a change, discard at least two seconds and compare the same camera,
resolution, render scale, bloom and clocks. Repeat A/B/A runs for 10 seconds
per configuration. Compare handheld and docked separately. Keep the panel
consistently open or closed in each measurement window.

On the existing TCP live-log port 28771, each command ends with a newline:

```text
audit fxaa off
audit fxaa original
audit fxaa early
audit fxaa console
audit fxaa tight
audit fxaa quality10
audit fxaa quality12
audit fxaa subpix50
audit fxaa subpix75
audit aa smaa
audit aa cmaa2
audit status
capture final
```

Original/early restore the default thresholds and enable FXAA. Quality commands
enable FXAA and preserve the current tuning. Subpixel commands preserve the
other settings. Missing quality shaders are rejected and reported; a rejected
request must not be recorded as a successful comparison. Status logs the
selected mode, all parameters and the available-quality bitmask (1 = 10, 2 = 12,
4 = Tight, 8 = Console). Console uses NVIDIA FXAA 3.11's separate Console
algorithm: half-texel corner classification, normalized edge direction and
adaptive two/four-tap reconstruction. It shares the existing scene/composite
pass, uniform block and images, with five classification fetches and up to
four reconstruction fetches. RGB supplies luma; source alpha is not assumed
to contain it. Sampling stays within the scene rectangle and zero direction
denominators are guarded. Near radius is 0.5 and edge sharpness is 8; subpixel
tuning is Quality-only. Contrast and dark cutoff use the panel values to
compare against Early with matching thresholds. Equal maximum fetch count
does not establish equal GPU time or better gameplay quality.

Tight is retained only through its audit command to reproduce the rejected
trial; it is no longer in the panel or shortcut cycle. Tight preserves the
original five classification samples and
early-exit threshold; it changes only the maximum direction span from 8 to 4
and the direction reduction divisor from 8 to 4. It uses the same pass,
uniforms, images and five/nine texture fetches as FXAA Early. It is a candidate
for less contour bleeding, not a verified gameplay quality/performance gain.
The separate `[audit AA]` record reports the morphological availability mask
(1 = SMAA, 2 = CMAA2) and currently allocated working bytes. Allocation sizes
are logged on first use or resize. CMAA2's cumulative list-overflow counter is
reported when leaving its mode: select Off after each timing window and retain
that log. A nonzero counter invalidates that comparison; guarded writes prevent
corruption but dropped work is not a performance result.

The normal internal gameplay JPEG capture is **before FXAA**. For a lossless
comparison, `capture final` records the full output **after AA and UI** as PNG
in the same resolved capture directory. This explicit request allocates and
waits for a readback; exclude that frame and its neighbours from timings. It
adds no readback allocation or transfer during ordinary rendering. Capture
Early/Tight/Early in a paused race with unchanged tuning. Keep a short video
for motion stability. No quality gain or Switch GPU cost is established by compilation
or host tests. Follow `docs/rendering-validation.md` before release promotion.

Host integration checks (OpenGL 4.6, Python numpy/moderngl/glcontext):

```text
python tools/generate_switch_fxaa_quality.py --check
python tools/generate_switch_fxaa_early.py --check
python tools/generate_switch_fxaa_tight.py --check
python tools/generate_switch_fxaa_console.py --check
python tests/test_switch_fxaa_quality.py
python tools/generate_switch_morphological_aa.py --check
python tests/test_switch_morphological_aa.py
```

The checked-in GLSL builds with uam. Regenerating CMAA2 additionally requires
glslangValidator and spirv-cross from the Vulkan SDK; pass their paths with
`--glslang` and `--spirv-cross` to the generator. The upstream sources and
lookup tables are hash-pinned; see `shaders/third_party/morphological-sources.json`.

## Build

Needs devkitPro with devkitA64, libnx, deko3d and the portlibs switch-zlib,
switch-libvorbis, switch-ffmpeg and switch-libjpeg-turbo.

    make -C switch

The NRO is written to `work/switch/nro/OutRun2006-NX.nro` and the objects to
`work/switch/build/` (git-ignored; `SWITCH_WORK=<dir>` moves both). Nothing
is generated inside `switch/`. `source/` holds the
platform layer (libnx, deko3d, audio, network), `shaders/` the GLSL
shaders compiled into the NRO.

## Credits

Inspired and using tweaks by [OutRun2006Tweaks](https://github.com/emoose/OutRun2006Tweaks)
by emoose. See `THIRD_PARTY_NOTICES.md` at the repository root.

OutRun is a trademark of Sega. This project is not affiliated with or
endorsed by Sega or Sumo Digital.

This project is released under the MIT License (see `LICENSE`).

It includes code adapted from [OutRun2006Tweaks](https://github.com/emoose/OutRun2006Tweaks) v0.6.1 (commit 08e5efb) by emoose, under the MIT License; other third-party components keep their own licenses (see `THIRD_PARTY_NOTICES.md`).

Feel free to reuse any part of this project in your own work. Please give proper credit where due.

If you reuse our modifications, please keep an appropriate reference to this project and its contributors.

This project is developed and maintained in my free time.

If you enjoy the project and would like to support its development, donations are appreciated but entirely optional:

https://ko-fi.com/r4dius
