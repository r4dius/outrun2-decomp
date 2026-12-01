# Linux port (linux/): the game as an x86-64 Linux program. Vulkan over the
# D3D9 device (the back end in src/render/vulkan, shared with ps5/) in an SDL2 window, SDL2 audio,
# keyboard and game controllers. See linux/README.md.
# PECompact extraction is provided by src/ports/pecompact_memory.cpp,
# compiled by the root CMake into outrun_native_runtime and outrun_driving.
# Do not compile a second decoder into outrun_linux_core.
find_package(Python3 COMPONENTS Interpreter REQUIRED)
find_package(SDL2 REQUIRED)
find_package(Vulkan REQUIRED)
find_package(PkgConfig REQUIRED)
find_program(OR2_GLSLANG glslangValidator REQUIRED)
find_program(OR2_SPIRV_VAL spirv-val REQUIRED)
find_program(OR2_SPIRV_OPT spirv-opt REQUIRED)
set(OR2_VK_DIR "${PROJECT_SOURCE_DIR}/src/render/vulkan")
set(OR2_LINUX_SHADERS "${CMAKE_CURRENT_BINARY_DIR}/generated/pc_vk_shaders.hpp")
# Portable state keys, shared with PS5; no console driver binaries are included.
set(OR2_VK_PIPELINE_STATES "${PROJECT_SOURCE_DIR}/ps5/title/vulkan_pipeline_states.zlib")
add_custom_command(OUTPUT "${OR2_LINUX_SHADERS}"
    COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/compile_vulkan_shaders.py" "${OR2_LINUX_SHADERS}"
        --compiler "${OR2_GLSLANG}" --validator "${OR2_SPIRV_VAL}" --optimizer "${OR2_SPIRV_OPT}"
        --pipeline-states "${OR2_VK_PIPELINE_STATES}"
    DEPENDS "${PROJECT_SOURCE_DIR}/tools/compile_vulkan_shaders.py" "${PROJECT_SOURCE_DIR}/tools/fsr_vulkan_shaders.py" "${OR2_VK_PIPELINE_STATES}"
        "${OR2_VK_DIR}/vk_context.hpp" "${OR2_VK_DIR}/fxaa.frag" "${PROJECT_SOURCE_DIR}/switch/shaders/pc_ffp_fsh.glsl"
        "${PROJECT_SOURCE_DIR}/switch/shaders/pc_ps11_uber_fsh.glsl" "${PROJECT_SOURCE_DIR}/switch/shaders/pc_ps14_uber_fsh.glsl"
        "${PROJECT_SOURCE_DIR}/switch/shaders/pc_vs_uber_vsh.glsl" "${PROJECT_SOURCE_DIR}/src/enhancements/fsr_build/frame_generation_stability.frag")
# The typed renderer's native programs (the Switch's generated GLSL, checked in) as SPIR-V.
set(OR2_LINUX_TYPED_SHADERS "${CMAKE_CURRENT_BINARY_DIR}/generated/vk_typed_shaders.hpp")
file(GLOB OR2_TYPED_GLSL CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/switch/shaders/typed_*.glsl")
add_custom_command(OUTPUT "${OR2_LINUX_TYPED_SHADERS}"
    COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/compile_vulkan_typed_shaders.py" "${OR2_LINUX_TYPED_SHADERS}"
        --compiler "${OR2_GLSLANG}" --validator "${OR2_SPIRV_VAL}"
    DEPENDS "${PROJECT_SOURCE_DIR}/tools/compile_vulkan_typed_shaders.py" "${PROJECT_SOURCE_DIR}/switch/source/switch_typed_programs.inc" ${OR2_TYPED_GLSL})
set(OR2_LINUX_VK_SOURCES "${OR2_VK_DIR}/vk_api.cpp" "${OR2_VK_DIR}/vk_context.cpp" "${OR2_VK_DIR}/vk_display.cpp" "${OR2_VK_DIR}/vk_d3d9.cpp" "${OR2_VK_DIR}/vk_typed.cpp" "${PROJECT_SOURCE_DIR}/src/render/d3d9_relay.cpp")
# Vulkan's sType-first aggregate initialization zeroes every remaining field.
set_source_files_properties(${OR2_LINUX_VK_SOURCES} PROPERTIES COMPILE_OPTIONS "-Wno-missing-field-initializers")
add_library(outrun_linux_core STATIC
    source/main.cpp source/renderer.cpp source/setup_display.cpp source/audio.cpp source/platform_api.cpp source/pack_http.cpp ${OR2_LINUX_VK_SOURCES}
    "${PROJECT_SOURCE_DIR}/src/runtime/game_host.cpp" "${PROJECT_SOURCE_DIR}/src/input/dual_sense.cpp" "${PROJECT_SOURCE_DIR}/src/input/runtime_adapter.cpp"
    "${OR2_LINUX_SHADERS}" "${OR2_LINUX_TYPED_SHADERS}")
target_compile_features(outrun_linux_core PUBLIC cxx_std_20)
target_include_directories(outrun_linux_core PUBLIC source "${OR2_VK_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/generated")
# The shared back end presents to the port's window (SDL2 surface, platform_api.cpp);
# environment-gated checks (screenshots).
target_compile_definitions(outrun_linux_core PUBLIC OR2_VK_WINDOW=1 OR2_VK_TEST_HOOKS=1 OR2_VK_TYPED=1)
target_compile_options(outrun_linux_core PRIVATE -O2 -ffp-contract=off -fno-fast-math -Wall -Wextra)
target_link_libraries(outrun_linux_core PUBLIC outrun_native_runtime SDL2::SDL2 Vulkan::Vulkan pthread ${CMAKE_DL_LIBS})
# Title movie (Media/*.bik): the system FFmpeg. Streamed music: the root CMake
# links libvorbisfile when its headers are installed (libvorbis-dev).
pkg_check_modules(OR2_LINUX_FFMPEG IMPORTED_TARGET libavformat libavcodec libswscale libswresample libavutil)
if(OR2_LINUX_FFMPEG_FOUND)
    target_link_libraries(outrun_native_runtime PUBLIC PkgConfig::OR2_LINUX_FFMPEG)
    target_compile_definitions(outrun_native_runtime PRIVATE OUTRUN_WITH_FFMPEG=1)
else()
    message(WARNING "FFmpeg development files not found: the Linux port builds without the title movie")
endif()
# Upscaling: AMD FSR 3.1 (and the archived FSR 4 INT8 network) through the shared
# Vulkan adapter (src/enhancements, see FSR.md). Configure with -DOR2_FSR_VULKAN=ON
# -DOR2_FSR_SDK_ROOT=work/deps/fsr/3.1 [-DOR2_FSR4_VULKAN=ON] after
# tools/fetch_fsr_sources.py (and tools/setup_fsr_dxc.py for FSR 4).
if(TARGET outrun_fsr31_vulkan)
    target_compile_definitions(outrun_linux_core PUBLIC OR2_LINUX_FSR=1 OR2_VK_FSR=1)
    target_link_libraries(outrun_linux_core PUBLIC outrun_fsr31_vulkan)
    # NVIDIA DLSS (NGX, NVIDIA RTX SDKs licence): -DOR2_DLSS_ROOT=work/deps/dlss after
    # tools/fetch_dlss_sdk.py; libnvidia-ngx-dlss.so.<version> ships next to the program.
    set(OR2_DLSS_ROOT "" CACHE PATH "DLSS SDK subset (work/deps/dlss)")
    if(OR2_DLSS_ROOT)
        target_sources(outrun_linux_core PRIVATE "${PROJECT_SOURCE_DIR}/src/enhancements/dlss_vulkan.cpp")
        target_include_directories(outrun_linux_core PRIVATE "${OR2_DLSS_ROOT}/include")
        target_compile_definitions(outrun_linux_core PUBLIC OR2_DLSS_VULKAN=1 OR2_VK_DLSS=1)
        target_link_libraries(outrun_linux_core PUBLIC "${OR2_DLSS_ROOT}/lib/Linux_x86_64/libnvsdk_ngx.a" dl)
        file(GLOB OR2_DLSS_SO "${OR2_DLSS_ROOT}/lib/Linux_x86_64/rel/libnvidia-ngx-dlss.so.*" "${OR2_DLSS_ROOT}/lib/Linux_x86_64/rel/libnvidia-ngx-dlssg.so.*")
    endif()
endif()
add_executable(OutRun2006-Linux source/entry.cpp)
target_link_libraries(OutRun2006-Linux PRIVATE outrun_linux_core)
foreach(_so ${OR2_DLSS_SO})
    add_custom_command(TARGET OutRun2006-Linux POST_BUILD COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${_so}" "$<TARGET_FILE_DIR:OutRun2006-Linux>")
endforeach()
# The executable is copied into the game folder; keep it independent of the build tree.
set_target_properties(OutRun2006-Linux PROPERTIES BUILD_RPATH "" INSTALL_RPATH "")

# Platform check (no game data, no display needed): the Vulkan device clears
# and reads back an off-screen image, as the compositor does every frame.
add_executable(test_linux_vulkan tests/test_vulkan.cpp)
target_link_libraries(test_linux_vulkan PRIVATE outrun_linux_core)
add_test(NAME linux_vulkan COMMAND test_linux_vulkan)
set_tests_properties(linux_vulkan PROPERTIES LABELS "linux" SKIP_RETURN_CODE 77)
# Typed renderer (src/render/vulkan/vk_typed.hpp): one model submission with a generated program, drawn off screen
# and read back, plus explicit refusals. No game data.
add_executable(test_linux_vk_typed tests/test_vk_typed.cpp)
target_link_libraries(test_linux_vk_typed PRIVATE outrun_linux_core)
target_compile_definitions(test_linux_vk_typed PRIVATE OR2_TYPED_CATALOGUE="${PROJECT_SOURCE_DIR}/tools/switch_typed_programs.txt")
add_test(NAME linux_vk_typed COMMAND test_linux_vk_typed)
set_tests_properties(linux_vk_typed PROPERTIES LABELS "linux" SKIP_RETURN_CODE 77)
