#pragma once
// DualSense HD haptics (dualsense_haptics.hpp) on SDL2 ports (Linux, Mac): the pad is found with
// SDL's own hidapi (SDL_hid_*, SDL 2.0.18+), next to the handle SDL's game controller keeps.
//   Bluetooth: report 0x32 written on a second handle to the pad.
//   USB:       an SDL audio output whose name holds "DualSense", opened with 4 channels at
//              48 kHz; channels 3 and 4 carry the actuators (1 and 2, the pad's speaker /
//              headset, get silence). PulseAudio / PipeWire need the card's 4.0 profile.
//              Linux without it: the pad's ALSA card (/proc/asound/card*/usbid 054c:0ce6 / 0df2)
//              opened directly as hw:N with 4 channels, through libasound loaded at run time;
//              it works when no sound server holds the card (its profile "off").
// Without such a pad (or without SDL_hid), vibration stays on the motor rumble.
// Header only: included by the SDL platform layers alone.
#include "enhancements/config.hpp"
#include "enhancements/dualsense_haptics.hpp"
#include <SDL.h>
#include <cstring>
#include <string>
#if defined(__linux__)
#include <dlfcn.h>
#include <atomic>
#include <fstream>
#include <memory>
#include <thread>
#endif

namespace outrun::enhancements::dualsense {
#if OR2_ENHANCEMENTS && SDL_VERSION_ATLEAST(2,0,18)
inline Haptics& sdl_haptics();
#if defined(__linux__)
// The pad's card through ALSA directly (the sound server's 4.0 profile is not active).
inline Link alsa_open(){
    Link link;
    int card=-1;
    for(int n=0;n<32&&card<0;++n){
        std::ifstream id("/proc/asound/card"+std::to_string(n)+"/usbid");std::string v;
        if(id>>v&&(v=="054c:0ce6"||v=="054c:0df2"))card=n;
    }
    if(card<0)return link;
    void* lib=dlopen("libasound.so.2",RTLD_NOW|RTLD_LOCAL);if(!lib)return link;
    using Open=int(*)(void**,const char*,int,int);using SetParams=int(*)(void*,int,int,unsigned,unsigned,int,unsigned);
    using Write=long(*)(void*,const void*,unsigned long);using Recover=int(*)(void*,int,int);using Close=int(*)(void*);
    const auto open=reinterpret_cast<Open>(dlsym(lib,"snd_pcm_open"));const auto set=reinterpret_cast<SetParams>(dlsym(lib,"snd_pcm_set_params"));
    const auto write=reinterpret_cast<Write>(dlsym(lib,"snd_pcm_writei"));const auto recover=reinterpret_cast<Recover>(dlsym(lib,"snd_pcm_recover"));
    const auto close=reinterpret_cast<Close>(dlsym(lib,"snd_pcm_close"));
    void* pcm=nullptr;
    constexpr int Playback=0,FormatS16=2,AccessInterleaved=3;
    if(!open||!set||!write||!recover||!close||open(&pcm,("hw:"+std::to_string(card)).c_str(),Playback,0)<0){dlclose(lib);return link;}
    if(set(pcm,FormatS16,AccessInterleaved,4,48000,0,20000)<0){close(pcm);dlclose(lib);return link;}
    struct Stream { std::atomic<bool> run{true},alive{true};std::thread thread; };
    auto stream=std::make_shared<Stream>();
    stream->thread=std::thread([stream,pcm,write,recover]{
        constexpr int Frames=256;float quad[4*Frames];std::int16_t pcm16[4*Frames];
        while(stream->run.load()){
            std::fill(std::begin(quad),std::end(quad),0.f);
            sdl_haptics().usb_audio_fill(quad,Frames,48000);
            for(int i=0;i<4*Frames;++i)pcm16[i]=std::int16_t(std::lround(std::clamp(quad[i],-1.f,1.f)*32767.f));
            long n=write(pcm,pcm16,Frames);
            if(n<0&&recover(pcm,int(n),1)<0){stream->alive=false;break;}
        }
    });
    link.usb_audio=true;
    link.alive=[stream]{return stream->alive.load();};
    link.close=[stream,pcm,close,lib]{stream->run=false;if(stream->thread.joinable())stream->thread.join();close(pcm);dlclose(lib);};
    return link;
}
#endif
inline Link sdl_open(){
    Link link;
    if(SDL_hid_init()!=0)return link;
    SDL_hid_device_info* list=SDL_hid_enumerate(SonyVendor,0);
    std::string path;bool usb=false;
    for(auto* d=list;d;d=d->next){
        if(d->product_id!=DualSenseProduct&&d->product_id!=DualSenseEdgeProduct)continue;
        path=d->path?d->path:"";usb=d->interface_number>=0;   // Bluetooth HID has no interface number
        if(!usb)break;                                        // prefer a Bluetooth pad
    }
    SDL_hid_free_enumeration(list);
    if(path.empty())return link;
    if(!usb){
        SDL_hid_device* dev=SDL_hid_open_path(path.c_str(),0);
        if(!dev)return link;
        link.bluetooth=true;
        link.write=[dev](const std::uint8_t* data,std::size_t size){return SDL_hid_write(dev,data,size)>=0;};
        link.close=[dev]{SDL_hid_close(dev);};
        return link;
    }
    for(int i=0,n=SDL_GetNumAudioDevices(0);i<n;++i){
        const char* name=SDL_GetAudioDeviceName(i,0);
        if(!name||!std::strstr(name,"DualSense"))continue;
        SDL_AudioSpec want{},have{};
        want.freq=48000;want.format=AUDIO_F32SYS;want.channels=4;want.samples=256;
        want.callback=[](void*,Uint8* stream,int bytes){
            auto* quad=reinterpret_cast<float*>(stream);const int frames=bytes/int(4*sizeof(float));
            std::memset(stream,0,std::size_t(bytes));
            sdl_haptics().usb_audio_fill(quad,frames,48000);
        };
        const SDL_AudioDeviceID id=SDL_OpenAudioDevice(name,0,&want,&have,0);
        if(!id)continue;
        if(have.channels!=4||have.freq!=48000||have.format!=AUDIO_F32SYS){SDL_CloseAudioDevice(id);continue;}
        SDL_PauseAudioDevice(id,0);
        link.usb_audio=true;
        link.alive=[id]{return SDL_GetAudioDeviceStatus(id)==SDL_AUDIO_PLAYING;};
        link.close=[id]{SDL_CloseAudioDevice(id);};
        return link;
    }
#if defined(__linux__)
    return alsa_open();
#else
    return link;
#endif
}
inline Haptics& sdl_haptics(){static Haptics h(sdl_open);return h;}
// After SDL_Init (game controller and audio) and the motor output: the HD output and its thread.
inline void sdl_hd_start(){register_hd_output(sdl_haptics());sdl_haptics().start();}
// Before SDL_Quit.
inline void sdl_hd_stop(){vibration_stop();set_hd_vibration_output({});sdl_haptics().stop();}
#else
inline void sdl_hd_start(){}
inline void sdl_hd_stop(){}
#endif
}
