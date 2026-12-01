#pragma once
#include "enhancements/fsr_vulkan.hpp"
namespace outrun::enhancements {
// Archived AMD FSR 4 INT8 Quality model, with FP16 arithmetic. The caller must
// enable shaderFloat16, shaderInt8, shaderInt16 and shaderIntegerDotProduct on its device.
// Uses the same command/layout/lifetime contract as Fsr31Vulkan. Colour is
// nonlinear LDR; the Quality weights are shared by the scale modes.
// Optional sampled timestamps, in a caller-owned reset query pool. Reserve
// 30 queries; read them only after the command buffer's fence retires.
struct Fsr4PassTiming {VkQueryPool pool{};unsigned first_query{};};
class Fsr4Vulkan {
public:
    explicit Fsr4Vulkan(FsrVulkanDevice);
    ~Fsr4Vulkan();
    Fsr4Vulkan(const Fsr4Vulkan&)=delete;
    Fsr4Vulkan& operator=(const Fsr4Vulkan&)=delete;
    bool configure(Resolution max_render,Resolution output,std::string& error);
    bool dispatch(VkCommandBuffer,const FsrPreparedFrame&,const FsrSettings&,const FsrVulkanInputs&,std::string& error,Fsr4PassTiming timing={});
private:
    struct Impl;std::unique_ptr<Impl> impl_;
};
}
