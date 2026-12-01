#pragma once
// Generated source-owner publication body; no old scene family/cache admission.
#include "platform/pc_pass_material_compile.hpp"
#include "platform/pc_native_pass.hpp"
#include "platform/pc_pass_material_catalog.hpp"
#include <functional>

namespace outrun::platform {
struct PcPassMaterialPublication {
    std::shared_ptr<PcNativeScenePublication> owner;
    std::vector<PcPassProgramDescriptor> descriptor_of;
    std::vector<PcPassProgramRef> prepared_of;
    std::vector<PcPassPublishedProgram> programs;
    native_pass_api::PassTransport* transport{};
    std::uint64_t backend_epoch{};
    unsigned pass{};
    native_pass_api::OwnerPin owner_pin()const{return {owner,transport};}
};
inline std::shared_ptr<PcPassMaterialPublication> pc_pass_publish_owner_uncached(PcFlushContext& context,
        PcPmtResources& bank,const PcSceneCompilePolicy& policy,unsigned pass,native_pass_api::PassTransport& transport){
    using namespace native_course_api;
    const auto backend_epoch=transport.publication_epoch();if(!backend_epoch)return {};
    if(pass>1u||!bank.native_pass_source||bank.native_pass_source->identity!=&bank||
            bank.native_pass_source->revision!=bank.native_pass_source_revision)return {};
    if((transport.pass_capabilities()&native_pass_api::RequiredCapabilities)!=native_pass_api::RequiredCapabilities)return {};
    // The BASE shared_ptr owns this deleter, so a last closed-journal pin keeps
    // the endpoint owner alive even after the publisher/catalog cache retires.
    // Endpoint lifetime/detach follows the old retained transport contract.
    auto out=std::shared_ptr<PcNativeScenePublication>(new PcNativeScenePublication,
        [&transport](PcNativeScenePublication* p){
            if(p->registration.owner.device_namespace)transport.retire_pass_owner(p->registration.owner);
            delete p;
        });
    out->source=bank.native_pass_source;out->policy=policy;
    out->policy_key=pc_scene_compile_policy_key(policy,pass);
    out->math_profile=std::uint32_t(driving::pc_d3dx_cpu_profile());out->precision=std::uint32_t(driving::x87_precision());
    std::vector<PcPassProgramDescriptor> descriptors;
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
            SceneMaterial compiled;PcPassProgramDescriptor descriptor;
            if(!pc_pass_compile_material(*out->source,o,m,pass,policy,compiled,descriptor))continue;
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
            descriptors.push_back(descriptor);
        }
    }
    auto result=std::make_shared<PcPassMaterialPublication>();
    result->owner=out;result->transport=&transport;result->backend_epoch=backend_epoch;result->pass=pass;result->descriptor_of=std::move(descriptors);
    if(transport.register_pass_owner(out->source,out->textures,out->materials,result->descriptor_of,
            out->registration,result->prepared_of)!=Refusal::None)return {};
    if(!out->registration.owner.device_namespace||out->registration.owner.slot==PcSceneNone||
            !out->registration.owner.generation||result->prepared_of.size()!=out->materials.size())return {};
    for(unsigned index=0;index<out->materials.size();++index){
        const auto& ref=result->prepared_of[index];
        if(!ref.valid()||!native_pass_api::same_owner(ref.owner,out->registration.owner))return {};
        const auto& m=out->materials[index];
        if(m.source_flags&0x780000u)continue;
        result->programs.push_back({result->descriptor_of[index],m.source_pixel_shader,ref,
            pc_pass_program_exposure(result->descriptor_of[index])});
    }
    if(!pc_pass_program_catalog_seal(result->programs)||backend_epoch!=transport.publication_epoch())return {};
    // Old mesh_status/direct_mode_zero do not grant or deny pass admission.
    // The complete ordered transaction validates every actual item/primitive.
    return result;
}
class PcPassMaterialPublisher {
    std::vector<std::shared_ptr<PcPassMaterialPublication>> families_;
    std::shared_ptr<PcPassCatalogPublication> catalog_;
    PcPassClosureReport closure_report_;
    std::vector<PcPassClosureUnitRefusal> closure_unit_refusals_;
public:
    void prune(const std::vector<PcPmtResources*>& live,native_pass_api::PassTransport& transport){
        catalog_.reset();closure_unit_refusals_.clear();
        families_.erase(std::remove_if(families_.begin(),families_.end(),[&](const auto& p){
            if(p->transport!=&transport||p->backend_epoch!=transport.publication_epoch()||!p->owner->source)return true;
            // Never dereference a stored source.identity: the old bank may
            // already be destroyed. Only a matched live renderer table entry
            // may supply current source/revision data.
            const PcPmtResources* matched=nullptr;
            for(const auto* bank:live)if(bank&&p->owner->source->identity==bank){matched=bank;break;}
            if(!matched)return true;
            if(!matched->native_pass_source)return true; // no exact current lease, including pointer reuse
            return p->owner->source!=matched->native_pass_source||
                p->owner->source->revision!=matched->native_pass_source_revision;
        }),families_.end());
    }
    std::shared_ptr<PcPassMaterialPublication> publish(PcFlushContext& context,PcPmtResources& bank,
            const PcSceneCompilePolicy& policy,unsigned pass,native_pass_api::PassTransport& transport)const noexcept{
        (void)context;
        if(pass>1u||!transport.publication_epoch()||!bank.native_pass_source||bank.native_pass_source->identity!=&bank||
                bank.native_pass_source->revision!=bank.native_pass_source_revision)return {};
        for(const auto& p:families_){const auto& owner=*p->owner;
            if(p->transport==&transport&&p->backend_epoch==transport.publication_epoch()&&owner.source==bank.native_pass_source&&p->pass==pass&&
                    owner.math_profile==std::uint32_t(driving::pc_d3dx_cpu_profile())&&
                    owner.precision==std::uint32_t(driving::x87_precision())&&pc_scene_compile_policy_equal(owner.policy,policy))return p;
        }
        return {}; // Frame path: no compiler, allocation, registration or cache growth.
    }
    std::shared_ptr<PcPassMaterialPublication> prepare(PcFlushContext& context,PcPmtResources& bank,
            const PcSceneCompilePolicy& policy,unsigned pass,native_pass_api::PassTransport& transport){
        catalog_.reset(); // Explicit load/preparation transaction, never frame lookup.
        if(pass>1u||!bank.native_pass_source||!transport.publication_epoch())return {};
        // A private renderer-owned cache, separate from old native publication
        // families; no shared global, per-frame recompile or old-policy alias.
        families_.erase(std::remove_if(families_.begin(),families_.end(),[&](const auto& p){
            return (p->transport==&transport&&p->backend_epoch!=transport.publication_epoch())||
                (p->owner->source->identity==&bank&&p->owner->source!=bank.native_pass_source);
        }),families_.end());
        for(const auto& p:families_){const auto& owner=*p->owner;
            if(p->transport==&transport&&p->backend_epoch==transport.publication_epoch()&&owner.source==bank.native_pass_source&&
                    p->pass==pass&&owner.math_profile==std::uint32_t(driving::pc_d3dx_cpu_profile())&&
                    owner.precision==std::uint32_t(driving::x87_precision())&&pc_scene_compile_policy_equal(owner.policy,policy))return p;
        }
        auto result=pc_pass_publish_owner_uncached(context,bank,policy,pass,transport);
        if(result)families_.push_back(result);return result;
    }
    std::shared_ptr<PcPassMaterialPublication> publish_texture(PcFlushContext& context,PcPmtResources& bank,
            unsigned resource,const PcSceneCompilePolicy& policy,unsigned pass,native_pass_api::PassTransport& transport)const noexcept{
        if(!bank.native_pass_source||bank.native_pass_source->resource!=resource)return {};
        return publish(context,bank,policy,pass,transport);
    }
    std::shared_ptr<PcPassMaterialPublication> prepare_texture(PcFlushContext& context,PcPmtResources& bank,
            unsigned resource,const PcSceneCompilePolicy& policy,unsigned pass,native_pass_api::PassTransport& transport){
        // The explicit source preparation owner installs a unique shared lease
        // even for texture-only/failed-geometry banks. Never invent a pointer+
        // revision cache identity here, and never decode in a frame lookup.
        if(!bank.native_pass_source||bank.native_pass_source->resource!=resource)return {};
        return prepare(context,bank,policy,pass,transport);
    }
    bool prepare_program_closure(PcFlushContext& context,native_pass_api::PassTransport& transport,
            const std::vector<PcPassClosureSeed>& seeds,const PcPassClosureLimits& limits){
        catalog_.reset();closure_report_={};closure_unit_refusals_.clear();
        if(!transport.publication_epoch())return false;
        std::vector<PcPassClosureUnit> units;std::vector<native_pass_api::OwnerPin> pins;
        // One union graph across every prepared participating bank/pass family.
        // Unit order is exact inside each actual mesh; any selected unit/owner
        // may follow any other unit, including queue and lights-reset cuts.
        for(const auto& p:families_){
            if(p->transport!=&transport||p->backend_epoch!=transport.publication_epoch())continue;
            pins.push_back(p->owner_pin());const auto& source=*p->owner->source;
            for(unsigned o=0;o<source.objects.size();++o)for(unsigned m=0;m<source.objects[o].meshes.size();++m){
                const auto& mesh=source.objects[o].meshes[m];
                if(mesh.draws[p->pass].empty())continue;
                PcPassClosureUnitRefusal refusal{p->owner->registration.owner,source.resource,o,m,p->pass};bool refused=false;
                if(!mesh.valid){refusal.reason=PcPassClosureUnitStatus::InvalidMesh;refused=true;}
                else for(const auto& draw:mesh.draws[p->pass]){
                    refusal.material=draw.material;
                    if(o>=p->owner->material_of.size()||draw.material>=p->owner->material_of[o].size()){
                        refused=true;refusal.reason=PcPassClosureUnitStatus::MissingMaterial;break;}
                    const auto index=p->owner->material_of[o][draw.material];
                    if(index>=p->owner->materials.size()){
                        refused=true;refusal.reason=PcPassClosureUnitStatus::MissingMaterial;break;}
                    if(p->owner->materials[index].pass!=p->pass){refused=true;refusal.reason=PcPassClosureUnitStatus::WrongPass;break;}
                }
                if(refused)closure_unit_refusals_.push_back(refusal);
                else units.push_back({p->owner.get(),o,m,p->pass});
            }
        }
        auto closure=pc_pass_collect_program_closure(units,seeds,limits);
        closure.report.refused_units=closure_unit_refusals_.size();closure_report_=closure.report;
        if(!closure.complete())return false;
        catalog_=pc_pass_publish_program_closure(context,transport,closure,pins);return bool(catalog_);
    }
    const auto& catalog()const noexcept{return catalog_;}
    const auto& closure_report()const noexcept{return closure_report_;}
    const auto& closure_unit_refusals()const noexcept{return closure_unit_refusals_;}
    void clear()noexcept{catalog_.reset();closure_unit_refusals_.clear();families_.clear();}
    const auto& families()const noexcept{return families_;} // load-epoch coordinator only
};
}
