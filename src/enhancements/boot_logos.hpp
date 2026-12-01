#pragma once
// Port enhancement (not in the PC game): the boot logos skip on a press. The first
// frontend entry ([6319A1] = 1 at boot, 445555) plays the SPLASH (bank 0x47, sprite
// 470000: SEGA, Sumo Digital, Ferrari on a white background) and stage 12 waits for
// its end (428880 == 3) before the title; the PC ignores the buttons meanwhile. Here
// a new press ends the logo on screen and the next one plays normally (each press
// skips one; holding the button does not chain). options.ini skip_logos=1 (default)
// or 0 = the PC's behaviour (tweaks.hpp; the older values button / always read as 1,
// off as 0). No Settings row.
#include "enhancements/config.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace outrun::platform { struct NativeRuntimeContext; }
namespace outrun::enhancements {
// The game host at boot (before the first frontend entry): reads the options.ini
// enhancement keys (tweaks_load) from `options_path`.
void boot_logos_boot(platform::NativeRuntimeContext&,const std::string& options_path);
// Every input sample: `pressed` = buttons newly down this frame (an edge, not held).
// Moves a running splash to its next logo, or ends it after the last.
void boot_logos_frame(platform::NativeRuntimeContext&,std::uint64_t pressed);
// The boot splash is playing (whatever skip_logos): the PC reads no button then, so a press
// made during it must not reach the screen after it (native_frontend_menu_update's A / B queue).
bool boot_splash_on_screen(platform::NativeRuntimeContext&);
// The frames where the splash goes from one logo to the next, from its SPRANI scene
// (the top-level layers of the root component, int16 first frame at +0, last at +2,
// visible with flag 2 at +0x48): the frames where layers end before the splash does
// (a layer running to the end is the background or an overlay), within 30 frames
// merged. ani_SPRANI_SPLASH_CVT: 264 (SEGA -> Sumo) and 528 (Sumo -> Ferrari), of 792.
// `animation` = the bank image at PcSpraniAnimationBase(bank); empty when unreadable.
std::vector<float> splash_logo_ends(const std::vector<std::uint8_t>& animation,std::uint32_t token);
#if !OR2_ENHANCEMENTS
// The original game: options.ini is not read and the logos ignore the buttons.
inline void boot_logos_boot(platform::NativeRuntimeContext&,const std::string&){}
inline void boot_logos_frame(platform::NativeRuntimeContext&,std::uint64_t){}
inline std::vector<float> splash_logo_ends(const std::vector<std::uint8_t>&,std::uint32_t){return {};}
#endif
}
#if !OR2_ENHANCEMENTS
#include "platform/native_runtime.hpp"
namespace outrun::enhancements {
// Not an enhancement: the press the PC never reads during the splash stays unread (the A / B
// queue of native_frontend_menu_update), as in boot_logos.cpp.
inline bool boot_splash_on_screen(platform::NativeRuntimeContext& c){
    auto& f=c.event_function36;
    if(!f.global_mode_6319a1)return false;
    const auto* sprite=f.frontend_sprites.get_mutable(f.loader_stage12_state.optional_resource_631b38);
    return sprite&&sprite->allocated&&sprite->token==0x470000u&&sprite->status==1u;
}
}
#endif
