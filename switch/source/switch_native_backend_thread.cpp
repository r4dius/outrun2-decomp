#include "switch_native_backend_thread.hpp"
#if defined(__SWITCH__)
#include <exception>
#include "enhancements/performance_overlay.hpp"

namespace outrun::switch_runtime {
namespace {
void* thread_pointer(){void* t;__asm__("mrs %0, tpidrro_el0":"=r"(t));return t;}
}
bool SwitchNativeBackendThread::start(std::string& error){
    if(started_)return true;
    mutexInit(&mutex_);condvarInit(&drained_);
    // Core 1 (the asset reader's core, idle in a race), as the compatibility route's render thread.
    if(R_FAILED(threadCreate(&thread_,&SwitchNativeBackendThread::entry,this,nullptr,0x40000,0x2b,1))){
        error="cannot create the native backend thread";return false;}
    if(R_FAILED(threadStart(&thread_))){threadClose(&thread_);error="cannot start the native backend thread";return false;}
    started_=true;return true;
}
void SwitchNativeBackendThread::stop(){
    if(!started_)return;
    drain();
    quit_.store(true,std::memory_order_seq_cst);
    threadWaitForExit(&thread_);threadClose(&thread_);
    started_=false;tls_.store(nullptr,std::memory_order_release);
}
bool SwitchNativeBackendThread::on_thread()const{const void* t=tls_.load(std::memory_order_acquire);return t&&thread_pointer()==t;}
std::uint64_t SwitchNativeBackendThread::current_thread_ticks(){
    u64 ticks=0;   // [13.0.0+]; 0 when the kernel refuses
    if(R_FAILED(svcGetInfo(&ticks,InfoType_ThreadTickCount,CUR_THREAD_HANDLE,~0ull)))ticks=0;
    return ticks;
}
SwitchNativeBackendThread::Slot& SwitchNativeBackendThread::acquire(){
    const auto h=head_.load(std::memory_order_relaxed);
    if(h-tail_.load(std::memory_order_acquire)>=Slots){   // full: wake the consumer and wait for one slot
        while(h-tail_.load(std::memory_order_acquire)>=Slots)svcSleepThread(0);
    }
    return ring_[h%Slots];
}
void SwitchNativeBackendThread::publish(){
    // No wake-up per command: the idle backend polls (loop), so the game thread makes no system call per post.
    head_.fetch_add(1,std::memory_order_release);
}
void SwitchNativeBackendThread::drain(){
    if(!started_||on_thread())return;
    const auto target=head_.load(std::memory_order_acquire);
    if(tail_.load(std::memory_order_acquire)==target)return;
    ++stats_.waits;const auto t0=armGetSystemTick();
    // A short spin (the tail is usually microseconds away), then sleep until the consumer catches up.
    while(tail_.load(std::memory_order_acquire)!=target&&armGetSystemTick()-t0<192u){}
    if(tail_.load(std::memory_order_acquire)!=target){
        const auto s0=armGetSystemTick();++stats_.sleeps;
        mutexLock(&mutex_);draining_.store(true,std::memory_order_seq_cst);
        while(tail_.load(std::memory_order_seq_cst)!=target)condvarWaitTimeout(&drained_,&mutex_,1000000ull);
        draining_.store(false,std::memory_order_relaxed);mutexUnlock(&mutex_);
        stats_.sleep_ms+=double(armTicksToNs(armGetSystemTick()-s0))/1e6;
    }
    stats_.wait_ms+=double(armTicksToNs(armGetSystemTick()-t0))/1e6;
}
void SwitchNativeBackendThread::entry(void* self){static_cast<SwitchNativeBackendThread*>(self)->loop();}
void SwitchNativeBackendThread::loop(){
    tls_.store(thread_pointer(),std::memory_order_release);
    std::uint64_t done=tail_.load(std::memory_order_relaxed);
    for(;;){
        enhancements::performance_core_poll();
        std::uint64_t pub=head_.load(std::memory_order_acquire);
        if(pub==done){
            // Idle: poll every 50 us asleep, without spinning (thread-tick telemetry: a 20 us spin per gap cost
            // ~0.9 ms/frame). The producer never signals per command; quit and drain use the mutex/condvar.
            while(pub==done&&!quit_.load(std::memory_order_relaxed)){svcSleepThread(50000);pub=head_.load(std::memory_order_acquire);}
            if(pub==done)return;   // quit
        }
        while(done<pub){
            Slot& s=ring_[done%Slots];
            try{s.run(s.buffer);}
            catch(const std::exception& e){if(!failed_.load()){failure_=e.what();failed_.store(true,std::memory_order_release);}}
            catch(...){if(!failed_.load()){failure_="native backend thread: unknown failure";failed_.store(true,std::memory_order_release);}}
            s.destroy(s.buffer);
            ++done;commands_.fetch_add(1,std::memory_order_relaxed);
            tail_.store(done,std::memory_order_seq_cst);
        }
        ticks_.store(current_thread_ticks(),std::memory_order_relaxed);
        if(draining_.load(std::memory_order_seq_cst)){mutexLock(&mutex_);condvarWakeAll(&drained_);mutexUnlock(&mutex_);}
    }
}
}
#endif
