#include "platform/native_runtime.hpp"
#include "platform/pc_network.hpp"
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
// C16 online regression: the network screens read the frontend owner's slot words through 440EB0 /
// 440EC0 (add ecx,51C; jmp 4464B0 / 4464D0: [+18 / +8 + ((signed char)a0 + [+408] * 8) * 4]). The
// Time Attack stage board (key 39, 5CADE4, tick 4D2820) calls 440EC0 / 440EB0 for slots 0..3 while
// signed in; the owner bridge had no case for them ("PC callee 00440EC0 not bridged", a counted
// network-layer failure every tick: the screen stayed empty, paired run C16-online n8 vs o4).
using namespace outrun;
static unsigned checks;
static void require(bool ok,const char* message){++checks;if(!ok)throw std::runtime_error(message);}
int main(){try{
 auto c=std::make_unique<platform::NativeRuntimeContext>();auto& state=c->event_function36;state.runtime=c.get();
 auto put=[&](std::size_t at,std::uint32_t v){std::memcpy(state.object.data()+at,&v,4);};
 const std::size_t list=0x51c;
 for(std::uint32_t page:{0u,1u}){
  put(list+0x408,page);
  for(std::uint32_t i=0;i<4u;++i){put(list+0x8+(i+page*8)*4,0xa000u+page*0x10+i);put(list+0x18+(i+page*8)*4,0xb000u+page*0x10+i);}
  for(std::uint32_t i=0;i<4u;++i){
   std::uint32_t eax=0;
   require(platform::native_frontend_owner_call(*c,0x440ec0u,platform::NetworkOwnerBase,&i,1,eax),"440EC0 bridged");
   require(eax==0xa000u+page*0x10+i,"440EC0 = 4464D0 word +8");
   require(platform::native_frontend_owner_call(*c,0x440eb0u,platform::NetworkOwnerBase,&i,1,eax),"440EB0 bridged");
   require(eax==0xb000u+page*0x10+i,"440EB0 = 4464B0 word +18");
   require(platform::native_frontend_owner_call(*c,0x4464d0u,platform::NetworkOwnerBase+list,&i,1,eax)&&eax==0xa000u+page*0x10+i,"4464D0 on +51C");
  }
 }
 std::printf("network owner slot words: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"network owner slot words regression: %s\n",e.what());return 1;}}
