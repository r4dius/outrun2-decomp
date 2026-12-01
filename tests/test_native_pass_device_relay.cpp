// PRIVATE scheduling/lifetime fixture. Uses the ACTUAL D3D9Relay and optional
// scene discovery adapters. It does not prove Vulkan output or GPU fencing.
#include "render/d3d9_relay.hpp"
#include "render/native_scene_transport.hpp"
#include "render/native_pass_transport.hpp"
#include "system/runtime_attribution.hpp"
#include <array>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <stdexcept>
#include <thread>

namespace p=outrun::platform;
namespace r=outrun::render;
namespace nca=p::native_course_api;
namespace npa=p::native_pass_api;
using Access=p::native_pass_detail::Access;
static unsigned checks;
static void need(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}

struct Events {
    struct Event {unsigned value{};std::thread::id thread;};
    std::mutex mutex;
    std::array<Event,128> entries;
    unsigned count{};
    void add(unsigned value)noexcept{
        std::lock_guard<std::mutex> guard(mutex);
        if(count==entries.size())std::terminate();
        entries[count++]={value,std::this_thread::get_id()};
    }
    void expect(unsigned at,unsigned value,const std::thread::id& producer){
        need(at<count&&entries[at].value==value,"Actual relay packet/pass order changed");
        need(entries[at].thread!=producer,"Native callback executed on producer thread");
    }
};
struct Marker {Events* events{};unsigned value{};};
static void mark(void* value){auto& m=*static_cast<Marker*>(value);m.events->add(m.value);}

struct RelayEndpoint {
    struct Prediction {};
    struct Prepared {Prediction predicted;bool held{};};
    p::PcSoftD3D9Device* device;
    Events& events;
    npa::Scheduler scheduler;
    unsigned registrations{},enters{},emits{},leaves{},releases{},drains{},detaches{},retired{},preflights{},completions{},terminals{};
    unsigned expected_cull{2u};
    std::uint64_t source_epoch{1u};
    bool detached{},entered_with_wrong_state{},direct{},throw_after_emit{};
    std::array<char,192> drain_error{};
    static constexpr const char* InjectedError="injected ordinary Context-like prepared emit failure";
    explicit RelayEndpoint(p::PcSoftD3D9Device& d,Events& e):device(&d),events(e){}
    bool install_scheduler(npa::Scheduler value)noexcept{
        if(detached||!value.ctx||!value.submit||!value.drain||!value.can_prepare)return false;
        if(scheduler.ctx)return scheduler.ctx==value.ctx&&scheduler.submit==value.submit&&scheduler.drain==value.drain&&scheduler.can_prepare==value.can_prepare;
        scheduler=value;return true;
    }
    void detach()noexcept{++detaches;device=nullptr;detached=true;}
    void source_buffer_will_change(std::uint32_t)noexcept{} // Scheduling fixture owns no prepared GPU buffers.
    unsigned capabilities()const noexcept{return detached?0u:npa::RequiredCapabilities;}
    std::uint64_t publication_epoch()const noexcept{return detached?0u:source_epoch;}
    nca::Refusal register_owner(std::shared_ptr<const p::PcNativeCourseBank>,
            const std::vector<nca::SceneTexture>&,const std::vector<nca::SceneMaterial>&,
            const std::vector<p::PcPassProgramDescriptor>& descriptors,nca::Registration& registration,
            std::vector<p::PcPassProgramRef>& prepared){
        need(direct||(scheduler.ctx&&scheduler.submit&&scheduler.drain),"Publication preceded actual relay scheduler installation");
        registration.owner={reinterpret_cast<std::uintptr_t>(this),registrations++,1u};
        prepared.resize(descriptors.size());
        for(unsigned k=0;k<prepared.size();++k)prepared[k]={registration.owner,k};
        return nca::Refusal::None;
    }
    nca::Refusal register_catalog(const std::vector<p::PcPassProgramDescriptor>&,
            const std::vector<std::vector<std::uint32_t>>&,const std::vector<std::uint32_t>&,nca::Registration&,
            std::vector<p::PcPassProgramRef>&){return nca::Refusal::UnsupportedProgram;}
    void retire_owner(nca::Owner){++retired;}
    const Prediction& prediction(const Prepared& plan)const noexcept{return plan.predicted;}
    nca::Refusal preflight(const p::PcNativePassJournal&,const Prediction*,Prepared& plan){
        ++preflights;
        if(detached||(!direct&&!scheduler.ctx))return nca::Refusal::UnsupportedPass;
        plan.held=true;return nca::Refusal::None;
    }
    void release(Prepared& plan)noexcept{if(plan.held)++releases;plan={};}
    void completed(const Prepared&)noexcept{++completions;}
    void enter(Prepared&,const npa::Begin&){
        ++enters;if(!device||device->render[p::d3d9::RS_CULLMODE]!=expected_cull)entered_with_wrong_state=true;
        events.add(20u);
    }
    void emit(Prepared&,const p::PcNativePassJournal&,unsigned){
        ++emits;events.add(21u); // One visible partial output precedes failure.
        if(throw_after_emit)throw std::runtime_error(InjectedError);
    }
    void leave(Prepared&){++leaves;events.add(22u);}
    void terminal(const Prepared&,npa::Terminal& out)noexcept{++terminals;out={};}
    bool submit(void(*execute)(void*),void* payload)noexcept{
        if(direct&&!detached){
            // The callback has been accepted once called. Its exception is
            // retained by the coordinator, never returned as false/refusal.
            try{execute(payload);}catch(...){}return true;
        }
        if(detached||!scheduler.submit)return false;
        return scheduler.submit(scheduler.ctx,execute,payload);
    }
    void drain(){
        ++drains;
        try{if(scheduler.drain)scheduler.drain(scheduler.ctx);}
        catch(const std::exception& error){
            std::snprintf(drain_error.data(),drain_error.size(),"%s",error.what());
            std::fprintf(stderr,"EXPECTED_RELAY_EXECUTION_ERROR %s\n",drain_error.data());throw;
        }
    }
};
using Coordinator=r::NativePassTransport<RelayEndpoint>;
struct TestHolder {
    RelayEndpoint endpoint;
    Coordinator transport;
    TestHolder(p::PcSoftD3D9Device& device,Events& events):endpoint(device,events),transport(endpoint){}
    void detach()noexcept{transport.detach();endpoint.detach();}
};
class RelayDevice final:public p::PcSoftD3D9Device {
public:
    RelayDevice(bool on,Events& events):PcSoftD3D9Device(16u,16u,RasterStorage::Gpu),enabled_(on){
        holder=new TestHolder(*this,events);
        scene_=new r::NativeSceneDeviceTransport<RelayDevice>(*this);
    }
    ~RelayDevice()override{holder->detach();scene_->detach();}
    nca::Transport* native_course_transport()override{return scene_;}
    // Scope admission is proved by the actual producer ledger, independently
    // of physical query execution. This fixture does not implement GPU queries.
    void query_issue(std::uint32_t,std::uint32_t)override{}
    TestHolder* holder{}; // Deliberate retirement-safe tombstone, like production.
private:
    friend class r::NativeSceneDeviceTransport<RelayDevice>;
    r::NativeSceneDeviceTransport<RelayDevice>* scene_{};
    bool enabled_{};
    npa::PassTransport* native_scene_pass_transport()noexcept{return enabled_?&holder->transport:nullptr;}
    static bool native_scene_enabled(){return false;}
    static bool native_scene_skip(){return false;}
    bool native_scene_live(unsigned value){return object(value)!=nullptr;}
    bool native_scene_check(unsigned,unsigned,unsigned,const std::array<unsigned,4>&,unsigned,unsigned,std::int32_t,unsigned,unsigned,unsigned){return false;}
    bool native_scene_ready()const{return false;}
    void native_scene_swapped(){}
    void native_scene_draw(std::int32_t,unsigned,unsigned,unsigned){std::terminate();}
};

static std::shared_ptr<const p::PcNativeScenePublication> publish(npa::PassTransport& transport){
    auto source=std::make_shared<p::PcNativeCourseBank>();source->objects.resize(1u);
    source->objects[0u].meshes.resize(1u);source->objects[0u].meshes[0u].valid=true;
    auto value=std::make_unique<p::PcNativeScenePublication>();value->source=source;
    std::vector<nca::SceneMaterial> materials(1u);std::vector<p::PcPassProgramDescriptor> descriptors(1u);
    std::vector<p::PcPassProgramRef> prepared;
    need(transport.register_pass_owner(source,{},materials,descriptors,value->registration,prepared)==nca::Refusal::None,"Relay owner publication failed");
    need(prepared.size()==1u&&prepared[0u].valid(),"Fixture publication program identity missing");
    return {value.release(),[&transport](const p::PcNativeScenePublication* owner){transport.retire_pass_owner(owner->registration.owner);delete owner;}};
}
static std::shared_ptr<const p::PcNativePassJournal> packet(npa::PassTransport& transport,p::PcNativePassBuilder& builder,
        const std::shared_ptr<const p::PcNativeScenePublication>& owner){
    npa::Begin begin;begin.raster.history_scope=41u;
    need(builder.reset(begin,transport),"Real relay journal reset failed");
    need(builder.reserve({1u,1u,0u,0u,0u,0u,0u})==nca::Refusal::None,"Real relay journal reserve failed");
    unsigned index=npa::None;need(builder.owner({owner,&transport},index)==nca::Refusal::None,"Real relay journal owner failed");
    npa::Item item;item.owner=index;
    need(builder.append(item,nullptr,0u,nullptr,0u)==nca::Refusal::None&&builder.seal()==nca::Refusal::None,"Real relay journal seal failed");
    return builder.journal();
}
static npa::Ticket submit(npa::PassTransport& transport,p::PcNativePassBuilder& builder,
        const std::shared_ptr<const p::PcNativeScenePublication>& owner){
    auto journal=packet(transport,builder,owner);
    npa::Ticket ticket;need(transport.prepare_pass(journal,ticket)==nca::Refusal::None,"Real relay preflight failed");
    need(transport.commit_pass(ticket),"Real relay commit failed");return ticket;
}

struct RetirementGate {
    std::mutex mutex;std::condition_variable changed;
    bool open{},retire_returned{};
    static void block(void* value){auto& gate=*static_cast<RetirementGate*>(value);
        std::unique_lock<std::mutex> lock(gate.mutex);gate.changed.wait(lock,[&]{return gate.open;});}
    void return_observed(){std::lock_guard<std::mutex> lock(mutex);retire_returned=true;changed.notify_all();}
    void watchdog(){
        std::unique_lock<std::mutex> lock(mutex);
        // Failure control only: the old synchronous drain must not hang the
        // fixture forever. Correctness uses counters/order, never elapsed time.
        changed.wait_for(lock,std::chrono::seconds(2),[&]{return retire_returned;});
        open=true;changed.notify_all();
    }
};

static void retained_error(Coordinator& transport){
    const auto error=transport.execution_error();need(bool(error),"Accepted failure lost its original exception");
    bool matched=false;
    try{std::rethrow_exception(error);}catch(const std::exception& value){
        matched=std::strcmp(value.what(),RelayEndpoint::InjectedError)==0;
        std::fprintf(stderr,"EXPECTED_RETAINED_EXECUTION_ERROR %s\n",value.what());
    }
    need(matched,"Accepted failure changed the retained original error text");
}
static void unchanged_failed_terminal(Coordinator& transport,npa::Ticket ticket){
    npa::Terminal terminal{};terminal.pass_alpha_mode4=0x12345678u;terminal.geometry.indices=0x87654321u;
    std::array<unsigned char,sizeof terminal> before{};std::memcpy(before.data(),&terminal,sizeof terminal);
    need(!transport.finish_pass(ticket,terminal),"Partially executed accepted pass reported successful finish");
    need(!std::memcmp(before.data(),&terminal,sizeof terminal),"Failed finish published a success Terminal");
    retained_error(transport);
}
static void relay_execution_failure(Events& events,const std::thread::id& producer,bool finish_first){
    TestHolder* tombstone{};std::shared_ptr<const p::PcNativeScenePublication> late;
    {
        RelayDevice device(true,events);tombstone=device.holder;
        auto relay=std::make_unique<r::D3D9Relay>(device);
        auto* api=relay->native_course_transport()->native_pass_transport();
        need(api==&tombstone->transport,"Fault control did not discover the actual Device coordinator");
        auto& transport=tombstone->transport;auto& endpoint=tombstone->endpoint;
        auto owner=publish(transport);late=owner;
        const auto start=events.count;const auto released=endpoint.releases;
        {
            RetirementGate gate;p::PcNativePassBuilder first,second;
            struct OpenGate {
                RetirementGate& gate;
                void open()noexcept{std::lock_guard<std::mutex> lock(gate.mutex);gate.open=true;gate.changed.notify_all();}
                ~OpenGate(){open();}
            } unblock{gate};
            relay->set_render_state(p::d3d9::RS_CULLMODE,2u);
            relay->enqueue_raw(&RetirementGate::block,&gate);
            endpoint.throw_after_emit=true;
            (void)submit(transport,first,owner);
            const auto latest=submit(transport,second,owner);
            Marker settled{&events,77u};relay->enqueue_raw(&mark,&settled);
            unblock.open();
            if(finish_first)unchanged_failed_terminal(transport,latest);
            else{transport.detach();retained_error(transport);}
            need(endpoint.enters==1u&&endpoint.emits==1u&&!endpoint.leaves,
                "Failure replayed output or entered a later poisoned callback");
            need(!endpoint.completions&&!endpoint.terminals,"Failed work published prediction or terminal success");
            need(std::strcmp(endpoint.drain_error.data(),RelayEndpoint::InjectedError)==0,
                "Actual scheduler drain swallowed the relay's original callback error");
            need(events.count==start+3u,"Accepted failure emitted extra GPU/replay events");
            events.expect(start,20u,producer);events.expect(start+1u,21u,producer);events.expect(start+2u,77u,producer);
            npa::Ticket refused;
            need(transport.prepare_pass(packet(transport,second,owner),refused)!=nca::Refusal::None&&!refused.serial,
                "Poisoned coordinator accepted new work after execution failure");
            transport.detach();
            need(endpoint.releases==released+2u&&endpoint.detached,"Detach leaked failed or suppressed accepted plans");
            need(!transport.pass_capabilities(),"Failed detach did not permanently tombstone discovery");
        }
        owner.reset();relay.reset();
    }
    const auto drains=tombstone->endpoint.drains;late.reset();
    need(tombstone->endpoint.drains==drains,"Late failed-publication retirement called a dead relay");
    std::printf("PASS_RELAY_FAILURE finish_first=%u accepted_jobs=2 partial_output_events=1 later_native_callbacks_suppressed=1 ordinary_tail_settled=1 success_terminal_calls=0 prediction_not_published=1 original_error_retained=1 failed_plans_released=2 late_retirement_safe=1 physical_gpu_proof=0\n",unsigned(finish_first));
}
static void direct_execution_failure(Events& events){
    p::PcSoftD3D9Device device(16u,16u,p::PcSoftD3D9Device::RasterStorage::Gpu);
    RelayEndpoint endpoint(device,events);endpoint.direct=true;endpoint.throw_after_emit=true;
    Coordinator transport(endpoint);auto owner=publish(transport);p::PcNativePassBuilder builder;
    const auto start=events.count;const auto ticket=submit(transport,builder,owner);
    unchanged_failed_terminal(transport,ticket);
    need(endpoint.enters==1u&&endpoint.emits==1u&&!endpoint.leaves&&!endpoint.completions&&!endpoint.terminals,
        "Direct callback exception became refusal, replay or success");
    need(events.count==start+2u,"Direct accepted failure emitted extra output");
    transport.detach();need(endpoint.releases==1u,"Direct failed plan was not released on detach");
    std::printf("PASS_DIRECT_FAILURE accepted_after_throw=1 finish_false=1 terminal_unchanged=1 original_error_retained=1 replay=0 physical_gpu_proof=0\n");
}
static void source_epoch_controls(Events& events,const std::thread::id& producer){
    RelayDevice device(true,events);r::D3D9Relay relay(device);
    auto* api=relay.native_course_transport()->native_pass_transport();
    need(api==&device.holder->transport,"Epoch control did not discover actual Relay coordinator");
    auto& transport=device.holder->transport;auto& endpoint=device.holder->endpoint;
    auto owner=publish(transport);p::PcNativePassBuilder builder;
    const auto start=events.count;const auto releases=endpoint.releases;
    npa::Ticket prepared;
    need(transport.prepare_pass(packet(transport,builder,owner),prepared)==nca::Refusal::None,
        "Epoch control could not prepare the old source version");
    ++endpoint.source_epoch;
    need(!transport.commit_pass(prepared),"Unpublished plan committed after source epoch changed");
    need(!endpoint.enters&&!endpoint.emits&&!endpoint.leaves&&events.count==start,
        "Epoch-refused commit emitted a native prefix");
    transport.cancel_pass(prepared);
    need(endpoint.releases==releases+1u&&!transport.execution_error(),
        "Cancel did not release stale unaccepted plan or turned refusal into execution failure");
    // The ordinary route is still usable exactly once after an unaccepted
    // refusal. These state/marker packets are scheduling proof, not a GPU draw.
    relay.set_render_state(p::d3d9::RS_CULLMODE,3u);
    Marker fallback{&events,78u};relay.enqueue_raw(&mark,&fallback);relay.drain();
    events.expect(start,78u,producer);
    need(events.count==start+1u&&device.render[p::d3d9::RS_CULLMODE]==3u,
        "Ordinary fallback packet order changed after stale commit cancellation");
    {
        RetirementGate gate;
        struct OpenGate {RetirementGate& gate;
            void open()noexcept{std::lock_guard<std::mutex> lock(gate.mutex);gate.open=true;gate.changed.notify_all();}
            ~OpenGate(){open();}
        } unblock{gate};
        relay.set_render_state(p::d3d9::RS_CULLMODE,2u);
        relay.enqueue_raw(&RetirementGate::block,&gate);
        const auto accepted=submit(transport,builder,owner);
        ++endpoint.source_epoch; // Already accepted old resources must survive.
        Marker after{&events,79u};relay.enqueue_raw(&mark,&after);unblock.open();
        npa::Terminal terminal;need(transport.finish_pass(accepted,terminal),
            "Source epoch change retroactively canceled an accepted immutable job");
        need(endpoint.enters==1u&&endpoint.emits==1u&&endpoint.leaves==1u&&endpoint.completions==1u&&endpoint.terminals==1u,
            "Accepted old-epoch job did not finish exactly once");
        need(!endpoint.entered_with_wrong_state&&!transport.execution_error(),"Accepted old-epoch work lost ordering or became a fault");
        for(unsigned k=0;k<4u;++k)events.expect(start+1u+k,std::array<unsigned,4>{20u,21u,22u,79u}[k],producer);
        need(events.count==start+5u,"Epoch controls duplicated ordinary or native output");
    }
    std::printf("PASS_SOURCE_EPOCH prepared_then_epoch_change_commit_refused=1 native_prefix_on_refusal=0 cancel_released=1 ordinary_fallback_marker_only=1 accepted_then_epoch_change_completes=1 retroactive_cancel=0 physical_gpu_proof=0\n");
}

int main(){try{
    const char* sleep=std::getenv("OR2_NATIVE_PASS_DRAIN_SLEEP");
    const unsigned expected_spin=p::RuntimeAttributionAvailable&&sleep&&std::strcmp(sleep,"1")==0?0u:20000u;
    std::printf("NATIVE_DRAIN_FIXTURE expected_main_spin_budget_ns=%u ordinary_main_spin_budget_ns=20000 separate_startup_process_modes=1 timing_assertions=0\n",expected_spin);
    const auto producer=std::this_thread::get_id();Events events;
    {RelayDevice off(false,events);r::D3D9Relay relay(off);
        need(!relay.native_course_transport()->native_pass_transport(),"Backend Off discovered an ordered-pass interface");
        Marker marker{&events,1u};relay.enqueue_raw(&mark,&marker);relay.drain();events.expect(0u,1u,producer);
        // Exercise the standalone scheduler helper on the ACTUAL relay too.
        // This explicit fixture call does not enable native scene discovery.
        Marker native_marker{&events,2u};relay.enqueue_raw(&mark,&native_marker);
        r::NativePassRelaySchedule<r::D3D9Relay> schedule(relay);schedule.drain();events.expect(1u,2u,producer);
        need(!relay.native_course_transport()->native_pass_transport(),"Native wait control enabled an unsupported backend");
    }
    TestHolder* first_holder{};TestHolder* second_holder{};TestHolder* final_holder{};
    std::shared_ptr<const p::PcNativeScenePublication> late_owner;
    {RelayDevice first(true,events),second(true,events);first_holder=first.holder;second_holder=second.holder;
        auto relay=std::make_unique<r::D3D9Relay>(first);
        const auto query=relay->create_occlusion_query(),other_query=relay->create_occlusion_query();
        need(query&&other_query&&query!=other_query,"Actual relay query handle creation failed");
        relay->query_issue(query,2u);relay->query_issue(query,2u); // Restart is idempotent, before discovery.
        auto* transport=relay->native_course_transport()->native_pass_transport();
        need(transport==&first_holder->transport,"Relay created a second coordinator");
        need(relay->native_course_transport()->native_pass_transport()==transport,"Repeated relay discovery changed coordinator");
        need(first_holder->endpoint.scheduler.ctx==relay.get(),"Actual relay scheduler context not installed");
        need(first_holder->endpoint.scheduler.can_prepare&&!first_holder->endpoint.scheduler.can_prepare(relay.get()),"Query BEGIN before discovery was forgotten");
        need(transport->install_scheduler(first_holder->endpoint.scheduler),"Identical scheduler installation was not idempotent");
        need(!transport->install_scheduler({nullptr,nullptr,nullptr}),"Empty scheduler reset enabled direct mode");
        {r::D3D9Relay other(first);need(!other.native_course_transport()->native_pass_transport(),"Different live relay replaced scheduler");}
        auto owner=publish(*transport);p::PcNativePassBuilder builder;
        relay->query_issue(other_query,2u);
        auto blocked_packet=packet(*transport,builder,owner);npa::Ticket blocked;
        const auto preflights_before=first_holder->endpoint.preflights;
        need(transport->prepare_pass(blocked_packet,blocked)==nca::Refusal::UnsupportedPass&&!blocked.serial,
            "Active query accepted native pass preparation");
        need(first_holder->endpoint.preflights==preflights_before,"Query refusal occurred after endpoint preflight");
        relay->query_issue(query,1u);relay->query_issue(query,1u);
        need(!first_holder->endpoint.scheduler.can_prepare(relay.get()),"Ending one query cleared another active scope");
        relay->query_issue(other_query,1u);
        need(first_holder->endpoint.scheduler.can_prepare(relay.get()),"Final query END did not permit later native work");
        blocked_packet.reset();
        const auto start=events.count;Marker before{&events,10u},after{&events,30u};
        relay->set_render_state(p::d3d9::RS_CULLMODE,2u);relay->enqueue_raw(&mark,&before);
        const auto ticket=submit(*transport,builder,owner);
        relay->set_render_state(p::d3d9::RS_CULLMODE,3u);relay->enqueue_raw(&mark,&after);
        npa::Terminal terminal;need(transport->finish_pass(ticket,terminal),"Actual relay terminal finish failed");
        for(unsigned k=0;k<5u;++k)events.expect(start+k,std::array<unsigned,5>{10u,20u,21u,22u,30u}[k],producer);
        need(!first_holder->endpoint.entered_with_wrong_state,"Native callback bypassed preceding ordinary relay packet");
        need(first.render[p::d3d9::RS_CULLMODE]==3u,"Ordinary packet following pass was lost");

        // An unrelated publication can lose its last producer reference AFTER
        // the next pass was accepted. It must join that pass's existing finish,
        // retaining metadata without waiting on this deliberately held worker.
        auto obsolete=publish(*transport);RetirementGate gate;
        relay->set_render_state(p::d3d9::RS_CULLMODE,2u);
        relay->enqueue_raw(&RetirementGate::block,&gate);
        const auto held_ticket=submit(*transport,builder,owner);
        const auto before_retire=first_holder->transport.boundary_counts();
        const auto retired_before=first_holder->endpoint.retired;
        std::thread watchdog([&]{gate.watchdog();});
        obsolete.reset();
        const auto after_retire=first_holder->transport.boundary_counts();
        const auto retired_at_return=first_holder->endpoint.retired;
        gate.return_observed();watchdog.join();
        need(after_retire.retire_deferred==before_retire.retire_deferred+1u,"Obsolete owner did not defer to the accepted tail");
        need(after_retire.retire_drains==before_retire.retire_drains,"Obsolete owner introduced another CPU drain");
        need(retired_at_return==retired_before,"Metadata retired before the existing safe boundary");
        need(transport->finish_pass(held_ticket,terminal),"Deferred retirement lost the accepted pass");
        need(first_holder->endpoint.retired==retired_before+1u,"Existing finish did not retire obsolete metadata");
        need(first_holder->transport.boundary_counts().retire_applied==before_retire.retire_applied+1u,"Deferred metadata was not collected exactly once");

        const auto before_replace=first_holder->endpoint.leaves;
        relay->set_render_state(p::d3d9::RS_CULLMODE,2u);(void)submit(*transport,builder,owner);
        relay->set_device(second);
        need(first_holder->endpoint.leaves==before_replace+1u,"Device replacement did not drain accepted old-device pass");
        need(!transport->pass_capabilities(),"Replaced device coordinator remained live");
        auto* replacement=relay->native_course_transport()->native_pass_transport();
        need(replacement==&second_holder->transport&&replacement!=transport,"Replacement reused old coordinator");
        need(second_holder->endpoint.scheduler.ctx==relay.get(),"Replacement did not install actual live relay");
        auto replacement_owner=publish(*replacement);
        auto replacement_packet=packet(*replacement,builder,replacement_owner);
        need(!second_holder->endpoint.scheduler.can_prepare(relay.get()),"Device replacement assumed an empty query namespace");
        need(replacement->prepare_pass(replacement_packet,blocked)==nca::Refusal::UnsupportedPass&&!blocked.serial,
            "Uncertified replacement query namespace accepted work");
        Marker final{&events,40u};relay->enqueue_raw(&mark,&final);
        relay.reset();
        need(events.entries[events.count-1u].value==40u,"Relay destruction lost final ordered callback");
        need(!replacement->pass_capabilities(),"Relay destruction reverted coordinator to direct mode");
        need(!replacement->install_scheduler(second_holder->endpoint.scheduler),"Detached coordinator reaccepted live callbacks");
        need(replacement->install_scheduler({second_holder->endpoint.scheduler.ctx,nullptr,nullptr}),"Matching detach marker was not idempotent");
    }
    {RelayDevice fresh(true,events);final_holder=fresh.holder;auto relay=std::make_unique<r::D3D9Relay>(fresh);
        auto* transport=relay->native_course_transport()->native_pass_transport();
        need(transport==&final_holder->transport&&final_holder->endpoint.scheduler.can_prepare(relay.get()),"Fresh relay scope was not initially certified empty");
        auto owner=publish(*transport);late_owner=owner;p::PcNativePassBuilder builder;
        const auto before_destroy=final_holder->endpoint.leaves;
        relay->set_render_state(p::d3d9::RS_CULLMODE,2u);(void)submit(*transport,builder,owner);
        Marker final{&events,50u};relay->enqueue_raw(&mark,&final);relay.reset();
        need(final_holder->endpoint.leaves==before_destroy+1u,"Relay destruction dropped accepted work");
        need(events.entries[events.count-1u].value==50u,"Fresh relay destruction lost final ordered callback");
        need(!transport->pass_capabilities(),"Destroyed fresh relay reverted to direct mode");
    }
    const auto detached_drains=final_holder->endpoint.drains;late_owner.reset();
    need(final_holder->endpoint.drains==detached_drains,"Late publication retirement called destroyed relay");
    for(bool unknown_handle:{false,true}){RelayDevice device(true,events);r::D3D9Relay relay(device);
        const auto query=relay.create_occlusion_query();need(query!=0u,"Unknown-scope fixture query creation failed");
        relay.query_issue(unknown_handle?0u:query,unknown_handle?2u:0x80u);
        auto* transport=relay.native_course_transport()->native_pass_transport();
        need(transport==&device.holder->transport&&!device.holder->endpoint.scheduler.can_prepare(&relay),"Unknown query handle/flags were assumed safe");
        relay.query_issue(query,1u);
        need(!device.holder->endpoint.scheduler.can_prepare(&relay),"A later END guessed an unknown query scope clear");
    }
    relay_execution_failure(events,producer,true);relay_execution_failure(events,producer,false);direct_execution_failure(events);
    source_epoch_controls(events,producer);
    std::printf("PASS actual_relay_checks=%u events=%u old_enters=%u old_leaves=%u replacement_enters=%u replacement_leaves=%u destruction_enters=%u query_before_discovery_refused=1 overlapping_query_scope_preserved=1 query_end_permits=1 unknown_query_scope_refused=1 replacement_namespace_refused=1 deferred_retire_no_extra_wait=1 late_retire_dead_callback=0 gpu_query_proof=0 gpu_output_proof=0\n",
        checks,events.count,first_holder->endpoint.enters,first_holder->endpoint.leaves,second_holder->endpoint.enters,second_holder->endpoint.leaves,final_holder->endpoint.enters);
    return 0;
}catch(const std::exception& error){std::fprintf(stderr,"FAIL actual relay: %s\n",error.what());return 1;}}
