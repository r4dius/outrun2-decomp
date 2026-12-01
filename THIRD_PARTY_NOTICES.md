# Third-party notices

This repository contains no part of OutRun 2006: Coast 2 Coast: no executable
code, game data or original source files. The ported functions are
reconstructions written for this project from the behaviour of the PC
version; the player supplies their own copy of the game, and the port reads
the executable's tables from it at run time. Test fixtures hold synthetic
inputs and the values the original functions computed on them, not game
code or assets.

## OutRun menu font (SIL Open Font License 1.1)

The supplied OutRun menu font is a modified Roboto font, Copyright 2011 The
Roboto Project Authors (https://github.com/googlefonts/roboto-classic).
Its source, baked font atlas and full license are in
`assets/enhancements/fonts/`; the font software remains under the SIL Open
Font License 1.1. The accompanying symbol drawings are project artwork.

## OutRun2006Tweaks (MIT)

This project includes code adapted from [OutRun2006Tweaks](https://github.com/emoose/OutRun2006Tweaks) v0.6.1, commit 08e5efb (the last MIT release; later versions are GPL-3.0 and none of their code is used), Copyright (c) 2023 emoose, under the MIT License below.

Adapted from it, in `src/enhancements/`:

- `vibration_calc.cpp/.hpp`: the controller vibration values (its Vibration hook);
- `draw_distance.cpp/.hpp`: the per-stage list of LOD and far track nodes
  (its `OutRun2006Tweaks.lods.ini`);
- `fireworks.hpp`: the Metropolis fireworks object and its node list
  (its FixParticleRendering).

Other options in `src/enhancements/` (frame rate, widescreen HUD, the
`tweaks` list) follow its features but are written for this port.

Copyright (c) 2023 emoose

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

## godot-dualsense-native (MIT)

`src/enhancements/dualsense_haptics.cpp/.hpp` adapts the DualSense Bluetooth haptics report
(0x32) and its CRC from [godot-dualsense-native](https://github.com/Lelisvaldo/godot-dualsense-native),
commit e7ac41f (`native/src/ds_protocol.*`), Copyright (c) 2026 Lelisvaldo, under the MIT License
below. Its protocol notes credit the public research of
[SAxense](https://github.com/egormanga/SAxense) (Sdore) and
[dualsense-bt-haptics](https://github.com/awalol/dualsense-bt-haptics) (awalol) for the report
format, and the USB haptics on the pad's audio channels 3 and 4; none of their code is used here.

Copyright (c) 2026 Lelisvaldo

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

## Libraries used by the builds

Not included in this repository; fetched and built by the build scripts at
pinned versions, each under its own licence.

- macOS (`mac/tools/build-dependencies.sh`, versions and SHA-256 in
  `mac/tools/dependencies.lock`, licence texts in `mac/third_party/`):
  SDL2 2.32.10 (zlib), FFmpeg 8.0 (LGPL 2.1 or later, without GPL or
  non-free parts), Ogg 1.3.5 and Vorbis 1.3.7 (BSD), pkgconf 2.3.0.
- Nintendo Switch: devkitPro toolchain, libnx, deko3d and portlibs (zlib,
  libvorbis, libogg, FFmpeg), each under its own licence.
- Xbox (`xbox/tools/build-dependencies.ps1`, pinned versions with SHA-256),
  linked statically into the package: zlib 1.3.1 (zlib), Ogg 1.3.5 and
  Vorbis 1.3.7 (BSD), and FFmpeg 7.1.1 (LGPL 2.1 or later) built with only
  the Bink demuxer and decoders, swscale and swresample, without GPL or
  non-free parts. The port's source and that script let anyone rebuild the
  package with a modified FFmpeg, as the LGPL requires; FFmpeg's source is
  at https://ffmpeg.org/releases/ffmpeg-7.1.1.tar.xz.
- PS5 homebrew: see `ps5/third_party/README.md`.
- PS Vita: vitaGL and vitaShaRK (LGPL 3.0), math-neon (MIT), FFmpeg 7.1.1
  built by `vita/tools/build-ffmpeg.sh` with only Bink (LGPL 2.1 or later),
  libvorbis/libogg (BSD), zlib; see `vita/third_party/README.md`.
- PS5, Windows and Linux: AMD FidelityFX Super Resolution, compiled into the
  binary: FSR 3.1 (FidelityFX SDK 1.1.4) and FSR 4 INT8, both MIT, notices
  below.
- Windows and Linux releases only, shipped next to the executable and never in
  this repository: NVIDIA DLSS Super Resolution and Frame Generation, version
  310.9.1 (`nvngx_dlss.dll` / `nvngx_dlssg.dll` on Windows,
  `libnvidia-ngx-dlss.so.310.9.1` / `libnvidia-ngx-dlssg.so.310.9.1` on
  Linux), object code under the NVIDIA RTX SDKs licence, whose text ships in
  the release. Windows also ships `amd_fidelityfx_loader_dx12.dll` /
  `amd_fidelityfx_upscaler_dx12.dll` (AMD FidelityFX, signed binaries,
  redistributed in binary form under AMD's licence, whose text ships in the
  release). NVIDIA DLSS: Copyright © NVIDIA Corporation. DLSS and NVIDIA RTX
  are trademarks of NVIDIA Corporation.
- General: zlib (zlib licence).

## libjpeg-turbo (Switch screenshots)

The Switch screenshot encoder links libjpeg-turbo 2.1.2 through its libjpeg
API, including its ARM NEON acceleration. The upstream source and license
terms are available at <https://github.com/libjpeg-turbo/libjpeg-turbo/tree/2.1.2>.
This software is based in part on the work of the Independent JPEG Group.

## AMD FidelityFX Super Resolution 3.1 (MIT)

This file is part of the FidelityFX SDK.

Copyright (C) 2024 Advanced Micro Devices, Inc.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files(the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and /or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions :

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.

## AMD FidelityFX Super Resolution 4 INT8 (MIT)

Copyright © 2025 Advanced Micro Devices, Inc.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files(the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and /or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions :

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.

## NVIDIA FXAA 3.11 (BSD-3-Clause)

The optional Switch SMAA 1x implementation and its area/search lookup tables
are by Jorge Jimenez, Jose I. Echevarria, Belen Masia, Fernando Navarro and
Diego Gutierrez, under the permissive license retained in
`switch/shaders/third_party/SMAA-LICENSE.txt`. The optional CMAA2 implementation
is Copyright (c) 2018 Intel Corporation, licensed under Apache License 2.0;
the complete license is retained in `switch/shaders/third_party/CMAA2-LICENSE.txt`.
Integration modifications are described in that directory's README. All three
antialiasing notices are also packaged as `romfs:/licenses/antialiasing.txt`.

The optional Switch FXAA Quality and Console trials use NVIDIA FXAA 3.11 by Timothy Lottes,
retained from the Intel CMAA2 sample at commit
`071c6b0857559f4e36f614362e6d2aab1b61938a`. Source provenance and the explicit
integration adaptations are documented in `switch/shaders/third_party/README.md`.

Copyright (c) 2014, NVIDIA CORPORATION. All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:
 * Redistributions of source code must retain the above copyright
   notice, this list of conditions and the following disclaimer.
 * Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in the
   documentation and/or other materials provided with the distribution.
 * Neither the name of NVIDIA CORPORATION nor the names of its
   contributors may be used to endorse or promote products derived
   from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS ``AS IS'' AND ANY
EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR
CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
