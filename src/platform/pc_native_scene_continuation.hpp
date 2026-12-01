#pragma once
// Lazy interoperability for the first qualified direct mode-zero cohort.
// Accepted submissions append only instance inputs. The first real legacy
// consumer reduces their compiled history and derives the final live values;
// intermediate world/light/material calculations and setter streams are omitted.
#include "platform/pc_native_scene_runtime.hpp"
#include "platform/pc_native_scene_inputs.hpp"
#include "platform/pc_render_state_access.hpp"
#include "enhancements/sky_glow.hpp"
#include "platform/pc_native_scene_stats.hpp"

namespace outrun::platform {
struct PcSceneContinuation {
    struct Entry {
        std::shared_ptr<PcNativeScenePublication> owner;
        native_course_api::SceneInstance instance;
        std::uint32_t node_flags{},matrix_tag{},matrix_index{};
    };
    std::vector<Entry> entries;
    native_course_api::SceneInputs inputs;
    native_course_api::SceneHistory incoming;
    std::uint32_t alpha_scale_word{};
    bool active{};
    const PcSceneInstanceStorage* texture_sources{};
    std::uint64_t reduced_draws{},world_derivations{},colour_derivations{},boundaries{},inverse_attempts{};
    void reserve(std::size_t count){entries.reserve(count);}
    void begin_seeded(const native_course_api::SceneInputs& environment,const native_course_api::SceneHistory& history,std::uint32_t alpha_scale){
        inputs=environment;incoming=history;alpha_scale_word=alpha_scale;entries.clear();active=true;
    }
    void begin(PcRenderGlobals& globals,const PcD3D9StateDevice& mirror,const native_course_api::SceneInputs& environment){
        begin_seeded(environment,pc_scene_history_seed(globals,mirror),globals.pixel_for_native_inputs().alpha_scale);
    }
    bool can_append()const noexcept{return entries.size()<entries.capacity();}
    void append(std::shared_ptr<PcNativeScenePublication> owner,const native_course_api::SceneInstance& instance,
            std::uint32_t flags,std::uint32_t tag,std::uint32_t matrix)noexcept{
        // reserve() is completed before transport acceptance. Override arrays
        // stay owned by the queue's PcSceneInstanceStorage until apply().
        entries.push_back({std::move(owner),instance,flags,tag,matrix});
    }
    static native_course_api::SceneVector argb(std::uint32_t value,bool arcade,float scale){
        using X=driving::X87Render;
        const auto channel=[&](unsigned byte){
            if(arcade)return byte==255u?0.f:float(byte)/255.f;
            return driving::x87_float(X(std::int32_t(byte))*scale);
        };
        return {channel((value>>16)&255u),channel((value>>8)&255u),channel(value&255u),channel(value>>24)};
    }
    // Preflight this domain before accepting any part of the cohort. Fixed
    // shaders, special coordinate programs, palettes and near/cube draws are
    // separate pending domains; they retain the original complete path.
    static bool supported(const PcNativeScenePublication& owner,unsigned object,unsigned mesh,unsigned pass)noexcept{
        if(pass>1u||object>=owner.source->objects.size()||mesh>=owner.source->objects[object].meshes.size())return false;
        return owner.direct_mode_zero[object][mesh];
    }
    void apply(PcFlushContext& context,PcRenderStateAccess& device,bool& restore_light_range,bool& arcade_combiner,
            std::uint32_t& diffuse_alpha_override){
        using namespace native_course_api;
        if(!active||entries.empty()){active=false;return;}
        auto& globals=context.g;auto& material_cache=globals.material();auto& pixel=globals.pixel_for_direct_scene();
        auto& animation=globals.animation();auto& transform=globals.transform();
        const bool profile_boundary=pc_scene_cpu_profile_enabled();
        PcSceneBoundaryScope reduce_timing(PcSceneBoundaryPhase::Reduce,profile_boundary);
        auto history=incoming;auto pixel_colours=inputs.stage_colours;auto packed=inputs.packed_stage_colours;
        const auto byte_scale=render_state::f32(pc_shader_data_u32(0x6280bcu));
        const bool legacy_arcade_bytes=OR2_ENV_ON("OR2_ARCADE_LEGACY_COMBINER_BYTE255");
        const SceneMaterial* last_material=nullptr;const SceneMaterial* last_colour=nullptr;const SceneMaterial* last_ambient=nullptr;
        bool world_updated=false;
        bool clear_animation_latches=false;std::uint32_t identity_matrices=0,type_resets=0;
        std::uint32_t stream0=0,stream0_stride=0,stream1=0,stream1_stride=0;bool stream1_written=false;
        globals.materialize_pixel_block();
        bool program_changed=false;bool dirty=pixel.dirty!=0u;auto applied_mode=pixel.applied_mode;auto variant=globals.pixel_variant;
        bool skip_final=globals.shader().skip_final();
        for(const auto& entry:entries){
            const auto& owner=*entry.owner;const auto& instance=entry.instance;
            world_updated=world_updated||!(instance.flags&SceneKeepWorld);
            if(entry.node_flags&0x20u)history.animation=instance.animation;
            const auto& object=owner.source->objects[instance.object];
            const auto source_key=(std::uint64_t(owner.source->resource)<<32)|std::uint32_t(0x18u+instance.object*sizeof(pmt_records::PmtObject));
            for(const auto& primitive:object.meshes[instance.mesh].primitives){
                const auto frame=history.animation.frame%primitive.frames;
                stream0=primitive.vertex_buffers[frame];stream0_stride=primitive.stride;
                if(primitive.frames>1u){stream1=primitive.vertex_buffers[(frame+1u)%primitive.frames];stream1_stride=primitive.stride;stream1_written=true;}
            }
            for(const auto& draw:object.meshes[instance.mesh].draws[owner.materials.front().pass]){
                ++reduced_draws;
                const auto index=owner.material_of[instance.object][draw.material];const auto& m=owner.materials[index];
                last_material=&m;
                const bool arcade=bool(m.policy_flags&ArcadeLighting),restore=bool(m.policy_flags&RestoreLightRange);
                if(bool(history.combiner_style)!=arcade){
                    history.combiner_style=unsigned(arcade);
                    for(unsigned k=0;k<8u;++k)pixel_colours[k]=argb(packed[k],arcade&&!legacy_arcade_bytes,byte_scale);
                    history.colour_index=PcSceneUnknown;history.colour_source_key=~std::uint64_t{0};
                }
                const auto request=restore?m.light_request:0u;
                if(restore_light_range!=restore||history.specular_request!=request){
                    restore_light_range=restore;history.specular_request=request;history.specular_variant=0u;
                    pixel.colour_mode[0]=PcSceneUnknown;history.layer_flags[0]|=0x3e00000u;dirty=true;
                }
                if(!m.light_request)clear_animation_latches=true;
                pc_scene_material_raster(history,m,inputs,false);
                (void)pc_scene_material_modes(history,m,inputs,0u);
                for(unsigned stage=0;stage<3u;++stage){
                    const auto& layer=m.layers[stage];const auto previous_key=history.texture_keys[stage];
                    const auto previous_flags=history.layer_flags[stage];
                    if(layer.texture_slot==PcSceneNone){
                        if(previous_key!=PcSceneNone){
                            if(pixel.texture[stage].bound||pixel.colour_mode[stage]!=3u||pixel.alpha_mode[stage]!=3u)dirty=true;
                            pixel.texture[stage].bound=0u;pixel.colour_mode[stage]=3u;pixel.stage[stage].colour_count=0u;
                            pixel.alpha_mode[stage]=3u;pixel.stage[stage].alpha_count=1u;
                            pixel.stage[stage].entry[0].alpha_op=0x1c301010u;pixel.stage[stage].entry[0].alpha_arg=0xc0u;
                            identity_matrices|=1u<<stage;
                        }
                        pc_scene_material_layer(history,layer,stage,0u,PcSceneNone,inputs,false);continue;
                    }
                    auto texture=owner.textures[layer.texture_slot].handle;auto key=layer.texture_slot|instance.texture_key_prefix;
                    for(unsigned k=0;k<instance.override_count;++k){const auto& value=instance.overrides[k];
                        if(value.material!=draw.material||value.stage!=stage)continue;
                        key=value.source_key;
                        if(value.texture.slot==PcSceneNone)texture=0u;
                        else{
                            // The explicit alternative owner is retained by the
                            // queue. Resolve its handle without any bank callback.
                            bool resolved=false;
                            if(texture_sources)for(std::size_t set=0;set<texture_sources->alternatives_used&&!resolved;++set)
                                for(const auto& candidate:texture_sources->alternatives[set].owners)
                                    if(candidate->registration.owner.device_namespace==value.texture.owner.device_namespace&&
                                       candidate->registration.owner.slot==value.texture.owner.slot&&candidate->registration.owner.generation==value.texture.owner.generation&&
                                       value.texture.slot<candidate->textures.size()){
                                        texture=candidate->textures[value.texture.slot].handle;resolved=true;break;
                                    }
                            if(!resolved)throw std::logic_error("Direct continuation requires retained alternative texture owner");
                        }
                    }
                    if(previous_key!=key){if(pixel.texture[stage].bound!=1u)dirty=true;pixel.texture[stage].bound=1u;}
                    const auto changed=previous_flags^layer.source_flags;
                    if((~layer.source_flags&changed)&0x8eu){identity_matrices|=1u<<stage;type_resets|=1u<<stage;}
                    if(changed&0xf0000000u)type_resets|=1u<<stage;
                    pc_scene_material_layer(history,layer,stage,texture,key,inputs,false);
                    // This compiled family has one ordinary MODULATE stage.
                    // Its shader/request transition forces the corresponding
                    // immutable stage program, not the original stage VM.
                    unsigned mode=4u;
                    if(restore){
                        const bool half=history.specular_request==1u;if(half)mode=5u;
                        if(history.specular_variant!=unsigned(half))dirty=true;history.specular_variant=unsigned(half);
                    }
                    if(pixel.colour_mode[0]!=mode){
                        pixel.colour_mode[0]=mode;dirty=true;
                        if(!restore){history.specular_variant=0u;if(mode==4u&&history.specular_request==1u)history.specular_variant=1u;}
                    }
                    if(pixel.alpha_mode[0]!=4u)dirty=true;
                    pixel.stage[0].colour_count=pixel.stage[0].alpha_count=1u;pixel.alpha_mode[0]=4u;
                    auto& op=pixel.stage[0].entry[0];op.colour_op=0x08040000u;
                    op.colour_arg=history.specular_variant?0x100c0u:0xc0u;op.alpha_op=0x18141010u;op.alpha_arg=0xc0u;
                }
                if(history.colour_index!=m.colour_index||history.colour_source_key!=source_key||diffuse_alpha_override){
                    if(history.colour_index==PcSceneUnknown)last_ambient=&m;
                    last_colour=&m;history.colour_index=m.colour_index;history.colour_source_key=source_key;diffuse_alpha_override=0u;
                    history.exposure=alpha_scale_word==render_state::bits(1.f)?owner.unit_exposures[index]:
                        pc_scene_material_uniforms(m,SceneInputs{},render_state::f32(alpha_scale_word),SceneVector{},false).exposure;
                    const auto exposure=history.exposure<<24;
                    if(packed[7]!=exposure){dirty=true;packed[7]=exposure;pixel_colours[7]=argb(exposure,bool(history.combiner_style)&&!legacy_arcade_bytes,byte_scale);}
                }
                const bool next_skip=bool(m.policy_flags&SkipFinalAlpha);
                const auto next_variant=(m.policy_flags&Pixel14?1u:0u)|(m.policy_flags&Glow?2u:0u)|
                    (m.policy_flags&RestoreLightRange?4u:0u)|(m.policy_flags&ArcadeLighting?8u:0u);
                if(skip_final!=next_skip||variant!=next_variant)dirty=true;
                skip_final=next_skip;variant=next_variant;
                if(dirty){program_changed=true;history.specular_colours=history.specular_variant?1u:0u;applied_mode=0u;dirty=false;}
            }
        }
        reduce_timing.finish();
        const auto& last=entries.back();
        if(world_updated){
        auto inverse=incoming.inverse_world;
        // Failed inverse retains the previous successful world. Find that carry
        // backwards; do not derive every preceding object's eye/light vectors.
        {
        PcSceneBoundaryScope inverse_timing(PcSceneBoundaryPhase::Inverse,profile_boundary);
        for(auto it=entries.rbegin();it!=entries.rend();++it){
            if(it->instance.flags&SceneKeepWorld)continue;
            auto candidate=incoming.inverse_world;++inverse_attempts;
            auto* observer=pc_scene_inverse_observer(pc_scene_producer_inverse_stats());bool ok;
            if(pc_scene_inverse_cache_enabled())ok=globals.world_inverse_cache.inverse_prepared(candidate,it->instance.world,observer);
            else{if(observer){++observer->requests;++observer->calculations;}ok=driving::render_math::matrix_inverse(candidate,it->instance.world);}
            if(ok){inverse=candidate;break;}
        }
        }
        PcSceneBoundaryScope object_timing(PcSceneBoundaryPhase::Object,profile_boundary);
        const auto object=pc_scene_object_uniforms(inputs,last.instance.world,inverse,true);++world_derivations;
        render_state::store(transform.slot[6],last.instance.world);render_state::store(transform.inverse_world,object.inverse_world);
        render_state::store(transform.world_view,object.world_view);
        render_state::store(transform.world_view_projection,driving::pc_d3dx_matrix_transpose(object.clip_transform));
        device.vertex_constants(64u,object.clip_transform.data(),4u);device.vertex_constants(17u,object.eye.data(),1u);
        for(unsigned k=0;k<7u;++k)if(object.light_vector_mask&(1u<<k))device.vertex_constants(37u+k,object.light_vectors[k].data(),1u);
        }
        {
        PcSceneBoundaryScope colour_timing(PcSceneBoundaryPhase::Colour,profile_boundary);
        if(last_colour){
            const auto uniforms=pc_scene_material_uniforms(*last_colour,inputs,render_state::f32(alpha_scale_word),incoming.material_stack,false);++colour_derivations;
            device.vertex_constants(18u,uniforms.diffuse.data(),1u);device.vertex_constants(19u,uniforms.ambient.data(),1u);device.vertex_constants(20u,uniforms.emissive.data(),1u);
            for(unsigned k=0;k<5u;++k)if(uniforms.light_mask&(1u<<k))device.vertex_constants(32u+k,uniforms.specular[k].data(),1u);
            globals.stack_410dd0=uniforms.stack;
        }
        if(last_ambient){
            const auto uniforms=pc_scene_material_uniforms(*last_ambient,inputs,render_state::f32(alpha_scale_word),incoming.material_stack,true);++colour_derivations;
            for(unsigned k=0;k<3u;++k)pixel_colours[k]=uniforms.ambient_pixel[k];
        }
        }
        const auto& final=*last_material;const bool skip=bool(final.policy_flags&SkipFinalAlpha);
        {
        PcSceneBoundaryScope restore_timing(PcSceneBoundaryPhase::Restore,profile_boundary);
        animation.frame=history.animation.frame;device.vertex_constants(7u,history.animation.blend.data(),1u);
        animation.specular_request=history.specular_request;animation.specular_variant=history.specular_variant;animation.specular_colours=history.specular_colours;
        if(clear_animation_latches){animation.unknown_89ede8=animation.unknown_89ede0[0]=0u;}
        const auto vector_at=[](unsigned address){SceneVector out;for(unsigned k=0;k<4u;++k)out[k]=render_state::f32(pc_shader_data_u32(address+k*4u));return out;};
        const auto light_scale=vector_at(history.specular_colours?0x6222dcu:0x6222ccu);device.vertex_constants(16u,light_scale.data(),1u);
        for(unsigned k=0;k<5u;++k)if(inputs.lights[k].enabled){
            const auto& colour=history.specular_colours?inputs.lights[k].scaled_specular:inputs.lights[k].diffuse;device.vertex_constants(21u+k,colour.data(),1u);
        }
        for(unsigned stage=0;stage<3u;++stage)if(identity_matrices&(1u<<stage)){
            static constexpr SceneMatrix identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
            transform.texture_matrix_mode[stage]=transform.texture_matrix_eye[stage]=0u;
            
            device.vertex_constants(68u+stage*4u,identity.data(),4u);
        }
        for(unsigned stage=0;stage<3u;++stage)if(type_resets&(1u<<stage))transform.texture_matrix_type[stage]=0u;
        material_cache.material_flags=history.material_flags;material_cache.colour_index=history.colour_index;
        if(last_colour)material_cache.object_key=globals.object_key(unsigned(history.colour_source_key>>32),unsigned(history.colour_source_key));
        for(unsigned k=0;k<4u;++k){
            material_cache.texture_key[k]=history.texture_keys[k];material_cache.layer_flags[k]=history.layer_flags[k];
            device.texture(k,history.texture_handles[k]);
            const auto sampler=pc_scene_sampler_export(history.samplers[k]);
            for(unsigned field=1u;field<14u;++field)device.sampler(k,field,sampler[field]);
        }
        globals.sampler_filters_dirty=history.filter_dirty_mask;globals.authored_sampler_mask=history.authored_filter_mask;
        globals.arcade_combiner_constants=bool(history.combiner_style);arcade_combiner=bool(history.combiner_style);globals.sky_exposure=history.exposure;
        pixel.stage[3].entry[0].constant_b=packed[7];
        device.render(d3d9::RS_SPECULARENABLE,history.raster.specular_enable);device.render(d3d9::RS_CULLMODE,history.raster.cull_mode);
        device.render(d3d9::RS_FOGENABLE,history.raster.fog_enable);device.render(d3d9::RS_SRCBLEND,history.raster.source_blend);
        device.render(d3d9::RS_DESTBLEND,history.raster.destination_blend);device.render(d3d9::RS_BLENDOP,history.raster.blend_operation);
        device.render(d3d9::RS_DEPTHBIAS,history.raster.base_depth_bias_word);device.vertex_constants(9u,history.raster.reflection_colour.data(),1u);
        for(unsigned k=0;k<8u;++k)device.pixel_constants(k,pixel_colours[k].data(),1u);
        globals.shader().set_skip_final(std::uint8_t(skip));globals.shader().pixel_shader=final.source_pixel_shader;
        globals.pixel_variant=(final.policy_flags&Pixel14?1u:0u)|(final.policy_flags&Glow?2u:0u)|
            (final.policy_flags&RestoreLightRange?4u:0u)|(final.policy_flags&ArcadeLighting?8u:0u);
        if(program_changed){
            // Native compilation already proves this property. A missing
            // legacy shape-cache entry must not force another block scan.
            globals.pixel_program_exposure=bool(final.policy_flags&ExposureOutput);globals.pixel_program_exposure_known=true;
        }
        }
        {PcSceneBoundaryScope pixel_timing(PcSceneBoundaryPhase::PixelBlock,profile_boundary);
        pc_pixel_program_build_block(pixel,skip);pixel.mode=0u;pixel.applied_mode=applied_mode;pixel.dirty=0u;}
        PcSceneBoundaryScope final_restore_timing(PcSceneBoundaryPhase::Restore,profile_boundary);
        device.vertex_shader(final.source_vertex_shader);device.declaration(final.source_declaration);device.pixel_shader(final.source_pixel_shader);
        if(pixel.alpha_test){
            device.render(d3d9::RS_COLORWRITEENABLE,skip?pixel.colour_write_rgb:pixel.colour_write);
            device.render(d3d9::RS_ALPHAREF,final.policy_flags&Glow?enhancements::sky_glow_alpha_ref(bool(final.policy_flags&ExposureOutput),history.exposure):0x80u);
        }
        const auto& mesh=last.owner->source->objects[last.instance.object].meshes[last.instance.mesh];
        if(stream0)device.stream(0u,stream0,0u,stream0_stride);
        if(stream1_written)device.stream(1u,stream1,0u,stream1_stride);
        const auto pass=last.owner->materials.front().pass;
        device.indices(mesh.draws[pass].back().index_buffer);
        ++boundaries;active=false;entries.clear();
    }
};
}
