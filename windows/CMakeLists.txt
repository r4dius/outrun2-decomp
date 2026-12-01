# Xbox bonus stages (xbox_stages.cpp / xbox_course_slot.cpp) are provided by
# the root outrun_native_runtime target; do not compile a second copy here.
# Windows port (windows/): the game as a Win32 program for Windows 10/11 x64.
# Direct3D 11 over the D3D9 device (the shared back end in src/render/d3d11,
# also used by xbox/), XAudio2, keyboard and XInput pads. See
# windows/README.md. Built with clang-cl (Visual Studio "ClangCL" toolset).
# PECompact extraction is provided by src/ports/pecompact_memory.cpp,
# compiled by the root CMake into outrun_native_runtime and outrun_driving.
# Do not compile a second decoder into outrun_windows_core.
# clang-cl objects call the compiler-rt builtins (128-bit division in the engine).
file(GLOB OR2_CLANG_BUILTINS "${CMAKE_GENERATOR_INSTANCE}/VC/Tools/Llvm/x64/lib/clang/*/lib/windows/clang_rt.builtins-x86_64.lib")
find_package(Python3 COMPONENTS Interpreter REQUIRED)
set(OR2_D3D11_GLSL "${PROJECT_SOURCE_DIR}/switch/shaders/pc_ffp_fsh.glsl" "${PROJECT_SOURCE_DIR}/switch/shaders/pc_ps11_uber_fsh.glsl" "${PROJECT_SOURCE_DIR}/switch/shaders/pc_ps14_uber_fsh.glsl" "${PROJECT_SOURCE_DIR}/switch/shaders/pc_vs_uber_vsh.glsl")
set(OR2_WINDOWS_SHADERS "${CMAKE_CURRENT_BINARY_DIR}/generated/pc_hlsl_shaders.hpp")
add_custom_command(OUTPUT "${OR2_WINDOWS_SHADERS}"
    COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/generate_hlsl_shaders.py" "${OR2_WINDOWS_SHADERS}"
    DEPENDS "${PROJECT_SOURCE_DIR}/tools/generate_hlsl_shaders.py" ${OR2_D3D11_GLSL})
add_library(outrun_windows_core STATIC
    source/main.cpp source/sampler.cpp source/renderer.cpp source/renderer_d3d11.cpp source/setup_display.cpp source/audio.cpp source/platform_api.cpp source/pack_http.cpp
    source/window_win32.cpp "${PROJECT_SOURCE_DIR}/src/render/d3d11/d3d11_display.cpp" "${PROJECT_SOURCE_DIR}/src/render/d3d11/d3d11_d3d9.cpp" "${PROJECT_SOURCE_DIR}/src/render/hlsl_cache.cpp" "${PROJECT_SOURCE_DIR}/src/render/d3d9_relay.cpp"
    "${PROJECT_SOURCE_DIR}/src/runtime/game_host.cpp" "${PROJECT_SOURCE_DIR}/src/input/dual_sense.cpp" "${PROJECT_SOURCE_DIR}/src/input/runtime_adapter.cpp"
    "${OR2_WINDOWS_SHADERS}")
target_compile_features(outrun_windows_core PUBLIC cxx_std_20)
target_include_directories(outrun_windows_core PUBLIC source PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_compile_options(outrun_windows_core PUBLIC /EHsc /bigobj)
# windows.h without the min/max macros the shared headers collide with.
target_compile_definitions(outrun_windows_core PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
target_link_libraries(outrun_windows_core PUBLIC outrun_native_runtime d3d11 dxgi d3dcompiler xaudio2 xinput winhttp ${OR2_CLANG_BUILTINS})
# Direct3D 12 (the shared back end in src/render/d3d12, for the Xbox port later):
# the same generated HLSL as Direct3D 11, chosen with api=d3d12.
option(OR2_WINDOWS_D3D12 "Build the Direct3D 12 renderer of the Windows port" ON)
if(OR2_WINDOWS_D3D12)
    set(OR2_D3D12_DIR "${PROJECT_SOURCE_DIR}/src/render/d3d12")
    target_sources(outrun_windows_core PRIVATE source/renderer_d3d12.cpp "${OR2_D3D12_DIR}/d3d12_context.cpp"
        "${OR2_D3D12_DIR}/d3d12_display.cpp" "${OR2_D3D12_DIR}/d3d12_d3d9.cpp" "${OR2_D3D12_DIR}/d3d12_upscaler.cpp")
    target_compile_definitions(outrun_windows_core PUBLIC OR2_WINDOWS_D3D12=1)
    target_link_libraries(outrun_windows_core PUBLIC d3d12)
    # UPSCALING on Direct3D 12: AMD's signed FidelityFX DLLs (MIT), fetched by
    # tools/fetch_fsr_sources.py --version dx12 and shipped next to the program.
    set(OR2_FSR_DX12_ROOT "" CACHE PATH "FidelityFX SDK subset for Direct3D 12 (work/deps/fsr/dx12)")
    if(OR2_FSR_DX12_ROOT)
        target_sources(outrun_windows_core PRIVATE "${OR2_D3D12_DIR}/d3d12_ffx.cpp")
        target_include_directories(outrun_windows_core PRIVATE "${OR2_FSR_DX12_ROOT}/Kits/FidelityFX/api/include" "${OR2_FSR_DX12_ROOT}/Kits/FidelityFX/upscalers/include")
        target_compile_definitions(outrun_windows_core PUBLIC OR2_D3D12_FFX=1)
        set(OR2_WINDOWS_RUNTIME_DLLS ${OR2_WINDOWS_RUNTIME_DLLS} "${OR2_FSR_DX12_ROOT}/Kits/FidelityFX/signedbin/amd_fidelityfx_loader_dx12.dll"
            "${OR2_FSR_DX12_ROOT}/Kits/FidelityFX/signedbin/amd_fidelityfx_upscaler_dx12.dll")
    endif()
    # NVIDIA DLSS (NGX, NVIDIA RTX SDKs licence): tools/fetch_dlss_sdk.py; never in the
    # repository, nvngx_dlss.dll ships next to the program.
    set(OR2_DLSS_ROOT "" CACHE PATH "DLSS SDK subset (work/deps/dlss)")
    if(OR2_DLSS_ROOT)
        target_sources(outrun_windows_core PRIVATE "${OR2_D3D12_DIR}/d3d12_dlss.cpp")
        target_include_directories(outrun_windows_core PRIVATE "${OR2_DLSS_ROOT}/include")
        target_compile_definitions(outrun_windows_core PUBLIC OR2_D3D12_DLSS=1)
        target_link_libraries(outrun_windows_core PUBLIC "${OR2_DLSS_ROOT}/lib/Windows_x86_64/x64/nvsdk_ngx_d.lib")
        set(OR2_WINDOWS_RUNTIME_DLLS ${OR2_WINDOWS_RUNTIME_DLLS} "${OR2_DLSS_ROOT}/lib/Windows_x86_64/rel/nvngx_dlss.dll")
        # DLSS Frame Generation (Vulkan): nvngx_dlssg.dll, when the SDK subset has it.
        if(EXISTS "${OR2_DLSS_ROOT}/lib/Windows_x86_64/rel/nvngx_dlssg.dll")
            set(OR2_WINDOWS_RUNTIME_DLLS ${OR2_WINDOWS_RUNTIME_DLLS} "${OR2_DLSS_ROOT}/lib/Windows_x86_64/rel/nvngx_dlssg.dll")
        endif()
    endif()
endif()
# Streamed music (Sound/*.ogg): a libogg + libvorbis install built with clang-cl.
set(OR2_WINDOWS_VORBIS_ROOT "" CACHE PATH "Install folder of libogg and libvorbis (include/, lib/ogg.lib, vorbis.lib, vorbisfile.lib)")
if(OR2_WINDOWS_VORBIS_ROOT)
    target_include_directories(outrun_native_runtime PRIVATE "${OR2_WINDOWS_VORBIS_ROOT}/include")
    target_compile_definitions(outrun_native_runtime PRIVATE OR2_HAVE_VORBIS=1)
    # On the runtime that calls it (music_stream.cpp): its tests link it without the Windows core.
    target_link_libraries(outrun_native_runtime PUBLIC "${OR2_WINDOWS_VORBIS_ROOT}/lib/vorbisfile.lib" "${OR2_WINDOWS_VORBIS_ROOT}/lib/vorbis.lib" "${OR2_WINDOWS_VORBIS_ROOT}/lib/ogg.lib")
endif()
# Title movie (Media/*.bik): a minimal static FFmpeg (Bink demuxer and decoders, swscale, swresample).
set(OR2_WINDOWS_FFMPEG_ROOT "" CACHE PATH "Install folder of the minimal FFmpeg (include/, lib/lib*.a)")
if(OR2_WINDOWS_FFMPEG_ROOT)
    target_include_directories(outrun_native_runtime PRIVATE "${OR2_WINDOWS_FFMPEG_ROOT}/include")
    target_compile_definitions(outrun_native_runtime PRIVATE OUTRUN_WITH_FFMPEG=1)
    foreach(_l avformat avcodec swscale swresample avutil)
        target_link_libraries(outrun_windows_core PUBLIC "${OR2_WINDOWS_FFMPEG_ROOT}/lib/lib${_l}.a")
    endforeach()
    target_link_libraries(outrun_windows_core PUBLIC bcrypt)
endif()
# Vulkan (the back end shared with ps5/ and linux/, src/render/vulkan): built
# when the Vulkan SDK is installed (headers, glslang, SPIRV-Tools; the game
# loads vulkan-1.dll at run time and falls back to Direct3D 11 without it).
find_package(Vulkan COMPONENTS glslangValidator)
find_program(OR2_SPIRV_VAL spirv-val HINTS "$ENV{VULKAN_SDK}/Bin")
find_program(OR2_SPIRV_OPT spirv-opt HINTS "$ENV{VULKAN_SDK}/Bin")
option(OR2_WINDOWS_VULKAN "Build the Vulkan renderer of the Windows port" ON)
option(OR2_WINDOWS_TYPED_VULKAN "Build the native Vulkan renderer" ${OR2_GAMEPLAY_DIAGNOSTICS})
if(OR2_NATIVE_RENDERER AND (NOT OR2_WINDOWS_VULKAN OR NOT Vulkan_FOUND OR
    NOT Vulkan_GLSLANG_VALIDATOR_EXECUTABLE OR NOT OR2_SPIRV_VAL OR NOT OR2_SPIRV_OPT OR
    NOT EXISTS "${PROJECT_SOURCE_DIR}/switch/source/switch_typed_programs.inc"))
    message(FATAL_ERROR "OR2_NATIVE_RENDERER requires Vulkan and the native shader catalogue")
endif()
if(OR2_WINDOWS_VULKAN AND Vulkan_FOUND AND Vulkan_GLSLANG_VALIDATOR_EXECUTABLE AND OR2_SPIRV_VAL AND OR2_SPIRV_OPT)
    set(OR2_VK_DIR "${PROJECT_SOURCE_DIR}/src/render/vulkan")
    set(OR2_WINDOWS_VK_SHADERS "${CMAKE_CURRENT_BINARY_DIR}/generated/pc_vk_shaders.hpp")
    add_custom_command(OUTPUT "${OR2_WINDOWS_VK_SHADERS}"
        COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/compile_vulkan_shaders.py" "${OR2_WINDOWS_VK_SHADERS}"
            --compiler "${Vulkan_GLSLANG_VALIDATOR_EXECUTABLE}" --validator "${OR2_SPIRV_VAL}" --optimizer "${OR2_SPIRV_OPT}"
        DEPENDS "${PROJECT_SOURCE_DIR}/tools/compile_vulkan_shaders.py" "${PROJECT_SOURCE_DIR}/tools/fsr_vulkan_shaders.py"
            "${OR2_VK_DIR}/vk_context.hpp" "${OR2_VK_DIR}/fxaa.frag" ${OR2_D3D11_GLSL}
            "${PROJECT_SOURCE_DIR}/src/enhancements/fsr_build/frame_generation_stability.frag")
    target_sources(outrun_windows_core PRIVATE source/renderer_vulkan.cpp "${OR2_VK_DIR}/vk_api.cpp" "${OR2_VK_DIR}/vk_context.cpp"
        "${OR2_VK_DIR}/vk_display.cpp" "${OR2_VK_DIR}/vk_d3d9.cpp" "${OR2_WINDOWS_VK_SHADERS}")
    # MSVC-ABI enums are signed: the shared sources' brace-initialised Vulkan flag
    # bits narrow (fine on Linux/PS5); keep them as warnings here.
    set_source_files_properties("${OR2_VK_DIR}/vk_api.cpp" "${OR2_VK_DIR}/vk_context.cpp" "${OR2_VK_DIR}/vk_display.cpp" "${OR2_VK_DIR}/vk_d3d9.cpp"
        source/renderer_vulkan.cpp PROPERTIES COMPILE_OPTIONS "$<$<CXX_COMPILER_ID:Clang>:-Wno-c++11-narrowing>")
    target_include_directories(outrun_windows_core PUBLIC "${Vulkan_INCLUDE_DIRS}" PRIVATE "${OR2_VK_DIR}")
    target_compile_definitions(outrun_windows_core PUBLIC OR2_WINDOWS_VULKAN=1 OR2_VK_WINDOW=1 OR2_VK_TEST_HOOKS=1)
    if((OR2_WINDOWS_TYPED_VULKAN OR OR2_NATIVE_RENDERER) AND EXISTS "${PROJECT_SOURCE_DIR}/switch/source/switch_typed_programs.inc")
        set(OR2_WINDOWS_TYPED_SHADERS "${CMAKE_CURRENT_BINARY_DIR}/generated/vk_typed_shaders.hpp")
        file(GLOB OR2_WINDOWS_TYPED_GLSL CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/switch/shaders/typed_*.glsl")
        add_custom_command(OUTPUT "${OR2_WINDOWS_TYPED_SHADERS}"
            COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/compile_vulkan_typed_shaders.py"
                "${OR2_WINDOWS_TYPED_SHADERS}" --compiler "${Vulkan_GLSLANG_VALIDATOR_EXECUTABLE}" --validator "${OR2_SPIRV_VAL}"
            DEPENDS "${PROJECT_SOURCE_DIR}/tools/compile_vulkan_typed_shaders.py"
                "${PROJECT_SOURCE_DIR}/switch/source/switch_typed_programs.inc" ${OR2_WINDOWS_TYPED_GLSL})
        target_sources(outrun_windows_core PRIVATE "${OR2_VK_DIR}/vk_typed.cpp" "${OR2_WINDOWS_TYPED_SHADERS}")
        set_source_files_properties("${OR2_VK_DIR}/vk_typed.cpp"
            PROPERTIES COMPILE_OPTIONS "$<$<CXX_COMPILER_ID:Clang>:-Wno-c++11-narrowing>")
        target_compile_definitions(outrun_windows_core PRIVATE OR2_VK_TYPED=1)
    endif()
    # Upscaling: AMD FSR 3.1 / FSR 4 through the shared Vulkan adapter (configure with
    # -DOR2_FSR_VULKAN=ON -DOR2_FSR_SDK_ROOT=work/deps/fsr/3.1 [-DOR2_FSR4_VULKAN=ON], see src/enhancements/FSR.md).
    if(TARGET outrun_fsr31_vulkan)
        target_compile_definitions(outrun_windows_core PUBLIC OR2_WINDOWS_FSR=1 OR2_VK_FSR=1)
        target_link_libraries(outrun_windows_core PUBLIC outrun_fsr31_vulkan)
        # NVIDIA DLSS on Vulkan (the same NGX library and nvngx_dlss.dll as Direct3D 12).
        if(OR2_DLSS_ROOT)
            target_sources(outrun_windows_core PRIVATE "${PROJECT_SOURCE_DIR}/src/enhancements/dlss_vulkan.cpp")
            set_source_files_properties("${PROJECT_SOURCE_DIR}/src/enhancements/dlss_vulkan.cpp" PROPERTIES COMPILE_OPTIONS "$<$<CXX_COMPILER_ID:Clang>:-Wno-c++11-narrowing>")
            target_include_directories(outrun_windows_core PRIVATE "${OR2_DLSS_ROOT}/include")
            target_compile_definitions(outrun_windows_core PUBLIC OR2_DLSS_VULKAN=1 OR2_VK_DLSS=1)
        endif()
    endif()
    message(STATUS "Windows port: Vulkan renderer ${Vulkan_INCLUDE_DIRS}")
else()
    message(STATUS "Windows port: Direct3D 11 only (install the Vulkan SDK for the Vulkan renderer)")
endif()
add_executable(OutRun2006-Windows WIN32 source/winmain.cpp source/OutRun2006.rc)
target_link_libraries(OutRun2006-Windows PRIVATE outrun_windows_core shell32 user32 winmm psapi)
# A PDB with the public symbols, to name the function of a crash address.
target_link_options(OutRun2006-Windows PRIVATE /DEBUG /STACK:16777216)
# Vendor runtime DLLs the program loads from its folder (upscalers), copied next to it.
foreach(_dll ${OR2_WINDOWS_RUNTIME_DLLS})
    add_custom_command(TARGET OutRun2006-Windows POST_BUILD COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${_dll}" "$<TARGET_FILE_DIR:OutRun2006-Windows>")
endforeach()

# Platform checks (no game data needed): the generated HLSL programs compile,
# and WARP offers the feature level the port asks for.
add_executable(test_windows_platform tests/test_platform.cpp "${OR2_WINDOWS_SHADERS}")
target_include_directories(test_windows_platform PRIVATE "${PROJECT_SOURCE_DIR}/src/render/d3d11" "${PROJECT_SOURCE_DIR}/src/render/d3d12" "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_link_libraries(test_windows_platform PRIVATE d3d11 d3d12 dxgi d3dcompiler)
add_test(NAME windows_platform COMMAND test_windows_platform)
set_tests_properties(windows_platform PROPERTIES LABELS "windows")
add_executable(test_windows_transparency tests/test_transparency.cpp)
target_link_libraries(test_windows_transparency PRIVATE outrun_windows_core)
add_test(NAME windows_transparency COMMAND test_windows_transparency)
set_tests_properties(windows_transparency PROPERTIES LABELS "windows" TIMEOUT 60)
add_executable(test_windows_appearance_transition tests/test_appearance_transition.cpp)
target_link_libraries(test_windows_appearance_transition PRIVATE outrun_windows_core)
add_test(NAME windows_appearance_transition COMMAND test_windows_appearance_transition)
set_tests_properties(windows_appearance_transition PROPERTIES LABELS "windows" TIMEOUT 60)
add_executable(test_hlsl_cache_shutdown tests/test_hlsl_cache_shutdown.cpp "${PROJECT_SOURCE_DIR}/src/render/hlsl_cache.cpp")
target_compile_features(test_hlsl_cache_shutdown PRIVATE cxx_std_17)
target_include_directories(test_hlsl_cache_shutdown PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(test_hlsl_cache_shutdown PRIVATE d3dcompiler)
add_test(NAME hlsl_cache_shutdown COMMAND test_hlsl_cache_shutdown)
set_tests_properties(hlsl_cache_shutdown PROPERTIES LABELS "windows" TIMEOUT 30)
