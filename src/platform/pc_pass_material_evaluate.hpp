#pragma once
#include "platform/pc_pass_material_pixel.hpp"
#include "platform/pc_native_scene_uniforms.hpp"

namespace outrun::platform {
struct PcPassColourCarry {
    // Source packed stage constants and their current interpretation. Ambient
    // writes overlap the first three interpretations without changing packing.
    std::array<std::uint32_t,8> packed{};
    std::array<native_course_api::SceneVector,8> value{};
    float pc_byte_scale{};
    bool legacy_arcade_bytes{};
};
struct PcPassResolvedMaterial {
    // Producer-owned, certified before emission. Key equality retains the
    // previous handle, even if an alternative provider now resolves differently.
    std::array<std::uint32_t,3> texture{},source_key{};
    std::uint32_t environment_texture{},diffuse_alpha_identity{};
    PcPassProgramRef fixed_prepared_program;
    const std::uint32_t* effective_colour_words{}; // owned closed-journal row, or null
    bool diffuse_alpha_present{};
    float diffuse_alpha{};
};
struct PcPassMaterialResult {
    PcPassMaterialWrites source;
    PcPassPixelWrites pixel;
    PcPassBuiltBlock block;
    PcSceneMaterialUniforms colour;
    bool colour_written{},ambient_written{},reflection_written{};
    std::uint32_t pixel_colour_mask{};
    // The endpoint consumes named semantic values/carries, not a setter stream.
    // Raster, texture/sampler, bump and material/history live in their typed owner.
};
inline native_course_api::SceneVector pc_pass_argb(unsigned value,bool arcade,float scale){
    const auto channel=[&](unsigned byte){return arcade?(byte==255u?0.f:float(byte)/255.f):
        driving::x87_float(driving::X87Render(std::int32_t(byte))*scale);};
    return {channel((value>>16)&255u),channel((value>>8)&255u),channel(value&255u),channel(value>>24)};
}
inline PcSceneMaterialUniforms pc_pass_material_colour_uniforms(const native_course_api::SceneMaterial& material,
        const PcPassResolvedMaterial& resolved,const native_course_api::SceneInputs& inputs,float alpha,
        const native_course_api::SceneVector& stack,bool ambient){
    if(!resolved.effective_colour_words)return pc_scene_material_uniforms(material,inputs,alpha,stack,ambient,
        resolved.diffuse_alpha_present?&resolved.diffuse_alpha:nullptr);
    // The existing pure uniform helper reads ONLY colours. Avoid copying a
    // SceneMaterial's program vectors or allocating for an effective source row.
    native_course_api::SceneMaterial colour_only;
    std::memcpy(colour_only.colours.data(),resolved.effective_colour_words,72u);
    return pc_scene_material_uniforms(colour_only,inputs,alpha,stack,ambient,
        resolved.diffuse_alpha_present?&resolved.diffuse_alpha:nullptr);
}
inline bool pc_pass_evaluate_material(PcPassMaterialState& state,native_course_api::SceneHistory& h,
        PcPassColourCarry& colours,const native_course_api::SceneMaterial& material,
        const PcPassResolvedMaterial& resolved,std::uint64_t object_source_key,
        const native_course_api::SceneInputs& inputs,const native_course_api::ScenePass& pass,
        const PcNativePixelContext& pixel_context,const PcPassPublishedProgram* programs,std::size_t program_count,
        bool mirrored,PcPassMaterialResult& result){
    using namespace native_course_api;
    result={};
    if(!state.valid)return false;
    // This function may mutate its working journal before returning false.
    // Preflight uses a private clone; an accepted endpoint must never decline.
    const bool arcade=bool(material.policy_flags&ArcadeLighting),water=bool(material.policy_flags&ArcadeWater);
    bool dirty=h.pixel_dirty!=0u;
    if(bool(h.combiner_style)!=arcade){
        h.combiner_style=unsigned(arcade);
        for(unsigned k=0;k<8u;++k)colours.value[k]=pc_pass_argb(colours.packed[k],arcade&&!colours.legacy_arcade_bytes,colours.pc_byte_scale);
        result.pixel_colour_mask=255u;h.colour_index=PcSceneUnknown;h.colour_source_key=~std::uint64_t{0};
    }
    pc_pass_shader_request(state,h,material,dirty,&result.source);
    pc_scene_cube_sampler_leave(h,water);
    result.reflection_written=bool((h.material_flags^material.source_flags)&0x18000000u);
    pc_scene_material_raster(h,material,inputs,mirrored);
    pc_pass_material_modes(state,h,material,inputs,resolved.environment_texture,&result.source);
    for(unsigned s=0;s<3u;++s)pc_pass_material_layer(state,h,material,s,resolved.texture[s],resolved.source_key[s],
        inputs,s==0u&&water,dirty,&result.source);
    pc_scene_cube_sampler_enter(h,water);
    if(!state.valid)return false;
    if(h.colour_index!=material.colour_index||h.colour_source_key!=object_source_key||
            h.diffuse_alpha_override!=resolved.diffuse_alpha_identity){
        result.ambient_written=h.colour_index==PcSceneUnknown;result.colour_written=true;
        result.colour=pc_pass_material_colour_uniforms(material,resolved,inputs,render_state::f32(pass.alpha_scale_word),h.material_stack,result.ambient_written);
        h.material_stack=result.colour.stack;
        if(result.ambient_written)for(unsigned k=0;k<3u;++k){
            h.ambient_pixel[k]=colours.value[k]=result.colour.ambient_pixel[k];result.pixel_colour_mask|=1u<<k;}
        h.colour_index=material.colour_index;h.colour_source_key=object_source_key;
        h.diffuse_alpha_override=resolved.diffuse_alpha_identity;h.exposure=result.colour.exposure;
        const auto packed=h.exposure<<24;
        if(colours.packed[7]!=packed){colours.packed[7]=packed;dirty=true;result.pixel_colour_mask|=128u;
            colours.value[7]=pc_pass_argb(packed,arcade&&!colours.legacy_arcade_bytes,colours.pc_byte_scale);}
    }
    h.pixel_dirty=unsigned(dirty);
    if(!pc_pass_apply_pixel(state,h,material,pass,pixel_context,programs,program_count,resolved.fixed_prepared_program,result.pixel,&result.block))return false;
    if(result.block.rebuilt){std::copy(colours.packed.begin(),colours.packed.end(),result.block.packed.begin());
        result.block.packed[8]=pixel_context.tail[1].entry[0].constant_a;result.block.packed[9]=pixel_context.tail[1].entry[0].constant_b;}
    return true;
}
// Handover restores only mutated source stages and live transform semantics.
// Inactive entry bytes are deliberately not a rendering contract. The queue
// owner materializes a block only for an actual reader, using current packing.
inline void pc_pass_restore_material_semantics(const PcPassMaterialState& state,
        const native_course_api::SceneHistory& h,render_state::PixelPipeline& pixel,
        render_state::TransformState& transform){
    for(unsigned s=0;s<3u;++s){
        pixel.colour_mode[s]=h.pixel_colour_mode[s];pixel.alpha_mode[s]=h.pixel_alpha_mode[s];pixel.texture[s].bound=h.pixel_texture_bound[s];
        if(!(state.source_stage_write_mask&(1u<<s)))continue;
        const auto& from=state.source_stage[s];auto& to=pixel.stage[s];to.colour_count=from.colour_count;to.alpha_count=from.alpha_count;
        for(unsigned k=0;k<from.colour_count;++k){to.entry[k].colour_op=from.instruction[k].colour_op;to.entry[k].colour_arg=from.instruction[k].colour_arg;}
        for(unsigned k=0;k<from.alpha_count;++k){to.entry[k].alpha_op=from.instruction[k].alpha_op;to.entry[k].alpha_arg=from.instruction[k].alpha_arg;}
    }
    for(unsigned s=0;s<4u;++s)if(state.transform_write_mask&(1u<<s)){const auto& from=state.texture_transform[s];
        render_state::store(transform.slot[2u+s],from.source_slot);transform.texture_matrix_type[s]=from.type;
        transform.texture_matrix_mode[s]=from.mode;transform.texture_matrix_eye[s]=from.eye;}
    pixel.mode=state.pixel_mode;pixel.applied_mode=h.applied_pixel_mode;pixel.dirty=h.pixel_dirty;
}
}
