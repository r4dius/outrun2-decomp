#pragma once
// NVIDIA DLSS super resolution for the Vulkan ports (NGX; the DLSS SDK is
// fetched by tools/fetch_dlss_sdk.py, never committed). Same contract as
// Fsr31Vulkan (fsr_vulkan.hpp): records on the caller's command buffer;
// inputs in SHADER_READ_ONLY_OPTIMAL, output (STORAGE usage) in GENERAL.
// The device must have NGX's extensions (vulkan::Context::dlss_extensions).
#include "enhancements/fsr_vulkan.hpp"
#include <array>
#include <memory>
#include <string>
namespace outrun::enhancements {
// The camera of a frame for DLSS Frame Generation: the view (D3D row-vector convention, world to
// view, no jitter) and the projection's parameters; the adapter keeps the previous frame's.
struct DlssGenerationCamera {
    std::array<float,16> view{};
    float near_z{0.1f},far_z{1000.f},vertical_fov{1.f},aspect{16.f/9.f};
};
class DlssVulkan {
public:
    explicit DlssVulkan(FsrVulkanDevice);
    ~DlssVulkan();
    DlssVulkan(const DlssVulkan&)=delete;
    DlssVulkan& operator=(const DlssVulkan&)=delete;
    // True when NGX reports super sampling on this device (initialises NGX once).
    static bool available(const FsrVulkanDevice&);
    bool configure(Resolution render,Resolution output,FsrQuality,std::string& error);
    // Creates the NGX feature for `quality` now (on the caller's command buffer), so the first
    // dispatch builds nothing; a later dispatch with another quality recreates it.
    bool prepare(VkCommandBuffer,FsrQuality,std::string& error);
    bool dispatch(VkCommandBuffer,const FsrPreparedFrame&,const FsrSettings&,const FsrVulkanInputs&,std::string& error);
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
// NVIDIA DLSS Frame Generation (NGX, nvngx_dlssg.dll / libnvidia-ngx-dlssg.so next to the
// program): the frames between two rendered ones, from the scene before its HUD (output
// size), its depth and motion (render size). Same recording contract as DlssVulkan; each
// generated frame's output must have STORAGE usage and GENERAL layout.
class DlssFrameGenerationVulkan {
public:
    explicit DlssFrameGenerationVulkan(FsrVulkanDevice);
    ~DlssFrameGenerationVulkan();
    DlssFrameGenerationVulkan(const DlssFrameGenerationVulkan&)=delete;
    DlssFrameGenerationVulkan& operator=(const DlssFrameGenerationVulkan&)=delete;
    // The largest factor this device generates: 0 (unavailable), 2 (one frame between two
    // rendered), 3 or 4 (multi frame generation); initialises NGX once.
    static unsigned max_factor(const FsrVulkanDevice&);
    bool configure(Resolution render,Resolution output,VkFormat backbuffer,std::string& error);
    // Creates the NGX feature now (on the caller's command buffer): no build at the first dispatch.
    bool prepare(VkCommandBuffer,std::string& error);
    // Frame `index` (1 .. factor-1) of the factor-1 frames between the previous rendered frame and
    // this one, into `output`. `scene` is the HUD-less picture at output size.
    bool dispatch(VkCommandBuffer,const FsrPreparedFrame&,const DlssGenerationCamera&,const FsrVulkanImage& scene,
                  const FsrVulkanImage& depth,const FsrVulkanImage& motion,const FsrVulkanImage& output,
                  unsigned factor,unsigned index,std::string& error);
    // The camera history moves on after the frame's last dispatch.
    void next_frame(const DlssGenerationCamera&);
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
