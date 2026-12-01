// Regression: call contract of the native
// 4A7690 towards its three register-argument callees, as the original passes them:
//   4A7A30 mov ebx,82E7F0 / call 4A63C0 (CalcContactMatrix: lea eax,[ebx+10] at 4A63CD)
//   4A7A3A mov eax,ebx    / call 4A65C0 (MaximumVelocityCheck: mov ebx,eax at 4A65C6)
//   4A7A41 mov edi,ebx    / call 4A1140 (CopyCarWork: [esi+4] at 4A114A, [edi+10] at 4A1155), ESI = car
// Every callee is answered by the test's service (service_first): call contract only, no body
// credited. Before the patch 4A63C0 arrives with EBX = 0 and 4A1140 with ESI = EDI = 0.
// CMake (proposal):
//   add_executable(test_bulk_4a7690_registers tests/test_bulk_4a7690_registers.cpp)
//   target_link_libraries(test_bulk_4a7690_registers PRIVATE outrun_native_runtime)
//   add_test(NAME bulk_4a7690_registers COMMAND test_bulk_4a7690_registers)
#include "platform/bulk_native.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <vector>
using namespace outrun::platform;
namespace {
unsigned checks{};
void check(bool v,const char* why){++checks;if(!v)throw std::runtime_error(why);}
}
int main(){try{
    constexpr std::uint32_t Car=0x18000000,Body=0x18100000,Wheels=0x18200000,Work=0x82e7f0,Modes=0x780260,
        Slots=0x841b40,Consts1=0x628254,Consts2=0x62806c,Consts3=0x7162c4;
    for(std::uint32_t restart:{0u,1u}){
        std::vector<std::uint8_t> car(0x1000),body(0x600),wheels(0x100),work(0x640),modes(0x20),slots(0x480);
        std::array<std::uint8_t,4> c1{},c2{},c3{};
        const float one=1.f,speed=60.f;std::memcpy(c2.data(),&one,4);std::memcpy(c3.data(),&speed,4);
        outrun::driving::Bytes cv(car.data(),car.size()),wv(work.data(),work.size());
        cv.put32(0,8u);cv.put32(0x2b4,Body);
        for(unsigned j=0;j<4;++j)wv.put32(0x82ea38-Work+j*4,Wheels+j*0x40);
        PcRaceMemory memory;
        memory.map(Car,car.data(),car.size());memory.map(Body,body.data(),body.size());
        memory.map(Wheels,wheels.data(),wheels.size());memory.map(Work,work.data(),work.size());
        memory.map(Modes,modes.data(),modes.size());memory.map(Slots,slots.data(),slots.size());
        memory.map(Consts1,c1.data(),4);memory.map(Consts2,c2.data(),4);memory.map(Consts3,c3.data(),4);
        outrun::driving::PcMatrixStack matrices{outrun::driving::Bytes(nullptr,0)};
        std::vector<PcRaceCall> seen;
        PcRaceContext c{memory,matrices,[&](const PcRaceCall& k)->std::uint32_t{
            if(k.pc==0x4a63c0||k.pc==0x4a65c0||k.pc==0x4a1140)seen.push_back(k);
            return 0u;}};
        BulkEnv env;env.service_first=[](std::uint32_t pc){return pc!=0x4a7690u;};   // every callee to the service
        PcRaceCall k{};k.pc=0x4a7690;k.ecx=Car;k.eax=0;k.argc=1;k.args[0]=restart;std::uint32_t eax{};
        check(bulk_native_call(c,env,k,eax),"native 4A7690 exists");
        check(seen.size()==3&&seen[0].pc==0x4a63c0&&seen[1].pc==0x4a65c0&&seen[2].pc==0x4a1140,"4A63C0, 4A65C0, 4A1140 in order");
        check(seen[0].ebx==Work,"4A63C0 receives the work block 82E7F0 in EBX");
        check(seen[1].eax==Work,"4A65C0 receives the work block 82E7F0 in EAX");
        check(seen[2].esi==Car,"4A1140 receives the car in ESI");
        check(seen[2].edi==Work,"4A1140 receives the work block 82E7F0 in EDI");
    }
    std::printf("bulk 4A7690 registers: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"bulk 4A7690 registers: %s\n",e.what());return 1;}}
