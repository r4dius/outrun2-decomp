#pragma once
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>

// Shared Vulkan back end of the D3D9 device (ps5/ and linux/). The PS5
// (OR2_PS5_PAYLOAD) links a static RADV ICD and presents through
// VK_KHR_display; the desktop ports (OR2_VK_WINDOW) present to the game window
// they give Context::set_window (SDL2 on Linux, Win32 on Windows) through the
// system loader; without either, images stay off screen
// (checks). Every platform uses the same explicit dispatch path.
#define OR2_VK_INSTANCE(X) \
 X(DestroyInstance) X(EnumeratePhysicalDevices) X(GetPhysicalDeviceProperties) \
 X(GetPhysicalDeviceFeatures) X(GetPhysicalDeviceFeatures2) X(GetPhysicalDeviceMemoryProperties) \
 X(GetPhysicalDeviceQueueFamilyProperties) X(GetPhysicalDeviceFormatProperties) \
 X(EnumerateDeviceExtensionProperties) X(CreateDevice) X(GetDeviceProcAddr)
#define OR2_VK_SURFACE(X) \
 X(DestroySurfaceKHR) X(GetPhysicalDeviceSurfaceSupportKHR) X(GetPhysicalDeviceSurfaceCapabilitiesKHR) \
 X(GetPhysicalDeviceSurfaceFormatsKHR) X(GetPhysicalDeviceSurfacePresentModesKHR)
#define OR2_VK_DISPLAY(X) \
 X(GetPhysicalDeviceDisplayPropertiesKHR) X(GetPhysicalDeviceDisplayPlanePropertiesKHR) \
 X(GetDisplayPlaneSupportedDisplaysKHR) X(GetDisplayModePropertiesKHR) \
 X(GetDisplayPlaneCapabilitiesKHR) X(CreateDisplayPlaneSurfaceKHR) OR2_VK_SURFACE(X)
#define OR2_VK_DEVICE(X) \
 X(DestroyDevice) X(GetDeviceQueue) X(DeviceWaitIdle) X(QueueSubmit) X(QueueWaitIdle) \
 X(CreateCommandPool) X(DestroyCommandPool) X(ResetCommandPool) X(AllocateCommandBuffers) \
 X(BeginCommandBuffer) X(EndCommandBuffer) X(CreateFence) X(DestroyFence) X(WaitForFences) X(ResetFences) X(GetFenceStatus) \
 X(CreateBuffer) X(DestroyBuffer) X(GetBufferMemoryRequirements) X(AllocateMemory) X(FreeMemory) \
 X(BindBufferMemory) X(MapMemory) X(UnmapMemory) X(CreateImage) X(DestroyImage) \
 X(GetImageMemoryRequirements) X(BindImageMemory) X(CreateImageView) X(DestroyImageView) \
 X(CreateSampler) X(DestroySampler) X(CreateDescriptorSetLayout) X(DestroyDescriptorSetLayout) \
 X(CreateDescriptorPool) X(DestroyDescriptorPool) X(ResetDescriptorPool) X(AllocateDescriptorSets) \
 X(UpdateDescriptorSets) X(CreatePipelineLayout) X(DestroyPipelineLayout) \
 X(CreateShaderModule) X(DestroyShaderModule) X(CreateGraphicsPipelines) X(DestroyPipeline) \
 X(CreatePipelineCache) X(DestroyPipelineCache) X(GetPipelineCacheData) \
 X(CreateRenderPass) X(DestroyRenderPass) X(CreateFramebuffer) X(DestroyFramebuffer) \
 X(CmdPipelineBarrier) X(CmdCopyBufferToImage) X(CmdCopyImageToBuffer) X(CmdCopyImage) X(CmdBlitImage) X(CmdResolveImage) \
 X(CmdBeginRenderPass) X(CmdExecuteCommands) X(CmdEndRenderPass) X(CmdClearAttachments) X(CmdBindPipeline) \
 X(CmdBindDescriptorSets) X(CmdBindVertexBuffers) X(CmdSetViewport) X(CmdSetScissor) \
 X(CmdSetDepthBias) X(CmdSetBlendConstants) X(CmdSetStencilReference) X(CmdDraw) X(CmdBindIndexBuffer) X(CmdDrawIndexed) \
 X(CreateQueryPool) X(DestroyQueryPool) X(GetQueryPoolResults) X(CmdResetQueryPool) \
 X(CmdWriteTimestamp) X(CmdBeginQuery) X(CmdEndQuery)
#define OR2_VK_SWAPCHAIN(X) \
 X(CreateSwapchainKHR) X(DestroySwapchainKHR) X(GetSwapchainImagesKHR) X(AcquireNextImageKHR) \
 X(QueuePresentKHR) X(CreateSemaphore) X(DestroySemaphore)
namespace outrun::render::vulkan {
#define OR2_VK_DECLARE(name) inline PFN_vk##name vk##name{};
OR2_VK_DECLARE(CreateInstance)
OR2_VK_INSTANCE(OR2_VK_DECLARE)
OR2_VK_DISPLAY(OR2_VK_DECLARE)
OR2_VK_DEVICE(OR2_VK_DECLARE)
OR2_VK_SWAPCHAIN(OR2_VK_DECLARE)
#undef OR2_VK_DECLARE
PFN_vkVoidFunction VKAPI_CALL get_instance_proc_addr(VkInstance,const char*);
void load_global();
void load_instance(VkInstance instance, bool display);
void load_device(VkDevice device, bool display);
void require(VkResult result, const char* operation);
// Switches: OR2_VK_<name> (VK_CACHE: OR2_VK_CACHE), or the PS5 port's OR2_PS5_<name>.
const char* env(const char* name);
}
