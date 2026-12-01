#include "platform/bulk_native.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <vector>
// 42E0D0 (PMT model loader step) register contract of its texture worker 42E8C0.
// Original 42E3F0: `call 0x42e8c0` with EDI = the 448810(id) resource record and no
// stack argument; 42E8C0 reads [edi], [edi+8] and [edi+0x24] (42E8D1..42E8E6).
// The object worker 42E4F0 takes the record on the stack (42E390 push edi) and
// 42E850 / 42E490 take it in EAX (42E3B9 / 42E341 mov eax,edi): those are contrasts.
// Every callee is answered by the external service; nothing inside 42E0D0 is replaced.
namespace pmt_texture_edi {
using namespace outrun::platform;
constexpr std::uint32_t Arena=0x17000000u,Record=Arena+0x100u,Name=Arena+0x800u,Texture=Arena+0x2000u,Sleep=Arena+0xf000u;
unsigned checks{};
void check(bool v,const char* m){++checks;if(!v)throw std::runtime_error(m);}
std::uint32_t bits(float f){std::uint32_t u;std::memcpy(&u,&f,4);return u;}
struct Run {
    std::array<std::uint8_t,0x10000> arena{};
    std::array<std::uint8_t,0x1000> g955{},g95b{},g628{},g771{},iat{};
    std::vector<PcRaceCall> calls;
    unsigned clock_calls{};
    std::uint32_t execute(std::uint32_t state,std::uint32_t kind){
        PcRaceMemory m;
        m.map(Arena,arena.data(),arena.size());m.map(0x955000u,g955.data(),g955.size());m.map(0x95b000u,g95b.data(),g95b.size());
        m.map(0x628000u,g628.data(),g628.size());m.map(0x771000u,g771.data(),g771.size());m.map_const(0x596000u,iat.data(),iat.size());
        m.put32(0x95b224u,state);m.put32(0x95b228u,0x4242u);m.put32(0x955a5cu,0);m.putf(0x628064u,5.0f);
        m.put32(Record+8u,Texture);m.put32(Record+0x30u,kind);
        {std::uint32_t v=Sleep;std::memcpy(iat.data()+0x124,&v,4);}
        outrun::driving::PcMatrixStack matrices{outrun::driving::Bytes(nullptr,0)};
        PcRaceContext c{m,matrices,[&](const PcRaceCall& k)->std::uint32_t{
            calls.push_back(k);
            switch(k.pc){
            case 0x448810u:check(k.argc==1&&k.args[0]==3u,"448810 receives the id");return Record;
            case 0x581000u:return 1u;
            case 0x440d50u:case 0x440d70u:case 0x440d90u:case Sleep:return 0u;
            case 0x449df0u:return bits(clock_calls++<2u?0.0f:1000.0f);   // one slice: start, running, then over
            case 0x42e8c0u:return 1u;    // AL = 1: textures done
            case 0x42e4f0u:return 1u;    // AL = 1: objects done
            case 0x42e850u:return 0u;
            case 0x411a50u:case 0x48bed0u:return 1u;
            default:{char t[96];std::snprintf(t,sizeof t,"unexpected callee %06X",k.pc);throw std::runtime_error(t);}}
        }};
        const BulkEnv env{nullptr,nullptr,nullptr,+[](std::uint32_t){return true;}};   // every callee external
        PcRaceCall k{};k.pc=0x42e0d0u;k.argc=2;k.args[0]=Name;k.args[1]=3u;std::uint32_t eax{};
        check(bulk_native_call(c,env,k,eax),"42E0D0 has a native port");
        return eax;
    }
};
}
int main(){try{
    using namespace pmt_texture_edi;
    for(std::uint32_t kind:{0u,0xau,0xbu}){
        Run r;const std::uint32_t eax=r.execute(6u,kind);
        unsigned texture_steps=0;
        for(const auto& k:r.calls)if(k.pc==0x42e8c0u){++texture_steps;
            check(k.edi==Record,"42E8C0 receives EDI = the resource record (original 42E3F0)");
            check(k.argc==0,"42E8C0 has no stack argument");}
        check(texture_steps>=1u,"state 6 runs the texture worker");
        check(eax==1u,"state 6 returns 1");
        outrun::driving::Bytes a(r.arena.data(),r.arena.size()),g(r.g95b.data(),r.g95b.size());
        check(a.u32(Record-Arena+0x10u)==1u&&a.u32(Record-Arena+0x14u)==7u,"record marked loaded (+10 = 1, +14 = 7)");
        check(g.u32(0x224u)==0u,"loader state back to 0");
        check(a.u32(Record-Arena+8u)==0u,"texture block slot cleared for every kind");
        unsigned rel411=0,rel48b=0;for(const auto& k:r.calls){rel411+=k.pc==0x411a50u;rel48b+=k.pc==0x48bed0u;}
        check(rel411==(kind!=0xau&&kind!=0xbu?1u:0u)&&rel48b==(kind==0xbu?1u:0u),"texture block released by kind (A: none, B: 48BED0, else 411A50)");
    }
    {   // contrast: state 5 keeps the stack (42E4F0) and EAX (42E850) conventions
        Run r;(void)r.execute(5u,0u);
        bool stack=false,eax=false;
        for(const auto& k:r.calls){if(k.pc==0x42e4f0u)stack=k.argc==1&&k.args[0]==Record;if(k.pc==0x42e850u)eax=k.eax==Record;}
        check(stack&&eax,"42E4F0 takes the record on the stack and 42E850 in EAX");
    }
    std::printf("bulk PMT texture EDI: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"bulk PMT texture EDI regression: %s\n",e.what());return 1;}}
