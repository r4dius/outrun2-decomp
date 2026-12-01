#pragma once
#include <vulkan/vulkan.h>
// The SDK's direct entry points use the caller's dispatch, including a static
// console ICD. No desktop Vulkan loader is required by the SDK implementation.
namespace or2_ffx_vk {
#define OR2_FFX_INSTANCE(X) X(EnumerateDeviceExtensionProperties) X(GetPhysicalDeviceFeatures) X(GetPhysicalDeviceFeatures2) X(GetPhysicalDeviceProperties) X(GetPhysicalDeviceProperties2) X(GetPhysicalDeviceMemoryProperties)
#define OR2_FFX_DEVICE(X) X(CreateBuffer) X(CmdFillBuffer)
#define OR2_FFX_DECLARE(name) inline PFN_vk##name vk##name{};
OR2_FFX_INSTANCE(OR2_FFX_DECLARE)
OR2_FFX_DEVICE(OR2_FFX_DECLARE)
OR2_FFX_DECLARE(GetDeviceProcAddr)
#undef OR2_FFX_DECLARE
inline bool initialize(VkInstance instance,VkDevice device,PFN_vkGetInstanceProcAddr ip,PFN_vkGetDeviceProcAddr dp){
    if(!instance||!device||!ip||!dp)return false;
    vkGetDeviceProcAddr=dp;
#define OR2_FFX_LOAD_I(name) vk##name=reinterpret_cast<PFN_vk##name>(ip(instance,"vk" #name));if(!vk##name)return false;
#define OR2_FFX_LOAD_D(name) vk##name=reinterpret_cast<PFN_vk##name>(dp(device,"vk" #name));if(!vk##name)return false;
    OR2_FFX_INSTANCE(OR2_FFX_LOAD_I)
    OR2_FFX_DEVICE(OR2_FFX_LOAD_D)
#undef OR2_FFX_LOAD_I
#undef OR2_FFX_LOAD_D
    return true;
}
}
