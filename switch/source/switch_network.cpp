#include "switch_network.hpp"
#include "system/network_bsd.hpp"
#include <cstddef>
#include <vector>
#include <switch.h>
#if !defined(OUTRUN_SWITCH_STUB)   // used by the console code below only
#include <arpa/inet.h>
#include <unistd.h>
#endif
namespace outrun::switch_runtime {
#if !defined(OUTRUN_SWITCH_STUB)
namespace {
bool g_nifm=false,g_nifm_tried=false;
std::vector<platform::PcNetworkInterface> interfaces(){
    std::vector<platform::PcNetworkInterface> out;
    if(!g_nifm_tried){g_nifm_tried=true;g_nifm=R_SUCCEEDED(nifmInitialize(NifmServiceType_User));}
    const bool nifm=g_nifm;
    u32 address=0,mask=0,gateway=0,dns1=0,dns2=0;
    if(nifm&&R_SUCCEEDED(nifmGetCurrentIpConfigInfo(&address,&mask,&gateway,&dns1,&dns2))&&address)
        out.push_back({address,(address&mask)|~mask,mask});
    else if(const auto id=std::uint32_t(gethostid());id&&id!=0x7f000001u&&id!=0x0100007fu){
        const std::uint32_t m=htonl(0xffffff00u);out.push_back({id,(id&m)|~m,m});
    }
    return out;
}
}
#endif
platform::PcNetworkPlatform switch_network_platform(){
    auto p=platform::pc_network_bsd_platform();
#if !defined(OUTRUN_SWITCH_STUB)
    if(p.open_udp)p.interfaces=interfaces;
#endif
    return p;
}
// The game is quitting: the nifm session closed, else it stays open in the Homebrew loader's process
// (which runs the NROs) and the loader (sphaira) aborted at start with sm OutOfSessions (2021-0003).
void switch_network_shutdown(){
#if !defined(OUTRUN_SWITCH_STUB)
    if(g_nifm){nifmExit();g_nifm=false;}
#endif
}
}
