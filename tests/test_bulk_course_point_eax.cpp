#include "platform/bulk_native.hpp"
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <vector>
// 456290 raw return contract. Original: test eax / call 44BEA0|44BEC0 / push eax /
// call 409F90 / push esi / push esi / call 40A7D0 / add esp,8 / jmp 40A010. 40A7D0
// returns D3DXVec3TransformCoord's result (pOut) in EAX and 40A010 (dec / sub / ret)
// never writes EAX, so 456290 returns 40A7D0's EAX. Each callee is external here;
// 40A010 is answered with its incoming EAX, as its body leaves it.
using namespace outrun::platform;
static unsigned checks{};
static void check(bool v,const char* m){++checks;if(!v)throw std::runtime_error(m);}
int main(){try{
    const auto regs=bulk_native_reg_list();bool esi=false;for(auto p:regs)esi|=p==0x456290u;
    check(esi,"456290 declares its ESI point argument");
    check(!bulk_native_void(0x456290u),"456290 is not declared void: its EAX is compared");
    for(std::uint32_t flag:{0u,1u,0x80000000u})for(std::uint32_t point:{0x0efa1230u,0x7d2e00u}){
        std::vector<PcRaceCall> calls;
        PcRaceMemory m;outrun::driving::PcMatrixStack matrices{outrun::driving::Bytes(nullptr,0)};
        const std::uint32_t transformed=point^0x00a5a500u;   // a distinct 40A7D0 result
        PcRaceContext c{m,matrices,[&](const PcRaceCall& k)->std::uint32_t{
            calls.push_back(k);
            switch(k.pc){
            case 0x44bea0u:return 0x7d2da0u;
            case 0x44bec0u:return 0x7d3190u;
            case 0x409f90u:return 0x11u;
            case 0x40a7d0u:return transformed;
            case 0x40a010u:return k.eax;
            default:throw std::runtime_error("unexpected callee");}
        }};
        const BulkEnv env{nullptr,nullptr,nullptr,+[](std::uint32_t){return true;}};
        PcRaceCall k{};k.pc=0x456290u;k.eax=flag;k.esi=point;std::uint32_t eax{};
        check(bulk_native_call(c,env,k,eax),"456290 has a native port");
        check(calls.size()==4u,"four callees");
        check(calls[0].pc==(flag?0x44bec0u:0x44bea0u),"matrix chosen by EAX");
        check(calls[1].pc==0x409f90u&&calls[1].argc==1&&calls[1].args[0]==(flag?0x7d3190u:0x7d2da0u),"409F90 pushes the chosen matrix");
        check(calls[2].pc==0x40a7d0u&&calls[2].argc==2&&calls[2].args[0]==point&&calls[2].args[1]==point,"40A7D0(p, p)");
        check(calls[3].pc==0x40a010u&&calls[3].argc==0,"40A010 tail");
        check(eax==transformed,"EAX = 40A7D0's result, unchanged by 40A010");
    }
    std::printf("bulk course point EAX: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"bulk course point EAX regression: %s\n",e.what());return 1;}}
