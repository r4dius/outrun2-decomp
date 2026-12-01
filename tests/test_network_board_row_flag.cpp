#include "platform/native_runtime.hpp"
#include "platform/pc_network.hpp"
#include <cstdio>
#include <memory>
#include <stdexcept>
// C16 online regression: the leaderboard result holder 432840 sets each of its 16 rows' +90 flag
// (holder +A0 + i * 0xE8) from the caller's BL (432895 mov [eax],bl). Its three callers (4365C1 /
// 436931 / 436DA0) set BL = (493DB0(board) != 0) (setne bl): a time board (0x21 <= board < 0x75)
// makes 432640 read each row's extra 64-bit value (tag 9, +88). The native callers dropped
// 493DB0's result and the native 432840 wrote 0, so time-board replies were parsed without the
// extra value (paired run C16-online: the original rejects a 5-row reply without it, "An error
// occurred while accessing online scoreboard", the native showed the rows).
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
 for(std::uint32_t board:{1u,6u,0x21u,0x26u,0x74u,0x75u,0xe7u}){
  std::uint32_t online=0;
  require(platform::native_network_invoke(*c,0x493db0u,0x65f0c0u,{board},&online),"493DB0 time-board test");
  const std::uint32_t bl=(online&0xffu)?1u:0u;
  require(bl==((board>=0x21u&&board<0x75u)?1u:0u),"493DB0: 0x21 <= board < 0x75");
  // scratch storage for the holder: inside the record manager 65F0C0 (0x1DB24 bytes, unused here)
  const std::uint32_t res=0x65f0c0u+0x1000u;
  require(platform::native_network_view(res,0xe90u)!=nullptr,"result holder storage mapped");
  for(unsigned i=0;i<16u;++i)platform::native_network_put8(res+0xa0u+i*0xe8u,bl?0u:0xccu);
  std::uint32_t eax=0;
  require(platform::native_network_invoke(*c,0x432840u,0,{res,bl},&eax)&&eax==res,"432840 constructs the holder");
  for(unsigned i=0;i<16u;++i)require(platform::native_network_u8(res+0xa0u+i*0xe8u)==bl,"row +90 flag = caller BL");
 }
 std::printf("network board row flag: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"network board row flag regression: %s (last error: %s)\n",e.what(),platform::native_network_stats().last_error.c_str());return 1;}}
