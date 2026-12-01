#pragma once
#include "enhancements/fsr_vulkan.hpp"
#include <array>
namespace outrun::enhancements {
struct FrameGenerationCamera {
    std::array<float,3> position{},up{0,1,0},right{1,0,0},forward{0,0,1};
};
// AMD analytical optical flow + frame interpolation. Records the midpoint
// between the preceding and current real frames, before UI composition.
// Same layout, lifetime and command recording contract as the FSR adapters.
class FrameGenerationVulkan {
public:
    explicit FrameGenerationVulkan(FsrVulkanDevice);
    ~FrameGenerationVulkan();
    FrameGenerationVulkan(const FrameGenerationVulkan&)=delete;
    FrameGenerationVulkan& operator=(const FrameGenerationVulkan&)=delete;
    bool configure(Resolution render,Resolution output,std::string&);
    bool dispatch(VkCommandBuffer,const FsrPreparedFrame&,const FsrVulkanInputs&,
                  const FrameGenerationCamera&,bool& has_midpoint,std::string&);
#ifdef OR2_FSR_DEBUG_RESOURCES
    struct DebugImage {FsrVulkanImage image;VkImageLayout layout;const char* name;};
    std::array<DebugImage,8> debug_images()const;
#endif
private:
    struct Impl;std::unique_ptr<Impl> impl_;
};
}
