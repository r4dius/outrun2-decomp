#include "platform/pc_prepared_recipe_factory.hpp"
#include "platform/pc_render_flush.hpp"
#include "platform/pc_surface_batch_family.hpp"
#include "enhancements/arcade_models.hpp"
#include "enhancements/tweaks.hpp"
#include "driving/pc_d3dx.hpp"
#include <algorithm>
#include <cstring>
#include <cmath>

namespace outrun::platform {
namespace {
using namespace pmt_records;
bool compatible(PmtMaterial a,PmtMaterial b){
    a.flags&=~0x07800000u;b.flags&=~0x07800000u;
    a.layer[0].flags&=~0x4100u;b.layer[0].flags&=~0x4100u;
    a.layer[0].texture=b.layer[0].texture=0;a.layer[0].lod_bias=b.layer[0].lod_bias=0;
    return !std::memcmp(&a,&b,sizeof a);
}
bool vertex_family(const PcShaderCache* cache,std::uint32_t shader,std::uint32_t declaration){
    if(!cache||cache->count>cache->entries.size())return false;
    const auto vertex=cache->programs.find(shader);if(vertex==cache->programs.end())return false;
    for(unsigned i=0;i<cache->count;++i)if(cache->entries[i].shader==shader&&cache->entries[i].declaration==declaration)
        return pc_surface_batch_vertex_family_supported(vertex->second,cache->declarations[i]);
    return false;
}
}
bool pc_prepared_recipe_cached_family(const PcShaderCache* cache,const PcRenderGlobals* g,
        std::uint32_t vertex,std::uint32_t pixel,std::uint32_t declaration) noexcept {
    if(!cache||!g||cache->count>cache->entries.size())return false;
    const auto vs=cache->programs.find(vertex);const auto ps=g->pixel_programs.find(pixel);
    if(vs==cache->programs.end()||ps==g->pixel_programs.end())return false;
    for(unsigned i=0;i<cache->count;++i)if(cache->entries[i].shader==vertex&&cache->entries[i].declaration==declaration)
        return pc_surface_batch_family_supported(vs->second,ps->second,cache->declarations[i]);
    return false;
}
bool pc_prepared_recipe_redirects_match(const PcPreparedRecipeOwner& owner) noexcept {
    try{for(const auto& mesh:owner.meshes)for(unsigned k=0;k<mesh.material_count;++k){const auto& m=mesh.materials[k];
        if(pc_texture_redirect(m.logical_texture)!=m.texture||pc_texture_redirect(m.texture)!=m.texture)return false;}
        return true;
    }catch(...){return false;}
}
std::shared_ptr<PcPreparedRecipeOwner> pc_prepare_original_recipe(PcPreparedRecipeSupport support,
        std::uint32_t resource,std::uint32_t object_at,const PcPmtResources& bank,const PcShaderCache* shaders){
    if(!support.transport||!support.namespace_cookie||!shaders||
       (support.flags&(PcPreparedRecipeStateSettersNoThrow|PcPreparedRecipeOwnedTransport))!=(PcPreparedRecipeStateSettersNoThrow|PcPreparedRecipeOwnedTransport))return {};
    // Reject a known unsupported profile before allocating persistent metadata
    // or copying dependency spans. The caller may revisit this object next frame.
    const auto object_header=pmt<PmtObject>(bank.system,object_at);
    if(object_header.unknown00==enhancements::ArcadeObjectLightingTag)return {};
    auto owner=std::make_shared<PcPreparedRecipeOwner>();auto cpu=std::make_shared<PcPreparedRecipeCpuData>();
    owner->resource=resource;owner->object=object_at;owner->cpu=cpu;
    if(!ordinary_replay::capture_coastal_dependencies(cpu->source,resource,bank,object_at))return {};
    const auto& bytes=bank.system;cpu->object=pmt<PmtObject>(bytes,object_at);const auto& object=cpu->object;
    owner->nodes_at=object.nodes;const auto nodes=pmt_node_count(bytes.data(),bytes.size(),object);
    if(!nodes||nodes>owner->nodes.size())return {};
    const auto material_count=pmt_u32(bytes,object.info+0x2c);
    cpu->math_environment=(unsigned(driving::pc_d3dx_cpu_profile())<<8)|render_cpu_math_key();
    for(unsigned id=0;id<nodes;++id){const auto node=pmt<PmtNode>(bytes,object.nodes+id*sizeof(PmtNode));
        if(node.flags!=0x2au||node.mesh[0]<0||node.matrix<0)continue;
        if(pc_prepared_animation_group(node.animation)>=4)return {};
        const auto mesh_at=object.meshes+std::uint32_t(node.mesh[0])*sizeof(PmtMesh);unsigned mesh_index=0;
        for(;mesh_index<cpu->meshes.size()&&cpu->meshes[mesh_index].at!=mesh_at;++mesh_index){}
        if(mesh_index==cpu->meshes.size()){
            if(mesh_index==4)return {};
            PcPreparedRecipeMesh target;PcPreparedRecipeCpuData::Mesh source;source.at=std::uint32_t(mesh_at);
            const auto mesh=pmt<PmtMesh>(bytes,std::uint32_t(mesh_at));if(mesh.primitives<=0||mesh.primitives>16)return {};
            for(int k=0;k<mesh.primitives;++k){const auto primitive=pmt<PmtPrimitive>(bytes,object.primitives+(mesh.first_primitive+unsigned(k))*sizeof(PmtPrimitive));
                const auto group=pmt<PmtGroup>(bytes,object.groups+primitive.group*sizeof(PmtGroup));
                if(group.frames!=4||group.stride!=36||group.unknown20!=0x152||group.unknown28!=2||!group.vertex_bytes||group.vertex_bytes%36||group.vertex_bytes/36>512||primitive.draws[1]<=0)return {};
                if(target.draw_count&&(source.group_id!=primitive.group||std::memcmp(&source.group,&group,sizeof group)))return {};
                source.group=group;source.group_id=primitive.group;target.stride=group.stride;
                for(unsigned frame=0;frame<4;++frame){target.buffers[frame]=pmt_u32(bytes,object.vertex_buffers+primitive.group*16+frame*4);if(!target.buffers[frame])return {};}
                target.index_buffer=pmt_u32(bytes,object.index_buffers+primitive.group*4);if(!target.index_buffer)return {};
                for(int draw_index=0;draw_index<primitive.draws[1];++draw_index){
                    if(target.draw_count==2)return {};
                    const auto draw=pmt<PmtDraw>(bytes,object.draws+(primitive.first_draw[1]+unsigned(draw_index))*sizeof(PmtDraw));
                    if(draw.material>=material_count)return {};
                    const auto shader=pmt<PmtShaderRecord>(bytes,object.shader_records+(material_count*primitive.group+draw.material)*sizeof(PmtShaderRecord));
                    if(!target.draw_count){if(!vertex_family(shaders,shader.vertex_shader,shader.declaration))return {};source.shader=shader;target.vertex_shader=shader.vertex_shader;target.declaration=shader.declaration;}
                    else if(std::memcmp(&source.shader,&shader,sizeof shader))return {};
                    const auto material_at=object.materials+draw.material*sizeof(PmtMaterial);unsigned slot=0;
                    for(;slot<target.material_count&&source.material_offsets[slot]!=material_at;++slot){}
                    if(slot==target.material_count){
                        if(slot==2)return {};const auto material=pmt<PmtMaterial>(bytes,material_at);const auto& layer=material.layer[0];
                        const auto address=(layer.flags>>13)&7u;
                        if((material.flags&~0x07800000u)!=0x5408u||(layer.flags&0xafu)||layer.texture==~0u||
                           material.layer[1].texture!=~0u||material.layer[2].texture!=~0u||(address!=1&&address!=3)||
                           material.unknown44[3]==enhancements::ArcadeMaterialLightingTag||material.unknown44[3]==enhancements::PcHiddenFoliageTag)return {};
                        if(slot&&!compatible(source.materials[0],material))return {};
                        if(!cpu->meshes.empty()&&!compatible(cpu->meshes[0].materials[0],material))return {};
                        const auto table=pmt_u32(bytes,bank.texture_table_24);const auto logical=pmt_u32(bytes,table+layer.texture*4u);const auto resolved=pc_texture_redirect(logical);
                        if(!logical||!resolved||pc_texture_redirect(resolved)!=resolved)return {};
                        source.material_offsets[slot]=material_at;source.materials[slot]=material;
                        target.materials[slot]={logical,resolved,address,layer.lod_bias};++target.material_count;
                    }
                    const auto range=pmt<PmtRange>(bytes,object.ranges+draw.range*sizeof(PmtRange));const auto vertices=group.vertex_bytes/36;
                    if(draw.base_vertex>=vertices||!range.count)return {};
                    target.draws[target.draw_count++]={std::int32_t(draw.base_vertex),vertices-draw.base_vertex,range.start,range.count,slot};
                }
            }
            if(!owner->meshes.empty()){const auto& first=owner->meshes[0];const auto& first_cpu=cpu->meshes[0];
                if(first.buffers!=target.buffers||first.index_buffer!=target.index_buffer||std::memcmp(&source.group,&first_cpu.group,sizeof source.group)||std::memcmp(&source.shader,&first_cpu.shader,sizeof source.shader))return {};}
            cpu->meshes.push_back(source);owner->meshes.push_back(target);
        }
        auto& target=owner->nodes[id];target={mesh_index,node.animation,true};auto& matrices=cpu->nodes[id];
        matrices.world=pmt<std::array<float,16>>(bytes,object.matrices+unsigned(node.matrix)*64);
        if(!std::all_of(matrices.world.begin(),matrices.world.end(),[](float value){return std::isfinite(value);}))return {};
        if(!driving::render_math::matrix_inverse(matrices.inverse,matrices.world))return {};
        if(!std::all_of(matrices.inverse.begin(),matrices.inverse.end(),[](float value){return std::isfinite(value);}))return {};
    }
    if(owner->meshes.empty())return {};
    std::array<std::uint32_t,32> handles{};unsigned count=0;
    auto keep=[&](std::uint32_t handle){for(unsigned i=0;i<count;++i)if(handles[i]==handle)return true;if(count==handles.size())return false;handles[count++]=handle;return true;};
    for(const auto& mesh:owner->meshes){for(auto handle:mesh.buffers)if(!keep(handle))return {};
        if(!keep(mesh.index_buffer)||!keep(mesh.vertex_shader)||!keep(mesh.declaration))return {};
        for(unsigned k=0;k<mesh.material_count;++k)if(!keep(mesh.materials[k].logical_texture)||!keep(mesh.materials[k].texture))return {};}
    if(!support.transport->register_owner(owner,handles.data(),count))return {};
    return owner;
}
}
