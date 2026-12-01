# Third-party components of the Linux build

The Linux build links the distribution's shared libraries; none is included
in this repository or in the executable.

- [SDL2](https://libsdl.org/) (window, Vulkan surface, audio, keyboard and
  game controllers): `SDL2.txt`.
- The Vulkan loader of the distribution and the GPU's Vulkan driver.
- [libogg](https://xiph.org/ogg/) and [libvorbis](https://xiph.org/vorbis/)
  (streamed music): `Ogg.txt`, `Vorbis.txt`.
- [FFmpeg](https://ffmpeg.org/) libavformat, libavcodec, libswscale,
  libswresample and libavutil (title movie), LGPL 2.1 or later as packaged
  by the distribution: `FFmpeg-LGPL-2.1.txt`.
- zlib (the distribution's `libz`).
