# Native PSP scenery on the Vita — Palm Beach and its variants

The GXM backend can read the original data in `ALL.PSP`, without a PC PMT pack or an
intermediate DDS. The rest of the game (cars, effects, interface and simulation) keeps its
current path. **The prototype is now opt-in**: the r3 hardware transition loaded PALM_T
and then lost all the scenery. The five Palm banks have validated data, but their full
rendering in a race is not validated. Without an explicit filter, the port again uses the
corrected converted pack. Building and testing on a computer prove neither rendering
fidelity nor a 30 fps target on the console.

## Installation and activation

Keep the PC data the game needs. Copy your own `PSP_GAME/USRDIR/ALL.PSP` into the data
root the port already resolves. No additional physical path is written into the engine.
The VPK contains no game data.

Use the `gxm` backend in the existing selection file `vita-backend.txt`, then these lines
in `options.ini` in the game's user directory:

```ini
psp_native=1
psp_archive=ALL.PSP
psp_native_stages=palm,palm_t,palm_bt,palm_br,palm_r
```

`psp_archive` is relative to the data root; an explicitly given absolute path is also
accepted. If the archive is missing or disabled, or if the backend is vitaGL, the usual
loading stays active. The stage filter is empty by default; the lines above explicitly
enable the prototype for its diagnosis. `psp_native=0` allows the comparison test after
a restart.

The existing `psp_stage_pack` option still selects the **converted** pack for the files
the native reader does not support. Keep its value identical between the two runs. Do
not use `psp_native_stages=*` for now.

## Rendering path

- The reader looks up the original entries by their hash in the archive, validating
  sizes and offsets. It pre-decodes the GE lists when the bank is opened.
- The PSP section lists and their `0x8000` bit are kept. Only the size word the PC owner
  expects is added in memory. No converted file is written.
- Node references join the existing queues to keep their order with the cars and
  effects, but bypass the PC PMT traversal, the PC materials and D3D9.
- Vertices keep their compact formats (notably u16 UV, s8 normal, f32 position). The GPU
  receives these attributes directly; normals are not expanded to float3.
- P4/P8 texture indices and palettes stay indexed. The PSP layout is adapted to the GXM
  layout once at upload. This memory adaptation is needed between the two GPUs; it does
  not produce a PC/DDS pack.
- Shaders and layouts are cached. GE passes keep their local or inherited blending, with
  the depth comparisons inverted to share the PC Z-buffer.
- The alpha test is specialised per GE function. GXM surfaces without depth get an
  initialised disabled descriptor, to keep a defined fragment mask.
- GXM calls are ordered with the existing relay. After a PSP batch, the D3D device's GXM
  caches are invalidated so that the next car restores its states.

Visibility uses the nodes' spheres and the Vita GPU's clipping. The PSP `BBOX/BJUMP`
commands are recognised and counted, but their hardware rejection is not reproduced. The
`0x8000` bit is kept as clipping information, without attributing any measured gain to it.
Light projections rely on the current engine's matrices; their look still has to be
compared with the PSP.

Banks containing morphing, node animation, GE external calls 0/1 or an unsupported
billboard are explicitly refused. The parser reads the 66 stages; this does not mean the
rendering of the 66 stages is implemented. PALM contains none of these animations.

## Simulation and measurements

The Vita bridge now returns the cooperative state that lets the engine consume the ticks
of its 60 Hz clock. The former return forced a single update per frame, even when the
display dropped to 30 Hz. The `ticks/image` counter (ticks per frame) lets you check the result in a race:
about 2 at 30 fps when the simulation catches up its time. The menus keep the engine's
particular rules.

With profiling or diagnostics explicitly enabled, every 60 frames the log contains:

```text
PSP native: fps=... ticks/image=... batches/image=... nodes/image=...
```

Loading also prints `PSP native bank ...`, with the compact sizes. For PALM, the parser
finds 2,039,448 bytes of vertices and 504,192 bytes of texture/palette indices (excluding
the backend's alignments and allocations). The `sample` profiler now follows the main
thread, the GXM relay and the CPU render worker separately.

Compare two launches with the same clocks, resolution, reflection, draw distance,
thread/worker, fps limit, car and route: `psp_native=0`, then `=1`. Keep the explicit
filter of the five banks above for this run: `=1` alone no longer selects a native stage.
Keep the same `render_worker` setting between the two runs. To measure the game without
the profiling cost, back up and then temporarily rename `vita-profile.txt`: its presence
enables the per-event counters, and `sample` adds a measuring thread as well as reports on
the card every ten seconds. The log must confirm non-zero native batches in the race; a
recognised archive is not enough. For this diagnosis, the explicit filter is limited to
the five Palm banks. BEAC also uses GE external lists 0/1 and billboards that this
integration still refuses. Wait for the shader compilations to finish before taking the
figures. Report `ticks/image` together with the fps: the former slowed-down simulation
must not be mistaken for an optimisation. Vita3K fps only serve to diagnose the emulator.

## Verification and sources

The standalone tests are in `vita/tests` and build with CMake on a Linux host. The
archive used for these checks is the locally supplied PSP USA v1.03 edition.
`psp_stage_check ALL.PSP STAGE...` validates the models and the sections;
`psp_runtime_check ALL.PSP new-temporary-directory [STAGE]` checks loading from another
root, the transport of the sections, stage filtering, culling and every section
selection of the requested bank. The ten PALM tables total 229,150 references, 7,529 of
them with the `0x8000` bit. PALM_T contains 217,353, PALM_BT 206,917, PALM_BR 203,629 and
PALM_R 211,835. The test also refuses a corrupted last table, including beyond the first
six tables.

GPU validation done in Vita3K: submission of the PALM lists (2,449 decoded draws,
152 textures), pixel comparison of a P4 pattern with the three compact layouts, and a
check of the eight alpha functions on a target with depth. The colours and the visible
columns match the expected references. The game's classic path also reaches the race in
the startup test. This check does not replace a PALM race on the console: the full
visual integration, the headlights, the reflections and the real throughput on the Vita
remain to be verified.

The local revision `native-psp-r2` fixes the black screen at startup after the Ferrari
logo by restoring the portable FFmpeg library the port already used. In FFmpeg 7.1.1,
the ARM NEON YUV/RGBA conversion wrapper returns zero instead of the number of lines
produced; the title decoder then refuses that frame. The standalone test reproduces this
zero return on 12 frames, against 480 lines per frame with the portable library. The
dependency build script now disables the assembler to keep this configuration.

Shared changes are limited to the copies in `vita/opt/patches`. The shared sources in
`src/` are not modified by this feature. A signature of the header overlays invalidates
the old objects when a patched header is added, to avoid differing definitions between
compilation units.

The local revision `native-psp-r3` also fixes the converted pack. `work/psp/pack_bin.py`
derives the number of object tables from the header size; the former limit of six left
`0x8000` bits in the following tables. On PALM_T, the first index `0x8060` was read as a
negative integer by the PC renderer and produced exactly the crash offset `0xffe6b5cc`
seen on the console. The 66 banks and 11,924,466 references were checked; 53 corrected
BIN files were deployed with a backup and an FTP readback. The native path keeps these
PSP flags but masks their bit before accessing the node.

In normal play, the periodic statistics are no longer written to the card. The hidden
SELECT panel no longer samples history nor formats text. When it is visible, the
interface's XYZRHW batches go directly to the GPU, with the perspective restored and the
viewport adapted, instead of converting every vertex on the CPU. A GPU check of three
viewport/perspective cases verifies fifteen UV samples with a maximum error of two levels
out of 255; a full startup also checks the panel over the race HUD. This is neither a
measured gain on the console nor a guarantee of 30 fps.

Revision `r4` puts the native prototype back behind explicit activation after the loss
of scenery reported at a transition. It enables the background reader and the 1.5 ms
bank preparation budget, reuses the cache of asynchronous requests and caps the
simulation catch-up at three updates, as the PSP does. The tests of the real reader and
of the patched loop pass on the host. Startup and performance of this new EBOOT remain to
be verified on the console; the preparation forced at the first draw can still block.
The simulation cap can slow down game time under overload and is not an fps gain. The
full comparison is in `work/vita-native-20261018/out/COMPARAISON-PSP-VITA.txt` and the
reusable techniques in [the shared catalogue](../PERFORMANCE.md).

After the r4 hardware run, the race start stays on the loading screen and then the sound
stops for at least 30 to 60 seconds. r5 therefore restores synchronous reads and the
unbudgeted bank drain by default; the asynchronous integration remains to be diagnosed.
The cache, the simulation cap, the BIN fixes and the XYZRHW rendering are kept. The logs
do not establish the exact cause of the block. A reader exception is now turned into the
end of the request with an error, instead of leaving the worker before publication; the
file is closed by RAII. A test of a real failed allocation in the reader confirms that
the queue resumes.

For explicit diagnostics, `vita-async-assets.txt` containing `1` enables the
asynchronous path; absent or containing `0`, it stays disabled. `vita-io-debug.txt`
containing `1` opens `vita-io-trace.txt` in the resolved user directory. This log traces
uncached reads, actual waits and, since r6, the preparation of graphics banks, with the
thread identifier and the time, without per-event/per-draw profiling. The log planned by
r5 was not created on the console although the trigger was present; the exact cause is
not established. r6 uses a dedicated unbuffered stdio stream, independent of the data
files, and writes in the startup trace whether the trigger was recognised and whether
opening succeeded. The two options are independent; remove the diagnostic file after the
run, before measuring fps.

The r5 hardware run reaches the race and the finish with fewer large hitches, according
to the user's feedback. Stutters remain at the first junction and at the finish;
performance is still insufficient, and the water is missing after the left junction
imposed by the first C2C race. The fresh trace confirms r5 and shader compilations
during the run, without allowing the loading pauses to be attributed or quantified. The
native PSP prototype stays disabled.

r6 keeps the PSP strips with TME=0: the former converter removed them. The five Palm PMT
files recover 16 to 19 strips each, including object 5, previously empty (a horizontal
four-vertex plane). All the previous textured strips and the nodes are kept, and the five
PMT files pass the independent reader/validator. This fixes a proven loss of geometry;
the return of the water and its look remain to be verified on the console. The corrected
BIN files and the PSP archive are not rewritten.

The r6 node traversal reuses the transformed radius computation while the matrix base is
the same. The cache is local to the object and includes the recursion and the node
lists. The 882 checks against the r5 traversal verify the same entries, LOD, depths,
matrices and stack effects; a case of 512 nodes with a common base goes from 512
vector/square-root computations to one. This result about the mechanism is not a
measured fps gain on the Vita.

r6 with the IO log enabled crashes at the first logo. The fresh trace writes
`bytes=zu (null)` and then stops at the first read request; disabling only the log, with
the same EBOOT, gets past the logos on the console. A standalone ARM test linked against
the same VitaSDK libc reproduces the wrong output with zero bytes and then the crash with
a non-zero size: `%zu` does not consume its argument, and the following `%s` interprets
the size as an address. The engine's host tests had not detected this incompatibility of
the target formatter. r7 uses `%u` with an explicitly `unsigned` argument. The same test
checks sizes 0, 1, 131072, UINT_MAX, a time beyond 32 bits, the following path and
truncation without overflow. No Vita3K is started.

Technical references: [GE vertex pipeline, PPSSPP](https://www.ppsspp.org/docs/psp-hardware/gpu/ge-vertex-pipeline/),
[GXM API, VitaSDK](https://docs.vitasdk.org/group__SceGxmUser.html).

### R8: continuous cost, caches and the water object

User feedback on r7: performance still low in the race, water still missing. The fresh
r7 trace is valid and the IO log is then set back to 0. Music reads use thread
`400601ff`; blocking model loads use the main thread `40010003`. The old FPS log and the
former sampler are not measurements of this session.

The r8 node traversal removes the copy of the world matrix into a slot immediately
overwritten by the view, as well as the associated simulated push/pop. The final scratch
slot is unchanged. The 882 comparisons against the previous traversal pass, overflows
included. The r6 radius cache stays active.

The asset store now shares file identity between paths and numeric resources, with ASCII
case and separators normalised. Compressed data already present can feed the inflation
worker without a new read. Raw and decompressed representations stay distinct. The index
uses keys, not pointers; a copy of the store stays self-contained. Missing optional WAV
files no longer trigger a directory walk on the Vita. The tests cover a deleted source,
case aliases, copying the store, size limits, exceptions and worker recovery.

Object 5 of the PSP PALM models has only one node and a one-metre square; PC object 5
has 351 nodes, large surfaces and four animated streams. Keeping the PSP square was
therefore not enough. `work/psp/hybrid_stage.py` rebuilds a model with the nine other
PSP objects and PC object 5, its five required textures and about 84 KB of vertex
streams. It also takes that object's PC visibility table; replacing only the PMT would
not be enough. The five Palm variants pass the real PC PMT reader. The nine PSP objects
decode identically, the animated streams/indices/materials/textures of the PC object are
unchanged and every reference of the 591 sections is within the model's bounds. This
check does not yet guarantee the look of the water on the console. The reusable program
takes six paths: `hybrid_stage.py PSP_PMT PSP_BIN PC_PMT PC_BIN OUT_PMT OUT_BIN`, with
`--objects 5` by default. Use the converted PSP files as inputs, not an already generated
hybrid output. The r8 preparation keeps these inputs in
`work/vita-native-20261018/r8-before/pack/`.

`sample-only` in `vita-profile.txt` starts a 30-second capture on entering the race,
every 2 ms, without event timing or repeated reports. The file `vita-sampler.txt` is
written once after the capture stops. Remove the trigger before a final in-game FPS
comparison.

PSP media: 480×272 H.264 PMF, 44.1 kHz stereo ATRAC3 music. The names of 66 tracks were
found and verified against the archive's hashes; SEGA441 is not present under its table
path. The SDK's SceAudiodec API exposes ATRAC9, MP3, AAC and CELP, with no ATRAC3 entry.
The current player uses Bink and Vorbis: a plain substitution is not enough. The title
video is closed during races. No media replacement or decoding gain on the Vita is
claimed.

### R9 / R10: water validated, renderer waits and FXAA

The player confirms the water is back with the R8 hybrid pack on R9. The junction seems
to pass a little better, but continuous smoothness is still bad. The fresh R9 capture
contains 13,451 observations per thread: 19.5% of the main thread's observations are in
the wait for the CPU render worker, 12.8% in the audio lock. Shadow preparation now
takes only 0.2%. These stacks include waits and descheduling; they are not measurements
of CPU usage or FPS. The former R8 sampler is kept separately.

R10 sends the characters' raw flush 405350 through the queue copy already used for the
other asynchronous flushes. The 410670 reset of the shader words is ordered on the same
worker. The palettes/matrices stay owned by the command; the producer queue is kept, as
405350 requires. Bank metadata changes keep a barrier before mutation. The audio mixer
moves from core 1 to core 2; the CPU render worker stays on 1. Audio decoding and sound
data do not change. Hardware gain to be measured.

FXAA is offered in Options > Settings > ANTI-ALIASING on the GXM backend, with
`antialiasing=off/fxaa` saved in the game's user folder. It is off by default. The
filter reuses the directional computation of the Switch port and keeps the centre alpha.
It runs before the HUD, in a temporary colour surface; the colour images are swapped
after the end of the scene, keeping the original depth/stencil. No second blit is
needed. The additional resources are created only on activation. A preparation error
sets the option back to Off without becoming a fatal rendering error.

R10 tests: 147 checks of the worker and its commands; 16 checks of the settings,
persistence and the colour/depth swap; compilation of the shader to HLSL and 104,469
checks of the same computation on small host Vulkan images (llvmpipe), including flat
areas, diagonals, low contrast, alpha and edges. This does not yet validate the look or
the cost of FXAA on a real Vita. Profiling is turned off after retrieving the R9
capture. Vita3K remains forbidden.

### R11: FXAA presentation and throughput measurements

R10 run: the player reports no visible FXAA effect and perhaps slightly better
smoothness, then asks to rely on the logs. The trace is fresh and the filter's exact GXP
was retrieved, with no preparation error. No log proves, however, that the pass ran or
that pixels changed. The sampler is identical to R9's; no R10 FPS gain is therefore
quantified.

R11 merges FXAA into the existing quad that presents the PC frame on the screen. It
removes R10's temporary surface, extra pass and colour swap; it no longer depends on the
42D710 trigger or its occlusion state. The full-screen and letterboxed paths use the
same filter choice. The HUD included in the PC frame is now filtered too. The movie and
frontend layers composited separately keep their shader. The filter's directional
computation is the one tested in R10. The Vita build passes, but the visual result and
the cost remain to be verified on the console.

`vita-frame-stats.txt` containing `1` arms a light capture at launch.
`vita-frame-metrics.txt` receives a summary after 30 seconds of visible racing for each
Off/FXAA state. Resolution and FPS limit changes isolate the windows; the menus reset the
interval anchor. The collector uses fixed memory, with no panel or per-event timers, and
writes only at the end of the capture. 2967 checks cover its computations and limits.
Pause is excluded; compare Off/FXAA within the same launch, because the results file is
replaced at startup. Throughput is measured between returns of the present calls, with
the GPU queue bounded; these are not timestamps of the display scan-out. The
record/present times include waits and overlap, and are not CPU percentages.

The underlying work items are detailed in
`work/vita-native-20261018/out/CHANTIER-VITA-R11.txt`: GXM scenery prepared from the
compact resources, complete native metadata, a streamer with GPU preparation state and a
compact presentation separate from the PC address views. Their value is supported by how
the PSP works and by the current pipeline; their hardware gain remains to be measured.
They are not announced as delivered in R11.

### R12: PSP cars and characters

The player confirms that the R11 FXAA works visually. The two 30-second windows give
13.164 fps without the filter and 15.958 fps with it, at 960×544. The moments and the
traffic differ: this result does not measure the filter's isolated cost and does not
mean it speeds the game up. Overall throughput is still insufficient.

R12 adds a separate `psp_actors/` pack, selected independently of the scenery pack. It
contains the 30 player variants, the 30 rival banks, the traffic, 13 character banks and
three driver banks. The PSP assembly and LOD tables come from BOOT.BIN, identified by the
30 consecutive resources and the 44 model strings. The player's vehicle keeps the seat
and steering wheel positions, identical between the PC and PSP tables.

The geometry still goes through the current renderer's transport format. This is not a
complete native GE/GXM renderer. Vertices are welded by their complete attributes,
weights and all morphing streams included. Opaque strips sharing a material are merged;
alpha strips keep their order within each group. The PSP's particular shadow volume
sources are not taken for GE lists: the unused PC volumes stay disabled, the flat
shadows are kept.

Textures are prepared as BC1/BC3, with all the mipmaps the loader asks for. Otherwise its
D3DX step decompresses the whole image again to generate the missing levels; a test of
the real loader reproduces this expansion. BC3 alpha masks use endpoints chosen
separately from the RGB compression. Compression remains lossy. The PC and PSP palette
indices also differ: 95 lines of PSP choices and the mapping of the 16 shared colours
make it possible to keep the small PC palette, including when mixed with PC cars.

The PSP assembly and inverse-bind CHR files go with their models. The hands need 28
additional mappings. Seven character PMT files referenced by the PC do not exist in this
PSP archive: AUT01/02/03 and the MH00/LH00/GH00/GH00_USA variants. Their PC model and
descriptor stay together. The pack overwrites no original in Cars, Chr or DRIVER.

The user file `vita-actors.ini` chooses the families at the next launch:

```ini
player=psp
rivals=psp
traffic=psp
characters=psp
```

Each value can become `pc`. The choices stay fixed during a run so as not to mix the
caches and the tables. A missing or incomplete pack reverts the whole set to the PC
actors and says so in the trace. The scenery textures and the R8 hybrid water are not
changed by R12. The smoothness and the final look of the new actors still have to be
verified on the console.

### R13: grey car bodies fixed and new profile

The R12 run on a real Vita gives 403 frames in 30.065 s: 13.404 fps at 960×544, filter
off. Median 71.289 ms, p95 86.867 ms, worst interval 415.948 ms. The four PSP families
are active. The player notices a slight improvement and grey cars; this result is still
very far from 30 fps. The retrieved sampler dates from 20:56, before R12: it does not
describe this run.

The grey problem comes from the CALL(0) contract, which is built in the PSP BOOT at
3B48..3D8C and registered through 18F88. It enables ABE and ALPHA=A2 with the fixed white
destination factor: destination + source × source alpha. R12 kept the second geometry
but ignored this state, hence the opaque replacement of the paint by the initial grey
cube. R13 keeps the additive blend within the opaque pass, then restores the pass state
for each material. The sampled alpha takes part in the blend; the initial cube is
transparent black, so it contributes nothing as long as no real reflection is bound. The
rival/traffic banks have no dynamic reflection bound: their fallback therefore adds no
false grey reflection. The A2 blends of the traffic lights are kept too. This is not a
rewrite of the renderer.

The material regression check rejects the R12 pack and accepts R13. Eleven checks run
the pass's production methods: blend factors, texture alpha, opaque fallback and
transitions between passes. The real loader passes 26,833 checks; the 450,312 triangles
are all present, with the PSP blend factors verified on top of the geometric attributes.
The player confirms the colours are back on a real Vita. The fresh R13 capture
(`hw-stutter-20261018-233751`) gives 395 frames in 30.062 s: **13.140 fps**, 76.106 ms
per frame, median 73.225 ms, p95 87.593 ms, worst interval 415.289 ms.

The 30-second `sample-only` capture samples the stacks without per-event timing, panel
or IO log, to identify the costs and waits of the current renderer. In this run, 17.5%
of the main thread's samples are in the wait for the audio lock and 16.0% in the wait for
the CPU render worker. These are presences in zones over real time, not CPU usage rates
and even less GPU durations. The profile then lacks the audio thread and the callers of
the fences. Captures are turned off after retrieval; their cost still has to be told
apart from a final measurement without diagnostics.

### R14: work budget and a first reduction of the audio cost

The PSP resources stay those of R13; no new pack is needed. The port remains an adapter
of how the PC works, with CPU preparation of commands, render states and
synchronisations. Reducing the models does not remove these costs. The next goal is to
explain the 76 ms measured and then reduce the critical path towards the 33.3 ms budget.

The Vita overlays of PcSound, MusicStream and MenuAudio use float computations for the
interpolation and the per-sample gains. Positions and clocks are unchanged, and
accumulation stays double. Quantisation saturates then rounds without the two libc
lround calls per stereo frame. A reference/optimised comparison covers 1,158,800 samples,
18 voices, variable frequencies, loops, ends of file, mono/stereo WAV, a real Vorbis
stream, the menu effects and the combined mix. States and clocks are identical; the
largest difference is one 16-bit PCM step (179 samples changed). This validation does
not measure the gain on ARM. The audio lock is still needed with the current state
sharing; no unprotected unlocking is introduced.

The capture now includes the audio mixer, its sub-zones, the callers of the worker waits
and the raw runClocks deltas of the four threads. The unit of these kernel counters is
not assumed: no CPU percentage is derived from them. The per-frame counters give draws,
triangles, programs created, scenes, CPU waits on the GXM queue, notifications and
finishes. Resource retirement can include notification waits: these durations overlap
and do not add up. They are not GPU timestamps. No extra finish is forced for profiling.

The inherited blend read added in R13 is now lazy: building a Flush to manipulate a
matrix no longer reads the device. The 15 material checks keep the reflection and the
opaque state, including with a cold Flush. The 3,017 metrics checks also cover the
counters' anchoring and the exclusion of menu work. The 147 worker checks pass. The real
R14 gain remains to be measured in the same first C2C race, without the panel.

### R15: comparison with and without the OGG music

Diagnostic requested by the player: disable only the OGG music tracks, keeping engines,
effects, PCM voices and video audio. The file `vita-no-bgm.txt` in the resolved user
directory is read once at startup. `1` short-circuits valid BGM requests before the
reads, the start of the loader, the creation of the decoder and the mixing of that
track. `0` or a missing file keeps the R14 path. Any WAV replacements of these tracks
follow the same switch; none is installed on the Vita.

The engines/effects and the audio thread stay active: the run measures the music's
share, not the cost of the whole audio output. The startup log and the metrics line
`bgm_disabled=1` identify the capture mode. Changing the file and restarting allows a
comparison on the same EBOOT, with the same first C2C race, resolution, FXAA and
capture. R14 has no fresh hardware capture yet; do not attribute the whole R13/R15
difference to the OGG files alone. No R15 gain is measured yet.

Conditional lead reported by the player: if cutting the OGG music brings a gain, try the
PSP ATRAC3 tracks through the compatibility path available on the Vita. The absence of
ATRAC3 in SceAudiodec is not enough to rule this out: the native Vita player ElevenMPV-A
uses another interface, SceAudiocodec, with SCE_AUDIOCODEC_AT3 and sceAudiocodecDecode.
Its code is a feasibility reference, not a cost measurement for this port. Check module
loading, the parameters of the game's tracks, the loops, the buffering and the time spent
under the lock before integrating this path. Wait for the R15 result; no change to the
player and no module installation is made at this stage.
Reference: https://github.com/GrapheneCt/ElevenMPV-A/blob/master/ElevenMPV-A/source/audio/at3.cpp

First R15 hardware reading, music disabled, archived in `hw-stutter-20261019-003553`:
421 presents in 30.019557 s, **14.024 fps**, mean 71.305 ms, median 68.339 ms, p95
80.189 ms, worst interval 545.508 ms. The trace confirms the R15 start without BGM and
the `bgm_disabled=1` metrics. The last R13 gave 13.140 fps, but this difference includes
the R14 changes: on its own it does not measure the cost of the OGG files. Music is
enabled again on the same R15 for a check with the same settings and the same capture.

The main thread is still sampled 13.9% in the audio lock and 16.1% in the CPU worker's
fence. The audio mixer spends 42.1% of its observations in PcSound::mix_add (PCM
engines/effects); these are stack presences over real time, not CPU usage. Audio is
therefore not just the OGG decoder.

The counters give 616.21 draws and 70,369.80 triangles per present, 616.16 of the draws
with a GPU vertex shader, and five scenes. Mean CPU wait on the GXM queue: 0.033 ms;
resource retirement: 0.003 ms; no notification/finish wait measured. This points the
search towards CPU work and exchanges between threads; it is not a measurement of GPU
execution time.

The fence addresses resolved with the R15 ELF identify
RenderWorkerDevice::get_render_state: **11,789 waits, 4,005.778 ms in total** in the
capture (about 9.5 ms per present, within the window's edge limits). The wrapper waits
for the worker before every read. Helpers do Get/compare/Set while the relay already
deduplicates the states on Set. Next lead to check: keep the reads needed for saves and
restores, but send known values directly, in order, to avoid these comparison barriers.
Do not replace the reads with a stale cache while the worker modifies the states. The
particle path 41BD10 combines these reads with queued matrix/state changes; it stays on
the main thread. These comparisons are now handled in R16, described below.

### R16: ordered graphics states without comparison reads

The second R15 run, music enabled (`hw-stutter-20261019-004047`), measures 383 presents
in 30.037614 s: **12.751 fps**, mean 78.427 ms, p95 100.348 ms, against 14.024 fps /
71.305 ms without music. Same EBOOT and same settings, but about 3.4% more draws: do not
present 7.122 ms as a constant of the decoder. The ATRAC3 lead is set aside; music stays
enabled to work on the engine's costs.

The music-enabled capture counts 10,612 waits in `get_render_state`, 3,802.345 ms in
total (about 9.93 ms per present, overlapping window and threads). The main thread is
observed 17.6% in the audio lock and 15.1% in the worker's fence. There is also work in
the race manager, the AREA manager, the player control, the particles and the drivers.
These stack observations are not CPU usage measurements.

R16 only changes the Vita overlays of `pc_render_flush`, `race_particles_draw`,
`pc_sprite_2d`, `pc_glare`, `pc_shadow_volume`, `pc_headlight_pool` and `rob_flag`: 25
Get/compare/Set sites become ordered Sets. The Vita relay already drops identical states
after the previous commands; the producer therefore does not need to drain the worker to
decide whether a known value must be written. The Gets that really save the incoming
state stay. No cache that assumes it knows the still-queued changes is introduced.

The 582 shared files of the mirror stay identical to R15. The normalised check of the
seven sources confirms that only the comparison tests and their comments changed; every
other operation is kept. The production tests pass: 82 material/worker checks (64 of
them FIFO snapshots with the worker blocked, with no read or wait by the producer), 147
race/matrix checks and 12 checks of the glare saves/restores. The latter keep the fences
required by accesses to shared globals; the test checks the old values, the restore
order and the dirty flags. The behaviour is verified on the host; the R16 hardware gain
remains to be measured. No change to audio, assets, resolution or FXAA.

R16 reading (`hw-stutter-20261019-010407`): 387 presents in 30.032835 s, **12.886 fps**,
mean 77.604 ms, p95 89.264 ms, worst 547.550 ms; 5 intervals above 100 ms. R15 with music
gave 12.751 fps / 78.427 ms / p95 100.348 ms / worst 423.805 ms and 20 intervals
>100 ms. The mean difference of 0.135 fps is negligible; it does not solve the overall
problem. R16 draws/triangles are slightly more numerous (644.66 / 73,376 per present).
Do not infer a general cure of the stutters from this single run.

The R16 sampler starts at 32,145 ms in the trace, but the metrics only finish their 30
active seconds at 74,141 ms. The `mode==16` trigger does not exclude loading, the intro
and the pause as the frame metrics do. The windows therefore differ by about 12 s; the
trace does not allow this difference to be attributed exactly to one of these states.
The 3,077 state-read waits (7,255.197 ms in total) must not be divided by the 387 frames
of the other window. R16 reduces the comparisons but leaves synchronous state saves in
the particles; the waits can cluster.

### R17: particle saves/restores queued

The particle geometry is still prepared on the main thread. A Vita binding with a local
lifetime intercepts only the device's saves/restores: the worker reads the 19 states and
the four textures after the previous draws, then restores these values after each pass.
The AddRefs of GetTexture are balanced by Releases after use. Each snapshot is owned by
the commands, even after the main-thread binding is destroyed. On a preparation error,
cleanup restores the state and releases the references. The known writes resetting the
render globals are queued too, with address/value copied; no pointer to a temporary
PcRaceCall is kept.

The path without a worker keeps the synchronous helpers. The particle module's temporary
save words no longer serve as inter-thread transport on the Vita path: the snapshot
belongs to the commands. The GPU states, the two passes and the final writes stay
ordered. The hook does not affect rob_flag.

122 checks run the real save/restore helpers, compare the synchronous/queued traces,
check states modified by earlier commands that are still blocked, repeated/null
textures, temporary UP vertices and cleanup after an exception. With the 241 existing
checks, 363 rendering checks pass; the metrics pass 3,020 checks, including their new
bounds.

The sampler now starts with the same predicate as the metrics: race not paused, without
loading, frontend or video. Both logs contain their steady-clock bounds to check the
windows. The music, the assets, the graphics settings and the original shared sources
stay identical. The R17 gain on hardware remains to be measured. Vita3K was not started.
