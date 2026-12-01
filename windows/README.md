# OutRun 2006: Coast 2 Coast on Windows

The game as a native Windows 10/11 (x64) program: Vulkan, Direct3D 12 or
Direct3D 11, XAudio2, keyboard and XInput gamepads. Nothing from the original game is in the
executable: it reads your own Steam game folder.

## Install

1. Put `OutRun2006-Windows.exe` in a folder of its own (the game folder).
2. Copy the contents of your OutRun 2006: Coast 2 Coast Steam folder, unchanged,
   into its `pc` folder (`pc/OR2006C2C.EXE`...).
3. Start `OutRun2006-Windows.exe`.

The game folder holds the executable, `pc/`, `arcade/` (optional), `cache/` and
what the game writes (`options.ini`, `savegame/`, the log); the layout is the
same on every port (`src/platform/game_folder.hpp`). An older install, with the
executable directly in the Steam folder, still works.

The first launch reads the original `OR2006C2C.EXE` (the supported Steam
file, 962,560 bytes), extracts it in memory, checks the data the game uses and
saves it as `cache/OR2006C2C.cache` (text screen with the steps). Later
launches start directly. An already decompressed copy is also accepted; other
editions are rejected. No code from the PC file is run.

The game folder also receives `options.ini`, `SaveGame/`, `cache/` (the compiled
shaders and pipelines of each graphics API), the log `outrun2006.log` when
Options > Settings > LOG FILE is on (off by default) and, after a crash,
`crash.txt`. `outrun2006.ini`
(language, glare) is read as the original game does.

The game reads and writes only in the executable's folder (options, saves, caches, logs); no other folder is used.

## Controls

The keyboard uses the original game's key tables, with its default keys
below; Options > Controls > Configuration changes them. A gamepad works
alongside the keyboard.

| Action | Keyboard (default) | Gamepad (XInput) |
| --- | --- | --- |
| Accelerate / brake | Up / Down | right / left trigger |
| Steer | Left / Right | left stick, d-pad |
| Shift up / down | W / E | RB / LB |
| Change the view | F | |
| Pause (race) | Esc | Start |
| Menus: select | Enter | A |
| Menus: back | Esc | B |
| Menus: start | Space | Start |
| Menus: move | arrow keys | left stick, d-pad |
| Menus: previous / next page | F1 / F2 | LB / RB |
| Performance overlay | F3 | Back |
| Full screen | Alt+Enter, F11 | |

Input is read only while the game window has the focus.

Controllers are read through XInput, so a DualSense (or another non-XInput
pad) needs Steam Input or a similar layer to be recognised. Vibration is On by
default and uses HD haptics automatically on supported controllers.

## Display settings

Options > Settings has the same rows as the other ports, plus DISPLAY MODE
(Full Screen, borderless, by default, or Window; Alt+Enter / F11 switch it too):
ASPECT RATIO (Screen by default: the monitor's own shape, Hor+; or 4:3, 16:10,
16:9, 21:9, 32:9, between black bars on a screen of another shape), RESOLUTION (the 3D image, 480p to 2160p),
ANTI-ALIASING (off, MSAA 2x/4x, FXAA) and FRAME RATE (60 up to the
monitor's refresh, SCREEN, or UNLIMITED: no vertical sync and no limit; a rate
the monitor's refresh is not a multiple of is held by a timer without vertical
sync). They are saved in `options.ini` (`display=window` starts in a
window). The window can be resized freely; the picture keeps its aspect with
black bars.

GRAPHICS API lists the APIs the PC can use and switches at once, while the
game runs (saved as `api=vulkan`, `d3d12` or `d3d11` in `options.ini`): Vulkan when a Vulkan
driver is installed, then Direct3D 12, then Direct3D 11. A device that does
not start falls back to Direct3D 11 for that launch; a switch to an API
that does not start keeps the previous one. With Vulkan, UPSCALING
offers AMD FSR 3.1 and the experimental FSR 4 INT8 (with frame generation at
120 fps on a 120 Hz monitor) when the GPU supports them; see
`src/enhancements/FSR.md`.

## Build

Visual Studio 2026 with *Desktop development with C++* and *C++ Clang
tools*, Python 3, CMake and an MSYS2 bash with make. The static libraries
(zlib, Ogg/Vorbis and a minimal LGPL FFmpeg for the title movie) are built at
pinned versions by:

    powershell -File windows/tools/build-dependencies.ps1 -Out <deps>

Then, with the options it prints:

    cmake -S . -B work/build-windows -G "Visual Studio 18 2026" -A x64 -T ClangCL -DOR2_WINDOWS=ON
          -DZLIB_INCLUDE_DIR=<deps>/zlib/include -DZLIB_LIBRARY=<deps>/zlib/lib/zlibstatic.lib
          -DOR2_WINDOWS_VORBIS_ROOT=<deps>/vorbis -DOR2_WINDOWS_FFMPEG_ROOT=<deps>/ffmpeg
    cmake --build work/build-windows --config Release --target OutRun2006-Windows test_windows_platform

The Vulkan renderer is built when the Vulkan SDK is installed (headers,
glslang, SPIRV-Tools; the game loads `vulkan-1.dll` at run time), FSR with
`-DOR2_FSR_VULKAN=ON -DOR2_FSR_SDK_ROOT=<sdk> [-DOR2_FSR4_VULKAN=ON]`
(`src/enhancements/FSR.md`). Direct3D 12 needs only the Windows SDK
(`-DOR2_WINDOWS_D3D12=OFF` leaves it out).

The program is `work/build-windows/windows/Release/OutRun2006-Windows.exe` (with
its `.pdb`, to name the function of a crash address written in
`crash.txt`). `test_windows_platform` checks that every generated HLSL
program compiles and that the Direct3D 11 feature level is available.

## Layout

| Path | Content |
| --- | --- |
| `source/main.cpp` | entry flow: game folder, first-launch EXE preparation, options, result log |
| `source/winmain.cpp`, `window_win32.cpp` | Win32 entry, window, Alt+Enter / F11 full screen, crash report |
| `source/renderer.cpp` | the API chosen at launch: dispatch to one renderer per API |
| `source/renderer_backend*.inc`, `renderer_d3d11.cpp`, `renderer_d3d12.cpp`, `renderer_vulkan.cpp` | frontend, loading screens, title movie and scene composition, compiled once per API |
| `source/setup_display.*` | the first-launch text screen on the launch API |
| `source/audio.cpp` | XAudio2 output, 48 kHz stereo |
| `source/platform_api.cpp` | keyboard, XInput, game folder |
| `tools/build-dependencies.ps1` | pinned static libraries |
| `tools/make_icon.ps1` | `OutRun.ico` from the repository's `icon.png` |
| `tests/` | platform checks without game data |
| `third_party/` | licences of the linked libraries |

The graphics back ends are shared: Direct3D 11 with the Xbox port in
`src/render/d3d11/`, Direct3D 12 in `src/render/d3d12/` (for the Xbox port
later) and Vulkan with the PS5 and Linux ports in `src/render/vulkan/` (the
Win32 surface comes from `window_win32.cpp`). Each has the D3D9 device with
the GPU vertex path, point-sprite particles and the glare copies, a swap chain
following the window and the 2D composition. The Direct3D shaders are the
recovered GLSL in `switch/shaders`, translated to HLSL at build time by
`tools/generate_hlsl_shaders.py` (Vulkan: SPIR-V by
`tools/compile_vulkan_shaders.py`).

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
