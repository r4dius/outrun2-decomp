#pragma once
// Load/publication-time material compilation for direct scene submission.
// Source programs are compiled here once per material/policy family, never by
// executing and recording the legacy material VM in the frame producer.
#include "platform/pc_native_material.hpp"
#include "platform/pc_native_scene_history.hpp"
#include "platform/pc_shader_programs.hpp"
#include "enhancements/sky_glow.hpp"

namespace outrun::platform {
struct PcSceneCompilePolicy {
    PcNativePixelContext pixel;
    std::array<std::uint32_t,12> fixed_pixel_shaders{};
    bool course_geometry_fixes{};
    float facade_depth_bias{8.f/16777215.f};
};
inline bool pc_scene_compile_material(const PcNativeCourseBank& bank,unsigned object,unsigned material,unsigned pass,
        const PcSceneCompilePolicy& policy,native_course_api::SceneMaterial& out){
    using namespace native_course_api;
    if(object>=bank.objects.size()||pass>1u)return false;
    const auto& owner=bank.objects[object];if(material>=owner.materials.size())return false;
    const auto& source=owner.materials[material];const auto& m=source.material_program.material;
    if(!source.colours_valid||!source.shader.vertex_shader||!source.shader.declaration)return false;
    if(source.declaration_known&&source.declaration_bytes==36u&&m.unknown44[3]==enhancements::PcHiddenFoliageTag)return false;
    SceneMaterial result;result.object=object;result.material=material;result.pass=pass;
    result.source_flags=m.flags;result.light_request=source.shader.keeps_light_state;
    const bool restore=(source.arcade_lighting&&policy.pixel.arcade_light_range)||policy.pixel.xbox_lighting;
    result.policy_flags=(source.arcade_lighting?ArcadeLighting:0u)|(restore?RestoreLightRange:0u)|
        (policy.pixel.pixel14?Pixel14:0u)|(policy.pixel.glow?Glow:0u);
    if(!policy.pixel.glow&&(m.layer[0].flags&0x100u))result.policy_flags|=SkipFinalAlpha;
    result.colour_index=m.colour_index;result.colours=source.colours;
    result.environment_texture_slot=m.environment_texture;
    result.source_vertex_shader=source.shader.vertex_shader;result.source_declaration=source.shader.declaration;
    result.cull_mode=(m.flags&2u)?d3d9::CULL_NONE:d3d9::CULL_CW;
    result.source_blend=pc_shader_data_u32(0x61e784u+((m.flags>>8)&15u)*4u);
    result.destination_blend=pc_shader_data_u32(0x61e784u+((m.flags>>12)&15u)*4u);
    result.blend_operation=pc_shader_data_u32(0x61e7b0u+((m.flags>>16)&7u)*4u);
    result.enabled_depth_bias_word=pc_native_material_depth_bias(m.flags|8u,m.flags&~8u,0u,
        render_state::f32(pc_shader_data_u32(0x628160u)));
    const auto mode=(m.flags>>19)&15u;
    const bool water=mode==5u&&owner.header.unknown00==enhancements::ArcadeObjectLightingTag;
    if(water)result.policy_flags|=ArcadeWater;
    for(unsigned stage=0;stage<3u;++stage){
        const auto& layer=m.layer[stage];
        const bool lake=stage==0u&&bank.resource==0x10u&&layer.texture==61u&&m.flags==0x5400u;
        result.layers[stage]=pc_scene_compile_layer(layer,lake);
        result.layers[stage].authored_filter=stage==0u&&water;
    }
    if(policy.course_geometry_fixes&&bank.resource==0xfu&&object==2u&&
       source.material_program.offset==owner.header.materials+55u*sizeof(pmt_records::PmtMaterial)&&
       owner.header.unknown00==enhancements::ArcadeObjectLightingTag)result.facade_depth_bias=policy.facade_depth_bias;
    if(mode==0u){
        // Initially qualified mode-zero families. Additional authored stage
        // programs are explicit unsupported cohorts until their compiler proof.
        render_state::PixelPipeline pipeline;std::uint32_t variant{};
        if(!pc_native_material_pixel_pipeline(source,policy.pixel,pipeline,variant))return false;
        result.source_pixel_program=pc_pixel_program_tokens(pipeline,variant);
        if(result.source_pixel_program.empty())return false;
        for(unsigned slot=0;slot<(pipeline.block.slots&15u)&&slot<9u;++slot)
            if(enhancements::sky_glow_exposure_op(pipeline.block.alpha_op[slot],pipeline.block.alpha_arg[slot]))
                result.policy_flags|=ExposureOutput;
    }else{
        if(mode>=policy.fixed_pixel_shaders.size()||!policy.fixed_pixel_shaders[mode])return false;
        result.source_pixel_shader=policy.fixed_pixel_shaders[mode];
    }
    out=std::move(result);return true;
}
}
