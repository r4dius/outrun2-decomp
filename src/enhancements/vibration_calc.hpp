#pragma once
// Port enhancement vibration (tweaks.hpp): the pad motors of the Xbox OutRun 2006: Coast 2 Coast
// (CalcVibrationValues, Xbox 0x114C60, run before GamePlCar_Ctrl 4A8330 each frame), which the PC
// build left out. C++ of that Xbox function, bit-exact with it (motors, car +8 bits and both
// counters over 2 million random frames against the Xbox code) and adapted from OutRun2006Tweaks
// v0.6.1 (commit 08e5efb, the last MIT release, https://github.com/emoose/OutRun2006Tweaks,
// Copyright (c) 2023 emoose, MIT licence: see THIRD_PARTY_NOTICES.md), whose Vibration hook
// carries it as x86 assembly. Fed through vibration_set (vibration.hpp).
#include "enhancements/config.hpp"
#include "enhancements/vibration.hpp"
#include <cstddef>
#include <cstdint>
#include <functional>

namespace outrun::enhancements {
// What the calculation reads and writes besides the player car work (event 8, +0..+DD8).
struct VibrationGame {
    std::uint8_t* car{};std::size_t car_size{};
    std::function<std::uint32_t()> stage_unique;                       // 44DC50(450380(8))
    std::function<bool(std::uint32_t event,float& speed)> event_speed;  // [799B38 + event * 3C] +1C4
};
// Kept between frames (the Xbox globals next to the function).
struct VibrationCalcState {
    float left{},right{};               // the last motor values (0..0.75 / 0..0.5)
    std::int32_t slow_frames{};         // frames under 0.01 speed (the motors stop after 600)
    std::uint32_t hold{};               // frames the left motor keeps a higher value
    VibrationCue cue{};                 // what set the held left value
};
// cue: the branch that set the values (for the HD frames; the motors do not depend on it).
struct VibrationMotors { float left{},right{};VibrationCue cue{}; };
// One frame: the motors (large / small, 0..1). Updates the car work's +8 bits as the Xbox does
// (0x100 from +4 bit 31 while set; 0x140 cleared at a standstill).
VibrationMotors vibration_calc(VibrationCalcState&,const VibrationGame&);
// The surface factor of a wheel's ground type (Xbox 0x1149C0): `rough` gets bit 0 for the three
// stages whose type-2 ground shakes.
float vibration_surface(std::uint32_t ground,std::uint32_t car_5c,std::uint32_t stage_unique,std::uint32_t& rough);
// The game hook (GamePlCar_Ctrl 4A8330, before the original as the Xbox build): one frame on the
// kept state, the motors to vibration_set. Nothing when the vibration key is 0.
void vibration_game_frame(const VibrationGame&);
#if !OR2_ENHANCEMENTS
inline VibrationMotors vibration_calc(VibrationCalcState&,const VibrationGame&){return {};}
inline float vibration_surface(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t&){return 0.0f;}
inline void vibration_game_frame(const VibrationGame&){}
#endif
}
