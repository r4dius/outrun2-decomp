#include "platform/render_worker.hpp"
// This standalone worker contract has no GUI/runtime library dependency.
#undef OR2_ENHANCEMENTS
#define OR2_ENHANCEMENTS 0
#include "platform/render_worker_device.hpp"
#include "platform/pc_d3d9_state.hpp"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <stdexcept>

namespace {
std::atomic<unsigned> allocations{0};
struct AlphaProbe:outrun::platform::PcD3D9StateDevice {
    unsigned calls{};std::uint32_t requested{};outrun::platform::DiagnosticTextureAlpha alpha{};
    outrun::platform::DiagnosticTextureAlpha diagnostic_texture_alpha(std::uint32_t handle)override{
        ++calls;requested=handle;return alpha;
    }
    std::uint32_t create_vertex_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{return 0;}
    std::uint32_t create_index_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{return 0;}
    std::uint8_t* lock(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{return nullptr;}
    void unlock(std::uint32_t)override{}
    std::uint32_t create_vertex_declaration(const outrun::platform::PcVertexElement*)override{return 0;}
    std::uint32_t create_vertex_shader(const std::uint32_t*)override{return 0;}
    std::uint32_t create_pixel_shader(const std::uint32_t*)override{return 0;}
    std::uint32_t create_texture_from_file(const outrun::platform::PcTextureFileRequest&)override{return 0;}
    void release(std::uint32_t)override{}
    std::uint32_t get_declaration(std::uint32_t,outrun::platform::PcVertexElement*)override{return 0;}
    std::uint32_t draw_indexed_primitive(std::uint32_t,std::int32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{return 0;}
};
}
void* operator new(std::size_t size){
    allocations.fetch_add(1,std::memory_order_relaxed);
    if(auto* p=std::malloc(size?size:1))return p;
    throw std::bad_alloc();
}
void* operator new[](std::size_t size){return ::operator new(size);}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete[](void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}
void operator delete[](void* p,std::size_t)noexcept{std::free(p);}

int main(){
    using namespace outrun::platform;
    static_assert(!RenderWorkerAvailable);
    // A stale runtime request or nonempty counters must not enable a queue in
    // a build that excludes the traversal worker. Backend relay is independent.
    render_worker_request().on=true;g_render_worker_running=true;
    render_worker_detail::head=17;render_worker_detail::tail=0;
    AlphaProbe device;RenderWorkerDevice wrapped(device);const std::uint32_t physical=0x80001234u;
    auto& evidence=device.alpha;evidence.known=true;evidence.handle=physical;evidence.minimum_alpha=255;evidence.width=123;evidence.height=45;
    evidence.levels=6;evidence.faces=1;evidence.format=0x35545844u;evidence.payload_crc32=0xa5c381f0u;
    evidence.content_revision=0xfedcba98u;evidence.payload_bytes=0x1234567887654321ull;
    const unsigned before=allocations.load();
    if(render_worker_running()||render_worker_active()||render_worker_pending())return 1;
    render_worker_fence();render_worker_fence_slow();
    unsigned calls=0;render_worker_submit([&]{++calls;});
    std::uint32_t waits=9,commands=9;double ms=9;
    render_worker_take_stats(waits,ms,commands);
    render_worker_capture_sites(true);render_worker_report_sites(nullptr);render_worker_stop();
    if(calls!=1||waits||commands||ms||allocations.load()!=before)return 2;
    pc_texture_redirect_set(physical,0x80005678u);const unsigned alpha_before=allocations.load();
    const auto alpha=wrapped.diagnostic_texture_alpha(physical);
    if(!alpha.known||alpha.handle!=physical||alpha.minimum_alpha!=255||alpha.width!=123||alpha.height!=45||alpha.levels!=6||alpha.faces!=1||
       alpha.format!=0x35545844u||alpha.payload_crc32!=0xa5c381f0u||alpha.content_revision!=0xfedcba98u||alpha.payload_bytes!=0x1234567887654321ull||
       device.calls!=1||device.requested!=physical||allocations.load()!=alpha_before)return 4;
    pc_texture_redirect_set(physical,0);
    bool rejected=false,spawned=false;
    static bool* spawn_flag=nullptr;spawn_flag=&spawned;
    try{render_worker_start([](void (*)(void*),void*){*spawn_flag=true;});}
    catch(const std::logic_error&){rejected=true;}
    if(!rejected||spawned)return 3;
    std::puts("Disabled traversal: synchronous execution, no waits/queue allocation, physical alpha POD forwarded, startup rejected");
}
