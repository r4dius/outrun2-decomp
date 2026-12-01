#pragma once
// The C2C championship's request manager 7F9460 (game variant 5, "Clarissa's requests"): native
// ports of its methods over the PC memory of the traffic module (race_traffic_runtime.cpp maps
// its block 7F9460..800AF8, its heap and its .bss cells). Calls it does not own go through the
// context's service (the traffic runtime: native services, or the translated originals).
#include "platform/race_area.hpp"
#include <cstdint>
namespace outrun::platform {
// True when `pc` (a manager method, ECX = 7F9460, or one of its 46C2xx wrappers) has a native
// port here; `eax` is its result.
bool race_requests_native(PcRaceContext&,const PcRaceCall&,std::uint32_t& eax);
}
