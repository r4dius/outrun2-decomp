#include "platform/pc_render_light_native.hpp"
#include "platform/structural_cpu_trials.hpp"
#include <cstdio>
#include <cstring>
#include <stdexcept>
using namespace outrun::platform;
int main(){try{
    if(pc_render_light_native_supported())return 77;
    const std::array<float,16> inverse{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    const std::array<float,3> direction{.5f,-.75f,.5f},sentinel{31.f,-27.f,11.f};auto output=sentinel;
    if(pc_render_light_native(direction,inverse,output)||std::memcmp(output.data(),sentinel.data(),12))throw std::runtime_error("Unsupported port changed caller output");
    g_render_light_native=true;auto report=pc_render_light_native_report();
    if(report.find("supported=0 requested=1 enabled=0")==std::string::npos)throw std::runtime_error("Requested unsupported path was reported as execution");
    const auto& stats=pc_render_light_native_stats();
    if(stats.flushes||stats.attempts||stats.accepted||stats.fallbacks)throw std::runtime_error("Unsupported path recorded native work");
    pc_render_light_native_observe(false,17,13,4);
    if(stats.unavailable_flushes!=1||stats.flushes||stats.attempts||stats.accepted||stats.fallbacks)throw std::runtime_error("Unavailable Flush was counted as native work");
    g_render_light_native=false;
    if(pc_render_light_native_report().find("supported=0 requested=0 enabled=0")==std::string::npos)throw std::runtime_error("Disabled report wrong");
    std::puts("Native render light: unsupported-port output/state/report fallback PASS");return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
