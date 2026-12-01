#include "platform/native_runtime.hpp"
#include "platform/pc_network.hpp"
#include "platform/race_end_runtime.hpp"
#include "platform/race_translated.hpp"
#include <algorithm>
#include <cstdio>
#include <memory>
#include <new>
#include <set>
#include <vector>
using namespace outrun::platform;
namespace {
unsigned checks{},failures{};
void check(bool ok,const char* what){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",what);}}
struct Sockets {
    int next{100};std::set<int> live;std::vector<int> closed;
    PcNetworkPlatform services(){
        PcNetworkPlatform p;
        p.open_udp=[this](std::uint16_t,bool){int fd=next++;live.insert(fd);return fd;};
        p.close=[this](int fd){check(live.erase(fd)==1,"socket closes exactly once");closed.push_back(fd);};
        p.interfaces=[](){return std::vector<PcNetworkInterface>{};};
        p.receive_from=[](int,std::uint8_t*,std::uint32_t,std::uint32_t&,std::uint16_t&){return 0;};
        p.send_to=[](int,const std::uint8_t*,std::uint32_t n,std::uint32_t,std::uint16_t){return int(n);};
        return p;
    }
};
bool tick(NativeRuntimeContext& c){bool ok=native_network_tick_454670(c);check(ok,"real network tick succeeds");return ok;}
void pair(bool destroy_selected){
    Sockets sockets;native_network_set_platform(sockets.services());
    auto a=std::make_unique<NativeRuntimeContext>();auto b=std::make_unique<NativeRuntimeContext>();
    a->start_mode.network_mode_7df108=3;b->start_mode.network_mode_7df108=4;
    auto& ea=native_race_end(*a);auto& eb=native_race_end(*b);
    ea.frontend_manager_659944=0x1234;eb.frontend_manager_659944=0x5678;
    if(!tick(*a))return;
    auto* av=native_network_view(0x7df108u,1);auto* ah=native_network_view(0x0e000000u,4);
    native_network_put8(0x7df108u,3);
    check(a->start_mode.network_mode_7df108==3,"network writes reach the first owner");
    native_network_put32(0x850b00u,0xa1a2a3a4);
    const auto a_sockets=sockets.live;check(!a_sockets.empty(),"first runtime opens real socket bridge");
    if(!tick(*b))return;
    // Startup initializes this byte. Check the live owner, then write after
    // initialization rather than expecting a pre-start value to survive it.
    check(native_network_view(0x7df108u,1)==&b->start_mode.network_mode_7df108&&native_network_u8(0x7df108u)==b->start_mode.network_mode_7df108,"second runtime maps its own fixed fields");
    native_network_put8(0x7df108u,4);
    check(b->start_mode.network_mode_7df108==4&&a->start_mode.network_mode_7df108==3,"network writes affect only the selected owner");
    check(native_network_u32(0x659944u)==0x5678,"second runtime maps its own race-end owner");
    check(native_network_view(0x0e000000u,4)!=ah,"guest heap belongs to each runtime");
    check(native_network_u32(0x850b00u)!=0xa1a2a3a4,"private session data does not leak");
    native_network_put32(0x850b00u,0xb1b2b3b4);
    check(native_network_stats().ticks==1,"tick statistics start independently");
    const auto all_sockets=sockets.live;
    check(all_sockets.size()==a_sockets.size()*2,"second runtime owns separate sockets");
    // These assertions reject the old singleton before accessing any freed view.
    if(failures){a.reset();b.reset();native_network_set_platform({});return;}
    if(!tick(*a))return;
    PcRaceMemory shared;native_network_map_shared(shared);
    check(shared.u32(0x850b00u)==0xa1a2a3a4,"shared race views map the selected owner");
    check(native_network_view(0x7df108u,1)==av,"first runtime can be selected again");
    if(!tick(*a))return;
    check(native_network_stats().ticks==3&&native_network_u32(0x850b00u)==0xa1a2a3a4,"return to first runtime preserves session and counters");
    if(!tick(*b))return;
    check(native_network_u32(0x850b00u)==0xb1b2b3b4&&native_network_stats().ticks==2,"return to second runtime preserves session");
    if(destroy_selected){
        b.reset();
        check(!native_network_mapped()&&native_network_view(0x659944u,4)==nullptr,"selected owner destruction detaches accessors");
        check(sockets.live==a_sockets,"destroying selected owner preserves other sockets");
        if(!tick(*a))return;
        check(native_network_u32(0x659944u)==0x1234&&native_network_u32(0x850b00u)==0xa1a2a3a4,"remaining runtime preserves memory after selected owner destruction");
        a.reset();
    }else{
        a.reset();
        check(native_network_u32(0x659944u)==0x5678&&native_network_u8(0x7df108u)==4,"destroying inactive owner leaves selected mappings safe");
        check(sockets.live.size()==all_sockets.size()-a_sockets.size(),"only inactive owner's sockets close");
        for(auto fd:a_sockets)check(!sockets.live.count(fd),"inactive socket is closed");
        if(!tick(*b))return;
        check(native_network_u32(0x850b00u)==0xb1b2b3b4,"remaining runtime preserves private session after inactive destruction");
        b.reset();
    }
    check(sockets.live.empty(),"all owned sockets released");
    check(!native_network_mapped()&&!native_network_view(0x7df108u,1)&&native_network_u32(0x659944u)==0,"all context-free views detached");
    native_network_set_platform({});
}
}
int main(){
    pair(false);pair(true);
    // Reusing the exact host address must not resurrect a prior guest arena.
    alignas(NativeRuntimeContext) static unsigned char storage[sizeof(NativeRuntimeContext)];
    for(unsigned pass=0;pass<3;++pass){
        auto* c=new(storage)NativeRuntimeContext();
        if(tick(*c)){
            check(native_network_stats().ticks==1,"reused address gets fresh counters");
            check(native_network_u32(0x850b00u)!=0xcafebabe,"reused address gets fresh session");
            native_network_put32(0x850b00u,0xcafebabe);
        }
        c->~NativeRuntimeContext();
        check(!native_network_view(0x659944u,4),"reused owner releases mappings");
    }
    std::printf("network context lifetime: %u checks, %u failures\n",checks,failures);
    return failures?1:0;
}
