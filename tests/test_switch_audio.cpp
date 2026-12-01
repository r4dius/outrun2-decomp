#include "switch_audio.hpp"
#include "platform/menu_audio.hpp"
#include <algorithm>
#include <switch.h>
#include <cstdio>
using outrun::switch_runtime::SwitchAudio;
namespace {unsigned checks{};void req(bool v,const char*m){++checks;if(!v)throw std::runtime_error(m);}}
int main(int argc,char** argv){try{
    SwitchAudio output;std::string error;std::vector<std::int16_t> pcm(48000u);
    for(std::size_t i=0;i<pcm.size();++i)pcm[i]=std::int16_t(i&0x7fffu);
    req(!output.submit({},error),"closed output rejected");
    req(output.open(error),error.c_str());audio_test::release=false;
    req(output.submit(pcm,error),error.c_str());req(audio_test::busy.size()==8u,"bounded eight-buffer pool");
    req(output.submit({},error),"pending PCM remains queued without touching in-flight buffers");
    audio_test::release=true;req(output.submit({},error),error.c_str());
    req(output.submitted_frames()==24000u&&audio_test::played==pcm,"all samples delivered in order once");
    req(!output.submit({1},error),"odd stereo sample count rejected");
    audio_test::fail_append=0x559;req(!output.submit({1,2},error)&&error.find("00000559")!=std::string::npos,"device error retained");
    audio_test::fail_append=0;
    req(output.submit({},error)&&output.submitted_frames()==24001u&&
        audio_test::played.size()==48002u&&audio_test::played[48000]==1&&audio_test::played[48001]==2,"failed packet is retained once for retry");
    std::vector<std::int16_t> multiple(8192u,17);
    std::fill(multiple.begin(),multiple.begin()+4096u,5);
    audio_test::fail_append=0x559;
    audio_test::appends_before_failure=1;
    req(!output.submit(multiple,error)&&output.submitted_frames()==26049u,"first buffer remains submitted when the second fails");
    audio_test::fail_append=0;
    req(output.submit({},error)&&output.submitted_frames()==28097u&&
        std::equal(multiple.begin(),multiple.end(),audio_test::played.begin()+48002u),"buffered retry submits only the remaining samples");
    output.close();req(!audio_test::initialized&&!audio_test::started&&audio_test::busy.empty(),"stop flush and close before freeing buffers");
    audio_test::fail_append=0;req(output.open(error),"movie re-entry reopens audio");
    req(output.submitted_frames()==0u,"new playback counter reset");
    req(!output.submit(std::vector<std::int16_t>(192002u),error),"unbounded buffering rejected");
    output.close();req(audio_test::closes==2&&audio_test::starts==2,"two balanced lifecycles");
    req(argc==2,"retail sound bank argument");
    outrun::platform::MenuAudio mixer;req(mixer.load_file(argv[1],error),error.c_str());
    audio_test::played.clear();req(output.open(error),error.c_str());
    const auto starts=audio_test::starts;std::vector<std::int16_t> expected;
    req(mixer.command(64,error),error.c_str()); // actual welcome sound
    for(unsigned frame=0;frame<100;++frame){
        if(frame==2)req(mixer.queue_movie({100,-100,200,-200},error),error.c_str());
        if(frame==3){mixer.stop_movie();req(mixer.active_voices()>0,"movie stop preserves welcome voice");}
        if(frame==10)req(mixer.command(1,error),error.c_str()); // actual navigation sound
        req(mixer.mix(800,pcm,error),error.c_str());expected.insert(expected.end(),pcm.begin(),pcm.end());
        req(output.submit(pcm,error),error.c_str());
    }
    req(output.submit({},error),error.c_str());
    req(audio_test::starts==starts,"one service session across movie and effect transitions");
    req(audio_test::played==expected,"retail effects reach DMA in mixed PCM order");
    req(std::any_of(expected.begin(),expected.end(),[](auto n){return n!=0;}),"actual audible PCM, not only silent counters");
    req(!mixer.active_voices()&&mixer.stats.starts==2,"both original sounds completed");
    output.close();

    audio_test::use_release_event=true;
    audio_test::release=false;
    audio_test::played.clear();
    const std::vector<std::int16_t> packet{1,2,3,4};
    auto calls=audio_test::release_calls;
    req(output.open(error)&&output.submit(packet,error),"notification arm queues the same PCM");
    for(unsigned poll=0;poll<4u;++poll)
        req(output.submit({},error),"unsignaled buffers remain owned");
    req(audio_test::release_calls==calls&&output.queued_frames()==2u,"no release IPC before the event");
    audio_test::release=true;
    req(output.submit({},error)&&output.queued_frames()==0u,"a notification drains completed buffers");
    req(audio_test::played==packet,"notification path delivers exactly the original PCM");

    audio_test::deliver_release_event=false;
    req(output.submit(packet,error),"second PCM packet queued");
    calls=audio_test::release_calls;
    for(unsigned poll=0;poll<7u;++poll)
        req(output.submit({},error)&&audio_test::release_calls==calls,"notification watchdog waits up to eight submits");
    req(output.submit({},error)&&audio_test::release_calls>calls&&output.queued_frames()==0u,
        "watchdog drains a missed completion");
    req(output.submit(packet,error),"third PCM packet queued");
    audio_test::event_wait_error=0x378u;
    const auto closes=audio_test::event_closes;
    req(output.submit({},error)&&output.queued_frames()==0u&&audio_test::event_closes==closes+1u,
        "event failure closes the handle and falls back to queue polling");
    const auto waits=audio_test::release_waits;
    req(output.submit({},error)&&audio_test::release_waits==waits,"event failure does not keep retrying the wait");
    output.close();

    audio_test::event_registration_error=0x378u;
    calls=audio_test::release_calls;
    req(output.open(error)&&output.submit(packet,error)&&audio_test::release_calls>calls,
        "unavailable notifications keep the original polling path");
    output.close();
    std::printf("switch_audio: %u checks; queue ordering, DMA lifetime, restart and failure paths (simulated service)\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
