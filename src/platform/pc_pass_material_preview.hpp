#pragma once
#include "platform/pc_pass_material_evaluate.hpp"

namespace outrun::platform {
// A distinct type prevents using the cheap producer certificate as the actual
// GPU/terminal uniform state. It carries predicates; no world/light/colour or
// texture-matrix vectors are derived here. The worker evaluates the same source
// transitions once to supply its prepared native draw constants.
struct PcPassMaterialPreview {
    native_course_api::SceneHistory history;
    PcPassMaterialState material;
    std::array<std::uint32_t,8> packed{};
};
inline std::uint32_t pc_pass_material_exposure(const native_course_api::SceneMaterial& material,std::uint32_t alpha_scale,
        const std::uint32_t* effective_words=nullptr){
    using X=driving::X87Render;
    float source_alpha=material.colours[17];if(effective_words)std::memcpy(&source_alpha,effective_words+17u,4u);
    const X alpha=((X(source_alpha)+1.0f)*0.25f)*render_state::f32(alpha_scale)*255.0f;
    auto value=std::uint32_t(driving::x87_ftol32(alpha));
    if(value<1u)value=1u;else if(value>255u)value=255u;return value;
}
inline bool pc_pass_preview_material(PcPassMaterialPreview& preview,const native_course_api::SceneMaterial& material,
        const PcPassResolvedMaterial& resolved,std::uint64_t object_source_key,
        const native_course_api::SceneInputs& inputs,const native_course_api::ScenePass& pass,
        const PcNativePixelContext& pixel_context,const PcPassPublishedProgram* programs,std::size_t program_count,bool mirrored,PcPassPixelWrites* pixel_writes=nullptr){
    using namespace native_course_api;auto& state=preview.material;auto& h=preview.history;
    if(!state.valid)return false;
    const bool arcade=bool(material.policy_flags&ArcadeLighting),water=bool(material.policy_flags&ArcadeWater);
    bool dirty=h.pixel_dirty!=0u;
    if(bool(h.combiner_style)!=arcade){h.combiner_style=unsigned(arcade);h.colour_index=PcSceneUnknown;h.colour_source_key=~std::uint64_t{0};}
    pc_pass_shader_request(state,h,material,dirty,nullptr);
    pc_scene_cube_sampler_leave(h,water);pc_scene_material_raster(h,material,inputs,mirrored);
    pc_pass_material_modes(state,h,material,inputs,resolved.environment_texture,nullptr);
    for(unsigned s=0;s<3u;++s)pc_pass_material_layer(state,h,material,s,resolved.texture[s],resolved.source_key[s],
        inputs,s==0u&&water,dirty,nullptr);
    pc_scene_cube_sampler_enter(h,water);
    if(h.colour_index!=material.colour_index||h.colour_source_key!=object_source_key||
            h.diffuse_alpha_override!=resolved.diffuse_alpha_identity){
        h.colour_index=material.colour_index;h.colour_source_key=object_source_key;h.diffuse_alpha_override=resolved.diffuse_alpha_identity;
        h.exposure=pc_pass_material_exposure(material,pass.alpha_scale_word,resolved.effective_colour_words);
        const auto packed=h.exposure<<24;if(preview.packed[7]!=packed){preview.packed[7]=packed;dirty=true;}
    }
    h.pixel_dirty=unsigned(dirty);PcPassPixelWrites ignored;
    const bool accepted=state.valid&&pc_pass_apply_pixel(state,h,material,pass,pixel_context,programs,program_count,
        resolved.fixed_prepared_program,ignored);
    if(accepted&&pixel_writes)*pixel_writes=ignored;
    return accepted;
}
}
