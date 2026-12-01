#pragma once
// Native-owned shader storage and source-defined per-draw transitions. No
// compatibility device, original material VM or setter capture is used here.
#include "platform/pc_native_scene_history.hpp"
#include "platform/pc_native_scene_uniforms.hpp"
#include "platform/pc_render_state.hpp"
#include "platform/pc_vertex_shader_setup.hpp"
#include "enhancements/sky_glow.hpp"
#include <algorithm>
#include <functional>
#include <stdexcept>

namespace outrun::platform {
using PcSceneTextureResolver=std::function<bool(const native_course_api::SceneTextureRef&,std::uint32_t&)>;

// Build once during owner registration. Referenced vectors must outlive this
// table; backend ownership/fences retain them and all represented resources.
struct PcSceneDrawPrograms {
    const PcNativeCourseBank* source{};
    const native_course_api::SceneTexture* textures{};
    const native_course_api::SceneMaterial* materials{};
    std::size_t texture_count{},material_count{};std::uint32_t pass{PcSceneNone};
    std::vector<std::vector<std::uint32_t>> material_of;
    std::array<native_course_api::SceneVector,2> light_scale{};
    float byte_scale{};
    void reset(const PcNativeCourseBank& bank,const std::vector<native_course_api::SceneTexture>& texture_table,
            const std::vector<native_course_api::SceneMaterial>& programs){
        source=&bank;textures=texture_table.data();materials=programs.data();texture_count=texture_table.size();material_count=programs.size();
        pass=programs.empty()?PcSceneNone:programs.front().pass;material_of.clear();material_of.resize(bank.objects.size());
        for(unsigned o=0;o<bank.objects.size();++o)material_of[o].assign(bank.objects[o].materials.size(),PcSceneNone);
        for(unsigned k=0;k<programs.size();++k){const auto& m=programs[k];
            if(m.pass!=pass||m.object>=material_of.size()||m.material>=material_of[m.object].size())throw std::logic_error("Invalid native material table");
            material_of[m.object][m.material]=k;
        }
        for(unsigned j=0;j<2u;++j)for(unsigned k=0;k<4u;++k)
            light_scale[j][k]=render_state::f32(pc_shader_data_u32((j?0x6222dcu:0x6222ccu)+k*4u));
        byte_scale=render_state::f32(pc_shader_data_u32(0x6280bcu));
    }
};

struct PcSceneDrawImage {
    PcWorldInverseCache inverse_cache;
    PcWorldInverseCache::Counters inverse_stats;

    std::array<native_course_api::SceneVector,256> vs{};
    std::array<native_course_api::SceneVector,8> ps{};
    std::array<std::uint32_t,256> render{};
    std::array<std::uint32_t,4> textures{};
    std::array<std::array<std::uint32_t,14>,4> samplers{};
    std::uint32_t vertex_shader{},declaration{},pixel_shader{},material_index{PcSceneNone};
    std::array<std::uint32_t,2> stream{},stride{};std::uint32_t indices{};
    // Native upload hints. The backend clears these AFTER consuming a draw;
    // writes accumulate across instance/primitive/material evaluation.
    std::uint32_t vs_dirty_lo{},vs_dirty_hi{256u},ps_dirty_mask{255u};
    // Retained evaluator state, not uploaded shader constants.
    std::array<std::uint32_t,8> packed_colours{};
    const PcSceneTextureResolver* texture_resolver{};
    std::uint32_t alpha_scale_word{},colour_write{},colour_write_rgb{};
    bool material_alpha_test{},restore_light_range{},legacy_arcade_bytes{};
};

// Backend calls prepare before accepting work, and release after draining the
// device at detach. A cold/failed preparation retains raw no-allocation math.
inline bool pc_scene_draw_prepare(PcSceneDrawImage& image)noexcept{return !pc_scene_inverse_cache_enabled()||image.inverse_cache.prepare();}
inline void pc_scene_draw_release(PcSceneDrawImage& image)noexcept{image.inverse_cache.release();image.inverse_stats={};}
inline void pc_scene_draw_inverse_report(std::FILE* output,const PcSceneDrawImage& image){pc_scene_inverse_report(output,"device",image.inverse_stats);}
inline void pc_scene_draw_vs(PcSceneDrawImage& image,unsigned reg,const float* values,unsigned count=1u){
    if(!std::memcmp(image.vs[reg].data(),values,count*16u))return;
    std::memcpy(image.vs[reg].data(),values,count*16u);
    image.vs_dirty_lo=std::min(image.vs_dirty_lo,reg);image.vs_dirty_hi=std::max(image.vs_dirty_hi,reg+count);
}
inline void pc_scene_draw_vs(PcSceneDrawImage& image,unsigned reg,const native_course_api::SceneVector& value){pc_scene_draw_vs(image,reg,value.data());}
inline void pc_scene_draw_ps(PcSceneDrawImage& image,unsigned reg,const native_course_api::SceneVector& value){
    if(!std::memcmp(image.ps[reg].data(),value.data(),16u))return;
    image.ps[reg]=value;image.ps_dirty_mask|=1u<<reg;
}
inline void pc_scene_draw_uploads_consumed(PcSceneDrawImage& image)noexcept{image.vs_dirty_lo=256u;image.vs_dirty_hi=image.ps_dirty_mask=0u;}

inline native_course_api::SceneVector pc_scene_draw_argb(std::uint32_t value,bool arcade,float scale){
    const auto channel=[&](unsigned byte){return arcade?(byte==255u?0.f:float(byte)/255.f):
        driving::x87_float(driving::X87Render(std::int32_t(byte))*scale);};
    return {channel((value>>16)&255u),channel((value>>8)&255u),channel(value&255u),channel(value>>24)};
}

// Seed the image from the backend's current shader-read constants ONCE before
// calling this function. Unnamed/unwritten constants retain that seed. Continue
// never reseeds either history or the native image from compatibility storage.
inline void pc_scene_draw_begin(PcSceneDrawImage& image,native_course_api::SceneHistory& history,
        const native_course_api::SceneInputs& inputs,const native_course_api::ScenePass& pass){
    using namespace d3d9;using namespace native_course_api;
    if(pass.history_mode==SceneHistoryMode::Continue)return;
    image.vs_dirty_lo=0u;image.vs_dirty_hi=256u;image.ps_dirty_mask=255u;
    if(pass.history_mode!=SceneHistoryMode::Continue){
        history=pass.incoming;image.packed_colours=inputs.packed_stage_colours;image.ps=inputs.stage_colours;
        image.restore_light_range=(history.pixel_variant&4u)!=0u;
        image.vs[0]=inputs.arithmetic_terms[0];image.vs[1]=inputs.arithmetic_terms[1];
        image.vs[7]=history.animation.blend;image.vs[9]=history.raster.reflection_colour;
        image.vs[10]=inputs.reflection_projection;image.vs[12]=inputs.fog.vertex;
        image.vs[17]=history.eye_object;image.vs[26]=inputs.environment_diffuse;image.vs[27]=inputs.environment_ambient;
        for(unsigned k=0;k<7u;++k)image.vs[37u+k]=history.light_vectors[k];
        std::memcpy(image.vs[64].data(),history.clip_transform.data(),64);
        for(unsigned k=1;k<5u;++k)image.vs[43u+k]=inputs.lights[k].attenuation_terms;
        image.vs[48]=inputs.lights[1].cone_terms;image.vs[49]=inputs.lights[2].cone_terms;
    }
    image.alpha_scale_word=pass.alpha_scale_word;image.material_alpha_test=pass.material_alpha_test;
    image.colour_write=pass.material_colour_write;image.colour_write_rgb=pass.material_colour_write_rgb;
    auto& r=image.render;
    r[RS_ZENABLE]=pass.depth_enabled;r[RS_ZWRITEENABLE]=pass.depth_write;r[RS_ZFUNC]=pass.depth_compare;
    r[RS_STENCILENABLE]=pass.stencil_enabled;r[185]=pass.two_sided_stencil;
    r[57]=pass.stencil_reference;r[58]=pass.stencil_read_mask;r[59]=pass.stencil_write_mask;
    r[56]=pass.stencil[0].compare;r[53]=pass.stencil[0].fail;r[54]=pass.stencil[0].depth_fail;r[55]=pass.stencil[0].pass;
    r[189]=pass.stencil[1].compare;r[186]=pass.stencil[1].fail;r[187]=pass.stencil[1].depth_fail;r[188]=pass.stencil[1].pass;
    r[RS_SLOPESCALEDEPTHBIAS]=pass.depth_slope_bias_word;r[RS_FILLMODE]=pass.fill_mode;
    r[RS_ALPHABLENDENABLE]=pass.blend_enabled;r[RS_ALPHATESTENABLE]=pass.alpha_test;r[RS_ALPHAFUNC]=pass.alpha_compare;
    r[RS_SEPARATEALPHABLENDENABLE]=pass.separate_alpha_blend;r[RS_SRCBLENDALPHA]=pass.source_alpha_blend;
    r[RS_DESTBLENDALPHA]=pass.destination_alpha_blend;r[RS_BLENDOPALPHA]=pass.alpha_blend_operation;
    r[193]=pass.blend_constant_rgba;r[RS_COLORWRITEENABLE]=pass.colour_write_mask;r[RS_ALPHAREF]=pass.alpha_reference;
    r[RS_FOGTABLEMODE]=inputs.fog.mode;r[RS_FOGCOLOR]=inputs.fog.colour_rgba;
    r[RS_FOGSTART]=render_state::bits(inputs.fog.start);r[RS_FOGEND]=render_state::bits(inputs.fog.end);r[RS_FOGDENSITY]=render_state::bits(inputs.fog.density);
}

inline void pc_scene_draw_instance(PcSceneDrawImage& image,native_course_api::SceneHistory& history,
        const native_course_api::SceneInputs& inputs,const PcSceneDrawPrograms&,
        const native_course_api::SceneInstance& instance,const PcSceneTextureResolver& resolver){
    using namespace native_course_api;image.texture_resolver=&resolver;
    if(!(instance.flags&SceneKeepWorld)){
        const auto object=pc_scene_object_uniforms(inputs,instance.world,history.inverse_world,false,
            pc_scene_inverse_cache_enabled()?&image.inverse_cache:nullptr,pc_scene_inverse_observer(image.inverse_stats));
        history.world=instance.world;history.world_view=object.world_view;history.clip_transform=object.clip_transform;history.eye_object=object.eye;
        pc_scene_draw_vs(image,64u,object.clip_transform.data(),4u);pc_scene_draw_vs(image,17u,object.eye);
        for(unsigned k=0;k<7u;++k)if(object.light_vector_mask&(1u<<k)){history.light_vectors[k]=object.light_vectors[k];pc_scene_draw_vs(image,37u+k,object.light_vectors[k]);}
    }
    history.animation=instance.animation;pc_scene_draw_vs(image,7u,instance.animation.blend);
}

// Call for every primitive, including zero-draw primitives. A static primitive
// does not clear stream 1 left by an earlier animated primitive.
inline void pc_scene_draw_primitive(PcSceneDrawImage& image,const native_course_api::SceneHistory& history,
        const PcSceneDrawPrograms& programs,const native_course_api::SceneInstance& instance,unsigned primitive){
    const auto& p=programs.source->objects.at(instance.object).meshes.at(instance.mesh).primitives.at(primitive);
    const auto frame=history.animation.frame%p.frames;image.stream[0]=p.vertex_buffers[frame];image.stride[0]=p.stride;
    if(p.frames>1u){image.stream[1]=p.vertex_buffers[(frame+1u)%p.frames];image.stride[1]=p.stride;}
}

// draw is local to the primitive/pass, as in the original PMT record. The
// backend emits its native indexed command using that retained geometry.
inline void pc_scene_draw_step(PcSceneDrawImage& image,native_course_api::SceneHistory& h,
        const native_course_api::SceneInputs& inputs,const PcSceneDrawPrograms& programs,
        const native_course_api::SceneInstance& instance,unsigned primitive,unsigned draw){
    using namespace native_course_api;using namespace d3d9;
    const auto& mesh=programs.source->objects.at(instance.object).meshes.at(instance.mesh);
    const auto pass=programs.pass;const auto& p=mesh.primitives.at(primitive);
    if(pass>1u)throw std::logic_error("Native evaluator has no material pass");
    if(draw>=p.draw_count[pass])throw std::logic_error("Native draw outside primitive");
    const auto& source=mesh.draws[pass].at(p.first_draw[pass]+draw);
    const auto index=programs.material_of.at(instance.object).at(source.material);
    if(index>=programs.material_count)throw std::logic_error("Missing native material");
    const auto& m=programs.materials[index];image.material_index=index;
    if((m.source_flags&0x780000u)||m.layers[0].texture_slot==PcSceneNone||m.layers[1].texture_slot!=PcSceneNone||
       m.layers[2].texture_slot!=PcSceneNone||(m.layers[0].source_flags&0xafu)||instance.flags&~SceneKeepWorld)
        throw std::logic_error("Native evaluator requires the qualified mode-zero domain");
    image.vertex_shader=m.source_vertex_shader;image.declaration=m.source_declaration;image.indices=source.index_buffer;
    bool dirty=h.pixel_dirty!=0u;
    const bool arcade=bool(m.policy_flags&ArcadeLighting),restore=bool(m.policy_flags&RestoreLightRange);
    if(bool(h.combiner_style)!=arcade){
        h.combiner_style=unsigned(arcade);
        for(unsigned k=0;k<8u;++k)pc_scene_draw_ps(image,k,pc_scene_draw_argb(image.packed_colours[k],arcade&&!image.legacy_arcade_bytes,programs.byte_scale));
        h.colour_index=PcSceneUnknown;h.colour_source_key=~std::uint64_t{0};
    }
    const auto request=restore?m.light_request:0u;
    if(image.restore_light_range!=restore||h.specular_request!=request){
        image.restore_light_range=restore;h.specular_request=request;h.specular_variant=0u;
        h.pixel_colour_mode[0]=PcSceneUnknown;h.layer_flags[0]|=0x3e00000u;dirty=true;
    }
    pc_scene_cube_sampler_leave(h,false);pc_scene_material_raster(h,m,inputs,false);
    const auto effects=pc_scene_material_modes(h,m,inputs,0u);unsigned identity=effects.identity_texture_matrices;
    for(unsigned stage=0;stage<3u;++stage){
        const auto& layer=m.layers[stage];const auto previous=h.texture_keys[stage];
        if(layer.texture_slot==PcSceneNone){
            if(previous!=PcSceneNone){
                if(h.pixel_texture_bound[stage]||h.pixel_colour_mode[stage]!=3u||h.pixel_alpha_mode[stage]!=3u)dirty=true;
                h.pixel_texture_bound[stage]=0;h.pixel_colour_mode[stage]=h.pixel_alpha_mode[stage]=3u;identity|=1u<<stage;
            }
            pc_scene_material_layer(h,layer,stage,0u,PcSceneNone,inputs,false);continue;
        }
        if(layer.texture_slot>=programs.texture_count)throw std::logic_error("Native texture slot outside owner");
        auto texture=programs.textures[layer.texture_slot].handle;auto key=layer.texture_slot|instance.texture_key_prefix;
        for(unsigned k=0;k<instance.override_count;++k){const auto& value=instance.overrides[k];
            if(value.material!=source.material||value.stage!=stage)continue;key=value.source_key;
            if(previous==key)texture=h.texture_handles[stage];
            else if(value.texture.slot==PcSceneNone)texture=0u;
            else if(!image.texture_resolver||!(*image.texture_resolver)(value.texture,texture))throw std::logic_error("Missing retained native texture owner");
        }
        if(previous!=key){if(h.pixel_texture_bound[stage]!=1u)dirty=true;h.pixel_texture_bound[stage]=1u;}
        auto changed=h.layer_flags[stage]^layer.source_flags;
        if(h.filter_dirty_mask&(1u<<stage))changed|=0x1f0000u;
        if(bool(h.authored_filter_mask&(1u<<stage)))changed|=0x70000u;
        if((~layer.source_flags&changed)&0x8eu)identity|=1u<<stage;
        pc_scene_material_layer(h,layer,stage,texture,key,inputs,false);
        const auto disabled_coordinates=(~layer.source_flags&changed)&0xafu;
        const bool alpha_transition=(changed&0x3e00000u)||(disabled_coordinates&0xaeu);
        if(alpha_transition||(disabled_coordinates&1u)){
            // The qualified compiler admits exactly MODULATE stage zero.
            unsigned mode=4u;
            if(restore){const bool half=h.specular_request==1u;if(half)mode=5u;
                if(h.specular_variant!=unsigned(half))dirty=true;h.specular_variant=unsigned(half);}
            if(h.pixel_colour_mode[stage]!=mode){h.pixel_colour_mode[stage]=mode;dirty=true;
                if(!restore){h.specular_variant=0u;if(mode==4u&&h.specular_request==1u)h.specular_variant=1u;}}
            if(alpha_transition&&h.pixel_alpha_mode[stage]!=4u){h.pixel_alpha_mode[stage]=4u;dirty=true;}
        }
    }
    const auto source_key=(std::uint64_t(programs.source->resource)<<32)|std::uint32_t(0x18u+instance.object*sizeof(pmt_records::PmtObject));
    if(h.colour_index!=m.colour_index||h.colour_source_key!=source_key||h.diffuse_alpha_override){
        const bool ambient=h.colour_index==PcSceneUnknown;
        const auto uniforms=pc_scene_material_uniforms(m,inputs,render_state::f32(image.alpha_scale_word),h.material_stack,ambient);
        pc_scene_draw_vs(image,18u,uniforms.diffuse);pc_scene_draw_vs(image,19u,uniforms.ambient);pc_scene_draw_vs(image,20u,uniforms.emissive);
        for(unsigned k=0;k<5u;++k)if(uniforms.light_mask&(1u<<k))pc_scene_draw_vs(image,32u+k,uniforms.specular[k]);
        h.material_stack=uniforms.stack;
        if(ambient)for(unsigned k=0;k<3u;++k){h.ambient_pixel[k]=uniforms.ambient_pixel[k];pc_scene_draw_ps(image,k,uniforms.ambient_pixel[k]);}
        h.colour_index=m.colour_index;h.colour_source_key=source_key;h.diffuse_alpha_override=0u;h.exposure=uniforms.exposure;
        const auto packed=uniforms.exposure<<24;
        if(image.packed_colours[7]!=packed){image.packed_colours[7]=packed;dirty=true;
            pc_scene_draw_ps(image,7u,pc_scene_draw_argb(packed,arcade&&!image.legacy_arcade_bytes,programs.byte_scale));}
    }
    const auto skip=unsigned(bool(m.policy_flags&SkipFinalAlpha));
    const auto variant=(m.policy_flags&Pixel14?1u:0u)|(m.policy_flags&Glow?2u:0u)|(restore?4u:0u)|(arcade?8u:0u);
    if(h.pixel_skip_final!=skip||h.pixel_variant!=variant)dirty=true;
    h.pixel_skip_final=skip;h.pixel_variant=variant;
    if(dirty){
        image.pixel_shader=m.source_pixel_shader;
        const bool half=h.specular_variant!=0u;
        if((half&&(!h.specular_colours||restore))||(!half&&h.specular_colours)){
            h.specular_colours=unsigned(half);pc_scene_draw_vs(image,16u,programs.light_scale[half?1u:0u]);
            for(unsigned k=0;k<5u;++k)if(inputs.lights[k].enabled)pc_scene_draw_vs(image,21u+k,half?inputs.lights[k].scaled_specular:inputs.lights[k].diffuse);
        }
        h.applied_pixel_mode=0u;
    }
    h.pixel_dirty=0u;
    if(image.material_alpha_test){image.render[RS_COLORWRITEENABLE]=skip?image.colour_write_rgb:image.colour_write;
        image.render[RS_ALPHAREF]=m.policy_flags&Glow?enhancements::sky_glow_alpha_ref(bool(m.policy_flags&ExposureOutput),h.exposure):0x80u;}
    auto& r=image.render;r[RS_SPECULARENABLE]=h.raster.specular_enable;r[RS_CULLMODE]=h.raster.cull_mode;
    r[RS_FOGENABLE]=h.raster.fog_enable;r[RS_SRCBLEND]=h.raster.source_blend;r[RS_DESTBLEND]=h.raster.destination_blend;
    r[RS_BLENDOP]=h.raster.blend_operation;r[RS_DEPTHBIAS]=h.raster.base_depth_bias_word;pc_scene_draw_vs(image,9u,h.raster.reflection_colour);
    if(m.facade_depth_bias)r[RS_DEPTHBIAS]=render_state::bits(render_state::f32(r[RS_DEPTHBIAS])+m.facade_depth_bias);
    for(unsigned stage=0;stage<4u;++stage){image.textures[stage]=h.texture_handles[stage];image.samplers[stage]=pc_scene_sampler_export(h.samplers[stage]);}
    static constexpr SceneMatrix identity_matrix{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    for(unsigned stage=0;stage<3u;++stage)if(identity&(1u<<stage))pc_scene_draw_vs(image,68u+stage*4u,identity_matrix.data(),4u);
}
}
