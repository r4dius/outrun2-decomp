#pragma once
// Port enhancement (the PC game never drives a pad's motors): controller vibration.
//   vibration=1             on (default); 0 = no vibration, as the PC
//   vibration_strength=100  percent of the motors' speed, 0..100
// Pads with actuators (Switch HD Rumble, DualSense) get two frequency bands per side shaped by
// what shakes the car instead of the two motor speeds, whenever the platform registers them.
// The game side calls vibration_set each frame it drives the motors; each platform registers
// its pad's motors once (set_vibration_output) and stops them at exit. Keys read with the
// tweaks (tweaks_load).
#include "enhancements/config.hpp"
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace outrun::enhancements {
// low: the large, low-frequency motor; high: the small one; both 0..1.
using VibrationOutput=std::function<void(float low,float high)>;
void set_vibration_output(VibrationOutput);
// What drives the motors this frame (vibration_calc), which shapes the HD bands.
enum class VibrationCue : std::uint8_t { None, Surface, Engine, Rough, Bump, Impact, Contact, Gear, Drift };
// One actuator's frame: two bands, amplitudes 0..1, frequencies in Hz (the Switch's
// HidVibrationValue layout).
struct HdVibrationFrame { float amp_low{},freq_low{},amp_high{},freq_high{}; };
// left: the large motor's side, right: the small motor's.
struct HdVibration { HdVibrationFrame left,right;VibrationCue cue{}; };
constexpr float HdVibrationLowHz=160.f,HdVibrationHighHz=320.f;
// The HD frames of the two motor values (0..1) and their cue: the large motor is mostly the low
// band on the left actuator, the small one mostly the high band on the right; the frequencies
// rise with the intensity and move with the cue (lower thuds for impacts and bumps, a higher
// grain for rough ground and scrapes). Pure; zero motors give zero amplitudes at the bases.
HdVibration hd_vibration_frames(float low,float high,VibrationCue cue);
// Impulse triggers (Xbox One / Series pads, 0..1 each) from the HD frames: impacts and bumps
// in both triggers, gravel and gear changes in the right (accelerator) one, drifts in the left
// (brake) one; the surface hum and the engine stay in the motors (0).
struct TriggerRumble { float left{},right{}; };
TriggerRumble hd_trigger_rumble(const HdVibration&);
// Pads with actuators register this beside set_vibration_output; it then gets the frames
// instead of the motor speeds.
// `present` (optional): whether such a pad is connected now (PC DualSense); without it the
// platform's pads always have actuators (Switch).
using HdVibrationOutput=std::function<void(const HdVibration&)>;
void set_hd_vibration_output(HdVibrationOutput,std::function<bool()> present={});
bool hd_vibration_supported();
// VIBRATION in Options > Settings: Off / On (vibration=0 / 1; On is HD on a pad with
// actuators). The row is there once a platform registered its pad output; a change is saved
// to options.ini.
bool vibration_row_available();
std::vector<std::string> vibration_choices(int& index);
bool vibration_step(bool next);   // false at either end (no wrap)
// Scaled by vibration_strength; sent when it changes and at least every RefreshCalls calls
// (pads drop a request after a while), nothing when the key is 0.
void vibration_set(float low,float high,VibrationCue cue=VibrationCue::None);
// Motors off now (pause, menus, focus lost, exit); the next vibration_set starts them again.
void vibration_stop();
constexpr unsigned VibrationRefreshCalls=30;
// Once per host frame (game_host): `racing` = the race is driving (mode 16). Outside it, or when
// the game sent nothing for VibrationIdleTicks frames (the pause, the race end: the car code no
// longer runs), the motors stop; the race's next vibration_set starts them again where they
// are. Also ends the VIBRATION On pulse.
void vibration_tick(bool racing);
constexpr unsigned VibrationIdleTicks=4;
// VIBRATION turned On: a short bump (VibrationPulseTicks frames at 0.7) so the player feels it.
void vibration_pulse();
constexpr unsigned VibrationPulseTicks=15;
#if !OR2_ENHANCEMENTS
// The original game: no vibration.
inline void set_vibration_output(VibrationOutput){}
inline HdVibration hd_vibration_frames(float,float,VibrationCue){return {};}
inline TriggerRumble hd_trigger_rumble(const HdVibration&){return {};}
inline void set_hd_vibration_output(HdVibrationOutput,std::function<bool()>){}
inline bool hd_vibration_supported(){return false;}
inline bool vibration_row_available(){return false;}
inline std::vector<std::string> vibration_choices(int& index){index=0;return {};}
inline bool vibration_step(bool){return false;}
inline void vibration_set(float,float,VibrationCue){}
inline void vibration_stop(){}
inline void vibration_tick(bool){}
inline void vibration_pulse(){}
#endif
}
