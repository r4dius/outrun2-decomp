// Include the generated production pass to exercise its private view/stage
// helpers with the real worker, globals and matrix submission implementation.
#include "platform/race_course_passes.cpp"
#include "platform/pc_d3d9_state.hpp"
#include "platform/render_worker_queue.hpp"
#include <condition_variable>
#include <mutex>
#include <thread>

using namespace outrun::platform;
namespace {
unsigned checks{};
void require(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
bool same(const M& a,const M& b){return std::memcmp(a.data(),b.data(),64)==0;}
struct Device final:PcD3D9StateDevice {
    std::uint32_t create_vertex_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{return 0;}
    std::uint32_t create_index_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{return 0;}
    std::uint8_t* lock(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{return nullptr;}
    void unlock(std::uint32_t)override{}
    std::uint32_t create_vertex_declaration(const PcVertexElement*)override{return 0;}
    std::uint32_t create_vertex_shader(const std::uint32_t*)override{return 0;}
    std::uint32_t create_texture_from_file(const PcTextureFileRequest&)override{return 0;}
    void release(std::uint32_t)override{}
    std::uint32_t draw_indexed_primitive(std::uint32_t,std::int32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{return 0;}
    std::uint32_t create_pixel_shader(const std::uint32_t*)override{return 0;}
    std::uint32_t get_declaration(std::uint32_t,PcVertexElement*)override{return 0;}
};
struct Gate {
    std::mutex mutex;std::condition_variable cv;bool entered{},open{},timed_out{};
    ~Gate(){release();try{render_worker_fence();}catch(...){}}
    void block(){std::unique_lock<std::mutex> lock(mutex);entered=true;cv.notify_all();
        if(!cv.wait_for(lock,std::chrono::seconds(2),[&]{return open;}))timed_out=true;}
    void wait(){std::unique_lock<std::mutex> lock(mutex);cv.wait(lock,[&]{return entered;});}
    void release(){std::lock_guard<std::mutex> lock(mutex);open=true;cv.notify_all();}
    bool stalled(){std::lock_guard<std::mutex> lock(mutex);return !timed_out;}
};
}
int main(){try{
    // Shader constants are irrelevant to these state/ordering checks. Install
    // a synthetic image for the real globals constructor and table binders.
    exe_image_install(std::vector<std::uint8_t>(ExeImageSize));
    Device device;PcRenderGlobals globals;PcFlushContext fl{device,globals};
    M original{1,0,0,0,0,1,0,0,0,0,1,0,17,-3,4,1};
    render_set_matrix_410f90(fl,original,0);
    require(same(course_view(fl),original),"worker-off view changed");
    course_shadow_stage(fl,3);
    require(globals.shader().unknown_95aef8[1]==3,"worker-off stage not immediate");
    auto* shader_words=globals.span(0x89ede0u,12);
    shader_words[0]=123;shader_words[2]=456;
    render_worker_shader_reset(globals);
    require(shader_words[0]==0&&shader_words[2]==0,"worker-off shader reset not immediate");
    shader_words[0]=123;shader_words[2]=456;

    render_worker_start();
    require(!render_worker_view_mirror().valid,"mirror not invalidated on start");
    require(same(course_view(fl),original),"cold mirror read differs");
    require(render_worker_view_mirror().valid,"cold mirror not initialized");
    Gate gate;render_worker_submit([&]{gate.block();});gate.wait();
    PcRenderQueue opaque,alpha;PcRenderView render_view;
    std::array<std::uint8_t,128> arena{};
    outrun::driving::PcMatrixStack stack{outrun::driving::Bytes(arena.data(),arena.size()),0,0,2};
    PcRenderContext queue{opaque,alpha,render_view,stack,{},7};
    opaque.matrix_count=1;
    const auto queued_before=render_worker_detail::head.load();
    render_worker_raw_flush(fl,queue);
    render_worker_shader_reset(globals);
    require(gate.stalled(),"robot queue/reset drained pending rendering");
    require(render_worker_detail::head.load()==queued_before+2u,"robot commands not queued");
    require(shader_words[0]==123&&shader_words[2]==456,"shader reset ran ahead of older draws");
    require(opaque.count==0&&opaque.matrix_count==1,"405350 changed the producer queue");
    auto next=original;next[12]=89;next[14]=-80;
    render_set_matrix_410f90(fl,next,0);
    require(same(course_view(fl),next),"view omitted a pending camera command");
    std::uint32_t stage=2;course_shadow_stage(fl,stage);stage=99;
    std::vector<std::uint32_t> observed;
    render_worker_submit([&]{
        observed.push_back(globals.shader().unknown_95aef8[1]);
        require(same(course_view(fl),next),"worker view differs from executed globals");
    });
    course_shadow_stage(fl,3);
    render_worker_submit([&]{observed.push_back(globals.shader().unknown_95aef8[1]);});
    require(gate.stalled(),"course view/stage drained pending renderer commands");
    gate.release();render_worker_fence();
    require(shader_words[0]==0&&shader_words[2]==0,"queued shader reset not replayed");
    require((observed==std::vector<std::uint32_t>{2,3}),"stage values or FIFO order changed");
    require(same(render_state::load(globals.transform().slot[0]),next),"view submission did not reach globals");

    // Reflection/shadow camera switches and restores; verify each submission
    // snapshot, including a negative zero, against the subsequently run worker.
    for(unsigned i=0;i<128;++i){
        auto view=original;view[12]=float(i);view[13]=i&1?-0.f:float(i)*-2;
        render_set_matrix_410f90(fl,view,0);
        require(same(course_view(fl),view),"camera mirror changed bits");
        render_worker_submit([&,view]{
            if(!same(course_view(fl),view))throw std::runtime_error("worker camera ordering changed");
        });
    }
    render_worker_fence();
    auto last=original;last[14]=1234;
    globals.put_matrix(0x95d860u,last);
    require(same(course_view(fl),last),"direct main-thread matrix store absent from mirror");
    render_worker_stop();
    render_worker_start();
    require(!render_worker_view_mirror().valid,"restart retained stale mirror");
    require(same(course_view(fl),last),"restart view not reloaded");
    render_worker_stop();
    std::printf("course worker: %u checks passed; pending camera view, no per-layer drain, FIFO shadow state, worker/off/cold/restart paths\n",checks);
    return 0;
}catch(const std::exception& e){render_worker_stop();std::fprintf(stderr,"course worker FAIL: %s\n",e.what());return 1;}}
