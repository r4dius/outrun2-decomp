#pragma once
#include <cstdint>
#include <string>
#include <utility>
#include <vector>
#include "platform/gameplay_diagnostics.hpp"

namespace outrun::enhancements {
// The visible inspector owns D-pad navigation. Steering and pedals remain with the game.
std::uint64_t gameplay_debug_input(unsigned mode, std::uint64_t held, std::uint64_t down);
bool gameplay_debug_take_info_toggle();
bool gameplay_debug_visible();
void gameplay_debug_show(bool);
const std::vector<std::pair<std::string, std::uint32_t>>& gameplay_debug_rows();
}
