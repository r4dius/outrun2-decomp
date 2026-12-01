#!/bin/bash
# FFmpeg for the Vita build: only what the title movie needs (the Bink demuxer
# and decoders, swscale, swresample), as the Xbox port builds it. VitaSDK's
# own ffmpeg package has no Bink support. LGPL 2.1 or later, no GPL or
# non-free parts; anyone can rebuild the VPK with a modified FFmpeg from
# this script and the port's source.
# usage: build-ffmpeg.sh <work folder> <install prefix>
set -euo pipefail
: "${VITASDK:?set VITASDK}"
work=$1 prefix=$2
version=7.1.1 sha=733984395e0dbbe5c046abda2dc49a5544e7e0e1e2366bba849222ae9e3a03b1
mkdir -p "$work" && cd "$work"
[ -f ffmpeg-$version.tar.xz ] || curl -fsSLO https://ffmpeg.org/releases/ffmpeg-$version.tar.xz
echo "$sha  ffmpeg-$version.tar.xz" | sha256sum -c -
rm -rf ffmpeg-$version && tar xf ffmpeg-$version.tar.xz && cd ffmpeg-$version
# FFmpeg 7.1.1's NEON unscaled YUV->RGBA wrapper reports zero output rows;
# TitleMovie requires a complete frame. Keep the validated C implementation.
./configure --prefix="$prefix" --enable-cross-compile --cross-prefix="$VITASDK/bin/arm-vita-eabi-" \
    --arch=armv7-a --cpu=cortex-a9 --target-os=none --disable-asm --disable-runtime-cpudetect \
    --disable-everything --disable-programs --disable-doc --disable-network --disable-debug \
    --disable-avdevice --disable-avfilter --disable-postproc --enable-static --disable-shared \
    --enable-demuxer=bink --enable-decoder=bink,binkaudio_rdft,binkaudio_dct --enable-protocol=file \
    --enable-swscale --enable-swresample --enable-pthreads --disable-iconv --disable-bzlib --disable-lzma \
    --extra-cflags="-O2 -D_BSD_SOURCE -std=gnu11 -Wno-error=incompatible-pointer-types -Wno-error=int-conversion -Wno-error=implicit-function-declaration"
make -j"$(nproc)" && make install
