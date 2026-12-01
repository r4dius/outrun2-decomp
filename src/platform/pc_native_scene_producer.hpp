#pragma once
// Direct instance batching. The accepted path does not iterate DIPs, run the
// original material/transform VM, capture setters or build render-state images.
#include "platform/pc_native_scene_continuation.hpp"
#include "enhancements/tweaks.hpp"
#include "platform/pc_native_scene_stats.hpp"

namespace outrun::platform {
inline bool pc_scene_source_preflight_enabled()noexcept{
    static const bool enabled=[]{const auto* value=std::getenv("OR2_NATIVE_SCENE_SOURCE_PREFLIGHT");return !value||*value!='0';}();return enabled;
}
inline std::uint64_t pc_scene_next_scope()noexcept{
    static std::uint64_t value=0;static bool exhausted=false;
    if(exhausted)return 0u;
    if(!++value){exhausted=true;return 0u;}return value;
}
struct PcNativeSceneQueue {
    struct Replay {pmt_records::DrawEntry entry;std::uint32_t flags{},tag{},matrix{},draws{};};
    std::vector<Replay> pending;
    std::vector<std::uint64_t> overridden_objects;
    std::vector<std::uint32_t> overridden_banks;
    std::vector<native_course_api::SceneInstance> instances;
    PcSceneInstanceStorage storage;
    PcSceneContinuation continuation;
    native_course_api::Transport* transport{};
    std::shared_ptr<PcNativeScenePublication> batch_owner;
    std::vector<std::pair<const PcPmtResources*,std::shared_ptr<PcNativeScenePublication>>> scope_owners;
    const PcPmtResources* last_bank{};std::shared_ptr<PcNativeScenePublication> last_owner;
    native_course_api::Ticket ticket;
    native_course_api::SceneInputs inputs;
    native_course_api::ScenePass pass;
    native_course_api::SceneAnimation animation;
    native_course_api::SceneMatrix world;
    PcSceneCompilePolicy policy;
    std::uint32_t capabilities{},last_matrix_tag{},last_matrix_index{},maximum{};
    bool inputs_ready{},history_seeded{};
    static PcSceneRefusal program_refusal(const PcNativeScenePublication& owner,const PcNativeCourseSelection& selected,unsigned pass){
        if(!pc_scene_cpu_profile_enabled())return PcSceneRefusal::Program;
        for(const auto& draw:selected.mesh->draws[pass]){
            // Common publication can also mark the registration map refused.
            // Classify its source restrictions before blaming the backend.
            const auto& source=selected.object->materials[draw.material];const auto& raw=source.material_program.material;
            if(raw.flags&0x780000u)return PcSceneRefusal::FixedMode;
            if(raw.layer[0].texture==PcSceneNone)return PcSceneRefusal::MissingBaseLayer;
            if(raw.layer[1].texture!=PcSceneNone||raw.layer[2].texture!=PcSceneNone)return PcSceneRefusal::ExtraLayers;
            if(raw.layer[0].flags&0xafu)return PcSceneRefusal::Coordinates;
            const auto index=owner.material_of[selected.object_index][draw.material];
            if(index==PcSceneNone)return PcSceneRefusal::Program;
            const auto& material=owner.materials[index];
            if(material.source_flags&0x780000u)return PcSceneRefusal::FixedMode;
            if(material.layers[0].texture_slot==PcSceneNone)return PcSceneRefusal::MissingBaseLayer;
            if(material.layers[1].texture_slot!=PcSceneNone||material.layers[2].texture_slot!=PcSceneNone)return PcSceneRefusal::ExtraLayers;
            if(material.layers[0].source_flags&0xafu)return PcSceneRefusal::Coordinates;
            if(!source.declaration_known||draw.stride!=source.declaration_bytes)return PcSceneRefusal::Program;
        }
        if(owner.registration.mesh_status[selected.object_index][selected.mesh_index][pass]!=native_course_api::Refusal::None)return PcSceneRefusal::BackendProgram;
        return PcSceneRefusal::Program;
    }
    void begin_queue(native_course_api::Transport& target,std::uint32_t count){
        transport=&target;capabilities=target.scene_capabilities();maximum=count;
        pending.clear();instances.clear();pending.reserve(count);instances.reserve(count);scope_owners.reserve(8u);
        continuation.reserve(count);continuation.texture_sources=&storage;
        storage.reset_queue();overridden_objects.clear();overridden_banks.clear();inputs_ready=history_seeded=false;batch_owner.reset();
    }
    void set_overrides(PcFlushContext& context,const std::vector<PcRenderQueue::Undo>& undo){
        for(const auto& changed:undo){
            const auto resource=changed.resource&~PcRenderQueue::DeferredOverride;
            const auto* bank=context.bank(resource);if(!bank||!bank->native_course)continue;
            bool mapped=false;
            for(unsigned object=0;object<bank->native_course->objects.size();++object){
                const auto& source=bank->native_course->objects[object];
                for(const auto& material:source.materials){
                    const auto address=std::uint64_t(source.header.colours)+std::uint64_t(material.material_program.material.colour_index)*0x48u;
                    if(changed.offset<address||changed.offset>=address+0x48u)continue;
                    overridden_objects.push_back((std::uint64_t(resource)<<32)|std::uint32_t(0x18u+object*sizeof(pmt_records::PmtObject)));mapped=true;break;
                }
            }
            if(!mapped)overridden_banks.push_back(resource);
        }
        std::sort(overridden_objects.begin(),overridden_objects.end());overridden_objects.erase(std::unique(overridden_objects.begin(),overridden_objects.end()),overridden_objects.end());
        std::sort(overridden_banks.begin(),overridden_banks.end());overridden_banks.erase(std::unique(overridden_banks.begin(),overridden_banks.end()),overridden_banks.end());
    }
    void cancel_pending()noexcept{
        if(batch_owner&&transport)transport->cancel_scene(ticket);
        pending.clear();instances.clear();batch_owner.reset();ticket={};
    }
    bool seed(PcFlushContext& context,unsigned index){
        if(inputs_ready)return pass.pass==index;
        const auto* mirror=context.device.state_mirror();const auto scope=pc_scene_next_scope();if(!mirror||!scope)return false;
        const auto& pixel=context.g.pixel_for_native_inputs();
        {PcSceneCpuScope timing(PcSceneCpuPhase::SeedPolicy);
        policy={};policy.pixel.tail={pixel.stage[3],pixel.stage[4]};policy.pixel.stage3_bound=pixel.texture[3].bound;
        policy.pixel.pixel14=context.g.pixel_shader_14();policy.pixel.glow=enhancements::glow_exposure_on();
        policy.pixel.xbox_lighting=enhancements::tweak_on(enhancements::Tweak::XboxLighting);
        policy.pixel.arcade_light_range=enhancements::arcade_light_range();
        policy.course_geometry_fixes=enhancements::tweak_on(enhancements::Tweak::CourseGeometryFixes);
        for(unsigned k=0;k<policy.fixed_pixel_shaders.size();++k)policy.fixed_pixel_shaders[k]=pixel.fixed_shader[k];}
        scope_owners.clear();last_bank=nullptr;last_owner.reset();
        {PcSceneCpuScope timing(PcSceneCpuPhase::SeedInputs);inputs=pc_scene_inputs(context.g,*mirror,scope,enhancements::tweak_anisotropy());}
        {PcSceneCpuScope timing(PcSceneCpuPhase::SeedPass);pass=pc_scene_pass(context,index,scope,native_course_api::SceneHistoryMode::Seed);}
        {PcSceneCpuScope timing(PcSceneCpuPhase::SeedHistory);
        if(pc_scene_inverse_cache_enabled())(void)context.g.world_inverse_cache.prepare();
        continuation.begin_seeded(inputs,pass.incoming,pass.alpha_scale_word);}
        animation=pass.incoming.animation;world=pass.incoming.world;
        inputs_ready=true;history_seeded=false;return true;
    }
    std::shared_ptr<PcNativeScenePublication> owner_for(PcFlushContext& context,PcPmtResources& bank,unsigned index){
        PcSceneCpuScope timing(PcSceneCpuPhase::Owner);
        const auto current=[&](const auto& owner){return owner&&owner->source==bank.native_course&&owner->source->revision==bank.native_course_revision&&owner->transport==transport;};
        if(last_bank==&bank&&current(last_owner)){++pc_native_scene_stats().owner_cache_hits;return last_owner;}
        for(auto& cached:scope_owners)if(cached.first==&bank&&current(cached.second)){
            last_bank=&bank;last_owner=cached.second;++pc_native_scene_stats().owner_cache_hits;return last_owner;
        }
        auto owner=pc_scene_publish(context,bank,policy,index);if(!owner)return {};
        scope_owners.push_back({&bank,owner});last_bank=&bank;last_owner=owner;return owner;
    }
    // The callback only materializes already accepted history and updates the
    // original matrix-cache cursor. It must not flush this pending batch again.
    template<class ReplayOriginal,class ConsumeAccepted>
    void flush_batch(ReplayOriginal&& replay,ConsumeAccepted&& consume){
        if(instances.empty())return;
        const bool accepted=[&]{PcSceneCpuScope timing(PcSceneCpuPhase::Commit);return transport->commit_scene(ticket,instances.data(),std::uint32_t(instances.size()));}();
        auto& stats=pc_native_scene_stats();
        if(accepted){
            PcSceneCpuScope timing(PcSceneCpuPhase::Journal);
            ++stats.batches;stats.instances+=instances.size();
            for(std::size_t k=0;k<instances.size();++k){const auto& source=pending[k];
                continuation.append(batch_owner,instances[k],source.flags,source.tag,source.matrix);stats.draws+=source.draws;
            }
            history_seeded=true;
        }else{
            transport->cancel_scene(ticket);consume();
            for(const auto& source:pending){replay(source.entry,source.flags);++stats.fallbacks;}
            inputs_ready=history_seeded=false;
        }
        pending.clear();instances.clear();batch_owner.reset();ticket={};
    }
    void consume(PcFlushContext& context,PcRenderStateAccess& state,bool& restore,bool& arcade,std::uint32_t& alpha_override){
        if(continuation.active&&!continuation.entries.empty()){
            last_matrix_tag=continuation.entries.back().matrix_tag;last_matrix_index=continuation.entries.back().matrix_index;
            const auto worlds=continuation.world_derivations,colours=continuation.colour_derivations;
            {PcSceneCpuScope timing(PcSceneCpuPhase::Boundary);continuation.apply(context,state,restore,arcade,alpha_override);}
            auto& stats=pc_native_scene_stats();++stats.boundaries;
            stats.world_derivations+=continuation.world_derivations-worlds;stats.colour_derivations+=continuation.colour_derivations-colours;
        }else continuation.active=false;
        inputs_ready=history_seeded=false;scope_owners.clear();last_bank=nullptr;last_owner.reset();
    }
    template<class ReplayOriginal,class ConsumeAccepted>
    bool submit(PcFlushContext& context,PcPmtResources& bank,const pmt_records::DrawEntry& entry,std::uint32_t flags,
            const native_course_api::SceneMatrix& world,std::uint32_t tag,
            ReplayOriginal&& replay,ConsumeAccepted&& consume){
        using namespace native_course_api;
        const auto decline=[&](PcSceneRefusal reason){pc_scene_refusal(reason,entry.resource,entry.object,entry.mesh,entry.pass);return false;};
        if(std::binary_search(overridden_banks.begin(),overridden_banks.end(),entry.resource)){++pc_native_scene_stats().override_refusals;return decline(PcSceneRefusal::OverrideBank);}
        if(std::binary_search(overridden_objects.begin(),overridden_objects.end(),(std::uint64_t(entry.resource)<<32)|entry.object)){++pc_native_scene_stats().override_refusals;return decline(PcSceneRefusal::OverrideObject);}
        const auto selected=[&]{PcSceneCpuScope timing(PcSceneCpuPhase::Select);return pc_native_course_select(bank,entry,flags);}();
        if(!selected.mesh){
            const auto reason=!bank.native_course?PcSceneRefusal::NoSource:entry.flags?PcSceneRefusal::InstanceFlags:
                entry.palette_count!=1u?PcSceneRefusal::Palette:entry.morph_target?PcSceneRefusal::Morph:PcSceneRefusal::Selection;
            return decline(reason);
        }
        const auto required=entry.pass?SceneAlpha:SceneOpaque;
        if(!(capabilities&required)||(selected.mesh->animated[entry.pass]&&!(capabilities&SceneAnimated)))return decline(PcSceneRefusal::Capability);
        if(pc_scene_source_preflight_enabled()){
            const auto restriction=selected.mesh->scene_source_restriction[entry.pass];
            if(restriction!=PcNativeSceneSourceRestriction::None){
                ++pc_native_scene_stats().source_preflight_refusals;
                const auto reason=restriction==PcNativeSceneSourceRestriction::FixedMode?PcSceneRefusal::FixedMode:
                    restriction==PcNativeSceneSourceRestriction::MissingBaseLayer?PcSceneRefusal::MissingBaseLayer:
                    restriction==PcNativeSceneSourceRestriction::ExtraLayers?PcSceneRefusal::ExtraLayers:PcSceneRefusal::Coordinates;
                return decline(reason);
            }
        }
        try{if(!seed(context,entry.pass))return decline(PcSceneRefusal::Seed);}catch(const std::bad_alloc&){return decline(PcSceneRefusal::Allocation);}
        std::shared_ptr<PcNativeScenePublication> owner;
        try{owner=owner_for(context,bank,entry.pass);}catch(const std::bad_alloc&){return decline(PcSceneRefusal::Allocation);}
        if(!owner)return decline(PcSceneRefusal::Publication);
        if(!PcSceneContinuation::supported(*owner,selected.object_index,selected.mesh_index,entry.pass))return decline(program_refusal(*owner,selected,entry.pass));
        if(batch_owner&&batch_owner!=owner){
            flush_batch(replay,consume);
            // A refused commit replays ordinary work and changes the seed.
            try{if(!seed(context,entry.pass))return decline(PcSceneRefusal::Seed);}catch(const std::bad_alloc&){return decline(PcSceneRefusal::Allocation);}
            try{owner=owner_for(context,bank,entry.pass);}catch(const std::bad_alloc&){return decline(PcSceneRefusal::Allocation);}
            if(!owner)return decline(PcSceneRefusal::Publication);
            if(!PcSceneContinuation::supported(*owner,selected.object_index,selected.mesh_index,entry.pass))return decline(program_refusal(*owner,selected,entry.pass));
        }
        if(instances.size()>=maximum||continuation.entries.size()+instances.size()>=continuation.entries.capacity())return decline(PcSceneRefusal::Capacity);
        try{PcSceneCpuScope timing(PcSceneCpuPhase::Instance);if(!pc_scene_instance(context,*owner,selected,entry,flags,world,animation,storage))return decline(PcSceneRefusal::Instance);}
        catch(const std::bad_alloc&){return decline(PcSceneRefusal::Allocation);}
        if(storage.instance.override_count&&!(capabilities&SceneTextureOverrides))return decline(PcSceneRefusal::OverrideCapability);
        if(!std::memcmp(storage.instance.world.data(),this->world.data(),64))storage.instance.flags|=SceneKeepWorld;
        if(!batch_owner){
            pass.history_mode=history_seeded?SceneHistoryMode::Continue:SceneHistoryMode::Seed;
            {PcSceneCpuScope timing(PcSceneCpuPhase::Reserve);
            if(transport->reserve_scene(owner->registration.owner,inputs,pass,maximum,ticket)!=Refusal::None)return decline(PcSceneRefusal::Reservation);}
            batch_owner=owner;
        }
        animation=storage.instance.animation;this->world=storage.instance.world;
        instances.push_back(storage.instance);
        pending.push_back({entry,flags,tag,entry.matrix,std::uint32_t(selected.mesh->draws[entry.pass].size())});
        return true;
    }
};
}
