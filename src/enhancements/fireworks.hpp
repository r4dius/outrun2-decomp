#pragma once
// Port enhancement fireworks_fix (tweaks.hpp): the Metropolis fireworks. DispStage (44DF80) draws
// stage object 630001 at 44E179 (Metropolis, 44FF10 set) with no node list, so 405360 draws its
// node 0, which is not the fireworks. Drawn instead: object 1A000A with the node list the stage
// uses for its objects behind the camera (given to 405360 through node_lists.hpp). The object and
// the list are from OutRun2006Tweaks v0.6.1 (commit 08e5efb,
// https://github.com/emoose/OutRun2006Tweaks, Copyright (c) 2023 emoose, MIT licence: see
// THIRD_PARTY_NOTICES.md), FixParticleRendering.
#include <cstdint>

namespace outrun::enhancements {
constexpr std::uint32_t FireworksObject=0x1a000au;
inline constexpr std::uint16_t FireworksNodes[]={0,4,5,6,7,0xb,0xc,0xd,0xe,0x12,0x13,0x14,0x15,0x1a,0x1b,0x1f,0x20,0x21,0xffff};
}
