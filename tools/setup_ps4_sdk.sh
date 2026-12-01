#!/usr/bin/env bash
# The pinned orbis-sdk bundle (orbis-ports: the OpenOrbis v0.5.4 toolchain, the
# orbis-compat corrections and the PS4 RADV driver), plus the static libraries the
# engine needs (zlib, Ogg/Vorbis, a Bink-only FFmpeg) cross-built with its
# toolchain. Run inside Ubuntu WSL.
set -euo pipefail
base=${OR2_PS4_TOOL_ROOT:-"$HOME/.local/share/outrun-ps4"}
jobs=${OR2_BUILD_JOBS:-8}
mkdir -p "$base/downloads" "$base/src"
if [[ ${1:-} == --dependencies ]]; then
    deps=(build-essential clang lld llvm cmake ninja-build curl pkg-config python3 glslang-tools spirv-tools)
    if [[ $EUID == 0 ]];then apt-get update;apt-get install -y "${deps[@]}";
    else sudo apt-get update;sudo apt-get install -y "${deps[@]}";fi
fi
fetch(){
    local name=$1 sha=$2 url=$3
    if [[ ! -f "$base/downloads/$name" ]];then curl -fL --retry 3 "$url" -o "$base/downloads/$name";fi
    printf '%s  %s\n' "$sha" "$base/downloads/$name" | sha256sum -c -
}
fetch orbis-sdk-v1.tar.gz f4f079a4df334b46a76996f895283904283d6a006f97102aafaa53d4ecfc9622 \
    https://github.com/orbis-ports/orbis-porting-kit/releases/download/orbis-sdk-v1/orbis-sdk-v1.tar.gz
# The same OpenOrbis release, for its Windows PkgTool.Core (tools/build_ps4_pkg.ps1):
# the bundle carries the Linux one, which needs an OpenSSL 1.x current Ubuntu lacks.
fetch openorbis-v0.5.4-llvm-18.tar.gz 3c7cd5bb593ca74fa1c13fd59f3938dc0fc07985167f7275063019e63abe4526 \
    https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/download/v0.5.4/toolchain-llvm-18.tar.gz
fetch zlib-1.3.1.tar.gz 9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23 \
    https://github.com/madler/zlib/releases/download/v1.3.1/zlib-1.3.1.tar.gz
fetch libogg-1.3.5.tar.gz 0eb4b4b9420a0f51db142ba3f9c64b333f826532dc0f48c6410ae51f4799b664 \
    https://downloads.xiph.org/releases/ogg/libogg-1.3.5.tar.gz
fetch libvorbis-1.3.7.tar.gz 0e982409a9c3fc82ee06e08205b1355e5c6aa4c36bca58146ef399621b0ce5ab \
    https://downloads.xiph.org/releases/vorbis/libvorbis-1.3.7.tar.gz
fetch ffmpeg-7.1.1.tar.xz 733984395e0dbbe5c046abda2dc49a5544e7e0e1e2366bba849222ae9e3a03b1 \
    https://ffmpeg.org/releases/ffmpeg-7.1.1.tar.xz

bundle="$base/orbis-sdk-v1"
if [[ ! -f "$bundle/BUNDLE.txt" ]];then tar -xzf "$base/downloads/orbis-sdk-v1.tar.gz" -C "$base";fi
grep -q '^gate=pass' "$bundle/BUNDLE.txt"
toolchain="$bundle/sdk"
if [[ ! -f "$base/OpenOrbis/PS4Toolchain/bin/windows/PkgTool.Core.exe" ]];then
    tar -xzf "$base/downloads/openorbis-v0.5.4-llvm-18.tar.gz" -C "$base" OpenOrbis/PS4Toolchain/bin/windows
fi
prefix="$base/ports"
mkdir -p "$prefix/include" "$prefix/lib"

# The OpenOrbis target: FreeBSD 12 ELF, position independent, linked by the
# toolchain's script against its libc and libkernel stubs.
cflags="--target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -O2 -isysroot $toolchain -isystem $toolchain/include -I$prefix/include"
ldflags="-fuse-ld=lld -nostdlib -Wl,-m,elf_x86_64 -Wl,-pie -Wl,--script,$toolchain/link.x -Wl,--eh-frame-hdr -L$toolchain/lib -L$prefix/lib $toolchain/lib/crt1.o"
libs="$toolchain/lib/libc.a $toolchain/lib/libkernel.so"
export CC=clang AR=llvm-ar RANLIB=llvm-ranlib NM=llvm-nm STRIP=llvm-strip

unpack(){ rm -rf "$base/src/$2";mkdir -p "$base/src";tar -xf "$base/downloads/$1" -C "$base/src"; }

if [[ ! -f "$prefix/lib/libz.a" ]];then
    unpack zlib-1.3.1.tar.gz zlib-1.3.1
    (cd "$base/src/zlib-1.3.1" && CFLAGS="$cflags" ./configure --static --prefix="$prefix" && make -j"$jobs" libz.a && make install)
fi
autotools(){
    local dir=$1;shift
    (cd "$base/src/$dir" && CFLAGS="$cflags" LDFLAGS="$ldflags" LIBS="$libs" ./configure --host=x86_64-pc-freebsd12 \
        --prefix="$prefix" --disable-shared --enable-static "$@" && make -j"$jobs" && make install)
}
if [[ ! -f "$prefix/lib/libogg.a" ]];then unpack libogg-1.3.5.tar.gz libogg-1.3.5;autotools libogg-1.3.5;fi
if [[ ! -f "$prefix/lib/libvorbisfile.a" ]];then
    unpack libvorbis-1.3.7.tar.gz libvorbis-1.3.7
    autotools libvorbis-1.3.7 --disable-docs --disable-examples --disable-oggtest --with-ogg="$prefix"
fi
# FFmpeg: the retail title movie only (Bink video + Bink audio, RGBA scaling,
# 48 kHz stereo resampling). No programs, no network, no hardware back ends.
if [[ ! -f "$prefix/lib/libavformat.a" ]];then
    unpack ffmpeg-7.1.1.tar.xz ffmpeg-7.1.1
    (cd "$base/src/ffmpeg-7.1.1" && ./configure --prefix="$prefix" --enable-cross-compile --target-os=freebsd --arch=x86_64 \
        --cc=clang --ar=llvm-ar --ranlib=llvm-ranlib --nm=llvm-nm --strip=llvm-strip \
        --extra-cflags="$cflags" --extra-ldflags="$ldflags" --extra-libs="$libs" \
        --enable-static --disable-shared --enable-pic --disable-programs --disable-doc --disable-network \
        --disable-autodetect --disable-x86asm --disable-everything --disable-avdevice --disable-avfilter --disable-pthreads \
        --enable-protocol=file --enable-demuxer=bink --enable-decoder=bink --enable-decoder=binkaudio_rdft \
        --enable-decoder=binkaudio_dct --enable-swscale --enable-swresample \
        && sed -i -E 's/#define HAVE_(SYSCTL|GETAUXVAL|SCHED_GETAFFINITY) 1/#define HAVE_\1 0/' config.h \
        && make -j"$jobs" && make install)
fi
test -f "$toolchain/lib/libSDL2.a"
for lib in z ogg vorbis vorbisfile avformat avcodec swscale swresample avutil;do test -f "$prefix/lib/lib$lib.a";done
test -f "$bundle/mesa/build-orbis/src/amd/vulkan/libvulkan_radeon.a"
printf 'ORBIS_SDK=%s\nOR2_PS4_PORTS=%s\n' "$bundle" "$prefix"
