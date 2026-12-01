#pragma once
#include <array>
#include <cstdint>
namespace outrun::enhancements {
// Differences from the owned PC glow table, verified against all thirty
// original arcade course records. Apply before junction interpolation.
inline void arcade_glow_parameters(std::uint32_t course,std::array<std::uint32_t,17>& p){
    switch(course){
    case 2:
        p[2]=0x3f800000u;p[5]=0x3e4ccccdu;
        p[7]=0x3f6d4d83u;p[8]=0x3f6bb2ffu;p[9]=0x3f767382u;break;
    case 21:
        p[7]=p[8]=p[9]=0x3f99999au;break;
    case 24:
        p[7]=p[8]=p[9]=0x3f99999au;p[10]=2u;
        p[11]=0x3e4ccccdu;p[12]=0x3dcccccdu;p[13]=0x3ec809d5u;break;
    case 27:
        p[7]=p[8]=0x3fb292a3u;p[9]=0x3faf3190u;break;
    default:break;
    }
}
}
