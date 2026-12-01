#include "platform/race_particles_draw.cpp"
#include "platform/pc_d3d9_state.hpp"
#include "platform/render_worker_device.hpp"
#include <condition_variable>
#include <mutex>
#include <thread>
using namespace outrun::platform;
namespace {
unsigned checks{};
void require(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
using Snapshot=std::array<unsigned,27>;
struct Device:PcD3D9StateDevice {
    unsigned main_reads{};std::array<int,32> refs{};std::vector<Snapshot> observations;
    void snap(unsigned event,const unsigned* vertices=nullptr){
        Snapshot s{};for(unsigned k=0;k<19;++k)s[k]=render[ParticleSavedStates41b5c0[k][0]];
        for(unsigned k=0;k<4;++k)s[19+k]=textures[k];s[23]=event;
        if(vertices)for(unsigned k=0;k<3;++k)s[24+k]=vertices[k];observations.push_back(s);
    }
    unsigned get_render_state(unsigned s)override{if(render_worker_running()&&!render_worker_thread())++main_reads;return PcD3D9StateDevice::get_render_state(s);}
    unsigned get_texture(unsigned s)override{if(render_worker_running()&&!render_worker_thread())++main_reads;return PcD3D9StateDevice::get_texture(s);}
    void add_ref(unsigned t)override{++refs.at(t);}
    void release(unsigned t)override{--refs.at(t);}
    void draw_primitive_up(unsigned,unsigned,const void* p,unsigned)override{snap(1,static_cast<const unsigned*>(p));}
    unsigned create_vertex_buffer(unsigned,unsigned,unsigned,unsigned)override{return 0;}
    unsigned create_index_buffer(unsigned,unsigned,unsigned,unsigned)override{return 0;}
    std::uint8_t* lock(unsigned,unsigned,unsigned,unsigned)override{return nullptr;}
    void unlock(unsigned)override{}
    unsigned create_vertex_declaration(const PcVertexElement*)override{return 0;}
    unsigned create_vertex_shader(const unsigned*)override{return 0;}
    unsigned create_texture_from_file(const PcTextureFileRequest&)override{return 0;}
    unsigned draw_indexed_primitive(unsigned,int,unsigned,unsigned,unsigned,unsigned)override{return 0;}
    unsigned create_pixel_shader(const unsigned*)override{return 0;}
    unsigned get_declaration(unsigned,PcVertexElement*)override{return 0;}
};
struct Adapter:PcParticleDevice {
    PcD3D9Device& d;explicit Adapter(PcD3D9Device& x):d(x){}
    unsigned get_render_state(unsigned s)override{return d.get_render_state(s);}
    void set_render_state(unsigned s,unsigned v)override{d.set_render_state(s,v);}
    unsigned get_texture(unsigned s)override{return d.get_texture(s);}
    void set_texture(unsigned s,unsigned t)override{d.set_texture(s,t);}
    unsigned get_texture_stage_state(unsigned s,unsigned t)override{return d.get_texture_stage_state(s,t);}
    void set_texture_stage_state(unsigned s,unsigned t,unsigned v)override{d.set_texture_stage_state(s,t,v);}
    unsigned get_sampler_state(unsigned s,unsigned t)override{return d.get_sampler_state(s,t);}
    void set_sampler_state(unsigned s,unsigned t,unsigned v)override{d.set_sampler_state(s,t,v);}
    void set_transform(unsigned s,const float* m)override{d.set_transform(s,m);}
    void draw_primitive_up(unsigned t,unsigned n,const std::uint8_t* p,unsigned s)override{d.draw_primitive_up(t,n,p,s);}
    void set_fvf(unsigned v)override{d.set_fvf(v);}
    void set_vertex_shader(unsigned v)override{d.set_vertex_shader(v);}
    void set_pixel_shader(unsigned v)override{d.set_pixel_shader(v);}
    void release(unsigned v)override{d.release(v);}
};
struct Gate {
    std::mutex mutex;std::condition_variable cv;bool entered{},open{},timed_out{};
    void block(){std::unique_lock<std::mutex> lock(mutex);entered=true;cv.notify_all();if(!cv.wait_for(lock,std::chrono::seconds(2),[&]{return open;}))timed_out=true;}
    void wait(){std::unique_lock<std::mutex> lock(mutex);cv.wait(lock,[&]{return entered;});}
    bool release(){std::lock_guard<std::mutex> lock(mutex);open=true;cv.notify_all();return !timed_out;}
    ~Gate(){release();render_worker_fence();}
};
std::vector<Snapshot> run(bool async){
    Device d;for(unsigned k=0;k<19;++k)d.set_render_state(ParticleSavedStates41b5c0[k][0],7*k);
    d.set_texture(0,11);d.set_texture(1,0);d.set_texture(2,13);d.set_texture(3,11);
    RenderWorkerDevice ordered(d);
    PcRaceMemory memory;std::vector<std::uint8_t> scratch(PcParticleState::BssEnd-PcParticleState::BssBase);
    memory.map(PcParticleState::BssBase,scratch.data(),scratch.size());
    std::array<std::uint8_t,128> arena{};outrun::driving::PcMatrixStack matrices{outrun::driving::Bytes(arena.data(),arena.size()),0,0,2};
    PcRaceContext context{memory,matrices,[&](const PcRaceCall& call){require(call.pc==PcParticleRenderGlobal,"unexpected production restore callback");
        const auto address=call.args[0];render_worker_submit([&d,address]{d.snap(address);});return 0u;},nullptr};
    unsigned random=123;
    Gate gate;if(async){render_worker_start();render_worker_submit([&]{gate.block();});gate.wait();}
    // These writes precede capture but have not executed on the queued path.
    // A producer-side shadow snapshot would save the wrong incoming values.
    ordered.set_render_state(22,456);ordered.set_texture(2,23);
    {
        Adapter adapter(ordered);PcParticleContext pc{context,random,&adapter,&ordered};particles_detail::P p(pc);D draw(p,adapter);
        // With the worker off this RAII binding deliberately falls back to the
        // production PC save/restore, giving an independent device-state trace.
        VitaParticleScope scope(adapter,ordered);
        for(unsigned pass=0;pass<2;++pass){
            save_41b5c0(draw);
            for(unsigned k=0;k<19;++k)draw.rs(ParticleSavedStates41b5c0[k][0],100+pass*30+k);
            adapter.set_texture(0,17);adapter.set_texture(1,19);
            unsigned vertices[]{pass+1,pass+2,pass+3};ordered.draw_primitive_up(4,1,vertices,4);
            std::fill(std::begin(vertices),std::end(vertices),0xdeadbeefu);
            restore_41b7a0(draw);
        }
    } // all producer scope objects die before the blocked worker is released
    bool no_drain=gate.release();render_worker_fence();if(async)render_worker_stop();
    require(no_drain,"particle save/restore drained older worker commands");
    require(d.main_reads==0,"particle producer read device state");
    for(int refs:d.refs)require(refs==0,"particle saved texture reference leaked");
    for(unsigned k=0;k<19;++k)require(d.render[ParticleSavedStates41b5c0[k][0]]==(k==0?456:7*k),"saved state leaked across passes");
    require(d.textures[0]==11&&d.textures[1]==0&&d.textures[2]==23&&d.textures[3]==11,"saved texture restore differs");
    return d.observations;
}
}
int main(){try{
    auto reference=run(false);auto queued=run(true);
    require(reference==queued,"production particle device/callback/vertex trace differs");
    require(reference.size()==6,"missing two-pass draws or restore callbacks");
    // A producer exception after save must still release retained textures and
    // restore the snapshot, even after the RAII binding has been destroyed.
    Device d;RenderWorkerDevice ordered(d);Adapter adapter(ordered);d.set_texture(0,11);d.set_render_state(22,7);
    render_worker_start();Gate gate;render_worker_submit([&]{gate.block();});gate.wait();
    try{VitaParticleScope scope(adapter,ordered);require(VitaParticleScope::save(adapter),"queued capture not accepted");ordered.set_render_state(22,99);throw std::runtime_error("geometry failure");}catch(const std::runtime_error& e){require(std::string(e.what())=="geometry failure","unexpected producer failure");}
    require(gate.release(),"exception cleanup drained worker");render_worker_fence();render_worker_stop();
    require(d.render[22]==7&&d.refs[11]==0,"exception cleanup lost state or texture reference");
    std::printf("PASS %u production particle checks: synchronous/queued traces, both passes, zero producer reads/drains, UP copies, retained textures and exception cleanup\n",checks);return 0;
}catch(const std::exception& e){render_worker_stop();std::fprintf(stderr,"FAIL %s\n",e.what());return 1;}}
