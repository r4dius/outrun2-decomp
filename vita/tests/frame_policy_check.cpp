#include "driving/pc_common_control.hpp"
#include <cstdio>
#include <stdexcept>
using namespace outrun::driving;
void require(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}
struct Clock {long long now{};unsigned announced{},calls{};};
std::int64_t query(void* user,std::uint32_t pc){return pc==0x596104u?6000:static_cast<Clock*>(user)->now;}
std::uint32_t call(void* user,std::uint32_t pc,const std::uint32_t* args,std::size_t n){
    auto& c=*static_cast<Clock*>(user);
    if(pc==0x455c20u)return 1;
    if(pc==0x43fa10u&&n)c.announced=args[0];
    if(pc==0x453bb0u)++c.calls;
    return 0;
}
int main(){try{
    Clock c;PcRuntimeTimingState417890 timing;PcRuntimeTimingServices417890 clock{&c,query};
    PcRuntimeFrameState417c7b state;state.mode_78026c=16;
    PcRuntimeFrameServices417c7b services{};services.user=&c;services.call=call;
    services.elapsed=[](void*,std::uint32_t){return 0.f;};services.timing_state=&timing;services.timing_services=&clock;
    auto step=[&](unsigned delta,unsigned expected){c.now+=delta;c.calls=0;const auto r=runtime_frame_step_417c7b(state,services);
        require(r.updates==expected,"incorrect number of updates");require(c.calls==expected&&c.announced==expected,"reported and executed updates differ");};
    step(200,2);step(200,2);             // stable 30 fps retains 60 Hz simulation
    step(100,1);                       // stable 60 fps
    step(6000,3);                      // one-second blocking load, PSP cap
    step(100,1);step(200,2);            // excess debt is gone, not carried forward
    state.mode_78026c=0x20;step(6000,1);// menu retains its original special rule
    std::puts("PASS: 30 fps = 2 ticks; 60 fps = 1; 1-second stall = 3; no catch-up debt; menus unchanged");
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
