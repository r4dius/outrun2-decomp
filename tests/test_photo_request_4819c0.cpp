// 4819C0 (417D49: the C2C photo request's shot, after 449050) as a request manager port: with a
// current row whose record is type 0x18 and the player car, the first request object of type 0x18
// runs its vtable +18 (5E5858 +18 = 507DE0) through the request ports, so the native 507DE0 runs
// (in builds with or without translations). Before the fix the bulk 4819C0 forwarded 507DE0 to the
// translation (or, without translations, to the traffic service: "not ported").
#include "platform/race_requests.hpp"
#include <array>
#include <cstdio>
#include <stdexcept>
#include <vector>
using namespace outrun;
namespace {
unsigned checks{},failures{};
void check(bool ok,const char* text){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",text);}}
}
int main(){try{
    platform::PcRaceMemory memory;std::array<unsigned char,0x7800> manager{};memory.map(0x7f9460u,manager.data(),manager.size());
    std::array<unsigned char,0x400> heap{};memory.map(0x0e000000u,heap.data(),heap.size());
    std::array<unsigned char,0x40> works{};memory.map(0x5e5850u,works.data(),works.size());   // 5E5850 / 5E5854: the two light work handles
    std::array<unsigned char,64*16> matrices{};driving::PcMatrixStack stack{driving::Bytes(matrices.data(),matrices.size()),0,0,16};
    const std::uint32_t B=0x7f9460u,H=0x0e000000u,row=H,rec=H+0x80u,list=H+0x100u,node=H+0x140u,obj=H+0x180u,vt=H+0x300u,car=H+0x380u;
    memory.put32(B+0x80u,row);memory.put32(B+0x7660u,car);memory.put32(row+0x58u,rec);memory.put32(rec,0x18u);
    memory.put32(B+0x78u,list);memory.put32(list+0xcu,node);memory.put32(node,obj);memory.put32(node+4u,0u);
    memory.put32(obj,vt);memory.put32(obj+4u,B);memory.put32(obj+8u,0x18u);memory.put32(vt+0x18u,0x507de0u);
    memory.put32(obj+0x20u,0u);memory.put32(obj+0x30u,1u);                                      // no shot pending; the light words to copy (+30 = 1)
    std::vector<std::uint32_t> calls;
    platform::PcRaceContext context{memory,stack,[&](const platform::PcRaceCall& k)->std::uint32_t{
        calls.push_back(k.pc);
        if(k.pc==0x4082b0u)return H+0x200u+(k.args[0]&1u)*0x40u;                                  // 4082B0(work, 0, 0): a light record
        return 0u;},nullptr};
    platform::PcRaceCall k{};k.pc=0x4819c0u;k.ecx=B;std::uint32_t eax{};
    check(platform::race_requests_native(context,k,eax),"4819C0 is a request manager port");
    unsigned light=0;bool forwarded=false;for(auto pc:calls){if(pc==0x4082b0u)++light;if(pc==0x507de0u)forwarded=true;}
    check(!forwarded,"507DE0 is not handed to the service (no translation / traffic fallback)");
    check(light==2u,"the native 507DE0 ran: +30 = 1 copies the two light works (4082B0 twice)");
    check(memory.u32(obj+0x30u)==2u,"507DE0 leaves +30 = 2");
    calls.clear();memory.put32(rec,0x17u);memory.put32(obj+0x30u,1u);
    check(platform::race_requests_native(context,k,eax)&&calls.empty(),"a row record that is not type 0x18: nothing runs");
    memory.put32(rec,0x18u);memory.put32(obj+8u,0x17u);calls.clear();
    check(platform::race_requests_native(context,k,eax)&&calls.empty(),"no request object of type 0x18: nothing runs");
    std::printf("photo request 4819C0: %u checks, %u failures\n",checks,failures);return failures?1:0;
}catch(const std::exception& e){std::fprintf(stderr,"exception: %s\n",e.what());return 2;}}
