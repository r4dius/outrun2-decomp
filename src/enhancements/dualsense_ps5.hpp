#pragma once
// EXPERIMENTAL. DualSense HD haptics (dualsense_haptics.hpp) on the PS5 payload: the system's
// pad vibration audio port, sceAudioOutOpen(user, type 10, 0, 256 frames, 48 kHz, S16 stereo),
// one channel per actuator (left, right). The port type and format are taken from public homebrew:
// PS5_RetroArch PR #6 (tested on a console) and KytyPS5 PR #843 (the emulator maps type 10 to
// the pad's haptics). No PS5 SDK header documents them. When the port does not open, classic
// rumble (scePadSetVibration) stays the vibration output. Header only: included by
// ps5/source/platform_api.cpp alone, with OR2_PS5_PAYLOAD.
#include "enhancements/config.hpp"
#include "enhancements/dualsense_haptics.hpp"
#include <atomic>
#include <cstdint>
#include <thread>

#if OR2_ENHANCEMENTS
extern "C" {
int sceAudioOutInit(void);
int sceAudioOutOpen(int user_id,int type,int index,unsigned length,unsigned frequency,unsigned param);
int sceAudioOutOutput(int handle,const void* samples);
int sceAudioOutClose(int handle);
}
#endif

namespace outrun::enhancements::dualsense {
#if OR2_ENHANCEMENTS
class Ps5Haptics {
public:
    static constexpr int PortTypePadVibration=10;
    static constexpr unsigned Frames=256,Rate=48000,ParamS16Stereo=1;
    // The audio port of `user` (the pad's user); false: no HD output, classic rumble.
    bool start(int user){
        if(handle_>=0)return true;
        (void)sceAudioOutInit();   // SDL's audio may have done it already
        handle_=sceAudioOutOpen(user,PortTypePadVibration,0,Frames,Rate,ParamS16Stereo);
        if(handle_<0){handle_=-1;return false;}
        run_=true;
        thread_=std::thread([this]{
            float frames[2*Frames];std::int16_t pcm[2*Frames];
            while(run_.load()){
                synth_.render(frames,int(Frames),int(Rate));
                for(unsigned i=0;i<2*Frames;++i)pcm[i]=std::int16_t(std::lround(std::clamp(frames[i],-1.f,1.f)*32767.f));
                if(sceAudioOutOutput(handle_,pcm)<0)break;   // blocks until the port takes the block
            }
            present_=false;
        });
        present_=true;
        set_hd_vibration_output([this](const HdVibration& v){synth_.set(v);},[this]{return present_.load();});
        return true;
    }
    void stop(){
        if(handle_<0)return;
        vibration_stop();set_hd_vibration_output({});
        run_=false;if(thread_.joinable())thread_.join();
        (void)sceAudioOutOutput(handle_,nullptr);   // waits for the last block
        sceAudioOutClose(handle_);handle_=-1;present_=false;
    }
    ~Ps5Haptics(){stop();}
private:
    Synth synth_;
    int handle_{-1};
    std::atomic<bool> run_{},present_{};
    std::thread thread_;
};
#else
class Ps5Haptics { public: bool start(int){return false;} void stop(){} };
#endif
}
