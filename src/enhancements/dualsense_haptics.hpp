#pragma once
// Port enhancement hd_vibration (vibration.hpp) on a DualSense / DualSense Edge on PC: its two
// voice-coil actuators play the HD frames as audio-rate haptics instead of the emulated motors.
//   Bluetooth: output report 0x32 (142 bytes) every 32 / 3000 s, 32 stereo frames of signed
//              8-bit PCM at 3 kHz (left / right actuator), CRC32 seed 0xA2.
//   USB:       the pad's 4-channel 48 kHz audio device, channels 3 and 4 (left / right actuator).
// Rumble emulation must stay off meanwhile: the platform stops its motor rumble first
// (vibration_stop), and SDL leaves the emulation bits off while its rumble is 0.
//
// The report layout and CRC are adapted from godot-dualsense-native (commit e7ac41f,
// https://github.com/Lelisvaldo/godot-dualsense-native, native/src/ds_protocol.*),
// Copyright (c) 2026 Lelisvaldo, MIT licence (THIRD_PARTY_NOTICES.md), which documents it after
// the public research of SAxense (Sdore) and dualsense-bt-haptics (awalol).
#include "enhancements/config.hpp"
#include "enhancements/vibration.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <mutex>
#include <thread>

namespace outrun::enhancements::dualsense {
constexpr std::uint16_t SonyVendor=0x054c,DualSenseProduct=0x0ce6,DualSenseEdgeProduct=0x0df2;
constexpr std::size_t HapticsReportSize=142;
constexpr int HapticsRate=3000,HapticsFramesPerReport=32;
// The actuators answer best around 60 Hz and weakly above 150 Hz: the HD bands (160 / 320 Hz,
// the Switch's) are played at this share of their frequency.
constexpr float FrequencyScale=0.4f;

// CRC-32 (reflected 0xEDB88320, as zlib) of [seed, data].
std::uint32_t crc32_with_seed(std::uint8_t seed,const std::uint8_t* data,std::size_t size);
// One Bluetooth haptics report: `samples` 32 interleaved frames (left, right).
void build_haptics_report(const std::int8_t (&samples)[2*HapticsFramesPerReport],std::uint8_t counter,std::uint8_t seq,
    std::uint8_t (&out)[HapticsReportSize]);

// The two actuators' signal from the HD frames: per side the two bands as sines with continuous
// phases, amplitudes ramped over each block (no clicks). Deterministic for a given call sequence.
class Synth {
public:
    void set(const HdVibration&);
    // `frames` stereo frames at `rate` Hz, -1..1, into out[2 * i] (left) / out[2 * i + 1] (right).
    void render(float* out,int frames,int rate);
    bool silent()const;
private:
    struct Side { float amp_low{},amp_high{},phase_low{},phase_high{}; };
    mutable std::mutex mutex_;
    HdVibration target_{};
    Side side_[2]{};
};

// Header-only: the PS5 payload plays it without the PC report thread.
constexpr float SynthTwoPi=6.28318530717958647692f;
inline void Synth::set(const HdVibration& v){std::lock_guard<std::mutex> l(mutex_);target_=v;}
inline bool Synth::silent()const{
    std::lock_guard<std::mutex> l(mutex_);
    auto quiet=[](const HdVibrationFrame& f){return f.amp_low<=0.f&&f.amp_high<=0.f;};
    return quiet(target_.left)&&quiet(target_.right)&&side_[0].amp_low+side_[0].amp_high+side_[1].amp_low+side_[1].amp_high<1e-4f;
}
inline void Synth::render(float* out,int frames,int rate){
    if(frames<=0||rate<=0)return;
    HdVibration t;{std::lock_guard<std::mutex> l(mutex_);t=target_;}
    const HdVibrationFrame* f[2]{&t.left,&t.right};
    for(int c=0;c<2;++c){
        auto& s=side_[c];
        const float dl=(std::clamp(f[c]->amp_low,0.f,1.f)-s.amp_low)/float(frames);
        const float dh=(std::clamp(f[c]->amp_high,0.f,1.f)-s.amp_high)/float(frames);
        const float step_low=SynthTwoPi*f[c]->freq_low*FrequencyScale/float(rate);
        const float step_high=SynthTwoPi*f[c]->freq_high*FrequencyScale/float(rate);
        for(int i=0;i<frames;++i){
            s.amp_low+=dl;s.amp_high+=dh;
            const float v=s.amp_low*std::sin(s.phase_low)+s.amp_high*std::sin(s.phase_high);
            const float norm=std::max(1.f,s.amp_low+s.amp_high);   // keeps the peak of the sum at most 1
            out[2*i+c]=v/norm;
            s.phase_low+=step_low;if(s.phase_low>=SynthTwoPi)s.phase_low-=SynthTwoPi;
            s.phase_high+=step_high;if(s.phase_high>=SynthTwoPi)s.phase_high-=SynthTwoPi;
        }
        s.amp_low=std::clamp(f[c]->amp_low,0.f,1.f);s.amp_high=std::clamp(f[c]->amp_high,0.f,1.f);
    }
}

// The pad's haptic stream. `open` finds and opens a DualSense (on the platform's HID / audio
// API) and returns its link, or a link with neither write nor audio when there is none; it is
// retried every 2 s while no pad is linked.
struct Link {
    bool bluetooth{};
    std::function<bool(const std::uint8_t*,std::size_t)> write;   // Bluetooth: one output report
    bool usb_audio{};                                              // USB: the platform pulls usb_audio_fill
    std::function<bool()> alive;   // USB: false once the audio device is gone
    std::function<void()> close;
};
class Haptics {
public:
    explicit Haptics(std::function<Link()> open);
    ~Haptics();
    // Starts the link / report thread (once); the frames from vibration.hpp go to set.
    void start();
    void stop();
    bool present()const{return present_.load();}
    void set(const HdVibration& v){synth_.set(v);}
    // USB: fills channels 3 and 4 of `frames` 4-channel float frames (1 and 2 left as they are).
    void usb_audio_fill(float* quad,int frames,int rate);
    // The audio device failed or closed: the link is reopened.
    void usb_audio_lost(){lost_=true;}
private:
    void loop();
    std::function<Link()> open_;
    Synth synth_;
    std::atomic<bool> running_{},present_{},lost_{};
    std::thread thread_;
};
// The platform glue registers this; hd frames reach `haptics`, presence answers the SETTINGS row.
void register_hd_output(Haptics& haptics);
}
