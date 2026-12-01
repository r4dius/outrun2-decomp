#include "driving/pc_common_control.hpp"
#include <cstdint>
#include <cstdio>
using namespace outrun::driving;
namespace {
struct Trace {unsigned players{},inputs{},delta{};std::int64_t now{};};
std::uint32_t call(void* p,std::uint32_t pc,const std::uint32_t*,std::size_t){
    auto& t=*static_cast<Trace*>(p);
    if(pc==0x455c20u)return t.players;
    if(pc==0x453bb0u)++t.inputs;
    return 0;
}
float elapsed(void*,std::uint32_t){return 100.f;}
std::int64_t clock(void* p,std::uint32_t import){
    if(import==0x596104u)return 6000;
    auto& t=*static_cast<Trace*>(p);t.now+=t.delta;return t.now;
}
}
int main(){
    unsigned checks=0,failures=0;
    // One second of external clock time must run 60 logic ticks both at
    // 60 Hz and 120 Hz, including the original multiplayer clamp.
    for(unsigned hz:{60u,120u})for(unsigned mode=0;mode<37;++mode)
    for(unsigned players:{0u,1u,2u,0xffffffffu}){
        Trace trace;trace.players=players;trace.delta=6000/hz;
        PcRuntimeFrameState417c7b state;state.mode_78026c=mode;
        PcRuntimeTimingState417890 timing;timing.gate_8a8cc8=1;
        PcRuntimeTimingServices417890 query{&trace,clock};
        PcRuntimeTickHooks417c7b hooks{true,nullptr,nullptr};
        PcRuntimeFrameServices417c7b services{&trace,call,elapsed,&timing,&query,hz==120?&hooks:nullptr};
        unsigned zero_tick_frames=0;
        for(unsigned frame=0;frame<hz;++frame)
            zero_tick_frames+=runtime_frame_step_417c7b(state,services).updates==0;
        ++checks;
        if(trace.inputs!=60||state.frame_counter_95af0c!=60||zero_tick_frames!=hz-60){
            ++failures;
            std::fprintf(stderr,"cadence rate=%u mode=%u players=%u: ticks=%u counter=%u zero-tick frames=%u\n",
                hz,mode,players,trace.inputs,state.frame_counter_95af0c,zero_tick_frames);
        }
    }
    // A display-only frame consumes no simulation time. A later delayed
    // frame catches up in single player and retains the one-tick LAN clamp.
    for(unsigned mode=0;mode<37;++mode)for(unsigned players:{0u,1u,2u,0xffffffffu}){
        Trace trace;trace.players=players;
        PcRuntimeFrameState417c7b state;state.mode_78026c=mode;
        PcRuntimeTimingState417890 timing;timing.gate_8a8cc8=1;
        PcRuntimeTimingServices417890 query{&trace,clock};
        PcRuntimeTickHooks417c7b hooks{true,nullptr,nullptr};
        PcRuntimeFrameServices417c7b services{&trace,call,elapsed,&timing,&query,&hooks};
        const auto first=runtime_frame_step_417c7b(state,services).updates;
        trace.delta=300;
        const auto second=runtime_frame_step_417c7b(state,services).updates;
        const unsigned expected=players>1u?1u:3u;
        ++checks;
        if(first!=0||second!=expected){
            ++failures;
            std::fprintf(stderr,"catch-up mode=%u players=%u: zero-time=%u delayed=%u expected=%u\n",
                mode,players,first,second,expected);
        }
    }
    // PS5 60 FPS: alternating slightly early/late frames still span exactly
    // ten seconds. The mandatory early tick must not be counted again later.
    for(unsigned mode=0;mode<37;++mode)for(unsigned players:{0u,1u,2u,0xffffffffu}){
        Trace trace;trace.players=players;
        PcRuntimeFrameState417c7b state;state.mode_78026c=mode;
        PcRuntimeTimingState417890 timing;
        PcRuntimeTimingServices417890 query{&trace,clock};
        PcRuntimeTickHooks417c7b hooks{false,nullptr,nullptr,true};
        PcRuntimeFrameServices417c7b services{&trace,call,elapsed,&timing,&query,&hooks};
        unsigned multi=0;
        for(unsigned n=0;n<600;++n){trace.delta=n%2?101:99;multi+=runtime_frame_step_417c7b(state,services).updates!=1;}
        ++checks;
        if(trace.inputs!=600||multi||trace.now!=60000){++failures;
            std::fprintf(stderr,"60 Hz jitter mode=%u players=%u: ticks=%u irregular=%u\n",mode,players,trace.inputs,multi);}
    }
    // The 120 FPS path is identical with and without the opt-in flag, even
    // under timer jitter: display-only frames still consume no tick.
    for(unsigned mode=0;mode<37;++mode)for(bool account:{false,true}){
        Trace trace;trace.players=1;
        PcRuntimeFrameState417c7b state;state.mode_78026c=mode;
        PcRuntimeTimingState417890 timing;PcRuntimeTimingServices417890 query{&trace,clock};
        PcRuntimeTickHooks417c7b hooks{true,nullptr,nullptr,account};
        PcRuntimeFrameServices417c7b services{&trace,call,elapsed,&timing,&query,&hooks};
        unsigned empty=0;
        for(unsigned n=0;n<1200;++n){trace.delta=n%2?51:49;empty+=runtime_frame_step_417c7b(state,services).updates==0;}
        ++checks;if(trace.inputs!=600||empty!=600){++failures;std::fprintf(stderr,"120 Hz jitter changed original interpolation cadence\n");}
    }
    {
        Trace trace;trace.players=1;
        PcRuntimeFrameState417c7b state;state.mode_78026c=16;
        PcRuntimeTimingState417890 timing;
        PcRuntimeTimingServices417890 query{&trace,clock};
        PcRuntimeTickHooks417c7b sixty{false,nullptr,nullptr,true},fast{true,nullptr,nullptr};
        PcRuntimeFrameServices417c7b services{&trace,call,elapsed,&timing,&query,&sixty};
        trace.delta=99;runtime_frame_step_417c7b(state,services); // one early tick, one timer unit owed
        trace.delta=301;const auto delayed=runtime_frame_step_417c7b(state,services).updates;
        ++checks;if(delayed!=3||trace.inputs!=4){++failures;std::fprintf(stderr,"60 Hz real delay must retain catch-up\n");}
        trace.delta=0;
        for(unsigned n=0;n<100;++n){const auto r=runtime_frame_step_417c7b(state,services);++checks;
            if(r.updates!=1||timing.accumulator_8a8cd0<=-100){++failures;std::fprintf(stderr,"60 Hz zero-time frame accumulated unbounded debt\n");}}
        // A rate change may carry a sub-tick debt; it must remain bounded and
        // never turn into a huge unsigned update count on the 120 FPS path.
        services.ticks=&fast;trace.delta=50;
        for(unsigned n=0;n<120;++n){const auto r=runtime_frame_step_417c7b(state,services);++checks;
            if(r.updates>1){++failures;std::fprintf(stderr,"60 to 120 transition produced extra ticks\n");}}
        services.ticks=&sixty;trace.delta=100;
        for(unsigned n=0;n<60;++n){const auto r=runtime_frame_step_417c7b(state,services);++checks;
            if(r.updates!=1){++failures;std::fprintf(stderr,"120 to 60 transition changed one-tick cadence\n");}}
    }
    std::printf("frame player cadence: %u checks, %u failures\n",checks,failures);
    return failures?1:0;
}
