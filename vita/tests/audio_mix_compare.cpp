// Identical fixture for original and Vita-only audio implementations. Private
// driver fixtures seed PCM voices without loading an entire game runtime.
#include <bits/stdc++.h>
#define private public
#include "platform/pc_sound.hpp"
#undef private
#include "platform/menu_audio.hpp"
using namespace outrun::platform;
void need(bool b,const std::string& s){if(!b)throw std::runtime_error(s);}
void word(std::vector<std::uint8_t>& b,unsigned v,unsigned n=4){for(unsigned i=0;i<n;++i)b.push_back(std::uint8_t(v>>(8*i)));}
std::vector<std::uint8_t> wave(unsigned rate,unsigned channels,unsigned frames){
 std::vector<std::uint8_t> b;auto tag=[&](const char* s){b.insert(b.end(),s,s+4);};
 tag("RIFF");word(b,36+frames*channels*2);tag("WAVE");tag("fmt ");word(b,16);word(b,1,2);word(b,channels,2);
 word(b,rate);word(b,rate*channels*2);word(b,channels*2,2);word(b,16,2);tag("data");word(b,frames*channels*2);
 unsigned rng=rate;for(unsigned i=0;i<frames*channels;++i){rng=rng*1664525u+1013904223u;word(b,(rng>>16)&65535,2);}return b;
}
void seed(PcSound& driver){
 unsigned rng=1;for(unsigned i=0;i<18;++i){auto& b=i&1?driver.ics_[i]:driver.se_[i];
  auto pcm=std::make_shared<std::vector<std::int16_t>>();for(unsigned j=0;j<37+i*139;++j){rng=rng*1664525u+1013904223u;pcm->push_back(std::int16_t(rng>>16));}
  b.pcm=pcm;b.rate=8000+i*717;auto& v=b.voices.emplace_back();v.playing=true;v.loop=i%3!=0;v.freq=100+i*11701;v.volume=-1200-int(i)*311;v.pan=int(i)*1100-9000;
 }
}
void dump(std::ofstream& f,const std::vector<std::int16_t>& pcm){f.write(reinterpret_cast<const char*>(pcm.data()),std::streamsize(pcm.size()*2));}
void dump(std::ofstream& f,const std::vector<double>& acc){std::vector<std::int16_t> pcm;pcm.reserve(acc.size());for(auto s:acc)pcm.push_back(std::int16_t(std::clamp(std::lround(s),-32768L,32767L)));dump(f,pcm);}
int main(int argc,char** argv){try{
 need(argc==3,"usage: audio_mix_compare OUTPUT PCM_OR_OGG");std::ofstream pcmout(std::string(argv[1])+".pcm",std::ios::binary),state(std::string(argv[1])+".state");need(bool(pcmout)&&bool(state),"outputs");
 auto start=std::chrono::steady_clock::now();
 const unsigned chunks[]{1,137,512,4800,13,960,65,2048};
 PcSound driver;seed(driver);std::vector<double> acc;
 for(unsigned k=0;k<64;++k){auto n=chunks[k%8];acc.assign(n*2,0);driver.mix_add(acc.data(),n);dump(pcmout,acc);}
 state<<"driver "<<driver.stats.mixed_frames<<'\n';
 for(auto* set:{&driver.se_,&driver.ics_})for(const auto& b:*set)for(const auto& v:b.voices)state<<v.playing<<' '<<std::hexfloat<<v.pos<<'\n';
 // WAV and real Vorbis use the same resampler. Exercise extreme source rates,
 // mono/stereo, looping, EOF and exact source-position continuity.
 for(unsigned rate:{8000u,12000u,22050u,44100u,48000u,96000u,192000u})for(unsigned ch:{1u,2u})for(bool loop:{false,true}){
  MusicStream music;std::string error;need(music.open(wave(rate,ch,1999),loop,error),error);need(music.prime(error),error);
  for(unsigned k=0;k<12;++k){unsigned n=chunks[k%8];acc.assign(n*2,0);need(music.mix_add(acc.data(),n,0.617,error),error);dump(pcmout,acc);}
  state<<"music "<<rate<<' '<<ch<<' '<<loop<<' '<<music.playing()<<' '<<music.stats.frames<<' '<<music.stats.loops<<' '<<music.stats.ends<<'\n';
 }
 {MusicStream music;std::ifstream in(argv[2],std::ios::binary);need(bool(in),"music input");std::vector<std::uint8_t> b{std::istreambuf_iterator<char>(in),{}};std::string error;need(music.open(std::move(b),true,error),error);
  for(unsigned k=0;k<64;++k){unsigned n=chunks[k%8];acc.assign(n*2,0);need(music.mix_add(acc.data(),n,0.77,error),error);dump(pcmout,acc);}state<<"vorbis "<<music.stats.frames<<' '<<music.stats.rate<<'\n';}
 // Full output quantization, saturation, movie override, menu voices, driver
 // voices and BGM together through the production MenuAudio::mix.
 std::vector<std::uint8_t> pak;unsigned rng=87;
 for(auto [id,size]:{std::pair{0u,47512u},{1u,29016u},{64u,47460u}}){word(pak,id);word(pak,size);for(unsigned j=0;j<size/2;++j){rng=rng*1664525u+1013904223u;word(pak,rng>>16,2);}}word(pak,~0u);word(pak,~0u);
 PcSound voices;seed(voices);MenuAudio audio;std::string error;need(audio.load(pak,error),error);audio.bind_driver(&voices);need(audio.command(0x801,error),error);need(audio.command(0x1800,error),error);need(audio.play_music(wave(44100,2,1777),true,error),error);
 std::vector<std::int16_t> pcm;
 for(unsigned k=0;k<48;++k){if(k==10)need(audio.queue_movie({32767,-32768,100,-100,0,0},error),error);need(audio.mix(chunks[k%8],pcm,error),error);dump(pcmout,pcm);}
 state<<"menu "<<audio.stats.mixed_frames<<' '<<audio.stats.starts<<' '<<audio.stats.movie_frames<<' '<<audio.active_voices()<<'\n';
 auto us=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count();
 std::printf("Audio reference fixture complete: %lld host us; PCM and state written\n",(long long)us);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
