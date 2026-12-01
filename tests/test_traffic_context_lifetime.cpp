#include "platform/native_runtime.hpp"
#include "platform/race_traffic_runtime.hpp"
#include <cstdio>
#include <memory>
using namespace outrun::platform;
namespace {
unsigned checks{},failures{};
void check(bool ok,const char* text){++checks;if(!ok){++failures;std::fprintf(stderr,"%s\n",text);}}
void events(NativeRuntimeContext& c,unsigned marker){
    for(unsigned id:{0u,8u,409u}){
        c.event_state.slots[id].descriptor_token=marker+id;
        c.event_state.slots[id].flags=std::uint8_t(marker+id);
    }
}
void read_events(PcRaceContext& ctx,unsigned marker){
    for(unsigned id:{0u,8u,409u}){
        check(ctx.m.u32(0x799b30u+id*0x3cu)==marker+id,"event record belongs to its mapped runtime");
        check(ctx.m.u8(0x79fb48u+id)==std::uint8_t(marker+id),"event flag belongs to its mapped runtime");
    }
}
void pair(bool reverse,bool destroy_inner,bool flags_first){
    auto a=std::make_unique<NativeRuntimeContext>();auto b=std::make_unique<NativeRuntimeContext>();
    events(*a,0xa1a2a300u);events(*b,0xb1b2b340u);
    auto& first=reverse?b:a;auto& second=reverse?a:b;
    const unsigned first_marker=reverse?0xb1b2b340u:0xa1a2a300u,second_marker=reverse?0xa1a2a300u:0xb1b2b340u;
    bool inner_ran=false;
    check(native_race_traffic_context_run(*first,[&](PcRaceContext& outer){
        check(!native_race_traffic(*first).events_filled,"mapping keeps the first event copy lazy");
        inner_ran=native_race_traffic_context_run(*second,[](PcRaceContext&){});
        check(!native_race_traffic(*second).events_filled,"mapping another owner leaves both copies lazy");
        if(destroy_inner)second.reset();
        if(flags_first)check(outer.m.u8(0x79fb48u+8u)==std::uint8_t(first_marker+8u),"a flag can trigger its own owner's copy");
        read_events(outer,first_marker);
        check(native_race_traffic(*first).events_filled,"the accessed owner records its own copy");
        if(second)check(!native_race_traffic(*second).events_filled,"first access does not fill the other owner");
    }),"outer runtime completes");
    check(inner_ran,"inner runtime completes");
    if(second)check(native_race_traffic_context_run(*second,[&](PcRaceContext& inner){read_events(inner,second_marker);}),"second runtime remains independently readable");
    events(*first,first_marker+17u);
    check(native_race_traffic_context_run(*first,[&](PcRaceContext& again){read_events(again,first_marker+17u);}),"remapping refreshes changed source events");
}
}
int main(){
    // Check isolation before destruction cases, so a shared-pointer regression
    // fails by assertions before any stale owner could be dereferenced.
    for(bool reverse:{false,true})for(bool flags_first:{false,true})pair(reverse,false,flags_first);
    if(!failures)for(bool reverse:{false,true})for(bool flags_first:{false,true})pair(reverse,true,flags_first);
    std::printf("traffic context lifetime: %u checks, %u failures\n",checks,failures);
    return failures?1:0;
}
