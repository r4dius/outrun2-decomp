#include "platform/bulk_native.hpp"
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <vector>
// Raw guest leaves of the key-44 owner destructor 4D5C10 (C16 frontend audit).
// 43F9E0: mov al,[esp+4] / mov [780270],al / ret  (cdecl, EAX upper bytes = caller EAX).
// 42F320: mov cl,[esp+4] / mov al,[95B250] / mov [95B250],cl / ret  (AL = the old byte).
// 4D5C10 calls 43F9E0(0) then 42F320(0) right after its vtable store; both must be raw
// native leaves (no service, no translation) so the raw body runs in the bulk dispatcher.
using namespace outrun::platform;
static unsigned checks{};
static void check(bool v,const char* m){++checks;if(!v)throw std::runtime_error(m);}
int main(){try{
    check(bulk_native_has(0x43f9e0u)&&bulk_native_has(0x42f320u),"43F9E0 / 42F320 are declared ported");
    check(!bulk_native_void(0x43f9e0u)&&!bulk_native_void(0x42f320u),"their EAX (AL) is compared");
    for(std::uint32_t incoming:{0u,0x12345678u,0xffffff00u})for(std::uint32_t arg:{0u,1u,0x1ffu}){
        std::vector<std::uint8_t> game(0x1000),sound(0x1000);
        PcRaceMemory m;m.map(0x780000u,game.data(),game.size());m.map(0x95b000u,sound.data(),sound.size());
        outrun::driving::PcMatrixStack matrices{outrun::driving::Bytes(nullptr,0)};
        PcRaceContext c{m,matrices,[&](const PcRaceCall&)->std::uint32_t{throw std::runtime_error("a leaf reached a service");}};
        const BulkEnv env{nullptr,nullptr,nullptr,+[](std::uint32_t){return false;}};
        m.put8(0x780270u,0xa5u);m.put8(0x780271u,0x5au);m.put8(0x95b250u,0x3cu);m.put8(0x95b251u,0xc3u);
        PcRaceCall k{};k.pc=0x43f9e0u;k.eax=incoming;k.argc=1;k.args[0]=arg;std::uint32_t eax{};
        check(bulk_native_call(c,env,k,eax),"43F9E0 has a raw native leaf");
        check(m.u8(0x780270u)==(arg&0xffu)&&m.u8(0x780271u)==0x5au,"[780270] = the argument byte only");
        check(eax==((incoming&~0xffu)|(arg&0xffu)),"43F9E0 EAX = caller EAX with AL = argument");
        k.pc=0x42f320u;eax=0;
        check(bulk_native_call(c,env,k,eax),"42F320 has a raw native leaf");
        check(m.u8(0x95b250u)==(arg&0xffu)&&m.u8(0x95b251u)==0xc3u,"[95B250] = the argument byte only");
        check(eax==((incoming&~0xffu)|0x3cu),"42F320 EAX = caller EAX with AL = the old [95B250]");
    }
    std::printf("bulk title owner leaves: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"bulk title owner leaves regression: %s\n",e.what());return 1;}}
