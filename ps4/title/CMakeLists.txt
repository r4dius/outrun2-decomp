cmake_minimum_required(VERSION 3.20)
project(OutRunPS4 LANGUAGES C CXX)
# The PS4 title, built with the orbis-sdk bundle's toolchain file
# (<bundle>/toolchain/orbis-sdk.cmake: OpenOrbis, the orbis-compat corrections,
# the PS4 RADV driver). The shared engine and the PS5 port's application
# (ps5/source) run over the PS4 platform layer of ps4/source. The Vulkan
# renderer (src/render/vulkan) draws through RADV and presents a headless
# surface that the driver's VideoOut WSI puts on screen; without OR2_PS4_VULKAN
# the reference CPU renderer draws and SDL presents.
get_filename_component(OR2_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
if(NOT PS4 OR NOT ORBIS_COMPAT_DIR)
    message(FATAL_ERROR "Use the orbis-sdk bundle's toolchain file (tools/setup_ps4_sdk.sh)")
endif()
option(OR2_PS4_VULKAN "Draw with the shared Vulkan renderer over the PS4 RADV driver" ON)
set(OR2_PS4_PORTS "" CACHE PATH "zlib, Ogg/Vorbis and FFmpeg built by tools/setup_ps4_sdk.sh")
if(NOT EXISTS "${OR2_PS4_PORTS}/lib/libavformat.a")
    message(FATAL_ERROR "Set OR2_PS4_PORTS (tools/setup_ps4_sdk.sh)")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(OR2_PS4_LIB "${OO_PS4_TOOLCHAIN}/lib")
file(GLOB OR2_ENGINE_SOURCES CONFIGURE_DEPENDS "${OR2_ROOT}/src/driving/*.cpp" "${OR2_ROOT}/src/platform/*.cpp" "${OR2_ROOT}/src/system/*.cpp" "${OR2_ROOT}/src/runtime/*.cpp" "${OR2_ROOT}/src/enhancements/*.cpp")
# Only targets using the JPEG capture path link libjpeg-turbo.
list(REMOVE_ITEM OR2_ENGINE_SOURCES "${OR2_ROOT}/src/platform/render_capture_jpeg.cpp")
# Optional Xbox bonus courses: include both shared modules on this platform.
set(OR2_XBOX_BONUS_SOURCES "${OR2_ROOT}/src/platform/xbox_course_slot.cpp" "${OR2_ROOT}/src/enhancements/xbox_stages.cpp")
list(REMOVE_ITEM OR2_ENGINE_SOURCES ${OR2_XBOX_BONUS_SOURCES})
list(APPEND OR2_ENGINE_SOURCES ${OR2_XBOX_BONUS_SOURCES})
option(OR2_ENHANCEMENTS "Build the port enhancements (OFF: the original game)" ON)
if(NOT OR2_ENHANCEMENTS)   # src/enhancements left out but the display layer (src/enhancements/config.hpp)
    list(FILTER OR2_ENGINE_SOURCES EXCLUDE REGEX "/src/enhancements/[^/]+[.]cpp$")
    list(APPEND OR2_ENGINE_SOURCES "${OR2_ROOT}/src/enhancements/video.cpp" "${OR2_ROOT}/src/enhancements/gpu_backend.cpp")
endif()
add_library(outrun_ps4_engine STATIC ${OR2_ENGINE_SOURCES} "${OR2_ROOT}/src/asset_views.cpp" "${OR2_ROOT}/src/pc_pmt.cpp")
include("${OR2_ROOT}/src/render/common_sources.cmake")
target_sources(outrun_ps4_engine PRIVATE ${OR2_COMMON_RENDER_SOURCES})
target_sources(outrun_ps4_engine PRIVATE "${OR2_ROOT}/src/ports/pecompact_memory.cpp")
target_include_directories(outrun_ps4_engine PUBLIC "${OR2_ROOT}/src" "${OR2_PS4_PORTS}/include" "${OO_PS4_TOOLCHAIN}/include/SDL2")
if(OR2_ENHANCEMENTS)
    target_compile_definitions(outrun_ps4_engine PUBLIC OR2_ENHANCEMENTS=1)
else()
    target_compile_definitions(outrun_ps4_engine PUBLIC OR2_ENHANCEMENTS=0)
endif()
target_compile_definitions(outrun_ps4_engine PUBLIC OR2_PS4=1 OR2_X87_FAST=1 OR2_HAVE_VORBIS=1 OUTRUN_WITH_FFMPEG=1)
target_compile_options(outrun_ps4_engine PRIVATE -O3 -ffp-contract=off -fno-fast-math -Wall -Wextra)
set(OR2_PS5_SOURCE "${OR2_ROOT}/ps5/source")
add_executable(OutRun2006-PS4
    ../source/entry.cpp ../source/platform_api.cpp ../source/sdl_backend.cpp ../source/title_folder.cpp
    "${OR2_PS5_SOURCE}/main.cpp" "${OR2_PS5_SOURCE}/renderer.cpp"
    "${OR2_PS5_SOURCE}/audio.cpp" "${OR2_PS5_SOURCE}/setup_display.cpp" "${OR2_PS5_SOURCE}/pack_http.cpp"
    "${OR2_ROOT}/src/input/dual_sense.cpp" "${OR2_ROOT}/src/input/runtime_adapter.cpp")
set_source_files_properties("${OR2_PS5_SOURCE}/main.cpp" PROPERTIES COMPILE_DEFINITIONS "main=or2_ps4_main")
target_include_directories(OutRun2006-PS4 PRIVATE "${OR2_PS5_SOURCE}")
target_compile_options(OutRun2006-PS4 PRIVATE -O3 -ffp-contract=off -fno-fast-math -Wall -Wextra)
set_target_properties(OutRun2006-PS4 PROPERTIES SUFFIX ".elf")
if(OR2_PS4_VULKAN)
    # The Vulkan back end shared with the PS5 and Linux ports, as a windowed
    # port: the platform layer gives it the headless surface.
    set(OR2_VK_DIR "${OR2_ROOT}/src/render/vulkan")
    set(OR2_PS4_VK_SOURCES "${OR2_VK_DIR}/vk_api.cpp" "${OR2_VK_DIR}/vk_context.cpp" "${OR2_VK_DIR}/vk_display.cpp" "${OR2_VK_DIR}/vk_d3d9.cpp")
    set_source_files_properties(${OR2_PS4_VK_SOURCES} PROPERTIES COMPILE_OPTIONS "-Wno-missing-field-initializers")
    target_sources(OutRun2006-PS4 PRIVATE ${OR2_PS4_VK_SOURCES})
    find_program(OR2_PYTHON python3 REQUIRED NO_CMAKE_FIND_ROOT_PATH)
    find_program(OR2_GLSLANG glslangValidator REQUIRED NO_CMAKE_FIND_ROOT_PATH)
    find_program(OR2_SPIRV_VAL spirv-val REQUIRED NO_CMAKE_FIND_ROOT_PATH)
    find_program(OR2_SPIRV_OPT spirv-opt REQUIRED NO_CMAKE_FIND_ROOT_PATH)
    # Pipeline state lists baked into prepared_pipeline_states and built at
    # launch (never in a race), as the PS5 build does.
    set(OR2_PS4_VK_PROFILE_CACHES "" CACHE STRING "Pipeline state lists compiled at launch")
    set(OR2_VK_PROFILE_ARGS)
    foreach(profile IN LISTS OR2_PS4_VK_PROFILE_CACHES)
        list(APPEND OR2_VK_PROFILE_ARGS --profile-cache "${profile}")
    endforeach()
    set(OR2_VK_HEADER "${CMAKE_CURRENT_BINARY_DIR}/generated/pc_vk_shaders.hpp")
    add_custom_command(OUTPUT "${OR2_VK_HEADER}"
        COMMAND "${OR2_PYTHON}" "${OR2_ROOT}/tools/compile_vulkan_shaders.py" "${OR2_VK_HEADER}"
            --compiler "${OR2_GLSLANG}" --validator "${OR2_SPIRV_VAL}" --optimizer "${OR2_SPIRV_OPT}" ${OR2_VK_PROFILE_ARGS}
        DEPENDS "${OR2_ROOT}/src/enhancements/fsr_build/frame_generation_stability.frag" "${OR2_VK_DIR}/vk_context.hpp" "${OR2_VK_DIR}/fxaa.frag"
            "${OR2_ROOT}/tools/fsr_vulkan_shaders.py" "${OR2_ROOT}/tools/compile_vulkan_shaders.py"
            "${OR2_ROOT}/switch/shaders/pc_vs_uber_vsh.glsl"
            "${OR2_ROOT}/switch/shaders/pc_ffp_fsh.glsl" "${OR2_ROOT}/switch/shaders/pc_ps11_uber_fsh.glsl" "${OR2_ROOT}/switch/shaders/pc_ps14_uber_fsh.glsl" ${OR2_PS4_VK_PROFILE_CACHES})
    # The render thread (src/render/d3d9_relay): D3D9 calls recorded on the game
    # thread and replayed with the pipelined present on its own thread (ps5/source).
    target_sources(OutRun2006-PS4 PRIVATE "${OR2_VK_HEADER}" "${OR2_ROOT}/src/render/d3d9_relay.cpp")
    target_compile_definitions(OutRun2006-PS4 PRIVATE OR2_PS4_VULKAN=1 OR2_PS5_VULKAN=1 OR2_VK_WINDOW=1 OR2_PS5_RELAY=1)
    # The Vulkan headers RADV was built against (a mismatch is a silent struct-layout bug).
    target_include_directories(OutRun2006-PS4 PRIVATE "${OR2_VK_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/generated" "${ORBIS_MESA_SRC}/include")
    # The static ICD: every member, since nothing names its entry points but
    # vk_icdGetInstanceProcAddr. Its zlib needs are met by the ports' zlib.
    target_link_libraries(OutRun2006-PS4 PRIVATE
        -Wl,--whole-archive "${ORBIS_MESA_BUILD}/src/amd/vulkan/libvulkan_radeon.a" -Wl,--no-whole-archive SceGnmDriver)
endif()
target_link_directories(OutRun2006-PS4 PRIVATE "${OR2_PS4_PORTS}/lib" "${OR2_PS4_LIB}")
target_link_libraries(OutRun2006-PS4 PRIVATE outrun_ps4_engine
    -Wl,--start-group avformat avcodec swscale swresample avutil vorbisfile vorbis ogg z
    SDL2 c++abi unwind m pthread SceVideoOut SceAudioOut ScePad SceUserService SceSysmodule SceNet SceNetCtl SceHttp SceSsl
    "${OR2_PS4_LIB}/libclang_rt.builtins-x86_64.a" -Wl,--end-group)
orbis_compat_verify()
