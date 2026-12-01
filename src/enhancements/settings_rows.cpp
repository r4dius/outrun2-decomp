#include "enhancements/pack_download.hpp"   // HD PACK: pack_icon_token
#include "enhancements/settings_rows.hpp"
#include "enhancements/video.hpp"
#include "enhancements/fsr.hpp"
#include "enhancements/language.hpp"
#include "enhancements/vibration.hpp"
#include "enhancements/camera_views.hpp"
#include "enhancements/view_editor.hpp"
#include "enhancements/enhancements_menu.hpp"
#include "enhancements/ui_text.hpp"
#include "enhancements/button_icons.hpp"
#include "enhancements/hud_widescreen.hpp"
#include <cstdio>
#include <cstdlib>
#include "enhancements/tweaks.hpp"
#include "platform/frontend_title_widgets.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <fstream>
#include <string>
#include <vector>

namespace outrun::enhancements {
using driving::Bytes;
using platform::FrontendTitleWidgets;
namespace {
// Layout of Options > Settings (frontend_title_widgets.cpp, EXE .data).
constexpr float field_x=321+OptionsWiden,field_y=160.5f,row_step=16;   // zero offset from the row background's top
constexpr std::uint32_t label_color=0xff3f474a;
constexpr std::uint32_t unavailable_color=0xff9aa0a6;   // a value the player has no data for (enhancements_row_unavailable)
constexpr int field_width=0x97;
// HD PACK's state icons (pack_download.hpp pack_icon_dds): a text row high, at the value field's right end.
// PackRightPad: the bar's padding on the right as the label's on the left (15 pixels at 720p);
// the icons' ink ends 29 texels in, at the same place as a right-aligned progress text, and is as
// high as the text and centred on it.
constexpr int PackRightPad=10;
constexpr float PackIconScale=0.5f,PackIconX=float(field_width-PackRightPad)-29*PackIconScale,PackIconY=-0.3f;
// Names and values use one vertical scale and the row background's top origin.
constexpr std::uint32_t LabelFont=9;
constexpr float LabelScaleX=1.f,LabelScaleY=1.f,LabelX=-152-OptionsWiden,LabelY=-7.5f;

using Option=SettingsOption;
constexpr std::array<FsrQuality,5> fsr_qualities{FsrQuality::NativeAA,FsrQuality::Quality,FsrQuality::Balanced,FsrQuality::Performance,FsrQuality::UltraPerformance};
// The presets a version offers: MetalFX spatial only upscales (no Native AA).
std::vector<FsrQuality> version_qualities(FsrVersion version){
    std::vector<FsrQuality> out(fsr_qualities.begin(),fsr_qualities.end());
    if(version==FsrVersion::MetalFx)out.erase(out.begin());
    return out;
}
struct Rows {
    std::vector<Option> options;
    VideoSettings edit;
    bool rebuild{};std::size_t select{};   // a change showed / hid rows: the list again, this option row selected
    std::array<std::array<std::uint8_t,0x8c>,16> values{};   // 4EDAF0 value labels
    Bytes value(std::size_t i){return {values[i].data(),values[i].size()};}
};
Rows& rows(){static Rows r;return r;}

// TEXTURE FILTER: anisotropic_filtering (tweaks.hpp) Off / 2x / 4x / 8x / 16x, saved in options.ini.
constexpr std::array<unsigned,5> anisotropy_levels{0u,2u,4u,8u,16u};
std::vector<std::string> anisotropy_choices(int& index){
    index=0;const unsigned now=tweak_anisotropy();
    for(std::size_t i=0;i<anisotropy_levels.size();++i)if(anisotropy_levels[i]<=now)index=int(i);
    return {"Off","2x","4x","8x","16x"};
}
bool anisotropy_step(bool next){
    int index{};const int n=int(anisotropy_choices(index).size());
    const int to=index+(next?1:-1);if(to<0||to>=n)return false;
    const unsigned level=anisotropy_levels[std::size_t(to)];
    set_tweak_anisotropy(level);
    const auto& path=tweaks_options_path();
    if(!path.empty())write_options(path,{{"anisotropic_filtering",std::to_string(level)}});
    return true;
}
struct AaChoice {Antialiasing aa;TransparencyAa transparency;};
// One selector owns MSAA strength and its optional per-sample texture shading.
// Renderer settings retain their existing keys, including old saved choices.
std::vector<AaChoice> antialiasing_choices(const VideoBackend& b){
    std::vector<AaChoice> out;
    const auto transparency=b.transparency_aa_modes();
    const bool sample=std::find(transparency.begin(),transparency.end(),TransparencyAa::Sample)!=transparency.end();
    for(auto aa:b.antialiasing_modes()){
        if(fsr_version(aa)!=FsrVersion::Off)continue;
        out.push_back({aa,TransparencyAa::Off});
        if(sample&&(aa==Antialiasing::Msaa2x||aa==Antialiasing::Msaa4x))out.push_back({aa,TransparencyAa::Sample});
    }
    return out;
}
// LOG FILE: Off / On, saved at once (options.ini log_file); the log opens at the next launch.
std::vector<std::string> log_file_choices(int& index){index=tweak_on(Tweak::LogFile)?1:0;return {"Off","On"};}
bool log_file_step(bool next){
    if(tweak_on(Tweak::LogFile)==next)return false;   // Off is the left end, On the right one
    set_tweak(Tweak::LogFile,next);
    const auto& path=tweaks_options_path();
    if(!path.empty())write_options(path,{{"log_file",next?"1":"0"}});
    return true;
}
std::vector<Option> available(const VideoBackend* backend){
    std::vector<Option> o;
    if(backend){const auto& b=*backend;
    if(b.display_mode_available())o.push_back(Option::DisplayMode);
    if(b.widescreen_available())o.push_back(Option::Aspect);
    if(b.heights().size()>1)o.push_back(Option::Resolution);
    if(b.graphics_apis().size()>1)o.push_back(Option::GraphicsApi);
    if(!b.fsr_versions().empty()){
        o.push_back(Option::Upscaler);o.push_back(Option::FsrProcessing);o.push_back(Option::FsrSharpening);
    }
    const auto aa_modes=b.antialiasing_modes();
    if(aa_modes.size()>1)o.push_back(Option::Antialiasing);
    o.push_back(Option::Anisotropy);
    if(b.frame_rates().size()>1)o.push_back(Option::FrameRate);
    if(b.frame_generation_available()||b.dlss_generation_max()>=2)o.push_back(Option::FrameGeneration);
    if(b.handheld_gpu_clocks().size()>1)o.push_back(Option::HandheldGpu);
    }
    if(language_available())o.push_back(Option::Language);
    o.push_back(Option::LogFile);   // outrun2006.log (system/log_file.hpp), from the next launch
    // ENHANCEMENTS is an entry of the Options / pause list (enhancements_menu.hpp), not a row here.
    if(!EnhancementsTitleEntry)o.push_back(Option::Enhancements);   // the menu returns to it (editor_restore)
    // RESET: the window's left button (Triangle / Y / X, F1), not a row (SettingsAccess::reset_footer).
    return o;
}
std::vector<std::string> choices(const VideoBackend& b,const VideoSettings& s,Option o,int& index);
// A row that only depends on another one, shown while that one enables it: FSR PROCESSING / SHARPENING
// (an FSR upscaler), FRAME GENERATION (FSR at 120 fps). Hidden, not frozen.
bool inactive(const VideoBackend& b,const VideoSettings& s,Option o){
    if(o!=Option::FsrProcessing&&o!=Option::FsrSharpening&&o!=Option::FrameGeneration)return false;
    int index{};const auto values=choices(b,s,o,index);
    return values.size()==1&&values[0]=="Disabled";
}
std::vector<Option> visible(const VideoBackend* backend,const VideoSettings& s){
    auto o=available(backend);
    if(backend)o.erase(std::remove_if(o.begin(),o.end(),[&](Option x){return inactive(*backend,s,x);}),o.end());
    return o;
}
// DLSS Frame Generation factors a FRAME GENERATION row offers: up to the device's, where the
// screen offers the frame rate (60 x factor).
std::vector<unsigned> dlss_generation_factors(const VideoBackend& b){
    std::vector<unsigned> out;const auto rates=b.frame_rates();
    for(unsigned f=2;f<=b.dlss_generation_max();++f)if(std::find(rates.begin(),rates.end(),60u*f)!=rates.end())out.push_back(f);
    return out;
}
const char* label(Option o){
    switch(o){case Option::Aspect:return "ASPECT RATIO";
    case Option::Resolution:return "RESOLUTION";
    case Option::Upscaler:return "UPSCALING";case Option::FsrProcessing:return "FSR PROCESSING";
    case Option::FsrSharpening:return "FSR SHARPENING";
    case Option::FrameGeneration:return "FRAME GENERATION";
    case Option::GraphicsApi:return "GRAPHICS API";
    case Option::DisplayMode:return "DISPLAY MODE";
    case Option::HandheldGpu:return "HANDHELD GPU";
    case Option::FrameRate:return "FRAME RATE";case Option::Language:return "LANGUAGE";
    case Option::Vibration:return "VIBRATION";
    case Option::LogFile:return "LOG FILE";
    case Option::Anisotropy:return "TEXTURE FILTER";
    case Option::CustomView:return "CUSTOM VIEW";case Option::Enhancements:return EnhancementsMenuName;case Option::Reset:return "RESET";default:return "ANTI-ALIASING";}
}
// One processing selector owns ratio and (for FSR4) neural work size. Only
// show reduced sizes that actually reduce the selected output resolution.
std::vector<unsigned> processing_caps(const VideoSettings& s){
    std::vector<unsigned> out;
    if(fsr_version(s.antialiasing)==FsrVersion::Fsr4Int8)
        for(unsigned cap:{1080u,1440u})if(s.resolution.height>cap)out.push_back(cap);
    out.push_back(0);return out;
}
// The choices of a row and the index of the edited value among them.
std::vector<std::string> choices(const VideoBackend& b,const VideoSettings& s,Option o,int& index){
    std::vector<std::string> out;index=0;if(o==Option::Language)return language_choices(index);
    if(o==Option::Vibration)return vibration_choices(index);
    if(o==Option::LogFile)return log_file_choices(index);
    if(o==Option::Anisotropy)return anisotropy_choices(index);
    if(o==Option::CustomView){index=0;return {"Edit"};}
    if(o==Option::Enhancements){index=0;return {"Open"};}
    if(o==Option::Reset){index=0;if(reset_armed(ResetTarget::Settings))return {"CONFIRM?"};return {};}
    if(o==Option::Aspect){
        // Screen first where the port knows its screen's shape (PC ports): the shape follows it.
        const int screen=b.screen_aspect()>0.f?1:0;if(screen)out.push_back("Screen");
        out.push_back(aspect_name(false,WideAspect::R16x9));if(!s.aspect_screen&&!s.widescreen)index=screen;
        const auto wide=b.wide_aspects();
        for(std::size_t i=0;i<wide.size();++i){out.push_back(aspect_name(true,wide[i]));if(!s.aspect_screen&&s.widescreen&&s.wide==wide[i])index=int(i)+1+screen;}
        if(screen&&s.aspect_screen)index=0;
    }
    else if(o==Option::Resolution){
        const auto heights=b.heights();
        for(std::size_t i=0;i<heights.size();++i){
            out.push_back(resolution_label(resolution_at(heights[i],s,b.output_aspect())));
            if(heights[i]==s.resolution.height)index=int(i);
        }
    }else if(o==Option::Upscaler){
        out.push_back("Off");const auto versions=b.fsr_versions();
        for(std::size_t i=0;i<versions.size();++i){
            out.push_back(versions[i]==FsrVersion::Fsr4Int8&&b.fsr4_native()?"FSR 4":antialiasing_label(fsr_antialiasing(versions[i])));
            if(fsr_version(s.antialiasing)==versions[i])index=int(i)+1;}
    }else if(o==Option::FsrProcessing){
        const auto version=fsr_version(s.antialiasing);
        if(version==FsrVersion::Off){out.push_back("Disabled");return out;}
        const auto caps=processing_caps(s);
        constexpr const char* compact[]{"Native","Quality","Balanced","Perf","Ultra Perf"};
        const auto qualities=version_qualities(version);
        for(std::size_t q=0;q<qualities.size();++q)for(auto cap:caps){
            const auto value=version==FsrVersion::Fsr4Int8&&caps.size()>1?
                std::string(compact[std::size_t(qualities[q])])+" / "+(cap?std::to_string(cap)+"p":"Full"):
                std::string(fsr_quality_label(qualities[q],version));
            out.push_back(value);
            if(s.fsr.quality==qualities[q]&&(caps.size()==1||
               cap==s.fsr.fsr4_max_height||(!cap&&s.fsr.fsr4_max_height>=s.resolution.height)))index=int(out.size()-1);
        }
    }else if(o==Option::FsrSharpening){
        // DLSS and MetalFX spatial have no sharpening pass of their own here.
        if(fsr_version(s.antialiasing)==FsrVersion::Off||fsr_version(s.antialiasing)==FsrVersion::Dlss||fsr_version(s.antialiasing)==FsrVersion::MetalFx){out.push_back("Disabled");return out;}
        out={"Off","20%","40%","60%","80%","100%"};
        index=s.fsr.sharpening?std::clamp(int(s.fsr.sharpness*5.f+.5f),1,5):0;
    }else if(o==Option::FrameGeneration&&fsr_version(s.antialiasing)==FsrVersion::Dlss){
        // DLSS: 2x, and 3x / 4x on a device with multi frame generation, where the screen offers 60 times the factor.
        const auto factors=dlss_generation_factors(b);
        if(factors.empty()){out.push_back("Disabled");return out;}
        out.push_back("Off");
        for(std::size_t i=0;i<factors.size();++i){
            out.push_back(std::to_string(factors[i])+"x (60 to "+std::to_string(60u*factors[i])+")");
            if(s.fsr.frame_generation&&s.fsr.frame_generation_factor==factors[i])index=int(i)+1;}
    }else if(o==Option::FrameGeneration){
        if(!b.frame_generation_available()||s.frame_rate!=120||fsr_version(s.antialiasing)==FsrVersion::Off||fsr_version(s.antialiasing)==FsrVersion::Dlss||fsr_version(s.antialiasing)==FsrVersion::MetalFx){out.push_back("Disabled");return out;}
        out={"Off","2x (60 to 120)"};index=s.fsr.frame_generation?1:0;
    }else if(o==Option::DisplayMode){
        out={"Window","Full Screen"};index=s.fullscreen?1:0;
    }else if(o==Option::GraphicsApi){
        // Another API than this launch's applies at the next launch, unless the port switches live.
        const auto apis=b.graphics_apis();
        for(std::size_t i=0;i<apis.size();++i)out.push_back(apis[i]+(i==b.launch_api()||b.graphics_api_live()?"":" (Restart)"));
        index=std::min<int>(s.api,int(apis.size())-1);
    }else if(o==Option::HandheldGpu){
        const auto clocks=b.handheld_gpu_clocks();
        for(std::size_t i=0;i<clocks.size();++i){out.push_back(gpu_clock_label(clocks[i]));if(clocks[i]==s.gpu_handheld_mhz)index=int(i);}
    }else if(o==Option::FrameRate){
        const auto rates=b.frame_rates();
        for(std::size_t i=0;i<rates.size();++i){out.push_back(rates[i]==FrameRateScreen?std::string("Screen"):rates[i]==FrameRateUnlimited?std::string("Unlimited"):std::to_string(rates[i])+" FPS");if(rates[i]==s.frame_rate)index=int(i);}
    }else{
        if(fsr_version(s.antialiasing)!=FsrVersion::Off){out.push_back(antialiasing_label(s.antialiasing));return out;}
        auto modes=b.antialiasing_modes();
        modes.erase(std::remove_if(modes.begin(),modes.end(),[](auto aa){return fsr_version(aa)!=FsrVersion::Off;}),modes.end());
        const auto shown=supported_antialiasing(modes,s.antialiasing);   // a mode the backend lacks shows as its nearest
        const auto options=antialiasing_choices(b);
        for(const auto& option:options){
            out.push_back(std::string(antialiasing_label(option.aa))+(option.transparency==TransparencyAa::Sample?" + Supersampling":""));
            if(option.aa==shown&&(option.transparency==TransparencyAa::Off||option.transparency==transparency_aa()))index=int(out.size()-1);
        }
    }
    return out;
}
// One step of a row's value; false at either end (no wrap, as 446010 / 446050).
bool step(const VideoBackend& b,VideoSettings& s,Option o,bool next){
    if(o==Option::Language)return language_step(next);
    if(o==Option::Vibration)return vibration_step(next);
    if(o==Option::LogFile)return log_file_step(next);
    if(o==Option::Anisotropy)return anisotropy_step(next);
    if(o==Option::CustomView||o==Option::Enhancements||o==Option::Reset)return false;   // confirmed, not stepped
    int index{};const auto n=int(choices(b,s,o,index).size());
    const int to=index+(next?1:-1);if(to<0||to>=n)return false;
    if(o==Option::Aspect){   // same height, width of the aspect
        const int screen=b.screen_aspect()>0.f?1:0;
        if(screen&&to==0)screen_shape(s,b.screen_aspect(),b.wide_aspects());
        else{const int at=to-screen;s.aspect_screen=false;s.widescreen=at>0;if(at>0)s.wide=b.wide_aspects()[std::size_t(at-1)];}
        s.resolution=resolution_at(s.resolution.height,s,b.output_aspect());
    }
    else if(o==Option::Resolution)s.resolution=resolution_at(b.heights()[std::size_t(to)],s,b.output_aspect());
    else if(o==Option::FrameRate)s.frame_rate=b.frame_rates()[std::size_t(to)];
    else if(o==Option::FrameGeneration&&fsr_version(s.antialiasing)==FsrVersion::Dlss){
        // The factor sets the frame rate shown: 60 rendered frames, 60 x factor presented.
        s.fsr.frame_generation=to!=0;
        if(to){const unsigned factor=dlss_generation_factors(b)[std::size_t(to-1)];s.fsr.frame_generation_factor=std::uint8_t(factor);s.frame_rate=60u*factor;}
    }
    else if(o==Option::FrameGeneration)s.fsr.frame_generation=to!=0;
    else if(o==Option::GraphicsApi)s.api=std::uint8_t(to);
    else if(o==Option::DisplayMode)s.fullscreen=to!=0;
    else if(o==Option::HandheldGpu)s.gpu_handheld_mhz=b.handheld_gpu_clocks()[std::size_t(to)];
    else if(o==Option::Upscaler){
        s.antialiasing=to?fsr_antialiasing(b.fsr_versions()[std::size_t(to-1)]):Antialiasing::Off;
        s.fsr.version=fsr_version(s.antialiasing);
        if(s.fsr.version==FsrVersion::MetalFx&&s.fsr.quality==FsrQuality::NativeAA)s.fsr.quality=FsrQuality::Quality;
    }
    else if(o==Option::FsrProcessing){
        const auto caps=processing_caps(s);s.fsr.quality=version_qualities(fsr_version(s.antialiasing))[std::size_t(to)/caps.size()];
        if(fsr_version(s.antialiasing)==FsrVersion::Fsr4Int8)s.fsr.fsr4_max_height=caps[std::size_t(to)%caps.size()];
    }
    else if(o==Option::FsrSharpening){s.fsr.sharpening=to!=0;s.fsr.sharpness=float(to)*.2f;}
    else {
        const auto selected=antialiasing_choices(b)[std::size_t(to)];
        s.antialiasing=selected.aa;s.fsr.version=FsrVersion::Off;
        if((selected.aa==Antialiasing::Msaa2x||selected.aa==Antialiasing::Msaa4x)&&transparency_aa()!=selected.transparency){
            set_transparency_aa(selected.transparency);
            const auto& path=tweaks_options_path();
            if(!path.empty())write_options(path,{{"transparency_supersampling",transparency_aa_key(selected.transparency)}});
        }
    }
    return true;
}
}

std::vector<SettingsOption> settings_options(const VideoBackend& b){return available(&b);}
std::vector<std::string> settings_choices(const VideoBackend& b,const VideoSettings& s,SettingsOption o,int& index){return choices(b,s,o,index);}
bool settings_change(const VideoBackend& b,VideoSettings& s,SettingsOption o,bool next){return step(b,s,o,next);}
bool SettingsAccess::init(FrontendTitleWidgets& w){
    auto& r=rows();r.options.clear();
    const auto* backend=video_backend();if(!w.list_)return true;
    if(backend){r.edit=backend->current();
        r.edit.resolution=resolution_at(nearest_height(backend->heights(),r.edit.resolution.height),r.edit,backend->output_aspect());
        if(fsr_version(r.edit.antialiasing)==FsrVersion::Off)r.edit.antialiasing=supported_antialiasing(backend->antialiasing_modes(),r.edit.antialiasing);}
    r.options=visible(backend,r.edit);if(r.options.empty())return true;
    const auto* blank=w.text_.get(0);if(!blank){w.missing_=0x4d7440;return false;}
    const auto& font=w.fonts_.fonts[9];const auto layer=w.layers_.scene_ids[2];
    // Only the added rows are text rows in this list: their offset from the list position (48DDA0).
    auto header=w.object_.sub(0x34,platform::PcFrontendChoiceListBytes);header.putf(0x45c,LabelX);header.putf(0x460,LabelY);
    const int first=int(w.list_->size());   // display rows of the original options (4, or 2 in the race pause)
    for(std::size_t i=0;i<r.options.size();++i){
        std::uint32_t index{};
        // The upscaler's quality row is named after it: DLSS QUALITY with DLSS.
        const char* name=r.options[i]==Option::FsrProcessing&&fsr_version(r.edit.antialiasing)==FsrVersion::Dlss?"DLSS QUALITY":label(r.options[i]);
        if(!w.list_->add_text_48db30(ui_text(name),w.previous_,index))return false;
        auto text=w.list_->row(index).sub(0x150,platform::PcTextWidgetBytes);   // 48F2D0 font / scale of the row widget
        text.put32(0x450,LabelFont);text.putf(0x478,LabelScaleX);text.putf(0x47c,LabelScaleY);
        if(!platform::frontend_scroll_text_init_4edaf0(r.value(i),font,*blank,int(field_x),
            int(float(int(field_y))+float(first+int(i))*row_step),0x83,label_color))return false;
        platform::frontend_scroll_text_layer_4f1ce0(r.value(i),layer);
    }
    return true;
}
bool SettingsAccess::label_row(FrontendTitleWidgets& w,const char* text){
    if(!w.list_)return true;
    auto header=w.object_.sub(0x34,platform::PcFrontendChoiceListBytes);header.putf(0x45c,LabelX);header.putf(0x460,LabelY);
    std::uint32_t index{};
    if(!w.list_->add_text_48db30(ui_text(text),w.previous_,index))return false;
    auto row=w.list_->row(index).sub(0x150,platform::PcTextWidgetBytes);
    row.put32(0x450,LabelFont);row.putf(0x478,LabelScaleX);row.putf(0x47c,LabelScaleY);
    return true;
}
namespace {
std::vector<EnhancementsRow> g_extra_rows;   // the open CONTROLS / AUDIO window's added rows
constexpr const char* OriginalLabels[4]{"CAMERA","SPEEDOMETER","OUTRUN2SP DIFFICULTY","DISPLAY GHOST CARS"};
}
const char* settings_original_label(unsigned row){return row<4?OriginalLabels[row]:"";}
bool SettingsAccess::extra_init(FrontendTitleWidgets& w,EnhancementsPage p,int first){
    auto& r=rows();g_extra_rows=enhancements_rows(p,hud_race_scene());
    if(g_extra_rows.size()>r.values.size())g_extra_rows.resize(r.values.size());
    if(!w.list_||g_extra_rows.empty())return true;
    const auto* blank=w.text_.get(0);if(!blank){w.missing_=0x4d7440;return false;}
    for(std::size_t i=0;i<g_extra_rows.size();++i){
        if(!label_row(w,enhancements_row_label(g_extra_rows[i])))return false;
        if(!platform::frontend_scroll_text_init_4edaf0(r.value(i),w.fonts_.fonts[9],*blank,int(field_x),
            int(float(int(field_y))+float(first+int(i))*row_step),0x83,label_color))return false;
        platform::frontend_scroll_text_layer_4f1ce0(r.value(i),w.layers_.scene_ids[2]);
    }
    return true;
}
bool SettingsAccess::extra_display(FrontendTitleWidgets& w,int first){
    auto& r=rows();const auto& font=w.fonts_.fonts[9];
    for(std::size_t i=0;i<g_extra_rows.size();++i){
        int index{};const auto values=enhancements_choices(g_extra_rows[i],index);
        if(values.empty())continue;
        const int x=int(field_x),y=int(float(int(field_y))+float(first+int(i))*row_step);
        auto value=r.value(i);
        if(!platform::frontend_scroll_text_set_4edcf0(value,font,ui_text(values[std::size_t(index)])))return false;
        std::array<std::uint8_t,platform::PcFrontendOptionBytes> option{};Bytes o(option.data(),option.size());
        platform::frontend_option_init_445fe0(o,0,std::int32_t(values.size())-1,0,w.layers_.scene_ids[2]);
        platform::frontend_option_set_446100(o,index);
        platform::frontend_option_arrows_446090(o,x,y,field_width,w.images_);
        platform::frontend_scroll_text_move_4edcc0(value,x,y);
        if(!platform::frontend_scroll_text_draw_4edb90(value,font,w.glyphs_))return false;
    }
    return true;
}
float SettingsAccess::extra_height(EnhancementsPage p){return float(enhancements_rows(p,hud_race_scene()).size())*row_step;}
bool extra_step(std::size_t row,bool next,const std::function<bool()>& sound){
    reset_disarm();
    return row<g_extra_rows.size()&&enhancements_step(g_extra_rows[row],next)?sound():true;
}
void extra_reset(EnhancementsPage p){
    tweaks_reset(enhancements_page_keys(p));
    if(p==EnhancementsPage::Controls){set_button_icons_option(-1);button_icons_request_reload();}
}
namespace {
std::atomic<int> g_engine_volume{-1};
constexpr const char* EngineVolumeKey="engine_volume";
}
int engine_volume(){
    int v=g_engine_volume.load();if(v>=0)return v;
    v=EngineVolumeDefault;
    if(!tweaks_options_path().empty()){
        std::ifstream in(tweaks_options_path(),std::ios::binary);std::string line;
        while(std::getline(in,line)){
            const auto eq=line.find('=');if(eq==std::string::npos||line.compare(0,eq,EngineVolumeKey)!=0)continue;
            const int n=std::atoi(line.c_str()+eq+1);
            if(n>=0&&n<=EngineVolumeMax)v=n;
        }
    }
    g_engine_volume.store(v);return v;
}
void set_engine_volume(int v){
    v=std::clamp(v,0,EngineVolumeMax);g_engine_volume.store(v);
    if(!tweaks_options_path().empty())(void)write_options(tweaks_options_path(),{{EngineVolumeKey,std::to_string(v)}});
}
float engine_volume_gain(){
    const int v=g_engine_volume.load();
    if(v<0)return 1.f;
    if(v<=EngineVolumeDefault)return float(v)/float(EngineVolumeDefault);
    return 1.f+float(v-EngineVolumeDefault)/float(EngineVolumeMax-EngineVolumeDefault);
}
float SettingsAccess::window_extra(bool race){
    const auto* backend=video_backend();
    const int rows=(race?2:4)+int((backend?visible(backend,backend->current()):available(nullptr)).size());
    return rows>8?float(rows-8)*row_step:0.f;
}
bool SettingsAccess::display(FrontendTitleWidgets& w,int row){
    auto& r=rows();const auto* backend=video_backend();
    if(!reset_footer(w,ResetTarget::Settings))return false;   // RESET (Triangle / Y / X, F1)
    if(r.options.empty())return true;
    if(backend)r.edit=backend->current();
    const auto& font=w.fonts_.fonts[9];
    for(std::size_t i=0;i<r.options.size();++i,++row){
        int index{};
        const auto values=r.options[i]==Option::Language?language_choices(index):r.options[i]==Option::Vibration?vibration_choices(index):
            r.options[i]==Option::LogFile?log_file_choices(index):
            r.options[i]==Option::Anisotropy?anisotropy_choices(index):
            r.options[i]==Option::CustomView?std::vector<std::string>{"Edit"}:
            r.options[i]==Option::Enhancements?std::vector<std::string>{"Open"}:
            r.options[i]==Option::Reset?(reset_armed(ResetTarget::Settings)?std::vector<std::string>{"CONFIRM?"}:std::vector<std::string>{}):
            backend?choices(*backend,r.edit,r.options[i],index):std::vector<std::string>{};
        if(values.empty())continue;
        const int x=int(field_x),y=int(float(int(field_y))+float(row)*row_step);
        auto value=r.value(i);
        if(!platform::frontend_scroll_text_set_4edcf0(value,font,ui_text(values[std::size_t(index)])))return false;
        std::array<std::uint8_t,platform::PcFrontendOptionBytes> option{};Bytes o(option.data(),option.size());
        platform::frontend_option_init_445fe0(o,0,std::int32_t(values.size())-1,0,w.layers_.scene_ids[2]);
        platform::frontend_option_set_446100(o,index);
        platform::frontend_option_arrows_446090(o,x,y,field_width,w.images_);
        platform::frontend_scroll_text_move_4edcc0(value,x,y);
        if(!platform::frontend_scroll_text_draw_4edb90(value,font,w.glyphs_))return false;
    }
    return true;
}
void settings_rows_changed(Option changed);   // below: rows a change showed or hid (SettingsAccess::rebuild)
bool settings_step(std::size_t row,bool next,const std::function<bool()>& sound){
    auto& r=rows();auto* backend=video_backend();
    reset_disarm();
    if(row<r.options.size()&&r.options[row]==Option::Language)return language_step(next)?sound():true;   // saved, applied at the next frame
    if(row<r.options.size()&&r.options[row]==Option::Vibration)return vibration_step(next)?sound():true;   // saved, applied now
    if(row<r.options.size()&&r.options[row]==Option::LogFile)return log_file_step(next)?sound():true;   // saved, from the next launch
    if(row<r.options.size()&&r.options[row]==Option::Anisotropy)return anisotropy_step(next)?sound():true;   // saved, applied at the next draw
    if(row<r.options.size()&&(r.options[row]==Option::CustomView||r.options[row]==Option::Enhancements||r.options[row]==Option::Reset))return true;   // confirmed, not stepped
    if(!backend||row>=r.options.size()||!step(*backend,r.edit,r.options[row],next))return true;
    backend->apply(r.edit);
    r.edit=backend->current();
    settings_rows_changed(r.options[row]);
    return sound();
}
void settings_backend_changed(){
    auto& r=rows();const auto* backend=video_backend();if(!backend)return;
    r.edit=backend->current();settings_rows_changed(Option::GraphicsApi);
}
// LANGUAGE applied (the game's texts reloaded): the window built again, so its labels, title and
// buttons (BACK...) read the new language, LANGUAGE still selected.
void settings_rows_relabel(){
    auto& r=rows();if(r.options.empty())return;
    const auto it=std::find(r.options.begin(),r.options.end(),Option::Language);
    r.select=it==r.options.end()?0:std::size_t(it-r.options.begin());r.rebuild=true;
}
void settings_rows_changed(Option changed){
    auto& r=rows();const auto* backend=video_backend();if(!backend)return;
    const auto now=visible(backend,backend->current());
    if(now==r.options)return;
    const auto it=std::find(now.begin(),now.end(),changed);
    r.select=it==now.end()?now.size()-1:std::size_t(it-now.begin());r.rebuild=true;
}
bool SettingsAccess::rebuild(FrontendTitleWidgets& w){
    auto& r=rows();r.rebuild=false;
    auto o=w.object_;const auto stage=o.u32(0x9ac);
    std::array<std::uint8_t,4*0x18> options{};for(std::size_t i=0;i<options.size();++i)options[i]=o.u8(0x6dc+i);
    if(!w.list_||!w.list_->clear_48e440()||!w.settings_init_4d7440())return false;
    for(std::size_t i=0;i<options.size();++i)o.put8(0x6dc+i,options[i]);
    o.put32(0x9ac,stage);
    const auto first=w.list_->size()-r.options.size();   // the original rows (4, or 2 in the race pause)
    o.put32(0x34,std::uint32_t(first+std::min(r.select,r.options.empty()?0:r.options.size()-1)));
    return true;
}
namespace {
// The CUSTOM VIEW editor in the SETTINGS window: the same list, window and value labels, 60
// units higher so the car stays in view below it.
constexpr float list_x=-13,list_y=-72;   // 692BBC.. (frontend_title_widgets.cpp)
constexpr float EditorShift=-60;
constexpr CustomViewRow EditorValues[ViewEditorValueRows]{CustomViewRow::Height,CustomViewRow::Distance,CustomViewRow::Pitch,CustomViewRow::Fov};
}
bool SettingsAccess::editor_build(FrontendTitleWidgets& w){
    auto& r=rows();
    if(!w.list_||!w.list_->clear_48e440())return false;
    std::array<std::uint8_t,0x438> data{};Bytes format(data.data(),data.size());platform::frontend_text_format_construct_48d570(format);
    format.put32(0x404,w.layers_.scene_ids[2]);format.put32(0x408,0x20);format.put8(0x41c,0);
    format.putf(0x42c,LabelX);format.putf(0x430,LabelY);
    if(!w.list_->initialize_48d970(0x5cbf10,platform::frontend_title_sprite_table(),1,2,1,0,96,&format,1))return false;
    auto header=w.object_.sub(0x34,platform::PcFrontendChoiceListBytes);
    header.putf(0x45c,LabelX);header.putf(0x460,LabelY);
    header.putf(0x24,list_x);header.putf(0x28,list_y+EditorShift);header.put32(0x2c,w.layers_.scene_ids[1]);
    const auto* blank=w.text_.get(0);if(!blank)return false;
    for(std::size_t i=0;i<ViewEditorValueRows;++i){   // SAVE: the window's left button (Cross / Enter), CANCEL: Back
        std::uint32_t index{};
        if(!w.list_->add_text_48db30(ui_text(view_editor_label(i)),w.previous_,index))return false;
        auto text=w.list_->row(index).sub(0x150,platform::PcTextWidgetBytes);
        text.put32(0x450,LabelFont);text.putf(0x478,LabelScaleX);text.putf(0x47c,LabelScaleY);
        if(i<ViewEditorValueRows){
            if(!platform::frontend_scroll_text_init_4edaf0(r.value(i),w.fonts_.fonts[9],*blank,int(field_x),
                int(field_y+EditorShift+float(i)*row_step),0x83,label_color))return false;
            platform::frontend_scroll_text_layer_4f1ce0(r.value(i),w.layers_.scene_ids[2]);
        }
    }
    w.list_->reset_selection_48e2b0();
    return w.options_window(int(120-OptionsWiden),110+EditorShift,int(380+2*OptionsWiden),200,3,ui_text(view_editor_label(ViewEditorSave)));
}
bool SettingsAccess::editor_values(FrontendTitleWidgets& w){
    auto& r=rows();const auto& font=w.fonts_.fonts[9];
    for(std::size_t i=0;i<ViewEditorValueRows;++i){
        int index{};const auto values=custom_view_choices(EditorValues[i],index);
        const int x=int(field_x),y=int(field_y+EditorShift+float(i)*row_step);
        auto value=r.value(i);
        if(!platform::frontend_scroll_text_set_4edcf0(value,font,ui_text(values[std::size_t(index)])))return false;
        std::array<std::uint8_t,platform::PcFrontendOptionBytes> option{};Bytes o(option.data(),option.size());
        platform::frontend_option_init_445fe0(o,0,std::int32_t(values.size())-1,0,w.layers_.scene_ids[2]);
        platform::frontend_option_set_446100(o,index);
        platform::frontend_option_arrows_446090(o,x,y,field_width,w.images_);
        platform::frontend_scroll_text_move_4edcc0(value,x,y);
        if(!platform::frontend_scroll_text_draw_4edb90(value,font,w.glyphs_))return false;
    }
    return true;
}
// SETTINGS again: 4D7440 rebuilds its list, window and rows; the stage (+9AC, which 4D7440
// steps) and the original options' unapplied values (+6DC..+73C) stay as they were, and the
// selection is back on ENHANCEMENTS (the row before RESET).
bool SettingsAccess::editor_restore(FrontendTitleWidgets& w){
    auto o=w.object_;const auto stage=o.u32(0x9ac);
    std::array<std::uint8_t,4*0x18> options{};for(std::size_t i=0;i<options.size();++i)options[i]=o.u8(0x6dc+i);
    if(!w.list_||!w.list_->clear_48e440()||!w.settings_init_4d7440())return false;
    for(std::size_t i=0;i<options.size();++i)o.put8(0x6dc+i,options[i]);
    o.put32(0x9ac,stage);
    if(enhancements_menu_take_resume())return true;   // a direct ENHANCEMENTS menu: its CUSTOM CAMERA page again
    if(w.list_->size()>=2)o.put32(0x34,std::uint32_t(w.list_->size()-(EnhancementsTitleEntry?1:2)));   // ENHANCEMENTS / RESET (last)
    return true;
}
// The ENHANCEMENTS menu (enhancements_menu.hpp): a page's rows in the same list, window and value
// labels; the window grows a row height per row beyond eight, as SETTINGS.
bool SettingsAccess::menu_build(FrontendTitleWidgets& w){
    auto& r=rows();
    const auto page=enhancements_rows(enhancements_menu_page(),hud_race_scene());
    if(!w.list_||!w.list_->clear_48e440())return false;
    std::array<std::uint8_t,0x438> data{};Bytes format(data.data(),data.size());platform::frontend_text_format_construct_48d570(format);
    format.put32(0x404,w.layers_.scene_ids[2]);format.put32(0x408,0x20);format.put8(0x41c,0);
    format.putf(0x42c,LabelX);format.putf(0x430,LabelY);
    if(!w.list_->initialize_48d970(0x5cbf10,platform::frontend_title_sprite_table(),1,2,1,0,96,&format,1))return false;
    auto header=w.object_.sub(0x34,platform::PcFrontendChoiceListBytes);
    header.putf(0x24,list_x);header.putf(0x28,list_y);header.put32(0x2c,w.layers_.scene_ids[1]);
    header.putf(0x45c,LabelX);header.putf(0x460,LabelY);
    const auto* blank=w.text_.get(0);if(!blank)return false;
    for(std::size_t i=0;i<page.size()&&i<r.values.size();++i){
        std::uint32_t index{};
        if(!w.list_->add_text_48db30(ui_text(enhancements_row_label(page[i])),w.previous_,index))return false;
        auto text=w.list_->row(index).sub(0x150,platform::PcTextWidgetBytes);
        text.put32(0x450,LabelFont);text.putf(0x478,LabelScaleX);text.putf(0x47c,LabelScaleY);
        if(!platform::frontend_scroll_text_init_4edaf0(r.value(i),w.fonts_.fonts[9],*blank,int(field_x),
            int(field_y+float(i)*row_step),0x83,label_color))return false;
        platform::frontend_scroll_text_layer_4f1ce0(r.value(i),w.layers_.scene_ids[2]);
    }
    w.list_->reset_selection_48e2b0();
    const auto selected=enhancements_menu_selection();
    if(selected<page.size())w.object_.put32(0x34,std::uint32_t(selected));
    const float extra=page.size()>8?float(page.size()-8)*row_step:0.f;
    const int x=int(120-OptionsWiden),width=int(380+2*OptionsWiden);
    if(enhancements_menu_page()==EnhancementsPage::Root)return w.options_window(x,110,width,200+extra);
    return w.options_window(x,110,width,200+extra,6,ui_text("RESET"));   // RESET: the left button (Triangle / Y / X, F1)
}
bool SettingsAccess::menu_values(FrontendTitleWidgets& w){
    auto& r=rows();const auto& font=w.fonts_.fonts[9];
    if(enhancements_menu_page()==EnhancementsPage::HdPacks){   // the left button: confirm, ACTIVATE / DOWNLOAD / none
        const auto footer=enhancements_hd_pack_footer(w.object_.u32(0x34));
        auto window=w.object_.sub(0x9bc,platform::PcFrontendWindowBytes);
        window.put8(0x42,footer.shown?1:0);
        window.put32(0x127c,5u);   // 5: the confirm button's icon (frontend_window.cpp)
        if(footer.shown){auto yes=window.sub(0xdec,platform::PcTextWidgetBytes);
            if(!platform::frontend_text_set_48f280(yes,ui_text(footer.text),yes.u32(0x450),yes.u32(0x474)))return false;}
    }
    else if(enhancements_menu_page()!=EnhancementsPage::Root&&!reset_footer(w,ResetTarget::Page))return false;   // the left button: RESET
    const auto page=enhancements_rows(enhancements_menu_page(),hud_race_scene());
    for(std::size_t i=0;i<page.size()&&i<r.values.size();++i){
        int index{};const auto values=enhancements_choices(page[i],index);
        if(const int icon=enhancements_hd_pack_icon(page[i]);icon&&pack_icon_token(icon)){   // HD PACK: in use / to download
            platform::FrontendGlyph g{};g.token=pack_icon_token(icon);g.right=32;g.bottom=32;g.scale_x=g.scale_y=PackIconScale;
            g.x=field_x+PackIconX;g.y=field_y+float(i)*row_step+PackIconY;g.color=label_color;g.mode=r.value(i).u32(0);
            w.glyphs_.push_back(g);
        }
        if(values.empty())continue;   // a group, BACK, EDIT VIEW
        const int x=int(field_x),y=int(field_y+float(i)*row_step);
        auto value=r.value(i);
        value.put32(0x88,enhancements_row_unavailable(page[i])?unavailable_color:label_color);   // "Not Available" greyed
        if(!platform::frontend_scroll_text_set_4edcf0(value,font,ui_text(values[std::size_t(index)])))return false;
        std::array<std::uint8_t,platform::PcFrontendOptionBytes> option{};Bytes o(option.data(),option.size());
        platform::frontend_option_init_445fe0(o,0,std::int32_t(values.size())-1,0,w.layers_.scene_ids[2]);
        platform::frontend_option_set_446100(o,index);
        platform::frontend_option_arrows_446090(o,x,y,field_width,w.images_);
        // HD PACK's progress ("45%", "Unpacking 40%", "Queued"): at the field's right end, as its icons.
        const bool right=enhancements_menu_page()==EnhancementsPage::HdPacks&&value.i32(0x10)<field_width;
        platform::frontend_scroll_text_move_4edcc0(value,right?x+field_width-PackRightPad-value.i32(0x10):x,y);
        if(!platform::frontend_scroll_text_draw_4edb90(value,font,w.glyphs_))return false;
    }
    return true;
}
bool SettingsAccess::editor(FrontendTitleWidgets& w,bool& ok){
    ok=true;
    if(rows().rebuild&&view_editor_menu()==ViewEditorMenu::Closed&&enhancements_menu_state()==EnhancementsMenuState::Closed){
        ok=rebuild(w);if(!ok)return true;}   // rows shown / hidden by the last change; then the usual display
    if(view_editor_menu()==ViewEditorMenu::Closed){
        switch(enhancements_menu_state()){
        case EnhancementsMenuState::Closed:return false;
        case EnhancementsMenuState::Restore:ok=editor_restore(w);enhancements_menu_set_state(EnhancementsMenuState::Closed);return false;
        // A new page: its list shows from the next frame (the game drew this frame's before this
        // call), its values too, so no frame mixes one page's rows with another's values.
        case EnhancementsMenuState::Build:ok=menu_build(w);enhancements_menu_set_state(EnhancementsMenuState::Open);return true;
        default:break;
        }
        if(ok)ok=menu_values(w);
        return true;
    }
    switch(view_editor_menu()){
    case ViewEditorMenu::Build:ok=editor_build(w);view_editor_set_menu(ViewEditorMenu::Open);break;
    case ViewEditorMenu::Restore:{
        // The list this frame still shows the editor's rows (the game drew it before this call):
        // their values once more, then the next screen, drawn from the next frame on.
        ok=editor_values(w);
        if(ok)ok=editor_restore(w);
        view_editor_set_menu(ViewEditorMenu::Closed);
        // Back to a direct ENHANCEMENTS menu (its CUSTOM CAMERA page): built now, so the SETTINGS
        // rows editor_restore put back are never drawn in between.
        if(ok&&enhancements_menu_state()==EnhancementsMenuState::Build){ok=menu_build(w);enhancements_menu_set_state(EnhancementsMenuState::Open);}
        return true;}
    case ViewEditorMenu::Closed:return false;
    default:break;
    }
    if(ok)ok=editor_values(w);
    return true;
}
namespace { bool g_original_reset{}; }
bool settings_take_original_reset(){const bool r=g_original_reset;g_original_reset=false;return r;}
bool settings_confirm_option(SettingsOption o){
    if(o!=Option::Reset)reset_disarm();
    if(o==Option::Reset){
        const bool now=reset_press(ResetTarget::Settings);
        if(!now)return true;   // armed: "CONFIRM?"
        tweaks_reset({"anisotropic_filtering","transparency_supersampling"});
        // The platform's own defaults (each port's start values); the graphics API stays the one chosen.
        if(auto* backend=video_backend())if(auto d=backend->default_settings()){
            d->api=backend->current().api;backend->apply(*d);rows().edit=backend->current();settings_rows_changed(Option::Reset);}
        g_original_reset=true;return true;
    }
    if(o==Option::Enhancements){enhancements_menu_start();return true;}
    if(o!=Option::CustomView)return false;
    view_editor_start();return view_editor_active();
}
namespace { unsigned g_footer_frames{}; }
void settings_mark_reset_footer(){g_footer_frames=2;}
bool SettingsAccess::reset_footer(FrontendTitleWidgets& w,ResetTarget target){
    g_footer_frames=2;
    auto yes=w.object_.sub(0x9bc,platform::PcFrontendWindowBytes).sub(0xdec,platform::PcTextWidgetBytes);
    return platform::frontend_text_set_48f280(yes,ui_text(reset_armed(target)?"CONFIRM?":"RESET"),yes.u32(0x450),yes.u32(0x474));
}
bool settings_reset_footer_shown(){if(!g_footer_frames)return false;--g_footer_frames;return true;}
bool settings_reset_press(){return settings_confirm_option(Option::Reset);}
bool settings_confirm(std::size_t row){
    const auto& r=rows();
    return row<r.options.size()&&settings_confirm_option(r.options[row]);
}
}
