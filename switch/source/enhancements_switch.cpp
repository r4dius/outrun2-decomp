#include "enhancements_switch.hpp"
#include "switch_renderer.hpp"
#include <algorithm>

namespace outrun::switch_runtime {
namespace en=outrun::enhancements;
unsigned SwitchVideoBackend::frame_height()const{
    return hooks_.docked&&hooks_.docked()?1080u:720u;
}
std::vector<std::uint32_t> SwitchVideoBackend::heights()const{
    std::vector<std::uint32_t> list;
    for(unsigned p=50u;p<=100u;p+=10u)list.push_back(frame_height()*p/100u);   // 50..100% of the current output mode
    return list;
}
std::vector<en::Antialiasing> SwitchVideoBackend::antialiasing_modes()const{
    std::vector<en::Antialiasing> modes{en::Antialiasing::Off};
    if(!hooks_.fxaa_ready||hooks_.fxaa_ready())modes.push_back(en::Antialiasing::Fxaa);
    // Off or FXAA only (user, 2026-12-01): MSAA is too heavy on the console (MSAA 4x was dropped 2026-10-09).
    return modes;
}
std::vector<std::uint32_t> SwitchVideoBackend::handheld_gpu_clocks()const{
    return {}; // The handheld clock is a platform profile, not a gameplay option.
}
en::VideoSettings SwitchVideoBackend::current()const{
    en::VideoSettings s;s.widescreen=g_widescreen;s.wide=g_wide_aspect;
    // Keep current() allocation-free, with the same nearest 10% step as heights().
    const unsigned percent=((std::clamp(g_render_scale_percent,50u,100u)+4u)/10u)*10u;
    s.resolution=en::resolution_at(frame_height()*percent/100u,g_widescreen);
    s.antialiasing=g_aa_mode<AaModeCount?en::Antialiasing(g_aa_mode):en::Antialiasing::Off;   // 0 off, 1/2 MSAA 2x/4x, 3 FXAA
    s.gpu_handheld_mhz=hooks_.gpu_handheld?configured_handheld_gpu(*hooks_.gpu_handheld):DefaultHandheldGpuMhz;
    return s;
}
std::optional<en::VideoSettings> SwitchVideoBackend::default_settings()const{
    // 16:9, 100% of the current output, FXAA, 384 MHz handheld profile (user defaults, 2026-12-01).
    en::VideoSettings s;s.widescreen=true;s.resolution=en::resolution_at(frame_height(),true);
    s.antialiasing=en::Antialiasing::Fxaa;
    s.gpu_handheld_mhz=DefaultHandheldGpuMhz;
    return s;
}
void SwitchVideoBackend::apply(const en::VideoSettings& s){
    g_widescreen=s.widescreen;g_wide_aspect=s.wide;
    const unsigned percent=std::clamp((s.resolution.height*100u+frame_height()/2u)/frame_height(),50u,100u);
    const bool docked=hooks_.docked&&hooks_.docked();
    if(unsigned* scale=docked?hooks_.docked_scale:hooks_.handheld_scale)*scale=percent;
    if(hooks_.scale_override)*hooks_.scale_override=0u;
    g_render_scale_percent=percent;
    g_aa_mode=unsigned(s.antialiasing);
    if(!hooks_.options_path.empty()){
        std::vector<std::pair<std::string,std::string>> keys{{"widescreen",s.widescreen?"1":"0"},{"aspect",en::aspect_label(s)},
            {"antialiasing",en::antialiasing_key(s.antialiasing)},
            {docked?"docked_scale":"handheld_scale",std::to_string(percent)}};
        en::write_options(hooks_.options_path,keys);
    }
}
}
