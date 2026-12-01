#pragma once
#include "platform/pc_native_scene_compile.hpp"
#include "platform/pc_native_scene_uniforms.hpp"
#include "platform/pc_render_flush.hpp"
#include <cstdio>

namespace outrun::platform {
struct PcNativeScenePublication {
    native_course_api::Transport* transport{};
    std::shared_ptr<const PcNativeCourseBank> source;
    native_course_api::Registration registration;
    std::vector<native_course_api::SceneTexture> textures;
    std::vector<native_course_api::SceneMaterial> materials;
    std::vector<std::uint32_t> unit_exposures;
    std::vector<std::vector<std::uint32_t>> material_of;
    std::vector<std::vector<std::vector<std::uint32_t>>> mesh_materials;
    std::vector<std::vector<bool>> direct_mode_zero;
    std::uint64_t policy_key{};PcSceneCompilePolicy policy;
    std::uint32_t math_profile{},precision{};
    ~PcNativeScenePublication(){
        if(transport)try{transport->retire_scene(registration.owner);}
        catch(...){std::fprintf(stderr,"[native scene] retirement failed\n");}
    }
};
inline std::uint64_t pc_scene_compile_policy_key(const PcSceneCompilePolicy& p,unsigned pass){
    std::uint64_t result=0xcbf29ce484222325ull;
    const auto word=[&](std::uint32_t value){result=(result^value)*0x100000001b3ull;};
    word(pass);word(p.pixel.pixel14);word(p.pixel.glow);word(p.pixel.xbox_lighting);word(p.pixel.stage3_bound);
    word(p.course_geometry_fixes);word(render_state::bits(p.facade_depth_bias));
    word(std::uint32_t(driving::pc_d3dx_cpu_profile()));word(std::uint32_t(driving::x87_precision()));
    for(auto shader:p.fixed_pixel_shaders)word(shader);
    for(const auto& stage:p.pixel.tail){
        word(stage.colour_count);word(stage.alpha_count);
        for(unsigned k=0;k<std::max(stage.colour_count,stage.alpha_count)&&k<9u;++k){
            const auto& e=stage.entry[k];word(e.colour_op);word(e.colour_arg);word(e.alpha_op);word(e.alpha_arg);
        }
    }
    return result;
}
inline bool pc_scene_compile_policy_equal(const PcSceneCompilePolicy& a,const PcSceneCompilePolicy& b)noexcept{
    if(a.pixel.pixel14!=b.pixel.pixel14||a.pixel.glow!=b.pixel.glow||a.pixel.xbox_lighting!=b.pixel.xbox_lighting||
       a.pixel.stage3_bound!=b.pixel.stage3_bound||a.fixed_pixel_shaders!=b.fixed_pixel_shaders||
       a.course_geometry_fixes!=b.course_geometry_fixes||render_state::bits(a.facade_depth_bias)!=render_state::bits(b.facade_depth_bias))return false;
    for(unsigned stage=0;stage<2u;++stage){
        const auto& x=a.pixel.tail[stage];const auto& y=b.pixel.tail[stage];
        if(x.colour_count!=y.colour_count||x.alpha_count!=y.alpha_count)return false;
        for(unsigned k=0;k<std::max(x.colour_count,x.alpha_count)&&k<9u;++k){
            const auto& e=x.entry[k];const auto& f=y.entry[k];
            if(e.colour_op!=f.colour_op||e.colour_arg!=f.colour_arg||e.alpha_op!=f.alpha_op||e.alpha_arg!=f.alpha_arg)return false;
        }
    }
    return true;
}
// Reuse/create the compatibility program at publication, so a later real
// compatibility consumer cannot fail shader allocation after native acceptance.
// Its lifetime is the existing renderer program cache, just like 40B200.
inline std::uint32_t pc_scene_compatibility_shader(PcFlushContext& context,const std::vector<std::uint32_t>& tokens){
    for(const auto& item:context.g.pixel_programs)if(pc_shader_program_tokens(item.second)==tokens)return item.first;
    PcShaderProgram program;if(tokens.empty()||!pc_shader_split(tokens.data(),program))return 0u;
    const auto handle=context.device.create_pixel_shader(tokens.data());if(!handle)return 0u;
    try{
        context.g.pixel_programs.emplace(handle,std::move(program));
        context.g.pixel_shaders_95aeec.push_back({0u,handle,0u});
    }catch(...){context.g.pixel_programs.erase(handle);context.device.release(handle);throw;}
    return handle;
}
inline std::shared_ptr<PcNativeScenePublication> pc_scene_publish(PcFlushContext& context,PcPmtResources& bank,
        const PcSceneCompilePolicy& policy,unsigned pass){
    using namespace native_course_api;
    auto* transport=context.device.native_course_transport();
    if(pass>1u||!transport||!transport->scene_capabilities()||!bank.native_course||
       bank.native_course->identity!=&bank||bank.native_course->revision!=bank.native_course_revision)return {};
    const auto key=pc_scene_compile_policy_key(policy,pass);
    auto& cache=bank.native_scene_publications[pass];
    const auto matches=[&](const auto& candidate){return candidate&&candidate->source==bank.native_course&&candidate->policy_key==key&&candidate->transport==transport&&
        candidate->math_profile==std::uint32_t(driving::pc_d3dx_cpu_profile())&&candidate->precision==std::uint32_t(driving::x87_precision())&&
        pc_scene_compile_policy_equal(candidate->policy,policy);};
    if(matches(cache))return cache;
    for(const auto& family:bank.native_scene_families[pass])if(matches(family)){cache=family;return cache;}
    // Keep the small authored pass families for this bank generation. Alternating
    // ordinary queues must not republish/recompile their immutable programs.
    auto out=std::make_shared<PcNativeScenePublication>();out->source=bank.native_course;out->policy_key=key;out->policy=policy;
    out->math_profile=std::uint32_t(driving::pc_d3dx_cpu_profile());out->precision=std::uint32_t(driving::x87_precision());
    const auto texture_count=pmt_records::pmt_u32(bank.system,8u);
    const auto table=pmt_records::pmt_u32(bank.system,bank.texture_table_24);
    if(texture_count>1048576u||std::uint64_t(table)+std::uint64_t(texture_count)*4u>bank.system.size())return {};
    out->textures.reserve(texture_count);
    for(unsigned k=0;k<texture_count;++k)out->textures.push_back({pc_texture_redirect(pmt_records::pmt_u32(bank.system,table+k*4u)),0u});
    out->material_of.resize(out->source->objects.size());out->mesh_materials.resize(out->source->objects.size());out->direct_mode_zero.resize(out->source->objects.size());
    for(unsigned o=0;o<out->source->objects.size();++o){
        (void)context.g.object_key(out->source->resource,std::uint32_t(0x18u+o*sizeof(pmt_records::PmtObject)));
        const auto& object=out->source->objects[o];auto& mapping=out->material_of[o];mapping.assign(object.materials.size(),PcSceneNone);
        auto& meshes=out->mesh_materials[o];meshes.resize(object.meshes.size());
        std::vector<bool> used(object.materials.size(),false);
        for(unsigned mesh=0;mesh<object.meshes.size();++mesh){
            auto& list=meshes[mesh];
            for(const auto& draw:object.meshes[mesh].draws[pass]){list.push_back(draw.material);if(draw.material<used.size())used[draw.material]=true;}
            std::sort(list.begin(),list.end());list.erase(std::unique(list.begin(),list.end()),list.end());
        }
        for(unsigned m=0;m<object.materials.size();++m){
            if(!used[m])continue;
            const auto& source=object.materials[m];
            if(!source.declaration_known){
                const auto cached=context.g.declaration_sizes.find(source.shader.declaration);
                if(cached!=context.g.declaration_sizes.end()){source.declaration_bytes=cached->second;source.declaration_known=true;}
                else{
                    std::array<PcVertexElement,PcMaxFvfDeclSize> elements{};
                    const auto count=context.device.get_declaration(source.shader.declaration,elements.data());
                    if(count<2u||count>PcMaxFvfDeclSize)continue;
                    const auto& last=elements[count-2u];std::uint32_t bytes=last.offset;
                    switch(last.type){case 0u:bytes+=4u;break;case 1u:bytes+=8u;break;case 2u:case 4u:bytes+=12u;break;default:break;}
                    source.declaration_bytes=bytes;source.declaration_known=true;context.g.declaration_sizes.emplace(source.shader.declaration,bytes);
                }
            }
            SceneMaterial compiled;if(!pc_scene_compile_material(*out->source,o,m,pass,policy,compiled))continue;
            bool valid=true;
            for(const auto& layer:compiled.layers)if(layer.texture_slot!=PcSceneNone&&layer.texture_slot>=texture_count)valid=false;
            if(((compiled.source_flags>>19)&15u)==5u&&compiled.environment_texture_slot>=texture_count)valid=false;
            if(!valid)continue;
            if(!compiled.source_pixel_program.empty()){
                compiled.source_pixel_shader=pc_scene_compatibility_shader(context,compiled.source_pixel_program);
                if(!compiled.source_pixel_shader)continue;
            }
            const auto unit=pc_scene_material_uniforms(compiled,SceneInputs{},1.f,SceneVector{},false).exposure;
            out->unit_exposures.push_back(unit);
            mapping[m]=std::uint32_t(out->materials.size());out->materials.push_back(std::move(compiled));
        }
    }
    if(transport->register_scene_owner(out->source,out->textures,out->materials,out->registration)!=Refusal::None)return {};
    out->transport=transport;
    // Validate the complete admission shape before a producer can omit work.
    if(out->registration.mesh_status.size()!=out->source->objects.size())return {};
    for(unsigned o=0;o<out->source->objects.size();++o){
        out->direct_mode_zero[o].resize(out->source->objects[o].meshes.size(),false);
        const auto& object=out->source->objects[o];auto& admissions=out->registration.mesh_status[o];
        if(admissions.size()!=object.meshes.size())return {};
        for(unsigned m=0;m<object.meshes.size();++m)if(admissions[m][pass]==Refusal::None){
            const auto& mesh=object.meshes[m];
            if(!mesh.valid){admissions[m][pass]=Refusal::UnsupportedResources;continue;}
            for(const auto& draw:mesh.draws[pass])if(draw.material>=out->material_of[o].size()||out->material_of[o][draw.material]==PcSceneNone||
                !object.materials[draw.material].declaration_known||draw.stride!=object.materials[draw.material].declaration_bytes){
                admissions[m][pass]=Refusal::UnsupportedProgram;break;
            }
            bool direct=admissions[m][pass]==Refusal::None;
            for(const auto material:out->mesh_materials[o][m]){
                const auto index=out->material_of[o][material];if(index==PcSceneNone){direct=false;break;}
                const auto& program=out->materials[index];
                if((program.source_flags&0x780000u)||program.layers[0].texture_slot==PcSceneNone||
                   program.layers[1].texture_slot!=PcSceneNone||program.layers[2].texture_slot!=PcSceneNone||
                   (program.layers[0].source_flags&0xafu)||!program.source_pixel_shader){direct=false;break;}
            }
            out->direct_mode_zero[o][m]=direct;
        }
    }
    bank.native_scene_families[pass].push_back(out);cache=out;return out;
}
// A texture-only bank is a valid alternative owner even when it has no native
// geometry. Registration retains its textures; it can never accept an instance.
inline std::shared_ptr<PcNativeScenePublication> pc_scene_texture_publish(PcFlushContext& context,
        PcPmtResources& bank,std::uint32_t resource,unsigned pass,const PcSceneCompilePolicy& policy){
    using namespace native_course_api;
    if(bank.native_course)return pc_scene_publish(context,bank,policy,pass);
    auto* transport=context.device.native_course_transport();
    if(pass>1u||!transport||!(transport->scene_capabilities()&SceneTextureOverrides)||!bank.native_course_revision||!bank.texture_table_24)return {};
    auto& cache=bank.native_scene_publications[pass];
    if(cache&&cache->transport==transport&&cache->source->identity==&bank&&cache->source->revision==bank.native_course_revision&&cache->source->resource==resource)return cache;
    cache.reset();auto result=std::make_shared<PcNativeScenePublication>();
    auto source=std::make_shared<PcNativeCourseBank>();source->identity=&bank;source->revision=bank.native_course_revision;source->resource=resource;result->source=source;
    const auto count=pmt_records::pmt_u32(bank.system,8u);const auto table=pmt_records::pmt_u32(bank.system,bank.texture_table_24);
    if(count>1048576u||std::uint64_t(table)+std::uint64_t(count)*4u>bank.system.size())return {};
    result->textures.reserve(count);for(unsigned k=0;k<count;++k)result->textures.push_back({pc_texture_redirect(pmt_records::pmt_u32(bank.system,table+k*4u)),0u});
    if(transport->register_scene_owner(result->source,result->textures,result->materials,result->registration)!=Refusal::None)return {};
    result->transport=transport;if(!result->registration.mesh_status.empty())return {};
    cache=result;return result;
}
struct PcSceneInstanceStorage {
    native_course_api::SceneInstance instance;
    struct Overrides {
        native_course_api::Owner source_owner;
        std::uint32_t object{},mesh{},list{},colour{},prefix{};
        std::vector<native_course_api::SceneMaterialOverride> values;
        std::vector<std::shared_ptr<PcNativeScenePublication>> owners;
    };
    std::vector<Overrides> alternatives;
    std::size_t alternatives_used{};
    // Answers are immutable only within the certified serial queue. Never
    // inherit a colour-list result from a different queue or custom provider.
    void reset_queue()noexcept{
        for(auto& set:alternatives){set.values.clear();set.owners.clear();}
        alternatives_used=0;instance={};
    }
};
// Assemble live instance inputs before reserve/commit; immutable source layers,
// colours, shader programs and static state are never interpreted here.
inline bool pc_scene_instance(PcFlushContext& context,const PcNativeScenePublication& publication,
        const PcNativeCourseSelection& selected,const pmt_records::DrawEntry& entry,std::uint32_t flags,
        const native_course_api::SceneMatrix& world,const native_course_api::SceneAnimation& incoming,
        PcSceneInstanceStorage& storage){
    using namespace native_course_api;
    if(!context.material_programs_safe||!context.surface_buffers_safe||!selected.object||!selected.mesh||
       entry.pass>1u||entry.flags||entry.palette_count!=1u||entry.morph_target)return false;
    if(entry.object<0x18u||(entry.object-0x18u)%sizeof(pmt_records::PmtObject))return false;
    const auto object=(entry.object-0x18u)/sizeof(pmt_records::PmtObject);
    if(object>=publication.source->objects.size()||selected.object!=&publication.source->objects[object])return false;
    const auto mesh=selected.mesh_index;
    if(mesh>=selected.object->meshes.size()||selected.mesh!=&selected.object->meshes[mesh])return false;
    if(mesh>=publication.registration.mesh_status[object].size()||publication.registration.mesh_status[object][mesh][entry.pass]!=Refusal::None)return false;
    auto& out=storage.instance;out={};
    out.object=std::uint32_t(object);out.mesh=mesh;out.texture_key_prefix=entry.id_high;out.world=world;out.animation=incoming;
    if(flags&0x20u){
        if(entry.node<selected.object->header.nodes||(entry.node-selected.object->header.nodes)%sizeof(pmt_records::PmtNode))return false;
        const auto index=(entry.node-selected.object->header.nodes)/sizeof(pmt_records::PmtNode);
        if(index>=selected.object->nodes.size())return false;
        const auto selector=selected.object->nodes[index].animation_index;
        if(selector<0x400u){
            const auto& animation=context.g.animation();const auto& item=animation.table[selector];
            float sample=render_state::f32(pc_shader_data_u32(0x619a34u));
            if(std::int32_t(item.count)>0){
                const auto at=std::uint64_t(item.unknown)+std::uint32_t(item.base+animation.clock)%item.count;
                if(at>=context.g.animation_values.size())return false;
                sample=context.g.animation_values[std::size_t(at)];
            }
            out.animation=pc_scene_animation_sample(sample);
        }
    }
    if(entry.colour_list&&context.colour_alt){
        const auto equal=[](Owner a,Owner b){return a.device_namespace==b.device_namespace&&a.slot==b.slot&&a.generation==b.generation;};
        PcSceneInstanceStorage::Overrides* found=nullptr;
        for(std::size_t k=0;k<storage.alternatives_used;++k){auto& value=storage.alternatives[k];
            if(equal(value.source_owner,publication.registration.owner)&&value.object==object&&value.mesh==mesh&&
               value.list==entry.colour_list&&value.colour==entry.colour&&value.prefix==entry.id_high){found=&value;break;}
        }
        if(!found){
            if(storage.alternatives_used==storage.alternatives.size())storage.alternatives.emplace_back();
            auto& value=storage.alternatives[storage.alternatives_used];
            value.source_owner=publication.registration.owner;value.object=std::uint32_t(object);value.mesh=mesh;
            value.list=entry.colour_list;value.colour=entry.colour;value.prefix=entry.id_high;
            value.values.clear();value.owners.clear();
            for(const auto material:publication.mesh_materials[object][mesh]){
                const auto slot=publication.material_of[object][material];if(slot==PcSceneNone)return false;
                const auto& compiled=publication.materials[slot];
                for(unsigned stage=0;stage<3u;++stage){
                    const auto texture=compiled.layers[stage].texture_slot;if(texture==PcSceneNone)continue;
                    std::uint32_t alternate=PcSceneNone;
                    if(!context.colour_alt(entry.colour_list,texture|entry.id_high,entry.colour,alternate)||alternate==PcSceneNone)continue;
                    if(!(publication.transport->scene_capabilities()&SceneTextureOverrides))return false;
                    auto* bank=context.bank(alternate>>16);if(!bank)return false;
                    const auto target=pc_scene_texture_publish(context,*bank,alternate>>16,entry.pass,publication.policy);if(!target)return false;
                    const auto index=alternate&0xffffu;
                    SceneTextureRef reference{target->registration.owner,index<target->textures.size()?index:PcSceneNone};
                    value.values.push_back({material,stage,alternate,reference});value.owners.push_back(target);
                }
            }
            found=&value;++storage.alternatives_used;
        }
        out.overrides=found->values.empty()?nullptr:found->values.data();out.override_count=std::uint32_t(found->values.size());
    }
    return true;
}
}
