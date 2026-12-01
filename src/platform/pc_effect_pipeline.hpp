#pragma once
#include "platform/pc_scene_services.hpp"
#include "render/scene_effect_pipeline.hpp"
#include "render/typed_policy.hpp"

namespace outrun::platform {
inline constexpr render::EffectVertexInput pc_effect_vertex_input(std::uint32_t format) {
    using Kind=render::EffectVertexKind;
    switch(format){
    case 0x142u:return {Kind::World,1u,true};
    case 0x42u:return {Kind::Point,0u,true};
    case 0x1d2u:return {Kind::LitCloth,1u,true};
    case 0x2u:return {Kind::Position,0u,false};
    }
    const auto sets=std::uint8_t((format>>8u)&15u);
    if((format&0x400eu)==0x004u&&!(format&0x0b0u)&&sets>=1u&&sets<=4u&&!(format>>16u))
        return {Kind::Screen,sets,(format&0x40u)!=0u};
    return {};
}

struct PcSceneEffectPipeline {
    render::SceneEffectPipeline inputs;
    // Only the development census displays the original selectors.
    std::uint32_t vertex_format{},vertex_selector{},pixel_selector{};
};

inline PcSceneEffectPipeline& pc_scene_effect_pipeline() {
    static thread_local PcSceneEffectPipeline state;
    return state;
}

inline PcD3D9PipelineBindings pc_effect_pipeline_trace(PcSceneServices& d) {
    if constexpr(render::typed::native_renderer_required){
        const auto& s=pc_scene_effect_pipeline();
        return {s.vertex_selector,s.pixel_selector,0u,s.vertex_format};
    }else return d.pipeline_bindings();
}

inline void pc_set_effect_fvf(PcSceneServices& d,std::uint32_t format) {
    if constexpr(render::typed::native_renderer_required){
        auto& s=pc_scene_effect_pipeline();
        s.inputs.vertex_input=pc_effect_vertex_input(format);
        s.vertex_format=format;
    }else d.set_fvf(format);
}

inline void pc_set_effect_vertex_shader(PcSceneServices& d,std::uint32_t shader) {
    if constexpr(render::typed::native_renderer_required){
        auto& s=pc_scene_effect_pipeline();
        s.inputs.unsupported_vertex_program=shader!=0u;
        s.vertex_selector=shader;
    }else d.set_vertex_shader(shader);
}

inline void pc_set_effect_pixel_shader(PcSceneServices& d,std::uint32_t shader) {
    if constexpr(render::typed::native_renderer_required){
        auto& s=pc_scene_effect_pipeline();
        s.inputs.pixel_program=shader?render::EffectPixelProgram::Unsupported:render::EffectPixelProgram::Cascade;
        s.pixel_selector=shader;
    }else d.set_pixel_shader(shader);
}

}
