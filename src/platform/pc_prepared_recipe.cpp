#include "platform/pc_prepared_recipe.hpp"
#include "platform/gameplay_diagnostics.hpp"
#include <algorithm>
#include <cstring>

namespace outrun::platform {
namespace {
struct Counters {
    std::atomic<std::uint64_t> runs{},draws{},preparations{},source_checks{},source_check_bytes{};
    std::atomic<std::uint64_t> queued_runs{},queued_draws{},live_bytes{},token_bytes{},pool_full{};
    std::atomic<std::uint64_t> preparation_failures{},fallback_runs{},failed_packets{},failed_draws{};
} counters;
PcPreparedRecipeReasonTable<std::atomic<std::uint64_t>> reason_counters;
std::array<std::atomic<std::uint64_t>,std::size_t(PcPreparedRecipeExclusion::Count)> exclusion_counters{};
std::atomic<std::uint64_t> next_namespace{1};
std::uint64_t new_namespace() noexcept {
    auto value=next_namespace.load(std::memory_order_relaxed);
    while(value){const auto next=value==~std::uint64_t(0)?0:value+1;
        if(next_namespace.compare_exchange_weak(value,next,std::memory_order_relaxed))return value;}
    return 0;
}
void add(std::atomic<std::uint64_t>& value,std::uint64_t n=1) noexcept {value.fetch_add(n,std::memory_order_relaxed);}
}
PcPreparedRecipeStats pc_prepared_recipe_stats() noexcept {
    PcPreparedRecipeStats s;
#define COPY(n) s.n=counters.n.load(std::memory_order_relaxed)
    COPY(runs);COPY(draws);COPY(preparations);COPY(source_checks);COPY(source_check_bytes);
    COPY(queued_runs);COPY(queued_draws);COPY(live_bytes);COPY(token_bytes);COPY(pool_full);
    COPY(preparation_failures);COPY(fallback_runs);COPY(failed_packets);COPY(failed_draws);
#undef COPY
    return s;
}
void pc_prepared_recipe_note_preparation(bool success) noexcept {add(success?counters.preparations:counters.preparation_failures);}
void pc_prepared_recipe_note_source_check(std::size_t bytes) noexcept {add(counters.source_checks);add(counters.source_check_bytes,bytes);}
void pc_prepared_recipe_note_fallback() noexcept {add(counters.fallback_runs);}
void pc_prepared_recipe_note_failed_packet() noexcept {add(counters.failed_packets);}
void pc_prepared_recipe_merge_reasons(const PcPreparedRecipeReasonBatch& batch) noexcept {
    const auto merge=[](auto& to,const auto& from){for(std::size_t i=0;i<from.size();++i)if(from[i])add(to[i],from[i]);};
    merge(reason_counters.decisions,batch.decisions);merge(reason_counters.first_prediction,batch.first_prediction);
    merge(reason_counters.final_prediction,batch.final_prediction);merge(reason_counters.scan_stops,batch.scan_stops);
    add(reason_counters.flushes,batch.flushes);add(reason_counters.attempts,batch.attempts);
    add(reason_counters.scanned_nodes,batch.scanned_nodes);add(reason_counters.phase_samples,batch.phase_samples);add(reason_counters.predictions,batch.predictions);
}
void pc_prepared_recipe_note_exclusion(PcPreparedRecipeExclusion reason) noexcept {
    const auto at=std::size_t(reason);if(at<exclusion_counters.size())add(exclusion_counters[at]);
}
PcPreparedRecipeReasonStats pc_prepared_recipe_reason_stats() noexcept {
    PcPreparedRecipeReasonStats result;
    const auto copy=[](auto& to,const auto& from){for(std::size_t i=0;i<to.size();++i)to[i]=from[i].load(std::memory_order_relaxed);};
    copy(result.decisions,reason_counters.decisions);copy(result.first_prediction,reason_counters.first_prediction);
    copy(result.final_prediction,reason_counters.final_prediction);copy(result.scan_stops,reason_counters.scan_stops);copy(result.exclusions,exclusion_counters);
    result.flushes=reason_counters.flushes.load(std::memory_order_relaxed);result.attempts=reason_counters.attempts.load(std::memory_order_relaxed);
    result.scanned_nodes=reason_counters.scanned_nodes.load(std::memory_order_relaxed);result.phase_samples=reason_counters.phase_samples.load(std::memory_order_relaxed);
    result.predictions=reason_counters.predictions.load(std::memory_order_relaxed);return result;
}
const char* pc_prepared_recipe_reason_name(PcPreparedRecipeReason reason) noexcept {
    static constexpr const char* names[]{"AlreadyBlocked","AllocationLatched","RetirementRequested","LightDisabled","NonDirectionalLight",
        "EntryFlags","PaletteUnsupported","MorphUnsupported","MissingBank","NodeFlagsUnsupported","PreviouslyRejectedOwner","PreviouslyRejectedColourContext","PreviouslyRefusedPrefix",
        "BankIdentityChangedBeforePreparation","ControllerOwnerCapacity","StructuralUnsupported","PreparationMemoCapacity","PreparationDeferred","PreparationOutOfMemory","PreparationException","PreparationUnsupported",
        "UnregisteredOwner","MissingCpuMetadata","SourceIdentityOrBytesChanged","MathEnvironmentChanged","TextureRedirectChanged","SourceProofCapacity",
        "PositiveColourAlternative","ColourProviderException","TextureMatrixEye","InvalidFirstNodeOffset","InvalidFirstNodeId","FirstMeshMismatch",
        "RunTooShort","AnimationSampleException","FirstPredictionUnknown","FinalPredictionUnknown","TransportReservationRefused","CommitRefused","ExceptionalExit","Accepted"};
    static_assert(std::size(names)==std::size_t(PcPreparedRecipeReason::Count));
    return std::size_t(reason)<std::size(names)?names[std::size_t(reason)]:"Invalid";
}
const char* pc_prepared_prediction_reason_name(PcPreparedPredictionReason reason) noexcept {
    static constexpr const char* names[]{"None","SourceUnqualified","ObjectKeyCold","VertexDeclarationCold","ShapeFastDisabled","LayersFastEnabled","OrderedMaterialsEnabled","GlowDisabled",
        "NamespaceMissingOrChanged","IncomingFixedMode","IncomingMaterialMode","MaterialFlagsUnsupported","LayerFlagsUnsupported","TextureMissingOrExtraLayers","SourceColourModeUnsupported",
        "InitialShapeUnrepresentable","FinalShapeUnrepresentable","ShapeSlotCold","ShapeKeyCollision","ShapeShaderZero","CleanCpuShaderMismatch","CleanDeviceShaderMismatch","ProgramFamilyNotReady"};
    static_assert(std::size(names)==std::size_t(PcPreparedPredictionReason::Count));
    return std::size_t(reason)<std::size(names)?names[std::size_t(reason)]:"Invalid";
}
const char* pc_prepared_scan_stop_name(PcPreparedScanStop reason) noexcept {
    static constexpr const char* names[]{"QueueEnd","OrderBounds","ForeignResourceOrObject","EntryFlags","PaletteOrMorph","DifferentColourContext","NodeOffset","NodeId","MeshMismatch","MatrixIndex","WorldMismatch","MaximumNodes"};
    static_assert(std::size(names)==std::size_t(PcPreparedScanStop::Count));
    return std::size_t(reason)<std::size(names)?names[std::size_t(reason)]:"Invalid";
}
const char* pc_prepared_recipe_exclusion_name(PcPreparedRecipeExclusion reason) noexcept {
    static constexpr const char* names[]{"NoController","ShapeFastDisabled","LayersFastEnabled","LazyConstantsEnabled","SurfaceTrialEnabled","UnsafeMaterialProvider","ShaderCacheMissing","MirrorMissing",
        "GoalTrace","Census","RenderWorker","TemporalCapture","DiagnosticIsolation","Profiling","Attribution","PmtSkip","OrderedMaterials","GlowDisabled","SupportMismatch"};
    static_assert(std::size(names)==std::size_t(PcPreparedRecipeExclusion::Count));
    return std::size_t(reason)<std::size(names)?names[std::size_t(reason)]:"Invalid";
}
bool PcPreparedRecipeLease::plan(const std::uint32_t* handles,std::size_t count) noexcept {
    if(acquired_||(count&&!handles))return false;
    planned_=0;
    for(std::size_t i=0;i<count;++i){const auto h=handles[i];if(!h)continue;
        bool duplicate=false;for(std::size_t k=0;k<planned_;++k)duplicate|=handles_[k]==h;
        if(duplicate)continue;if(planned_==handles_.size()){planned_=0;return false;}handles_[planned_++]=h;
    }
    return planned_!=0;
}
bool PcPreparedRecipeLease::acquire(void* target,std::uint64_t cookie,AddRef acquire,Release release) noexcept {
    if(target_||acquired_||!planned_||!target||!cookie||!acquire||!release)return false;
    target_=target;cookie_=cookie;release_=release;
    try{while(acquired_<planned_){acquire(target_,handles_[acquired_]);++acquired_;}return true;}
    catch(...){retire_leases();return false;}
}
void PcPreparedRecipeLease::retire_leases() noexcept {
    // Invalidate first: metadata can outlive its renderer/transport.
    void* target=target_;const auto release=release_;target_=nullptr;cookie_=0;release_=nullptr;
    while(acquired_){const auto handle=handles_[--acquired_];if(target&&release)release(target,handle);}
}
unsigned pc_prepared_animation_group(std::uint32_t a) noexcept {return a==16?0:a==18?1:a==20?2:a==22?3:4;}
bool pc_prepared_recipe_frame_valid(const PcPreparedRecipeOwner& owner,const PcPreparedRecipeFrameView& view) noexcept {
    if(!owner.registered()||!view.count||view.count>512||!view.ids||!view.uniforms||!view.blends||owner.meshes.empty()||owner.meshes.size()>4)return false;
    for(unsigned i=0;i<view.count;++i){if(view.ids[i]>=owner.nodes.size())return false;
        const auto& node=owner.nodes[view.ids[i]];const auto phase=pc_prepared_animation_group(node.animation);
        if(!node.valid||node.mesh>=owner.meshes.size()||phase>=4||view.blends[phase].first>=4||view.blends[phase].second>=4)return false;
        const auto& mesh=owner.meshes[node.mesh];
        if(!mesh.vertex_shader||!mesh.declaration||!mesh.index_buffer||mesh.stride!=36||!mesh.draw_count||mesh.draw_count>2||!mesh.material_count||mesh.material_count>2)return false;
        for(const auto buffer:mesh.buffers)if(!buffer)return false;
        for(unsigned k=0;k<mesh.draw_count;++k){const auto& draw=mesh.draws[k];if(!draw.vertices||!draw.primitives||draw.material>=mesh.material_count||!mesh.materials[draw.material].texture)return false;}
    }
    return true;
}
struct PcPreparedRecipePool::Storage {
    struct Slot {
        std::atomic<unsigned> state{};
        std::uint32_t generation{},maximum_count{};
        PcPreparedRecipeFrame frame;
    };
    std::array<Slot,Slots> slots;
    std::array<std::shared_ptr<PcPreparedRecipeOwner>,Owners> owners;
    std::uint32_t generation{};
    unsigned next_slot{}; // Single producer only; consumers publish state0.
    bool exhausted{};
};
PcPreparedRecipePool::PcPreparedRecipePool():namespace_(new_namespace()){}
PcPreparedRecipePool::~PcPreparedRecipePool()=default;
bool PcPreparedRecipePool::register_owner(const std::shared_ptr<PcPreparedRecipeOwner>& owner,void* target,
        PcPreparedRecipeLease::AddRef acquire,PcPreparedRecipeLease::Release release,const std::uint32_t* handles,std::size_t count){
    if(!owner||!namespace_)return false;
    if(owner->registered())return storage_&&owner->namespace_cookie==namespace_&&owner->registration_slot<Owners&&storage_->owners[owner->registration_slot].get()==owner.get();
    if(!storage_)storage_=std::make_unique<Storage>();
    auto found=storage_->owners.begin();for(;found!=storage_->owners.end()&&*found;++found){}
    if(found==storage_->owners.end())return false;
    auto lease=std::make_shared<PcPreparedRecipeLease>();if(!lease->plan(handles,count))return false;
    if(!lease->acquire(target,namespace_,acquire,release))return false;
    owner->namespace_cookie=namespace_;owner->registration_slot=std::uint32_t(found-storage_->owners.begin());owner->lease=std::move(lease);*found=owner;registered_=true;return true;
}
bool PcPreparedRecipePool::reserve(const std::shared_ptr<const PcPreparedRecipeOwner>& owner,unsigned maximum,PcPreparedRecipeToken& token) noexcept {
    token={};if(!storage_||storage_->exhausted||!owner||!owner->lease||!owner->lease->valid_for(namespace_)||owner->namespace_cookie!=namespace_||
        owner->registration_slot>=Owners||storage_->owners[owner->registration_slot].get()!=owner.get()||!maximum||maximum>512)return false;
    for(unsigned probe=0;probe<Slots;++probe){const unsigned i=(storage_->next_slot+probe)%Slots;
        auto& slot=storage_->slots[i];if(slot.state.load(std::memory_order_acquire))continue;
        if(!++storage_->generation){storage_->exhausted=true;return false;}
        slot.generation=storage_->generation;slot.maximum_count=maximum;slot.frame.owner=owner;
        slot.state.store(1,std::memory_order_relaxed);storage_->next_slot=(i+1)%Slots;token={i,slot.generation};return true;
    }
    add(counters.pool_full);return false;
}
bool PcPreparedRecipePool::stage(PcPreparedRecipeToken token,const PcPreparedRecipeFrameView& view) noexcept {
    if(!gameplay_diag::surface_batch_diagnostics_allowed())return false;
    if(!storage_||token.slot>=Slots)return false;auto& slot=storage_->slots[token.slot];
    if(slot.state.load(std::memory_order_relaxed)!=1||slot.generation!=token.generation||!slot.frame.owner||view.count>slot.maximum_count||
       !pc_prepared_recipe_frame_valid(*slot.frame.owner,view))return false;
    auto& frame=slot.frame;frame.namespace_cookie=namespace_;frame.count=view.count;
    std::copy_n(view.ids,view.count,frame.ids.data());std::copy_n(view.uniforms,view.count,frame.uniforms.data());
    std::copy_n(view.blends,4,frame.blends.data());return true;
}
void PcPreparedRecipePool::publish(PcPreparedRecipeToken token) noexcept {
    auto& slot=storage_->slots[token.slot];std::uint64_t draws=0;
    const bool observe=gameplay_diag::work_enabled();
    for(unsigned i=0;i<slot.frame.count;++i){const auto& mesh=slot.frame.owner->meshes[slot.frame.owner->nodes[slot.frame.ids[i]].mesh];
        draws+=mesh.draw_count;if(observe)for(unsigned k=0;k<mesh.draw_count;++k){const gameplay_diag::DrawScope scope(mesh.draws[k].primitives);(void)scope;}}
    add(counters.queued_runs);add(counters.queued_draws,draws);
    add(counters.live_bytes,slot.frame.count*(sizeof(std::uint32_t)+sizeof(PcPreparedRecipeUniform))+4*sizeof(PcPreparedRecipeBlend));
    add(counters.token_bytes,32);slot.state.store(2,std::memory_order_release);
}
void PcPreparedRecipePool::cancel(PcPreparedRecipeToken token) noexcept {
    if(!storage_||token.slot>=Slots)return;auto& slot=storage_->slots[token.slot];
    if(slot.state.load(std::memory_order_relaxed)==1&&slot.generation==token.generation){slot.frame.owner.reset();slot.state.store(0,std::memory_order_release);}
}
const PcPreparedRecipeFrame* PcPreparedRecipePool::get(PcPreparedRecipeToken token)const noexcept {
    if(!storage_||token.slot>=Slots)return nullptr;const auto& slot=storage_->slots[token.slot];
    if(slot.state.load(std::memory_order_acquire)!=2||slot.generation!=token.generation||slot.frame.namespace_cookie!=namespace_||!slot.frame.owner)return nullptr;
    const auto& frame=slot.frame;return pc_prepared_recipe_frame_valid(*frame.owner,{frame.ids.data(),frame.uniforms.data(),frame.blends.data(),frame.count})?&frame:nullptr;
}
void PcPreparedRecipePool::completed(PcPreparedRecipeToken token,std::uint32_t draws,std::uint32_t failures) noexcept {
    auto& slot=storage_->slots[token.slot];slot.frame.owner.reset();slot.state.store(0,std::memory_order_release);
    add(counters.draws,draws);add(counters.failed_draws,failures);add(counters.runs);
}
void PcPreparedRecipePool::retire_leases() noexcept {
    if(!storage_)return;
    for(auto& owner:storage_->owners)if(owner){if(owner->lease)owner->lease->retire_leases();owner->registration_slot=~0u;}
    // The caller has drained all consumers, including failed malformed packets.
    for(auto& slot:storage_->slots){slot.frame.owner.reset();slot.state.store(0,std::memory_order_relaxed);}
    for(auto& owner:storage_->owners)owner.reset();
    storage_->next_slot=0;
    registered_=false;
}
void PcPreparedRecipePool::invalidate_namespace() noexcept {namespace_=new_namespace();}
PcPreparedRecipeController::PcPreparedRecipeController(PcPreparedRecipeSupport s):support(s),workspace(std::make_unique<PcPreparedRecipeWorkspace>()){}
PcPreparedRecipeController::~PcPreparedRecipeController()=default;
bool PcPreparedRecipeController::matches(PcPreparedRecipeSupport s)const noexcept {
    return support.transport&&support.transport==s.transport&&support.namespace_cookie&&support.namespace_cookie==s.namespace_cookie&&
        (s.flags&(PcPreparedRecipeStateSettersNoThrow|PcPreparedRecipeOwnedTransport))==(PcPreparedRecipeStateSettersNoThrow|PcPreparedRecipeOwnedTransport);
}
}
