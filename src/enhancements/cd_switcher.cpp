#include "enhancements/cd_switcher.hpp"
#include "enhancements/tweaks.hpp"
#include "platform/native_runtime.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <random>

namespace outrun::enhancements {
namespace {
// 5C9AB0: the unlock bit of each track (tracks 0..6 are always available).
constexpr unsigned Unlocks5c9ab0[CdSwitcherTracks]{174,174,174,174,174,174,174,172,173,174,175,176,177,178,179,180,181,182,183,184,185,186,187,188,189,190,191,192};
// OutRun2006Tweaks.ini [CDTracks] names of the 771AD8 tracks 0..27.
constexpr const char* Titles[CdSwitcherTracks]{
    "Splash Wave","Magical Sound Shower","Passing Breeze","Risky Ride","Shiny World","Night Flight","Life was a Bore",
    "Radiation","Night Bird","Splash Wave (1986)","Magical Sound Shower (1986)","Passing Breeze (1986)",
    "Shake the Street (1989)","Rush a Difficulty (1989)","Who are You (1989)","Keep Your Heart (1989)",
    "Splash Wave (EuroMix)","Magical Sound Shower (EuroMix)","Passing Breeze (EuroMix)","Risky Ride (Guitar Mix)",
    "Shake the Street (ARRANGED)","Who are You (ARRANGED)","Rush a Difficulty (ARRANGED)","Keep your Heart (ARRANGED)",
    "Shiny World (Prototype)","Night Flight (Prototype)","Life was a Bore (Instrumental)","Night Flight (Instrumental)"};
// OutRun2006Tweaks' CDSwitcher: 2 seconds, the last 0.75 fading (game frames, 60 a second).
constexpr int TitleFrames=120,TitleFadeFrames=45;
bool g_next_held{},g_prev_held{};
int g_title_frames{},g_title_track{-1};
// cd_switcher_shuffle: one order for the whole run, drawn at the first use.
const int* shuffled_order(){
    static const auto order=[]{
        std::array<int,CdSwitcherTracks> o{};for(int i=0;i<CdSwitcherTracks;++i)o[std::size_t(i)]=i;
        std::mt19937 g{std::random_device{}()};std::shuffle(o.begin(),o.end(),g);return o;
    }();
    return order.data();
}
}
int cd_switcher_step(int current,bool next,const std::function<bool(int)>& unlocked,const int* order){
    const int from=current>=0&&current<CdSwitcherTracks?current:0;
    int at=from;   // the current track's place in the order
    if(order)for(int i=0;i<CdSwitcherTracks;++i)if(order[i]==from){at=i;break;}
    for(int k=1;k<CdSwitcherTracks;++k){
        const int i=(at+(next?k:CdSwitcherTracks-k))%CdSwitcherTracks;
        const int t=order?order[i]:i;
        if(!unlocked||unlocked(t))return t;
    }
    return from;
}
const char* cd_switcher_track_title(int track){return track>=0&&track<CdSwitcherTracks?Titles[track]:nullptr;}
bool cd_switcher_title(std::string& text,std::uint32_t& argb){
    if(g_title_frames<=0||!tweak_on(Tweak::CdSwitcherTitle)||!cd_switcher_track_title(g_title_track))return false;
    char buf[64];std::snprintf(buf,sizeof buf,"#%02d. %s",g_title_track+1,Titles[g_title_track]);text=buf;
    const std::uint32_t alpha=g_title_frames>TitleFadeFrames?0xffu:std::uint32_t(float(g_title_frames)/TitleFadeFrames*255.0f);
    argb=alpha<<24|0xffffffu;
    return true;
}
bool cd_switcher_unlocked(const std::uint8_t* license,std::size_t size,int track){
    if(track<0||track>=CdSwitcherTracks)return false;
    if(track<=6)return true;
    const unsigned bit=Unlocks5c9ab0[unsigned(track)];
    const std::size_t at=0x28+bit/8;   // 4474E0 on 7C23E0
    return license&&at<size&&(license[at]&(1u<<(bit%8)))!=0;
}
CdSwitcherKeys& cd_switcher_keys(){static CdSwitcherKeys k;return k;}
bool parse_cd_switcher_pad(const std::string& name,CdSwitcherPad& pad){
    if(name=="dpad_up"){pad=CdSwitcherPad::DpadUp;return true;}
    if(name=="none"){pad=CdSwitcherPad::None;return true;}
    return false;
}
void cd_switcher_frame(platform::NativeRuntimeContext& c,bool next_held,bool prev_held){
    const bool next=next_held&&!g_next_held,prev=prev_held&&!g_prev_held;
    g_next_held=next_held;g_prev_held=prev_held;
    if(c.mode_state.current!=16u){g_title_frames=0;return;}
    if(g_title_frames>0)--g_title_frames;
    if(!tweak_on(Tweak::CdSwitcher)||(!next&&!prev))return;
    auto& f=c.event_function36;
    const auto& license=f.frontend_profiles.active;
    const int current=std::int8_t(f.music_globals.track_830364);
    const int track=cd_switcher_step(current,next,[&](int t){return cd_switcher_unlocked(license.data(),license.size(),t);},
                                     tweak_on(Tweak::CdSwitcherShuffle)?shuffled_order():nullptr);
    if(track==current)return;
    f.music_globals.track_830364=std::uint8_t(track);                     // 48B1D0
    ++f.music_play_requests;f.music_last_track=std::uint32_t(track);
    if(f.music_play)(void)f.music_play(f.music_user,0u,unsigned(track),1u); // 401000(0, track, 1), as 4868C5
    g_title_track=track;g_title_frames=TitleFrames;
}
}
