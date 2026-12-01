#pragma once
// Optional GPU adapter shared by Vulkan ports. Not compiled on other APIs.
#include "enhancements/fsr.hpp"
#include <vulkan/vulkan.h>
#include <memory>

namespace outrun::enhancements {
struct FsrVulkanDevice {
    VkDevice device{};
    VkPhysicalDevice physical{};
    PFN_vkGetDeviceProcAddr get_device_proc{};
    VkInstance instance{};
    PFN_vkGetInstanceProcAddr get_instance_proc{};
    // Optional caller-owned cache, retained for configure() and serialized
    // with other users by the caller. Never destroyed by the adapter.
    VkPipelineCache pipeline_cache{};
    // Optional required size for compute. The caller enables subgroupSizeControl
    // and verifies the stage, size and workgroup limits before supplying it.
    unsigned compute_subgroup_size{};
};
struct FsrVulkanImage {
    VkImage image{};
    VkFormat format{VK_FORMAT_UNDEFINED};
    Resolution size{};
};
struct FsrVulkanInputs {
    FsrVulkanImage colour,depth,motion,output,reactive,transparency;
};
// This adapter records on the caller's command buffer, without submitting or
// waiting. Inputs must be single-sampled and in SHADER_READ_ONLY_OPTIMAL;
// output must have STORAGE usage and GENERAL layout. They remain in those
// layouts after dispatch. Retain them until the frame fence signals.
// End render passes before dispatch; invalidate graphics bindings afterwards.
// The caller must wait for outstanding uses before configure()/destruction.
class Fsr31Vulkan {
public:
    explicit Fsr31Vulkan(FsrVulkanDevice);
    ~Fsr31Vulkan();
    Fsr31Vulkan(const Fsr31Vulkan&)=delete;
    Fsr31Vulkan& operator=(const Fsr31Vulkan&)=delete;
    bool configure(Resolution max_render,Resolution output,std::string& error);
    bool dispatch(VkCommandBuffer,const FsrPreparedFrame&,const FsrSettings&,const FsrVulkanInputs&,std::string& error);
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
