#include "enhancements/fsr.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace outrun::enhancements {
FsrVersion fsr_version(Antialiasing aa){
    return aa==Antialiasing::Fsr31?FsrVersion::Fsr31:aa==Antialiasing::Fsr4Int8?FsrVersion::Fsr4Int8:
        aa==Antialiasing::Dlss?FsrVersion::Dlss:aa==Antialiasing::MetalFx?FsrVersion::MetalFx:FsrVersion::Off;
}
Antialiasing fsr_antialiasing(FsrVersion version){
    return version==FsrVersion::Fsr31?Antialiasing::Fsr31:version==FsrVersion::Fsr4Int8?Antialiasing::Fsr4Int8:
        version==FsrVersion::Dlss?Antialiasing::Dlss:version==FsrVersion::MetalFx?Antialiasing::MetalFx:Antialiasing::Off;
}
const char* fsr_quality_label(FsrQuality q){
    switch(q){case FsrQuality::NativeAA:return "Native AA";case FsrQuality::Quality:return "Quality";
    case FsrQuality::Balanced:return "Balanced";case FsrQuality::Performance:return "Performance";
    case FsrQuality::UltraPerformance:return "Ultra Performance";default:return "Native AA";}
}
const char* fsr_quality_label(FsrQuality q,FsrVersion v){
    return v==FsrVersion::Dlss&&q==FsrQuality::NativeAA?"DLAA":fsr_quality_label(q);
}
const char* fsr_version_key(FsrVersion v){
    switch(v){case FsrVersion::Fsr31:return "fsr3.1";case FsrVersion::Fsr4Int8:return "fsr4-int8";case FsrVersion::Dlss:return "dlss";case FsrVersion::MetalFx:return "metalfx";default:return "off";}
}
const char* fsr_quality_key(FsrQuality q){
    switch(q){case FsrQuality::NativeAA:return "native-aa";case FsrQuality::Balanced:return "balanced";
    case FsrQuality::Performance:return "performance";case FsrQuality::UltraPerformance:return "ultra-performance";default:return "quality";}
}
bool parse_fsr_option(const std::string& key,const std::string& value,FsrSettings& s){
    if(key=="fsr"){
        for(const auto v:{FsrVersion::Off,FsrVersion::Fsr31,FsrVersion::Fsr4Int8,FsrVersion::Dlss,FsrVersion::MetalFx})
            if(value==fsr_version_key(v)){s.version=v;return true;}
    }else if(key=="frame_generation"){
        if(value=="0"||value=="1"){s.frame_generation=value=="1";return true;}
    }else if(key=="frame_generation_factor"){
        if(value=="2"||value=="3"||value=="4"){s.frame_generation_factor=std::uint8_t(value[0]-'0');return true;}
    }else if(key=="fsr4_max_height"){
        if(value=="0"||value=="1080"||value=="1440"){s.fsr4_max_height=std::uint32_t(std::strtoul(value.c_str(),nullptr,10));return true;}
    }else if(key=="fsr_quality"){
        for(const auto q:{FsrQuality::NativeAA,FsrQuality::Quality,FsrQuality::Balanced,FsrQuality::Performance,FsrQuality::UltraPerformance})
            if(value==fsr_quality_key(q)){s.quality=q;return true;}
    }else if(key=="fsr_sharpening"){
        if(value=="0"||value=="1"){s.sharpening=value=="1";return true;}
    }else if(key=="fsr_sharpness"){
        if(value.empty())return false;
        char* end{};const float f=std::strtof(value.c_str(),&end);
        if(end!=value.c_str()&&!*end&&std::isfinite(f)&&f>=0.f&&f<=1.f){s.sharpness=f;return true;}
    }
    return false;
}
Resolution fsr_processing_resolution(Resolution output,const FsrSettings& settings){
    if(settings.version!=FsrVersion::Fsr4Int8||!settings.fsr4_max_height||output.height<=settings.fsr4_max_height)return output;
    const auto h=settings.fsr4_max_height;
    const auto w=std::uint32_t((std::uint64_t(output.width)*h/output.height)&~std::uint64_t(1));
    return {w,h};
}
Resolution fsr_render_resolution(Resolution out,FsrQuality quality){
    double ratio=1.5;
    switch(quality){case FsrQuality::NativeAA:ratio=1.;break;case FsrQuality::Balanced:ratio=1.7;break;
    case FsrQuality::Performance:ratio=2.;break;case FsrQuality::UltraPerformance:ratio=3.;break;default:break;}
    return {std::uint32_t(out.width/ratio),std::uint32_t(out.height/ratio)};
}
Resolution fsr_render_resolution(Resolution out,FsrQuality quality,FsrVersion version){
    if(version!=FsrVersion::Dlss||quality!=FsrQuality::Balanced)return fsr_render_resolution(out,quality);
    constexpr double DlssBalanced=1.72;                          // DLSS: 1.5 / 1.72 / 2 / 3, DLAA native
    return {std::uint32_t(out.width/DlssBalanced),std::uint32_t(out.height/DlssBalanced)};
}
unsigned fsr_jitter_phase_count(Resolution render,Resolution output){
    if(!render.width||!output.width)return 0;
    const double ratio=double(output.width)/render.width;
    return unsigned(std::clamp(8.*ratio*ratio,1.,4096.));
}
namespace {
float halton(unsigned index,unsigned base){
    float result=0.f,factor=1.f;
    while(index){factor/=float(base);result+=factor*float(index%base);index/=base;}
    return result;
}
bool extent(Resolution r){return r.width>=16&&r.height>=16&&r.width<=8192&&r.height<=8192;}
}
FsrJitter fsr_jitter(unsigned index,unsigned phases){
    if(!phases)return {};
    const auto sample=index%phases+1;
    return {halton(sample,2)-.5f,halton(sample,3)-.5f};
}
bool FsrTemporal::prepare(const FsrFrameInfo& f,FsrPreparedFrame& out,std::string& error){
    error.clear();out={};++ticket_;
    if(!extent(f.render)||!extent(f.output)||f.render.width>f.output.width||f.render.height>f.output.height){error="Invalid FSR render/output dimensions";return false;}
    if(!f.motion_vectors_valid){error="FSR requires valid object and camera motion vectors";return false;}
    if(!std::isfinite(f.delta_ms)||f.delta_ms<=0||!std::isfinite(f.camera_near)||f.camera_near<=0||
       !std::isfinite(f.camera_far)||f.camera_far<=f.camera_near||!std::isfinite(f.vertical_fov)||f.vertical_fov<=0||f.vertical_fov>=3.14159265f||
       !std::isfinite(f.pre_exposure)||f.pre_exposure<=0||!std::isfinite(f.world_to_meters)||f.world_to_meters<=0){error="Invalid FSR camera, exposure or frame timing";return false;}
    const bool reset=!valid_||f.camera_cut||f.render!=render_||f.output!=output_||f.sequence!=sequence_+1;
    out={f,fsr_jitter(reset?0:phase_,fsr_jitter_phase_count(f.render,f.output)),reset,ticket_};
    return true;
}
bool FsrTemporal::commit(const FsrPreparedFrame& f){
    if(!f.ticket||f.ticket!=ticket_)return false;
    render_=f.info.render;output_=f.info.output;sequence_=f.info.sequence;
    phase_=(f.reset?1:phase_+1)%fsr_jitter_phase_count(render_,output_);valid_=true;
    ++ticket_;return true;
}
void FsrTemporal::invalidate(){valid_=false;phase_=0;++ticket_;}
}
