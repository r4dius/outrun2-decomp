#include "platform/native_runtime.hpp"
#include "platform/pc_network.hpp"
#include <cstdio>
#include <memory>
#include <stdexcept>
// C16 online regression: the online rankings screen (key 52, factory 441C30 -> 4DB680, vtable 5CD81C)
// ticks its one-entry menu +26EE8 (51B7B0(5CD7A0, 0, 1) in 4DB4F0) with 51BE30, which reads the
// record +B4*2+1 = 1 of the table without a bound (51BE58..51BE92): 5CD7A0 holds {440097, 0, 10},
// {440097, 10, 10}. The network list helper bounded the table by +A8 (= 1), so the native tick
// failed ("network list helper 51BE30: missing 51BE30", a counted network-layer failure) and the
// screen lost its menu, picture and texts (paired run C16-online native-n3 vs original o2).
// Real 51B7B0 / 51BE30 through the network layer, real EXE table 5CD7A0; scratch object storage.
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
 require(platform::native_network_tick_454670(*c),"network initialization");unsigned result=0;
 require(platform::native_frontend_owner_call(*c,0x442ac0,platform::NetworkOwnerBase+0x51c,nullptr,0,result),"real embedded constructor");
 for(unsigned offset:{0xba8u,0xcf4u})require(platform::native_frontend_owner_call(*c,0x465160,platform::NetworkOwnerBase+offset,nullptr,0,result),"real owner resource constructor");
 // The menu object of 4DB4F0 (+26EE8, 0x118 bytes) on scratch storage inside the record manager
 // 65F0C0 (unused here): 51B7B0(5CD7A0, 0, 1) then 51BE30 ticks, through the network list helper.
 const std::uint32_t menu=0x65f0c0u+0x4000u;
 require(platform::native_network_view(menu,0x118u)!=nullptr,"menu storage mapped");
 require(platform::native_network_invoke(*c,0x51b7b0u,menu,{0x5cd7a0u,0u,1u},&result),"51B7B0(5CD7A0, 0, 1)");
 require(platform::native_network_u32(menu)==0x5cd7a0u&&platform::native_network_u32(menu+0xa8u)==1u&&platform::native_network_u32(menu+0xacu)==0u,"table, end 1, one entry");
 const unsigned failures=platform::native_network_stats().failures;
 for(int tick=0;tick<3;++tick)require(platform::native_network_invoke(*c,0x51be30u,menu,{},&result),"51BE30 reads the resting record 1 of 5CD7A0");
 require(platform::native_network_stats().failures==failures,"no network-layer failure counted");
 std::printf("network ranking carousel: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"network ranking carousel regression: %s (last error: %s)\n",e.what(),platform::native_network_stats().last_error.c_str());return 1;}}
