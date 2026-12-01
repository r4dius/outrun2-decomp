#pragma once
// Port enhancement hud_toggle (tweaks.hpp, not in the PC game): during a race (mode 16) a
// press of the HUD key (F10, as OutRun2006Tweaks v0.6.1's HudToggle; pad: D-pad left)
// hides the whole 2D layer of the race, or shows it again, with a 0.3 s alpha fade.
// OutRun2006Tweaks flips the HUD's own display flag [8447F8] (NaviPub_Disp 4BEB00) at once;
// here the 2D flush (42D710) scales the alpha of each record instead, so the HUD keeps
// running and every part of it (NAVI, banners, text) fades together. The depth-tested 3D
// sprites (course objects, flags 0x100000 / 0x200000) are not part of the HUD and stay.
// The HUD shows again at every new race (not after the pause). hud_toggle=0: no key, the PC's HUD.
#include "enhancements/config.hpp"
#include <cstdint>

namespace outrun::enhancements {
constexpr unsigned HudFadeFrames=18;   // 0.3 s at the game's 60 Hz
#if OR2_ENHANCEMENTS
// Once per game frame: whether a race is running, and whether the HUD key / pad button is held;
// paused: the race's pause menu (mode 18), which keeps the race's choice.
void hud_toggle_frame(bool in_race,bool key_held,bool pad_held=false,bool paused=false);
// Before each displayed frame: whether the pause menu (mode 18) is up now. The frame that leaves
// the pause draws the race HUD after the input sample saw mode 18: it keeps the race's alpha.
void hud_toggle_display(bool paused);
// The pad button (D-pad left: the race steers with the stick only) counts unless the platform
// gives it another role.
void hud_toggle_set_pad(bool enabled);
// The HUD's alpha: 1 outside a race and when shown, 0 when hidden, in between while fading.
float hud_alpha();
// A D3D colour (alpha in bits 24..31) with its alpha scaled by hud_alpha().
std::uint32_t hud_faded_colour(std::uint32_t argb);
void hud_toggle_reset();   // shown, no key held (tests)
#else
// The original game: the HUD is always drawn as the PC draws it.
inline void hud_toggle_frame(bool,bool,bool=false,bool=false){}
inline void hud_toggle_set_pad(bool){}
inline void hud_toggle_display(bool){}
inline float hud_alpha(){return 1.0f;}
inline std::uint32_t hud_faded_colour(std::uint32_t argb){return argb;}
inline void hud_toggle_reset(){}
#endif
}
