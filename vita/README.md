# OutRun 2006: Coast 2 Coast on PS Vita

The game as a homebrew VPK for a PS Vita (or PS TV) running HENkaku /
Ensō. Nothing from the original game is in the VPK: it reads your own Steam
game folder from the memory card.

Status: in development. The game boots, plays races to the finish and runs
the menus on hardware, but is still slow: about 13 frames per second in a
race at 960x544 (last measure, see [NATIVE_PSP.md](NATIVE_PSP.md), R17), far
from the 30 frames per second aimed at.

The experimental native PSP stage path (GXM, Palm Beach) and the PSP actor
pack are documented in [NATIVE_PSP.md](NATIVE_PSP.md), including archive setup,
limitations and console comparison.

Vita may replace PC loading, scheduling and rendering paths while retaining the
original reconstruction as a reference. Reusable techniques and their validation
status are tracked in the shared [performance catalogue](../PERFORMANCE.md).

## Install

1. Install `OutRun2006-Vita.vpk` with VitaShell.
2. Copy the Windows Steam game folder of OutRun 2006: Coast 2 Coast (with
   `OR2006C2C.EXE`) to `ux0:app/ORUN20060/pc/`, next to the installed
   `eboot.bin`. The `_Redist` folder is not needed. The game never reads or
   writes outside `ux0:app/ORUN20060`; an install made for an older build in
   `ux0:data/outrun2/` is still found (its `options.ini` and `SaveGame/` are
   copied once into the new folder, never changed there).
3. The shader compiler of the system must be extracted once:
   `ur0:data/libshacccg.suprx`, with the ShaRKBR33D homebrew (most vitaGL
   ports need it).

The game folder `ux0:app/ORUN20060` holds:

| Path | Contents |
| --- | --- |
| `eboot.bin`, `sce_sys/` | the VPK |
| `pc/` | the Steam game (your copy) |
| `psp/` | optional: the PSP game's `ALL.PSP` (see below) |
| `cache/` | made by the game: the checked EXE data, compiled shaders (`gxm_cache/`, `shader_cache/`) |
| `options.ini`, `savegame/` | settings and saves |
| `outrun2006.log` | only with LOG FILE on |
| `crash.txt` | after a crash |

The first launch reads `pc/OR2006C2C.EXE`, checks the data the game uses and
saves it in `cache/` (text screen with the steps). Later launches start
directly. Deleting `cache/` only makes the next launch prepare it again.

### Graphics backend

The VPK draws with vitaGL by default. A file `ux0:app/ORUN20060/vita-backend.txt`
containing `gxm` selects the direct sceGxm backend, the only one with FXAA
and the native PSP stage renderer below.

### Optional: data from the PSP version

These come from your own copy of the US PSP edition of OutRun 2006 Coast 2
Coast (v1.03, the version the reader, tools and tests were made with).
Nothing from it is in the VPK.

- `ALL.PSP` (from the US game's `PSP_GAME/USRDIR/`), copied to `psp/`: read directly by the experimental native PSP stage renderer
  (GXM backend, Palm Beach only, off by default; `psp_native` and `psp_native_stages`
  in `options.ini`, see [NATIVE_PSP.md](NATIVE_PSP.md)).
- `psp_actors/`: the PSP cars, rivals, traffic and characters, converted
  ahead of time from the same archive, in `pc/`; `vita-actors.ini` (game folder) chooses `psp` or
  `pc` for each family. The PC actors are used when the folder is missing.
- `psp_pack/`: the PSP stage models converted to the PC format, used with
  PSP STAGES (`psp_stage_pack`) on.

The arcade textures and models of the other ports are not used on the Vita.

## Controls

| Action | Vita |
| --- | --- |
| Steer | left stick, d-pad |
| Accelerate / brake | Cross / Circle |
| Shift up / down | R / L |
| Confirm / back | Cross / Circle |
| Start / pause | START |
| Performance overlay | SELECT |
| Quit | L + R + START |

## Display settings

Options > Settings has ASPECT RATIO (16:9 Hor+ across the 960x544 screen by
default, or the PC's 4:3 with bars), RESOLUTION (the 3D image height: 360, 480
or 544 lines; 544 by default), FRAME RATE (60 by default, or 30) and, on the
GXM backend, ANTI-ALIASING (Off by default, or FXAA). The game runs its logic
at 60 Hz as on the PC: at 30 frames per second each shown frame runs two
ticks.

The enhancements that cost CPU or GPU time start off on the Vita (sky glow,
wide culling, HD characters, sun flare, Xbox lighting); they can be turned on
in Options > Settings > ENHANCEMENTS. GRAPHICS > RENDER CORE moves the PC
renderer's work to a second CPU core, or keeps it on the main one. `options.ini` also has
`cpu_clock` (444, the default: CPU 444 MHz, bus and GPU 222 MHz; 333: the
system's clocks) and `reflections` (the car reflection cube).

## Performance

- CPU: the four Cortex-A9 cores run at 444 MHz (the homebrew maximum). The
  game logic and the scene's draw list take about 4 ms per race frame on the
  Switch's 1 GHz Cortex-A57; expect roughly four times that here.
- The D3D9 vertex shaders of indexed draws run on the GPU as Cg programs
  built from the same blobs as the pixel stage; the 2D layer, particles and
  any draw the GPU path refuses go through the CPU vertex path of the shared
  software device.
- GPU: SGX543MP4+ at 222 MHz. Each pipeline state gets its own Cg pixel
  program (compiled once by the system's compiler at its first use).

## Build

VitaSDK (with vdpm: `vitaGL vitaShaRK libmathneon libvorbis libogg zlib`),
CMake, Ninja and Python 3. FFmpeg comes from `vita/tools/build-ffmpeg.sh`
(VitaSDK's package has no Bink support for the title movie):

```
vita/tools/build-ffmpeg.sh build-vita-deps/src build-vita-deps/ffmpeg
cmake -S vita -B build-vita -G Ninja -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake -DOR2_VITA_FFMPEG=$PWD/build-vita-deps/ffmpeg
ninja -C build-vita
```

The script disables FFmpeg assembly. In FFmpeg 7.1.1 the ARM NEON unscaled
YUV-to-RGBA wrapper returns zero instead of the number of output rows; the
movie decoder rejects that incomplete-frame result and the title stays black.
Use the portable build for this port, including when reusing an existing
dependency prefix. The local WSL build uses `~/or2vita-deps/ffmpeg-noasm`.

The output is `build-vita/OutRun2006-Vita.vpk`. `vita/tools/glsl_to_cg.py`
turns the generated D3D9 shader blobs (`switch/shaders`) into Cg;
`vita/tools/make_livearea.py` makes the bubble and LiveArea images from the
project's `icon.png` and `bg.png`. `vita/tests/cg_check.cpp` and
`cg_check.py` compile every generated Cg program with Microsoft's fxc on a PC
(a syntax and type check). Libraries and licences: `vita/third_party/README.md`.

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
