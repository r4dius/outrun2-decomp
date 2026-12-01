#pragma once
#include <cstdint>
#include <deque>
#include <vector>
#include <stdexcept>
using u32=std::uint32_t;using u64=std::uint64_t;using Result=u32;
#define R_SUCCEEDED(x) ((x)==0u)
constexpr u32 KernelError_TimedOut=117u;
#define KERNELRESULT(description) (KernelError_##description<<9u|1u)
using Handle=u32;
constexpr Handle INVALID_HANDLE=0u;
struct Event {Handle revent{},wevent{};bool autoclear{};};
struct Service {};
enum {SfOutHandleAttr_HipcCopy=1};
struct SfDispatchParams {
    struct {int attr0{};} out_handle_attrs;
    Handle* out_handles{};
};
enum PcmFormat{PcmFormat_Int16=2};
struct AudioOutBuffer{AudioOutBuffer* next{};void* buffer{};u64 buffer_size{},data_size{},data_offset{};};
namespace audio_test {
inline bool initialized{},started{},release=true;inline unsigned closes{},starts{};
inline unsigned appends_before_failure{};
inline Result fail_append{};inline std::deque<AudioOutBuffer*> busy;
inline std::vector<std::int16_t> played;
inline bool use_release_event{},deliver_release_event=true;
inline unsigned release_calls{},release_waits{},event_closes{};
inline Result event_registration_error{},event_wait_error{};
}
inline Result audoutInitialize(){audio_test::initialized=true;return 0;}
inline void audoutExit(){audio_test::initialized=false;++audio_test::closes;}
inline unsigned audoutGetSampleRate(){return 48000;}
inline unsigned audoutGetChannelCount(){return 2;}
inline PcmFormat audoutGetPcmFormat(){return PcmFormat_Int16;}
inline Result audoutStartAudioOut(){audio_test::started=true;++audio_test::starts;return 0;}
inline Result audoutStopAudioOut(){audio_test::started=false;return 0;}
inline Result audoutFlushAudioOutBuffers(bool* flushed){audio_test::busy.clear();*flushed=true;return 0;}
inline void armDCacheFlush(void*,std::size_t){}
inline Result audoutAppendAudioOutBuffer(AudioOutBuffer* b){
    if(audio_test::fail_append){
        if(!audio_test::appends_before_failure)return audio_test::fail_append;
        --audio_test::appends_before_failure;
    }
    if(!audio_test::initialized||!audio_test::started||reinterpret_cast<std::uintptr_t>(b->buffer)%4096u||
       b->buffer_size%4096u||b->data_size>b->buffer_size||b->data_size%4u)throw std::runtime_error("invalid device buffer");
    for(auto* existing:audio_test::busy)if(existing==b)throw std::runtime_error("DMA buffer reused before release");
    const auto* s=static_cast<const std::int16_t*>(b->buffer);
    audio_test::played.insert(audio_test::played.end(),s,s+b->data_size/2u);audio_test::busy.push_back(b);return 0;
}
inline Result audoutGetReleasedAudioOutBuffer(AudioOutBuffer** b,u32* count){
    ++audio_test::release_calls;
    *b=nullptr;*count=0;
    if(audio_test::release&&!audio_test::busy.empty()){*b=audio_test::busy.front();audio_test::busy.pop_front();*count=1;}
    return 0;
}
inline Service* audoutGetServiceSession_AudioOut(){static Service service;return &service;}
inline Result serviceDispatchImpl(Service*,u32 command,const void*,u32,void*,u32,SfDispatchParams args){
    if(command!=4u||args.out_handle_attrs.attr0!=SfOutHandleAttr_HipcCopy||!args.out_handles)
        throw std::runtime_error("invalid event registration");
    if(!audio_test::event_registration_error)*args.out_handles=5u;
    return audio_test::event_registration_error;
}
inline void eventLoadRemote(Event* event,Handle handle,bool autoclear){*event={handle,0u,autoclear};}
inline Result eventWait(Event* event,u64 timeout){
    ++audio_test::release_waits;
    if(!event->revent||!event->autoclear||timeout)throw std::runtime_error("invalid notification wait");
    if(audio_test::event_wait_error)return audio_test::event_wait_error;
    return audio_test::deliver_release_event&&audio_test::release&&!audio_test::busy.empty()?0u:KERNELRESULT(TimedOut);
}
inline void eventClose(Event* event){if(event->revent)++audio_test::event_closes;*event={};}
