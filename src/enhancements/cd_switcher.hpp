#pragma once
// Port enhancement cd_switcher (tweaks.hpp, not in the PC game): during a race (mode 16) a key
// steps the music to the next / previous of the game's 28 tracks that the active license has:
// tracks 0..6 always, the others by their 5C9AB0 bit in 7C23E0, as the music menu (4C9C20)
// offers them. The track goes to [830364] (48B1D0) and restarts as the race start plays it
// (4868C5: 401000(0, track, 1)); WAV replacements (music_wav) apply to it.
//   cd_switcher=1         on (default); 0 = the race keeps its track, as the PC
//   cd_switcher_next_key / _prev_key   keyboard: x / z (OutRun2006Tweaks' defaults)
//   cd_switcher_pad       dpad_up (D-pad up the next track, down the previous one), or none
//   cd_switcher_title=1   the new track's "#14. Rush a Difficulty (1989)" for 2 seconds (OutRun2006Tweaks'
//                         SwitcherDisplayTitle: font 2, scale 0.3 x 0.5 at 375, 450, fading over the last 0.75 s)
//   cd_switcher_shuffle=0 1: the tracks in an order shuffled at each launch (SwitcherShuffleTracks)
// A key the game's keyboard mapping (Options > Controls) uses in the race keeps its action.
#include "enhancements/config.hpp"
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <string>

namespace outrun::platform { struct NativeRuntimeContext; }
namespace outrun::enhancements {
// Key names (cd_switcher_next_key / _prev_key): a..z, 0..9, f1..f12, tab, space, backspace; "none". The scan codes.
inline bool parse_key_name(const std::string& name,std::uint8_t& dik){
    static constexpr const char* Rows[3]{"qwertyuiop","asdfghjkl","zxcvbnm"};   // their scan codes start at 10 / 1E / 2C
    static constexpr std::uint8_t First[3]{0x10,0x1e,0x2c};
    if(name=="none"){dik=0;return true;}
    if(name.size()==1){
        const char ch=name[0];
        if(ch>='1'&&ch<='9'){dik=std::uint8_t(0x02+(ch-'1'));return true;}
        if(ch=='0'){dik=0x0b;return true;}
        for(int r=0;r<3;++r)for(int k=0;Rows[r][k];++k)if(Rows[r][k]==ch){dik=std::uint8_t(First[r]+k);return true;}
        return false;
    }
    if(name.size()>=2&&name[0]=='f'){const int n=std::atoi(name.c_str()+1);
        if(n>=1&&n<=10&&name==("f"+std::to_string(n))){dik=std::uint8_t(0x3b+n-1);return true;}
        if(name=="f11"){dik=0x57;return true;}if(name=="f12"){dik=0x58;return true;}return false;}
    if(name=="tab"){dik=0x0f;return true;}if(name=="space"){dik=0x39;return true;}if(name=="backspace"){dik=0x0e;return true;}
    return false;
}
constexpr int CdSwitcherTracks=28;
enum class CdSwitcherPad : std::uint8_t { None, DpadUp };
struct CdSwitcherKeys { std::uint8_t next{0x2d},prev{0x2c};CdSwitcherPad pad{CdSwitcherPad::DpadUp}; };
#if OR2_ENHANCEMENTS
// The next / previous unlocked track from `current` (wrapping) in `order` (the album's when empty);
// `current` when none other is.
int cd_switcher_step(int current,bool next,const std::function<bool(int)>& unlocked,const int* order=nullptr);
// The title shown for a track (OutRun2006Tweaks' CDTracks names).
const char* cd_switcher_track_title(int track);
// The title being shown: its text and ARGB colour (the alpha fades); false when none is.
bool cd_switcher_title(std::string& text,std::uint32_t& argb);
// The 5C9AB0 unlock test on a license (7C23E0 bytes).
bool cd_switcher_unlocked(const std::uint8_t* license,std::size_t size,int track);
CdSwitcherKeys& cd_switcher_keys();
bool parse_cd_switcher_pad(const std::string&,CdSwitcherPad&);
// Once per game frame in a race: the next / previous inputs held now (edges taken here).
void cd_switcher_frame(platform::NativeRuntimeContext&,bool next_held,bool prev_held);
#else
// The original game: the race keeps its track.
inline CdSwitcherKeys& cd_switcher_keys(){static CdSwitcherKeys k{0,0,CdSwitcherPad::None};return k;}
inline void cd_switcher_frame(platform::NativeRuntimeContext&,bool,bool){}
inline bool cd_switcher_title(std::string&,std::uint32_t&){return false;}
#endif
}
