# OutRun 2006 Coast 2 Coast on PS5 (homebrew, experimental)

The native title renders with Vulkan (the shared `src/render/vulkan`
renderer over a pinned RADV driver) and plays races on firmware 13.60. It
dismisses the Shell launch image after presenting its first frame.
This build installs and runs no exploit;
it needs a homebrew environment that installs packages and gives FTP access
(etaHEN, for example).

## What you need

- Your own OutRun 2006 Coast 2 Coast installation (Steam version), with its
  original `OR2006C2C.EXE`. At first launch the title extracts the supported
  PECompact build in memory, checks the ranges used by the game and saves
  `OR2006C2C.cache` in `cache/`. No executable code from the PC file
  is run. An already decompressed copy is also accepted; other editions are
  rejected.
- `OutRun2006-PS5.pkg` (made by the build, below).

Nothing from the original game is included in the package: the port reads
your own files.

## Install

The title folder is `/data/homebrew/PPSA99106` with either install; everything
the game reads or writes is inside it:

| What | Where |
|---|---|
| The contents of your Steam game folder, unchanged | `/data/homebrew/PPSA99106/pc` |
| Optional arcade files | `/data/homebrew/PPSA99106/arcade` |
| Settings, saves, logs (written by the game) | `/data/homebrew/PPSA99106`, beside `eboot.bin` |
| Prepared EXE image, shader and pipeline caches (written by the game) | `/data/homebrew/PPSA99106/cache` |

This is the layout of every port: the port's own files at the root (here
`eboot.bin`, `sce_sys`, `sce_module`, `licenses`), then `pc/`, `arcade/` and
`cache/`. Older installs keep working: the game is still found at the root,
then in `assets/game`, and the arcade files in `assets/arcade` when `arcade/`
has none; files written in `user/` by older versions are taken over (below).

Either:

- **Package:** install `OutRun2006-PS5.pkg` with your homebrew environment's
  package installer (for example from a USB drive). The installed app itself
  is read-only, so the title uses `/data/homebrew/PPSA99106` as its folder.
- **Folder:** copy the `PPSA99106` folder of the build to
  `/data/homebrew/PPSA99106` by FTP and start it from your homebrew launcher.

Then copy the contents of your Steam game folder, unchanged, into
`/data/homebrew/PPSA99106/pc` by FTP and start the game. The first
launch prepares `OR2006C2C.cache` (text screen with the steps); later launches
start directly.

The game data cannot be inside the package: the PKG builder available for
PS5 homebrew (LibProsperoPkg) caps the image at about 569 MiB and the game
data is about 1 GB.

## Where the title looks for the game

Only inside the title folder (`/data/homebrew/PPSA99106`, mounted at `/app0`
for a folder install): `pc/`, then the folder itself, then `assets/game`,
then `OutRun2006`, or the path written on one line in `retail-root.txt`. The
prepared EXE image is `cache/OR2006C2C.cache` (one already in the game folder
is also read); without it, the first launch prepares it from a readable EXE in
the game folder (text screen with the steps) and saves it in `cache/`.
Later launches show nothing of this.

## Files the title writes

Everything the game writes goes at the root of `/data/homebrew/PPSA99106`,
beside `eboot.bin`, as beside the PC exe: `options.ini`, `savegame/` (an older
`SaveGame/` is taken over once),
`outrun2006.log` (only when Options > Settings > LOG FILE is on) and `crash.txt`. The Vulkan
pipeline cache is `cache/vulkan-pipelines.cache`; RADV's shader cache is under
`cache/radv`. No `user/` folder is created. No writable fallback is created
at the root of `/data` or under `/download0`. Native `--home` / `OR2_PS5_HOME`
overrides must remain inside this title directory.

At the first launch after this change, missing settings and saves are copied
from the former `OutRunPS5` folder. Existing destination files take
precedence; the old folders are preserved. A marker prevents deleted saves or reset
settings from being imported again. Diagnostic flags belong at the root.

Installs from older versions wrote in `user/`: at the first launch of this
version, every file missing at the root (settings, saves, flags) is copied
from `user/` (old caches are not: `cache/` is rebuilt), and `user/textures` and `user/arcade` are moved
to the root when the root has none. Files already at the root are never
overwritten and `user/` is left as it is; it can be deleted afterwards.

## Display settings

Options > Settings adds ASPECT RATIO, RESOLUTION, ANTI-ALIASING and FRAME
RATE rows, saved in `options.ini`. Without a saved value the title starts in
16:9 at 2160p and 60 frames per second; FRAME RATE 120 applies at once on a
120 Hz screen. The game still ticks at 60 Hz: at 120 frames per second every other
frame draws the cars and the camera between the last two ticks
(`src/enhancements/frame_rate.hpp`, after OutRun2006Tweaks). The title opens
VideoOut at 120 Hz when the screen takes it and paces 60 or 120 frames per
second with the flip rate; without 120 Hz the row is not offered. The scanout is the smallest mode holding
the launch 3D resolution. The launcher uses `pic0.dds` when the tile is selected and `pic1.dds`
while launching, with a transparent `pic2` foreground. `pic2` does not replace
the home-screen title text: retail title logos come from the console's
catalog metadata, independently of the application package.

Selection music is `sce_sys/snd0.at9`: looped 48 kHz stereo ATRAC9, at most
2,097,152 bytes. The build validates the artwork and audio before packaging.
Use `python3 tools/ps5_presentation.py --fit-sound input.at9 output.at9` to
shorten an oversized stream on complete superframes without re-encoding it;
the sample count and loop endpoint are updated together. Shell may cache
presentation assets: restart the homebrew mount manager or console before
checking an updated tile. Local file validation does not prove audible
playback on the console.

## Controls

- Cross: confirm; Circle: back.
- D-pad: navigate; left stick: steering.
- R2 / L2: analogue accelerator / brake.
- R1 / L1: shift up / down.
- Options: Start / pause.
- Touch pad: performance overlay.
- L1 + R1 + Options: quit.

## Arcade textures and models (optional)

If you own the arcade version, OutRun 2 SP SDX (Sega Lindbergh), copy its
`data` folder (`or2g/disk0/Jennifer/data`, the `*_xmt.gz` files) beside the
game files:

```
/data/homebrew/PPSA99106/arcade/data/*_xmt.gz
```

The files directly in `arcade/`, or the arcade's whole tree, work too (older
installs: `assets/arcade`). Enhancements > Graphics then has three rows, each
on its own and switched at once, even during a race:
- TEXTURES: the arcade's sharper textures, or the PC's.
- MODELS: the arcade's car and stage models, or the PC's.
- CAR LIGHTING: the arcade's car lighting, or the PC's, on either models.

Arcade is the default for all three. Without the folder the PC's textures and
models stay. No arcade data is included in this release.

## HD texture packs (optional)

Packs made for OutRun2006Tweaks work as they are. Copy the pack's `textures`
folder beside the game files:

```
/data/homebrew/PPSA99106/textures/load/...
```

The game looks in `textures/load/` first, then in `pc/textures/load/` (an
OutRun2006Tweaks install copied whole into `pc/`). Keep the pack's subfolders as
they are. Each DDS replaces the texture its name points to
(`<HASH>_<W>x<H>.dds`, any size): menus, HUD, fonts, stages and cars. Every DDS
format the packs use is read; a file in a format the game cannot read (BC7) is
skipped and the original texture stays. Restart the game after adding a pack.

## Licence of the PS5 binary

The port's own code is MIT (`LICENSE`). The PS5 binary also links
GPL-3.0-or-later components (the native title CRT and libc of the PS5 native
app boilerplate, the PS5_Vulkan recipes) and PacBrew's FFmpeg, built with
`--enable-gpl --enable-version3` and x264. The PS5 binary as a whole is
therefore distributed under the terms of the GPL-3.0-or-later. Its complete
corresponding source is this repository,
https://github.com/r4dius/outrun2-decomp (build: `Build-PS5.ps1`), and the
pinned components listed in `ps5/third_party/README.md`. The licence texts of
everything it links are in the release's `licenses` folder, with `LICENSE` and
`THIRD_PARTY_NOTICES.md`.

## Credits

Inspired and using tweaks by [OutRun2006Tweaks](https://github.com/emoose/OutRun2006Tweaks)
by emoose. See `THIRD_PARTY_NOTICES.md` at the repository root.

OutRun is a trademark of Sega. This project is not affiliated with or
endorsed by Sega or Sumo Digital.

## Diagnostic payload

`OutRun2006-PS5.elf` is a separate payload for a compatible ELF loader. It
uses SDL/VideoOut and the reference CPU rasteriser, for engine diagnostics.

## Building

Run `Build-PS5.ps1` (Windows, WSL Ubuntu-26.04; `-InstallDependencies` the
first time). The PS5 code is part of the single code base: `ps5/source` is
the platform layer around the shared runner (`src/runtime/game_host`), like
`mac/source` for macOS and `switch/source` for the Switch. The build then
packs the title into `work\deliver\ps5\OutRun2006-PS5.pkg`
(`tools/build_ps5_pkg.ps1`, .NET 10 SDK required).

### Vulkan renderer

`Build-PS5.ps1 -InstallDependencies` installs and builds the pinned PS5
Mesa/RADV driver, then the native title (PPSA99106).

To build only the Vulkan native folder/ZIP, without making a package, run in WSL:

```sh
bash tools/setup_ps5_sdk.sh
bash tools/setup_ps5_vulkan.sh --dependencies
bash tools/build_ps5_vulkan.sh
```

Output: `work/deliver/ps5/OutRun2006-PS5-vulkan-native.zip` and
`work/deliver/ps5/vulkan/PPSA99106`. Build files stay in `work/ps5`; the
driver and toolchains stay in `~/.local/share/outrun-ps5/vulkan`.
`OR2_PS5_BUILD_ROOT`, `OR2_PS5_OUTPUT_ROOT` and `OR2_PS5_TOOL_ROOT` override these
locations. The ZIP contains the homebrew title and no original game data.
The title uses `ps5/sce_sys/icon0.png`, `pic0.dds` and `pic1.dds`, generated from
the shared repository artwork by `tools/make_icons.ps1`.
The launcher title is `OutRun 2006: Coast 2 Coast`, without a test suffix.

The Vulkan adapter uses GPU rasterization and SPIR-V pixel shaders (fixed
function, PS 1.1 and PS 1.4), D3D texture/mipmap/cube resources, reflection
targets, depth/stencil, blending, occlusion queries, MSAA, FXAA and GPU
composition of UI/video. Indexed geometry uses persistent GPU buffers and
specialized SPIR-V vertex programs derived from the recovered Switch equations;
clipping runs on the GPU. A reusable CPU path handles unsupported declarations
and diagnostics (`OR2_PS5_CPU_VERTEX=1` selects it for comparison). Submission
still waits on one frame at a time. Console performance is being measured.

Retail particle point sprites use the same clip-space quad expansion as the
Metal port, including distance scaling, textures, alpha and depth state.
Vulkan prepares the bundled PS5 pipeline keys at launch, including when the
driver cache is absent. The worker snapshots and writes the driver cache after
new pipeline creation at the 120-frame checkpoint and on exit. Later launches
also warm keys recorded locally. Driver UUID, shader fingerprint and file
checksum guard cache reuse. Draws outside the captured set can still compile
pipelines. The `[vk-pipeline]` log records their compilation time.
Host tests only persist a cache when `OR2_PS5_VK_CACHE` names a writable file.

To reduce first-encounter and MSAA pipeline compilation, pass a semicolon-separated
list of local runtime cache files in `OR2_PS5_VK_PROFILE_CACHES` (environment for
`build_ps5_vulkan.sh`, CMake cache variable for host builds). The shader generator
freezes the observed program constants and removes dead code with `spirv-opt`
during the build using render states and program IDs. Keep raw runtime profiles
in `work`. The bundled catalogue contains pipeline keys only. Unknown programs link direct
SPIR-V calls to the recovered blob functions, before driver optimization;
this avoids repeatedly inlining the full interpreter dispatch for each slot.
The generator validates the templates and patched call targets with `spirv-val`.
Logs distinguish `prepared=1/1` from `linked=1/1`. `OR2_PS5_VK_LINK_ONLY=1`
forces direct linking for differential host tests, including known programs.
Unchanged uniform uploads and descriptor bindings are reused only within one
command recording; submission/pool reset invalidates their caches.
Uniform descriptors use five dynamic offsets, so changed matrices/constants
reuse a descriptor set when buffers, ranges, textures and samplers match.
Interleaved materials also reuse sets from earlier draws in the same recording;
the cache is cleared at descriptor-pool reset and texture transitions still run
on every lookup. It is bounded to 4096 cached sets per recording.
Vulkan state commands are emitted only when their bindings change; raw command
buffer access invalidates that state cache. Index bounds are cached by buffer
and draw range, invalidated on Unlock/release, and current stream/base bounds
are still checked on every draw. Geometry is retained once per recording epoch.
Native frames submit scene and compositor together at present; explicit game
queries and host frame diagnostics still retire their requested results.
`[ps5-vk-cache]` reports avoided state commands, bounds scans and descriptors.
Native builds keep the CPU/GPU/frame/wait overlay active, but disable the fine
renderer timing zones by default to avoid thousands of clock reads per frame.
Create `/data/homebrew/PPSA99106/profile-renderer.flag` before launch (or set
`OR2_PS5_RENDER_PROFILE`) to enable those development zones. A bounded startup
measurement logs the cost per `steady_clock` read under `[ps5-cpu-profile]`.
Per-draw vertex/command timings are disabled by default as well: even sampling
one race frame costs about 2 ms in native clock reads. The same flag enables
one native sample per 120-frame report window (`sample-frames`); frame and
overlay totals still measure every frame without it.
`OR2_PS5_MENU_TRACE=ON` adds menu ownership/resource counters without switching
vertex calculation to the CPU. One bounded menu capture records pose and the
first indexed geometry's clip coordinates and depth/blend/alpha states.

The native driver is statically linked RADV from the public PS5 Mesa fork;
it presents through `VK_KHR_display`/VideoOut, independently of SDL's video
backend. This path requires a native title, rather than the diagnostic ELF
loader. Vulkan 1.1 and the required attachment formats are checked at startup;
unsupported sampler features fail with an explicit error.

FSR 3.1 is included by default. FSR4 is excluded from the normal title and
settings (`OR2_PS5_FSR4=OFF`), avoiding its neural pipeline compilation before
the first presented image. Older saved FSR4 selections restore to FSR 3.1
with the same quality and output resolution. The optional experimental source
can still be built explicitly with `OR2_PS5_FSR4=ON`.

The native PS5 title uses two persistent Vulkan command-recording workers.
The game thread prepares immutable draw packets; workers record separate
secondary command buffers, which execute in the original draw order. Each
worker has its own command pools for the two fenced frame slots. Small pass
tails stay on the caller to avoid a thread wakeup. Occlusion queries and raw
Vulkan callers remain on the game thread. Game simulation, D3D state changes,
resource registration and GPU submission remain ordered on that thread.

Retail file reads and zlib decompression use the existing background asset
worker on PS5. Required model banks still wait for completion before use;
cache registration and GPU uploads remain on the game thread. Deterministic
host checks retain synchronous reads unless explicitly enabled.

For an identical-settings console A/B, put a number from `0` to `4` in
`vk-record-workers.txt` beside `options.ini`, then fully restart the title.
`0` records serially; remove the file to restore the two-worker PS5 default.
Host renderers opt in with `OR2_VK_RECORD_WORKERS=1`, `2` or `4`.
The bounded `[ps5-vk-workers]` report includes draw counts per worker and the
game thread's wait time. Local synthetic CPU timings do not establish a
console gameplay speedup.

Host validation uses the same adapter and a real Vulkan device, with an
offscreen display instead of VideoOut:

```sh
cmake -S ps5/title -B work/ps5/build-vulkan-host -G Ninja \
  -DOR2_PS5_HOST_TEST=ON -DOR2_PS5_VULKAN=ON -DCMAKE_BUILD_TYPE=Release
cmake --build work/ps5/build-vulkan-host -j 4
VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation \
  ctest --test-dir work/ps5/build-vulkan-host --output-on-failure
```

Set `OR2_EXE` to your supported EXE/cache to include the recovered vertex and PS 1.1/1.4
bytecode tests. The tests compare geometry and pixels against the CPU reference and cover
reflection lifetimes, mip updates, display orientation and antialiasing.
Host checks and a successful native title build do not establish console
compatibility or complete gameplay; hardware testing is still pending.

This project is released under the MIT License (see `LICENSE`).

It includes code adapted from [OutRun2006Tweaks](https://github.com/emoose/OutRun2006Tweaks) v0.6.1 (commit 08e5efb) by emoose, under the MIT License; other third-party components keep their own licenses (see `THIRD_PARTY_NOTICES.md`).

Feel free to reuse any part of this project in your own work. Please give proper credit where due.

If you reuse our modifications, please keep an appropriate reference to this project and its contributors.

This project is developed and maintained in my free time.

If you enjoy the project and would like to support its development, donations are appreciated but entirely optional:

https://ko-fi.com/r4dius
