// Regression: the signed-in mode 33 init 49D4A0 writes its ranking row 83691C..836953 (4B99D0 car first,
// then 48B140, the score, flags, goal, course, mode and the 493C10 row id at 836950) before 493DB0 /
// 466DD0 / 467A50 / 494140. The race-end memory must map that .bss row, else the native init faults
// ("PC address 0x83691c is not mapped", observed in an online host run) and the ghost / ranking upload
// never starts. The row must also keep its bytes from one race-end call to the next, as .bss does.
#include "platform/native_runtime.hpp"
#include "platform/race_end_runtime.hpp"
#include "system/exe_image.hpp"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <vector>
using namespace outrun; using namespace outrun::platform;
static unsigned checks;
static void need(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
int main(int argc,char** argv){try{
    const char* exe=argc>1?argv[1]:std::getenv("OR2_EXE");
    if(!exe||!*exe){std::cout<<"mode33_ranking_row: OR2_EXE not set, skipped\n";return 0;}
    std::ifstream f(exe,std::ios::binary);std::vector<unsigned char> pe(std::istreambuf_iterator<char>(f),{}),image;std::string error;
    need(exe_image_map_pe(pe,image,&error)&&exe_image_verify(image,&error),"owned image verified");exe_image_install(std::move(image));
    auto context=std::make_unique<NativeRuntimeContext>();auto& c=*context;
    bool ran=native_race_end_context_run(c,[&](PcRaceContext& ctx){
        need(ctx.m.mapped(0x83691cu,0x38u),"ranking row 83691C..836953 mapped in the race-end memory");
        ctx.m.put32(0x83691cu,0x12345678u);ctx.m.put32(0x836950u,0x2du);});
    need(ran,"race-end context ran");
    ran=native_race_end_context_run(c,[&](PcRaceContext& ctx){
        need(ctx.m.u32(0x83691cu)==0x12345678u&&ctx.m.u32(0x836950u)==0x2du,"ranking row kept between race-end calls");});
    need(ran,"second race-end context ran");
    std::cout<<"mode33_ranking_row: "<<checks<<" checks passed\n";return 0;
}catch(const std::exception& x){std::cerr<<"mode33_ranking_row: FAILED: "<<x.what()<<" ("<<checks<<" checks)\n";return 1;}}
