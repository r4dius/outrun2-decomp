#pragma once
#include "platform/pc_pass_material_handover.hpp"
#include "platform/pc_render_flush.hpp"
#include "platform/pc_render_state_access.hpp"

namespace outrun::platform {
enum class PcPassMaterialTerminalUse {LegacyConsumer,QueueCleanup};
// Material portion only. World/inverse/palette, animation C7, geometry and the
// actual original end_408bb0 ownership/release remain with the queue adapter.
// false is a precondition failure BEFORE mutation, not post-acceptance fallback.
inline bool pc_pass_apply_material_terminal(PcRenderGlobals& globals,PcRenderStateAccess& device,
        const native_course_api::SceneHistory& h,const PcPassMaterialState& state,
        const PcPassColourCarry& colours,const PcPassMaterialHandover& handover,
        const native_course_api::SceneInputs& inputs,bool& restore_light_range,bool& arcade_combiner,
        std::uint32_t& diffuse_alpha_override,PcPassMaterialTerminalUse use){
    using namespace native_course_api;using namespace d3d9;
    if(!state.valid)return false;
    auto object=globals.object_keys.end();
    if(h.colour_source_key!=~std::uint64_t{0}){
        object=globals.object_keys.find(h.colour_source_key);if(object==globals.object_keys.end())return false;
    }
    for(const auto& stage:state.source_stage)if(stage.colour_count>4u||stage.alpha_count>4u)return false;
    if(handover.block.rebuilt){
        if(handover.block.descriptor.slots>9u)return false;
        for(unsigned k=0;k<handover.block.descriptor.slots;++k)if(handover.block.descriptor.constant_stage[k]>4u)return false;
        // Clear only the prior pending cache before replacing named block
        // fields. No final-stage rebuild occurs merely to satisfy an oracle.
        globals.materialize_pixel_block();
    }
    auto& pixel=globals.pixel_for_render();auto& transform=globals.transform();auto& material=globals.material();
    pc_pass_restore_material_semantics(state,h,pixel,transform);
    if(handover.block.rebuilt)pc_pass_restore_built_block(handover.block,pixel.block);
    material.material_flags=h.material_flags;material.colour_index=h.colour_index;
    material.object_key=object==globals.object_keys.end()?h.colour_object:object->second;
    for(unsigned s=0;s<4u;++s){material.texture_key[s]=h.texture_keys[s];material.layer_flags[s]=h.layer_flags[s];
        auto handle=h.texture_handles[s];
        if(use==PcPassMaterialTerminalUse::QueueCleanup&&std::int32_t(h.texture_keys[s])>=0)
            handle=s<3u?0u:h.saved_texture3;
        device.texture(s,handle);
        const auto sampler=pc_scene_sampler_export(h.samplers[s]);
        for(unsigned field=1u;field<14u;++field)device.sampler(s,field,sampler[field]);
        pixel.stage[s].entry[0].constant_a=colours.packed[2u*s];pixel.stage[s].entry[0].constant_b=colours.packed[2u*s+1u];
    }
    globals.sampler_filters_dirty=h.filter_dirty_mask;globals.authored_sampler_mask=h.authored_filter_mask;
    globals.arcade_cube_sampler_active=h.environment_sampler_active;
    if(h.environment_sampler_active){const auto& s=h.environment_sampler_backup;
        globals.arcade_cube_sampler_saved={s.min_filter,s.mag_filter,s.mip_filter,s.max_anisotropy,s.lod_bias_word,s.max_mip_level};}
    auto& animation=globals.animation();animation.specular_request=h.specular_request;
    animation.specular_variant=h.specular_variant;animation.specular_colours=h.specular_colours;
    if(handover.source.clear_animation_latches)animation.unknown_89ede0[0]=animation.unknown_89ede8=0u;
    globals.stack_410dd0=h.material_stack;globals.arcade_combiner_constants=bool(h.combiner_style);
    restore_light_range=state.restore_light_range;arcade_combiner=bool(h.combiner_style);diffuse_alpha_override=h.diffuse_alpha_override;
    globals.sky_exposure=h.exposure;globals.pixel_variant=h.pixel_variant;
    globals.shader().set_skip_final(std::uint8_t(h.pixel_skip_final));globals.shader().pixel_shader=state.logical_shader;
    globals.pixel_program_exposure_known=state.exposure_known;globals.pixel_program_exposure=state.exposure_program;
    if(handover.colour_written){const auto& c=handover.colour;
        device.vertex_constants(18u,c.diffuse.data(),1u);device.vertex_constants(19u,c.ambient.data(),1u);device.vertex_constants(20u,c.emissive.data(),1u);
        for(unsigned k=0;k<5u;++k)if(c.light_mask&(1u<<k))device.vertex_constants(32u+k,c.specular[k].data(),1u);
    }
    if(handover.light_written){SceneVector scale;const auto address=handover.half_light?0x6222dcu:0x6222ccu;
        for(unsigned k=0;k<4u;++k)scale[k]=render_state::f32(pc_shader_data_u32(address+k*4u));
        device.vertex_constants(16u,scale.data(),1u);
        for(unsigned k=0;k<5u;++k)if(inputs.lights[k].enabled){const auto& c=handover.half_light?inputs.lights[k].scaled_specular:inputs.lights[k].diffuse;
            device.vertex_constants(21u+k,c.data(),1u);}
    }
    for(unsigned k=0;k<8u;++k)if(handover.pixel_colour_mask&(1u<<k))device.pixel_constants(k,colours.value[k].data(),1u);
    for(unsigned s=0;s<4u;++s)if(handover.source.texture_matrix_mask&(1u<<s))device.vertex_constants(68u+s*4u,handover.source.texture_matrix[s].data(),4u);
    for(unsigned s=0;s<3u;++s)if(handover.source.bump_mask&(1u<<s)){const auto& b=state.bump[s];
        device.stage(s,TSS_BUMPENVMAT00,b.m00);device.stage(s,TSS_BUMPENVMAT01,b.m01);
        device.stage(s,TSS_BUMPENVMAT10,b.m10);device.stage(s,TSS_BUMPENVMAT11,b.m11);}
    device.render(RS_SPECULARENABLE,h.raster.specular_enable);device.render(RS_CULLMODE,h.raster.cull_mode);
    device.render(RS_FOGENABLE,use==PcPassMaterialTerminalUse::QueueCleanup?h.saved_fog_enable:h.raster.fog_enable);
    device.render(RS_SRCBLEND,h.raster.source_blend);device.render(RS_DESTBLEND,h.raster.destination_blend);
    device.render(RS_BLENDOP,h.raster.blend_operation);device.render(RS_DEPTHBIAS,h.raster.base_depth_bias_word);
    if(handover.reflection_written)device.vertex_constants(9u,h.raster.reflection_colour.data(),1u);
    if(handover.alpha_written){device.render(RS_COLORWRITEENABLE,handover.colour_write);device.render(RS_ALPHAREF,handover.alpha_reference);}
    device.pixel_shader(use==PcPassMaterialTerminalUse::QueueCleanup?0u:state.bound_shader);
    return true;
}
}
