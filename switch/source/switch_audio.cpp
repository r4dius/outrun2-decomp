#include "switch_audio.hpp"
#include <cstdio>
#include <cstdlib>
#if (defined(__SWITCH__) && !defined(OUTRUN_SWITCH_STUB)) || defined(OR2_AUDIO_DEVICE_TEST)
#include <switch.h>
#include <malloc.h>
#include <cstring>
#include <algorithm>
#include <array>
#include "system/dev_hooks.hpp"
#include "system/perf.hpp"
namespace outrun::switch_runtime {
namespace {
struct Output {
    static constexpr std::size_t Bytes=8192,Count=8;
    std::array<AudioOutBuffer,Count> buffers{};
    std::array<bool,Count> busy{};
    std::vector<std::int16_t> pending;
    bool initialized{};
#if OR2_GAMEPLAY_DIAGNOSTICS || defined(OR2_AUDIO_DEVICE_TEST)
    Event release_event{};
    unsigned polls_without_event{};
    std::uint64_t skipped_release_drains{},event_drains{},watchdog_drains{};
    bool release_event_requested{};

    void open_release_event(){
        Handle handle=INVALID_HANDLE;
        SfDispatchParams dispatch{};
        dispatch.out_handle_attrs.attr0=SfOutHandleAttr_HipcCopy;
        dispatch.out_handles=&handle;
        // IAudioOut::RegisterBufferEvent, the same notification used by
        // libnx's audoutWaitPlayFinish before it performs a release query.
        const Result result=serviceDispatchImpl(audoutGetServiceSession_AudioOut(),4u,nullptr,0u,nullptr,0u,dispatch);
        if(R_SUCCEEDED(result)&&handle!=INVALID_HANDLE)eventLoadRemote(&release_event,handle,true);
        else std::fprintf(stderr,"[Switch audio release] notification unavailable: %08x\n",unsigned(result));
    }
    bool poll_releases(){
        if(release_event.revent==INVALID_HANDLE)return true;
        if(std::none_of(busy.begin(),busy.end(),[](bool buffer_busy){return buffer_busy;})){
            ++skipped_release_drains;
            return false;
        }
        const Result ready=eventWait(&release_event,0u);
        if(R_SUCCEEDED(ready)){
            // Auto-clear before draining; a completion after the last query
            // must remain signaled for the next submit.
            polls_without_event=0u;
            ++event_drains;
            return true;
        }
        if(ready!=KERNELRESULT(TimedOut)){
            eventClose(&release_event);
            return true;
        }
        if(++polls_without_event>=Count){
            // Periodically query even with a missing notification so a
            // service anomaly cannot strand an otherwise completed buffer.
            polls_without_event=0u;
            ++watchdog_drains;
            return true;
        }
        ++skipped_release_drains;
        return false;
    }
#endif
    ~Output(){
#if OR2_GAMEPLAY_DIAGNOSTICS || defined(OR2_AUDIO_DEVICE_TEST)
        if(release_event.revent!=INVALID_HANDLE)eventClose(&release_event);
        if(release_event_requested)
            std::fprintf(stderr,"[Switch audio release] skipped=%llu notifications=%llu watchdog=%llu\n",
                static_cast<unsigned long long>(skipped_release_drains),static_cast<unsigned long long>(event_drains),
                static_cast<unsigned long long>(watchdog_drains));
#endif
        if(initialized){audoutStopAudioOut();bool flushed{};audoutFlushAudioOutBuffers(&flushed);audoutExit();}
        // Close the service before freeing potentially in-flight buffers.
        for(auto& b:buffers)std::free(b.buffer);
    }
};
bool check(Result rc,const char* op,std::string& error){
    if(R_SUCCEEDED(rc))return true;char text[160];
    std::snprintf(text,sizeof(text),"%s failed: %08x",op,unsigned(rc));error=text;return false;
}
}
SwitchAudio::~SwitchAudio(){close();}
void SwitchAudio::close(){delete static_cast<Output*>(impl_);impl_=nullptr;}
bool SwitchAudio::open(std::string& error){
    close();error.clear();submitted_=0u;auto* output=new Output;impl_=output;
    if(!check(audoutInitialize(),"audoutInitialize",error)){close();return false;}
    output->initialized=true;
    if(audoutGetSampleRate()!=48000u||audoutGetChannelCount()!=2u||audoutGetPcmFormat()!=PcmFormat_Int16){
        error="audio device did not provide 48 kHz stereo S16";close();return false;
    }
    for(auto& b:output->buffers){b.buffer=memalign(0x1000u,Output::Bytes);b.buffer_size=Output::Bytes;
        if(!b.buffer){error="audio buffer allocation failed";close();return false;}}
    if(!check(audoutStartAudioOut(),"audoutStartAudioOut",error)){close();return false;}
#if OR2_GAMEPLAY_DIAGNOSTICS || defined(OR2_AUDIO_DEVICE_TEST)
#ifdef OR2_AUDIO_DEVICE_TEST
    output->release_event_requested=audio_test::use_release_event;
#else
    output->release_event_requested=OR2_ENV_ON("OR2_SWITCH_AUDIO_RELEASE_EVENT");
#endif
    if(output->release_event_requested)output->open_release_event();
#endif
    return true;
}
bool SwitchAudio::submit(const std::vector<std::int16_t>& pcm,std::string& error){
    auto* o=static_cast<Output*>(impl_);if(!o){error="audio output not open";return false;}
    // libnx exposes one returned tag per IPC call.
    std::size_t release_queries=Output::Count;
#if OR2_GAMEPLAY_DIAGNOSTICS || defined(OR2_AUDIO_DEVICE_TEST)
    if(!o->poll_releases())release_queries=0u;
#endif
    for(std::size_t j=0;j<release_queries;++j){
        AudioOutBuffer* released{};u32 count{};
        Result release_result;
        {
#if OR2_GAMEPLAY_DIAGNOSTICS
            OR2_PERF_ZONE("Switch audio release IPC");
#endif
            release_result=audoutGetReleasedAudioOutBuffer(&released,&count);
        }
        if(!check(release_result,"audio buffer release",error))return false;
        if(!count)break;
        bool known=false;
        for(std::size_t i=0;i<Output::Count;++i)if(released==&o->buffers[i]){
            o->busy[i]=false;
            known=true;break;
        }
        if(!known){error="audio service returned an unknown buffer";return false;}
    }
    if(pcm.size()%2u||o->pending.size()+pcm.size()>192000u){error="audio output queue stalled or odd stereo sample count";return false;}
    o->pending.insert(o->pending.end(),pcm.begin(),pcm.end());
    std::size_t consumed{};
    for(std::size_t i=0;i<Output::Count&&consumed<o->pending.size();++i){
        if(o->busy[i])continue;
        const auto samples=std::min(Output::Bytes/2u,o->pending.size()-consumed);
        auto& b=o->buffers[i];
        std::memcpy(b.buffer,o->pending.data()+consumed,samples*2u);b.data_size=samples*2u;b.next=nullptr;
        armDCacheFlush(b.buffer,b.data_size);
        Result append_result;
        {
#if OR2_GAMEPLAY_DIAGNOSTICS
            OR2_PERF_ZONE("Switch audio append IPC");
#endif
            append_result=audoutAppendAudioOutBuffer(&b);
        }
        if(!check(append_result,"audio buffer submit",error)){
            // Preserve only the tail that the service has not accepted.
            o->pending.erase(o->pending.begin(),o->pending.begin()+consumed);
            return false;
        }
        o->busy[i]=true;consumed+=samples;submitted_+=samples/2u;
    }
    o->pending.erase(o->pending.begin(),o->pending.begin()+consumed);return true;
}
std::size_t SwitchAudio::queued_frames()const{
    const auto* o=static_cast<const Output*>(impl_);if(!o)return 0u;
    std::size_t samples=o->pending.size();
    for(std::size_t i=0;i<Output::Count;++i)if(o->busy[i])samples+=o->buffers[i].data_size/2u;
    return samples/2u;
}
}
#else
namespace outrun::switch_runtime {
SwitchAudio::~SwitchAudio()=default;
void SwitchAudio::close(){impl_=nullptr;}
std::size_t SwitchAudio::queued_frames()const{return 0u;}
#if defined(OR2_HOST_NRO)
// tools host_nro: the PCM stream is produced and discarded (no device), or
// appended as raw s16le 48 kHz stereo to $OR2_HOST_PCM for listening checks.
bool SwitchAudio::open(std::string&){return true;}
bool SwitchAudio::submit(const std::vector<std::int16_t>& pcm,std::string&){
    static std::FILE* dump=[]{const char* p=std::getenv("OR2_HOST_PCM");return p&&*p?std::fopen(p,"wb"):nullptr;}();
    if(dump&&!pcm.empty()){std::fwrite(pcm.data(),2,pcm.size(),dump);std::fflush(dump);}
    return true;}
#else
bool SwitchAudio::open(std::string& error){error="native audio unavailable in host stub";return false;}
bool SwitchAudio::submit(const std::vector<std::int16_t>&,std::string& error){error="native audio unavailable in host stub";return false;}
#endif
}
#endif
