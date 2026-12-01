#pragma once
#include <cstdint>

namespace outrun::platform {
// The FFP shader clamps alpha before its rounded 8-bit comparison. These
// endpoint tests therefore cannot reject any fragment, just like ALWAYS.
inline bool ffp_alpha_test_can_reject(bool enabled,std::uint32_t function,std::uint32_t reference){
    reference&=255u;
    return enabled&&function!=8u&&!(function==7u&&reference==0u)&&!(function==4u&&reference==255u);
}
}
