// Offline capability adapters. All displayed values are formatted by the game's menu model.
#pragma once
#include "enhancements/gpu_backend.hpp"
#include "enhancements/fsr.hpp"
#include "enhancements/tweaks.hpp"

namespace menu_choices {
namespace en=outrun::enhancements;
struct Backend final:en::VideoBackend {
 std::string platform;en::VideoSettings state;en::GpuVideoBackend gpu;
 bool handheld{},vita{},desktop{};
 explicit Backend(std::string name,unsigned api,double refresh):platform(std::move(name)),gpu("",state){
  handheld=platform.rfind("switch-",0)==0;vita=platform.rfind("vita",0)==0;
  desktop=platform=="windows"||platform=="linux"||platform=="macos";
  state.widescreen=true;state.wide=en::WideAspect::R16x9;
  const unsigned h=vita?544:platform=="switch-handheld"?720:1080;
  state.resolution=vita?en::Resolution{960,544}:en::resolution_at(h,true);
  if(desktop){
   gpu.set_output_aspect(16.f/9.f);
   gpu.set_frame_rates_for_screen([refresh]{return refresh;},{},platform!="macos");
   if(platform!="macos"){
    gpu.set_wide_aspects({en::WideAspect::R16x10,en::WideAspect::R16x9,en::WideAspect::R21x9,en::WideAspect::R32x9});
    gpu.set_display_mode([](bool){});
   }
  }else if(platform=="ps5"||platform=="xbox")gpu.set_frame_rates(refresh>=119?std::vector<unsigned>{60,120}:std::vector<unsigned>{60});
  gpu.set_msaa_available(!vita,!vita&&!handheld);
  gpu.set_transparency_sample_available(platform=="ps5"||platform=="windows"||platform=="linux");
  if(platform=="windows")gpu.set_graphics_apis({{"vulkan","Vulkan"},{"d3d12","Direct3D 12"},{"d3d11","Direct3D 11"}},0,[](std::uint8_t){return true;});
  if(desktop){
   std::vector<en::FsrVersion> versions;
   if(platform=="macos")versions={en::FsrVersion::MetalFx};
   else if(platform!="windows"||api!=2){versions={en::FsrVersion::Fsr31,en::FsrVersion::Fsr4Int8};if(platform=="windows"&&api==1)versions.push_back(en::FsrVersion::Dlss);}
   gpu.set_fsr_versions(versions,[](const en::FsrSettings&){});
   gpu.set_frame_generation_available(platform!="macos"&&(platform!="windows"||api!=2));
   gpu.set_dlss_generation(platform=="windows"&&api==1?4:0);
  }
 }
 bool widescreen_available()const override{return true;}
 std::vector<en::WideAspect> wide_aspects()const override{return vita?std::vector<en::WideAspect>{en::WideAspect::R16x9}:gpu.wide_aspects();}
 float screen_aspect()const override{return desktop?gpu.screen_aspect():0.f;}
 std::vector<unsigned> heights()const override{
  if(vita)return {360,480,544};
  if(handheld){std::vector<unsigned> out;const unsigned h=platform=="switch-handheld"?720:1080;for(unsigned p=50;p<=100;p+=10)out.push_back(h*p/100);return out;}
  return gpu.heights();
 }
 std::vector<en::Antialiasing> antialiasing_modes()const override{
  if(vita)return {en::Antialiasing::Off,en::Antialiasing::Fxaa};
  if(handheld)return {en::Antialiasing::Off,en::Antialiasing::Fxaa,en::Antialiasing::Msaa2x};
  return gpu.antialiasing_modes();
 }
 std::vector<en::TransparencyAa> transparency_aa_modes()const override{return handheld?en::VideoBackend::transparency_aa_modes():gpu.transparency_aa_modes();}
 std::vector<unsigned> frame_rates()const override{return vita?std::vector<unsigned>{30,60}:gpu.frame_rates();}
 std::vector<en::FsrVersion> fsr_versions()const override{return gpu.fsr_versions();}
 bool frame_generation_available()const override{return gpu.frame_generation_available();}
 unsigned dlss_generation_max()const override{return gpu.dlss_generation_max();}
 std::vector<std::string> graphics_apis()const override{return gpu.graphics_apis();}
 bool graphics_api_live()const override{return gpu.graphics_api_live();}
 bool display_mode_available()const override{return gpu.display_mode_available();}
 std::vector<unsigned> handheld_gpu_clocks()const override{return {};}
 en::VideoSettings current()const override{return state;}
 void apply(const en::VideoSettings&)override{throw std::runtime_error("Offline choices must never apply runtime settings");}
};
struct Definition{const char* id;const char* label;en::SettingsOption option;};
inline constexpr Definition Definitions[]{
 {"display-mode","DISPLAY MODE",en::SettingsOption::DisplayMode},{"aspect-ratio","ASPECT RATIO",en::SettingsOption::Aspect},
 {"resolution","RESOLUTION",en::SettingsOption::Resolution},{"graphics-api","GRAPHICS API",en::SettingsOption::GraphicsApi},
 {"frame-rate","FRAME RATE",en::SettingsOption::FrameRate},{"upscaling","UPSCALING",en::SettingsOption::Upscaler},
 {"fsr-processing","FSR PROCESSING",en::SettingsOption::FsrProcessing},{"fsr-sharpening","FSR SHARPENING",en::SettingsOption::FsrSharpening},
 {"frame-generation","FRAME GENERATION",en::SettingsOption::FrameGeneration},{"anti-aliasing","ANTI-ALIASING",en::SettingsOption::Antialiasing},
 {"handheld-gpu","HANDHELD GPU",en::SettingsOption::HandheldGpu},{"texture-filter","TEXTURE FILTER",en::SettingsOption::Anisotropy},
 {"language","LANGUAGE",en::SettingsOption::Language}};
template<class Quote>void write(const std::string& request,const std::string& destination,const std::vector<std::string>& camera,Quote quote){
 std::ifstream input(request);std::string line,platform="ps5";std::map<std::string,unsigned> selected;double refresh=120;
 while(std::getline(input,line)){const auto tab=line.find('\t');if(tab==std::string::npos)continue;const auto key=line.substr(0,tab),value=line.substr(tab+1);
  if(key=="platform")platform=value;else if(key=="refresh")refresh=std::stod(value);else selected[key]=unsigned(std::stoul(value));}
 Backend backend(platform,selected.count("graphics-api")?selected["graphics-api"]:0,refresh);
 // Shared AA stepping can update an in-memory flag; never bind it to a writable options path.
 if(!en::tweaks_options_path().empty())throw std::runtime_error("Offline choice evaluation must have no settings path");
 const auto saved_alpha=en::transparency_aa();
 const bool saved_models=en::tweak_on(en::Tweak::ArcadeModels),saved_custom=en::tweak_on(en::Tweak::CustomView);
 if(selected.count("models"))en::set_tweak(en::Tweak::ArcadeModels,selected["models"]!=0);
 if(selected.count("custom-view"))en::set_tweak(en::Tweak::CustomView,selected["custom-view"]!=0);
 for(const auto& d:Definitions){
  if(!selected.count(d.id)||d.option==en::SettingsOption::Anisotropy||d.option==en::SettingsOption::Language)continue;
  for(unsigned step=0;step<256;++step){int index{};const auto choices=en::settings_choices(backend,backend.state,d.option,index);if(choices.empty())break;
   const unsigned to=std::min<unsigned>(selected[d.id],unsigned(choices.size()-1));if(unsigned(index)==to)break;
   if(!en::settings_change(backend,backend.state,d.option,to>unsigned(index)))break;}
 }
 const auto available=en::settings_options(backend);
 std::ofstream out(destination);out<<'{';bool first=true;
 for(const auto& d:Definitions){int index{};const auto choices=en::settings_choices(backend,backend.state,d.option,index);
  if((d.option==en::SettingsOption::Anisotropy||d.option==en::SettingsOption::Language)&&selected.count(d.id)&&!choices.empty())index=int(std::min<unsigned>(selected[d.id],unsigned(choices.size()-1)));
  if(!first)out<<',';first=false;out<<quote(d.id)<<":{\"label\":"<<quote(d.label)<<",\"choices\":[";
  for(unsigned i=0;i<choices.size();++i){if(i)out<<',';out<<quote(choices[i]);}
  out<<"],\"index\":"<<index<<",\"available\":"<<(std::find(available.begin(),available.end(),d.option)!=available.end()?"true":"false")<<'}';}
 auto emit=[&](const char* id,const std::vector<std::string>& choices,int index){
  if(selected.count(id)&&!choices.empty())index=int(std::min<unsigned>(selected[id],unsigned(choices.size()-1)));
  out<<','<<quote(id)<<":{\"choices\":[";for(unsigned i=0;i<choices.size();++i){if(i)out<<',';out<<quote(choices[i]);}out<<"],\"index\":"<<index<<",\"available\":true}";};
 auto camera_choices=camera;if(!en::custom_view_start_available()&&!camera_choices.empty())camera_choices.pop_back();
 emit("camera",camera_choices,2);
 int lighting_index{};const auto lighting=en::enhancements_choices(en::EnhancementsRow::XboxLighting,lighting_index);emit("lighting",lighting,lighting_index);
 out<<'}';en::set_transparency_aa(saved_alpha);en::set_tweak(en::Tweak::ArcadeModels,saved_models);en::set_tweak(en::Tweak::CustomView,saved_custom);
}
}
