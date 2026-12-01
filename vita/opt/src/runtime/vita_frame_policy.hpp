#pragma once
#include <algorithm>
#include <cstdint>
namespace outrun::runtime {
// PSP BOOT.BIN 0x0084C8..0x0084DC: at most three elapsed 60 Hz updates before
// drawing again. Healthy 30 fps still runs two updates. Excess wall-clock debt
// after a blocking load is discarded, rather than compounded every frame.
// Keep this boundary opaque to LTO: exposing the constant trip count can
// duplicate the very large update body during whole-program optimization.
#if defined(__GNUC__) && !defined(__clang__)
__attribute__((noipa))
#elif defined(__clang__)
__attribute__((noinline))
#endif
inline std::uint32_t vita_simulation_updates(std::uint32_t elapsed){return std::min(elapsed,3u);}
}
