#pragma once
// Persistent loaded-bank metadata. This first producer stage preserves the
// original material and draw semantics; it is not a native GPU acceptance claim.
#include "platform/pc_pmt_loader.hpp"
#include "platform/pc_static_material_control.hpp"
#include "enhancements/arcade_models.hpp"
#include <algorithm>
#include <limits>
#include <memory>
#include <map>
#include <cstdio>

namespace outrun::platform {
struct PcNativeCourseMaterial {
    pmt_records::PmtShaderRecord shader;
    PcStaticMaterialProgram material_program;
    std::array<float,18> colours{};
    bool colours_valid{};
    bool arcade_lighting{};
    bool material_compiled{};
    mutable std::uint32_t declaration_bytes{};
    mutable bool declaration_known{};
};
struct PcNativeCourseDraw {
    PcPmtResources::PreparedDraw geometry;
    std::array<std::uint32_t,4> vertex_buffers{};
    std::uint32_t index_buffer{},stride{},frames{},primitive_index{},draw_index{},material{};
};
struct PcNativeCoursePrimitive {
    std::array<std::uint32_t,4> vertex_buffers{};
    std::uint32_t index_buffer{},stride{},frames{},index{};
    std::array<std::uint32_t,2> first_draw{},draw_count{};
};
// Necessary source conditions for the currently qualified direct mode-zero
// family. This is not backend admission; policy and resource checks stay live.
enum class PcNativeSceneSourceRestriction:std::uint8_t {None,FixedMode,MissingBaseLayer,ExtraLayers,Coordinates};
inline PcNativeSceneSourceRestriction pc_native_scene_source_restriction(const pmt_records::PmtMaterial& material)noexcept{
    if(material.flags&0x780000u)return PcNativeSceneSourceRestriction::FixedMode;
    if(material.layer[0].texture==~0u)return PcNativeSceneSourceRestriction::MissingBaseLayer;
    if(material.layer[1].texture!=~0u||material.layer[2].texture!=~0u)return PcNativeSceneSourceRestriction::ExtraLayers;
    if(material.layer[0].flags&0xafu)return PcNativeSceneSourceRestriction::Coordinates;
    return PcNativeSceneSourceRestriction::None;
}
struct PcNativeCourseMesh {
    std::uint32_t offset{};
    std::array<std::vector<PcNativeCourseDraw>,2> draws;
    std::array<bool,2> animated{};
    std::array<PcNativeSceneSourceRestriction,2> scene_source_restriction{};
    // Preserve stream changes even for primitives without draws in this pass.
    std::vector<PcNativeCoursePrimitive> primitives;
    bool valid{};
};
struct PcNativeCourseNode {
    std::uint32_t flags{};
    std::uint32_t animation_index{~0u};
    std::array<std::uint32_t,4> meshes{~0u,~0u,~0u,~0u};
    bool valid{};
};
struct PcNativeCourseObject {
    pmt_records::PmtObject header{};
    std::vector<PcNativeCourseNode> nodes;
    std::vector<PcNativeCourseMesh> meshes;
    std::vector<PcNativeCourseMaterial> materials;
};
struct PcNativeCourseBank {
    const PcPmtResources* identity{};
    std::uint64_t revision{};
    std::uint32_t resource{};
    std::vector<PcNativeCourseObject> objects;
    std::uint64_t prepared_nodes{},prepared_draws{},prepared_materials{};
};
struct PcNativeCourseStats {
    std::uint64_t preparations{},failures{},invalidations{},banks{},nodes{},draws{},material_programs{},material_draws{};
    std::uint64_t entries{},draw_records{},refusals{},alpha_entries{},animated_entries{};
};
inline PcNativeCourseStats& pc_native_course_stats(){static PcNativeCourseStats stats;return stats;}
enum class PcNativeCourseInvalidation {Full,TextureBindings};
inline void pc_native_course_invalidate(PcPmtResources& bank,
        PcNativeCourseInvalidation kind=PcNativeCourseInvalidation::Full)noexcept{
    if(kind==PcNativeCourseInvalidation::Full){
        bank.native_pass_source.reset();
        if(bank.native_pass_source_revision){
            if(bank.native_pass_source_revision!=std::numeric_limits<std::uint64_t>::max())++bank.native_pass_source_revision;
            else bank.native_pass_source_revision=0;
        }
    }
    if(bank.native_course)++pc_native_course_stats().invalidations;
    for(auto& publication:bank.native_material_publications)publication.reset();
    for(auto& publication:bank.native_scene_publications)publication.reset();
    for(auto& families:bank.native_scene_families)families.clear();
    bank.native_course.reset();bank.native_course_attempted=false;
    if(!bank.native_course_revision)return;
    if(bank.native_course_revision!=std::numeric_limits<std::uint64_t>::max())++bank.native_course_revision;
    else bank.native_course_revision=0; // A wrapped owner is never eligible again.
}
inline std::shared_ptr<const PcNativeCourseBank> pc_prepare_native_course_bank(std::uint32_t resource,const PcPmtResources& bank,
        std::uint64_t source_revision=0u)noexcept{
    using namespace pmt_records;
    auto& stats=pc_native_course_stats();++stats.preparations;
    try{
        const auto revision=source_revision?source_revision:bank.native_course_revision;
        if(!revision||!bank.texture_table_24||bank.object_count_0c>4096u||
           bank.prepared_objects.size()!=bank.object_count_0c)return {};
        auto result=std::make_shared<PcNativeCourseBank>();result->identity=&bank;result->revision=revision;result->resource=resource;
        result->objects.resize(bank.object_count_0c);
        std::size_t total_nodes=0,total_draws=0;
        for(std::uint32_t oi=0;oi<bank.object_count_0c;++oi){
            auto& object=result->objects[oi];object.header=pmt<PmtObject>(bank.system,0x18u+oi*sizeof(PmtObject));
            const auto& o=object.header;const auto count=pmt_node_count(bank.system.data(),bank.system.size(),o);
            if((total_nodes+=count)>65536u)return {};
            object.nodes.resize(count);
            const auto materials=count?pmt_u32(bank.system,o.info+0x2cu):0u;
            std::map<std::uint64_t,std::uint32_t> material_slots;
            for(std::uint32_t ni=0;ni<count;++ni){
                const auto source=pmt<PmtNode>(bank.system,o.nodes+ni*sizeof(PmtNode));auto& node=object.nodes[ni];node.flags=source.flags;node.animation_index=source.animation;
                // Original traversal/culling/LOD still produces the queue. Only
                // ordinary leaf passes use this CPU table. Per-primitive sorting
                // retains its original dispatcher. Animation remains live.
                if(source.child>=0||!(source.flags&3u)||(source.flags&0x200u))continue;
                node.valid=true;
                for(unsigned lod=0;lod<4;++lod){
                    if(source.mesh[lod]<0)continue;
                    const auto offset=std::uint64_t(o.meshes)+std::uint64_t(source.mesh[lod])*sizeof(PmtMesh);
                    if(offset>std::numeric_limits<std::uint32_t>::max())return {};
                    auto found=std::find_if(object.meshes.begin(),object.meshes.end(),[&](const PcNativeCourseMesh& mesh){return mesh.offset==offset;});
                    if(found!=object.meshes.end()){node.meshes[lod]=std::uint32_t(found-object.meshes.begin());continue;}
                    PcNativeCourseMesh mesh;mesh.offset=std::uint32_t(offset);mesh.valid=true;
                    const auto raw=pmt<PmtMesh>(bank.system,mesh.offset);
                    const auto& prepared=bank.prepared_objects[oi].primitives;
                    if(raw.primitives<0||raw.primitives>65536||std::uint64_t(raw.first_primitive)+std::uint32_t(raw.primitives)>prepared.size()){mesh.valid=false;}
                    else for(int pi=0;pi<raw.primitives&&mesh.valid;++pi){
                        const auto primitive_index=raw.first_primitive+std::uint32_t(pi);const auto& primitive=prepared[primitive_index];
                        const auto& group=primitive.group;const auto gi=primitive.primitive.group;
                        if(group.frames<1||group.frames>4||!group.stride||!group.vertex_bytes||group.vertex_bytes%group.stride){mesh.valid=false;break;}
                        PcNativeCoursePrimitive streams;streams.index=primitive_index;streams.frames=std::uint32_t(group.frames);streams.stride=group.stride;
                        streams.index_buffer=pmt_u32(bank.system,o.index_buffers+gi*4u);
                        if(!streams.index_buffer){mesh.valid=false;break;}
                        for(unsigned frame=0;frame<streams.frames;++frame){
                            streams.vertex_buffers[frame]=pmt_u32(bank.system,o.vertex_buffers+gi*16u+frame*4u);
                            if(!streams.vertex_buffers[frame])mesh.valid=false;
                        }
                        if(!mesh.valid)break;
                        for(unsigned pass=0;pass<2&&mesh.valid;++pass){
                        streams.first_draw[pass]=std::uint32_t(mesh.draws[pass].size());
                        for(std::size_t di=0;di<primitive.draws[pass].size();++di){
                            if(++total_draws>262144u)return {};
                            const auto& draw=primitive.draws[pass][di];
                            if(draw.draw.material>=materials||draw.draw.base_vertex>=group.vertex_bytes/group.stride){mesh.valid=false;break;}
                            const auto key=(std::uint64_t(draw.shader_offset)<<32)|draw.material_offset;
                            auto slot=material_slots.find(key);
                            if(slot==material_slots.end()){
                                const auto shader=pmt<PmtShaderRecord>(bank.system,draw.shader_offset);
                                const auto material=pmt<PmtMaterial>(bank.system,draw.material_offset);
                                PcStaticMaterialProgram program;program.material=material;program.object=std::uint32_t(0x18u+oi*sizeof(PmtObject));program.offset=draw.material_offset;
                                const auto& layer=material.layer[0];
                                bool compiled=((material.flags>>19)&15u)==0u&&!(layer.flags&0xafu)&&layer.texture!=~0u&&
                                    material.layer[1].texture==~0u&&material.layer[2].texture==~0u&&
                                    !(resource==0x10u&&layer.texture==61u&&material.flags==0x5400u);
                                if(compiled){
                                    program.stage_mode=pc_shader_data_u32(0x61e750u+((layer.flags>>21)&31u)*4u);
                                    compiled=program.stage_mode==4u;
                                }
                                if(compiled){
                                    program.source_blend=pc_shader_data_u32(0x61e784u+((material.flags>>8)&15u)*4u);
                                    program.destination_blend=pc_shader_data_u32(0x61e784u+((material.flags>>12)&15u)*4u);
                                    program.blend_operation=pc_shader_data_u32(0x61e7b0u+((material.flags>>16)&7u)*4u);
                                    program.address_u=(layer.flags>>10)&7u;if(program.address_u==5u)program.address_u=2u;
                                    program.address_v=(layer.flags>>13)&7u;if(program.address_v==5u)program.address_v=2u;
                                    program.filter=(layer.flags>>16)&7u;program.mip_filter=(layer.flags>>19)&3u;
                                    if(program.mip_filter>2u)program.mip_filter=1u;
                                }
                                const auto id=std::uint32_t(object.materials.size());
                                PcNativeCourseMaterial binding;binding.shader=shader;binding.material_program=program;
                                binding.arcade_lighting=o.unknown00==enhancements::ArcadeObjectLightingTag||material.unknown44[3]==enhancements::ArcadeMaterialLightingTag;
                                binding.material_compiled=compiled;
                                const auto colour_offset=std::uint64_t(o.colours)+std::uint64_t(material.colour_index)*0x48u;
                                if(colour_offset+0x48u<=bank.system.size()){
                                    std::memcpy(binding.colours.data(),bank.system.data()+std::size_t(colour_offset),0x48u);binding.colours_valid=true;
                                }
                                object.materials.push_back(binding);
                                slot=material_slots.emplace(key,id).first;
                                if(compiled)++result->prepared_materials;
                            }
                            mesh.draws[pass].push_back({draw,streams.vertex_buffers,streams.index_buffer,group.stride,streams.frames,primitive_index,std::uint32_t(di),slot->second});
                        }
                        streams.draw_count[pass]=std::uint32_t(mesh.draws[pass].size())-streams.first_draw[pass];
                        }
                        mesh.primitives.push_back(streams);
                    }
                    if(!mesh.valid){mesh.draws={};mesh.primitives.clear();}
                    else{
                        result->prepared_draws+=mesh.draws[0].size()+mesh.draws[1].size();
                        for(unsigned pass=0;pass<2;++pass){
                            mesh.animated[pass]=std::any_of(mesh.draws[pass].begin(),mesh.draws[pass].end(),[](const PcNativeCourseDraw& draw){return draw.frames>1u;});
                            for(const auto& draw:mesh.draws[pass]){
                                const auto restriction=pc_native_scene_source_restriction(object.materials[draw.material].material_program.material);
                                if(restriction!=PcNativeSceneSourceRestriction::None){mesh.scene_source_restriction[pass]=restriction;break;}
                            }
                        }
                    }
                    node.meshes[lod]=std::uint32_t(object.meshes.size());object.meshes.push_back(std::move(mesh));
                }
                bool drawable=false;
                for(auto mi:node.meshes)if(mi!=~0u&&mi<object.meshes.size()&&object.meshes[mi].valid&&(!object.meshes[mi].draws[0].empty()||!object.meshes[mi].draws[1].empty()))drawable=true;
                node.valid=drawable;
                if(drawable)++result->prepared_nodes;
            }
        }
        if(!result->prepared_draws)return {};
        ++stats.banks;stats.nodes+=result->prepared_nodes;stats.draws+=result->prepared_draws;stats.material_programs+=result->prepared_materials;
        return result;
    }catch(...){++stats.failures;return {};}
}
// Explicit preparation boundary only; never called by pass collection.
inline bool pc_prepare_native_pass_source(std::uint32_t resource,PcPmtResources& bank)noexcept{
    if(!bank.native_pass_source_revision)return false;
    if(bank.native_pass_source&&bank.native_pass_source->identity==&bank&&
       bank.native_pass_source->revision==bank.native_pass_source_revision)return true;
    bank.native_pass_source=pc_prepare_native_course_bank(resource,bank,bank.native_pass_source_revision);
    // A texture-only alternative still needs a unique source lease;
    // it cannot authorize any geometry. Later full post-load changes
    // clear this lease/epoch before geometry can become eligible.
    if(!bank.native_pass_source&&bank.texture_table_24)try{
        auto source=std::make_shared<PcNativeCourseBank>();source->identity=&bank;
        source->revision=bank.native_pass_source_revision;source->resource=resource;bank.native_pass_source=std::move(source);
    }catch(...){return false;}
    return bool(bank.native_pass_source);
}
struct PcNativeCourseSelection {
    const PcNativeCourseObject* object{};
    const PcNativeCourseMesh* mesh{};
    std::uint32_t object_index{~0u},mesh_index{~0u},node_index{~0u};
};
inline PcNativeCourseSelection pc_native_course_select(const PcPmtResources& bank,const pmt_records::DrawEntry& entry,std::uint32_t live_flags=~0u)noexcept{
    using namespace pmt_records;
    const auto* plan=bank.native_course.get();
    if(!plan||plan->identity!=&bank||plan->revision!=bank.native_course_revision||entry.resource!=plan->resource||
       entry.pass>1u||entry.flags||entry.palette_count!=1u||entry.morph_target||entry.object<0x18u||
       (entry.object-0x18u)%sizeof(PmtObject))return {};
    const auto oi=(entry.object-0x18u)/sizeof(PmtObject);if(oi>=plan->objects.size())return {};
    const auto& object=plan->objects[oi];const auto& o=object.header;
    if(entry.node<o.nodes||(entry.node-o.nodes)%sizeof(PmtNode))return {};
    const auto ni=(entry.node-o.nodes)/sizeof(PmtNode);if(ni>=object.nodes.size())return {};
    const auto& node=object.nodes[ni];if(!node.valid||!(node.flags&(1u<<entry.pass)))return {};
    // Queue overrides may temporarily change node flags without mutating the
    // bank owner. They must not authorize a stale prepared interpretation.
    if(live_flags==~0u){
        if(std::uint64_t(entry.node)+4u>bank.system.size())return {};
        std::memcpy(&live_flags,bank.system.data()+entry.node,4u);
    }
    if(live_flags!=node.flags)return {};
    for(auto mi:node.meshes)if(mi!=~0u&&mi<object.meshes.size()){
        const auto& mesh=object.meshes[mi];if(mesh.offset==entry.mesh&&mesh.valid&&!mesh.draws[entry.pass].empty())return {&object,&mesh,std::uint32_t(oi),mi,std::uint32_t(ni)};
    }
    return {};
}
inline void pc_native_course_report(std::FILE* out,bool enabled,bool materials=false){
    const auto& s=pc_native_course_stats();
    std::fprintf(out,"[persistent course] enabled=%u materials=%u preparations=%llu failures=%llu invalidations=%llu banks=%llu nodes=%llu draws=%llu entries=%llu draw_records=%llu refusals=%llu material_programs=%llu material_draws=%llu alpha_entries=%llu animated_entries=%llu native=0; CPU metadata/material path only\n",
        unsigned(enabled),unsigned(materials),(unsigned long long)s.preparations,(unsigned long long)s.failures,(unsigned long long)s.invalidations,
        (unsigned long long)s.banks,(unsigned long long)s.nodes,(unsigned long long)s.draws,(unsigned long long)s.entries,
        (unsigned long long)s.draw_records,(unsigned long long)s.refusals,(unsigned long long)s.material_programs,(unsigned long long)s.material_draws,(unsigned long long)s.alpha_entries,(unsigned long long)s.animated_entries);
}
}
