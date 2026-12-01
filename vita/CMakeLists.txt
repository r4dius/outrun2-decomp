# PS Vita port (vita/): the game as a homebrew VPK built with VitaSDK.
# vitaGL or sceGxm (chosen at start) under the D3D9 device, SceAudioOut, SceCtrl. See vita/README.md.
# Standalone project (like switch/Makefile), configured with the VitaSDK toolchain:
#   cmake -S vita -B work/vita/build -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake
cmake_minimum_required(VERSION 3.16)
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    if(DEFINED ENV{VITASDK})
        set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "VitaSDK toolchain")
    else()
        message(FATAL_ERROR "Set VITASDK (export VITASDK=<path to>/vitasdk)")
    endif()
endif()
project(OutRun2006Vita LANGUAGES C CXX)
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)

set(VITA_APP_NAME "OutRun 2006: Coast 2 Coast")
set(VITA_TITLEID "ORUN20060")
set(VITA_VERSION "01.00")
set(OR2_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")

# The shared sources, as the Switch build lists them (switch/Makefile SOURCES):
# every file of the portable source folders, without the Vulkan upscalers.
set(OR2_SHARED_DIRS driving platform runtime system enhancements ports)
set(OR2_SHARED_SOURCES "${OR2_ROOT}/src/asset_views.cpp" "${OR2_ROOT}/src/pc_pmt.cpp")
foreach(dir ${OR2_SHARED_DIRS})
    file(GLOB found CONFIGURE_DEPENDS "${OR2_ROOT}/src/${dir}/*.cpp")
    list(APPEND OR2_SHARED_SOURCES ${found})
endforeach()
include("${OR2_ROOT}/src/render/common_sources.cmake")
list(APPEND OR2_SHARED_SOURCES ${OR2_COMMON_RENDER_SOURCES})
list(FILTER OR2_SHARED_SOURCES EXCLUDE REGEX "_vulkan\\.cpp$")
# Optional Xbox bonus courses: include both shared modules on this platform.
set(OR2_XBOX_BONUS_SOURCES "${OR2_ROOT}/src/platform/xbox_course_slot.cpp" "${OR2_ROOT}/src/enhancements/xbox_stages.cpp")
list(REMOVE_ITEM OR2_SHARED_SOURCES ${OR2_XBOX_BONUS_SOURCES})
list(APPEND OR2_SHARED_SOURCES ${OR2_XBOX_BONUS_SOURCES})
option(OR2_ENHANCEMENTS "Build the port enhancements (OFF: the original game)" ON)
if(NOT OR2_ENHANCEMENTS)   # src/enhancements left out but the display layer (src/enhancements/config.hpp)
    list(FILTER OR2_SHARED_SOURCES EXCLUDE REGEX "/src/enhancements/[^/]+[.]cpp$")
    list(APPEND OR2_SHARED_SOURCES "${OR2_ROOT}/src/enhancements/video.cpp" "${OR2_ROOT}/src/enhancements/gpu_backend.cpp")
endif()
option(OR2_NO_BULK "Build without the bulk translation (bulk_tr.cpp)" OFF)
if(OR2_NO_BULK)
    list(FILTER OR2_SHARED_SOURCES EXCLUDE REGEX "/bulk_tr\\.cpp$")
endif()
# The shipped VPK has no x86tr translations (*_tr.cpp), as the Switch NRO (NOTR=1): every function
# runs its native version; OR2_NO_TRANSLATIONS=OFF keeps them for comparison runs.
option(OR2_NO_TRANSLATIONS "Leave the x86tr translations out" ON)
if(OR2_NO_TRANSLATIONS)
    list(FILTER OR2_SHARED_SOURCES EXCLUDE REGEX "_tr\\.cpp$")
endif()

set(OR2_VITA_ARCH -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -mthumb)
set(OR2_VITA_DEFINES __vita__=1 OR2_VITA=1 OR2_HAVE_VORBIS=1 OUTRUN_WITH_FFMPEG=1)
# The renderer's x87 arithmetic without the exactness tests (driving/pc_x87.hpp X87Render): on the
# Cortex-A9 each test moves a VFP value to a core register, a pipeline stall per operation. The
# game logic keeps the exact model.
option(OR2_VITA_X87_CHEAP_RENDER "renderer x87 arithmetic as plain rounded operations" ON)
if(OR2_VITA_X87_CHEAP_RENDER)
    list(APPEND OR2_VITA_DEFINES OR2_X87_CHEAP_RENDER=1)
endif()
# The whole game's x87 arithmetic too (OR2_X87_CHEAP: the simulation as well; the Vita may differ
# from the PC, r4dius 2026-10-17). OFF: the simulation keeps the exact model.
option(OR2_VITA_X87_CHEAP "all x87 arithmetic as plain rounded operations (simulation included)" ON)
if(OR2_VITA_X87_CHEAP)
    list(APPEND OR2_VITA_DEFINES OR2_X87_CHEAP=1 OR2_F24_OFF=1)
endif()
if(OR2_ENHANCEMENTS)
    list(APPEND OR2_VITA_DEFINES OR2_ENHANCEMENTS=1)
else()
    list(APPEND OR2_VITA_DEFINES OR2_ENHANCEMENTS=0)
endif()
if(OR2_NO_BULK)
    list(APPEND OR2_VITA_DEFINES OR2_NO_BULK=1)
endif()
if(OR2_NO_TRANSLATIONS)
    list(APPEND OR2_VITA_DEFINES OR2_NO_TRANSLATIONS=1)
endif()

# FFmpeg with the Bink demuxer and decoders (vita/tools/build-ffmpeg.sh; VitaSDK's
# own ffmpeg package cannot read the title movie).
set(OR2_VITA_FFMPEG "" CACHE PATH "Install prefix of vita/tools/build-ffmpeg.sh")
if(NOT OR2_VITA_FFMPEG OR NOT EXISTS "${OR2_VITA_FFMPEG}/lib/libavcodec.a")
    message(FATAL_ERROR "Build FFmpeg with vita/tools/build-ffmpeg.sh and pass -DOR2_VITA_FFMPEG=<prefix>")
endif()
# vitaGL built with STORE_DEPTH_STENCIL=1 (work/vita/build-vitagl.sh): the depth buffer survives the
# GXM scene breaks inside a frame (query reads, render-target switches). Empty: VitaSDK's vitaGL.
set(OR2_VITA_VITAGL "" CACHE PATH "Install prefix of a vitaGL build (lib/libvitaGL.a, include/vitaGL.h)")
if(OR2_VITA_VITAGL)
    set(OR2_VITAGL_LIB "${OR2_VITA_VITAGL}/lib/libvitaGL.a")
else()
    set(OR2_VITAGL_LIB vitaGL)
endif()
# The Vita's modified copies of original files (vita/opt; the originals in src/ are never changed
# for a port): vita/opt/patches applied to the current originals at configure time into the build
# tree (a patch that no longer applies stops the configure), plus the new files of vita/opt/src.
# First user: the render worker (PC renderer commands on core 1, vita/opt/src/platform/render_worker.hpp).
option(OR2_VITA_OPT "Build the Vita's modified copies of original files (vita/opt)" ON)
set(OR2_VITA_OPT_INCLUDES)
if(OR2_VITA_OPT)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    set(OR2_VITA_OPT_OUT "${CMAKE_BINARY_DIR}/opt")
    file(GLOB OR2_VITA_OPT_PATCHES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/opt/patches/*.patch")
    # Adding an overlay header changes include resolution, but old object dependencies
    # still name src/<header>. Make that transition invalidate every old translation unit.
    set(OR2_VITA_OPT_HEADER_HASHES "")
    foreach(p ${OR2_VITA_OPT_PATCHES})
        if(p MATCHES "\\.hpp\\.patch$")
            file(SHA256 "${p}" header_hash)
            string(APPEND OR2_VITA_OPT_HEADER_HASHES "${p}:${header_hash};")
        endif()
    endforeach()
    string(SHA256 OR2_VITA_OPT_HEADER_REV "${OR2_VITA_OPT_HEADER_HASHES}")
    list(APPEND OR2_VITA_DEFINES OR2_VITA_OPT_HEADER_REV="${OR2_VITA_OPT_HEADER_REV}")
    # A copy whose patch was dropped (the shared file took the change) must not stay: its header would
    # still come before the original on the include path.
    file(REMOVE_RECURSE "${OR2_VITA_OPT_OUT}/src")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/opt/apply_patches.py" "${OR2_ROOT}" "${OR2_VITA_OPT_OUT}"
        OUTPUT_VARIABLE opt_files ERROR_VARIABLE opt_error RESULT_VARIABLE opt_result)
    if(NOT opt_result EQUAL 0)
        message(FATAL_ERROR "vita/opt patches: ${opt_error}")
    endif()
    string(REPLACE "\n" ";" opt_files "${opt_files}")
    foreach(f ${opt_files})
        if(f STREQUAL "")
            continue()
        endif()
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${OR2_ROOT}/${f}")
        if(f MATCHES "\\.cpp$")
            list(REMOVE_ITEM OR2_SHARED_SOURCES "${OR2_ROOT}/${f}")
            list(APPEND OR2_SHARED_SOURCES "${OR2_VITA_OPT_OUT}/${f}")
        endif()
    endforeach()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${OR2_VITA_OPT_PATCHES})
    file(GLOB OR2_VITA_OPT_NEW CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/opt/src/platform/*.cpp")
    list(APPEND OR2_SHARED_SOURCES ${OR2_VITA_OPT_NEW})
    set(OR2_VITA_OPT_INCLUDES "${OR2_VITA_OPT_OUT}/src" "${CMAKE_CURRENT_SOURCE_DIR}/opt/src")
    list(APPEND OR2_VITA_DEFINES OR2_VITA_OPT=1)
endif()
add_library(outrun_vita_shared STATIC ${OR2_SHARED_SOURCES})
if(OR2_VITA_OPT_INCLUDES)   # the modified headers before the originals
    target_include_directories(outrun_vita_shared BEFORE PUBLIC ${OR2_VITA_OPT_INCLUDES})
endif()
target_include_directories(outrun_vita_shared BEFORE PUBLIC "${OR2_VITA_FFMPEG}/include")
target_include_directories(outrun_vita_shared PUBLIC "${OR2_ROOT}/src")
target_compile_definitions(outrun_vita_shared PUBLIC ${OR2_VITA_DEFINES})
target_compile_options(outrun_vita_shared PUBLIC ${OR2_VITA_ARCH} -O2 -g -ffunction-sections -fdata-sections
    -ffp-contract=off -fno-fast-math -Wall
    $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++17 -fno-rtti>)

find_package(Python3 COMPONENTS Interpreter REQUIRED)
# The D3D9 shader blobs as Cg (vita/tools/glsl_to_cg.py) and the LiveArea images.
set(OR2_VITA_GENERATED "${CMAKE_CURRENT_BINARY_DIR}/generated")
add_custom_command(OUTPUT "${OR2_VITA_GENERATED}/vita_blobs.inc"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/glsl_to_cg.py" "${OR2_ROOT}/switch/shaders" "${OR2_VITA_GENERATED}/vita_blobs.inc"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tools/glsl_to_cg.py" "${OR2_ROOT}/switch/shaders/pc_ps11_uber_fsh.glsl"
        "${OR2_ROOT}/switch/shaders/pc_ps14_uber_fsh.glsl" "${OR2_ROOT}/switch/shaders/pc_vs_uber_vsh.glsl")
set(OR2_LIVEAREA sce_sys/icon0.png sce_sys/livearea/contents/bg.png sce_sys/livearea/contents/startup.png sce_sys/livearea/contents/template.xml)
list(TRANSFORM OR2_LIVEAREA PREPEND "${OR2_VITA_GENERATED}/" OUTPUT_VARIABLE OR2_LIVEAREA_FILES)
add_custom_command(OUTPUT ${OR2_LIVEAREA_FILES}
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/make_livearea.py" "${OR2_ROOT}/icon.png" "${OR2_ROOT}/bg.png" "${OR2_VITA_GENERATED}"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tools/make_livearea.py" "${OR2_ROOT}/icon.png" "${OR2_ROOT}/bg.png")
add_custom_target(outrun_vita_livearea DEPENDS ${OR2_LIVEAREA_FILES})

add_executable(OutRun2006-Vita
    source/main.cpp source/platform_api.cpp source/audio.cpp source/renderer.cpp source/pack_http.cpp
    source/gl_display.cpp source/gl_d3d9.cpp source/gl_shaders.cpp source/setup_display.cpp source/vita_backend.cpp
    source/gxm_context.cpp source/gxm_texture.cpp source/gxm_display.cpp source/gxm_d3d9.cpp source/gxm_psp.cpp source/vita_d3d9_relay.cpp source/vita_sampler.cpp
    "${OR2_ROOT}/src/input/dual_sense.cpp" "${OR2_ROOT}/src/input/runtime_adapter.cpp"
    "${OR2_VITA_GENERATED}/vita_blobs.inc")
target_include_directories(OutRun2006-Vita PRIVATE source "${OR2_VITA_GENERATED}")
if(OR2_VITA_VITAGL)
    target_include_directories(OutRun2006-Vita BEFORE PRIVATE "${OR2_VITA_VITAGL}/include")
endif()
target_link_libraries(OutRun2006-Vita PRIVATE outrun_vita_shared
    ${OR2_VITAGL_LIB} vitashark SceShaccCgExt mathneon taihen_stub SceShaccCg_stub
    "${OR2_VITA_FFMPEG}/lib/libavformat.a" "${OR2_VITA_FFMPEG}/lib/libavcodec.a" "${OR2_VITA_FFMPEG}/lib/libswscale.a"
    "${OR2_VITA_FFMPEG}/lib/libswresample.a" "${OR2_VITA_FFMPEG}/lib/libavutil.a" vorbisfile vorbis ogg z m
    SceAppMgr_stub SceAppUtil_stub SceAudio_stub SceCommonDialog_stub SceCtrl_stub SceDisplay_stub
    SceGxm_stub SceSysmem_stub SceIme_stub SceKernelDmacMgr_stub SceNet_stub SceNetCtl_stub SceSysmodule_stub SceHttp_stub SceSsl_stub
    ScePower_stub SceTouch_stub SceLibKernel_stub SceRtc_stub SceMotion_stub
    # The whole pthread archive: libstdc++ detects threads by weak symbols (std::thread otherwise
    # throws "Enable multithreading to use std::thread").
    -Wl,--whole-archive pthread -Wl,--no-whole-archive)
# The toolchain's default linker script with a gap of at least 8 KB before the
# data segment: vita-elf-create appends the module data (a few KB) at the end
# of the code segment and fails when the next 64 KB boundary is closer.
execute_process(COMMAND "$ENV{VITASDK}/bin/arm-vita-eabi-ld" --verbose OUTPUT_VARIABLE OR2_LD_VERBOSE)
string(REGEX REPLACE ".*\n=+\n(.*)\n=+\n.*" "\\1" OR2_LD_SCRIPT "${OR2_LD_VERBOSE}")
string(REPLACE ". = DATA_SEGMENT_ALIGN (" ". = . + 0x2000;\n  . = DATA_SEGMENT_ALIGN (" OR2_LD_SCRIPT "${OR2_LD_SCRIPT}")
if(NOT OR2_LD_SCRIPT MATCHES "\\. \\+ 0x2000")
    message(FATAL_ERROR "Could not adapt the default linker script of arm-vita-eabi-ld")
endif()
file(WRITE "${OR2_VITA_GENERATED}/vita.ld" "${OR2_LD_SCRIPT}\n")
target_link_options(OutRun2006-Vita PRIVATE -Wl,--gc-sections -Wl,-Map=OutRun2006-Vita.map "-Wl,-T,${OR2_VITA_GENERATED}/vita.ld")
# Development: OR2_VITA_INSTRUMENT="src/a.cpp;src/b.cpp" compiles those files with
# -finstrument-functions; with "sample" in vita-profile.txt the sampling profiler then sees each
# function of them as a tag (vita_sampler.cpp, "fn" lines: addresses for addr2line on the ELF).
set(OR2_VITA_INSTRUMENT "" CACHE STRING "Shared sources compiled with -finstrument-functions (profiling)")
foreach(f IN LISTS OR2_VITA_INSTRUMENT)
    set_source_files_properties("${OR2_ROOT}/${f}" PROPERTIES COMPILE_OPTIONS "-finstrument-functions")
endforeach()
# Link-time optimisation (OR2_VITA_LTO=ON): the game code calls small accessors in other files
# (emulated memory, byte views, render globals) millions of times a frame; LTO inlines them.
option(OR2_VITA_LTO "Link-time optimisation of the Vita build" OFF)
set(OR2_VITA_LTO_JOBS "2" CACHE STRING "Parallel Vita LTO workers")
set(OR2_VITA_LTO_CACHE "" CACHE PATH "Optional GCC 15+ incremental LTO cache")
if(OR2_VITA_LTO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT OR2_VITA_IPO OUTPUT OR2_VITA_IPO_ERROR LANGUAGES C CXX)
    if(NOT OR2_VITA_IPO)
        message(FATAL_ERROR "LTO not supported: ${OR2_VITA_IPO_ERROR}")
    endif()
    set_property(TARGET outrun_vita_shared OutRun2006-Vita PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
    target_link_options(OutRun2006-Vita PRIVATE "-flto=${OR2_VITA_LTO_JOBS}")
    if(OR2_VITA_LTO_CACHE AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 15)
        file(MAKE_DIRECTORY "${OR2_VITA_LTO_CACHE}")
        target_link_options(OutRun2006-Vita PRIVATE "-flto-incremental=${OR2_VITA_LTO_CACHE}")
    endif()
endif()

vita_create_self(eboot.bin OutRun2006-Vita UNSAFE)
# ATTRIBUTE2=12: the extended memory budget (about 365 MB of main memory).
set(VITA_MKSFOEX_FLAGS "${VITA_MKSFOEX_FLAGS} -d ATTRIBUTE2=12")
vita_create_vpk(OutRun2006-Vita.vpk ${VITA_TITLEID} eboot.bin
    VERSION ${VITA_VERSION}
    NAME "${VITA_APP_NAME}"
    FILE "${OR2_VITA_GENERATED}/sce_sys/icon0.png" sce_sys/icon0.png
         "${OR2_VITA_GENERATED}/sce_sys/livearea/contents/bg.png" sce_sys/livearea/contents/bg.png
         "${OR2_VITA_GENERATED}/sce_sys/livearea/contents/startup.png" sce_sys/livearea/contents/startup.png
         "${OR2_VITA_GENERATED}/sce_sys/livearea/contents/template.xml" sce_sys/livearea/contents/template.xml)
