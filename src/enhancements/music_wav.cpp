#include "enhancements/music_wav.hpp"
#include "enhancements/tweaks.hpp"
#include <algorithm>
#include <cstring>

namespace outrun::enhancements {
namespace {
std::uint32_t u32(const std::vector<std::uint8_t>& f,std::size_t o){
    return std::uint32_t(f[o])|std::uint32_t(f[o+1])<<8|std::uint32_t(f[o+2])<<16|std::uint32_t(f[o+3])<<24;}
std::uint32_t u16(const std::vector<std::uint8_t>& f,std::size_t o){return std::uint32_t(f[o])|std::uint32_t(f[o+1])<<8;}
std::int16_t sample(const std::vector<std::uint8_t>& f,const WavInfo& w,std::size_t o){
    if(w.bits==16u)return std::int16_t(std::uint16_t(f[o])|std::uint16_t(f[o+1])<<8);
    if(w.bits==24u)return std::int16_t(std::uint16_t(f[o+1])|std::uint16_t(f[o+2])<<8);
    float v;std::memcpy(&v,f.data()+o,4);v=std::clamp(v,-1.f,1.f);return std::int16_t(v*32767.f);
}
}
bool music_wav_parse(const std::vector<std::uint8_t>& f,WavInfo& w){
    w=WavInfo{};
    if(f.size()<12||std::memcmp(f.data(),"RIFF",4)||std::memcmp(f.data()+8,"WAVE",4))return false;
    bool fmt=false;
    for(std::size_t o=12;o+8<=f.size();){
        const std::uint32_t size=u32(f,o+4);const std::size_t body=o+8;
        if(!std::memcmp(f.data()+o,"fmt ",4)&&size>=16&&body+size<=f.size()){
            w.format=u16(f,body);w.channels=u16(f,body+2);w.rate=u32(f,body+4);w.bits=u16(f,body+14);
            if(w.format==0xfffeu&&size>=26)w.format=u16(f,body+24);   // WAVE_FORMAT_EXTENSIBLE: the sub-format
            fmt=true;
        }else if(!std::memcmp(f.data()+o,"data",4)){
            w.data=body;w.size=std::min<std::size_t>(size,f.size()-body);break;
        }
        if(body+size>f.size())return false;
        o=body+size+(size&1u);
    }
    const bool pcm=(w.format==1u&&(w.bits==16u||w.bits==24u))||(w.format==3u&&w.bits==32u);
    if(!fmt||!w.size||!pcm||w.channels<1||w.channels>2||w.rate<8000||w.rate>192000)return false;
    w.size-=w.size%(w.channels*w.bits/8u);
    return w.size!=0;
}
std::size_t music_wav_decode(const std::vector<std::uint8_t>& f,const WavInfo& w,std::size_t at,std::size_t frames,
                             std::vector<std::int16_t>& out){
    const std::size_t bytes=w.bits/8u,frame=w.channels*bytes;
    for(std::size_t n=0;n<frames&&at+frame<=w.size;++n,at+=frame){
        const std::size_t o=w.data+at;
        const std::int16_t l=sample(f,w,o),r=w.channels==2u?sample(f,w,o+bytes):l;
        out.push_back(l);out.push_back(r);
    }
    return at;
}
std::vector<std::string> music_custom_names(const std::string& track){
    if(!tweak_on(Tweak::MusicWav))return {};
    const auto dot=track.rfind('.');if(dot==std::string::npos)return {};
    std::string ext=track.substr(dot);for(auto& c:ext)c=char(c>='A'&&c<='Z'?c-'A'+'a':c);
    if(ext!=".ogg")return {};
    const std::string stem=track.substr(0,dot);
    return {stem+".flac",stem+".wav"};
}
}
