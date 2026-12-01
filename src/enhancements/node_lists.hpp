#pragma once
// Node lists the port enhancements give 405360 (fireworks_fix, draw_distance). DispStage (44DF80)
// passes each stage object's node list (u16, FFFF-terminated) as an address in the stage data,
// read when the queued draw runs (race_area_runtime); a list made by an enhancement lives here
// instead, under an address above any 32-bit user address, until RingSize later lists replace it.
#include "enhancements/config.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace outrun::enhancements {
constexpr std::uint32_t NodeListBase=0xfe000000u;
constexpr std::size_t NodeListRingSize=4096;
inline bool is_node_list_address(std::uint32_t a){return a>=NodeListBase;}
// Stores `nodes` (FFFF appended when missing) and returns its address.
std::uint32_t node_list_add(const std::uint16_t* nodes,std::size_t count);
// The list of an address node_list_add returned; nullptr once RingSize later lists replaced it.
const std::vector<std::uint16_t>* node_list_find(std::uint32_t address);
#if !OR2_ENHANCEMENTS
inline std::uint32_t node_list_add(const std::uint16_t*,std::size_t){return 0u;}
inline const std::vector<std::uint16_t>* node_list_find(std::uint32_t){return nullptr;}
#endif
}
