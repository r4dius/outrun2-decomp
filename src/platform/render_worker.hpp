#pragma once
// Port: the PC renderer's work on another core (the render worker; first on the PS Vita,
// work/perf/vita-render-worker-plan.md; the Switch on core 2).
// Renderer commands run on the worker thread in submission order; the main thread waits for it
// (fence) before it reads or writes renderer state itself: the render globals (PcRenderGlobals
// accessors), the device, the loaded banks. Off: submit() runs the command at once and fence()
// does nothing, so the game behaves exactly as without the worker.
//
// The queue is a single-producer (main thread) single-consumer (worker) ring of fixed slots: a
// command is constructed in place (no allocation up to SlotBytes of captures), published with one
// atomic store, and the worker is only woken when it sleeps (it spins briefly first).
#include <array>
#if defined(_MSC_VER)
#include <intrin.h>
#endif
#include <cstdio>
#include <atomic>
#include <cstdint>
#include <new>
#include <type_traits>
#include <utility>
#include "render/typed_policy.hpp"

namespace outrun::platform {
#if defined(OR2_RENDER_WORKER_DISABLED) && OR2_RENDER_WORKER_DISABLED
inline constexpr bool RenderWorkerAvailable=false;
#else
// Native scene ownership stays on the game thread. The backend relay can still submit on its own thread.
inline constexpr bool RenderWorkerAvailable=!render::typed::native_renderer_required;
#endif
// Asked by the port before the PC scene is attached (game_host.cpp attach_pc_scene): the scene
// device is then wrapped (render_worker_device.hpp) and the worker started with `spawn`.
struct RenderWorkerRequest { bool on=false; void (*spawn)(void (*entry)(void*),void* arg)=nullptr; };
RenderWorkerRequest& render_worker_request();
// Starts the worker thread; `spawn` creates it with the port's thread API (null: std::thread).
void render_worker_start(void (*spawn)(void (*entry)(void*),void* arg)=nullptr);
void render_worker_stop();   // waits for the queued commands first
bool render_worker_active();
extern std::atomic<bool> g_render_worker_running;   // the worker thread runs (render_worker_start)
inline bool render_worker_running(){
    if constexpr(!RenderWorkerAvailable)return false;
    return g_render_worker_running.load(std::memory_order_relaxed);
}
// The calling thread is the worker. On the Switch the thread's TLS pointer (TPIDRRO_EL0, one
// register read) is compared with the worker's: a thread_local there is a call per access, and
// the render globals are read ~50 000 times a frame.
#if defined(__SWITCH__)&&!defined(OUTRUN_SWITCH_STUB)
extern void* g_render_worker_tls;
inline bool render_worker_thread(){void* t;__asm__("mrs %0, tpidrro_el0":"=r"(t));return g_render_worker_tls&&t==g_render_worker_tls;}
#else
// Out of line: an inline read of an extern thread_local makes every caller reference its TLS init
// function (_ZTH...), which the PS5 native title's SDK stubs do not export (link error).
bool render_worker_thread();   // true on the worker
#endif

namespace render_worker_detail {
constexpr std::size_t SlotBytes=112;
struct Slot { alignas(16) unsigned char buffer[SlotBytes]; void (*run)(void*); void (*destroy)(void*); };
extern std::atomic<std::uint32_t> head,tail;        // published / consumed commands (wrap freely)
Slot& acquire();                                    // the next free slot (waits while the ring is full)
void publish();                                     // head + 1, wakes the worker when it sleeps
}
// Waits until every submitted command has run (no-op when off or on the worker thread); rethrows
// the first exception a command threw.
void render_worker_fence_slow();
inline bool render_worker_pending(){
    if constexpr(!RenderWorkerAvailable)return false;
    using namespace render_worker_detail;
    return head.load(std::memory_order_relaxed)!=tail.load(std::memory_order_acquire);
}
// The queue test first: with the worker idle the main thread reads no thread identity.
inline void render_worker_fence(){if(render_worker_pending()&&!render_worker_thread())render_worker_fence_slow();}
// Diagnostics (OR2_RENDER_WORKER_SITES): a wait inside a device getter is attributed to the
// getter's caller (`site`, its return address) instead of the getter. Main thread only.
extern const void* g_render_worker_fence_site;
inline void render_worker_fence_from(const void* site){
    if(render_worker_pending()&&!render_worker_thread()){g_render_worker_fence_site=site;render_worker_fence_slow();g_render_worker_fence_site=nullptr;}
}
#if defined(_MSC_VER)
#define OR2_RENDER_WORKER_CALLER() _ReturnAddress()
#else
#define OR2_RENDER_WORKER_CALLER() __builtin_return_address(0)
#endif
// A command for the worker (run at once when the worker is off or on the worker itself).
template<class F> void render_worker_submit(F&& f){
    using T=std::decay_t<F>;
    if(!render_worker_running()||render_worker_thread()){f();return;}
    using namespace render_worker_detail;
    if constexpr(sizeof(T)<=SlotBytes&&alignof(T)<=16){
        Slot& s=acquire();
        new(s.buffer) T(std::forward<F>(f));
        s.run=[](void* p){(*static_cast<T*>(p))();};
        s.destroy=[](void* p){static_cast<T*>(p)->~T();};
        publish();
    }else{
        T* boxed=new T(std::forward<F>(f));
        render_worker_submit([boxed]{struct D{T* p;~D(){delete p;}} d{boxed};(*boxed)();});
    }
}
// Main-thread mirror of the renderer matrix slots 95D860..95DA9F (9 x 64 bytes) while the worker runs:
// 410F90 commands and main-thread put_matrix write it when they are issued, so a main-thread reader
// (41BD10's copy for the particles and the traffic ticks) needs no fence. Slots the flush itself
// writes (the world matrices) keep the value a 410F90 or put_matrix gave last.
// inverse_view: 95DBA0 as 410FF0 leaves it after the issued slot-0 commands (render_inverse_view_95dba0).
struct RenderWorkerViewMirror { std::array<std::uint32_t,0x90> words{}; bool valid=false;
    std::array<std::uint32_t,16> inverse_view{}; bool inverse_valid=false; };
RenderWorkerViewMirror& render_worker_view_mirror();
// Diagnostics: fences that had to wait, the time spent waiting (ms) and the commands run, reset by the call.
void render_worker_capture_sites(bool enabled);
void render_worker_report_sites(std::FILE* file);
void render_worker_take_stats(std::uint32_t& waits,double& wait_ms,std::uint32_t& commands);
}
