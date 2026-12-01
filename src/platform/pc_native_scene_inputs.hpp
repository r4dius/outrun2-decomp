#pragma once
// One semantic environment/pass seed at a real compatibility/native boundary.
// This is never called per draw. Native continuation uses its own history.
#include "platform/pc_render_viewport.hpp"
#include "platform/pc_native_scene_history.hpp"
#include "platform/pc_render_flush.hpp"
#include "driving/pc_d3dx.hpp"
#include "driving/pc_x87.hpp"

namespace outrun::platform {
inline native_course_api::SceneInputs pc_scene_inputs(PcRenderGlobals& globals,
        const PcD3D9StateDevice& mirror,std::uint64_t serial,std::uint32_t anisotropy){
    using namespace native_course_api;
    SceneInputs out;out.serial=serial;out.anisotropy=anisotropy;
    out.math_profile=std::uint32_t(driving::pc_d3dx_cpu_profile());out.x87_precision=std::uint32_t(driving::x87_precision());
    const auto& tf=globals.transform();
    out.view=render_state::load(tf.slot[0]);out.projection=render_state::load(tf.slot[1]);
    out.view_projection=render_state::load(tf.view_projection);out.inverse_view=render_state::load(tf.inverse_view);
    out.environment=render_state::load(globals.view().environment);
    for(unsigned k=0;k<3u;++k)out.eye[k]=render_state::f32(tf.eye[k]);
    out.light_colour=render_state::load4(tf.light_colour);out.ambient=render_state::load4(tf.ambient);out.ambient_lit=render_state::load4(tf.ambient_lit);
    out.arithmetic_terms={mirror.vs_constants[0],mirror.vs_constants[1]};
    out.reflection_projection=mirror.vs_constants[10];out.environment_diffuse=mirror.vs_constants[26];out.environment_ambient=mirror.vs_constants[27];
    for(unsigned k=0;k<5u;++k){
        auto& light=out.lights[k];const auto& original=tf.light[k];light.enabled=tf.light_enabled[k];light.type=original.type;
        light.diffuse=render_state::load4(original.diffuse);light.specular=render_state::load4(original.specular);light.ambient=render_state::load4(original.ambient);
        for(unsigned j=0;j<3u;++j){light.position[j]=render_state::f32(original.position[j]);light.direction[j]=render_state::f32(original.direction[j]);light.attenuation[j]=render_state::f32(original.attenuation[j]);}
        light.range=render_state::f32(original.range);light.falloff=render_state::f32(original.falloff);
        light.theta=render_state::f32(original.theta);light.phi=render_state::f32(original.phi);light.scaled_specular=render_state::load4(tf.light_specular[k]);
        if(k>0u)light.attenuation_terms=mirror.vs_constants[43u+k];
        if(k==1u||k==2u)light.cone_terms=mirror.vs_constants[47u+k];
    }
    for(unsigned k=0;k<4u;++k)out.reflection_colours[k]=render_state::load4(globals.reflection().colour_constant[k]);
    out.fog.mode=mirror.render[d3d9::RS_FOGTABLEMODE];out.fog.colour_rgba=mirror.render[d3d9::RS_FOGCOLOR];
    out.fog.start=render_state::f32(mirror.render[d3d9::RS_FOGSTART]);out.fog.end=render_state::f32(mirror.render[d3d9::RS_FOGEND]);
    out.fog.density=render_state::f32(mirror.render[d3d9::RS_FOGDENSITY]);out.fog.vertex=mirror.vs_constants[12];
    out.stage_colours=mirror.ps_constants;
    const auto& pixel=globals.pixel_for_native_inputs();
    for(unsigned k=0;k<4u;++k){out.packed_stage_colours[k*2u]=pixel.stage[k].entry[0].constant_a;out.packed_stage_colours[k*2u+1u]=pixel.stage[k].entry[0].constant_b;}
    out.normal_cube_texture=globals.material().normal_cube;out.reflection_texture=globals.material().saved_texture3;
    out.anisotropic_min=globals.shader().anisotropic_min();out.anisotropic_mag=globals.shader().anisotropic_mag();
    return out;
}
inline native_course_api::SceneHistory pc_scene_history_seed(PcRenderGlobals& globals,const PcD3D9StateDevice& mirror){
    using namespace native_course_api;
    SceneHistory out;const auto& m=globals.material();const auto& r=mirror.render;
    out.material_flags=m.material_flags;
    out.raster={r[d3d9::RS_SPECULARENABLE],r[d3d9::RS_CULLMODE],r[d3d9::RS_FOGENABLE],r[d3d9::RS_SRCBLEND],
        r[d3d9::RS_DESTBLEND],r[d3d9::RS_BLENDOP],r[d3d9::RS_DEPTHBIAS],mirror.vs_constants[9]};
    for(unsigned k=0;k<4u;++k){out.texture_handles[k]=mirror.textures[k];out.texture_keys[k]=m.texture_key[k];out.layer_flags[k]=m.layer_flags[k];out.samplers[k]=pc_scene_sampler_import(mirror.sampler[k]);}
    out.environment_sampler_active=globals.arcade_cube_sampler_active;
    if(out.environment_sampler_active){
        const auto& saved=globals.arcade_cube_sampler_saved;auto& sampler=out.environment_sampler_backup;
        sampler.min_filter=saved[0];sampler.mag_filter=saved[1];sampler.mip_filter=saved[2];
        sampler.max_anisotropy=saved[3];sampler.lod_bias_word=saved[4];sampler.max_mip_level=saved[5];
    }
    out.saved_texture3=m.saved_texture3;out.saved_address3=m.saved_address3;out.saved_fog_enable=m.saved_fog_enable;
    out.filter_dirty_mask=globals.sampler_filters_dirty;out.authored_filter_mask=globals.authored_sampler_mask;
    out.animation.frame=globals.animation().frame;out.animation.blend=mirror.vs_constants[7];
    out.material_stack=globals.stack_410dd0;out.inverse_world=render_state::load(globals.transform().inverse_world);
    out.world=render_state::load(globals.transform().slot[6]);out.world_view=render_state::load(globals.transform().world_view);
    std::memcpy(out.clip_transform.data(),mirror.vs_constants[64].data(),64);out.eye_object=mirror.vs_constants[17];
    for(unsigned k=0;k<7u;++k)out.light_vectors[k]=mirror.vs_constants[37u+k];
    out.colour_index=m.colour_index;out.colour_object=m.object_key;
    out.colour_source_key=globals.object_key_source(m.object_key);
    out.combiner_style=globals.arcade_combiner_constants;out.specular_request=globals.animation().specular_request;
    out.specular_variant=globals.animation().specular_variant;out.specular_colours=globals.animation().specular_colours;
    for(unsigned k=0;k<3u;++k)out.ambient_pixel[k]=mirror.ps_constants[k];
    out.exposure=globals.sky_exposure;out.applied_pixel_mode=globals.pixel_for_native_inputs().applied_mode;
    const auto& pixel=globals.pixel_for_native_inputs();
    for(unsigned k=0;k<3u;++k){out.pixel_colour_mode[k]=pixel.colour_mode[k];out.pixel_alpha_mode[k]=pixel.alpha_mode[k];out.pixel_texture_bound[k]=pixel.texture[k].bound;}
    out.pixel_dirty=pixel.dirty;out.pixel_variant=globals.pixel_variant;out.pixel_skip_final=globals.shader().skip_final();
    return out;
}
inline native_course_api::ScenePass pc_scene_pass(PcFlushContext& context,unsigned index,
        std::uint64_t history_scope,native_course_api::SceneHistoryMode mode){
    using namespace native_course_api;
    const auto* mirror=context.device.state_mirror();if(!mirror)throw std::logic_error("Native scene requires an authoritative state mirror");
    const auto& r=mirror->render;const auto& pixel=context.g.pixel_for_native_inputs();
    ScenePass out;out.history_scope=history_scope;out.history_mode=mode;out.pass=index;
    out.render_target=context.device.get_render_target(0u);out.depth_target=context.device.get_depth_stencil_surface();
    context.device.release(out.render_target);context.device.release(out.depth_target);
    pc_get_viewport_words(context.device,out.viewport.data());
    out.scissor={std::int32_t(out.viewport[0]),std::int32_t(out.viewport[1]),std::int32_t(out.viewport[0]+out.viewport[2]),std::int32_t(out.viewport[1]+out.viewport[3])};
    out.depth_enabled=r[d3d9::RS_ZENABLE]!=0u;out.depth_write=r[d3d9::RS_ZWRITEENABLE]!=0u;out.depth_compare=r[d3d9::RS_ZFUNC];
    out.stencil_enabled=r[d3d9::RS_STENCILENABLE]!=0u;out.two_sided_stencil=r[185u]!=0u;
    out.stencil_reference=r[57u];out.stencil_read_mask=r[58u];out.stencil_write_mask=r[59u];
    out.stencil[0]={r[56u],r[53u],r[54u],r[55u]};out.stencil[1]={r[189u],r[186u],r[187u],r[188u]};
    out.depth_slope_bias_word=r[d3d9::RS_SLOPESCALEDEPTHBIAS];out.fill_mode=r[d3d9::RS_FILLMODE];
    out.blend_enabled=r[d3d9::RS_ALPHABLENDENABLE]!=0u;out.alpha_test=r[d3d9::RS_ALPHATESTENABLE]!=0u;
    out.fog_enabled=r[d3d9::RS_FOGENABLE]!=0u;out.separate_alpha_blend=r[d3d9::RS_SEPARATEALPHABLENDENABLE]!=0u;
    out.alpha_compare=r[d3d9::RS_ALPHAFUNC];out.source_alpha_blend=r[d3d9::RS_SRCBLENDALPHA];out.destination_alpha_blend=r[d3d9::RS_DESTBLENDALPHA];
    out.alpha_blend_operation=r[d3d9::RS_BLENDOPALPHA];out.blend_constant_rgba=r[193u];
    out.colour_write_mask=r[d3d9::RS_COLORWRITEENABLE];out.alpha_reference=r[d3d9::RS_ALPHAREF];out.alpha_scale_word=pixel.alpha_scale;
    out.material_alpha_test=pixel.alpha_test!=0u;out.material_colour_write=pixel.colour_write;
    out.material_colour_write_rgb=pixel.colour_write_rgb;out.material_alpha_reference=pixel.alpha_ref;
    if(mode!=SceneHistoryMode::Continue)out.incoming=pc_scene_history_seed(context.g,*mirror);
    return out;
}

}
