// Exercise the production private flush state transitions, including a reflection
// inside pass 0 followed by ordinary opaque and alpha materials.
#include "platform/pc_render_flush.cpp"
#include "platform/pc_d3d9_state.hpp"
#include "system/exe_image.hpp"
#include "platform/render_worker_device.hpp"
#include <condition_variable>
#include <mutex>
#include <thread>
#include <cstdio>
using namespace outrun;
using namespace outrun::platform;
namespace {
unsigned checks{};
void require(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
struct Device final:PcD3D9StateDevice {
    unsigned reads{};
    unsigned get_render_state(unsigned s)override{++reads;return PcD3D9StateDevice::get_render_state(s);}
    unsigned get_texture_stage_state(unsigned s,unsigned t)override{++reads;return PcD3D9StateDevice::get_texture_stage_state(s,t);}
    unsigned get_sampler_state(unsigned s,unsigned t)override{++reads;return PcD3D9StateDevice::get_sampler_state(s,t);}
    unsigned create_vertex_buffer(unsigned,unsigned,unsigned,unsigned)override{return 0;}
    unsigned create_index_buffer(unsigned,unsigned,unsigned,unsigned)override{return 0;}
    std::uint8_t* lock(unsigned,unsigned,unsigned,unsigned)override{return nullptr;}
    void unlock(unsigned)override{}
    unsigned create_vertex_declaration(const PcVertexElement*)override{return 0;}
    unsigned create_vertex_shader(const unsigned*)override{return 0;}
    unsigned create_texture_from_file(const PcTextureFileRequest&)override{return 0;}
    void release(unsigned)override{}
    unsigned draw_indexed_primitive(unsigned,int,unsigned,unsigned,unsigned,unsigned)override{return 0;}
    unsigned create_pixel_shader(const unsigned*)override{return 0;}
    unsigned get_declaration(unsigned,PcVertexElement*)override{return 0;}
};
}
int main(){try{
    using namespace d3d9;
    std::vector<std::uint8_t> image(ExeImageSize);
    for(unsigned i=0;i<11;++i){const unsigned value=i+1;std::memcpy(image.data()+0x61e784-ExeImageBase+i*4,&value,4);}
    exe_image_install(std::move(image));
    Device d;PcRenderGlobals g;PcFlushContext c{d,g};Flush f(c);PcPmtResources bank;pmt_records::PmtMaterial mat{};
    g.pass(0).enabled=1;g.pass(0).alpha_blend=0;g.pass(1).enabled=1;g.pass(1).alpha_blend=1;
    require(f.pass_404600(0),"opaque pass disabled");
    require(d.get_render_state(RS_ALPHABLENDENABLE)==0,"opaque pass not opaque");
    f.actor_blend(0x80001400);f.material_states_408f90(0xffffffff,0x80001400,bank,&mat,0);
    require(d.get_render_state(RS_ALPHABLENDENABLE)==1,"PSP reflection overwrites paint in opaque pass");
    require(d.get_render_state(RS_SRCBLEND)==5,"PSP A2 source must be SrcAlpha");
    require(d.get_render_state(RS_DESTBLEND)==2,"PSP A2 fixed white destination must be One");
    f.texture_stage_409430(0xffffffff,0,0x26c08,nullptr);f.stage_alpha_mode4(0);
    require(g.pixel().alpha_mode[0]==4,"reflection does not sample texture alpha");
    f.actor_blend(0x5400);
    require(d.get_render_state(RS_ALPHABLENDENABLE)==0,"reflection leaked blending into next opaque draw");
    require(f.pass_404600(1),"alpha pass disabled");
    f.actor_blend(0x5400);require(d.get_render_state(RS_ALPHABLENDENABLE)==1,"ordinary transparency disabled");
    f.actor_blend(0x80001400);require(d.get_render_state(RS_ALPHABLENDENABLE)==1,"alpha reflection disabled");
    f.pass_404600(0);f.actor_blend(0x5400);require(d.get_render_state(RS_ALPHABLENDENABLE)==0,"alpha state leaked across passes");
    d.set_render_state(RS_ALPHABLENDENABLE,1);Flush inherited_alpha(c);
    require(inherited_alpha.actor_pass_blend==Unknown,"constructor eagerly reads device state");
    inherited_alpha.actor_blend(0x5400);
    require(d.get_render_state(RS_ALPHABLENDENABLE)==1,"cold flush lost inherited alpha state");
    d.set_render_state(RS_ALPHABLENDENABLE,0);Flush inherited_opaque(c);
    inherited_opaque.actor_blend(0x80001400);
    require(d.get_render_state(RS_ALPHABLENDENABLE)==1,"cold reflection did not enable blending");
    inherited_opaque.actor_blend(0x5400);
    require(d.get_render_state(RS_ALPHABLENDENABLE)==0,"cold reflection lost enclosing opaque state");
    // Exercise production helpers behind a stalled real render worker. A state
    // comparison here used to drain older commands before submitting each Set.
    RenderWorkerDevice queued(d);PcFlushContext qc{queued,g};Flush qf(qc);
    render_worker_start();
    std::mutex mutex;std::condition_variable cv;bool entered=false,release=false,timed_out=false;
    render_worker_submit([&]{std::unique_lock<std::mutex> lock(mutex);entered=true;cv.notify_all();
        if(!cv.wait_for(lock,std::chrono::seconds(2),[&]{return release;}))timed_out=true;});
    {std::unique_lock<std::mutex> lock(mutex);cv.wait(lock,[&]{return entered;});}
    const auto reads=d.reads;
    std::vector<std::array<unsigned,3>> observed;
    // A repeated value, explicit zero, and changing states interleaved with
    // consumer snapshots test the same FIFO boundaries as draws.
    for(unsigned i=0;i<64;++i){
        unsigned v=i/2;qf.rs(RS_ALPHABLENDENABLE,v);qf.tss(0,1,v+3);qf.samp(0,1,63-v);
        render_worker_submit([&]{observed.push_back({d.PcD3D9StateDevice::get_render_state(RS_ALPHABLENDENABLE),
            d.PcD3D9StateDevice::get_texture_stage_state(0,1),d.PcD3D9StateDevice::get_sampler_state(0,1)});});
    }
    bool no_drain;
    {std::lock_guard<std::mutex> lock(mutex);no_drain=!timed_out;release=true;cv.notify_all();}
    render_worker_fence();render_worker_stop();
    require(no_drain,"known state setters drained pending render work");
    require(d.reads==reads,"known state setters queried consumer state");
    require(observed.size()==64,"lost queued state/draw boundaries");
    for(unsigned i=0;i<64;++i)require(observed[i]==std::array<unsigned,3>{i/2,i/2+3,63-i/2},"queued state FIFO changed");
    std::printf("PASS %u production material/worker checks: additive reflection, restore, lazy inheritance, zero producer state reads, 64 FIFO snapshots\n",checks);
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
