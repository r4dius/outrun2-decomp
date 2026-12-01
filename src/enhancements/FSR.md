# Shared FSR enhancement

The shared settings, quality presets, temporal state and AMD Vulkan adapter live
in `src/enhancements`. SDK downloads and generated binaries live under `work/`.
Analytical AMD frame generation is optional and independent from the upscaler.

## Selection

On the PS5 Vulkan build with `OR2_PS5_FSR=ON` and a compatible Vulkan device,
Options > Settings offers **UPSCALING: OFF / FSR 3.1** in the default PS5 build.
FSR4 is an optional experimental adapter (`OR2_PS5_FSR4=ON`); it is excluded
by default because its native 4K GPU cost and first-frame pipeline compilation
are too high on the tested console. A saved FSR4 choice restores to FSR 3.1
when only that adapter is available, retaining quality and output resolution.
**RESOLUTION** is the sole resolution selector and always sets the final output,
with native rendering or either upscaler. **FSR PROCESSING** is the sole processing
selector; it changes its presets with the selected version. It and **FSR SHARPENING**
are disabled until upscaling is enabled. **ANTI-ALIASING** automatically shows
the selected FSR version while it is active; turn upscaling off to choose FXAA or MSAA.

| Quality | Internal size relative to processing output | 3840x2160 output |
| --- | --- | --- |
| Native AA | 1x | 3840x2160 |
| Quality | 1/1.5 | 2560x1440 |
| Balanced | 1/1.7 | 2258x1270 |
| Performance | 1/2 | 1920x1080 |
| Ultra Performance | 1/3 | 1280x720 |

Enabling upscaling selects temporal AA and excludes FXAA/MSAA. Disabling
upscaling restores native rendering and unlocks the legacy AA choices.
Native AA supplies temporal antialiasing at the processing resolution. FSR 3.1
uses the selected output resolution. FSR 4 uses the explicit neural work cap below.
FSR quality is remembered when switching modes. The HUD is drawn after FSR at
the selected output resolution. Sharpening is adjustable from OFF through
20/40/60/80/100 percent (initially 20 percent).

The application's `options.ini` uses `antialiasing=fsr3.1/fsr4-int8`,
`fsr_quality=native-aa/quality/balanced/performance/ultra-performance`,
`fsr_sharpening=0/1`, and `fsr_sharpness=0..1`. The standalone library also
parses `fsr=...`; the application ignores that alias to avoid contradictory AA
selectors. Unsupported adapters are not advertised. Explicit unsupported
selections stay off; the saved FSR4 fallback above applies at renderer registration.
FSR remains off by default. Other ports retain their existing AA modes until
their GPU adapter is implemented and registered.

## Neural work budget and frame generation

For FSR 3.1, **FSR PROCESSING** selects Native AA, Quality, Balanced,
Performance or Ultra Performance. For FSR 4 it combines that ratio and the
neural size in one preset: **NATIVE / 1080P**, **NATIVE / 1440P**, **NATIVE / FULL**,
**QUALITY / 1080P**, etc. Only caps below the selected output height are shown;
at 1080p output there are only the five standard presets.

The cap preserves aspect ratio and scales the processed scene to the final
output. For example, 3840x2160 output with NATIVE / 1080P computes the neural
image at 1920x1080; QUALITY / 1080P renders 1280x720 first. The HUD remains at
full output resolution. Reduced neural sizes explicitly trade scene detail for
a smaller workload; only NATIVE / FULL supplies full-resolution temporal AA.
The existing `fsr_quality` and `fsr4_max_height=1080/1440/0` options still persist
both dimensions of the combined preset. The default cap is 1080p.

Reducing the input ratio alone does not reduce the full-resolution FSR4
network's output tensors. Full 4K Native AA remains expensive on the tested PS5;
the cap is an explicit compromise, not an optimization of equivalent 4K pixels.

On a 120 Hz PS5 Vulkan display, choose FSR 3.1 or FSR 4, **FRAME RATE: 120 FPS**,
then **FRAME GENERATION: 2X (60 TO 120)**. `frame_generation=1` enables it.
The simulation, visibility, geometry and reconstruction run at 60 Hz. AMD
optical flow and depth/motion-aware interpolation produce the intervening
image. The current HUD draws are replayed on that image in one pass; game
display builders, culling and constant uploads do not run twice. Race images
are presented midpoint first, then current. Menus/loading remain at 60 Hz.
Native 120 Hz remains available with FRAME GENERATION OFF. Generation is
disabled when FSR is off or output is 60 Hz. The overlay distinguishes
displayed and real FPS, and keeps the real scene/FSR/FG GPU timestamp rather
than replacing it with the second compositor-only submission.

This uses AMD's analytical SDK 1.1.4 interpolation with either upscaler,
not the newer ML frame-generation implementation. It requires console quality,
GPU-budget, frame-pacing and latency testing. Camera cuts, resize and mode
changes suppress stale generated frames; adapter failure falls back to native
rendering. Two recordings may be in flight. Imported SDK views are reclaimed
when their recording slot is reused rather than prematurely at unregister.

The Vulkan geometry metadata retains the current and previous device depth
when generation is active. Generated analytical shaders transport previous Z
to the previous image and prioritize moving surfaces at midpoint depth.
Visibility compares each source in its own depth space. The current channel
used by the upscaler is unchanged; generation OFF keeps single-channel depth.
Opaque pixels in alpha materials replace visible background depth/motion,
while partially composited particles retain underlying surface metadata.

Generated frames locally retain real colour for reactive particles and
geometry without reliable history, including their previous occupied area.
Those regions remain at the real frame rate; reliable opaque regions retain
AMD interpolation. This limits smoke/spray ghosting without modifying the
real image or applying interpolation to the HUD. Console visual QA is still
required for complex vehicle/material effects.

All compute adapters use the caller's persistent pipeline cache. First-use
driver compilation can still stall; warmed configurations can reuse the cache
on later activation/launch. A game-shader change skips eager warming of stale
game keys while retaining the driver binaries after device/driver UUID and
checksum validation. This preserves unchanged compute shaders. The cache
remains device/driver specific.

The native Vulkan vertex arrays use the recovered c0..c95 range. The compiler
checks every equation before reducing uploads from 8 KiB to 3 KiB per temporal
draw, or 4 KiB to 1.5 KiB for native draws. History records copy the same bounded
range. Consecutive draws compare the full canonical pipeline state before a
tree lookup; unchanged samplers bypass repeated tree lookups. These remove
repeated work without altering culling or visibility. Their console CPU gain
must be measured, not inferred from host software Vulkan.

`[ps5-fsr-gpu]` logs separate reconstruction and interpolation GPU intervals,
actual input/processing/final dimensions, and generation enablement. Query
results arrive through existing frame retirement; no extra CPU wait is added.

## Implemented

- Actual AMD FSR 3.1.4 reconstruction and optional sharpening, recorded into
  the renderer's command buffer. No per-frame submit or CPU wait is added.
- Separate scene colour, conventional depth, unjittered object/camera motion,
  and reactive mask. GPU vertex shaders use current and previous constants
  and geometry. Cars carry stable object identities through the render queue;
  static objects use resource and world-transform identity. Unknown geometry
  and ambiguous instances are marked reactive instead of inventing motion.
- History resets on activation, dimensions/quality change, missed frames,
  camera cuts and long frame gaps. Context/image recreation waits for prior
  GPU use; ordinary frames preserve the existing asynchronous submissions.
- Opaque texture alpha does not imply transparency. Stable blended passes
  retain temporal history; the reactive mask follows their actual opacity.
  Opaque pixels replace the underlying reactive mask, while composited passes
  accumulate it. Depth/stencil clears between game layers preserve colour
  depth/motion metadata; only a colour clear resets the scene metadata.
- Offline shader preparation includes both legacy and temporal programs.
  FSR-off shaders retain their existing path.
- Common temporal and settings tests, an asset-free AMD Vulkan test, and
  renderer tests using the player's verified shader tables. Tests cover
  previous object transforms, animated vertex buffers, index changes,
  Native AA/Quality, scene depth, HUD ordering and switching to MSAA/FXAA.

Host Vulkan validation and native cross-compilation do not establish console
image quality or performance. PS5/PS5 Pro testing remains necessary.

## FSR 4 status

The archived **FSR 4.0.2 INT8 Quality** network has a shared Vulkan runtime
in `fsr4_vulkan.cpp`. It dispatches AMD's fused reprojection/encoder, all twelve
network passes, decoder/reconstruction and optional RCAS sharpening. The
original INT8 weights/quantization are preserved. Tensor sizes, row strides
and scratch offsets are specialized for the output dimensions after comparing
all three AMD resolution variants. Output extents are padded to multiples of
eight inside the neural arena; visible output/HUD dimensions remain unchanged.
Partial neural dispatch tiles and final visible pixels have explicit bounds
checks, including odd output sizes.

Devices reporting unaccelerated signed packed dot products use an exact
paired-INT16 shader variant from `fsr_build/packed_int8_dot.hlsli`. Signed
byte products are summed in two halfwords, biased by 32512, and widened as
unsigned values before restoring the INT32 accumulator. This preserves the
full signed-byte range, including -128 endpoints and wrapped accumulators;
model weights and floating-point operations remain unchanged. Accelerated
devices retain the driver intrinsic. Both variants are compiled separately
so the driver never sees a per-dot arithmetic selection branch.
`OR2_FSR4_PACKED_DOT=0/1` is a diagnostic override for original/paired arithmetic and is not a player setting.

The integrated `ps5_fsr4_dot_arithmetic` GPU test compares 131072 inputs
with an independent scalar reference: all combinations of signed byte
endpoints, random packed values and extreme INT32 accumulators. Optional
`OR2_FSR_PIXEL_TRACE=/path/to/file` captures all renderer test GPU readbacks
for byte comparisons between both arithmetic variants. Host correctness tests
do not establish a performance gain on a physical console.

Temporal depth and motion attachments describe visible RGB surfaces even
when an opaque material disables hardware depth writes. An opaque ONE/ZERO
blend is treated as an overwrite. Transparent overlays with depth writes
disabled preserve the underlying surface's depth/motion; alpha-only draws
do not replace its metadata. The frame generation regression test covers
a moving opaque foreground drawn over road history after a depth clear,
with depth writes disabled and both opaque blend variants.

The archived source publishes only the INT8 Quality model. All scale modes
currently use those weights; this is not AMD's separate Native/Balanced/
Performance trained models, nor the official FP8/WMMA implementation. FSR 4
is experimental on PS5 and requires device-enabled FP16, INT8, INT16, packed integer
dot products and the common temporal render targets. Unsupported devices
continue to offer FSR 3.1. Its visual quality and cost on the console must be
measured rather than inferred from the version number.

The runtime records on the caller's command buffer and never submits or waits.
Internal history/scratch updates are synchronized on the GPU; immutable
descriptor sets and GPU-recorded constants avoid races with two frames in
flight. Reconfiguration/destruction requires the caller to retire its uses.
Quality changes at the same output size reuse the network pipelines. A failed
activation disables that version for the session and keeps the other version.
Unknown motion history uses the reactive mask to invalidate reprojection.

DXC static assertions unsupported by the SPIR-V emitter are omitted only from
generated shader copies. The separate probe validates the unmodified kernels
as DXIL. Compute quad sums use shared memory instead of the newer compute
derivatives extension, preserving the AMD linear-quad summation order.

## Build and check

Source fetching pins the upstream revision and verifies Git blob hashes.
No downloaded SDK or game assets are committed. On Linux/WSL with CMake, C++17,
Python 3.9+ (3.12+ for the FSR 4 DXC installer), Vulkan development libraries, `glslangValidator` and `spirv-val`:

```sh
python3 tools/fetch_fsr_sources.py --version 3.1 --output work/deps/fsr/3.1
cmake -S src/enhancements/fsr_build -B work/fsr/host \
  -DCMAKE_BUILD_TYPE=Release -DOR2_FSR_TESTS=ON -DOR2_FSR_VULKAN=ON \
  -DOR2_FSR_SDK_ROOT="$PWD/work/deps/fsr/3.1"
cmake --build work/fsr/host -j4
ctest --test-dir work/fsr/host --output-on-failure
```

The PS5 Vulkan build defaults `OR2_PS5_FSR` to ON. Its build script fetches
the missing pinned SDKs and a hash-verified official Linux DXC into `work`, and uses the PS5 RADV headers and explicit
function dispatch, without linking a desktop Vulkan loader. To disable the
adapter, use `OR2_PS5_FSR=OFF bash tools/build_ps5_vulkan.sh`. To keep only
FSR 3.1, use `OR2_PS5_FSR4=OFF bash tools/build_ps5_vulkan.sh`. Both available
versions appear in **UPSCALING** and enforce the existing exclusive AA rules.

For integrated renderer tests, configure `ps5/title` with
`OR2_PS5_VULKAN=ON`, `OR2_PS5_FSR=ON` and the SDK path, then build
`test_ps5_fsr`. Set `OR2_EXE` to the player's supported EXE/cache for its real
shader tables; the test explicitly skips without them. To use software Vulkan,
set `VK_DRIVER_FILES` to the lavapipe ICD, and optionally
`VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation`.

The `.cpp` adapters are empty unless their dedicated targets define
`OR2_FSR_VULKAN` / `OR2_FSR4_VULKAN` / `OR2_FSR_FRAMEGEN`, so Switch/Mac/Xbox enhancement globs require no AMD/Vulkan SDK.

Optional FSR 4 kernel-only source/compilation probe (the native build compiles
the complete runtime shaders automatically):

```sh
python3 tools/fetch_fsr_sources.py --version 4 --output work/deps/fsr/4
python3 tools/probe_fsr4_spirv.py --sources work/deps/fsr/4 \
  --dxc /path/to/dxc/bin/dxc --all --output work/fsr/fsr4-probe-all
```

## SDK portability

The build generates adapted copies and preserves the verified AMD sources:
32-bit `wchar_t` context storage, aligned scratch arrays, unified-memory
allocation fallback, Vulkan 1.1 memory-requirement entry points, explicit
caller-provided dispatch and removal of the unrelated frame-generation
swapchain callback. The generated GLSL fixes the SDK's luma-history storage
format declaration to match its RGBA16F allocation. The initial profile uses
FP32 math and generic subgroup behavior.

Shader/resource names are decoded and compared using the compiler's actual
16/32-bit `wchar_t`, without `wstring_convert` or platform wide-string CRT
calls. Both widths are tested, including a complete 16-bit SDK GPU build.
SDK context creation unwinds acquired resources on failure. PS5 activation
failure logs its reason, continues with the legacy renderer, and removes FSR
from the current session's settings instead of exiting the application.
The renderer test covers MSAA-to-FSR transitions for supported sample counts
and recovery after an injected activation failure.

AMD sources:

- [SDK 1.1.4 / FSR 3.1.4](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/tree/c6efa6bf7f2027b3ec94f28578bb5965eabb9e55)
- [Archived FSR 4.0.2 INT8](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/tree/01446e6a74888bf349652fcf2cbf5f642d30c2bf)

Retain AMD license/copyright notices when distributing binaries containing
its SDK code or shaders (3.1 `LICENSE.txt`, 4 `docs/license.md`). The native PS5
package includes the enabled FSR versions' licenses alongside existing notices.
