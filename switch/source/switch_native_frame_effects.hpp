#pragma once
#ifdef __SWITCH__
#include "switch_typed_frame.hpp"
#include <array>
#include <string>

namespace outrun::switch_runtime {

class SwitchNativeFrameEffects {
public:
    bool initialize(DkDevice device,std::string& error);
    void shutdown(); // the presenter has waited for the queue
    void invalidate_sources();
    bool capture(const SwitchTypedFrame::Context&,const DkImage* destination,std::uint32_t width,std::uint32_t height,
                 std::uint32_t intermediate_width,std::uint32_t intermediate_height,const float* region);
    // box: the frame pixels the smoke covers (null: the whole frame); the depth copy and the composite stay inside it.
    bool open_smoke(const SwitchTypedFrame::Context&,bool depth_test,const DkScissor* box,std::uint32_t& width,std::uint32_t& height);
    void close_smoke(const SwitchTypedFrame::Context&);

private:
    bool create_smoke_images();
    DkGpuAddr bind_source(const SwitchTypedFrame::Context&);

    struct Source {
        const DkImage* colour{};
        const DkImage* depth{};
        std::uint64_t serial{};
        bool smoke{};
    };
    std::array<std::array<Source,2>,SwitchTypedFrame::Slots> sources_{};
    DkDevice device_{};
    DkMemBlock code_{},data_{},smoke_memory_{};
    DkShader triangle_{},smoke_composite_{},smoke_depth_{},glow_capture_{};
    DkImage smoke_colour_{},smoke_depth_image_{};
    DkGpuAddr smoke_uniform_{};DkScissor smoke_box_{};bool smoke_box_set_{};
    bool glow_available_{};
};

}
#endif
