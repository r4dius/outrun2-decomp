#pragma once
#include "platform/pc_pass_material_closure.hpp"
#include "platform/pc_native_pass.hpp"

namespace outrun::platform {
struct PcPassCatalogPublication {
    native_pass_api::OwnerPin pin;
    std::shared_ptr<const std::vector<PcPassPublishedProgram>> programs;
    PcPassClosureReport closure;
    std::uint64_t backend_epoch{};
    // The load epoch is the union of participating families, not one bank.
    std::vector<native_pass_api::OwnerPin> source_owners;
};
inline std::shared_ptr<PcPassCatalogPublication> pc_pass_publish_program_closure(PcFlushContext& context,
        native_pass_api::PassTransport& transport,const PcPassClosureResult& closure,
        const std::vector<native_pass_api::OwnerPin>& participating_owners){
    using namespace native_course_api;using namespace native_pass_api;
    if(!closure.complete()||!transport.publication_epoch())return {};
    auto result=std::make_shared<PcPassCatalogPublication>();result->closure=closure.report;
    result->backend_epoch=transport.publication_epoch();result->source_owners=participating_owners;
    for(const auto& source:participating_owners)
        if(!source.publication||source.endpoint!=&transport||source.kind!=OwnerKind::Geometry)return {};
    auto programs=std::make_shared<std::vector<PcPassPublishedProgram>>();
    result->programs=programs;
    if(closure.descriptor.empty())return result; // All-fixed epoch needs no catalog owner.
    std::vector<std::vector<std::uint32_t>> tokens;std::vector<std::uint32_t> handles;
    tokens.reserve(closure.descriptor.size());handles.reserve(closure.descriptor.size());
    for(const auto& descriptor:closure.descriptor){
        tokens.push_back(pc_pass_program_tokens(descriptor));
        const auto handle=pc_scene_compatibility_shader(context,tokens.back());if(!handle)return {};
        handles.push_back(handle);
    }
    // No geometry/material table masquerades as a program catalog. The same
    // closed-journal owner pin retains this separate backend registration once.
    auto owner=std::shared_ptr<PcNativeScenePublication>(new PcNativeScenePublication,
        [&transport](PcNativeScenePublication* p){
            if(p->registration.owner.device_namespace)transport.retire_pass_owner(p->registration.owner);delete p;
        });
    std::vector<PcPassProgramRef> prepared;
    if(transport.register_pass_catalog(closure.descriptor,tokens,handles,owner->registration,prepared)!=Refusal::None||
            !owner->registration.owner.device_namespace||owner->registration.owner.slot==PcSceneNone||
            !owner->registration.owner.generation||prepared.size()!=closure.descriptor.size())return {};
    programs->reserve(prepared.size());
    for(unsigned k=0;k<prepared.size();++k){
        if(!prepared[k].valid()||!same_owner(prepared[k].owner,owner->registration.owner))return {};
        programs->push_back({closure.descriptor[k],handles[k],prepared[k],pc_pass_program_exposure(closure.descriptor[k])});
    }
    if(!pc_pass_program_catalog_seal(*programs)||result->backend_epoch!=transport.publication_epoch())return {};
    result->pin={owner,&transport,OwnerKind::ProgramCatalog};return result;
}
}
