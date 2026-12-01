// PRIVATE protocol proof only. Uses the actual journal/coordinator and a real
// asynchronous worker. This endpoint records protocol events; it is NOT proof
// of native material math, native GPU execution or actual GPU-fence retirement.
#include "render/native_pass_transport.hpp"
#include "platform/pc_pass_material_prologue.hpp"
#include <array>
#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <stdexcept>
#include <thread>

namespace p=outrun::platform;
namespace nca=p::native_course_api;
namespace npa=p::native_pass_api;
using A=p::native_pass_detail::Access;
static unsigned checks;
static void need(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
static constexpr nca::SceneMatrix Identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};

struct ProtocolEndpoint {
    struct Prediction {std::shared_ptr<const p::PcNativeScenePublication> carried_program_owner;};
    struct Prepared {Prediction predicted;bool lease{};};
    struct Packet {void(*execute)(void*){};void* value{};};
    struct Event {unsigned owner{},mesh{},override_key{},colour{},binding{},palette_mask{};};
    std::array<Packet,32> queue{};
    std::array<Event,64> events{};
    std::mutex mutex;
    std::condition_variable changed;
    std::thread worker;
    unsigned head{},tail{},queued{},running{},event_count{},enters{},leaves{},drains{},leases{},releases{};
    bool stop{},hold{true},fail_submit{},allocation_failure{};
    unsigned reject_owner{~0u};
    nca::SceneHistory actual;
    npa::Terminal cumulative;
    Prediction completed_prediction;
    npa::Begin pass;
    ProtocolEndpoint(){worker=std::thread([this]{run();});}
    ~ProtocolEndpoint(){
        {std::lock_guard<std::mutex> guard(mutex);hold=false;stop=true;}changed.notify_all();worker.join();
    }
    void run()noexcept{
        for(;;){Packet packet;
            {std::unique_lock<std::mutex> lock(mutex);changed.wait(lock,[&]{return stop||(!hold&&queued);});
                if(stop&&!queued)return;
                if(hold)continue;
                packet=queue[head++%queue.size()];--queued;++running;}
            packet.execute(packet.value);
            {std::lock_guard<std::mutex> guard(mutex);--running;}changed.notify_all();
        }
    }
    unsigned capabilities()const noexcept{return npa::RequiredCapabilities|npa::PaletteSpans|
        npa::SourceColourRows|npa::TextureBindings|npa::InstanceReflection;}
    std::uint64_t publication_epoch()const noexcept{return 1u;}
    nca::Refusal register_owner(std::shared_ptr<const p::PcNativeCourseBank>,
            const std::vector<nca::SceneTexture>&,const std::vector<nca::SceneMaterial>&,
            const std::vector<p::PcPassProgramDescriptor>&,nca::Registration&,
            std::vector<p::PcPassProgramRef>&){return nca::Refusal::UnsupportedProgram;}
    nca::Refusal register_catalog(const std::vector<p::PcPassProgramDescriptor>&,
            const std::vector<std::vector<unsigned>>&,const std::vector<unsigned>&,nca::Registration&,
            std::vector<p::PcPassProgramRef>&){return nca::Refusal::UnsupportedProgram;}
    // This protocol oracle owns its explicit worker; actual relay installation
    // and its callbacks are qualified separately by test_pass_device_relay.
    bool install_scheduler(npa::Scheduler)noexcept{return false;}
    void source_buffer_will_change(std::uint32_t)noexcept{} // Protocol endpoint owns no GPU buffers.
    void detach()noexcept{
        // Coordinator drain has joined every queued callback before clearing
        // the only retained completed publication/program prediction.
        completed_prediction={};actual={};cumulative={};pass={};
    }
    void retire_owner(nca::Owner){}
    const Prediction& prediction(const Prepared& plan)const noexcept{return plan.predicted;}
    nca::Refusal preflight(const p::PcNativePassJournal& journal,const Prediction* predecessor,Prepared& plan){
        plan.lease=true;++leases;
        if(allocation_failure)throw std::bad_alloc();
        for(const auto& owner:A::owners(journal))
            if(owner.publication->registration.owner.slot==reject_owner)return nca::Refusal::StaleOwner;
        plan.predicted=predecessor?*predecessor:completed_prediction;
        const auto& begin=A::begin(journal);
        if(begin.seed_mode==npa::SeedMode::Seed)plan.predicted={};
        if(!A::items(journal).empty())plan.predicted.carried_program_owner=
            A::owners(journal)[A::items(journal).back().owner].publication;
        return nca::Refusal::None;
    }
    void release(Prepared& plan)noexcept{
        if(plan.lease){--leases;++releases;}plan={};
    }
    void completed(const Prepared& plan)noexcept{completed_prediction=plan.predicted;}
    void enter(Prepared&,const npa::Begin& begin)noexcept{
        ++enters;pass=begin;
        if(begin.seed_mode==npa::SeedMode::Seed){actual=begin.raster.incoming;cumulative={};}
        p::pc_pass_apply_prologue_result(actual,begin.pass_pixel_dirty_delta);
    }
    void emit(Prepared&,const p::PcNativePassJournal& journal,unsigned index)noexcept{
        const auto& item=A::items(journal)[index];auto& event=events[event_count++];
        event.owner=A::owners(journal)[item.owner].publication->registration.owner.slot;
        event.mesh=item.instance.mesh;event.palette_mask=item.additional_matrix_write_mask;
        if(item.instance.override_count)event.override_key=item.instance.overrides[0].source_key;
        if(item.colour_rows.count)event.colour=A::colours(journal)[item.colour_rows.first].effective_source_words[3];
        if(item.texture_bindings.count)event.binding=A::bindings(journal)[item.texture_bindings.first].handle;
        // World/stream/material output oracle is intentionally a separate test.
        actual.colour_index=event.owner;
    }
    void leave(Prepared&)noexcept{
        ++leaves;cumulative.history=actual;cumulative.pixel_context=pass.pixel_context;
        cumulative.pass_alpha_mode4=pass.pass_alpha_mode4;
    }
    void terminal(const Prepared&,npa::Terminal& out)const noexcept{out=cumulative;}
    bool submit(void(*execute)(void*),void* value)noexcept{
        std::lock_guard<std::mutex> guard(mutex);
        if(fail_submit||queued==queue.size())return false;
        queue[tail++%queue.size()]={execute,value};++queued;changed.notify_all();return true;
    }
    void drain()noexcept{
        std::unique_lock<std::mutex> lock(mutex);++drains;
        changed.wait(lock,[&]{return !queued&&!running;});
    }
    void start()noexcept{{std::lock_guard<std::mutex> guard(mutex);hold=false;}changed.notify_all();}
};

using Transport=outrun::render::NativePassTransport<ProtocolEndpoint>;
static std::shared_ptr<const p::PcNativeScenePublication> publication(unsigned slot,std::atomic<unsigned>& retired){
    auto bank=std::make_shared<p::PcNativeCourseBank>();bank->objects.resize(1);
    auto& object=bank->objects[0];object.meshes.resize(3);object.materials.resize(1);
    for(auto& mesh:object.meshes)mesh.valid=true; // Deliberately empty-DIP meshes.
    auto* value=new p::PcNativeScenePublication;value->source=bank;
    value->registration.owner={37u,slot,1u};value->textures.resize(1);value->textures[0].handle=40;
    return {value,[&retired](const p::PcNativeScenePublication* p){++retired;delete p;}};
}
static npa::Begin begin(unsigned pass,npa::SeedMode mode){
    npa::Begin result;result.raster.history_scope=81;result.raster.pass=pass;
    result.seed_mode=mode;result.raster.incoming.applied_pixel_mode=99;
    result.raster.incoming.pixel_dirty=pass?999u:0u;
    result.pass_pixel_dirty_delta=!pass;result.pass_alpha_mode4=pass?3u:4u;
    return result;
}

int main(){try{
    std::atomic<unsigned> retired{};
    ProtocolEndpoint endpoint;Transport transport(endpoint);p::PcNativePassBuilder builder;
    auto owner_a=publication(1,retired),owner_b=publication(2,retired);
    std::weak_ptr<const p::PcNativeScenePublication> weak_a=owner_a,weak_b=owner_b;
    const auto good=nca::Refusal::None;
    const npa::Limits limits{2,3,4,1,1,3,2};
    need(builder.reset(begin(0,npa::SeedMode::Seed),transport),"Builder acquisition failed");
    need(builder.reserve(limits)==good,"Reservation failed");
    unsigned ai=npa::None,bi=npa::None;
    need(builder.owner({owner_a,&transport},ai)==good&&builder.owner({owner_b,&transport},bi)==good,"Owner admission failed");
    unsigned duplicate=npa::None;
    need(builder.owner({owner_a,&transport},duplicate)==good&&duplicate==ai,"Publication pin was not interned");
    npa::Item other;other.owner=bi;other.instance.world=Identity;other.instance.mesh=1;
    std::shared_ptr<const p::PcNativePassJournal> opaque;
    const p::PcNativePassJournal* first_slot=nullptr;
    { // Every borrowed source range ends its lifetime before prepare/commit.
    npa::TextureBinding binding{bi,0,91};npa::Span bindings;
    need(builder.texture_bindings(&binding,1,bindings)==good,"Texture capture failed");
    // Handle low bits differing by four collide in this four-slot flat index;
    // exact comparison must keep separate dynamic occurrences and reuse repeats.
    npa::TextureBinding changed_binding{bi,0,95};npa::Span changed_span,reused_span;
    need(builder.texture_bindings(&changed_binding,1,changed_span)==good&&changed_span.first!=bindings.first,"Hash collision aliased dynamic texture handles");
    need(builder.texture_bindings(&binding,1,reused_span)==good&&reused_span.first==bindings.first,"Exact binding span was not interned");
    nca::SceneMaterialOverride override;override.source_key=73;override.texture={owner_b->registration.owner,0};
    npa::ColourRow row;row.owner=ai;row.object=0;row.colour_index=2;row.effective_source_words[3]=0x3f123456;
    std::array<nca::SceneMatrix,2> palette{Identity,Identity};palette[1][12]=3.f;
    npa::Item item;item.owner=ai;item.instance.world=Identity;item.instance.overrides=&override;
    item.instance.override_count=1;item.texture_bindings=bindings;item.additional_matrix_write_mask=1;
    need(builder.append(item,palette.data(),2,&row,1)==good,"A append failed");
    need(builder.append(other,nullptr,0,nullptr,0)==good,"B append failed");
    item.instance.mesh=2;item.additional_matrix_write_mask=0;
    need(builder.append(item,nullptr,0,&row,1)==good,"A second append failed");
    need(builder.seal()==good,"Seal failed");
    opaque=builder.journal();first_slot=opaque.get();
    need(A::owners(*opaque).size()==2&&A::colours(*opaque).size()==1,"Pins/rows duplicated per mesh");
    need(builder.append(other,nullptr,0,nullptr,0)!=good,"Writable sealed journal alias survived");
    override.source_key=999;row.effective_source_words[3]=0;palette[1][12]=999.f;binding.handle=999;
    need(A::items(*opaque)[0].instance.overrides[0].source_key==73,"Borrowed override was not copied");
    need(A::matrices(*opaque)[1][12]==3.f&&A::bindings(*opaque)[0].handle==91,"Borrowed palette/binding was not copied");
    }
    npa::Ticket ot,at;
    need(transport.prepare_pass(opaque,ot)==good&&transport.commit_pass(ot),"Opaque admission failed");
    need(builder.reset(begin(1,npa::SeedMode::Carry),transport)&&builder.reserve(limits)==good,"Alpha acquisition failed");
    need(builder.owner({owner_b,&transport},bi)==good,"Alpha owner failed");
    other.owner=bi;other.instance.mesh=2;
    need(builder.append(other,nullptr,0,nullptr,0)==good&&builder.seal()==good,"Alpha append failed");
    auto alpha=builder.journal();
    need(alpha.get()!=first_slot,"In-flight pooled journal was reset");
    need(transport.prepare_pass(alpha,at)==good&&transport.commit_pass(at),"Carry rejected before opaque execution");
    need(endpoint.drains==0,"Opaque-to-alpha drained the worker");
    npa::Terminal terminal;
    need(!transport.finish_pass(ot,terminal),"Middle-prefix terminal escaped");
    owner_a.reset();owner_b.reset();need(!weak_a.expired()&&!weak_b.expired(),"Publications retired before execution");
    endpoint.start();need(transport.finish_pass(at,terminal),"Latest finish failed");
    need(endpoint.enters==2&&endpoint.leaves==2&&endpoint.event_count==4,"Per-bank pass boundary or omitted empty mesh");
    need(endpoint.events[0].owner==1&&endpoint.events[1].owner==2&&endpoint.events[2].owner==1&&endpoint.events[3].owner==2,"Owner/alpha order changed");
    need(endpoint.events[0].override_key==73&&endpoint.events[0].colour==0x3f123456&&endpoint.events[0].binding==91,"Captured payload changed");
    need(terminal.history.applied_pixel_mode==12&&terminal.history.pixel_dirty==1,"Carry prologue reseeded stale dirty state");
    need(terminal.pass_alpha_mode4==3&&endpoint.drains==1,"Terminal pass cache/drain count wrong");
    need(endpoint.leases==0,"Completed prepared lease leaked");
    opaque.reset();alpha.reset();
    need(builder.reset(begin(0,npa::SeedMode::Seed),transport)&&builder.reserve(limits)==good,"Pool reacquisition failed");
    // First free slot is reused only after all external tokens disappear.
    need(builder.seal()==good&&builder.journal().get()==first_slot,"Sole-owned journal capacity not reused");
    need(weak_a.expired()&&!weak_b.expired(),"Dead owner not released or live program carry lost");
    auto empty=builder.journal();npa::Ticket failure;
    endpoint.allocation_failure=true;const auto release_before=endpoint.releases;
    need(transport.prepare_pass(empty,failure)==nca::Refusal::OutOfMemory,"Prepare allocation did not refuse");
    need(!failure.serial&&endpoint.leases==0&&endpoint.releases==release_before+1,"Partial prepare not cleaned atomically");
    endpoint.allocation_failure=false;
    need(transport.prepare_pass(empty,failure)==good,"Prepare after OOM failed");
    endpoint.fail_submit=true;const auto events_before=endpoint.event_count;
    need(!transport.commit_pass(failure),"Failed submission reported acceptance");transport.cancel_pass(failure);
    need(endpoint.event_count==events_before&&endpoint.leases==0,"Failed submission emitted/leaked work");
    endpoint.fail_submit=false;empty.reset();
    auto live=weak_b.lock();need(bool(live),"Carry lifetime expired");
    need(builder.reset(begin(0,npa::SeedMode::Seed),transport)&&builder.reserve(limits)==good,"Rejection acquisition failed");
    need(builder.owner({live,&transport},bi)==good,"Rejection owner failed");other.owner=bi;
    need(builder.append(other,nullptr,0,nullptr,0)==good&&builder.seal()==good,"Rejection packet failed");
    endpoint.reject_owner=2;
    need(transport.prepare_pass(builder.journal(),failure)==nca::Refusal::StaleOwner,"All-owner preflight missed refusal");
    need(endpoint.event_count==events_before&&endpoint.leases==0,"First refusal emitted a native prefix");
    endpoint.reject_owner=~0u;live.reset();
    need(!transport.commit_pass(ot)&&!transport.finish_pass(at,terminal),"Stale ticket reused");
    transport.detach();
    need(transport.pass_capabilities()==0,"Detached endpoint still advertised support");
    std::printf("PASS: %u protocol checks; actual backend/material output qualification remains separate.\n",checks);
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
