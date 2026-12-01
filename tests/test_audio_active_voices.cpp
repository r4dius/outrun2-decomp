// Active-list mixing must be bit-identical to full-bank traversal.
#include "platform/pc_sound.hpp"
#include "system/exe_image.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <random>
#include <stdexcept>
namespace outrun::platform {
struct PcSoundMixerTest {
    static void reference(PcSound& s,double* acc,std::size_t frames){
        auto bank=[&](auto& banks){for(auto& b:banks){
            if(!b)continue;
            const auto& pcm=*b.pcm;const auto n=pcm.size();
            if(!n){for(auto& v:b.voices)v.playing=false;continue;}
            for(auto& v:b.voices){
                if(!v.playing)continue;
                const double gain=(v.volume<=-10000?0.0:std::pow(10.0,double(v.volume)/2000.0))*(v.player_vehicle?double(s.vehicle_gain):1.0);
                const double left=gain*(v.pan>0?std::pow(10.0,-double(v.pan)/2000.0):1.0);
                const double right=gain*(v.pan<0?std::pow(10.0,double(v.pan)/2000.0):1.0);
                const double step=double(v.freq)/48000.0;
                for(std::size_t f=0;f<frames;++f){
                    auto i=std::size_t(v.pos);
                    if(i>=n){if(!v.loop){v.playing=false;v.pos=0;break;}v.pos=std::fmod(v.pos,double(n));i=std::size_t(v.pos);}
                    const auto j=i+1<n?i+1:(v.loop?0:i);
                    const double fr=v.pos-double(i),sample=pcm[i]+(pcm[j]-pcm[i])*fr;
                    acc[f*2]+=sample*left;acc[f*2+1]+=sample*right;v.pos+=step;
                }
            }
        }};
        bank(s.se_);bank(s.ics_);
    }
    static unsigned run(){
        unsigned checks=0;
        auto require=[&](bool v,const char* m){++checks;if(!v)throw std::runtime_error(m);};
        PcSound fast,slow;fast.ready=slow.ready=true;
        auto buffer=[](PcSound& s,unsigned id)->PcSound::Buffer&{return id<PcSound::Ids?s.se_[id]:s.ics_[id-PcSound::Ids];};
        std::mt19937 rng(2076);
        // Populate every bank, most silent, and mix out-of-order starts, looping,
        // early stops, parameter changes and replacements of the same bank ID.
        auto replace=[&](unsigned id,unsigned length){
            auto pcm=std::make_shared<std::vector<std::int16_t>>(length);
            for(auto& v:*pcm)v=std::int16_t(rng());
            for(auto* s:{&fast,&slow}){
                auto& b=buffer(*s,id);s->forget_buffer(b);b.pcm=pcm;b.rate=22050;b.voices.resize(4);
                for(auto& v:b.voices)v.freq=b.rate;
            }
        };
        for(unsigned id=0;id<PcSound::Ids*2;++id)replace(id,67);
        for(unsigned tick=0;tick<3000;++tick){
            const unsigned id=rng()%(PcSound::Ids*2),event=rng()%9;
            const int volume=-int(rng()%10001),pan=int(rng()%20001)-10000,freq=100+int(rng()%110000);
            if(event==0)replace(id,rng()%73);
            const unsigned voice=rng()%4;
            for(auto* s:{&fast,&slow}){
                auto& b=buffer(*s,id);
                if(event<4)s->play_412770(b,event&1,volume,freq,pan,0,0);
                else if(event==4)s->stop_412880(b,voice);
                else if(event==5){for(auto& v:b.voices)v.fade_out_ms=0;s->stop_4129c0(b,-1);}
                else if(event==6){b.voices[voice].volume=volume;b.voices[voice].pan=pan;}
                else if(event==7){b.voices[voice].player_vehicle=true;s->vehicle_gain=float(tick%5)*.5f;}
                else{
                    // Fade completion must remove the voice on the next pump.
                    auto& v=b.voices[voice];v.fade_out_ms=1;v.fade_start=-1000000;
                    s->fade_out_.push_back({&b,voice});s->fades_412120();
                }
            }
            const auto frames=std::size_t(rng()%130);
            std::vector<double> a(frames*2,.125),b=a;
            fast.mix_add(a.data(),frames);reference(slow,b.data(),frames);
            require(a.empty()||std::memcmp(a.data(),b.data(),a.size()*sizeof(double))==0,"Active mixer changed PCM bits/order");
            require(std::is_sorted(fast.active_.begin(),fast.active_.end()),"Active voice order changed");
            for(const auto ref:fast.active_)require(ref.voice<buffer(fast,ref.buffer).voices.size(),"Stale voice after replacement");
        }
        // Same numeric ID has independent SE and ICS storage; unloading SE must
        // not stop or alias its ICS counterpart. Parse also replaces voice arrays.
        std::vector<std::uint8_t> pak;
        auto word=[&](unsigned v){for(unsigned k=0;k<4;++k)pak.push_back(std::uint8_t(v>>(k*8)));};
        word(0);word(8);word(0x00200010);word(0x00400030);word(~0u);word(0);
        for(auto* s:{&fast,&slow}){s->parse_42f4c0(pak,5);s->parse_42f4c0(pak,2);s->slot_[0]=2;
            s->play_412770(s->se_[0],true,-300,22050,0,0,0);s->play_412770(s->ics_[0],true,-600,22050,0,0,0);
            s->release_42f290(2);s->parse_42f4c0(pak,5);s->play_412770(s->ics_[0],false,-300,22050,0,0,0);}
        double a[128]{},b[128]{};fast.mix_add(a,64);reference(slow,b,64);require(std::memcmp(a,b,sizeof(a))==0,"Unload/reload retained a stale mixer reference");
        // Microbenchmark isolates bank scanning from interpolation work.
        PcSound silent;
        volatile double checksum=0;
        auto bench=[&](bool full){const auto begin=std::chrono::steady_clock::now();
            for(unsigned i=0;i<100000;++i){double pcm[2]{};if(full)reference(silent,pcm,1);else silent.mix_add(pcm,1);checksum=checksum+pcm[0];}
            return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();};
        const auto full=bench(true),active=bench(false);
        std::printf("Silent mixer, 100000 pumps: full-bank %.3f ms, active-list %.3f ms (checksum %.1f)\n",full,active,double(checksum));
        return checks;
    }
};
}
int main(){try{
    if(!outrun::platform::exe_image_autoload())throw std::runtime_error("Set OR2_EXE");
    std::printf("Active audio: %u bit-exact/lifecycle checks\n",outrun::platform::PcSoundMixerTest::run());return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Active audio: %s\n",e.what());return 1;}}
