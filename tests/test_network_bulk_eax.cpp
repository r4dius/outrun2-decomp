#include "platform/native_runtime.hpp"
#include "platform/pc_network.hpp"
#include "platform/frontend_sprites.hpp"
#include <cstdio>
#include <memory>
#include <stdexcept>
// Same standard-layout binding used by the production menu-exit path. The
// implementation is linked from native_runtime.cpp; none of its callbacks is mocked.
namespace outrun::platform {
struct OwnerTeardownBinding {NativeEventFunction36State* state{};bool title_destroyed{};};
driving::PcObjectRuntimeTeardownServices native_owner_teardown_services(OwnerTeardownBinding&);
}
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
 require(platform::native_network_invoke(*c,0x429820,0,{},&result),"real SPRANI record initialization");
 require(platform::native_frontend_owner_call(*c,0x442ac0,platform::NetworkOwnerBase+0x51c,nullptr,0,result),"real embedded constructor");
 for(unsigned offset:{0xba8u,0xcf4u})require(platform::native_frontend_owner_call(*c,0x465160,platform::NetworkOwnerBase+offset,nullptr,0,result),"real owner resource constructor");
 const unsigned region=0x956000,size=0x3000;auto* data=platform::native_network_view(region,size);require(data!=nullptr,"actual guest metadata view");
 platform::PcRaceMemory memory;memory.map(region,data,size);unsigned external_calls=0;
 const platform::PcRaceService external=[&](const platform::PcRaceCall& q)->unsigned{++external_calls;char message[128];std::snprintf(message,sizeof message,"idle SPRANI poll crossed external PC %08X, EAX %08X",q.pc,q.eax);throw std::runtime_error(message);};
 auto poll=[&](){
  const std::vector<std::uint8_t> before(data,data+size);
  for(unsigned bank:{0x44u,0x47u}){
   require(platform::native_network_u32(0x9565b4+(bank-0x20)*12)==2,"real bank is initialized and idle before poll");
   platform::PcRaceCall call{};call.pc=0x429870;call.eax=bank;unsigned output=0xffffffff;
   require(platform::native_network_call_on(*c,memory,external,call,output),"real register-argument consumer is ported");
   require(output==0,"idle bank poll returns done");
  }
  require(std::vector<std::uint8_t>(data,data+size)==before,"idle consumer preserves guest metadata");
  require(external_calls==0,"idle consumer does not open a file");
 };
 auto teardown=[&](){platform::OwnerTeardownBinding binding{&state};const auto services=platform::native_owner_teardown_services(binding);
  (void)driving::object_runtime_teardown_443c30(driving::Bytes(state.object.data(),state.object.size()),services);
  platform::FrontendSpriteTiming absent{};require(!state.frontend_sprites.bank_scene(0x440000,absent)&&!state.frontend_sprites.bank_scene(0x470000,absent),"real teardown releases both banks");
  require(state.frontend_sprites.used(14)==0,"real teardown retires allocated sprites");poll();
 };
 for(unsigned cycle=0;cycle<2;++cycle){
  require(state.frontend_sprites.bind_timing(0x44,{{52,60}}),"valid bank44 metadata admitted");
  require(state.frontend_sprites.bind_timing(0x47,{{90,30}}),"valid bank47 metadata admitted");
  require(state.frontend_sprites.create(0x440000,14,1)!=0xffffffff&&state.frontend_sprites.create(0x470000,14,1)!=0xffffffff,"two actual native sprite allocations");
  teardown();teardown();
 }
 require(!state.frontend_sprites.bind_timing(0x44,{{0,60}}),"invalid metadata admission fails transactionally");teardown();
 require(state.frontend_sprites.bind_timing(0x44,{{52,60}}),"valid readmission after failure");teardown();
 std::printf("network bulk EAX: %u checks passed; real teardown and429870 consumer,6teardowns/12polls\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"network bulk EAX regression: %s\n",e.what());return 1;}}
