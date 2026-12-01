#include "enhancements/video.hpp"
#include "enhancements/tweaks.hpp"
#include "platform/pc_glare.hpp"
#include <iterator>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace outrun::enhancements {
namespace {
VideoBackend* g_backend{};
const char* g_menu_profile{};
std::string trim(std::string s){
    while(!s.empty()&&(s.back()=='\r'||s.back()=='\n'||s.back()==' '||s.back()=='\t'))s.pop_back();
    std::size_t i=0;while(i<s.size()&&(s[i]==' '||s[i]=='\t'))++i;
    return s.substr(i);
}
}
std::vector<TransparencyAa> VideoBackend::transparency_aa_modes()const{
    return {TransparencyAa::Off,TransparencyAa::Sample};
}
void set_video_backend(VideoBackend* backend,const char* profile){g_backend=backend;g_menu_profile=profile;}
const char* video_menu_profile(){return g_backend&&g_backend->menu_profile()?g_backend->menu_profile():g_menu_profile;}
VideoBackend* video_backend(){return g_backend;}

Resolution resolution_at(std::uint32_t height,bool widescreen){
    const std::uint32_t width=widescreen?(height*16u+8u)/9u:height*4u/3u;
    return {(width+1u)&~1u,height};
}
float wide_ratio(WideAspect a){
    return a==WideAspect::R32x9?32.f/9.f:a==WideAspect::R21x9?64.f/27.f:a==WideAspect::R16x10?16.f/10.f:16.f/9.f;
}
void screen_shape(VideoSettings& s,float screen_aspect,const std::vector<WideAspect>& wide){
    s.aspect_screen=true;
    if(!(screen_aspect>0.f))return;
    if(screen_aspect<1.45f||wide.empty()){s.widescreen=false;return;}
    // The widest listed shape that fits the screen (within 1 %), else the narrowest listed.
    WideAspect best=wide.front();bool fits=false;
    for(auto a:wide){const float r=wide_ratio(a);
        if(r<=screen_aspect*1.01f){if(!fits||r>wide_ratio(best)){best=a;fits=true;}}
        else if(!fits&&r<wide_ratio(best))best=a;}
    s.widescreen=true;s.wide=best;
}
float aspect_ratio(const VideoSettings& s){return s.widescreen?wide_ratio(s.wide):4.f/3.f;}
namespace {
std::uint32_t even(double v){return std::uint32_t(std::lround(v/2.0))*2u;}
constexpr float WideTolerance=1.01f;   // 16:9 back buffers are 854x480 (1.779)
}
Resolution resolution_at(std::uint32_t height,const VideoSettings& s,float output_aspect){
    if(!s.widescreen||s.wide==WideAspect::R16x9)return resolution_at(height,s.widescreen);
    if(s.wide==WideAspect::R16x10)return {even(double(height)*16.0/10.0),height};   // narrower than 16:9: its own width
    if(output_aspect>0.f&&wide_ratio(s.wide)>output_aspect*WideTolerance){
        if(output_aspect<=16.f/9.f*WideTolerance)return resolution_at(height,true);
        return {even(double(height)*output_aspect),height};
    }
    const std::uint32_t width=s.wide==WideAspect::R32x9?(height*32u+4u)/9u:(height*64u+13u)/27u;
    return {(width+1u)&~1u,height};
}
Resolution render_size(const Resolution& output,const VideoSettings& s){
    if(!s.widescreen||!output.height)return output;
    const double ratio=wide_ratio(s.wide);
    if(ratio<=double(output.width)/output.height*WideTolerance)return output;
    return {output.width,even(output.width/ratio)};
}
FrameLayout frame_layout(std::uint32_t bw,std::uint32_t bh,bool widescreen,float output_aspect,std::uint32_t fw,std::uint32_t fh){
    if(!widescreen){const std::uint32_t w=fh*4u/3u;return {fw,std::int32_t((fw-w)/2u),0,std::int32_t(w),std::int32_t(fh)};}
    // Narrower than 16:9 (16:10): the frame takes the picture's width, so a 16:10 screen shows it
    // whole and a 16:9 one between bars at the sides (the frame keeps its shape on the output).
    if(bw&&bh&&std::uint64_t(bw)*9u*51u<std::uint64_t(bh)*16u*50u){
        const std::uint32_t w=std::uint32_t((std::uint64_t(fh)*bw/bh+1u)&~1ull);
        return {w,0,0,std::int32_t(w),std::int32_t(fh)};
    }
    if(!bw||!bh||std::uint64_t(bw)*9u*50u<=std::uint64_t(bh)*16u*51u)return {fw,0,0,std::int32_t(fw),std::int32_t(fh)};
    const double a=double(bw)/bh;
    if(double(output_aspect)*WideTolerance>=a){   // a real ultrawide output: the frame takes the picture's width
        const std::uint32_t w=std::uint32_t((std::uint64_t(fh)*bw/bh+1u)&~1ull);
        return {w,0,0,std::int32_t(w),std::int32_t(fh)};
    }
    const std::uint32_t w=output_aspect<=16.f/9.f*WideTolerance?fw:std::max(fw,even(fh*double(output_aspect)));
    const std::uint32_t h=std::min(fh,even(w/a));
    return {w,0,std::int32_t((fh-h)/2u),std::int32_t(w),std::int32_t(h)};
}
const char* wide_label(WideAspect a){return a==WideAspect::R32x9?"32:9":a==WideAspect::R21x9?"21:9":a==WideAspect::R16x10?"16:10":"16:9";}
const char* aspect_label(const VideoSettings& s){return s.aspect_screen?"screen":s.widescreen?wide_label(s.wide):"4:3";}
const char* aspect_name(bool widescreen,WideAspect a){
    static constexpr const char* Names[]{"4:3 Original","16:9 Wide","21:9 Ultra Wide","32:9 Ultra Wide+","16:10 Wide"};
    return widescreen?Names[1+unsigned(a)]:Names[0];
}
bool parse_aspect(const std::string& value,VideoSettings& s){
    const auto v=trim(value);
    if(v=="screen"){s.aspect_screen=true;s.aspect_set=true;return true;}   // the shape follows at supported()
    if(v=="4:3"){s.widescreen=false;s.aspect_set=true;s.aspect_screen=false;return true;}
    for(auto a:{WideAspect::R16x9,WideAspect::R21x9,WideAspect::R32x9,WideAspect::R16x10})if(v==wide_label(a)){s.widescreen=true;s.wide=a;s.aspect_set=true;s.aspect_screen=false;return true;}
    return false;
}
float wide_screen_width(float height){
    const auto a=g_backend?g_backend->current().wide:WideAspect::R16x9;
    return a==WideAspect::R32x9?height*32.f/9.f:a==WideAspect::R21x9?height*64.f/27.f:a==WideAspect::R16x10?height*16.f/10.f:height*16.f/9.f;
}
float output_aspect(){return g_backend?g_backend->output_aspect():16.f/9.f;}
std::string resolution_label(const Resolution& r){return std::to_string(r.width)+"x"+std::to_string(r.height);}
const char* antialiasing_label(Antialiasing a){
    switch(a){
    case Antialiasing::Msaa2x:return "MSAA 2x";
    case Antialiasing::Msaa4x:return "MSAA 4x";
    case Antialiasing::Fxaa:return "FXAA";
    case Antialiasing::Fsr31:return "FSR 3.1";
    case Antialiasing::Fsr4Int8:return "FSR 4 INT8";
    case Antialiasing::Dlss:return "DLSS";
    case Antialiasing::MetalFx:return "MetalFX";
    default:return "Off";
    }
}
Antialiasing supported_antialiasing(const std::vector<Antialiasing>& modes,Antialiasing want){
    auto has=[&](Antialiasing a){return std::find(modes.begin(),modes.end(),a)!=modes.end();};
    if(modes.empty()||has(want))return want;
    if(want==Antialiasing::Msaa4x&&has(Antialiasing::Msaa2x))return Antialiasing::Msaa2x;
    return modes.front();
}
std::string gpu_clock_label(std::uint32_t mhz){return mhz?std::to_string(mhz)+" MHz":"Normal";}
const char* antialiasing_key(Antialiasing a){
    switch(a){
    case Antialiasing::Msaa2x:return "msaa2";
    case Antialiasing::Msaa4x:return "msaa4";
    case Antialiasing::Fxaa:return "fxaa";
    case Antialiasing::Fsr31:return "fsr3.1";
    case Antialiasing::Fsr4Int8:return "fsr4-int8";
    case Antialiasing::Dlss:return "dlss";
    case Antialiasing::MetalFx:return "metalfx";
    default:return "off";
    }
}
bool parse_antialiasing(const std::string& value,Antialiasing& out){
    const auto v=trim(value);
    if(v=="off"||v=="0"){out=Antialiasing::Off;return true;}
    if(v=="msaa2"||v=="2"){out=Antialiasing::Msaa2x;return true;}
    if(v=="msaa4"||v=="4"){out=Antialiasing::Msaa4x;return true;}
    if(v=="fxaa"){out=Antialiasing::Fxaa;return true;}
    if(v=="fsr3.1"){out=Antialiasing::Fsr31;return true;}
    if(v=="fsr4-int8"){out=Antialiasing::Fsr4Int8;return true;}
    if(v=="dlss"){out=Antialiasing::Dlss;return true;}
    if(v=="metalfx"){out=Antialiasing::MetalFx;return true;}
    return false;
}
bool parse_resolution(const std::string& value,Resolution& out){
    const auto v=trim(value);const auto x=v.find('x');
    if(x==std::string::npos)return false;
    char* end{};const auto w=std::strtoul(v.c_str(),&end,10);
    if(end!=v.c_str()+x)return false;
    const auto h=std::strtoul(v.c_str()+x+1,&end,10);
    if(*end||w<320||h<240||w>8192||h>8192)return false;
    out={std::uint32_t(w),std::uint32_t(h)};return true;
}
std::string resolution_key(const Resolution& r){return std::to_string(r.width)+"x"+std::to_string(r.height);}
std::uint32_t nearest_height(const std::vector<std::uint32_t>& list,std::uint32_t want){
    if(list.empty())return want;
    std::uint32_t best=list.front();
    for(const auto h:list)if(std::llabs(std::int64_t(h)-want)<std::llabs(std::int64_t(best)-want))best=h;
    return best;
}

LauncherDisplay launcher_display(const std::string& folder){
    LauncherDisplay d;
    d.video.widescreen=false;d.video.frame_rate=60;d.video.resolution={640,480};
    std::ifstream in(folder+"/outrun2006.ini",std::ios::binary);if(!in)return d;
    const std::string text((std::istreambuf_iterator<char>(in)),{});
    const auto ini=platform::pc_config_parse_40e4d0(text);
    d.read=ini.read;
    if(ini.height_set&&ini.height_740c90>=240.f&&ini.height_740c90<=4320.f)d.video.resolution=resolution_at(std::uint32_t(ini.height_740c90),false);
    d.video.antialiasing=ini.antialiasing_95af04==0?Antialiasing::Off:ini.antialiasing_95af04==1?Antialiasing::Msaa2x:Antialiasing::Msaa4x;
    d.windowed=(ini.windowed_95af08&0xffu)!=0;
    return d;
}
bool write_options(const std::string& path,const std::vector<std::pair<std::string,std::string>>& values){
#if !OR2_ENHANCEMENTS
    (void)path;(void)values;return true;   // the original game writes no options.ini
#endif
    std::vector<std::string> lines;std::string original;bool readable=false;
    {std::ifstream in(path,std::ios::binary);
     if(in){char block[4096];do{in.read(block,sizeof block);original.append(block,std::size_t(in.gcount()));}while(in);
         readable=in.eof()&&!in.bad();if(!readable)return false;}
     std::istringstream text(original);std::string l;while(std::getline(text,l)){if(!l.empty()&&l.back()=='\r')l.pop_back();lines.push_back(l);}}
    std::vector<bool> written(values.size());
    for(auto& l:lines){
        const auto eq=l.find('=');if(l.empty()||l[0]=='#'||eq==std::string::npos)continue;
        const auto key=trim(l.substr(0,eq));
        for(std::size_t i=0;i<values.size();++i)if(values[i].first==key){l=key+"="+values[i].second;written[i]=true;}
    }
    for(std::size_t i=0;i<values.size();++i)if(!written[i])lines.push_back(values[i].first+"="+values[i].second);
    std::ostringstream out;for(const auto& l:lines)out<<l<<'\n';
    const auto rendered=out.str();
    // Always read the current file so external edits are retained. Identical
    // canonical contents need no temporary file, flush or replacement.
    if(readable&&rendered==original)return true;
    const auto temp=path+".tmp";
    {std::ofstream f(temp,std::ios::binary|std::ios::trunc);if(!f)return false;f<<rendered;if(!f.flush())return false;}
    if(std::rename(temp.c_str(),path.c_str())!=0){
        // Windows' rename does not replace an existing file.
        std::remove(path.c_str());
        if(std::rename(temp.c_str(),path.c_str())!=0){std::remove(temp.c_str());return false;}
    }
    return true;
}
}
