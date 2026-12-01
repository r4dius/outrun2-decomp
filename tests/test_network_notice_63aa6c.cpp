#include "platform/native_runtime.hpp"
#include "platform/pc_network.hpp"
#include <cstdio>
#include <memory>
#include <stdexcept>
// C16 online regression: 63AA6C is one PC global. The multiplayer menu (key 6, 4C5BF0) sets it to 1
// when ONLINE opens the sign-in gate; the gate 4DF120 (network layer, network memory) turns it into
// the session code [7D68D8] 7 after an account is chosen (original run C16-online obs-x3: 454B00 hit
// with [63AA6C] = 1, [7D68D8] = 7) and then opens the online menu. The native menu wrote only its
// frontend copy (ranking_notice_63aa6c), the gate read the network memory's .data 2, set [7D68D8] = 8
// and the native showed the friends list instead of the online menu.
using namespace outrun;
static unsigned checks;
static void require(bool ok,const char* message){++checks;if(!ok)throw std::runtime_error(message);}
int main(){try{
 platform::PcNetworkPlatform backend;int next_socket=100;
 backend.open_udp=[&](std::uint16_t,bool){return next_socket++;};backend.close=[](int){};
 backend.interfaces=[](){return std::vector<platform::PcNetworkInterface>{};};
 backend.receive_from=[](int,std::uint8_t*,unsigned,std::uint32_t&,std::uint16_t&){return 0;};
 backend.send_to=[](int,const std::uint8_t*,unsigned n,std::uint32_t,std::uint16_t){return int(n);};
 platform::native_network_set_platform(backend);
 auto c=std::make_unique<platform::NativeRuntimeContext>();auto& state=c->event_function36;state.runtime=c.get();
 require(platform::native_network_tick_454670(*c),"network initialization");
 require(platform::native_network_u32(0x63aa6cu)==2u,"network memory 63AA6C = .data 2");
 // a frontend handler (key 6 ONLINE): load, write 1, store
 platform::native_notice_63aa6c_load(state);require(state.ranking_notice_63aa6c==2u,"handler sees the network value");
 std::uint32_t before=state.ranking_notice_63aa6c;state.ranking_notice_63aa6c=1u;platform::native_notice_63aa6c_store(state,before);
 require(platform::native_network_u32(0x63aa6cu)==1u,"the gate reads the menu's 1");
 // the network layer writes it (lobby 4DCE40: 0): the next handler sees 0
 platform::native_network_put32(0x63aa6cu,0u);
 platform::native_notice_63aa6c_load(state);require(state.ranking_notice_63aa6c==0u,"a handler sees the network layer's write");
 before=state.ranking_notice_63aa6c;platform::native_notice_63aa6c_store(state,before);
 require(platform::native_network_u32(0x63aa6cu)==0u,"no write when the handler leaves it");
 std::printf("network notice 63AA6C: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"network notice 63AA6C regression: %s\n",e.what());return 1;}}
