#pragma once
#include "driving/pc_x87.hpp"
#include <cstdint>
#include <cstring>

namespace outrun::platform {
// Float operands in this range have normal Single24 products, sums and
// differences, even after cancellation. Native float operations therefore
// match the x87 precision control exactly. Exceptional inputs keep its path.
inline bool shadow_float_range(float value){
    std::uint32_t bits;std::memcpy(&bits,&value,4);bits&=0x7fffffffu;
    return !bits||(bits>=0x2f800000u&&bits<=0x4f800000u); // 2^-32 .. 2^32
}
inline bool shadow_face_lit(const float normal[3],const float light[3],bool single24){
    if(single24&&shadow_float_range(normal[0])&&shadow_float_range(normal[1])&&shadow_float_range(normal[2])&&
        shadow_float_range(light[0])&&shadow_float_range(light[1])&&shadow_float_range(light[2])){
        // Explicit rounding points also prevent contraction under a port's
        // compiler flags: the reference has three FMUL and two FADD steps.
        const volatile float y=normal[1]*light[1],z=normal[2]*light[2],x=normal[0]*light[0];
        const volatile float yz=y+z;return yz+x>=0.f;
    }
    using driving::X87;
    return (X87(normal[1])*X87(light[1])+X87(normal[2])*X87(light[2]))+X87(normal[0])*X87(light[0])>=X87(0.f);
}
inline float shadow_extrude(float value,float light,bool single24){
    if(single24&&shadow_float_range(value)&&shadow_float_range(light))return value-light;
    return driving::x87_float(driving::X87(value)-driving::X87(light));
}
}
