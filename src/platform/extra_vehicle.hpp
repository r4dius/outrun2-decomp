#pragma once
#include <cstdint>
#include <array>
namespace outrun::platform {
// Port-owned optional entry. 30 remains the original loader's empty sentinel.
inline constexpr unsigned ScudF40Model=31u,ScudF40BaseModel=8u,ScudF40Resource=0x222u;
inline constexpr unsigned ScudF40MenuIndex=30u;
inline constexpr const char* ScudF40Path="extra/scud_f40_gte_pmt.sz";
inline constexpr const char* ScudF40Name="F40 GTE SCUD RACE";
#include "platform/scud_f40_fit.inc"
inline constexpr unsigned vehicle_physics_model(unsigned model){return model==ScudF40Model?ScudF40BaseModel:model;}
inline constexpr std::uint32_t extra_vehicle_object(std::uint32_t object,unsigned resource){
    return resource&&(object>>16)==9u?(resource<<16)|(object&0xffffu):object;
}
}
