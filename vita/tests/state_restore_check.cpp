// Real glare state-save/restore helpers, rather than a duplicate implementation.
#include "platform/pc_glare.cpp"
#include "platform/pc_d3d9_state.hpp"
#include "platform/render_worker_device.hpp"
#include <condition_variable>
#include <mutex>
#include <thread>
using namespace outrun::platform;
namespace {
unsigned checks{};
void require(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
struct Device:PcD3D9StateDevice {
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
    exe_image_install(std::vector<std::uint8_t>(ExeImageSize));
    Device d;RenderWorkerDevice queued(d);PcRenderGlobals g;PcFlushContext c{queued,g};
    d.set_render_state(0x1b,7);d.set_texture_stage_state(0,1,9);d.set_sampler_state(0,1,11);
    rs_save(c,0x1b,1);tss_save_4068d0(c,0,1,4);ss_save_406930(c,0,1,3);
    require(d.reads==3,"save no longer reads actual incoming states");
    require(g.w(Shadow+0x1b*4)==7,"render save lost incoming state");
    require(g.w(Shadow+0x348+4)==9,"stage save lost incoming state");
    require(g.w(Shadow+0x558+4)==11,"sampler save lost incoming state");
    render_worker_start();
    std::mutex mutex;std::condition_variable cv;bool entered=false,release=false,timed_out=false;
    render_worker_submit([&]{std::unique_lock<std::mutex> lock(mutex);entered=true;cv.notify_all();
        if(!cv.wait_for(lock,std::chrono::seconds(2),[&]{return release;}))timed_out=true;});
    {std::unique_lock<std::mutex> lock(mutex);cv.wait(lock,[&]{return entered;});}
    queued.set_render_state(0x1b,101);queued.set_texture_stage_state(0,1,102);queued.set_sampler_state(0,1,103);
    // Unlike the pure setters, these helpers read shared globals. That required
    // fence is retained; release older work from another thread while restoring.
    std::thread unblock([&]{std::this_thread::sleep_for(std::chrono::milliseconds(20));
        std::lock_guard<std::mutex> lock(mutex);release=true;cv.notify_all();});
    rs_restore_406870(c,0x1b);tss_restore_406990(c,0,1);ss_restore_406a00(c,0,1);
    unblock.join();
    render_worker_fence();render_worker_stop();
    require(!timed_out,"restore deadlocked pending work");
    require(d.reads==3,"restore issued unnecessary device reads");
    require(d.get_render_state(0x1b)==7,"render restore reordered before older state");
    require(d.get_texture_stage_state(0,1)==9,"stage restore reordered before older state");
    require(d.get_sampler_state(0,1)==11,"sampler restore reordered before older state");
    require(g.byte(Shadow+0x638+0x1b)==0,"render dirty flag not cleared");
    require(g.byte(Shadow+0x70a+1)==0,"stage dirty flag not cleared");
    require(g.byte(Shadow+0x78eu+1)==0,"sampler dirty flag not cleared");
    std::printf("PASS %u production glare checks: saved values, FIFO restore, no redundant device getter, shared-global fences retained\n",checks);return 0;
}catch(const std::exception& e){render_worker_stop();std::fprintf(stderr,"FAIL %s\n",e.what());return 1;}}
