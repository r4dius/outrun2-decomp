#pragma once
#include <cstddef>
#include <cstdint>
#include <array>
namespace outrun::platform {
struct PcVertexConstantUsage {
    std::array<std::uint64_t,4> registers{};
    bool known{};
    bool uses(unsigned index)const{return index<256u&&(registers[index/64u]&(std::uint64_t(1)<<(index%64u)));}
    static PcVertexConstantUsage unsupported(){PcVertexConstantUsage result;result.registers.fill(~std::uint64_t(0));return result;}
};
// Conservative full read set, never a shader rewrite. Unknown bytecode and
// relative constant addressing retain all incoming constants/calculations.
inline PcVertexConstantUsage pc_vertex_constant_usage(const std::uint32_t* words,std::size_t count){
    const auto all=PcVertexConstantUsage::unsupported();
    if(!words||count<2||words[0]!=0xfffe0101u)return all;
    PcVertexConstantUsage usage;
    for(std::size_t at=1;at<count;){
        const auto token=words[at++],op=token&0xffffu;
        if(token&0x80000000u)return all;
        if(op==0xffffu){usage.known=true;return usage;}
        if(op==0xfffeu){const auto n=(token>>16)&0x7fffu;if(n>count-at)return all;at+=n;continue;}
        // vs_1_1 has no flow control. Only accept the original arithmetic,
        // declarations and DEF; unknown/new shader models fall back.
        if(op==81u){if(count-at<5)return all;at+=5;continue;}
        if(op>24u&&op!=31u&&op!=78u&&op!=79u)return all;
        const auto first=at;
        while(at<count&&(words[at]&0x80000000u))++at;
        if(at==count)return all;
        constexpr unsigned Arity[]{0,2,3,3,4,3,2,2,3,3,3,3,3,3,2,2,2,3,4,2,3,3,3,3,3};
        const auto arity=op<=24u?Arity[op]:2u;
        if(at-first!=arity)return all;
        for(auto i=first+1;i<at;++i){
            const auto source=words[i];
            const auto type=((source>>28)&7u)|((source>>8)&0x18u);
            if(type==11u||type==12u||type==13u)return all;
            if(type!=2u)continue;
            if(source&0x2000u)return all;
            const auto base=source&0x7ffu;
            if(base>=256u)return all;
            // Matrix macros read consecutive constant rows from source 2.
            const auto rows=i+1==at&&op>=20u&&op<=24u?(op==20u||op==22u?4u:op==24u?2u:3u):1u;
            if(base+rows>256u)return all;
            for(unsigned row=0;row<rows;++row){
                const auto reg=base+row;
                usage.registers[reg/64u]|=std::uint64_t(1)<<(reg%64u);
            }
        }
    }
    return all;
}
// Existing object-space wrapper: eye c17, then light directions/positions
// c37..c43. Unknown programs retain every original object-space calculation.
inline std::uint32_t pc_object_constant_usage(const std::uint32_t* words,std::size_t count){
    const auto usage=pc_vertex_constant_usage(words,count);
    if(!usage.known)return 0xffu;
    std::uint32_t mask=usage.uses(17u)?1u:0u;
    for(unsigned reg=37;reg<=43;++reg)if(usage.uses(reg))mask|=2u<<(reg-37u);
    return mask;
}
}
