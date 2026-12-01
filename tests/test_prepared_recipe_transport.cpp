#include "render/d3d9_relay.hpp"
#include "enhancements/fsr_motion.hpp"
#include "platform/pc_prepared_recipe_replay.hpp"
#include "platform/pc_surface_batch_runtime.hpp"
#include "platform/gameplay_diagnostics.hpp"
#include "platform/soft_particle_context.hpp"
#include "enhancements/hud_widescreen.hpp"
#include "render/d3d9_compact_packets.hpp"
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <malloc.h>
#include <mutex>
#include <new>
#include <stdexcept>
namespace allocation_proof {
thread_local bool forbidden{};
std::atomic<unsigned> rejected{};
void check(){if(forbidden){++rejected;throw std::bad_alloc();}}
}
void* operator new(std::size_t bytes){allocation_proof::check();if(void* p=std::malloc(bytes?bytes:1))return p;throw std::bad_alloc();}
void* operator new[](std::size_t bytes){return ::operator new(bytes);}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete[](void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}
void operator delete[](void* p,std::size_t)noexcept{std::free(p);}
void* operator new(std::size_t bytes,std::align_val_t alignment){allocation_proof::check();if(void* p=_aligned_malloc(bytes?bytes:1,std::size_t(alignment)))return p;throw std::bad_alloc();}
void* operator new[](std::size_t bytes,std::align_val_t alignment){return ::operator new(bytes,alignment);}
void operator delete(void* p,std::align_val_t)noexcept{_aligned_free(p);}
void operator delete[](void* p,std::align_val_t)noexcept{_aligned_free(p);}
void operator delete(void* p,std::size_t,std::align_val_t)noexcept{_aligned_free(p);}
void operator delete[](void* p,std::size_t,std::align_val_t)noexcept{_aligned_free(p);}
using namespace outrun::platform;
using namespace outrun::render;
namespace {
unsigned checks;
void need(bool condition,const char* text){++checks;if(!condition)throw std::runtime_error(text);}
struct Gate {
    std::mutex mutex;std::condition_variable cv;bool entered{},released{};
    void wait(){std::unique_lock<std::mutex> lock(mutex);entered=true;cv.notify_all();cv.wait(lock,[&]{return released;});}
    void started(){std::unique_lock<std::mutex> lock(mutex);need(cv.wait_for(lock,std::chrono::seconds(2),[&]{return entered;}),"Worker did not reach gate");}
    void release(){std::lock_guard<std::mutex> lock(mutex);released=true;cv.notify_all();}
    ~Gate(){release();}
};
struct Draw {
    std::array<std::uint32_t,6> args{};PcSurfaceDeviceSnapshot state;unsigned ui{},soft{};
    std::uint64_t temporal{};
};
struct Device:PcSoftD3D9Device {
    Device():PcSoftD3D9Device(8,8){}
    bool known{true},fail_unknown{};unsigned attempts{},fail_at{},releases{};std::vector<Draw> draws;
    PcPreparedRecipeSupport prepared_recipe_support()const noexcept override{return {known?std::uint32_t(PcPreparedRecipeStateSettersNoThrow):0u,nullptr,0};}
    unsigned references(unsigned handle)const{const auto* value=object(handle);return value?value->refs:0;}
    void release(unsigned h)override{++releases;PcSoftD3D9Device::release(h);}
    std::uint32_t draw_indexed_primitive(std::uint32_t type,std::int32_t base,std::uint32_t minimum,std::uint32_t vertices,std::uint32_t start,std::uint32_t count)override{
        ++attempts;if(fail_at&&attempts==fail_at){if(fail_unknown)throw 7;throw std::runtime_error("Injected recipe DIP failure");}
        Draw draw;draw.args={type,std::uint32_t(base),minimum,vertices,start,count};draw.state.capture(*this);
        draw.ui=outrun::enhancements::ui_layer_context();draw.soft=g_pc_soft_particles;
        draw.temporal=outrun::enhancements::fsr_draw_identity();draws.push_back(std::move(draw));return 0;
    }
};
bool same(const Draw& a,const Draw& b){return a.args==b.args&&a.ui==b.ui&&a.soft==b.soft&&a.temporal==b.temporal&&a.state.material==b.state.material&&
    a.state.vertex_shader==b.state.vertex_shader&&a.state.declaration==b.state.declaration&&a.state.indices==b.state.indices&&
    !std::memcmp(a.state.constants.data(),b.state.constants.data(),sizeof a.state.constants)&&
    !std::memcmp(a.state.streams.data(),b.state.streams.data(),sizeof a.state.streams);}
void equal(const std::vector<Draw>& a,const std::vector<Draw>& b){need(a.size()==b.size(),"Ordered DIP count changed");
    for(std::size_t i=0;i<a.size();++i)need(same(a[i],b[i]),"Original DIP arguments/state/context changed");}
}
int main(){try{
    Device device,replacement;std::shared_ptr<PcPreparedRecipeOwner> retained;
    const auto diagnostics_mode=gameplay_diag::mode.load();gameplay_diag::mode=16;
    outrun::enhancements::fsr_begin_capture(false);
    {bool refused=false;allocation_proof::forbidden=true;try{::operator new(17);}catch(const std::bad_alloc&){refused=true;}
        allocation_proof::forbidden=false;need(refused&&allocation_proof::rejected==1,"Allocation failure control was ineffective");}
    {
        outrun::render::g_relay_batch_reuse=false;outrun::render::g_relay_defer_constants=true;
        Device probe;D3D9Relay receiver(probe);auto cold_owner=std::make_shared<PcPreparedRecipeOwner>();
        const auto buffer=receiver.create_vertex_buffer(144,0,0,1);receiver.drain();
        receiver.set_render_state(200,123);
        const float vs[4]{.25f,.5f,.75f,1.f},ps[4]{.125f,.375f,.625f,.875f};
        receiver.set_vertex_shader_constant_f(12,vs,1);receiver.set_pixel_shader_constant_f(6,ps,1);
        bool registered=false;allocation_proof::forbidden=true;
        try{registered=receiver.register_owner(cold_owner,&buffer,1);}catch(...){allocation_proof::forbidden=false;throw;}
        allocation_proof::forbidden=false;need(!registered&&allocation_proof::rejected==2,"Capacity reservation did not refuse before pending-state mutation");
        receiver.drain();need(probe.render[200]==123&&!std::memcmp(probe.vs_constants[12].data(),vs,16)&&!std::memcmp(probe.ps_constants[6].data(),ps,16),
            "Failed capacity reservation erased the queued state or pending VS12/PS6");
        need(!cold_owner->registered()&&probe.references(buffer)==1&&probe.draws.empty(),"Failed registration retained references or drew a prefix");
        receiver.release(buffer);receiver.drain();
        outrun::render::g_relay_batch_reuse=true;outrun::render::g_relay_defer_constants=false;
    }
    {
    D3D9Relay relay(device);
    relay.enqueue([]{static thread_local outrun::enhancements::FsrReplayIdentity identity(0xbadf00d1234ull);(void)identity;});relay.drain();
    device.known=false;need(!relay.prepared_recipe_support().transport,"Unknown setter capability admitted");device.known=true;
    const auto empty_cookie=relay.prepared_recipe_support().namespace_cookie;relay.retire_prepared_owners();
    need(empty_cookie!=relay.prepared_recipe_support().namespace_cookie,"Empty retirement reused a stale support namespace");
    {const auto cookie=relay.prepared_recipe_support().namespace_cookie;relay.set_device(device);
        need(cookie!=relay.prepared_recipe_support().namespace_cookie,"Empty set_device reused a support namespace");}
    {Device donor_device;D3D9Relay donor(donor_device);const auto cookie=relay.prepared_recipe_support().namespace_cookie;
        relay.adopt_state(donor);need(cookie!=relay.prepared_recipe_support().namespace_cookie,"Empty adopt_state reused a support namespace");}
    const auto support=relay.prepared_recipe_support();need(support.transport&&support.namespace_cookie,"Known owner lacks stable namespace");
    auto owner=std::make_shared<PcPreparedRecipeOwner>();owner->meshes.resize(1);auto& mesh=owner->meshes[0];mesh.stride=36;
    std::vector<unsigned> handles;
    for(auto& buffer:mesh.buffers){buffer=relay.create_vertex_buffer(4*36,0,0,1);handles.push_back(buffer);}
    mesh.index_buffer=relay.create_index_buffer(6,0,0x65,1);handles.push_back(mesh.index_buffer);
    const std::uint16_t triangle[3]{0,1,2};auto* index=relay.lock(mesh.index_buffer,0,6,0);need(index,"Original index storage missing");std::memcpy(index,triangle,6);relay.unlock(mesh.index_buffer);
    const unsigned vs[]{0xfffe0101u,0xffffu};mesh.vertex_shader=relay.create_vertex_shader(vs);handles.push_back(mesh.vertex_shader);
    const PcVertexElement elements[]{{0,0,2,0,0,0},{PcDeclEndStream,0,0,0,0,0}};
    mesh.declaration=relay.create_vertex_declaration(elements);handles.push_back(mesh.declaration);
    mesh.material_count=mesh.draw_count=2;
    for(unsigned k=0;k<2;++k){mesh.materials[k].texture=relay.create_texture(1,1,1,0,0x15,1);handles.push_back(mesh.materials[k].texture);
        mesh.materials[k].address_v=k?3:1;mesh.materials[k].lod_bias=k?0x3f000000u:0;
        mesh.draws[k]={0,4,0,1,k};}
    owner->nodes[0]={0,16,true};owner->nodes[1]={0,18,true};relay.drain();
    const auto packets_off=relay.take_stats().packets;
    (void)packets_off;const auto before=pc_prepared_recipe_stats();
    for(unsigned n=0;n<32;++n)need(relay.prepared_recipe_support().namespace_cookie==support.namespace_cookie,"Support query changed namespace");
    need(!relay.take_stats().packets&&pc_prepared_recipe_stats().queued_runs==before.queued_runs,"Unused support query produced recipe work");
    device.known=false;need(!relay.register_owner(owner,handles.data(),handles.size()),"Unknown capability registered resource leases");device.known=true;
    need(relay.register_owner(owner,handles.data(),handles.size()),"Actual owner registration failed");relay.drain();
    for(auto handle:handles)need(device.references(handle)==2,"Resource lease did not retain exactly one reference");
    need(owner->registered(),"Registered owner lacks an explicit lease");
    std::array<unsigned,2> ids{0,1};std::array<PcPreparedRecipeUniform,2> uniforms{};std::array<PcPreparedRecipeBlend,4> blends{};
    for(unsigned n=0;n<2;++n){for(unsigned k=0;k<16;++k)uniforms[n].wvp[k]=float(n*16+k)/16.f;
        uniforms[n].light={float(n)+.25f,.5f,.75f,0};blends[n]={{.75f,.25f,0,0},n*2,n*2+1};}
    const auto make_frame=[&]{PcPreparedRecipeFrame frame;frame.owner=owner;frame.namespace_cookie=owner->namespace_cookie;frame.count=2;
        std::copy(ids.begin(),ids.end(),frame.ids.begin());std::copy(uniforms.begin(),uniforms.end(),frame.uniforms.begin());frame.blends=blends;return frame;};
    const auto view=[&]{return PcPreparedRecipeFrameView{ids.data(),uniforms.data(),blends.data(),2};};
    Device initial;static_cast<PcD3D9StateDevice&>(initial)=static_cast<const PcD3D9StateDevice&>(relay);
    const auto reset=[&]{relay.drain();static_cast<PcD3D9StateDevice&>(relay)=initial;static_cast<PcD3D9StateDevice&>(device)=initial;
        device.draws.clear();device.attempts=0;device.fail_at=0;device.fail_unknown=false;};
    auto queue=[&]{PcPreparedRecipeToken token;need(relay.reserve_prepared(owner,2,token),"Prepared slot not reserved");
        need(relay.commit_prepared(token,view()),"Complete prepared view refused");return token;};
    // Fill every producer reservation without publishing a draw. A cancelled
    // or completed hole must be reused even after the producer cursor wraps.
    {
        std::array<PcPreparedRecipeToken,PcPreparedRecipePool::Slots> held{};
        for(auto& token:held)need(relay.reserve_prepared(owner,2,token),"Bounded pool reservation missing");
        PcPreparedRecipeToken extra;
        need(!relay.reserve_prepared(owner,2,extra),"Full reserved pool accepted another slot");
        const auto old=held[PcPreparedRecipePool::Slots/2];relay.cancel_prepared(old);
        need(relay.reserve_prepared(owner,2,extra)&&extra.slot==old.slot&&extra.generation!=old.generation,
            "Cancelled hole was not reused with a fresh generation after wrap");
        need(!relay.commit_prepared(old,view()),"Stale cancelled generation was accepted");
        need(relay.commit_prepared(extra,view()),"Stale cancellation damaged the current reservation");relay.drain();
        const auto completed=extra;
        need(relay.reserve_prepared(owner,2,extra)&&extra.slot==completed.slot&&extra.generation!=completed.generation,
            "Completed hole was not reused with a fresh generation");
        need(!relay.commit_prepared(completed,view()),"Stale completed generation was accepted");
        relay.cancel_prepared(extra);for(auto token:held)relay.cancel_prepared(token);
        reset();
    }
    for(bool compact:{false,true})for(bool fast:{false,true})for(unsigned ui_flags=0;ui_flags<4;++ui_flags)for(bool soft_on:{false,true}){
        outrun::render::g_relay_compact_packets=compact;outrun::render::g_relay_context_fast=fast;
        outrun::render::g_relay_defer_constants=true;outrun::render::g_relay_coalesce_states=true;
        reset();const float pending_vs[4]{.1f,.2f,.3f,.4f},pending_ps[4]{.2f,.4f,.6f,.8f};
        const auto setup=[&]{relay.set_vertex_shader_constant_f(12,pending_vs,1);relay.set_pixel_shader_constant_f(6,pending_ps,1);};
        {const outrun::enhancements::UiLayerFlushScope ui((ui_flags&1u)!=0,(ui_flags&2u)!=0);const SoftParticleScope soft(soft_on);setup();
            pc_replay_prepared_recipe(relay,make_frame(),[](std::exception_ptr error){std::rethrow_exception(error);});}
        relay.drain();const auto expected=device.draws;need(expected.size()==4,"Ordinary baseline did not emit four DIPs");
        for(const auto& draw:expected)need(!draw.temporal,"Ordinary zero identity inherited stale worker temporal context");
        reset();{const outrun::enhancements::UiLayerFlushScope ui((ui_flags&1u)!=0,(ui_flags&2u)!=0);const SoftParticleScope soft(soft_on);setup();queue();}
        relay.drain();equal(expected,device.draws);
        need(!std::memcmp(device.vs_constants[12].data(),pending_vs,16)&&!std::memcmp(device.ps_constants[6].data(),pending_ps,16),"Pending uniforms lost across reservation");
    }
    outrun::render::g_relay_compact_packets=false;outrun::render::g_relay_context_fast=false;
    outrun::render::g_relay_defer_constants=false;outrun::render::g_relay_coalesce_states=false;
    reset();PcPreparedRecipeToken stale=queue();relay.drain();const auto completed=device.draws.size();
    need(!relay.commit_prepared(stale,view()),"Completed token was reused");relay.drain();need(device.draws.size()==completed,"Stale commit emitted draws");
    PcPreparedRecipeToken malformed;need(relay.reserve_prepared(owner,2,malformed),"Negative view slot missing");ids[0]=512;
    need(!relay.commit_prepared(malformed,view()),"Out-of-range ID accepted");ids[0]=0;
    need(relay.reserve_prepared(owner,2,malformed),"Cancelled malformed slot remained occupied");
    const auto mask=gameplay_diag::applied.load();gameplay_diag::applied=std::uint64_t(1)<<unsigned(gameplay_diag::Feature::GpuDraws);
    need(!relay.commit_prepared(malformed,view()),"Direct transport bypassed draw isolation");gameplay_diag::applied=mask;
    for(bool unknown:{false,true}){
        std::string ordinary;
        for(bool prepared:{false,true}){
            reset();device.fail_at=2;device.fail_unknown=unknown;
            if(prepared)queue();else pc_replay_prepared_recipe(relay,make_frame(),[](std::exception_ptr error){std::rethrow_exception(error);});
            std::string failure;try{relay.drain();}catch(const std::runtime_error& message){failure=message.what();}
            need(!failure.empty()&&device.attempts==4&&device.draws.size()==3,"DIP failure dropped the ordered suffix");
            if(prepared)need(failure==ordinary,"Prepared DIP changed the ordinary drain failure");else ordinary=failure;
        }
    }
    device.fail_at=0;bool suffix=false;relay.enqueue([&]{suffix=true;});relay.drain();need(suffix,"Worker failed to continue after recipe error");
    reset();pc_replay_prepared_recipe(relay,make_frame(),[](std::exception_ptr error){std::rethrow_exception(error);});relay.drain();const auto expected=device.draws;
    reset();{Gate gate;relay.enqueue([&]{gate.wait();});gate.started();
        for(unsigned n=0;n<PcPreparedRecipePool::Slots;++n)queue();
        PcPreparedRecipeToken full;need(!relay.reserve_prepared(owner,2,full),"Blocked full pool accepted another frame");
        ids.fill(511);for(auto& u:uniforms)u.wvp.fill(999.f);for(auto& b:blends)b.first=b.second=99;
        gate.release();relay.drain();}
    need(device.draws.size()==PcPreparedRecipePool::Slots*expected.size(),"Owned frames were lost after producer poison");
    for(unsigned n=0;n<PcPreparedRecipePool::Slots;++n)for(unsigned k=0;k<expected.size();++k)need(same(expected[k],device.draws[n*expected.size()+k]),"Borrowed frame data escaped synchronous ownership copy");
    const auto reference_counts=[&]{std::vector<unsigned> values;for(auto handle:handles)values.push_back(device.references(handle));return values;};
    const auto released_once=[&](const std::vector<unsigned>& previous,const char* message){
        for(std::size_t i=0;i<handles.size();++i)need(previous[i]>0&&device.references(handles[i])==previous[i]-1,message);};
    const auto before_retire=reference_counts();
    retained=owner;const auto cookie=relay.prepared_recipe_support().namespace_cookie;relay.retire_prepared_owners();
    need(!owner->registered()&&relay.prepared_recipe_support().namespace_cookie!=cookie,"Retirement failed to invalidate cached owners");
    released_once(before_retire,"Two-drain retirement must release exactly one lease reference and preserve ordinary binding references");
    PcPreparedRecipeToken retired;need(!relay.reserve_prepared(owner,2,retired),"Retired owner survived namespace invalidation");
    need(relay.register_owner(owner,handles.data(),handles.size()),"Owner could not be registered in fresh namespace");relay.drain();
    const auto before_adoption=reference_counts();
    {Device donor_device;D3D9Relay donor(donor_device);const auto cookie=relay.prepared_recipe_support().namespace_cookie;
        relay.adopt_state(donor);need(!owner->registered()&&cookie!=relay.prepared_recipe_support().namespace_cookie,"Adoption preserved an active old lease or namespace");}
    released_once(before_adoption,"Adoption must release exactly one old lease reference and preserve ordinary binding references");
    need(relay.register_owner(owner,handles.data(),handles.size()),"Post-adoption owner registration failed");relay.drain();
    const auto before_replacement=reference_counts();
    {const auto cookie=relay.prepared_recipe_support().namespace_cookie;relay.set_device(replacement);
        need(!owner->registered()&&cookie!=relay.prepared_recipe_support().namespace_cookie,"Backend replacement retained the old lease or namespace");}
    released_once(before_replacement,"Backend replacement must release exactly one old lease reference through the original device");
    for(auto handle:handles)device.release(handle);
    }
    const auto releases=device.releases,replacement_releases=replacement.releases;retained.reset();
    need(device.releases==releases&&replacement.releases==replacement_releases,"Cached metadata destructor followed a destroyed transport");
    need(allocation_proof::rejected==2,"Unexpected allocation was rejected outside the explicit controls");
    gameplay_diag::mode=diagnostics_mode;
    std::printf("Common prepared transport PASS %u checks; actual owner, original setters, pending uniforms, contexts, pool refusal/ownership, DIP suffix and explicit retirement\n",checks);return 0;
}catch(const std::exception& error){std::fprintf(stderr,"Check %u failed: %s\n",checks,error.what());return 1;}}
