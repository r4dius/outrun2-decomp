#include "enhancements/gpu_backend.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/frame_rate.hpp"
#include "enhancements/fsr.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace outrun::enhancements {
std::vector<std::uint32_t> frame_rates_for_refresh(double refresh_hz){
    if(!std::isfinite(refresh_hz)||refresh_hz<1.0)return {60,120};   // unknown: as before
    const auto top=std::uint32_t(std::lround(refresh_hz));
    std::vector<std::uint32_t> out{60};
    for(std::uint32_t r:{120u,144u,165u,180u,200u,240u,280u,300u,360u,480u,500u,540u,600u,720u,1000u})if(r<top)out.push_back(r);
    if(top>60u)out.push_back(top);
    return out;
}
std::uint32_t GpuVideoBackend::effective_rate(const VideoSettings& s)const{
    if(s.frame_rate==FrameRateUnlimited)return FrameRateUnlimitedPace;
    if(s.frame_rate!=FrameRateScreen)return s.frame_rate;
    const double hz=screen_?screen_():0.0;
    return std::isfinite(hz)&&hz>=1.0?std::uint32_t(std::lround(hz)):60u;
}
void GpuVideoBackend::set_frame_rates_for_screen(RefreshQuery refresh,RatePush pace,bool unlimited){
    screen_=std::move(refresh);
    auto rates=frame_rates_for_refresh(screen_?screen_():0.0);
    if(screen_&&screen_()>=1.0)rates.push_back(FrameRateScreen);   // SCREEN, then UNLIMITED: last
    if(unlimited)rates.push_back(FrameRateUnlimited);
    set_frame_rates(std::move(rates),std::move(pace));
}
GpuVideoBackend::GpuVideoBackend(std::string path,const VideoSettings& start):path_(std::move(path)),saved_rate_(start.frame_rate),saved_generation_(start.fsr.frame_generation),loaded_aa_(start.antialiasing),loaded_wide_(start.wide){
#if !OR2_ENHANCEMENTS
    path_.clear();   // the original game: options.ini is never written
#endif
    settings_=supported(start);}
std::vector<TransparencyAa> GpuVideoBackend::transparency_aa_modes()const{
    auto modes=VideoBackend::transparency_aa_modes();
    if(!transparency_sample_)modes.pop_back();
    return modes;
}
void GpuVideoBackend::set_wide_aspects(std::vector<WideAspect> aspects){
    wide_aspects_=aspects.empty()?std::vector<WideAspect>{WideAspect::R16x9}:std::move(aspects);
    settings_.wide=loaded_wide_;settings_=supported(settings_);push();
}
void GpuVideoBackend::set_output_aspect(float aspect){
    output_aspect_=aspect>=16.f/9.f*0.99f?aspect:16.f/9.f;screen_aspect_=aspect>0.f?aspect:0.f;settings_=supported(settings_);push();
}
void GpuVideoBackend::set_msaa_available(bool x2,bool x4){
    msaa2_=x2;msaa4_=x4;settings_.antialiasing=loaded_aa_;settings_=supported(settings_);push();
}
std::vector<Antialiasing> GpuVideoBackend::antialiasing_modes()const{
#if !OR2_ENHANCEMENTS
    std::vector<Antialiasing> modes{Antialiasing::Off};
#else
    std::vector<Antialiasing> modes{Antialiasing::Off,Antialiasing::Fxaa};
#endif
    if(msaa2_)modes.push_back(Antialiasing::Msaa2x);if(msaa4_)modes.push_back(Antialiasing::Msaa4x);
    for(auto version:fsr_versions_)modes.push_back(fsr_antialiasing(version));
    return modes;
}
void GpuVideoBackend::set_fsr_versions(std::vector<FsrVersion> versions,FsrPush push){
    fsr_versions_.clear();fsr_push_=std::move(push);
#if !OR2_ENHANCEMENTS
    versions.clear();   // the original game: no upscaler
#endif
    if(fsr_push_)for(auto v:versions)if((v==FsrVersion::Fsr31||v==FsrVersion::Fsr4Int8||v==FsrVersion::Dlss||v==FsrVersion::MetalFx)&&std::find(fsr_versions_.begin(),fsr_versions_.end(),v)==fsr_versions_.end())fsr_versions_.push_back(v);
    // Restore an older saved FSR selection to the supported temporal adapter.
    // Explicit unsupported selections in apply() still follow supported().
    if(loaded_aa_==Antialiasing::Fsr4Int8&&
       std::find(fsr_versions_.begin(),fsr_versions_.end(),FsrVersion::Fsr4Int8)==fsr_versions_.end()&&
       std::find(fsr_versions_.begin(),fsr_versions_.end(),FsrVersion::Fsr31)!=fsr_versions_.end())loaded_aa_=Antialiasing::Fsr31;
    settings_.antialiasing=loaded_aa_;settings_=supported(settings_);this->push();
}
void GpuVideoBackend::set_dlss_generation(unsigned max_factor){
    dlss_generation_max_=OR2_ENHANCEMENTS&&max_factor>=2?std::min(max_factor,4u):0u;
    set_frame_generation_available(frame_generation_);
}
void GpuVideoBackend::set_frame_generation_available(bool available){
    frame_generation_=available&&OR2_ENHANCEMENTS;settings_.fsr.frame_generation=saved_generation_;settings_=supported(settings_);push();
    if(pace_){set_display_rate(settings_.fsr.frame_generation?60u:effective_rate(settings_));pace_(effective_rate(settings_));}
}
void GpuVideoBackend::set_graphics_apis(std::vector<std::pair<std::string,std::string>> key_names,std::uint8_t launch,ApiPush switch_api){
    apis_=std::move(key_names);launch_api_=launch;settings_.api=launch;switch_api_=std::move(switch_api);settings_=supported(settings_);
}
std::vector<std::string> GpuVideoBackend::graphics_apis()const{std::vector<std::string> out;for(const auto& a:apis_)out.push_back(a.second);return out;}
void GpuVideoBackend::attach(Push push){push_=std::move(push);this->push();}
void GpuVideoBackend::set_frame_rates(std::vector<std::uint32_t> rates,RatePush pace){
#if !OR2_ENHANCEMENTS
    rates.clear();   // the original game: 60 frames per second
#endif
    rates_=rates.empty()?std::vector<std::uint32_t>{60}:std::move(rates);settings_.frame_rate=saved_rate_;settings_.fsr.frame_generation=saved_generation_;settings_=supported(settings_);
    pace_=std::move(pace);
    // Without a pacing call the display mode is chosen at launch: a new rate
    // applies at the next one.
    start_rate_=effective_rate(settings_);set_display_rate(settings_.fsr.frame_generation?60u:start_rate_);
    if(pace_)pace_(start_rate_);push();}
VideoSettings GpuVideoBackend::supported(VideoSettings s)const{
#if !OR2_ENHANCEMENTS
    s.widescreen=false;s.frame_rate=60;s.fsr=FsrSettings{};   // the PC's 4:3 screen at 60 fps
#endif
    if(s.aspect_screen&&screen_aspect_>0.f)screen_shape(s,screen_aspect_,wide_aspects_);   // ASPECT RATIO Screen (once the port gave the screen)
    if(std::find(wide_aspects_.begin(),wide_aspects_.end(),s.wide)==wide_aspects_.end())s.wide=WideAspect::R16x9;
    s.resolution=resolution_at(nearest_height(heights(),s.resolution.height),s,output_aspect_);
    const auto modes=antialiasing_modes();
    if(std::find(modes.begin(),modes.end(),s.antialiasing)==modes.end())s.antialiasing=Antialiasing::Off;
    // PC / Mac (set_frame_rates_for_screen): a rate the screen no longer offers becomes the highest
    // one at or below it. Consoles keep their fixed list: another value is the first (60), as before.
    if(std::find(rates_.begin(),rates_.end(),s.frame_rate)==rates_.end()){
        std::uint32_t best=rates_.front();
        if(screen_)for(auto r:rates_)if(r!=FrameRateScreen&&r!=FrameRateUnlimited&&r<=s.frame_rate&&r>best)best=r;
        s.frame_rate=best;
    }
    s.fsr.version=fsr_version(s.antialiasing);
    // Frame generation: FSR 3.1's (2x, 120 fps) with the FSR upscalers, DLSS's (2x .. 4x, 60 times
    // the factor) with DLSS; none with MetalFX. The frame rate shown is 60 times the factor.
    {   const bool dlss=s.fsr.version==FsrVersion::Dlss;
        const unsigned factor=dlss?std::clamp(unsigned(s.fsr.frame_generation_factor),2u,4u):2u;
        const bool offered=dlss?dlss_generation_max_>=factor:frame_generation_&&s.fsr.version!=FsrVersion::Off&&s.fsr.version!=FsrVersion::MetalFx;
        if(!offered||effective_rate(s)!=60u*factor)s.fsr.frame_generation=false;
        s.fsr.frame_generation_factor=std::uint8_t(factor);
    }
    if(s.api>=apis_.size())s.api=launch_api_;
    if(s.fsr.fsr4_max_height!=0&&s.fsr.fsr4_max_height!=1080&&s.fsr.fsr4_max_height!=1440)s.fsr.fsr4_max_height=1080;
    if(unsigned(s.fsr.quality)>unsigned(FsrQuality::UltraPerformance))s.fsr.quality=FsrQuality::NativeAA;
    // MetalFX spatial only upscales: no Native AA preset.
    if(s.fsr.version==FsrVersion::MetalFx&&s.fsr.quality==FsrQuality::NativeAA)s.fsr.quality=FsrQuality::Quality;
    if(!std::isfinite(s.fsr.sharpness)||s.fsr.sharpness<0||s.fsr.sharpness>1)s.fsr.sharpness=0.2f;
    return s;
}
void GpuVideoBackend::push()const{
    const auto render=render_size(settings_.resolution,settings_);
    if(push_)push_(render.width,render.height,settings_.widescreen,
        settings_.antialiasing==Antialiasing::Msaa4x?4u:settings_.antialiasing==Antialiasing::Msaa2x?2u:1u,
        settings_.antialiasing==Antialiasing::Fxaa);
    if(fsr_push_)fsr_push_(settings_.fsr);
}
void GpuVideoBackend::apply(const VideoSettings& s){
    settings_=supported(s);loaded_aa_=settings_.antialiasing;loaded_wide_=settings_.wide;saved_generation_=settings_.fsr.frame_generation;push();
    if(pace_){set_display_rate(settings_.fsr.frame_generation?60u:effective_rate(settings_));pace_(effective_rate(settings_));}
    const bool switching_api=switch_api_&&settings_.api!=launch_api_&&settings_.api<apis_.size();
    if(!path_.empty()){
        std::vector<std::pair<std::string,std::string>> values{{"widescreen",settings_.widescreen?"1":"0"},{"aspect",aspect_label(settings_)},
        {"resolution",resolution_key(settings_.resolution)},{"antialiasing",antialiasing_key(settings_.antialiasing)},
        {"framerate",settings_.frame_rate==FrameRateScreen?std::string("screen"):settings_.frame_rate==FrameRateUnlimited?std::string("unlimited"):std::to_string(settings_.frame_rate)},
        {"fsr_quality",fsr_quality_key(settings_.fsr.quality)},
        {"fsr4_max_height",std::to_string(settings_.fsr.fsr4_max_height)},
        {"frame_generation",settings_.fsr.frame_generation?"1":"0"},
        {"frame_generation_factor",std::to_string(unsigned(settings_.fsr.frame_generation_factor))},
        {"fsr_sharpening",settings_.fsr.sharpening?"1":"0"},
        {"fsr_sharpness",std::to_string(settings_.fsr.sharpness)}};
        if(settings_.api<apis_.size())values.emplace_back("api",apis_[settings_.api].first);
        if(display_push_&&!switching_api)values.emplace_back("display",settings_.fullscreen?"fullscreen":"window");
        write_options(path_,values);
    }
    if(switching_api&&switch_api_(settings_.api))launch_api_=settings_.api;
    if(display_push_){
        // Preserve what an API-switch callback observes on disk. Ordinary
        // setting changes persist all keys together without extra rewrites.
        if(switching_api&&!path_.empty())write_options(path_,{{"display",settings_.fullscreen?"fullscreen":"window"}});
        if(settings_.fullscreen!=shown_fullscreen_){shown_fullscreen_=settings_.fullscreen;display_push_(settings_.fullscreen);}
    }
}
void GpuVideoBackend::set_display_mode(DisplayPush push){
    display_push_=std::move(push);shown_fullscreen_=settings_.fullscreen;
    if(display_push_)display_push_(settings_.fullscreen);
}
void GpuVideoBackend::display_mode_changed(bool fullscreen){
    settings_.fullscreen=shown_fullscreen_=fullscreen;
    if(!path_.empty())write_options(path_,{{"display",fullscreen?"fullscreen":"window"}});
}
bool GpuVideoBackend::parse_option(const std::string& key,const std::string& value,VideoSettings& s){
#if !OR2_ENHANCEMENTS
    (void)key;(void)value;(void)s;return false;   // the original game reads no options.ini
#endif
    // An explicit aspect= wins over widescreen= in any order; widescreen=0 alone is 4:3.
    if(key=="widescreen"){if(!s.aspect_set)s.widescreen=std::strtoul(value.c_str(),nullptr,10)!=0;return true;}
    if(key=="aspect")return parse_aspect(value,s);
    if(is_tweak_option(key,value))return true;                              // read at boot by tweaks_load (skip_logos too)
    if(key=="resolution")return parse_resolution(value,s.resolution);
    // display: fullscreen (borderless, the default) or window.
    if(key=="display"){if(value.rfind("full",0)==0){s.fullscreen=true;return true;}if(value.rfind("window",0)==0){s.fullscreen=false;return true;}return false;}
    if(key=="antialiasing"){if(!parse_antialiasing(value,s.antialiasing))return false;s.fsr.version=fsr_version(s.antialiasing);return true;}
    if(key!="fsr"&&parse_fsr_option(key,value,s.fsr))return true;
    // framerate: 60 .. 2000, screen (the monitor's refresh) or unlimited; the backend then keeps what the screen offers.
    if(key=="framerate"){
        if(value.rfind("screen",0)==0){s.frame_rate=FrameRateScreen;return true;}
        if(value.rfind("unlimited",0)==0){s.frame_rate=FrameRateUnlimited;return true;}
        const auto r=std::strtoul(value.c_str(),nullptr,10);if(r<60||r>2000)return false;s.frame_rate=std::uint32_t(r);return true;}
    return false;
}
}
