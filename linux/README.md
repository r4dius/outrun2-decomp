# OutRun 2006: Coast 2 Coast on Linux

The game as a native x86-64 Linux program: Vulkan in an SDL2 window, SDL2
audio, keyboard and game controllers. Nothing from the original game is in
the executable: it reads your own Steam game folder.

## Install

1. Install the Windows Steam version of OutRun 2006: Coast 2 Coast (through
   Steam's Proton, or copy the folder from a Windows PC).
2. Put `OutRun2006-Linux` in a folder of its own (the game folder) and copy
   the contents of the Steam folder, unchanged, into its `pc` folder.
3. Start `./OutRun2006-Linux` there. (An older install, with the executable
   directly in the Steam folder, still works.)

It needs a Vulkan 1.1 driver (Mesa RADV / ANV / NVK, or NVIDIA's driver) and
the distribution's SDL2, FFmpeg, libvorbis and zlib (on Ubuntu/Debian:
`libsdl2-2.0-0 libvulkan1 libavformat61 libavcodec61 libswscale8
libswresample5 libvorbisfile3`; the names follow the release).

The first launch reads the original `OR2006C2C.EXE` (the supported Steam
file, 962,560 bytes), extracts it in memory, checks the data the game uses and
saves it next to it as `OR2006C2C.cache` (text screen with the steps). Later
launches start directly. An already decompressed copy is also accepted; other
editions are rejected. No code from the PC file is run. File names are
matched without case, so the folder can stay on a case-sensitive file system.

The game folder also receives `options.ini`, `SaveGame/`,
`OutRun2006-Linux.log` and, after a crash, `crash.txt`; the log goes to the
terminal. `outrun2006.ini` (language, glare) is read as the original game does. Without a
`LANGUAGE` in it, the game starts in the system's language (`LANG`, `LANGUAGE`), English when it has no such
language; Options > Settings > LANGUAGE changes it.

The game reads and writes only in the executable's folder (options, saves, caches, logs); no other folder is used.

## Controls

The keyboard uses the original game's key tables, with its default keys
below; Options > Controls > Configuration changes them. A gamepad works
alongside the keyboard.

| Action | Keyboard (default) | Gamepad (SDL2 game controller) |
| --- | --- | --- |
| Accelerate / brake | Up / Down | right / left trigger |
| Steer | Left / Right | left stick, d-pad |
| Shift up / down | W / E | RB / LB |
| Change the view | F | |
| Pause (race) | Esc | Start |
| Menus: select | Enter | A (Cross) |
| Menus: back | Esc | B (Circle) |
| Menus: start | Space | Start |
| Menus: move | arrow keys | left stick, d-pad |
| Menus: previous / next page | F1 / F2 | LB / RB |
| Performance overlay | F3 | Back (Share) |
| Full screen | Alt+Enter, F11 | |

Input is read only while the game window has the focus.

## Display settings

Options > Settings has the same rows as the other ports, plus DISPLAY MODE
(Full Screen, desktop full screen, by default, or Window; Alt+Enter / F11 switch it too):
ASPECT RATIO (Screen by default: the monitor's own shape, Hor+; or 4:3, 16:10,
16:9, 21:9, 32:9, between black bars on a screen of another shape), RESOLUTION (the 3D image, 480p to 2160p),
ANTI-ALIASING (off, MSAA 2x/4x, FXAA) and FRAME RATE (60 up to the
monitor's refresh, SCREEN, or UNLIMITED: no vertical sync and no limit). They are saved in `options.ini` (`display=window` starts in a window). The window can be resized freely; the swapchain follows
it and the picture keeps its aspect with black bars. Presentation is FIFO
(vertical sync) when the monitor's refresh is a multiple of the rate, else
immediate or mailbox with a frame limiter. When built with FSR, UPSCALING
offers AMD FSR 3.1 and the experimental FSR 4 INT8 on GPUs that support them.

## Build

A C++20 compiler, CMake, Ninja, Python 3, and the development packages of
SDL2, Vulkan, glslang, SPIRV-Tools, FFmpeg, libvorbis and zlib (Ubuntu/Debian:
`libsdl2-dev libvulkan-dev glslang-tools spirv-tools libavformat-dev
libavcodec-dev libswscale-dev libswresample-dev libvorbis-dev zlib1g-dev`):

    cmake -S . -B work/build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DOR2_LINUX=ON
    cmake --build work/build-linux --target OutRun2006-Linux test_linux_vulkan

The program is `work/build-linux/linux/OutRun2006-Linux`. The SPIR-V is compiled
and validated at build time from the recovered GLSL in `switch/shaders` by
`tools/compile_vulkan_shaders.py`. `test_linux_vulkan` opens the
Vulkan device off screen and checks a clear and readback (skipped without a
Vulkan driver).

## Layout

| Path | Content |
| --- | --- |
| `source/main.cpp`, `entry.cpp` | entry flow: game folder, first-launch EXE preparation, options, result log |
| `source/platform_api.cpp` | SDL2 window, Alt+Enter / F11, keyboard, game controllers, game folder |
| `source/renderer.*`, `renderer_present.inc` | frontend, loading screens, title movie and scene composition (from the PS5 port) |
| `source/audio.cpp` | SDL2 audio output, 48 kHz stereo |
| `tests/` | platform check without game data |
| `third_party/` | licences of the linked libraries |

The Vulkan back end is shared with the PS5 port in `src/render/vulkan/`
(device, window swapchain recreated on resize, pipelines and pipeline cache,
D3D9 device with the glare copies, 2D composition); the port selects its SDL2
window (SDL2 surface) through `Context::set_window` (`OR2_VK_WINDOW`). Pipelines are cached in
`cache/vulkan-pipelines.cache` in the game folder. The graphics driver's own shader cache goes there too, in `cache/mesa`
(Mesa: RADV, ANV, NVK) or `cache/nvidia` (NVIDIA), instead of `~/.cache`; a
`MESA_SHADER_CACHE_DIR` or `__GL_SHADER_DISK_CACHE_PATH` you set yourself is kept.

AMD FSR uses the shared Vulkan adapter: configure with `-DOR2_FSR_VULKAN=ON
-DOR2_FSR_SDK_ROOT=<sdk> [-DOR2_FSR4_VULKAN=ON]` after fetching the pinned
AMD sources (`tools/fetch_fsr_sources.py`, see `src/enhancements/FSR.md`).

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
