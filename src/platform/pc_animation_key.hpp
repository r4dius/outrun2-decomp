#pragma once
// Original packed Hermite-track reader, 522AA0 / 522AE0 / 522BE0.
#include "platform/race_area.hpp"
#include <cstring>
namespace outrun::platform {
inline float animation_key_value_522aa0(std::uint16_t v){
    const std::uint32_t bits=v?((std::uint32_t(v&0x7fffu)+0x1c000u)<<13)|((std::uint32_t(v)&0x8000u)<<16):0u;
    float f;std::memcpy(&f,&bits,4);return f;
}
inline void animation_key_read_522ae0(const PcRaceMemory& m,std::uint32_t record,std::uint32_t cursor){
    auto word=[&](){const auto p=m.u32(cursor);const auto v=m.u16(p);m.put32(cursor,p+2u);return v;};
    const auto h=word();m.putf(record,float(h&0x1fffu)*m.f32(0x6280e8u));
    const auto kind=h>>14;
    m.putf(record+0xcu,kind?animation_key_value_522aa0(word()):0.f);
    const float a=kind>=2?animation_key_value_522aa0(word()):0.f;
    m.putf(record+4u,a);m.putf(record+8u,kind==3?animation_key_value_522aa0(word()):a);
}
inline void animation_key_reset_522be0(const PcRaceMemory& m,std::uint32_t track){
    const auto count=m.u16(track+0x24u);if(!count)return;
    m.put16(track+0x26u,std::uint16_t(count-2u));m.putf(track,0.f);
    m.put32(track+0x3cu,m.u32(track+0x38u));
    animation_key_read_522ae0(m,track,track+0x3cu);
    animation_key_read_522ae0(m,track+0x10u,track+0x3cu);
}
}
