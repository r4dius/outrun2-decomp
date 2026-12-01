// 4BEA70 (result scene, kind 4 via 4BEAD0): each accepted rival's marker 4BBC70 receives the
// rival car in EDI, as the original loads it at 4BEA80 (mov edi,[ebx]) before the call at 4BEAAF.
// 4BA0E0 / 4BBC70 are answered by the test's service (call contract only, no draw).
#include "platform/bulk_native.hpp"
#include <array>
#include <cstdio>
#include <stdexcept>
#include <vector>
using namespace outrun::platform;
namespace {
unsigned checks{};
void check(bool v,const char* why){++checks;if(!v)throw std::runtime_error(why);}
}
int main(){try{
    constexpr std::uint32_t Table=0x799d00,Modes=0x79fb40,Cars=0x18000000,Player=0x18100000;
    for(unsigned pattern=0;pattern<32;++pattern){
        std::array<std::uint8_t,0x200> table{};std::array<std::uint8_t,0x20> modes{};std::array<std::uint8_t,5*0x400> cars{};
        outrun::driving::Bytes t(table.data(),table.size()),md(modes.data(),modes.size()),cv(cars.data(),cars.size());
        for(unsigned i=0;i<5;++i){
            t.put32(0x54+i*0x3c,Cars+i*0x400);
            md.put8(0x11+i,std::uint8_t((pattern>>i)&1?0x06:0x01));     // low bits 2: tracked, 1: not
            cv.put8(i*0x400+0x10,std::uint8_t(i*2));                     // level 0,2,4,6,8 -> min(level,3)
        }
        PcRaceMemory memory;memory.map(Table,table.data(),table.size());memory.map(Modes,modes.data(),modes.size());
        memory.map(Cars,cars.data(),cars.size());
        outrun::driving::PcMatrixStack matrices{outrun::driving::Bytes(nullptr,0)};
        std::vector<PcRaceCall> markers;unsigned sights=0;
        PcRaceContext c{memory,matrices,[&](const PcRaceCall& k)->std::uint32_t{
            if(k.pc==0x4ba0e0){++sights;return 1u;}
            if(k.pc==0x4bbc70){markers.push_back(k);return 0x55u;}
            throw std::runtime_error("unexpected callee");}};
        BulkEnv env;env.service_first=[](std::uint32_t pc){return pc==0x4ba0e0u||pc==0x4bbc70u;};
        PcRaceCall k{};k.pc=0x4bea70;k.argc=1;k.args[0]=Player;std::uint32_t eax{};
        check(bulk_native_call(c,env,k,eax),"native 4BEA70 exists");
        unsigned expected=0;
        for(unsigned i=0;i<5;++i)if((pattern>>i)&1){
            check(expected<markers.size(),"one marker per accepted rival");
            const auto& m=markers[expected++];
            check(m.edi==Cars+i*0x400,"4BBC70 receives the rival car in EDI");
            check(m.argc==2&&m.args[0]==Player&&m.args[1]==(i*2<3?i*2:3u),"4BBC70(player, min(level,3))");
        }
        check(markers.size()==expected&&sights==expected,"only mode-2 rivals are tested and marked");
        // A later untracked car overwrites AL with its mode byte, so EAX is the last marker's
        // result only when the fifth car is itself marked.
        if((pattern>>4)&1u)check(eax==0x55u,"EAX is the last 4BBC70 result");
    }
    std::printf("bulk rival markers: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"bulk rival markers: %s\n",e.what());return 1;}}
