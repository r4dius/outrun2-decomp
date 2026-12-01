#pragma once
// Conservative final-module usage. Unknown or mismatched code is fully live.
#ifdef __SWITCH__
#include <array>
#include <cstdint>
#include <deko3d.h>
#include "platform/structural_cpu_trials.hpp"
namespace outrun::switch_runtime {
using platform::g_pixel_uniform_usage;
inline constexpr unsigned PixelUniformSlots=11u;
inline constexpr std::uint16_t PixelUniformUnknown=0xffffu;
struct PixelUniformUsage {std::uint8_t constants{255};bool tail{true},known{};};
struct PixelUniformSlot {
    std::uint32_t offset{},bytes{},loads{};
    mutable bool checked{};
    mutable DkMemBlock checked_block{};
    mutable PixelUniformUsage usage;
    void record(std::uint32_t at,std::uint32_t length)noexcept{
        if(loads!=~0u)++loads;
        offset=at;bytes=length;checked=false;checked_block=nullptr;usage={};
    }
};
struct PixelUniformStats {std::uint64_t queries{},hashes{},verified{},mismatches{},unknown{},accepted{};
    std::uint64_t used_refreshes{},used_pc7_refreshes{},full_refreshes{};};
// Worker-owned cumulative events. Read snapshots only after the relay fence.
inline PixelUniformStats pixel_uniform_stats;
PixelUniformStats pixel_uniform_usage_stats()noexcept;
int pixel_uniform_slot(std::uint32_t spec,std::uint32_t key)noexcept;
PixelUniformUsage pixel_uniform_usage(const PixelUniformSlot*,DkMemBlock,
    const std::array<PixelUniformSlot,PixelUniformSlots>&)noexcept;
}
#endif
