#pragma once
#include <cstdint>
#include <cstring>

namespace outrun::render {
// Opt-in until native comparison. Change only after draining the relay.
inline bool g_relay_context_fast=false;

// These operations change state but cannot emit a primitive. Draws, clears,
// target changes, sprites and arbitrary callbacks retain their captured context.
template<class Op> bool d3d9_plain_state(Op op){
    switch(op){
    case Op::OpRenderState:case Op::OpTexture:case Op::OpStageState:case Op::OpSamplerState:
    case Op::OpDeclaration:case Op::OpVertexShader:case Op::OpPixelShader:case Op::OpStream:
    case Op::OpIndices:case Op::OpFvf:case Op::OpTransform:case Op::OpLight:case Op::OpLightEnable:
    case Op::OpMaterial:case Op::OpVsConst:case Op::OpPsConst:return true;
    default:return false;
    }
}

template<class Op,class Device> bool d3d9_replay_plain_state(Device& device,Op op,const std::uint8_t* payload){
    const auto word=[&](unsigned i){std::uint32_t value;std::memcpy(&value,payload+i*4u,4);return value;};
    switch(op){
    case Op::OpRenderState:device.set_render_state(word(0),word(1));break;
    case Op::OpTexture:device.set_texture(word(0),word(1));break;
    case Op::OpStageState:device.set_texture_stage_state(word(0),word(1),word(2));break;
    case Op::OpSamplerState:device.set_sampler_state(word(0),word(1),word(2));break;
    case Op::OpDeclaration:device.set_vertex_declaration(word(0));break;
    case Op::OpVertexShader:device.set_vertex_shader(word(0));break;
    case Op::OpPixelShader:device.set_pixel_shader(word(0));break;
    case Op::OpStream:device.set_stream_source(word(0),word(1),word(2),word(3));break;
    case Op::OpIndices:device.set_indices(word(0));break;
    case Op::OpFvf:device.set_fvf(word(0));break;
    case Op::OpTransform:device.set_transform(word(0),reinterpret_cast<const float*>(payload+16));break;
    case Op::OpLight:device.set_light(word(0),reinterpret_cast<const std::uint32_t*>(payload+16));break;
    case Op::OpLightEnable:device.light_enable(word(0),word(1));break;
    case Op::OpMaterial:device.set_material(reinterpret_cast<const float*>(payload));break;
    case Op::OpVsConst:device.set_vertex_shader_constant_f(word(0),reinterpret_cast<const float*>(payload+16),word(1));break;
    case Op::OpPsConst:device.set_pixel_shader_constant_f(word(0),reinterpret_cast<const float*>(payload+16),word(1));break;
    default:return false;
    }
    return true;
}
}
