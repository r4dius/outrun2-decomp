#pragma once
#include <array>
#include <cstdint>
#include <string>
namespace outrun::platform {
struct PcRenderLightNativeStats {
    std::uint64_t flushes{},attempts{},accepted{},fallbacks{},unavailable_flushes{};
};
// Initial support is the Switch AArch64 rendering producer. These operations
// never change camera/physics/culling, source matrices or non-light constants.
bool pc_render_light_native_supported() noexcept;
bool pc_render_light_native(const std::array<float,3>& direction,
    const std::array<float,16>& inverse,std::array<float,3>& output) noexcept;
// Called only after a requested-On serial Flush. Counters have the same producer
// ownership as the renderer; inspect them after the ordinary frame fence.
void pc_render_light_native_observe(bool available,std::uint64_t attempts,
    std::uint64_t accepted,std::uint64_t fallbacks) noexcept;
const PcRenderLightNativeStats& pc_render_light_native_stats() noexcept;
std::string pc_render_light_native_report();
}
