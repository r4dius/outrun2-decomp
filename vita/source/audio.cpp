#include "audio.hpp"
#include <psp2/audioout.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/cpu.h>
#include <atomic>
#include <cstring>
namespace outrun::vita_runtime {
namespace {
constexpr unsigned Grain=512;                     // frames per sceAudioOutOutput
constexpr std::size_t RingFrames=48000/2;         // half a second
struct Output {
    int port{-1};SceUID thread{-1};
    std::atomic<bool> quit{false};
    std::vector<std::int16_t> ring=std::vector<std::int16_t>(RingFrames*2);
    std::atomic<std::size_t> read{0},write{0};     // frame counters (modulo RingFrames when indexing)
    std::int16_t grain[Grain*2]{};
};
int audio_thread(SceSize,void* argp){
    auto* o=*static_cast<Output**>(argp);
    while(!o->quit.load()){
        const auto r=o->read.load(),w=o->write.load();
        const std::size_t available=w-r,take=available<Grain?available:Grain;
        for(std::size_t i=0;i<take;++i){const auto at=(r+i)%RingFrames;o->grain[i*2]=o->ring[at*2];o->grain[i*2+1]=o->ring[at*2+1];}
        if(take<Grain)std::memset(o->grain+take*2,0,(Grain-take)*4);   // underrun: silence
        o->read.store(r+take);
        sceAudioOutOutput(o->port,o->grain);       // blocks for one grain
    }
    return sceKernelExitDeleteThread(0);
}
}
VitaAudio::~VitaAudio(){close();}
void VitaAudio::close(){
    auto* o=static_cast<Output*>(impl_);if(!o)return;
    o->quit.store(true);
    if(o->thread>=0){SceUInt timeout=1000000;sceKernelWaitThreadEnd(o->thread,nullptr,&timeout);}
    if(o->port>=0)sceAudioOutReleasePort(o->port);
    delete o;impl_=nullptr;
}
bool VitaAudio::open(std::string& error){
    close();error.clear();submitted_=0;
    auto* o=new Output;
    o->port=sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM,Grain,48000,SCE_AUDIO_OUT_MODE_STEREO);
    if(o->port<0){error="sceAudioOutOpenPort failed";delete o;return false;}
    int volume[2]{SCE_AUDIO_VOLUME_0DB,SCE_AUDIO_VOLUME_0DB};
    sceAudioOutSetVolume(o->port,SceAudioOutChannelFlag(SCE_AUDIO_VOLUME_FLAG_L_CH|SCE_AUDIO_VOLUME_FLAG_R_CH),volume);
    o->thread=sceKernelCreateThread("or2_audio",audio_thread,0x10000100,0x4000,0,SCE_KERNEL_CPU_MASK_USER_2,nullptr);   // core 2 (main.cpp)
    if(o->thread<0){error="audio thread creation failed";sceAudioOutReleasePort(o->port);delete o;return false;}
    impl_=o;
    sceKernelStartThread(o->thread,sizeof o,&o);
    return true;
}
bool VitaAudio::submit(const std::vector<std::int16_t>& pcm,std::string& error){
    auto* o=static_cast<Output*>(impl_);if(!o){error="Vita audio output not open";return false;}
    if(pcm.size()%2){error="odd stereo sample count";return false;}
    const std::size_t frames=pcm.size()/2;
    const auto r=o->read.load(),w=o->write.load();
    if(w-r+frames>RingFrames){error="Vita audio queue stalled";return false;}
    for(std::size_t i=0;i<frames;++i){const auto at=(w+i)%RingFrames;o->ring[at*2]=pcm[i*2];o->ring[at*2+1]=pcm[i*2+1];}
    o->write.store(w+frames);
    submitted_+=frames;return true;
}
std::size_t VitaAudio::queued_frames()const{
    const auto* o=static_cast<const Output*>(impl_);if(!o)return 0;
    return std::size_t(o->write.load()-o->read.load())+Grain;
}
}
