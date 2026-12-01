#pragma once
// The native renderer's backend thread (core 1, the D3D9 relay thread's place): SwitchTypedFrame passes posted by
// the producers (SwitchTypedFrame::Hooks::post) and the frame tail (scene finish, submit, present) run here in
// submission order, while the game thread goes on with the next frame. Without it every pass is recorded on the
// game thread (render_worker_submit runs inline in the native profile).
//
// One producer (the game thread), one consumer: a ring of fixed slots; a command that does not fit a slot is boxed.
// drain() waits until every posted command ran (and rethrows nothing: a failed command sets failed()).
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <new>
#include <string>
#include <type_traits>
#include <utility>
#if defined(__SWITCH__)
#include <switch.h>
#endif

namespace outrun::switch_runtime {

class SwitchNativeBackendThread {
public:
    static constexpr std::size_t Slots=4096,SlotBytes=48;
    bool start(std::string& error);
    void stop();                                   // drains first
    bool running()const{return started_;}
    bool on_thread()const;                         // the caller is the backend thread
    void drain();
    bool failed()const{return failed_.load(std::memory_order_acquire);}
    const std::string& failure()const{return failure_;}
    template<class F> void post(F&& f){
        using T=std::decay_t<F>;
        if(!started_||on_thread()){f();return;}
        if constexpr(sizeof(T)<=SlotBytes&&alignof(T)<=16){
            Slot& s=acquire();
            new(s.buffer) T(std::forward<F>(f));
            s.run=[](void* p){(*static_cast<T*>(p))();};
            s.destroy=[](void* p){static_cast<T*>(p)->~T();};
            publish();
        }else{
            T* boxed=new T(std::forward<F>(f));
            post([boxed]{struct D{T* p;~D(){delete p;}} d{boxed};(*boxed)();});
        }
    }
    // Producer-side counters (drain waits: spun only / slept), consumer commands; reset by take_stats.
    struct Stats { std::uint64_t commands{},waits{},sleeps{},wakeups{};double wait_ms{},sleep_ms{}; };
    Stats take_stats(){Stats s=stats_;s.commands=commands_.exchange(0,std::memory_order_relaxed);stats_={};return s;}
    // CPU time (system ticks) the backend thread has run, sampled after each batch; the calling thread's own.
    std::uint64_t thread_ticks()const{return ticks_.load(std::memory_order_relaxed);}
    static std::uint64_t current_thread_ticks();
    ~SwitchNativeBackendThread(){stop();}
private:
    struct Slot { alignas(16) unsigned char buffer[SlotBytes]; void (*run)(void*){};void (*destroy)(void*){}; };
    Slot& acquire();
    void publish();
    static void entry(void* self);
    void loop();
    Slot ring_[Slots];
    std::atomic<std::uint64_t> head_{0},tail_{0};
    std::atomic<bool> quit_{false},draining_{false},failed_{false};
    std::atomic<std::uint64_t> commands_{0},ticks_{0};
    std::string failure_;
    bool started_{};
    Stats stats_{};
#if defined(__SWITCH__)
    Thread thread_{};Mutex mutex_{};CondVar drained_{};
    std::atomic<void*> tls_{nullptr};   // the backend thread's TPIDRRO_EL0, published by the thread itself
#endif
};

}
