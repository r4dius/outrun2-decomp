cmake_minimum_required(VERSION 3.16)
# Also usable standalone, without game assets or a platform application.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(OutRunFsr LANGUAGES CXX)
    enable_testing()
endif()
get_filename_component(OR2_FSR_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
option(OR2_FSR_VULKAN "Build the common FSR 3.1 Vulkan adapter" OFF)
option(OR2_FSR_TESTS "Build standalone FSR checks" OFF)
set(OR2_FSR_SDK_ROOT "" CACHE PATH "Pinned AMD FidelityFX SDK 1.1.4 source directory")
add_library(outrun_fsr STATIC ../fsr.cpp ../fsr_motion.cpp)
target_include_directories(outrun_fsr PUBLIC "${OR2_FSR_ROOT}")
target_compile_features(outrun_fsr PUBLIC cxx_std_17)
if(OR2_FSR_TESTS)
    add_executable(test_fsr "${OR2_FSR_ROOT}/../tests/test_fsr.cpp")
    target_link_libraries(test_fsr PRIVATE outrun_fsr)
    add_test(NAME fsr_temporal COMMAND test_fsr)
    add_executable(test_fsr_names "${OR2_FSR_ROOT}/../tests/test_fsr_names.cpp")
    target_include_directories(test_fsr_names PRIVATE "${OR2_FSR_ROOT}")
    add_test(NAME fsr_names COMMAND test_fsr_names)
    if(NOT MSVC)
        add_executable(test_fsr_names16 "${OR2_FSR_ROOT}/../tests/test_fsr_names.cpp")
        target_include_directories(test_fsr_names16 PRIVATE "${OR2_FSR_ROOT}")
        target_compile_options(test_fsr_names16 PRIVATE -fshort-wchar)
        add_test(NAME fsr_names16 COMMAND test_fsr_names16)
    endif()
endif()
if(OR2_FSR_VULKAN)
    if(CMAKE_VERSION VERSION_LESS 3.20)
        message(FATAL_ERROR "The optional FSR Vulkan build requires CMake 3.20 or later")
    endif()
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    set(OR2_FSR_VULKAN_INCLUDE "" CACHE PATH "Optional Vulkan headers for a static console ICD")
    if(OR2_FSR_VULKAN_INCLUDE)
        add_library(outrun_fsr_vk_headers INTERFACE)
        target_include_directories(outrun_fsr_vk_headers INTERFACE "${OR2_FSR_VULKAN_INCLUDE}")
        set(fsr_vulkan_dependency outrun_fsr_vk_headers)
    else()
        find_package(Vulkan REQUIRED)
        set(fsr_vulkan_dependency Vulkan::Vulkan)
    endif()
    find_program(OR2_FSR_GLSLANG glslangValidator REQUIRED)
    find_program(OR2_FSR_SPIRV_VAL spirv-val REQUIRED)
    if(NOT EXISTS "${OR2_FSR_SDK_ROOT}/sdk/src/components/fsr3upscaler/ffx_fsr3upscaler.cpp")
        message(FATAL_ERROR "Fetch SDK sources first: tools/fetch_fsr_sources.py --version 3.1 --output work/deps/fsr/3.1")
    endif()
    set(generated "${CMAKE_CURRENT_BINARY_DIR}/generated/fsr31_blobs.cpp")
    # AMD's opaque context is sized for Windows' 16-bit wchar_t. Allocate
    # enough storage when compiling the complete source with 32-bit wchar_t;
    # both sides use this header, never an incompatible prebuilt DLL.
    file(READ "${OR2_FSR_SDK_ROOT}/sdk/include/FidelityFX/host/ffx_fsr3upscaler.h" context_header)
    string(REPLACE "#define FFX_FSR3UPSCALER_CONTEXT_SIZE (FFX_SDK_DEFAULT_CONTEXT_SIZE)"
        "#define FFX_FSR3UPSCALER_CONTEXT_SIZE (FFX_SDK_DEFAULT_CONTEXT_SIZE * (sizeof(wchar_t) > 2 ? 2 : 1))"
        context_header "${context_header}")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated/include/FidelityFX/host")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/generated/include/FidelityFX/host/ffx_fsr3upscaler.h" "${context_header}")
    file(READ "${OR2_FSR_SDK_ROOT}/sdk/src/backends/vk/ffx_vk.cpp" backend_source)
    # Share the caller's persistent compute cache, scoped to this device.
    file(READ "${OR2_FSR_SDK_ROOT}/sdk/include/FidelityFX/host/backends/vk/ffx_vk.h" vk_header)
    string(REPLACE "} VkDeviceContext;" "    VkPipelineCache vkPipelineCache;\n} VkDeviceContext;" vk_header "${vk_header}")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated/include/FidelityFX/host/backends/vk")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/generated/include/FidelityFX/host/backends/vk/ffx_vk.h" "${vk_header}")
    string(REPLACE "typedef struct BackendContext_VK {" "typedef struct BackendContext_VK {\n    VkPipelineCache pipelineCache;" backend_source "${backend_source}")
    string(REPLACE "backendContext->device = vkDeviceContext->vkDevice;" "backendContext->device = vkDeviceContext->vkDevice;\n            backendContext->pipelineCache = vkDeviceContext->vkPipelineCache;" backend_source "${backend_source}")
    string(REPLACE "vkCreateComputePipelines(backendContext->device, nullptr," "vkCreateComputePipelines(backendContext->device, backendContext->pipelineCache," backend_source "${backend_source}")
    # The SDK declares six descriptor types but passed only five, omitting
    # storage buffers used by the interpolation counter/pyramid passes.
    string(REPLACE "descriptorPoolCreateInfo.poolSizeCount = 5;" "descriptorPoolCreateInfo.poolSizeCount = _countof(poolSizes);" backend_source "${backend_source}")
    foreach(entry EnumerateDeviceExtensionProperties GetPhysicalDeviceFeatures GetPhysicalDeviceFeatures2 GetPhysicalDeviceProperties GetPhysicalDeviceProperties2 GetPhysicalDeviceMemoryProperties CreateBuffer CmdFillBuffer)
        string(REGEX REPLACE "([^a-zA-Z0-9_.])vk${entry}\\(" "\\1or2_ffx_vk::vk${entry}(" backend_source "${backend_source}")
    endforeach()
    string(REPLACE "= vkGetDeviceProcAddr;" "= or2_ffx_vk::vkGetDeviceProcAddr;" backend_source "${backend_source}")
    set(backend_source "#include \"ffx_vk_dispatch.hpp\"\n${backend_source}")
    # The shared adapter is an upscaler, not a replacement swapchain. An
    # unsupported frame-generation callback is explicitly absent.
    string(REPLACE "= ffxSetFrameGenerationConfigToSwapchainVK;" "= nullptr;" backend_source "${backend_source}")
    # FI prepare and interpolate unregister twice per real frame. Destroying
    # the NEXT view slot at unregister retires it one call too early for two
    # recordings in flight. Reclaim at its first actual registration, after
    # the caller has acquired/waited for the corresponding recording slot.
    string(REPLACE "    destroyDynamicViews(backendContext, effectContextId, effectContext.frameIndex);\n\n    return FFX_OK;"
        "    // Reclaimed on first registration in this slot.\n\n    return FFX_OK;" backend_source "${backend_source}")
    string(REPLACE "    FFX_ASSERT(effectContext.nextDynamicResource > effectContext.nextStaticResource);\n    outFfxResourceInternal->internalIndex = effectContext.nextDynamicResource--;"
        "    if (effectContext.nextDynamicResource == getDynamicResourcesStartIndex(effectContextId))\n        destroyDynamicViews(backendContext, effectContextId, effectContext.frameIndex);\n    FFX_ASSERT(effectContext.nextDynamicResource > effectContext.nextStaticResource);\n    outFfxResourceInternal->internalIndex = effectContext.nextDynamicResource--;"
        backend_source "${backend_source}")
    # Vulkan 1.1 promotes these entry points to core. Advertising a KHR
    # extension does not enable its alias on the caller's logical device.
    string(REPLACE "\"vkGetBufferMemoryRequirements2KHR\"" "\"vkGetBufferMemoryRequirements2\"" backend_source "${backend_source}")
    string(REPLACE "\"vkGetImageMemoryRequirements2KHR\"" "\"vkGetImageMemoryRequirements2\"" backend_source "${backend_source}")
    # The original packed scratch layout aligns arrays to 4 bytes. Linux's
    # EffectContext requires 32; reserve seven padding gaps and align each
    # mapped array. The adapter also allocates its scratch base at 64 bytes.
    string(REPLACE "pipelineArraySize + resourceArraySize + contextArraySize,"
        "pipelineArraySize + resourceArraySize + contextArraySize + 7 * 63,"
        backend_source "${backend_source}")
    foreach(field pGpuJobs pResourceViews pStagingRingBuffer pPipelineLayouts pResources pEffectContexts extensionProperties)
        string(REGEX MATCH "backendContext->${field} = [^;]+;" mapping "${backend_source}")
        if(NOT mapping)
            message(FATAL_ERROR "Pinned SDK scratch mapping changed: ${field}")
        endif()
        string(REPLACE "${mapping}"
            "pMem = reinterpret_cast<uint8_t*>((reinterpret_cast<uintptr_t>(pMem) + 63) & ~uintptr_t(63));\n        ${mapping}"
            backend_source "${backend_source}")
    endforeach()
    # Unified-memory devices (including consoles and software test devices)
    # may expose no invisible DEVICE_LOCAL heap. Prefer it when available,
    # but allow HOST_VISIBLE device-local memory instead of failing.
    string(REPLACE "(memProperties.memoryTypes[i].propertyFlags & requestedProperties))"
        "((memProperties.memoryTypes[i].propertyFlags & requestedProperties) == requestedProperties))"
        backend_source "${backend_source}")
    string(REPLACE "if (requestedProperties == VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT && (memProperties.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT))\n                continue;"
        "// Visible device-local memory is a valid fallback on UMA."
        backend_source "${backend_source}")
    string(REPLACE "outProperties = memProperties.memoryTypes[i].propertyFlags;"
        "outProperties = memProperties.memoryTypes[i].propertyFlags;\n            if (requestedProperties == VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT && !(outProperties & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT))\n                return bestCandidate;"
        backend_source "${backend_source}")
    # Use compiler-width names, without libc wide-string/codecvt calls. The
    # PS5 homebrew runtime can have a different wide-string ABI from clang.
    string(REPLACE "std::wstring_convert<std::codecvt_utf8<wchar_t>, wchar_t> converter;\n    wcscpy_s(outputBuffer, outputLen, converter.from_bytes(inputName).c_str());"
        "or2_ffx::from_utf8(inputName, outputBuffer, outputLen);" backend_source "${backend_source}")
    string(REPLACE "std::wstring_convert<std::codecvt_utf8<wchar_t>, wchar_t> converter;\n    strcpy_s(outputBuffer, outputLen, converter.to_bytes(inputName).c_str());"
        "or2_ffx::to_utf8(inputName, outputBuffer, outputLen);" backend_source "${backend_source}")
    set(backend_source "#include \"ffx_names.hpp\"\n${backend_source}")
    file(READ "${OR2_FSR_SDK_ROOT}/sdk/src/components/fsr3upscaler/ffx_fsr3upscaler.cpp" component_source)
    string(REPLACE "wcscmp(" "or2_ffx::compare(" component_source "${component_source}")
    foreach(binding "srvTextureBindingTable|srvTextureBindings[srvIndex]" "uavTextureBindingTable|uavTextureBindings[uavIndex]" "constantBufferBindingTable|constantBufferBindings[cbIndex]")
        string(REPLACE "|" ";" binding_parts "${binding}")
        list(GET binding_parts 0 table)
        list(GET binding_parts 1 field)
        string(REPLACE "if (mapIndex == _countof(${table}))\n            return FFX_ERROR_INVALID_ARGUMENT;"
            "if (mapIndex == _countof(${table})) { char name[256]{}; or2_ffx::to_utf8(inoutPipeline->${field}.name,name,sizeof(name)); std::fprintf(stderr,\"FSR unmapped ${table} binding: %s\\n\",name); return FFX_ERROR_INVALID_ARGUMENT; }"
            component_source "${component_source}")
    endforeach()
    # A failed activation must release resources/pipelines already created.
    string(REPLACE "static FfxErrorCode fsr3upscalerCreate(" "static FfxErrorCode fsr3upscalerRelease(FfxFsr3UpscalerContext_Private*);\nstatic FfxErrorCode fsr3upscalerCreate(" component_source "${component_source}")
    string(REPLACE "    // call out for device caps." "    struct CreateGuard { FfxFsr3UpscalerContext_Private* context; ~CreateGuard(){if(context)fsr3upscalerRelease(context);} } guard{context};\n    // call out for device caps." component_source "${component_source}")
    string(REPLACE "    return FFX_OK;\n}\n\nstatic FfxErrorCode fsr3upscalerRelease"
        "    guard.context = nullptr;\n    return FFX_OK;\n}\n\nstatic FfxErrorCode fsr3upscalerRelease" component_source "${component_source}")
    set(component_source "#include \"ffx_names.hpp\"\n#include <cstdio>\n${component_source}")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/generated/ffx_fsr3upscaler.cpp" "${component_source}")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/generated/ffx_vk_upscaling.cpp" "${backend_source}")
    file(GLOB_RECURSE shader_dependencies CONFIGURE_DEPENDS "${OR2_FSR_SDK_ROOT}/sdk/include/FidelityFX/gpu/*"
        "${OR2_FSR_SDK_ROOT}/sdk/src/backends/vk/shaders/fsr3upscaler/*")
    add_custom_command(OUTPUT "${generated}"
        COMMAND "${Python3_EXECUTABLE}" "${OR2_FSR_ROOT}/../tools/compile_fsr31_shaders.py"
            --sdk "${OR2_FSR_SDK_ROOT}" --output "${generated}"
            --compiler "${OR2_FSR_GLSLANG}" --validator "${OR2_FSR_SPIRV_VAL}"
        DEPENDS "${OR2_FSR_ROOT}/../tools/compile_fsr31_shaders.py" ${shader_dependencies}
        VERBATIM)
    add_library(outrun_fsr31_vulkan STATIC ../fsr_vulkan.cpp "${generated}"
        "${CMAKE_CURRENT_BINARY_DIR}/generated/ffx_fsr3upscaler.cpp"
        "${CMAKE_CURRENT_BINARY_DIR}/generated/ffx_vk_upscaling.cpp"
        "${OR2_FSR_SDK_ROOT}/sdk/src/shared/ffx_assert.cpp"
        "${OR2_FSR_SDK_ROOT}/sdk/src/shared/ffx_message.cpp"
        "${OR2_FSR_SDK_ROOT}/sdk/src/shared/ffx_breadcrumbs_list.cpp"
        "${OR2_FSR_SDK_ROOT}/sdk/src/shared/ffx_object_management.cpp")
    target_link_libraries(outrun_fsr31_vulkan PUBLIC outrun_fsr ${fsr_vulkan_dependency})
    target_compile_definitions(outrun_fsr31_vulkan PRIVATE OR2_FSR_VULKAN=1)
    target_include_directories(outrun_fsr31_vulkan PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated/include" "${CMAKE_CURRENT_SOURCE_DIR}"
        "${OR2_FSR_SDK_ROOT}/sdk/include" "${OR2_FSR_SDK_ROOT}/sdk/src/shared"
        "${OR2_FSR_SDK_ROOT}/sdk/src/components/fsr3upscaler")
    if(NOT MSVC)
        target_compile_options(outrun_fsr31_vulkan PRIVATE -ffunction-sections -fdata-sections -include "${CMAKE_CURRENT_SOURCE_DIR}/ffx_portability.hpp")
        # The SDK backend contains unrelated frame-generation swapchain APIs.
        # Keep only the upscaler call graph rather than linking those APIs.
        target_link_options(outrun_fsr31_vulkan INTERFACE -Wl,--gc-sections)
    endif()
    option(OR2_FSR4_VULKAN "Build archived AMD FSR 4 INT8 Vulkan adapter" OFF)
    if(OR2_FSR4_VULKAN)
        set(OR2_FSR4_ROOT "${OR2_FSR_ROOT}/../work/deps/fsr/4" CACHE PATH "Pinned FSR 4 INT8 source directory")
        set(OR2_FSR_DXC "${OR2_FSR_ROOT}/../work/deps/fsr/dxc/bin/dxc" CACHE FILEPATH "DXC with SPIR-V support")
        find_program(OR2_FSR_SPIRV_DIS spirv-dis REQUIRED)
        if(NOT EXISTS "${OR2_FSR4_ROOT}/Kits/FidelityFX/upscalers/fsr4/include/gpu/fsr4/pre_common.hlsli" OR NOT EXISTS "${OR2_FSR_DXC}")
            message(FATAL_ERROR "FSR 4 requires tools/fetch_fsr_sources.py --version 4 --output work/deps/fsr/4 and a SPIR-V capable DXC; set OR2_FSR_DXC")
        endif()
        set(fsr4_generated "${CMAKE_CURRENT_BINARY_DIR}/generated/fsr4_blobs.cpp")
        file(GLOB_RECURSE fsr4_dependencies CONFIGURE_DEPENDS "${OR2_FSR4_ROOT}/Kits/FidelityFX/upscalers/fsr4/*")
        add_custom_command(OUTPUT "${fsr4_generated}"
            COMMAND "${Python3_EXECUTABLE}" "${OR2_FSR_ROOT}/../tools/compile_fsr4_shaders.py"
                --sources "${OR2_FSR4_ROOT}" --sdk31 "${OR2_FSR_SDK_ROOT}" --output "${fsr4_generated}"
                --dxc "${OR2_FSR_DXC}" --validator "${OR2_FSR_SPIRV_VAL}" --disassembler "${OR2_FSR_SPIRV_DIS}" --glslang "${OR2_FSR_GLSLANG}"
            DEPENDS "${OR2_FSR_ROOT}/../tools/compile_fsr4_shaders.py" "${CMAKE_CURRENT_SOURCE_DIR}/fsr4_rcas.comp" "${CMAKE_CURRENT_SOURCE_DIR}/packed_int8_dot.hlsli" ${fsr4_dependencies}
            VERBATIM)
        add_library(outrun_fsr4_vulkan STATIC ../fsr4_vulkan.cpp "${fsr4_generated}")
        target_compile_definitions(outrun_fsr4_vulkan PRIVATE OR2_FSR4_VULKAN=1)
        target_link_libraries(outrun_fsr4_vulkan PUBLIC outrun_fsr ${fsr_vulkan_dependency})
        # Existing Vulkan ports obtain both implementations through this target.
        target_link_libraries(outrun_fsr31_vulkan PUBLIC outrun_fsr4_vulkan)
        target_compile_definitions(outrun_fsr31_vulkan INTERFACE OR2_FSR4_VULKAN=1)
    endif()
    option(OR2_FSR_FRAMEGEN "Build AMD analytical Vulkan frame generation" ON)
    if(OR2_FSR_FRAMEGEN)
        set(fg_generated "${CMAKE_CURRENT_BINARY_DIR}/generated/frame_generation_blobs.cpp")
        file(GLOB_RECURSE fg_dependencies CONFIGURE_DEPENDS "${OR2_FSR_SDK_ROOT}/sdk/include/FidelityFX/gpu/frameinterpolation/*"
            "${OR2_FSR_SDK_ROOT}/sdk/include/FidelityFX/gpu/opticalflow/*" "${OR2_FSR_SDK_ROOT}/sdk/src/backends/vk/shaders/frameinterpolation/*"
            "${OR2_FSR_SDK_ROOT}/sdk/src/backends/vk/shaders/opticalflow/*")
        add_custom_command(OUTPUT "${fg_generated}"
            COMMAND "${Python3_EXECUTABLE}" "${OR2_FSR_ROOT}/../tools/compile_fsr_fg_shaders.py"
                --sdk "${OR2_FSR_SDK_ROOT}" --output "${fg_generated}" --compiler "${OR2_FSR_GLSLANG}" --validator "${OR2_FSR_SPIRV_VAL}"
            DEPENDS "${OR2_FSR_ROOT}/../tools/compile_fsr_fg_shaders.py" "${OR2_FSR_ROOT}/../tools/compile_fsr31_shaders.py" ${fg_dependencies} VERBATIM)
        foreach(effect frameinterpolation opticalflow)
            file(READ "${OR2_FSR_SDK_ROOT}/sdk/src/components/${effect}/ffx_${effect}.cpp" fg_component)
            string(REPLACE "wcscmp(" "or2_ffx::compare(" fg_component "${fg_component}")
            # Initial portable profile uses FP32 and normal subgroup width.
            string(REPLACE "= capabilities.fp16Supported;" "= false;" fg_component "${fg_component}")
            string(REPLACE "= haveShaderModel66;" "= false;" fg_component "${fg_component}")
            if(effect STREQUAL "frameinterpolation")
                set(fg_private FfxFrameInterpolationContext_Private)
                set(fg_guard_anchor "    // call out for device caps.")
            else()
                set(fg_private FfxOpticalflowContext_Private)
                set(fg_guard_anchor "    errorCode = context->contextDescription.backendInterface.fpGetDeviceCapabilities")
            endif()
            string(REPLACE "static FfxErrorCode ${effect}Create(" "static FfxErrorCode ${effect}Release(${fg_private}*);\nstatic FfxErrorCode ${effect}Create(" fg_component "${fg_component}")
            string(REPLACE "${fg_guard_anchor}" "    struct CreateGuard { ${fg_private}* context; ~CreateGuard(){if(context)${effect}Release(context);} } guard{context};\n${fg_guard_anchor}" fg_component "${fg_component}")
            string(REPLACE "    return FFX_OK;\n}\n\nstatic FfxErrorCode ${effect}Release" "    guard.context = nullptr;\n    return FFX_OK;\n}\n\nstatic FfxErrorCode ${effect}Release" fg_component "${fg_component}")
            set(fg_component "#include \"ffx_names.hpp\"\n${fg_component}")
            file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/generated/ffx_${effect}.cpp" "${fg_component}")
            file(READ "${OR2_FSR_SDK_ROOT}/sdk/include/FidelityFX/host/ffx_${effect}.h" fg_header)
            string(REGEX REPLACE "(#define FFX_[A-Z]+_CONTEXT_SIZE) ([^\n]+)" "\\1 (\\2 * (sizeof(wchar_t) > 2 ? 2 : 1))" fg_header "${fg_header}")
            file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/generated/include/FidelityFX/host/ffx_${effect}.h" "${fg_header}")
            target_sources(outrun_fsr31_vulkan PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated/ffx_${effect}.cpp")
            target_include_directories(outrun_fsr31_vulkan PRIVATE "${OR2_FSR_SDK_ROOT}/sdk/src/components/${effect}")
        endforeach()
        target_sources(outrun_fsr31_vulkan PRIVATE ../frame_generation_vulkan.cpp "${fg_generated}")
        target_compile_definitions(outrun_fsr31_vulkan PUBLIC OR2_FSR_FRAMEGEN=1)
        if(OR2_PS5_HOST_TEST)
            target_compile_definitions(outrun_fsr31_vulkan PUBLIC OR2_FSR_DEBUG_RESOURCES=1)
        endif()
    endif()
    if(OR2_FSR_TESTS)
        add_executable(test_fsr_vulkan "${OR2_FSR_ROOT}/../tests/test_fsr_vulkan.cpp")
        target_link_libraries(test_fsr_vulkan PRIVATE outrun_fsr31_vulkan)
        add_test(NAME fsr31_gpu COMMAND test_fsr_vulkan)
        set_tests_properties(fsr31_gpu PROPERTIES TIMEOUT 60)
    endif()
endif()
