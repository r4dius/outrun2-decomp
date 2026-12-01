# Libraries in the PS Vita build

The port's own code is MIT (`LICENSE` at the repository root). The VPK links
these libraries statically, each under its own licence:

| Library | Version | Licence | Source |
| --- | --- | --- | --- |
| vitaGL | vdpm 0.0.0.r1488 (git 2bdbe89) | LGPL 3.0 | https://github.com/Rinnegatamante/vitaGL |
| vitaShaRK | vdpm 1.7 | LGPL 3.0 | https://github.com/Rinnegatamante/vitaShaRK |
| math-neon | vdpm r11 (git 0faab81) | MIT (expat) | https://github.com/Rinnegatamante/math-neon |
| FFmpeg | 7.1.1 | LGPL 2.1 or later | https://ffmpeg.org/releases/ffmpeg-7.1.1.tar.xz |
| libvorbis, libogg | vdpm 1.3.7, 1.3.6 | BSD | https://xiph.org |
| zlib | vdpm 1.3.2 | zlib | https://zlib.net |
| VitaSDK newlib, libstdc++ and system stubs | VitaSDK 2026.08 | their own licences (GCC runtime exception) | https://vitasdk.org |

FFmpeg is built by `vita/tools/build-ffmpeg.sh` with only the Bink demuxer and
decoders, swscale and swresample, without GPL or non-free parts.

The LGPL libraries are linked statically. To use a modified vitaGL, vitaShaRK
or FFmpeg, rebuild the VPK from this repository (`vita/README.md`, Build) with
your version installed in VitaSDK, or pass your FFmpeg with
`-DOR2_VITA_FFMPEG=<prefix>`: the port's complete source and build files are
published, as the LGPL requires.

The shader compiler `libshacccg.suprx` is not part of the VPK: it is the
system's own module, which each player extracts from their console.
