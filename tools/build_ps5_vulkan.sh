#!/usr/bin/env bash
# The native PS5 title: the shared Vulkan renderer over the pinned RADV driver.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
python3 "$root/tools/ps5_presentation.py" --check "$root/ps5/sce_sys"
base=${OR2_PS5_TOOL_ROOT:-"$HOME/.local/share/outrun-ps5"}
driver="$base/vulkan/PS5_Vulkan"
sdk="$driver/.deps/native/ps5-payload-sdk"
radv="$driver/.deps/native/radv-release"
media="$base/ps5-payload-sdk/target/user/homebrew"
build_root=${OR2_PS5_BUILD_ROOT:-"$root/work/ps5"}
out=${OR2_PS5_OUTPUT_ROOT:-"$root/work/deliver/ps5"}
archive="$build_root/build-ps5-vulkan-archive"
app="$build_root/build-ps5-vulkan-title"
for file in "$radv/lib/libvulkan_radeon.ps5.a" "$sdk/target/lib/libps5platform.a" "$media/lib/libSDL2.a";do
    [[ -f $file ]] || { echo "Missing $file; run setup_ps5_sdk.sh and setup_ps5_vulkan.sh" >&2;exit 2; }
done
# OR2_ENHANCEMENTS=OFF builds the original game (src/enhancements/config.hpp): no upscaler.
enhancements=${OR2_ENHANCEMENTS:-ON}
if [[ $enhancements == OFF ]];then export OR2_PS5_FSR=OFF OR2_PS5_FSR4=OFF;fi
# FSR sources remain private downloaded dependencies under work, verified by
# the pinned fetcher. They are only needed when this adapter is enabled.
if [[ ${OR2_PS5_FSR:-ON} == ON ]] && { [[ ! -f $root/work/deps/fsr/3.1/source-manifest.json ]] || [[ ! -f $root/work/deps/fsr/3.1/sdk/src/components/frameinterpolation/ffx_frameinterpolation.cpp ]]; };then
    python3 "$root/tools/fetch_fsr_sources.py" --version 3.1 --output "$root/work/deps/fsr/3.1"
fi
if [[ ${OR2_PS5_FSR:-ON} == ON && ${OR2_PS5_FSR4:-OFF} == ON ]];then
    if [[ ! -f $root/work/deps/fsr/4/Kits/FidelityFX/upscalers/fsr4/include/gpu/fsr4/pre_common.hlsli ]];then
        python3 "$root/tools/fetch_fsr_sources.py" --version 4 --output "$root/work/deps/fsr/4"
    fi
    if [[ ! -x $root/work/deps/fsr/dxc/bin/dxc ]];then
        python3 "$root/tools/setup_fsr_dxc.py" --output "$root/work/deps/fsr/dxc"
    fi
fi
# The pinned RADV SDK supplies the platform/CRT; PacBrew supplies SDL/media.
export PS5_PAYLOAD_SDK="$sdk"
"$sdk/bin/prospero-cmake" -S "$root/ps5/title" -B "$archive" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release -DOR2_PS5_VULKAN=ON \
    -DOR2_PS5_NATIVE_ARCHIVE=ON -DOR2_PS5_RADV_ROOT="$radv" -DOR2_PS5_MEDIA_ROOT="$media" \
    -DOR2_PS5_VK_PROFILE_CACHES="${OR2_PS5_VK_PROFILE_CACHES:-}" \
    -DOR2_PS5_MENU_TRACE="${OR2_PS5_MENU_TRACE:-OFF}" \
    -DOR2_GAMEPLAY_DIAGNOSTICS="${OR2_GAMEPLAY_DIAGNOSTICS:-OFF}" \
    -DOR2_PS5_FSR="${OR2_PS5_FSR:-ON}" -DOR2_PS5_FSR4="${OR2_PS5_FSR4:-OFF}" -DOR2_ENHANCEMENTS="$enhancements"
cmake --build "$archive" -j "${OR2_BUILD_JOBS:-4}"
mkdir -p "$app/obj" "$app/stubs" "$app/tooling/native" "$app/native/PPSA99106/sce_sys" "$app/native/PPSA99106/sce_module"
cp "$driver/tooling/native/ps5-pie.ld" "$app/tooling/native/ps5-pie.ld"
cp "$driver/tooling/psbc/ps5-pie-unwind.ld" "$app/tooling/native/ps5-pie-unwind.ld"
# Optional ELF-payload loader hooks have checked fallbacks in native titles.
cat >> "$app/tooling/native/ps5-pie-unwind.ld" <<'LD'
__dlopen = 0; __dlsym = 0; __dladdr = 0; __dlclose = 0; __dlerror = 0; kernel_mprotect = 0;
LD
cc(){ PS5_PAYLOAD_SDK="$sdk" sh "$driver/tooling/prospero-clang18" "$@"; }
diagnostic_cflags=()
if [[ ${OR2_GAMEPLAY_DIAGNOSTICS:-OFF} == ON ]];then diagnostic_cflags+=(-DOR2_GAMEPLAY_DIAGNOSTICS=1);fi
cc -std=c++20 -O2 -DOR2_PS5_VULKAN=1 "${diagnostic_cflags[@]}" -I"$root/src" -ffunction-sections -fdata-sections -c "$root/ps5/source/native_entry.cpp" -o "$app/obj/main.o"
cc -std=c++20 -O2 -fno-exceptions -fno-rtti -c "$driver/tooling/native/app_crt.cpp" -o "$app/obj/app_crt.o"
cc -std=c++20 -O2 -fno-exceptions -fno-rtti -c "$driver/tooling/native/app_cpp_runtime.cpp" -o "$app/obj/app_cpp_runtime.o"
cc -std=c11 -O2 -c "$root/ps5/source/vk_native_media.c" -o "$app/obj/media.o"
for spec in 'libSceAgc agc_canary_link_stub' 'libSceAgcDriver agc_driver_canary_link_stub';do
    read -r library source <<< "$spec"
    cc -std=c11 -O2 -fPIC -c "$driver/vendor/ps5/sdk/stubs/$source.c" -o "$app/obj/$library.o"
    "$sdk/bin/prospero-lld" --shared -soname "$library.prx" -o "$app/stubs/$library.so" "$app/obj/$library.o"
done
source "$driver/tools/radv-link.sh"
radv_link_recipe "$driver" "$sdk" "$radv/lib/libvulkan_radeon.ps5.a"
radv_link_flags+=(--wrap=sceVideoOutSubmitFlip)
radv_link_flags+=(--defsym=_setjmp=or2_ps5_setjmp --defsym=_longjmp=or2_ps5_longjmp
    --defsym=___mb_cur_max=or2_ps5_mb_cur_max --defsym=sendmmsg=or2_ps5_sendmmsg --defsym=recvmmsg=or2_ps5_recvmmsg)
# The converter refuses title exports, including these compatibility aliases.
printf '{ local: _setjmp; _longjmp; ___mb_cur_max; sendmmsg; recvmmsg; };\n' > "$app/media-local.map"
radv_link_flags+=(--version-script "$app/media-local.map")
fsr_libraries=()
if [[ ${OR2_PS5_FSR:-ON} == ON ]];then
    fsr_libraries+=("$archive/fsr/liboutrun_fsr31_vulkan.a" "$archive/fsr/liboutrun_fsr.a")
    if [[ ${OR2_PS5_FSR4:-OFF} == ON ]];then fsr_libraries+=("$archive/fsr/liboutrun_fsr4_vulkan.a");fi
fi
libraries=()
# RADV's whole archive already contains its pinned zlib implementation.
for library in SDL2 avformat avcodec swscale swresample avutil vorbisfile vorbis ogg bz2 lzma iconv x264 ssl crypto samplerate;do
    libraries+=("$media/lib/lib$library.a")
done
"$sdk/bin/prospero-lld" -T "$app/tooling/native/ps5-pie-unwind.ld" -L "$app/tooling/native" --eh-frame-hdr \
    "${radv_link_flags[@]}" --version-script "$driver/tooling/native/app-symbols.map" --exclude-libs=ALL \
    -e _start -o "$app/llvm-pie.elf" "$app/obj/app_crt.o" "$app/obj/app_cpp_runtime.o" "$app/obj/main.o" "$app/obj/media.o" \
    "$app/stubs/libSceAgc.so" "$app/stubs/libSceAgcDriver.so" \
    --start-group "$archive/libOutRun2006-PS5.a" "$archive/liboutrun_ps5_engine.a" "${fsr_libraries[@]}" "${libraries[@]}" --end-group \
    "${radv_link_inputs[@]}" --as-needed "$sdk"/target/lib/*.so
# Build the public ELF/FSELF converter with the pinned native-title metadata.
tool="$app/ps5-native-tool"
native="$driver/tooling/native"
clang++ -std=c++20 -O2 -I "$driver/.deps/native/zlib/root/usr/include" \
    "$native/native_app_builder.cpp" "$native/self_container.cpp" "$native/elf_object.cpp" "$native/sce_module_writer.cpp" \
    "$driver/.deps/native/zlib/root/usr/lib/libz.a" -o "$tool"
"$tool" link --in "$app/llvm-pie.elf" --out "$app/eboot.elf" --stub-dir "$sdk/target/lib" \
    --stub "$app/stubs/libSceAgc.so" --stub "$app/stubs/libSceAgcDriver.so" \
    --module-sdk 0x02000009 --companion-sdk 0x08050001 --file-name eboot.elf
title="$app/native/PPSA99106"
"$tool" self --sign --in "$app/eboot.elf" --out "$title/eboot.bin" --magic 0x1D3D154F
bash "$driver/tools/rebuild-libc.sh"
cp "$driver/runtime/libc.prx" "$title/sce_module/"
python3 - "$driver/sce_sys/param-radv.json" "$title/sce_sys/param.json" <<'PY'
import json,sys
param=json.load(open(sys.argv[1]))
param.update(titleId='PPSA99106',conceptId='99106',contentId='UP9000-PPSA99106_00-OUTRUNPS5HB00001')
# 120 Hz output (FRAME RATE 120): 0x40 asks VideoOut for its high-frame-rate
# mode, 0x40000 keeps the system's VRR as retail 120 Hz titles do.
param['attribute3']=param.get('attribute3',0)|0x40|0x40000
param['localizedParameters']['en-US']['titleName']='OutRun 2006: Coast 2 Coast'
with open(sys.argv[2],'w') as f:json.dump(param,f,indent=2);f.write('\n')
PY
# The launcher music: our own ps5/sce_sys/snd0.at9 (ATRAC9, 48 kHz stereo) when present.
# Never the driver's sample sound: without ours the launcher stays silent.
rm -f "$title/sce_sys/snd0.at9"
if [[ -f $root/ps5/sce_sys/snd0.at9 ]];then cp "$root/ps5/sce_sys/snd0.at9" "$title/sce_sys/";fi
for asset in icon0.png pic0.dds pic1.dds;do
    if [[ -f $root/ps5/sce_sys/$asset ]];then
        cp "$root/ps5/sce_sys/$asset" "$title/sce_sys/"
    else
        echo "Missing PS5 title artwork: $root/ps5/sce_sys/$asset (run tools/make_icons.ps1)" >&2;exit 2
    fi
done
# Optional launch foreground. It stays transparent; it is not a home-screen title logo.
for asset in pic2.png pic2.dds;do
    if [[ -f $root/ps5/sce_sys/$asset ]];then cp "$root/ps5/sce_sys/$asset" "$title/sce_sys/";fi
done
"$tool" self --inspect --file "$title/eboot.bin" > "$app/inspect.txt"
"$tool" self --inspect --file "$title/sce_module/libc.prx" >> "$app/inspect.txt"
mkdir -p "$out/vulkan/licenses"
if [[ ${OR2_PS5_GOAL_TRACE:-OFF} == ON ]];then
    printf 'Bounded Cape Way and VideoOut investigation\n' > "$title/goal-render.flag"
else
    rm -f "$title/goal-render.flag" "$out/vulkan/PPSA99106/goal-render.flag"
fi
cp -a "$title" "$out/vulkan/"
cp "$root/ps5/README.md" "$out/vulkan/"
cp "$driver/LICENSE" "$out/vulkan/licenses/PS5_Vulkan-LICENSE"
cp "$base/vulkan/PS5_Mesa/docs/license.rst" "$out/vulkan/licenses/Mesa-license.rst"
cp "$base/vulkan/PS5_PayloadSDK/LICENSE" "$out/vulkan/licenses/PS5-platform-LICENSE"
cp "$root/ps5/third_party/README.md" "$out/vulkan/THIRD_PARTY.md"
if [[ $enhancements != OFF ]];then
    cp "$root/assets/enhancements/fonts/OFL.txt" "$out/vulkan/licenses/OutRun-font-OFL.txt"
fi
if [[ ${OR2_PS5_FSR:-ON} == ON ]];then
    cp "$root/work/deps/fsr/3.1/LICENSE.txt" "$out/vulkan/licenses/AMD-FidelityFX-LICENSE.txt"
    if [[ ${OR2_PS5_FSR4:-OFF} == ON ]];then cp "$root/work/deps/fsr/4/docs/license.md" "$out/vulkan/licenses/AMD-FSR4-LICENSE.txt";fi
fi
python3 "$root/tools/ps5_presentation.py" --check "$out/vulkan/PPSA99106/sce_sys"
# Licences accompany the binary inside the distributable.
cp -a "$out/vulkan/licenses" "$out/vulkan/PPSA99106/"
rm -f "$out/vulkan/PPSA99106/README.md" "$out/vulkan/PPSA99106/THIRD_PARTY.md"   # the .md files stay at the release root
python3 - "$out/vulkan/PPSA99106" "$out/OutRun2006-PS5-vulkan-native.zip" <<'PY'
import shutil,sys
shutil.make_archive(sys.argv[2][:-4],'zip',root_dir=sys.argv[1]+'/..',base_dir='PPSA99106')
PY
(cd "$out/vulkan" && sha256sum ../OutRun2006-PS5-vulkan-native.zip PPSA99106/eboot.bin PPSA99106/sce_module/libc.prx > SHA256SUMS)
printf 'PS5 Vulkan native title: %s\n' "$out/OutRun2006-PS5-vulkan-native.zip"
