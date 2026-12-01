#!/usr/bin/env bash
# PS4 title: eboot.bin (OpenOrbis fSELF) and a fake package for GoldHEN-style
# homebrew installers. Run inside Ubuntu WSL after tools/setup_ps4_sdk.sh.
# OR2_PS4_VULKAN=OFF builds the CPU renderer instead of RADV.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
base=${OR2_PS4_TOOL_ROOT:-"$HOME/.local/share/outrun-ps4"}
bundle=${OR2_PS4_SDK:-"$base/orbis-sdk-v1"}
toolchain="$bundle/sdk"
ports=${OR2_PS4_PORTS:-"$base/ports"}
test -f "$toolchain/link.x" || { printf 'Install the toolchain with tools/setup_ps4_sdk.sh\n' >&2;exit 1; }
build="${OR2_PS4_BUILD_ROOT:-$root/work/ps4}/build"
out=${OR2_PS4_OUTPUT_ROOT:-"$root/work/deliver/ps4"}
title_id=ORCC20060
content_id=IV0000-${title_id}_00-OUTRUN2006C2C000
version=1.00
cmake -S "$root/ps4/title" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE="$bundle/toolchain/orbis-sdk.cmake" -DOR2_PS4_PORTS="$ports" -DOR2_PS4_VULKAN="${OR2_PS4_VULKAN:-ON}" -DOR2_PS4_VK_PROFILE_CACHES="${OR2_PS4_VK_PROFILE_CACHES:-}"
cmake --build "$build" -j "${OR2_BUILD_JOBS:-16}"

# Package tree (pkg.gp4): eboot.bin and sce_sys (param.sfo, icon). No system
# modules (the console's own are used) and no game data: the title reads the
# player's files.
bin="$toolchain/bin/linux"
export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1 OO_PS4_TOOLCHAIN="$toolchain"
pkg="$build/pkg"
rm -rf "$pkg";mkdir -p "$pkg/sce_sys"
"$bin/create-fself" -in="$build/OutRun2006-PS4.elf" -out="$build/OutRun2006-PS4.oelf" --eboot "$pkg/eboot.bin" --paid 0x3800000000000011
cp "$root/ps5/sce_sys/icon0.png" "$pkg/sce_sys/icon0.png"
# The backgrounds (tools/make_icons.ps1 from bg.png), when present.
for asset in pic0.png pic1.png;do
    if [[ -f $root/ps4/sce_sys/$asset ]];then cp "$root/ps4/sce_sys/$asset" "$pkg/sce_sys/";fi
done
sfo="$pkg/sce_sys/param.sfo"
"$bin/PkgTool.Core" sfo_new "$sfo"
entry(){ "$bin/PkgTool.Core" sfo_setentry "$sfo" "$1" --type "$2" --maxsize "$3" --value "$4"; }
entry APP_TYPE Integer 4 1
entry APP_VER Utf8 8 "$version"
entry ATTRIBUTE Integer 4 0
entry CATEGORY Utf8 4 gd
entry CONTENT_ID Utf8 48 "$content_id"
entry DOWNLOAD_DATA_SIZE Integer 4 0
entry SYSTEM_VER Integer 4 0
entry TITLE Utf8 128 "OutRun 2006: Coast 2 Coast${OR2_PS4_TITLE_SUFFIX:-}"
entry TITLE_ID Utf8 12 "$title_id"
entry VERSION Utf8 8 "$version"
(cd "$pkg" && files=$(find eboot.bin sce_sys -type f | sort | tr '\n' ' ') \
    && "$bin/create-gp4" -out pkg.gp4 --content-id="$content_id" --files "$files")
mkdir -p "$out"
cp "$pkg/eboot.bin" "$out/eboot.bin"
cp "$root/ps4/README.md" "$out/README.md"
# The package itself is built on Windows (tools/build_ps4_pkg.ps1): the
# toolchain's Linux PkgTool needs an OpenSSL 1.x that current Ubuntu lacks.
printf 'PS4 package tree: %s\n' "$pkg"
