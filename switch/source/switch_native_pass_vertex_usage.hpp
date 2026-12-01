#pragma once
// Cold source-program ownership certificate, not a shader rewrite. The
// generated legacy/native VS backend does not currently substitute VS DEFs.
#include "switch_native_pass_uniforms.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace outrun::switch_runtime {
struct SwitchNativePassVertexUsage {
    bool known{};
    std::array<std::uint32_t,3> mask96{};
    unsigned highestConstantCount{};
    // Informative only: a preceding full DEF never removes an actual existing
    // generated-backend external read from mask96 or its admission check.
    std::array<std::uint32_t,3> def_before_read96{};
};
inline SwitchNativePassVertexUsage switch_native_pass_vertex_usage(const std::uint32_t* words,std::size_t count)noexcept{
    SwitchNativePassVertexUsage result;
    if(!words||count<3||words[0]!=0xfffe0101u)return result;
    std::array<bool,96> defined{};
    auto type=[](std::uint32_t token){return ((token>>28)&7u)|((token>>8)&0x18u);};
    auto external=[&](unsigned reg){
        if(reg>=96u)return false;
        if(defined[reg])result.def_before_read96[reg/32u]|=1u<<(reg%32u);
        result.mask96[reg/32u]|=1u<<(reg%32u);
        result.highestConstantCount=std::max(result.highestConstantCount,reg+1u);
        return SwitchNativePassUniforms::knows_register(reg);
    };
    // Native generated main() consumes C12 for arcade_vertex_fog even when the
    // bytecode itself does not. This is an external read, not a token-local DEF.
    result.mask96[0]|=1u<<12;result.highestConstantCount=13;
    unsigned instructions=0;
    for(std::size_t at=1;at<count;){
        const auto token=words[at++],op=token&0xffffu;
        if(token&0x80000000u)return result;
        if(op==0xffffu){if(token!=0x0000ffffu||at!=count||!instructions)return result;result.known=true;return result;}
        if(op==0xfffeu){const auto length=(token>>16)&0x7fffu;if(length>count-at)return result;at+=length;continue;}
        // No predication, flow control, instruction-length extensions or
        // co-issue guessing. This certificate is specifically straight-line VS1.1.
        if(token!=op)return result;
        if(op==81u){
            if(count-at<5)return result;const auto destination=words[at];
            const auto reg=destination&0x7ffu;
            // Exact cN.xyzw, no shift/saturate/relative/reserved bits. Immediate
            // data words are opaque IEEE bits; high-bit values are legal here.
            if(reg>=96u||destination!=(0xa00f0000u|reg))return result;
            defined[reg]=true;at+=5;++instructions;continue;
        }
        if(op==31u){
            if(count-at<2)return result;const auto usage=words[at],destination=words[at+1];
            if(!(usage&0x80000000u)||(usage&~0x800f001fu)||type(destination)!=1u||
                (destination&0x7ffu)>=16u||destination!=(0x900f0000u|(destination&0x7ffu)))return result;
            at+=2;++instructions;continue;
        }
        // Supported arithmetic is the actual generator's vs opcode table.
        unsigned arity=0;
        switch(op){
        case 0:arity=0;break;
        case 1:case 6:case 7:case 16:arity=2;break;
        case 2:case 3:case 5:case 8:case 9:case 10:case 11:case 12:case 13:case 17:
        case 20:case 21:case 22:case 23:case 24:arity=3;break;
        case 4:case 18:arity=4;break;
        default:return result;
        }
        if(count-at<arity)return result;
        if(arity){
            const auto destination=words[at],reg=destination&0x7ffu,destination_type=type(destination);
            if(!(destination&0x80000000u)||destination&0x2000u||!((destination>>16)&15u))return result;
            if(!((destination_type==0u&&reg<12u)||(destination_type==4u&&reg<3u)||
                 (destination_type==5u&&reg<2u)||(destination_type==6u&&reg<8u)))return result;
            for(unsigned i=1;i<arity;++i){const auto source=words[at+i];const auto source_type=type(source),base=source&0x7ffu;
                if(!(source&0x80000000u)||source&0x2000u)return result;
                if(source_type==0u){if(base>=12u)return result;continue;}
                if(source_type==1u){if(base>=16u)return result;continue;}
                if(source_type!=2u)return result;
                const unsigned rows=i==2u&&op>=20u&&op<=24u?(op==20u||op==22u?4u:op==24u?2u:3u):1u;
                if(base>=96u||rows>96u-base)return result;
                for(unsigned row=0;row<rows;++row)if(!external(base+row))return result;
            }
        }
        at+=arity;++instructions;
    }
    return result;
}
}
