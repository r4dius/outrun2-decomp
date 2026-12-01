#include "enhancements/vibration.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/video.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace outrun::enhancements {
namespace {
VibrationOutput g_output;
HdVibrationOutput g_hd_output;
std::function<bool()> g_hd_present;
float g_low{},g_high{};   // the last values sent
VibrationCue g_cue{};     // and their cue (HD frames only)
unsigned g_since{};       // calls since the last send
bool g_running{};         // the motors may be on
unsigned g_idle{};        // host frames since the game's last vibration_set
unsigned g_pulse{};       // frames left of the VIBRATION On pulse
unsigned g_ticks{};       // vibration_tick calls (OR2_VIB_TRACE)
bool hd_active(){return hd_vibration_supported();}
void send(float low,float high,VibrationCue cue){
    g_low=low;g_high=high;g_cue=cue;g_since=0;g_running=low>0.f||high>0.f;
    // Port diagnostic: OR2_VIB_TRACE, each change sent to the motors.
    if(static const bool trace=std::getenv("OR2_VIB_TRACE")!=nullptr;trace){static unsigned n=0;
        std::fprintf(stderr,"[vib] %u tick %u idle %u low %.2f high %.2f cue %u\n",++n,g_ticks,g_idle,low,high,unsigned(cue));}
    if(hd_active())g_hd_output(hd_vibration_frames(low,high,cue));
    else if(g_output)g_output(low,high);
}
// The two bands' frequency factors per cue: {low band, high band}.
struct CueShape { float low,high; };
CueShape cue_shape(VibrationCue c){
    switch(c){
    case VibrationCue::Engine:return {1.1f,1.f};
    case VibrationCue::Rough:return {0.8f,1.3f};     // gravel, sand: a coarser grain
    case VibrationCue::Bump:return {0.6f,0.8f};      // a deep thud
    case VibrationCue::Impact:return {0.5f,0.7f};    // crashes and walls: the deepest
    case VibrationCue::Contact:return {0.9f,1.5f};   // scraping a wall or a car
    case VibrationCue::Gear:return {1.25f,1.1f};     // a short click
    case VibrationCue::Drift:return {1.f,1.35f};
    default:return {1.f,1.f};
    }
}
// One side: `main` on the side's own band, a share of it on the other; the frequencies rise
// with the intensity (x0.85 at rest .. x1.15 at full), clamped to the HD Rumble bands.
HdVibrationFrame side_frame(float main,bool low_side,CueShape s){
    constexpr float Share=0.4f;
    const float pitch=0.85f+0.3f*main;
    HdVibrationFrame f;
    f.amp_low=low_side?main:main*Share;
    f.amp_high=low_side?main*Share:main;
    f.freq_low=main>0.f?std::clamp(HdVibrationLowHz*s.low*pitch,41.f,626.f):HdVibrationLowHz;
    f.freq_high=main>0.f?std::clamp(HdVibrationHighHz*s.high*pitch,82.f,1252.f):HdVibrationHighHz;
    return f;
}
}
HdVibration hd_vibration_frames(float low,float high,VibrationCue cue){
    low=std::clamp(low,0.f,1.f);high=std::clamp(high,0.f,1.f);
    const auto s=cue_shape(cue);
    return {side_frame(low,true,s),side_frame(high,false,s),cue};
}
TriggerRumble hd_trigger_rumble(const HdVibration& v){
    const float low=std::clamp(v.left.amp_low,0.f,1.f),high=std::clamp(v.right.amp_high,0.f,1.f);
    switch(v.cue){
    case VibrationCue::Impact:{const float m=std::max(low,high);return {m,m};}
    case VibrationCue::Bump:return {low*0.6f,low*0.6f};
    case VibrationCue::Rough:return {low*0.4f,std::min(1.f,high+low*0.5f)};
    case VibrationCue::Contact:{const float m=0.5f*std::max(low,high);return {m,m};}
    case VibrationCue::Gear:return {0.f,std::max(low,0.4f)};
    case VibrationCue::Drift:return {low*0.5f,0.f};
    default:return {};
    }
}
void set_vibration_output(VibrationOutput out){
    if(g_output&&g_running)g_output(0.f,0.f);
    g_output=std::move(out);g_running=false;g_low=g_high=0.f;g_since=0;
}
void set_hd_vibration_output(HdVibrationOutput out,std::function<bool()> present){
    if(g_hd_output&&g_running)g_hd_output(hd_vibration_frames(0.f,0.f,VibrationCue::None));
    g_hd_output=std::move(out);g_hd_present=std::move(present);g_running=false;g_low=g_high=0.f;g_since=0;
}
bool hd_vibration_supported(){return g_hd_output&&(!g_hd_present||g_hd_present());}
bool vibration_row_available(){return bool(g_output)||bool(g_hd_output);}
std::vector<std::string> vibration_choices(int& index){
    index=tweak_on(Tweak::Vibration)?1:0;
    return {"Off","On"};
}
bool vibration_step(bool next){
    int index{};const int n=int(vibration_choices(index).size());
    const int to=index+(next?1:-1);if(to<0||to>=n)return false;
    vibration_stop();
    set_tweak(Tweak::Vibration,to!=0);
    if(to)vibration_pulse();   // On: felt at once
    const auto& path=tweaks_options_path();
    if(!path.empty())write_options(path,{{tweak_key(Tweak::Vibration),to?"1":"0"}});
    return true;
}
void vibration_set(float low,float high,VibrationCue cue){
    if(!tweak_on(Tweak::Vibration)){vibration_stop();return;}
    const float scale=float(tweak_vibration_strength())/100.f;
    low=std::clamp(low,0.f,1.f)*scale;high=std::clamp(high,0.f,1.f)*scale;
    if(!hd_active())cue=VibrationCue::None;   // the motor pads: the speeds alone
    ++g_since;g_idle=0;g_pulse=0;
    if(low!=g_low||high!=g_high||cue!=g_cue||(g_running&&g_since>=VibrationRefreshCalls))send(low,high,cue);
}
void vibration_stop(){if(g_running||g_low>0.f||g_high>0.f)send(0.f,0.f,VibrationCue::None);}
void vibration_tick(bool racing){
    ++g_ticks;
    if(g_pulse){if(--g_pulse==0u)vibration_stop();return;}
    if(g_idle<VibrationIdleTicks)++g_idle;
    if(!racing||g_idle>=VibrationIdleTicks)vibration_stop();
}
void vibration_pulse(){
    if(!tweak_on(Tweak::Vibration)||!vibration_row_available())return;
    const float v=0.7f*float(tweak_vibration_strength())/100.f;
    send(v,v,hd_active()?VibrationCue::Bump:VibrationCue::None);g_pulse=VibrationPulseTicks;
}
}
