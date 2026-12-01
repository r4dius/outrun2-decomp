#pragma once
#include "render/d3d9_state_packet.hpp"
#include <array>
#include <cstddef>
#include <stdexcept>

namespace outrun::render {
inline bool g_relay_compact_packets=false;
template<class Op> std::size_t d3d9_compact_size(Op op,std::size_t payload){
    const std::size_t header=d3d9_plain_state(op)?4u:12u;
    if(unsigned(op)>255u||payload%4u||payload>0x00ffff00u)throw std::logic_error("Invalid compact render packet");
    return header+payload;
}
template<class Op> std::uint8_t* d3d9_compact_header(std::uint8_t* out,Op op,std::size_t payload,std::uint32_t ui,std::uint32_t soft){
    const auto size=d3d9_compact_size(op,payload);const auto code=std::uint32_t(size<<8)|unsigned(op);
    std::memcpy(out,&code,4);
    if(d3d9_plain_state(op))return out+4;
    if(op!=Op::OpDip)throw std::logic_error("Unsupported compact draw packet");
    std::memcpy(out+4,&ui,4);std::memcpy(out+8,&soft,4);return out+12;
}
template<class Op> bool d3d9_compact_payload_valid(Op op,const std::uint8_t* data,std::size_t size){
    switch(op){
    case Op::OpRenderState:case Op::OpTexture:case Op::OpLightEnable:return size==8;
    case Op::OpStageState:case Op::OpSamplerState:return size==12;
    case Op::OpDeclaration:case Op::OpVertexShader:case Op::OpPixelShader:case Op::OpIndices:case Op::OpFvf:return size==4;
    case Op::OpStream:return size==16;
    case Op::OpTransform:return size==80;
    case Op::OpLight:return size==120;
    case Op::OpMaterial:return size==68;
    case Op::OpVsConst:case Op::OpPsConst:{
        if(size<16)return false;std::uint32_t n;std::memcpy(&n,data+4,4);
        return std::uint64_t(n)*16u+16u==size;}
    case Op::OpDip:return size==24||size==32; // common relay carries an additional temporal identity
    default:return false;
    }
}
template<class Op,class Device,class Draw> void d3d9_replay_compact(Device& device,const std::uint8_t* data,std::size_t bytes,Draw&& draw){
    while(bytes){
        if(bytes<4)throw std::runtime_error("Truncated compact render packet");
        std::uint32_t code;std::memcpy(&code,data,4);const Op op=Op(code&255u);const std::size_t size=code>>8;
        const bool state=d3d9_plain_state(op);const std::size_t header=state?4u:12u;
        if(size<header||size>bytes||size%4u||!d3d9_compact_payload_valid(op,data+header,size-header))
            throw std::runtime_error("Invalid compact render packet bounds");
        if(state){if(!d3d9_replay_plain_state(device,op,data+header))throw std::runtime_error("Unknown compact render state");}
        else{
            // Draws retain every original context bit and payload word. Reuse
            // the original draw executor, including diagnostics and temporal ID.
            alignas(16) std::array<std::uint8_t,48> legacy{};
            const auto legacy_size=std::uint32_t(16u+size-header);
            const std::uint32_t words[2]{std::uint32_t(op),legacy_size};
            std::memcpy(legacy.data(),words,8);std::memcpy(legacy.data()+8,data+4,8);
            std::memcpy(legacy.data()+16,data+header,size-header);draw(legacy.data());
        }
        data+=size;bytes-=size;
    }
}
}
