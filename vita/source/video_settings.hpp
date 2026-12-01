#pragma once
#include "enhancements/video.hpp"
#include <cstdio>
#include <functional>
#include <string>
#include <utility>

namespace outrun::vita_runtime {
inline enhancements::Resolution vita_resolution(std::uint32_t height,bool wide){
    if(wide&&height==544u)return {960u,544u};
    return enhancements::resolution_at(height,wide);
}
class VitaVideoBackend final:public enhancements::VideoBackend {
public:
    using Push=std::function<void(const enhancements::VideoSettings&)>;
    VitaVideoBackend(std::string path,std::uint32_t height,std::uint32_t rate,bool wide,
                     enhancements::Antialiasing aa,bool fxaa_available)
        :path_(std::move(path)),fxaa_available_(fxaa_available){
        settings_.widescreen=wide;settings_.wide=enhancements::WideAspect::R16x9;
        settings_.resolution=vita_resolution(supported(height),wide);
        settings_.frame_rate=rate==60u?60u:30u;
        settings_.antialiasing=fxaa_available_&&aa==enhancements::Antialiasing::Fxaa?aa:enhancements::Antialiasing::Off;
    }
    void attach(Push p){push_=std::move(p);if(push_)push_(settings_);}
    bool widescreen_available()const override{return true;}
    std::vector<enhancements::WideAspect> wide_aspects()const override{return {enhancements::WideAspect::R16x9};}
    std::vector<std::uint32_t> heights()const override{return {360,480,544};}
    std::vector<enhancements::Antialiasing> antialiasing_modes()const override{
        return fxaa_available_?std::vector<enhancements::Antialiasing>{enhancements::Antialiasing::Off,enhancements::Antialiasing::Fxaa}:
                              std::vector<enhancements::Antialiasing>{enhancements::Antialiasing::Off};
    }
    std::vector<std::uint32_t> frame_rates()const override{return {30,60};}
    std::optional<enhancements::VideoSettings> default_settings()const override{
        enhancements::VideoSettings s;s.widescreen=true;s.wide=enhancements::WideAspect::R16x9;
        s.resolution=vita_resolution(544,true);s.frame_rate=60;return s;
    }
    enhancements::VideoSettings current()const override{return settings_;}
    void apply(const enhancements::VideoSettings& s)override{
        settings_.widescreen=s.widescreen;settings_.wide=enhancements::WideAspect::R16x9;
        settings_.resolution=vita_resolution(supported(s.resolution.height),settings_.widescreen);
        settings_.frame_rate=s.frame_rate==60u?60u:30u;
        settings_.antialiasing=fxaa_available_&&s.antialiasing==enhancements::Antialiasing::Fxaa?s.antialiasing:enhancements::Antialiasing::Off;
        if(push_)push_(settings_);
        save();
    }
    std::uint32_t supported(std::uint32_t h)const{for(auto v:heights())if(v==h)return h;return 544;}
private:
    void save()const{
        std::string text,line;
        if(std::FILE* f=std::fopen(path_.c_str(),"rb")){char b[256];while(std::fgets(b,sizeof b,f)){line=b;
            if(line.rfind("resolution=",0)!=0&&line.rfind("framerate=",0)!=0&&line.rfind("widescreen=",0)!=0&&line.rfind("antialiasing=",0)!=0)text+=line;
        }std::fclose(f);}
        if(!text.empty()&&text.back()!='\n')text+='\n';
        text+="resolution="+enhancements::resolution_label(settings_.resolution)+"\n";
        text+="framerate="+std::to_string(settings_.frame_rate)+"\n";
        text+=std::string("widescreen=")+(settings_.widescreen?"1":"0")+"\n";
        text+=std::string("antialiasing=")+enhancements::antialiasing_key(settings_.antialiasing)+"\n";
        if(std::FILE* f=std::fopen(path_.c_str(),"wb")){std::fputs(text.c_str(),f);std::fclose(f);}
    }
    std::string path_;bool fxaa_available_{};enhancements::VideoSettings settings_;Push push_;
};
}
