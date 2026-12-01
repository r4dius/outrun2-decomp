#include "enhancements_switch.hpp"
#include "switch_renderer.hpp"
#include <cstdio>
#include <stdexcept>
using namespace outrun;
void check(bool b,const char* message){if(!b)throw std::runtime_error(message);}
int main(){
    bool docked=false;unsigned handheld=80,dock=100,override=0,gpu=384;
    switch_runtime::SwitchVideoBackend::Hooks hooks;
    hooks.docked=[&]{return docked;};hooks.handheld_scale=&handheld;hooks.docked_scale=&dock;hooks.scale_override=&override;
    hooks.gpu_handheld=&gpu;
    switch_runtime::SwitchVideoBackend backend(hooks);
    switch_runtime::g_render_scale_percent=80;
    check(backend.handheld_gpu_clocks().empty(),"handheld GPU clock is not a menu option");
    check(switch_runtime::configured_handheld_gpu(0)==384,"legacy system-clock setting uses the 384 MHz default");
    check(backend.default_settings()->gpu_handheld_mhz==384,"reset retains the 384 MHz handheld profile");
    check(backend.heights()==std::vector<std::uint32_t>({360,432,504,576,648,720}),"handheld resolution choices");
    check(backend.current().resolution.height==576,"handheld current resolution");
    docked=true;
    check(backend.heights()==std::vector<std::uint32_t>({540,648,756,864,972,1080}),"dock resolution choices refresh");
    check(backend.current().resolution.height==864,"dock current refreshes without stale cached list");
    auto settings=backend.current();settings.resolution.height=972;backend.apply(settings);
    check(dock==90&&handheld==80,"dock resolution edits only dock profile");
    check(backend.default_settings()->resolution.height==1080,"dock reset uses native output");
    docked=false;switch_runtime::g_render_scale_percent=80;
    check(backend.current().resolution.height==576,"undock restores handheld resolution");
    check(backend.default_settings()->resolution.height==720,"handheld reset uses native output");
    settings=backend.current();settings.resolution.height=504;backend.apply(settings);
    check(handheld==70&&dock==90,"handheld resolution edits only handheld profile");
    settings.gpu_handheld_mhz=0;backend.apply(settings);check(gpu==384,"video edits cannot reset the handheld GPU profile");
    std::puts("Switch video: dock/handheld resolution and fixed menu clock profile checks passed");
}
