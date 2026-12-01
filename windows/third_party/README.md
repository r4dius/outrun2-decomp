# Third-party components of the Windows build

Built at pinned versions (SHA-256 checked) by `tools/build-dependencies.ps1`
and linked statically into `OutRun2006-Windows.exe`; none is included in this
repository.

- [zlib 1.3.1](https://zlib.net/): `zlib.txt`.
- [libogg 1.3.5](https://xiph.org/ogg/) and [libvorbis 1.3.7](https://xiph.org/vorbis/)
  (streamed music): `Ogg.txt`, `Vorbis.txt`.
- [FFmpeg 7.1.1](https://ffmpeg.org/), a minimal LGPL 2.1 build (Bink
  demuxer and decoders, swscale, swresample; no GPL or non-free parts) for
  the title movie: `FFmpeg-LGPL-2.1.txt`.

Direct3D 11, DXGI, XAudio2 and XInput are parts of Windows.
