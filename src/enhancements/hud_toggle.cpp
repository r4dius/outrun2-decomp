#include "enhancements/hud_toggle.hpp"
#include "enhancements/tweaks.hpp"
#include <algorithm>

namespace outrun::enhancements {
namespace {
struct State {
    bool shown{true},held{},racing{},paused{};
    unsigned level{HudFadeFrames};   // 0 hidden .. HudFadeFrames shown
};
State& state(){static State s;return s;}
bool g_pad=true;
}
void hud_toggle_set_pad(bool enabled){g_pad=enabled;}
void hud_toggle_frame(bool in_race,bool key_held,bool pad_held,bool paused){
    auto& s=state();
    key_held=key_held||(g_pad&&pad_held);
    if(!tweak_on(Tweak::HudToggle)){s=State{};return;}
    // The pause menu (mode 18) is not a new race: a hidden HUD stays hidden once the race
    // resumes (user 2026-10-22). The pause menu itself is drawn at full alpha.
    s.paused=paused&&s.racing;
    if(s.paused){s.held=key_held;return;}
    if(in_race&&!s.racing){s.shown=true;s.level=HudFadeFrames;}   // a new race starts with the HUD
    s.racing=in_race;
    if(in_race&&key_held&&!s.held)s.shown=!s.shown;
    s.held=key_held;
    if(s.shown&&s.level<HudFadeFrames)++s.level;
    else if(!s.shown&&s.level>0u)--s.level;
}
float hud_alpha(){
    const auto& s=state();
    if(!s.racing||s.paused)return 1.0f;
    return float(s.level)/float(HudFadeFrames);
}
std::uint32_t hud_faded_colour(std::uint32_t argb){
    const float a=hud_alpha();
    if(a>=1.0f)return argb;
    const auto alpha=std::uint32_t(std::clamp(float(argb>>24)*a+0.5f,0.0f,255.0f));
    return (alpha<<24)|(argb&0xffffffu);
}
void hud_toggle_display(bool paused){auto& s=state();s.paused=paused&&s.racing;}
void hud_toggle_reset(){state()=State{};g_pad=true;}
}
