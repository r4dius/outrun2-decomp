#pragma once
#include "platform/pc_native_pass.hpp"
#include <atomic>
#include <exception>
#include <cstdio>
#include <memory>
#include <map>
#include <tuple>
#include <vector>

namespace outrun::render {
// PRIVATE coordinator for either a direct endpoint or a relay-scheduled one.
// Endpoint owns native prepared programs/resources and implements:
//   Prepared; Prediction; capabilities(); register_owner(...); retire_owner(Owner);
//   preflight(const Journal&,const Prediction* accepted_predecessor,Prepared&);
//   prediction(const Prepared&) -> const Prediction&; completed(const Prepared&);
//   release(Prepared&) noexcept;
//   enter(Prepared&,const Begin&); emit(Prepared&,const Journal&,index);
//   leave(Prepared&); terminal(const Prepared&,Terminal&) noexcept;
//   submit(void(*)(void*),void*) noexcept -> bool; drain().
// preflight uses immutable publication/predicted semantic state, NEVER the
// concurrently changing device image. It copies any predecessor semantic state
// it needs into its own plan (no borrowed predecessor pointer survives return).
// Prediction is immutable from successful preflight until release; execution
// must NEVER mutate it, so next-pass preflight cannot race render-thread writes.
// A throwing/fallible preflight is converted to refusal and release is called
// on its partially prepared plan. release must be noexcept and valid then too.
// Admission retains/certifies the complete source and semantic resource domain.
// Sealed backends also reserve GPU work before success. RendererOwnedGpuSetup
// backends use ordinary native renderer allocation/cache policy during execution.
// A renderer failure aborts the accepted scope: it never becomes Original replay
// or a successful Terminal. Successful enter+leave remain exactly one pair.
// drain must settle ALL published callbacks before returning OR throwing.
// submit false guarantees no callback was queued or invoked. submit true invokes
// once, in accepted order. A direct submit may invoke immediately. A relay uses
// the raw callback below without copying Items, palettes or shared_ptr per item.
template<class Endpoint>
class NativePassTransport final:public platform::native_pass_api::PassTransport {
    using Api=platform::native_pass_api::PassTransport;
    using Refusal=platform::native_course_api::Refusal;
    using Journal=platform::PcNativePassJournal;
    using Ticket=platform::native_pass_api::Ticket;
    using Terminal=platform::native_pass_api::Terminal;
    using Access=platform::native_pass_detail::Access;
    enum class State:unsigned {Free,Prepared,Queued,Complete,Failed};
    struct Job {
        NativePassTransport* transport{};
        std::shared_ptr<const Journal> packet;
        typename Endpoint::Prepared plan;
        Ticket ticket;
        std::uint64_t prepared_epoch{};
        std::exception_ptr error;
        std::atomic<State> state{State::Free};
    };
    Endpoint& endpoint_;
    std::vector<std::unique_ptr<Job>> pool_;
    Job* pending_{};
    Job* tail_{};
    std::uint64_t next_serial_{1u},accepted_scope_{};
    bool detached_{},finishing_drained_{};
    platform::native_pass_api::Scheduler scheduler_;
    void* detached_scheduler_ctx_{};
    bool published_{};
    std::exception_ptr execution_error_;
    std::atomic<bool> execution_failed_{false};
    bool failure_reported_{};
    using Owner=platform::native_course_api::Owner;
    using OwnerKey=std::tuple<std::uint64_t,std::uint32_t,std::uint32_t>;
    struct OwnerRetirement {Owner owner;bool retiring{};};
    // Nodes allocate only at cold registration. Publication destruction marks
    // one existing node; it cannot allocate or wait for an unrelated pass.
    std::map<OwnerKey,OwnerRetirement> registered_;
    std::size_t pending_retirements_{};
    static OwnerKey owner_key(Owner owner)noexcept{return {owner.device_namespace,owner.slot,owner.generation};}
    void collect_retired()noexcept{
        if(!pending_retirements_)return;
        for(auto it=registered_.begin();it!=registered_.end();){
            if(!it->second.retiring){++it;continue;}
            const auto owner=it->second.owner;it=registered_.erase(it);--pending_retirements_;
            endpoint_.retire_owner(owner);++boundary_counts_.retire_applied;
        }
    }
    Refusal remember_registration(Refusal reason,Owner owner){
        if(reason!=Refusal::None)return reason;
        try{
            // Endpoint owner identities are unique for the complete device
            // epoch. Aliasing an existing owner is not a recoverable refusal.
            if(!registered_.emplace(owner_key(owner),OwnerRetirement{owner,false}).second)std::terminate();
        }catch(...){endpoint_.retire_owner(owner);throw;}
        published_=true;return Refusal::None;
    }
    // Written once by the ordered worker, or by the producer after drain has
    // settled the worker. The release flag publishes the immutable exception.
    void remember_failure(std::exception_ptr error)noexcept{
        if(!execution_failed_.load(std::memory_order_relaxed)){
            execution_error_=std::move(error);
            execution_failed_.store(true,std::memory_order_release);
        }
    }
    void report_failure()noexcept{
        if(failure_reported_)return;failure_reported_=true;
        try{if(auto error=execution_error())std::rethrow_exception(error);}
        catch(const std::exception& error){std::fprintf(stderr,"[native pass execution failed] %s\n",error.what());}
        catch(...){std::fputs("[native pass execution failed] Unknown renderer error\n",stderr);}
    }
    static void execute(void* payload){
        auto& job=*static_cast<Job*>(payload);auto& self=*job.transport;
        if(job.state.load(std::memory_order_acquire)!=State::Queued)std::terminate();
        if(self.execution_failed_.load(std::memory_order_acquire)){
            job.error=self.execution_error_;
            job.state.store(State::Failed,std::memory_order_release);return;
        }
        try{
            self.endpoint_.enter(job.plan,Access::begin(*job.packet));
            for(std::uint32_t k=0;k<job.packet->size();++k)
                self.endpoint_.emit(job.plan,*job.packet,k);
            self.endpoint_.leave(job.plan);
            job.state.store(State::Complete,std::memory_order_release);
        }catch(...){
            job.error=std::current_exception();self.remember_failure(job.error);
            job.state.store(State::Failed,std::memory_order_release);
            // Let the actual relay record its ordinary renderer failure. A
            // direct submit remains accepted after invoking this callback.
            throw;
        }
    }
    Job* find(Ticket ticket)noexcept{
        if(!ticket.serial)return nullptr;
        for(auto& job:pool_)if(job->ticket.serial==ticket.serial&&
                job->state.load(std::memory_order_acquire)!=State::Free)return job.get();
        return nullptr;
    }
    void release(Job& job)noexcept{
        endpoint_.release(job.plan);job.packet.reset();job.ticket={};job.prepared_epoch=0u;job.error=nullptr;
        job.state.store(State::Free,std::memory_order_release);
    }
public:
    struct BoundaryCounts {
        std::uint64_t registration_drains{},catalog_drains{},finish_drains{},retire_calls{},
            retire_drains{},retire_inside_finish{},retire_with_accepted_work{},retire_with_pending{},detach_drains{},
            retire_deferred{},retire_applied{};
    };
private:
    BoundaryCounts boundary_counts_;
public:
    const BoundaryCounts& boundary_counts()const noexcept{return boundary_counts_;}
    std::exception_ptr execution_error()const noexcept{
        return execution_failed_.load(std::memory_order_acquire)?execution_error_:std::exception_ptr{};
    }
    explicit NativePassTransport(Endpoint& endpoint)noexcept:endpoint_(endpoint){}
    ~NativePassTransport(){detach();}
    NativePassTransport(const NativePassTransport&)=delete;
    NativePassTransport& operator=(const NativePassTransport&)=delete;
    std::uint32_t pass_capabilities()const noexcept override{
        // The Scene checks this BEFORE allocating/preparing banks. Static
        // backend support is insufficient when its current producer scope
        // already forbids registration; a temporary refusal must stay cheap.
        if(detached_||execution_failed_.load(std::memory_order_acquire)||
           (scheduler_.can_prepare&&!scheduler_.can_prepare(scheduler_.ctx)))return 0u;
        return endpoint_.capabilities();
    }
    std::uint64_t publication_epoch()const noexcept override{return detached_?0u:endpoint_.publication_epoch();}
    void source_buffer_will_change(std::uint32_t handle)noexcept override{
        if(!detached_)endpoint_.source_buffer_will_change(handle);
    }
    bool install_scheduler(platform::native_pass_api::Scheduler value)noexcept override{
        if(value.detach_marker()){
            if(detached_)return value.ctx==detached_scheduler_ctx_;
            if(!scheduler_.valid()||scheduler_.ctx!=value.ctx)return false;
            detach();return true;
        }
        if(detached_||!value.valid())return false;
        if(scheduler_.valid())return scheduler_.ctx==value.ctx&&scheduler_.submit==value.submit&&
            scheduler_.drain==value.drain&&scheduler_.can_prepare==value.can_prepare;
        if(published_||pending_||tail_||next_serial_!=1u)return false;
        if(!endpoint_.install_scheduler(value))return false;
        scheduler_=value;return true;
    }
    Refusal register_pass_owner(std::shared_ptr<const platform::PcNativeCourseBank> source,
            const std::vector<platform::native_course_api::SceneTexture>& textures,
            const std::vector<platform::native_course_api::SceneMaterial>& materials,
            const std::vector<platform::PcPassProgramDescriptor>& descriptor_of,
            platform::native_course_api::Registration& registration,
            std::vector<platform::PcPassProgramRef>& prepared_of)override{
        if(detached_)return Refusal::UnsupportedResources;
        ++boundary_counts_.registration_drains;endpoint_.drain();collect_retired();
        const auto reason=endpoint_.register_owner(std::move(source),textures,materials,descriptor_of,registration,prepared_of);
        return remember_registration(reason,registration.owner);
    }
    void retire_pass_owner(platform::native_course_api::Owner owner)override{
        // Journal pins keep this callback unreachable while a packet needs it.
        // A different accepted pass can already be queued when an OLD pooled
        // journal releases its last publication. Keep obsolete metadata until
        // the existing finish boundary, rather than waiting for that new pass.
        // This CPU boundary never replaces backend GPU-fence resource leases.
        if(detached_)return;
        ++boundary_counts_.retire_calls;
        auto found=registered_.find(owner_key(owner));
        if(found==registered_.end()||found->second.retiring)return;
        found->second.retiring=true;++pending_retirements_;
        if(finishing_drained_){++boundary_counts_.retire_inside_finish;collect_retired();}
        else if(tail_){
            ++boundary_counts_.retire_deferred;
            ++boundary_counts_.retire_with_accepted_work;
            if(pending_)++boundary_counts_.retire_with_pending;
        }else{
            ++boundary_counts_.retire_drains;
            if(pending_)++boundary_counts_.retire_with_pending;
            endpoint_.drain();collect_retired();
        }
    }
    Refusal register_pass_catalog(const std::vector<platform::PcPassProgramDescriptor>& descriptors,
            const std::vector<std::vector<std::uint32_t>>& tokens,
            const std::vector<std::uint32_t>& compatibility_shaders,
            platform::native_course_api::Registration& registration,
            std::vector<platform::PcPassProgramRef>& prepared_of)override{
        if(detached_)return Refusal::UnsupportedResources;
        ++boundary_counts_.catalog_drains;endpoint_.drain();collect_retired();const auto reason=endpoint_.register_catalog(descriptors,tokens,compatibility_shaders,registration,prepared_of);
        return remember_registration(reason,registration.owner);
    }
    Refusal prepare_pass(std::shared_ptr<const Journal> packet,Ticket& out)noexcept override{
        using namespace platform::native_pass_api;
        out={};const auto caps=pass_capabilities();
        if(detached_||execution_failed_.load(std::memory_order_acquire)||!packet||!packet->sealed()||pending_)return Refusal::UnsupportedPass;
        if(scheduler_.can_prepare&&!scheduler_.can_prepare(scheduler_.ctx))return Refusal::UnsupportedPass;
        if((caps&RequiredCapabilities)!=RequiredCapabilities)return Refusal::UnsupportedPass;
        if(Access::endpoint(*packet)!=this)return Refusal::StaleOwner;
        for(const auto& pin:Access::owners(*packet)){
            const auto found=registered_.find(owner_key(pin.publication->registration.owner));
            if(found!=registered_.end()&&found->second.retiring)return Refusal::StaleOwner;
        }
        const auto& begin=Access::begin(*packet);
        // A queue boundary is a certified transition within an accepted chain,
        // never permission to seed from stale compatibility globals or to start
        // a new semantic scope. Refuse before Endpoint resource retention.
        if(begin.raster.history_mode==platform::native_course_api::SceneHistoryMode::BeginQueue&&
           (begin.seed_mode!=SeedMode::Carry||!(caps&QueueBoundaryCarry)||!tail_))return Refusal::UnsupportedPass;
        if(begin.seed_mode==SeedMode::Carry&&accepted_scope_!=begin.raster.history_scope)return Refusal::UnsupportedPass;
        if(!Access::palettes(*packet).empty()&&!(caps&PaletteSpans))return Refusal::UnsupportedProgram;
        if(!Access::colours(*packet).empty()&&!(caps&SourceColourRows))return Refusal::UnsupportedProgram;
        if(!Access::bindings(*packet).empty()&&!(caps&TextureBindings))return Refusal::UnsupportedProgram;
        for(const auto& item:Access::items(*packet)){
            if(item.reflection_override_present&&!(caps&InstanceReflection))return Refusal::UnsupportedProgram;
            if(item.owner>=Access::owners(*packet).size())return Refusal::StaleOwner;
            if(Access::owners(*packet)[item.owner].kind!=OwnerKind::Geometry)return Refusal::UnsupportedResources;
            const auto& source=*Access::owners(*packet)[item.owner].publication->source;
            if(item.instance.object>=source.objects.size())return Refusal::UnsupportedResources;
            const auto& object=source.objects[item.instance.object];
            if(item.instance.mesh>=object.meshes.size()||!object.meshes[item.instance.mesh].valid)return Refusal::UnsupportedResources;
        }
        // No serial ABA: exhaustion permanently refuses, rather than wrapping.
        if(!next_serial_||next_serial_==std::numeric_limits<std::uint64_t>::max())return Refusal::Capacity;
        Job* job=nullptr;
        for(auto& candidate:pool_)if(candidate->state.load(std::memory_order_acquire)==State::Free){job=candidate.get();break;}
        if(!job)try{pool_.push_back(std::make_unique<Job>());job=pool_.back().get();}
            catch(...){return Refusal::OutOfMemory;}
        job->transport=this;job->packet=std::move(packet);
        Refusal reason;
        const auto prepared_epoch=endpoint_.publication_epoch();
        try{reason=endpoint_.preflight(*job->packet,
            tail_?&endpoint_.prediction(tail_->plan):nullptr,job->plan);}
        catch(const std::bad_alloc&){reason=Refusal::OutOfMemory;}
        catch(...){reason=Refusal::UnsupportedProgram;}
        if(reason==Refusal::None&&endpoint_.publication_epoch()!=prepared_epoch)reason=Refusal::StaleOwner;
        if(reason!=Refusal::None){release(*job);return reason;}
        job->prepared_epoch=prepared_epoch;
        job->ticket={next_serial_++};job->state.store(State::Prepared,std::memory_order_release);
        pending_=job;out=job->ticket;return Refusal::None;
    }
    bool commit_pass(Ticket ticket)noexcept override{
        if(detached_||execution_failed_.load(std::memory_order_acquire)||!pending_||pending_->ticket.serial!=ticket.serial)return false;
        // A producer can open a query after prepare. Refuse before publishing
        // any native callback; cancel/original replay still owns the result.
        if(scheduler_.can_prepare&&!scheduler_.can_prepare(scheduler_.ctx))return false;
        // A source write can occur after preparation but before publication.
        // Already accepted jobs retain immutable old buffers; this unaccepted
        // plan must not be committed against a different resource epoch.
        if(pending_->prepared_epoch!=endpoint_.publication_epoch())return false;
        auto& job=*pending_;auto* previous=tail_;const auto previous_scope=accepted_scope_;
        // Publish the accepted predecessor chain before a direct submit invokes
        // execution. Failed submit restores it and has emitted/queued nothing.
        tail_=&job;accepted_scope_=Access::begin(*job.packet).raster.history_scope;
        job.state.store(State::Queued,std::memory_order_release);
        if(!endpoint_.submit(&execute,&job)){
            if(job.state.load(std::memory_order_acquire)!=State::Queued)std::terminate();
            job.state.store(State::Prepared,std::memory_order_release);
            tail_=previous;accepted_scope_=previous_scope;return false;
        }
        pending_=nullptr;return true;
    }
    bool finish_pass(Ticket ticket,Terminal& out)noexcept override{
        auto* job=find(ticket);
        // A handover represents the entire accepted prefix, never a middle
        // subset while later native commands have already changed the image.
        if(detached_||!job||job!=tail_||pending_)return false;
        ++boundary_counts_.finish_drains;
        try{endpoint_.drain();}
        catch(...){remember_failure(std::current_exception());report_failure();return false;}
        if(execution_failed_.load(std::memory_order_acquire)||job->state.load(std::memory_order_acquire)==State::Failed){
            report_failure();return false;
        }
        // Only this lexical scope is known to be drained. Retirement outside
        // finish either joins an accepted tail's next finish, or still drains:
        // ordinary relay calls bypass this coordinator. No persistent idle flag.
        struct FinishScope {
            bool& flag;bool previous;
            explicit FinishScope(bool& value)noexcept:flag(value),previous(value){flag=true;}
            ~FinishScope(){flag=previous;}
        } finish_scope(finishing_drained_);
        if(job->state.load(std::memory_order_acquire)!=State::Complete)std::terminate();
        endpoint_.terminal(job->plan,out);
        // release must retain a typed predicted tail carry in Endpoint if the
        // next pass is Carry; it must not retain pointers into released plans.
        endpoint_.completed(job->plan);
        const auto serial=ticket.serial;tail_=nullptr;
        for(auto& candidate:pool_)if(candidate->ticket.serial&&candidate->ticket.serial<=serial){
            if(candidate->state.load(std::memory_order_acquire)!=State::Complete)std::terminate();
            release(*candidate);}
        collect_retired();
        return true;
    }
    void cancel_pass(Ticket ticket)noexcept override{
        // Accepted work belongs to the endpoint and cannot be rolled back to
        // CPU fallback. Only an unaccepted prepared transaction can be canceled.
        if(pending_&&pending_->ticket.serial==ticket.serial){release(*pending_);pending_=nullptr;}
    }
    void detach()noexcept{
        if(detached_)return;++boundary_counts_.detach_drains;
        // Drain reports errors only after its published callbacks have settled.
        // Teardown releases failed plans as well as successful ones.
        try{endpoint_.drain();}
        catch(...){remember_failure(std::current_exception());report_failure();}
        pending_=nullptr;tail_=nullptr;
        detached_=true;detached_scheduler_ctx_=scheduler_.ctx;
        for(auto& job:pool_)if(job->state.load(std::memory_order_acquire)!=State::Free)release(*job);
        pool_.clear();
        collect_retired();registered_.clear();
        endpoint_.detach();scheduler_={};accepted_scope_=0u;
    }
};
}
