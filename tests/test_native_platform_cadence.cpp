#include "platform/native_runtime.hpp"
#include "enhancements/frame_rate.hpp"
#include <cstdio>
#include <memory>
using namespace outrun;
namespace {
struct Clock {unsigned hz{},frames{},ticks{},reads{};std::uint64_t now{};};
std::uint64_t ticks(void* p){auto& c=*static_cast<Clock*>(p);return c.reads++?c.now:0;}
std::uint64_t frequency(void*){return 6000;}
void sleep(void* p,std::uint64_t ns){if(ns)++static_cast<Clock*>(p)->now;}
bool poll(void* p){auto& c=*static_cast<Clock*>(p);++c.frames;
    c.now=std::uint64_t(c.frames+1)*(6000/c.hz)-(c.frames%2?0:1);
    return c.frames<c.hz*10;
}
std::uint32_t setup(void*,std::uint32_t,const std::uint32_t*,std::size_t){return 0;}
std::uint32_t call(void* p,std::uint32_t pc,const std::uint32_t*,std::size_t){
    if(pc==0x455c20u)return 1;if(pc==0x453bb0u)++static_cast<Clock*>(p)->ticks;return 0;
}
void cleanup(void*,std::uint32_t,std::uint32_t,std::uint32_t){}
}
int main(){
    unsigned checks=0,failures=0;
    for(auto hz:{60u,120u})for(auto mode:{16u,18u,19u,24u,32u,36u})
    for(bool explicit_hooks:{false,true})for(bool account_early_tick:{false,true}){
        enhancements::set_display_rate(hz);
        auto context=std::make_unique<platform::NativeRuntimeContext>();
        context->loop_setup_state.mode_78026c=mode;context->mode_state.current=mode;
        Clock clock;clock.hz=hz;clock.now=6000/hz-1;
        platform::NativeRuntimePlatform timer{&clock,ticks,frequency,sleep,poll};
        timer.account_early_60hz_tick=account_early_tick;
        platform::NativeRuntimeLoopServices services;
        services.setup={nullptr,setup};services.frame={&clock,call,nullptr};
        services.cleanup={nullptr,cleanup};services.platform=&timer;
        driving::PcRuntimeTickHooks417c7b hooks;
        if(explicit_hooks)services.frame.ticks=&hooks; // external clients retain their timing policy at 60 Hz
        platform::run_native_frame_loop(*context,services);
        unsigned expected=hz==120||mode==24||mode==32||mode==36?600:900;
#if OR2_ENHANCEMENTS
        if(!explicit_hooks&&account_early_tick)expected=600;
#endif
#if OR2_ENHANCEMENTS && defined(OR2_PS5) && !defined(OR2_PS4)
        if(!explicit_hooks)expected=600;
#endif
        ++checks;
        if(clock.ticks!=expected||clock.frames!=hz*10){++failures;
            std::fprintf(stderr,"native cadence %u Hz mode=%u explicit-hooks=%u account-early-tick=%u: ticks=%u expected=%u frames=%u\n",
                hz,mode,explicit_hooks,account_early_tick,clock.ticks,expected,clock.frames);}
    }
    enhancements::set_display_rate(60);
    std::printf("native platform cadence: %u checks, %u failures\n",checks,failures);
    return failures?1:0;
}
