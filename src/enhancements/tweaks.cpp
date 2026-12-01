#include "enhancements/tweaks.hpp"
#include "enhancements/arcade_models.hpp"
#include <atomic>
#include "system/dev_hooks.hpp"   // DevSwitches: debug_course
#include "enhancements/frame_rate.hpp"
#include "platform/pc_screen.hpp"
#include "enhancements/camera_znear.hpp"
#include "enhancements/camera_views.hpp"
#include "enhancements/cd_switcher.hpp"
#include "enhancements/button_icons.hpp"
#include "enhancements/texture_packs.hpp"   // hd_pack
#include "enhancements/video.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include "platform/gameplay_diagnostics.hpp"   // OR2_DRAW_DISTANCE_UNCLAMPED (diag test)
#include <cstring>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

namespace outrun::enhancements {
namespace {
#ifdef __SWITCH__
constexpr bool OnSwitch=true;    // draw-distance tweaks off by default on the console
#else
constexpr bool OnSwitch=false;
#endif
// The Vita starts at the minimum, below the Switch (r4dius 2026-10-14): every enhancement that
// costs GPU or CPU time off (vita/source/main.cpp OptionsDefault) but the car shadow, the
// reflections at 128 with one face a frame.
#ifdef OR2_VITA
constexpr bool OnVita=true;
#else
constexpr bool OnVita=false;
#endif
constexpr bool Light=OnSwitch||OnVita;   // the handhelds' lighter defaults
std::atomic<bool> g_course_geometry_fixes{true};
std::atomic<bool> g_course_texture_fixes{false};
std::atomic<bool> g_xbox_lighting_active{false};
std::atomic<bool> g_requested_arcade_models{!OnVita};
std::atomic<int> g_rendering_arcade_models{-1};
const void* g_rendering_models_owner{}; // main-thread model commit owner
struct Entry {const char* key;bool on;};
// The defaults (also written to options.ini by tweaks_write_missing).
std::array<Entry,std::size_t(Tweak::Count)> defaults(){
    return {{{"screen_edge_cull_fix",!OnVita},{"skip_logos",true},{"protect_login_data",true},{"lens_flare_path_fix",true},{"sky_glow",!OnVita},{"car_base_shadow",true},{"particle_rendering_fix",true},{"double_side_shading_fix",true},{"hi_def_characters",!OnVita},{"restore_jp_clarissa",true},{"vibration",true},{"file_load_slice_fix",true},{"pegasus_clop_fix",true},{"right_bunki_anim_fix",true},{"z_precision_fix",true},{"stable_draw_sort",true},{"steering_curve_bypass",true},{"random_highway_anim_sets",true},{"music_wav",true},{"disable_stage_culling",false},{"disable_vehicle_lods",false},{"menu_selection_wrap",false},{"fireworks_fix",true},{"hud_toggle",true},{"tv_camera",false},{"extra_views",false},{"custom_view",true},{"cd_switcher",true},{"sun_flare",!OnVita},{"xbox_lighting",!OnVita},{"allow_horn",true},{"smooth_view_blend",true},{"psp_stage_pack",false},{"arcade_textures",!OnVita},{"arcade_models",!OnVita},{"render_worker",false},{"look_around",true},{"show_outrun_miles",true},{"disable_countdown_timer",false},{"c2c_manual_default",false},{"hide_online_text",true},{"cd_switcher_title",true},{"cd_switcher_shuffle",false},{"holly_course_2",true},{"upnp",true},{"server_notifications",true},{"online_chat",true},{"unlock_all_cars",false},{"unlock_all_courses",false},{"log_file",false},{"car_lighting_pc",OnVita},{"water_mipmaps",true},{"scenery_behind_fix",true},{"arcade_hud",OnSwitch},{"water_backdrop_fix",true},{"course_geometry_fixes",true},{"course_texture_fixes",false},{"traffic_shadows",OnSwitch||!Light},{"reflection_freeze_fix",true}}};
}
std::array<Entry,std::size_t(Tweak::Count)>& table(){static auto t=defaults();return t;}
std::string trim(std::string s){
    while(!s.empty()&&(s.back()=='\r'||s.back()==' '||s.back()=='\t'))s.pop_back();
    while(!s.empty()&&(s.front()==' '||s.front()=='\t'))s.erase(s.begin());
    return s;
}
bool parse_bool(const std::string& v,bool& out){
    const auto t=trim(v);if(t=="1"){out=true;return true;}if(t=="0"){out=false;return true;}return false;
}
float g_shadow_scale=1.f;
bool g_sky_glow_fast=false;   // sky_glow=fast
bool g_countdown_hidden=false;   // disable_countdown_timer=hide
constexpr GlowQuality DefaultGlowQuality=OnSwitch?GlowQuality::Medium:GlowQuality::High;   // Switch: Medium (user 2026-12-01)
GlowQuality g_glow_quality=DefaultGlowQuality;
bool parse_glow_quality(const std::string& value,GlowQuality& quality){
    const auto v=trim(value);
    if(v=="low"||v=="0"){quality=GlowQuality::Low;return true;}
    if(v=="medium"||v=="3"){quality=GlowQuality::Medium;return true;}
    if(v=="high"||v=="1"){quality=GlowQuality::High;return true;}
    if(v=="very_high"||v=="2"){quality=GlowQuality::VeryHigh;return true;}
    return false;
}
constexpr bool DefaultArcadeSun=!OnVita;
bool g_arcade_sun_style=DefaultArcadeSun;
bool parse_sun_style(const std::string& value,int& style){
    const auto v=trim(value);
    if(v=="auto"){style=-1;return true;}
    if(v=="0"||v=="pc"){style=0;return true;}
    if(v=="1"||v=="arcade"){style=1;return true;}
    return false;
}
// SMALL OBJECTS (small_object_range): 0 (the PC's size cutoff), 1 or 2 (small scenery kept 2 / 4 times farther).
constexpr unsigned DefaultSmallObjectRange=OnVita?0u:1u;
unsigned g_small_object_range=DefaultSmallObjectRange;
// SUN STRENGTH / BLOOM STRENGTH: 0..100 in steps of 25 (sun_strength / glow_strength). 0 is the
// menu's Off: no sun glow or flare / the bloom passes are skipped. 100 is the effect as drawn.
constexpr unsigned DefaultGlowStrength=OnVita?0u:100u;   // the Vita: no bloom passes by default
unsigned g_sun_strength=100,g_glow_strength=DefaultGlowStrength;
bool parse_strength(const std::string& value,unsigned& out){
    const auto v=trim(value);if(v.empty()||v.find_first_not_of("0123456789")!=std::string::npos||v.size()>3)return false;
    const unsigned n=unsigned(std::stoul(v));if(n>100u)return false;out=(n+12u)/25u*25u;return true;
}
constexpr unsigned DefaultVibrationStrength=100;
unsigned g_vibration_strength=DefaultVibrationStrength;
constexpr unsigned DefaultAnisotropy=OnVita?0u:OnSwitch?4u:16u;   // the consoles' GPU: a lighter default
unsigned g_anisotropy=DefaultAnisotropy;
constexpr const char* AnisotropyKey="anisotropic_filtering";
constexpr const char* ReflectionSizeKey="reflection_resolution";
constexpr const char* ReflectionRateKey="reflection_update_rate";
// CAR REFLECTIONS defaults (user 2026-11-30): Max (512, every face) on the desktops and PS5, Medium (256, 2 faces a
// frame) on the Switch; the Vita keeps the PC's 128 with one face a frame.
constexpr unsigned DefaultReflectionSize=OnVita?0u:OnSwitch?256u:512u;
constexpr float DefaultReflectionRate=OnVita?1.f/6.f:OnSwitch?2.f/6.f:1.f;   // Vita: one face a frame
unsigned g_reflection_size=DefaultReflectionSize;float g_reflection_rate=DefaultReflectionRate;
bool g_reflection_size_changed=false;   // REFLECTION SIZE: the cube is made again (tweak_reflection_size_take_change)
float g_reflection_pending=0.f;
constexpr const char* SteeringDeadZoneKey="steering_dead_zone";
constexpr const char* SteeringSensitivityKey="steering_sensitivity";
int g_steering_sensitivity=-1;
float g_steering_dead_zone=0.1f;   // < 0: off (the PC's)
constexpr const char* VibrationStrengthKey="vibration_strength";
constexpr const char* DrawDistanceKey="draw_distance";
constexpr const char* TrafficShadowDistanceKey="traffic_shadow_distance";
constexpr unsigned DefaultTrafficShadowDistance=OnSwitch?120u:90u;   // Switch: High (user, 2026-12-01)
unsigned g_traffic_shadow_distance=DefaultTrafficShadowDistance;
bool parse_traffic_shadow_distance(const std::string& value,unsigned& distance){
    const auto v=trim(value);
    if(v=="60"){distance=60u;return true;}
    if(v=="90"){distance=90u;return true;}
    if(v=="120"){distance=120u;return true;}
    return false;
}
// High (256 sections) is the default. Handhelds retain their lighter profile.
// Explicit saved values are preserved; 0 selects the PC's single section.
// DRAW DISTANCE defaults (user 2026-11-30): High (128, small objects x2) on the desktops and PS5, Medium (16, x2)
// on the Switch, Very Low on the Vita (lod_bias 1, see DefaultLodBias).
constexpr unsigned DefaultDrawDistance=OnVita?0u:128u;   // Medium (128 with culling, small objects x2) on Switch, PC and PS5
unsigned g_draw_distance=DefaultDrawDistance;
// lod_bias: steps added to 404B00's size exponent (coarser meshes and the small-object cutoff at
// half the distance per step); the Vita's CPU starts at 1, elsewhere 0 (the PC).
constexpr const char* LodBiasKey="lod_bias";
constexpr unsigned DefaultLodBias=OnVita?1u:0u;
unsigned g_lod_bias=DefaultLodBias;
// debug_course: the 6A54E0 course descriptors' stage folders 0..29 (OutRun 2, then OutRun 2 SP), then
// the OutRun 2 Xbox bonus sections and its two bonus courses.
constexpr const char* DebugCourseKey="debug_course";
constexpr const char* DebugCourseKeys[DebugCourseCount]{"palm","lake","indu","alpi","snow","clou","cast","ghos","fore","dese",
    "tuli","metr","ruin","cape","impe","beac","sequ","niag","lasv","alas","gran","sanf","amaz","mach","yose","maya","newy","prin","flor","east",
    "6a","6b","6c","6d","7a","7b","7c","scud","dayt"};
constexpr const char* DebugCourseNames[DebugCourseCount]{"PALM BEACH","DEEP LAKE","INDUSTRIAL COMPLEX","ALPINE","SNOW MOUNTAIN",
    "CLOUDY HIGHLAND","CASTLE WALL","GHOST FOREST","CONIFEROUS FOREST","DESERT","TULIP GARDEN","METROPOLIS","ANCIENT RUINS",
    "CAPE WAY","IMPERIAL AVENUE","BEACH","SEQUOIA","NIAGARA","LAS VEGAS","ALASKA","GRAND CANYON","SAN FRANCISCO","AMAZON",
    "MACHU PICCHU","YOSEMITE","MAYA","NEW YORK","PRINCE EDWARD ISLAND","FLORIDA","EASTER ISLAND",
    "SCUD RACE 1","SCUD RACE 2","SCUD RACE 3","SCUD RACE 4","DAYTONA USA 2 1","DAYTONA USA 2 2","DAYTONA USA 2 3",
    "SCUD RACE","DAYTONA USA 2"};
int g_debug_course=-1;
bool parse_debug_course(const std::string& v,int& out){
    const auto t=trim(v);
    if(t=="off"||t=="0"){out=-1;return true;}
    for(int i=0;i<DebugCourseCount;++i)if(t==DebugCourseKeys[i]){out=i;return true;}
    return false;
}
bool parse_lod_bias(const std::string& v,unsigned& out){
    const auto t=trim(v);if(t.size()!=1||t[0]<'0'||t[0]>'3')return false;out=unsigned(t[0]-'0');return true;}
bool parse_sections(const std::string& v,unsigned& out){
    const auto t=trim(v);if(t.empty()||t.size()>4)return false;
    for(const char c:t)if(c<'0'||c>'9')return false;
    const unsigned n=unsigned(std::stoul(t));if(n>1024u)return false;
    out=n;return true;
}
bool parse_percent(const std::string& v,unsigned& out){
    const auto t=trim(v);if(t.empty()||t.size()>3)return false;
    for(const char c:t)if(c<'0'||c>'9')return false;
    const unsigned n=unsigned(std::stoul(t));if(n>100)return false;
    out=n;return true;
}
bool parse_reflection_size(const std::string& v,unsigned& out){
    const auto t=trim(v);if(t.empty()||t.size()>4)return false;
    for(const char c:t)if(c<'0'||c>'9')return false;
    const unsigned n=unsigned(std::stoul(t));if(n!=0u&&(n<16u||n>4096u))return false;
    out=n;return true;
}
bool parse_dead_zone(const std::string& v,float& out){
    const auto t=trim(v);if(t=="off"){out=-1.f;return true;}
    if(t.empty()||t.size()>8)return false;
    for(const char c:t)if(!((c>='0'&&c<='9')||c=='.'))return false;
    char* end{};const float f=std::strtof(t.c_str(),&end);
    if(end!=t.c_str()+t.size()||!(f>=0.f&&f<=0.9f))return false;
    out=f;return true;
}
bool parse_anisotropy(const std::string& v,unsigned& out){
    unsigned n;if(!parse_percent(v,n)||n==1u||n>16u)return false;
    out=n;return true;
}
// car_base_shadow: 0, 1 or a decimal in (0, 1] (the alpha scale).
bool parse_scale(const std::string& v,float& out){
    const auto t=trim(v);if(t.empty()||t.size()>12)return false;
    for(const char c:t)if(!((c>='0'&&c<='9')||c=='.'))return false;
    char* end{};const float f=std::strtof(t.c_str(),&end);
    if(end!=t.c_str()+t.size()||!(f>=0.f&&f<=1.f))return false;
    out=f;return true;
}
bool parse_rate(const std::string& v,float& out){
    float f;if(!parse_scale(v,f))return false;
    out=f;return true;
}
// A key's 0/1 value; skip_logos also takes the values of its former Settings row.
bool parse_value(const char* key,const std::string& v,bool& out){
    if(std::string(key)=="car_base_shadow"){float f;if(!parse_scale(v,f))return false;out=f>0.f;return true;}
    if(std::string(key)=="sky_glow"&&trim(v)=="fast"){out=true;return true;}   // SKY GLOW Fast (sky_glow_fast)
    if(std::string(key)=="disable_countdown_timer"&&trim(v)=="hide"){out=true;return true;}   // NO TIMER Hidden (countdown_hidden)
    if(std::string(key)=="skip_logos"){const auto t=trim(v);
        if(t=="button"||t=="always"){out=true;return true;}if(t=="off"){out=false;return true;}}
    return parse_bool(v,out);
}
constexpr const char* TransparencyKey="transparency_supersampling";
constexpr const char* OnlineServerKey="online_server";
std::string g_online_server{OnlineServerDefault};
// online_server: a host name (letters, digits, '.', '-'), or off / 0 for the original servers.
bool parse_server(const std::string& v,std::string& out){
    const auto t=trim(v);
    if(t=="off"||t=="0"){out.clear();return true;}
    if(t.empty()||t.size()>253)return false;
    for(const char c:t)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='-'))return false;
    out=t;return true;
}
TransparencyAa g_transparency{transparency_aa_default()};
bool parse_transparency(const std::string& v,TransparencyAa& out){
    const auto t=trim(v);
    if(t=="1"||t=="sample"){out=TransparencyAa::Sample;return true;}
    if(t=="coverage"){out=TransparencyAa::Sample;return true;}   // the former alpha-to-coverage choice
    if(t=="0"){out=TransparencyAa::Off;return true;}
    return false;
}
}
const char* tweak_key(Tweak t){return t<Tweak::Count?table()[std::size_t(t)].key:"";}
bool rendering_arcade_models(){
    const auto active=g_rendering_arcade_models.load(std::memory_order_relaxed);
    return active<0?g_requested_arcade_models.load(std::memory_order_relaxed):active!=0;
}
bool xbox_lighting_requested(){return table()[std::size_t(Tweak::XboxLighting)].on;}
bool arcade_light_range(){return xbox_lighting_requested();}
bool tweak_on(Tweak t){
    if(t==Tweak::ArcadeModels)return g_requested_arcade_models.load(std::memory_order_relaxed);
    if(t==Tweak::XboxLighting)return g_xbox_lighting_active.load(std::memory_order_relaxed);
    if(t==Tweak::CourseGeometryFixes)return g_course_geometry_fixes.load();
    if(t==Tweak::CourseTextureFixes)return g_course_texture_fixes.load();
    return t<Tweak::Count&&table()[std::size_t(t)].on;
}
namespace {
// The header-only copies (camera_znear.hpp) read by libraries that do not link this file.
void sync_inline(){
    // The render thread reads the effective value while the menu retains the PC preference.
    g_requested_arcade_models.store(table()[std::size_t(Tweak::ArcadeModels)].on,std::memory_order_relaxed);
    g_xbox_lighting_active.store(table()[std::size_t(Tweak::XboxLighting)].on&&
                                !rendering_arcade_models(),std::memory_order_relaxed);
    const bool geometry_fixes=table()[std::size_t(Tweak::CourseGeometryFixes)].on;
    const bool texture_fixes=table()[std::size_t(Tweak::CourseTextureFixes)].on;
    const bool geometry_changed=g_course_geometry_fixes.exchange(geometry_fixes)!=geometry_fixes;
    const bool texture_changed=g_course_texture_fixes.exchange(texture_fixes)!=texture_fixes;
    if(geometry_changed||texture_changed)arcade_models_changed();
    g_camera_znear.enabled=tweak_on(Tweak::ZPrecisionFix);
    auto& v=g_camera_views;v.tv=tweak_on(Tweak::TvCamera);v.extra_views=tweak_on(Tweak::ExtraViews);
    v.custom_on=tweak_on(Tweak::CustomView);v.smooth_blend=tweak_on(Tweak::SmoothViewBlend);v.look_on=tweak_on(Tweak::LookAround);
}
// custom_view_height / _distance / _pitch / _fov: a number inside the row's range.
struct CustomKey { const char* key;CustomViewRow row; };
constexpr CustomKey CustomKeys[]{{"custom_view_height",CustomViewRow::Height},{"custom_view_distance",CustomViewRow::Distance},
    {"custom_view_pitch",CustomViewRow::Pitch},{"custom_view_fov",CustomViewRow::Fov}};
bool parse_custom(CustomViewRow r,const std::string& v,float& out){
    const auto t=trim(v);if(t.empty()||t.size()>8)return false;
    for(const char c:t)if(!((c>='0'&&c<='9')||c=='.'||c=='-'))return false;
    char* end{};const float f=std::strtof(t.c_str(),&end);
    float lo,hi,step;custom_view_range(r,lo,hi,step);
    if(end!=t.c_str()+t.size()||!(f>=lo&&f<=hi))return false;
    out=f;return true;
}
std::string custom_number(float v){char t[16];std::snprintf(t,sizeof t,"%g",double(v));return t;}
// hd_pack: off, load, or a folder name of <launch folder>/packs (no path).
bool parse_hd_pack(const std::string& v,std::string& out){
    const auto t=trim(v);
    if(t.empty()||t==".."||t=="."||t.find_first_of("/\\:")!=std::string::npos)return false;
    out=t;return true;
}
}
void set_tweak(Tweak t,bool on){if(t<Tweak::Count)table()[std::size_t(t)].on=on;sync_inline();}
void set_arcade_models_rendering_override(const void* owner,int active){
    if(active<0){
        if(g_rendering_models_owner!=owner)return;
        g_rendering_arcade_models.store(-1,std::memory_order_relaxed);g_rendering_models_owner=nullptr;
    }else{
        g_rendering_models_owner=owner;g_rendering_arcade_models.store(active!=0,std::memory_order_relaxed);
    }
    sync_inline();
}
bool tweak_default(Tweak t){return t<Tweak::Count&&defaults()[std::size_t(t)].on;}
namespace {
bool arcade_tweak_available(Tweak t){
    switch(t){
    case Tweak::ArcadeTextures:return arcade_textures_available();
    case Tweak::ArcadeModels:return arcade_models_available();
    case Tweak::ArcadeHud:return arcade_hud_available();
    default:return true;
    }
}
}
void tweaks_disable_unavailable_arcade(){
    for(const auto t:{Tweak::ArcadeTextures,Tweak::ArcadeModels,Tweak::ArcadeHud})
        if(!arcade_tweak_available(t))set_tweak(t,false);
}
void tweaks_reset(const std::vector<std::string>& keys){
    std::vector<std::pair<std::string,std::string>> out;
    const auto d=defaults();
    for(const auto& key:keys){
        bool done=false;
        for(std::size_t i=0;i<d.size();++i)if(key==d[i].key){
            table()[i].on=d[i].on&&arcade_tweak_available(Tweak(i));out.push_back({key,d[i].on?"1":"0"});done=true;
            if(Tweak(i)==Tweak::CarBaseShadow)g_shadow_scale=1.f;
            if(Tweak(i)==Tweak::SkyGlow)g_sky_glow_fast=false;
            if(Tweak(i)==Tweak::NoCountdown)g_countdown_hidden=false;
        }
        if(done)continue;
        if(key=="glow_quality"){g_glow_quality=DefaultGlowQuality;out.push_back({key,OnSwitch?"medium":"high"});}
        else if(key=="sun_style"){g_arcade_sun_style=DefaultArcadeSun;out.push_back({key,DefaultArcadeSun?"1":"0"});}
        else if(key=="sun_strength"){g_sun_strength=100;out.push_back({key,"100"});}
        else if(key=="small_object_range"){g_small_object_range=DefaultSmallObjectRange;out.push_back({key,std::to_string(DefaultSmallObjectRange)});}
        else if(key=="glow_strength"){g_glow_strength=DefaultGlowStrength;out.push_back({key,std::to_string(DefaultGlowStrength)});}
        else if(key==VibrationStrengthKey){g_vibration_strength=DefaultVibrationStrength;out.push_back({key,std::to_string(DefaultVibrationStrength)});}
        else if(key==SteeringDeadZoneKey){g_steering_dead_zone=0.1f;out.push_back({key,"0.1"});}
        else if(key==DrawDistanceKey){g_draw_distance=DefaultDrawDistance;out.push_back({key,std::to_string(DefaultDrawDistance)});}
        else if(key==TrafficShadowDistanceKey){g_traffic_shadow_distance=DefaultTrafficShadowDistance;out.push_back({key,std::to_string(DefaultTrafficShadowDistance)});}
        else if(key==LodBiasKey){g_lod_bias=DefaultLodBias;out.push_back({key,std::to_string(DefaultLodBias)});}
        else if(key==DebugCourseKey){g_debug_course=-1;out.push_back({key,"off"});}
        else if(key==ReflectionRateKey){g_reflection_rate=DefaultReflectionRate;g_reflection_pending=0.f;
            out.push_back({key,DefaultReflectionRate>0.f?"1":"0"});}
        else if(key==ReflectionSizeKey){set_tweak_reflection_size(DefaultReflectionSize);out.push_back({key,std::to_string(DefaultReflectionSize)});}
        else if(key==AnisotropyKey){g_anisotropy=DefaultAnisotropy;out.push_back({key,std::to_string(DefaultAnisotropy)});}
        else if(key==TransparencyKey){g_transparency=transparency_aa_default();out.push_back({key,transparency_aa_key(g_transparency)});}
        else if(key=="button_icons"){set_button_icons_option(-1);out.push_back({key,"auto"});}
        else if(key=="hd_pack"){texture_packs_select("load");out.push_back({key,"load"});}
        else for(const auto& k:CustomKeys)if(key==k.key){
            static constexpr float Defaults[]{2.f,5.5f,0.f,80.f};   // HEIGHT, DISTANCE, ANGLE, FOV (key_lines)
            const float v=Defaults[std::size_t(k.row)];custom_view_value(k.row)=v;out.push_back({key,custom_number(v)});
        }
    }
    sync_inline();
    if(!tweaks_options_path().empty()&&!out.empty())write_options(tweaks_options_path(),out);
}
namespace { std::string g_options_path; }
const std::string& tweaks_options_path(){return g_options_path;}
void tweaks_load(const std::string& options_path){
    g_options_path=options_path;
    g_steering_sensitivity=-1;
    int saved_sun_style=int(g_arcade_sun_style);
    bool explicit_glow_quality=false;
    std::ifstream in(options_path,std::ios::binary);std::string line;
    while(std::getline(in,line)){
        const auto eq=line.find('=');if(line.empty()||line[0]=='#'||eq==std::string::npos)continue;
        const auto key=trim(line.substr(0,eq));
        for(auto& e:table())if(key==e.key)(void)parse_value(e.key,line.substr(eq+1),e.on);
        {float f;if(key=="car_base_shadow"&&parse_scale(line.substr(eq+1),f)&&f>0.f)g_shadow_scale=f;}
        if(key=="sky_glow")g_sky_glow_fast=trim(line.substr(eq+1))=="fast";
        if(key=="disable_countdown_timer")g_countdown_hidden=trim(line.substr(eq+1))=="hide";
        if(key=="glow_quality")explicit_glow_quality=parse_glow_quality(line.substr(eq+1),g_glow_quality)||explicit_glow_quality;
        if(key=="sun_style")(void)parse_sun_style(line.substr(eq+1),saved_sun_style);
        if(key=="sun_strength")(void)parse_strength(line.substr(eq+1),g_sun_strength);
        if(key=="small_object_range"){const auto v=trim(line.substr(eq+1));if(v=="0"||v=="1"||v=="2")g_small_object_range=unsigned(v[0]-'0');}
        if(key=="glow_strength")(void)parse_strength(line.substr(eq+1),g_glow_strength);
        if(key==TransparencyKey)(void)parse_transparency(line.substr(eq+1),g_transparency);
        if(key==OnlineServerKey)(void)parse_server(line.substr(eq+1),g_online_server);
        if(key==VibrationStrengthKey)(void)parse_percent(line.substr(eq+1),g_vibration_strength);
        if(key==AnisotropyKey)(void)parse_anisotropy(line.substr(eq+1),g_anisotropy);
        if(key==ReflectionSizeKey)(void)parse_reflection_size(line.substr(eq+1),g_reflection_size);
        if(key==ReflectionRateKey)(void)parse_rate(line.substr(eq+1),g_reflection_rate);
        if(key==SteeringDeadZoneKey)(void)parse_dead_zone(line.substr(eq+1),g_steering_dead_zone);
        if(key==SteeringSensitivityKey){const auto value=trim(line.substr(eq+1));char* end{};const long level=std::strtol(value.c_str(),&end,10);
            if(value=="off")g_steering_sensitivity=-1;
            else if(end!=value.c_str()&&*end==0&&level>=0&&level<=10)g_steering_sensitivity=int(level);
        }
        if(key==DrawDistanceKey)(void)parse_sections(line.substr(eq+1),g_draw_distance);
        if(key==TrafficShadowDistanceKey)(void)parse_traffic_shadow_distance(line.substr(eq+1),g_traffic_shadow_distance);
        if(key==LodBiasKey)(void)parse_lod_bias(line.substr(eq+1),g_lod_bias);
        if(key==DebugCourseKey)(void)parse_debug_course(line.substr(eq+1),g_debug_course);
        for(const auto& k:CustomKeys)if(key==k.key)(void)parse_custom(k.row,line.substr(eq+1),custom_view_value(k.row));
        if(key=="custom_view_start")(void)parse_value("custom_view_start",line.substr(eq+1),g_camera_views.start_custom);
        if(key=="cd_switcher_next_key")(void)parse_key_name(trim(line.substr(eq+1)),cd_switcher_keys().next);
        if(key=="cd_switcher_prev_key")(void)parse_key_name(trim(line.substr(eq+1)),cd_switcher_keys().prev);
        if(key=="cd_switcher_pad")(void)parse_cd_switcher_pad(trim(line.substr(eq+1)),cd_switcher_keys().pad);
        {int f;if(key=="button_icons"&&parse_button_icons(line.substr(eq+1),f))set_button_icons_option(f);}
        {std::string h;if(key=="hd_pack"&&parse_hd_pack(line.substr(eq+1),h))texture_packs_select(h);}
    }
    if(g_sky_glow_fast&&!explicit_glow_quality)g_glow_quality=GlowQuality::Low;
    if(saved_sun_style<0){
        // Preserve the profile selected by a legacy Auto setting, then save it explicitly.
        // The parsed preference is published to worker readers by sync_inline
        // below; the current atomic still contains the previous request here.
        g_arcade_sun_style=table()[std::size_t(Tweak::ArcadeModels)].on;
        in.close();
        (void)write_options(options_path,{{"sun_style",g_arcade_sun_style?"1":"0"}});
    }else g_arcade_sun_style=saved_sun_style!=0;
    // Legacy extended distances with the PC's culling map to Normal (16 sections).
    // The extended sections now combine with the game's culling (DRAW DISTANCE High / Very High / Max, user
    // 2026-11-30); the former clamp to 16 is gone.
    sync_inline();
}
bool is_tweak_option(const std::string& key,const std::string& value){
    if(key=="glow_quality"){GlowQuality quality;return parse_glow_quality(value,quality);}
    if(key=="sun_style"){int style;return parse_sun_style(value,style);}
    if(key=="sun_strength"||key=="glow_strength"){unsigned n;return parse_strength(value,n);}
    if(key=="small_object_range"){const auto v=trim(value);return v=="0"||v=="1"||v=="2";}
    bool b{};
    for(const auto& e:table())if(key==e.key)return parse_value(e.key,value,b);
    TransparencyAa t;if(key==TransparencyKey)return parse_transparency(value,t);
    std::string h;if(key==OnlineServerKey)return parse_server(value,h);
    unsigned n;if(key==VibrationStrengthKey)return parse_percent(value,n);
    if(key==AnisotropyKey)return parse_anisotropy(value,n);
    if(key==ReflectionSizeKey)return parse_reflection_size(value,n);
    float r;if(key==ReflectionRateKey)return parse_rate(value,r);
    if(key==SteeringDeadZoneKey)return parse_dead_zone(value,r);
    if(key==DrawDistanceKey)return parse_sections(value,n);
    if(key==TrafficShadowDistanceKey)return parse_traffic_shadow_distance(value,n);
    if(key==LodBiasKey)return parse_lod_bias(value,n);
    {int d;if(key==DebugCourseKey)return parse_debug_course(value,d);}
    for(const auto& k:CustomKeys)if(key==k.key)return parse_custom(k.row,value,r);
    {bool on;if(key=="custom_view_start")return parse_value("custom_view_start",value,on);}
    {std::uint8_t d;
     if(key=="cd_switcher_next_key"||key=="cd_switcher_prev_key")return parse_key_name(trim(value),d);
     CdSwitcherPad cp;if(key=="cd_switcher_pad")return parse_cd_switcher_pad(trim(value),cp);}
    {int f;if(key=="button_icons")return parse_button_icons(value,f);}
    if(key=="hd_pack")return parse_hd_pack(value,h);
    return false;
}
const std::string& online_server(){return g_online_server;}
void set_online_server(const std::string& host){g_online_server=host;}
TransparencyAa transparency_aa_default(){
#if defined(__SWITCH__)||defined(OR2_VITA)
    return TransparencyAa::Off;      // measured on the console: per-sample costs up to half the frame rate
#else
    return TransparencyAa::Sample;
#endif
}
TransparencyAa transparency_aa(){return g_transparency;}
void set_transparency_aa(TransparencyAa t){g_transparency=t;}
const char* transparency_aa_key(TransparencyAa t){return t==TransparencyAa::Off?"0":"1";}
// The glare switch is always set; BLOOM STRENGTH 0 skips the glare passes (the frame inputs), so a live
// change needs no restart. Both styles glow: BLOOM Arcade is the console's glow (sky_glow), BLOOM PC the PC's glare.
// The retail PC never shows its glare (the ini leaves the switch at 0) and links an empty exposure fragment, so
// the glare alone reads the whole image as bright: the scenery writes its exposure whenever a glow is drawn
// (sky_glow.hpp glow_exposure_on). 100% is each glow as drawn; BLOOM STRENGTH only scales it down.
std::uint32_t tweak_windowed_95af08(std::uint32_t v){
    return ((v>>8)&0xffu)==0u?(v&~0xff00u)|0x100u:v;
}
std::uint32_t car_base_shadow_value(float alpha){
    if(!tweak_on(Tweak::CarBaseShadow))return 0u;
    const float v=alpha*g_shadow_scale;std::uint32_t bits;std::memcpy(&bits,&v,4);return bits;
}
float car_base_shadow_scale(){return g_shadow_scale;}
void set_car_base_shadow_scale(float f){if(f>0.f&&f<=1.f)g_shadow_scale=f;}
bool sky_glow_fast(){return g_sky_glow_fast;}
void set_sky_glow_fast(bool on){g_sky_glow_fast=on;}
bool countdown_hidden(){return g_countdown_hidden&&tweak_on(Tweak::NoCountdown);}
void set_countdown_hidden(bool on){g_countdown_hidden=on;}
GlowQuality glow_quality(){return g_glow_quality;}
void set_glow_quality(GlowQuality quality){if(unsigned(quality)<=unsigned(GlowQuality::Medium))g_glow_quality=quality;}
const char* glow_quality_key(GlowQuality quality){
    switch(quality){case GlowQuality::Low:return "low";case GlowQuality::Medium:return "medium";case GlowQuality::VeryHigh:return "very_high";default:return "high";}
}
void set_arcade_sun_style(bool on){g_arcade_sun_style=on;}
bool arcade_sun_style(){return g_arcade_sun_style;}
unsigned sun_strength(){return g_sun_strength;}
unsigned small_object_range(){return g_small_object_range;}
void set_small_object_range(unsigned n){if(n<=2u)g_small_object_range=n;}
void set_sun_strength(unsigned n){if(n<=100u)g_sun_strength=n;}
unsigned glow_strength(){return g_glow_strength;}
void set_glow_strength(unsigned n){if(n<=100u)g_glow_strength=n;}
std::uint32_t tweak_light_fragment(std::uint32_t i){
    return tweak_on(Tweak::DoubleSideShadingFix)&&(i==2u||i==3u)?i-2u:i;
}
namespace {
std::uint32_t jp_clarissa(std::uint32_t set){return set==6u?5u:set==8u?7u:set;}   // G00_USA -> G00, GH00_USA -> GH00
}
namespace {
std::uint32_t chrset(std::uint32_t set,bool driver,bool hd,bool jp){
    if(!driver&&jp)set=jp_clarissa(set);
    if(!hd)return set;
    if(driver)return set==11u?12u:set;                         // CHR_DR_M00 -> MH00
    return set==9u?10u:set==5u?7u:set==6u?8u:set;              // L00 -> LH00, G00 -> GH00, G00_USA -> GH00_USA
}
bool g_chr_variants[2]{};   // driver, passenger
}
std::uint32_t tweak_chrset(std::uint32_t set,bool driver){
    return chrset(set,driver,tweak_on(Tweak::HiDefCharacters),tweak_on(Tweak::RestoreJpClarissa));
}
std::vector<std::uint32_t> tweak_chrset_variants(std::uint32_t set,bool driver){
    std::vector<std::uint32_t> out;
    for(const bool hd:{false,true})for(const bool jp:{false,true}){
        const auto v=chrset(set,driver,hd,jp);
        if(std::find(out.begin(),out.end(),v)==out.end())out.push_back(v);
    }
    return out;
}
void set_chr_variants_loaded(bool driver,bool loaded){g_chr_variants[driver?0:1]=loaded;}
bool chr_variants_loaded(bool driver){return g_chr_variants[driver?0:1];}
std::string tweak_chr_file(const std::string& name){
    if(!tweak_on(Tweak::HiDefCharacters))return {};
    std::string lower=name;for(auto& ch:lower)ch=char(std::tolower(static_cast<unsigned char>(ch)));
    if(lower=="\\chr\\chr_dr_gh00.bin")return "\\Media\\CHR_DR_GH00.bin";
    if(lower=="\\chr\\chr_dr_gh00_usa.bin")return "\\Media\\CHR_DR_GH00_USA.bin";
    return {};
}
constexpr const char* CustomStartKey="custom_view_start";
bool custom_view_start_available(){return tweak_on(Tweak::CustomView);}
void set_custom_view_start(bool on){
    g_camera_views.start_custom=on;
    const auto& path=tweaks_options_path();if(!path.empty())(void)write_options(path,{{CustomStartKey,on?"1":"0"}});
}
void save_custom_view(){
    const auto& path=tweaks_options_path();if(path.empty())return;
    std::vector<std::pair<std::string,std::string>> values;
    for(const auto& k:CustomKeys)values.push_back({k.key,custom_number(custom_view_value(k.row))});
    (void)write_options(path,values);
}
void tweaks_all_off(){for(auto& e:table())e.on=false;set_button_icons_option(int(ButtonFamily::None));g_anisotropy=0;g_reflection_size=0;g_reflection_rate=0.f;g_steering_dead_zone=-1.f;g_steering_sensitivity=-1;g_draw_distance=0;g_lod_bias=0;g_debug_course=-1;sync_inline();}
unsigned tweak_vibration_strength(){return g_vibration_strength;}
unsigned tweak_anisotropy(){return g_anisotropy;}
std::uint32_t tweak_highway_anim_set(std::uint32_t mode,std::uint32_t a,std::uint32_t b){
    if(!tweak_on(Tweak::RandomHighwayAnimSets))return mode;
    std::uint32_t h=a*0x9e3779b1u^(b+0x7f4a7c15u+(a<<6)+(a>>2));   // a fixed mix: deterministic per fork
    h^=h>>15;h*=0x2c1b3c6du;h^=h>>12;
    return h&3u;
}
int tweak_steering_sensitivity(){return g_steering_sensitivity;}
void set_tweak_steering_sensitivity(int value){
    g_steering_sensitivity=value<0?-1:std::min(value,10);
    if(!tweaks_options_path().empty())write_options(tweaks_options_path(),{{SteeringSensitivityKey,value<0?"off":std::to_string(g_steering_sensitivity)}});
}
float tweak_steering_dead_zone(float original){return g_steering_dead_zone<0.f?original:g_steering_dead_zone;}
void set_tweak_steering_dead_zone(float z){g_steering_dead_zone=z<0.f?-1.f:z>0.9f?0.9f:z;}
unsigned tweak_reflection_size(){return g_reflection_size?g_reflection_size:0x80u;}
void set_tweak_reflection_size(unsigned n){
    if(!(n==0u||(n>=16u&&n<=4096u)))return;
    const unsigned before=tweak_reflection_size();
    g_reflection_size=n;
    if(tweak_reflection_size()!=before)g_reflection_size_changed=true;
}
bool tweak_reflection_size_take_change(){const bool c=g_reflection_size_changed;g_reflection_size_changed=false;return c;}
unsigned tweak_reflection_faces(unsigned original){
    // Above 60 frames per second, a frame without a game tick (frame_rate.hpp) redraws no face: the
    // cube is the tick's, so the cost per second stays the 60 Hz one at 120, 144, 240 Hz...
    if(display_frames()&&display_ticks()==0u)return 0u;
    if(!(g_reflection_rate>0.f))return original;
    g_reflection_pending+=6.f*g_reflection_rate;
    const unsigned faces=unsigned(g_reflection_pending);
    g_reflection_pending-=float(faces);
    return faces;
}
float tweak_reflection_rate(){return g_reflection_rate;}
void set_tweak_reflection_rate(float r){g_reflection_rate=r<0.f?0.f:r>1.f?1.f:r;g_reflection_pending=0.f;}
void set_tweak_anisotropy(unsigned n){g_anisotropy=n>16u?16u:n==1u?0u:n;}
void set_tweak_vibration_strength(unsigned n){g_vibration_strength=std::min(n,100u);}
std::uint32_t tweak_ending_character(std::uint32_t index,std::uint32_t id){
    return tweak_on(Tweak::RestoreJpClarissa)&&index==1u&&id==0xcfu?0xceu:id;
}
float tweak_cull_half_width(){
    return tweak_on(Tweak::ScreenEdgeCullFix)?platform::g_pc_view_half_width:320.0f;
}
unsigned tweak_draw_distance(){return g_draw_distance;}
unsigned tweak_traffic_shadow_distance(){return g_traffic_shadow_distance;}
void set_tweak_traffic_shadow_distance(unsigned distance){
    if(distance==60u||distance==90u||distance==120u)g_traffic_shadow_distance=distance;
}
unsigned tweak_lod_bias(){return g_lod_bias;}
void set_tweak_lod_bias(unsigned n){g_lod_bias=n>3u?3u:n;}
int tweak_debug_course(){return platform::DevSwitches?g_debug_course:-1;}   // a test tool: dev builds only (a debug_course line in options.ini does nothing in a shipped build)
void set_tweak_debug_course(int stage){g_debug_course=stage>=0&&stage<DebugCourseCount?stage:-1;}
const char* debug_course_key(int stage){return stage>=0&&stage<DebugCourseCount?DebugCourseKeys[stage]:"off";}
const char* debug_course_name(int stage){return stage>=0&&stage<DebugCourseCount?DebugCourseNames[stage]:"";}
void set_tweak_draw_distance(unsigned n){g_draw_distance=n>1024u?1024u:n;}
namespace {
// options.ini: one line of help and the key per tweak, in this order.
struct KeyLine { const char* key; const char* help; std::string on; bool active; };
std::vector<KeyLine> key_lines(){
    const auto d=defaults();
    auto b=[&](Tweak t,const char* help){const auto& e=d[std::size_t(t)];return KeyLine{e.key,help,"1",e.on};};
    const auto aa=transparency_aa_default();
    return {
        b(Tweak::SkipLogos,"A press skips the boot logo on screen (0: the logos always play)."),
        b(Tweak::ScreenEdgeCullFix,"Objects at the edges of wide screens are no longer culled early (0: 4:3 culling)."),
        b(Tweak::ProtectLoginData,"The stored online login is encrypted with a per-device key (0: plain text, as the PC)."),
        b(Tweak::LensFlarePathFix,"The lens flare loads from its real folder, so it shows (0: no lens flare, as the PC)."),
        b(Tweak::SkyGlow,"Sky glow: Arcade Models uses the cabinet filter at 200x120. PC Models uses Fast at 160x120 or Full at a quarter of the image (0: the PC's own glare, which the retail game never shows)."),
        b(Tweak::XboxLighting,"LIGHTING Arcade: lights brighter than 1 keep their range (halved for the vertex colour, doubled back by the first texture stage), for PC and arcade models (0: PC, clipped at 1)."),
        b(Tweak::SunFlare,"The sun's brightness and flare follow how much of it the scenery hides (0: the occlusion object as the PC draws it, which the port's renderers never count: a dim sun)."),
        {"sun_style","Arcade sun visibility and screen-edge fade (0: PC sun profile).","1",DefaultArcadeSun},
        {"small_object_range","Small scenery (people, rocks, signs) kept 2 (1) or 4 (2) times farther before the size cutoff hides it (0: the PC).","1",DefaultSmallObjectRange!=0u},
        {"sun_strength","Sun glow and flare strength in percent, 0..100 (100: as drawn; 0: no glow or flare).","100",true},
        {"glow_strength","Bloom strength in percent, 0..100 by 25, for BLOOM Arcade and PC; 0 skips the bloom passes.",std::to_string(DefaultGlowStrength),true},
        {"glow_quality","Bloom sampling quality for PC and arcade models: low uses 200x120, medium uses 400x240 with the same single reduction, high uses quarter resolution, very_high uses half resolution (default: medium on Switch, high elsewhere). Lighting and sun-flare parameters stay unchanged.",OnSwitch?"medium":"high",true},
        {"car_base_shadow","The shadow under the cars; 0..1 scales its strength (0: no shadow, as the PC).","1",d[std::size_t(Tweak::CarBaseShadow)].on},
        b(Tweak::TrafficShadows,"Draw directional shadows for traffic, trailers and rivals. Works with PC assets."),
        {TrafficShadowDistanceKey,"Traffic shadow range in camera-depth metres: Low 60, Medium 90 or High 120 (default: High on Switch, Medium elsewhere), with a smooth fade over its outer half. Requires traffic_shadows=1.",OnSwitch?"120":"90",true},
        b(Tweak::ParticleRenderingFix,"Grass and gravel particles at the console's size and place (0: as the PC)."),
        b(Tweak::DoubleSideShadingFix,"Correct shading on cutscene characters and some stage models (0: as the PC)."),
        b(Tweak::HiDefCharacters,"The detailed character models (0: the PC's models)."),
        b(Tweak::RestoreJpClarissa,"The Japanese Clarissa model (0: the PC's export model)."),
        b(Tweak::Vibration,"Controller vibration, the Xbox version's, HD on Switch and DualSense pads (0: no vibration, as the PC)."),
        {"vibration_strength","Vibration strength in percent, 0..100.",std::to_string(DefaultVibrationStrength),true},
        b(Tweak::HudToggle,"F10 or the D-pad left hides / shows the race HUD with a short fade (0: no key, as the PC)."),
        b(Tweak::OutRunMiles,"The menus' \"Not Signed In\" line also shows the license's OutRun miles (0: as the PC)."),
        b(Tweak::NoCountdown,"The race timer no longer counts down: a leisurely drive with no time over. hide: the timer is also hidden (0: the timer runs, as the PC)."),
        b(Tweak::C2cManual,"Coast 2 Coast's transmission choice starts on MANUAL (0: AUTOMATIC first, as the PC)."),
        b(Tweak::HollyCourse2,"Coast 2 Coast: Holly's second course set (MIX 2, PSP) as an eighth box under Flagman 4, shown once Holly 1 reaches rank A (0: seven boxes, as the PC)."),
        b(Tweak::Upnp,"Online: the game's ports 41455..41457 forwarded on the router by UPnP while signed in, so you can host behind NAT (0: forward them yourself, as the PC)."),
        b(Tweak::ServerNotifications,"Online: a notice when someone starts hosting a lobby on the online_server (its game list, every 30 s; 0: none, as the PC)."),
        b(Tweak::UnlockAllCars,"Test: every car and car colour of the Showroom unlocked while it is on; the save keeps your real purchases (0: your own unlocks)."),
        b(Tweak::UnlockAllCourses,"Temporarily unlock every course set and Coast 2 Coast category, mission and stage selection. Earned ranks and saved purchases stay unchanged (0: your own unlocks)."),
        b(Tweak::LogFile,"The game's log, outrun2006.log in the game folder: the console lines, the end-of-run report and the faults it survives, from the next launch (0: no log; crash.txt is still written on a crash)."),
        b(Tweak::OnlineChat,"Online: the online_server's chat room, messages shown over the game; L (keyboard Y, as OutRun2006Tweaks) in the online screens opens the chat box (0: no chat, as the PC)."),
        b(Tweak::HideOnlineText,"No online sign-in remnants in the menus: no \"Not Signed In\" line (only the OutRun miles with show_outrun_miles) and no SIGN IN button (0: as the PC)."),
        b(Tweak::LookAround,"LOOK AROUND: the right stick turns the view toward the sides in a race, up to 90 degrees (45 in the cockpit view), back when let go (0: as the PC)."),
        b(Tweak::SmoothViewBlend,"A view change eases in and out over its 30 frames (0: the PC's straight blend, which starts and stops at full speed)."),
        b(Tweak::RenderWorker,"PS Vita: the PC renderer's work on a second CPU core (vita/opt render worker); 0: everything on the main core."),
        b(Tweak::PspStagePack,"The stage models of the PSP version where a converted pack has them (psp_pack folder next to the game data, work/psp tools): lighter geometry and textures (0: the PC models)."),
        b(Tweak::ArcadeTextures,"The stage, car and character textures of the arcade version (OutRun 2 SP SDX) read from your own arcade files in the arcade folder beside options.ini (or a DDS pack in textures/arcade; tools/arcade): sharper scenery; HD packs in textures/load still win (0: the PC's textures)."),
        b(Tweak::ArcadeModels,"The car and stage models of the arcade version (OutRun 2 SP SDX) converted on load from your own arcade files in the arcade folder beside options.ini: the cabinet's fuller geometry (0: the PC's models)."),
        b(Tweak::ArcadeHud,"Use compatible Lindbergh fonts, meters, timer digits and HUD artwork from your arcade files. HD replacements take priority."),
        b(Tweak::CarLightingPc,"The cars lit with the PC's materials (colours, specular, render settings), with the PC or the arcade models (0: the arcade's lighting, on either models; the PC models take it from the table built into the game, the arcade models need the arcade files)."),
        b(Tweak::AllowHorn,"The horn button honks in any race (0: only in the \"Honk the Horn!\" requests, as the PC)."),
        b(Tweak::TvCamera,"A TV view after the three race views: fixed points on the course looking at the car (0: the PC's three views)."),
        b(Tweak::ExtraViews,"Two more of the game's chase views in the race view cycle: far and high (0: the PC's three views)."),
        b(Tweak::CustomView,"CUSTOM VIEW in the race view cycle, set in Options > Settings or the race pause (0: none)."),
        {"custom_view_height","CUSTOM VIEW eye height in metres, 0.5..8.","1.75",true},
        {"custom_view_distance","CUSTOM VIEW distance behind the car in metres, 2..16.","5.5",true},
        {"custom_view_pitch","CUSTOM VIEW angle in degrees, -10 (up) .. 30 (down).","4",true},
        {"custom_view_fov","CUSTOM VIEW field of view in degrees, 45..110.","80",true},
        {"custom_view_start","A race starts in CUSTOM VIEW: Options > Settings > CAMERA Custom (0: the CAMERA view, as the PC).","1",false},
        b(Tweak::CdSwitcher,"In a race, X / Z (pad D-pad up) play the next / previous unlocked track (0: the race keeps its track, as the PC)."),
        {"cd_switcher_next_key","CD switcher next-track key: a..z, 0..9, f1..f12, tab, space, backspace or none (a key Options > Controls gives an action in the race keeps that action).","x",true},
        {"cd_switcher_prev_key","CD switcher previous-track key.","z",true},
        {"cd_switcher_pad","CD switcher pad buttons: dpad_up (up the next track, down the previous one) or none.","dpad_up",true},
        b(Tweak::CdSwitcherTitle,"CD switcher: the new track's number and title at the bottom of the screen for 2 seconds (0: no title)."),
        b(Tweak::CdSwitcherShuffle,"CD switcher: the tracks come in an order shuffled at each launch (0: the album order)."),
        {"button_icons","Window key icons as pad buttons from enhancements/buttons/<ps|xbox|switch|vita>/<button>.png: auto (the platform), ps, xbox, switch, vita or off (the PC's keys).","auto",true},
        b(Tweak::FileLoadSliceFix,"Loading workers stop once their files are done (0: as the PC)."),
        b(Tweak::PegasusClopFix,"The Pegasus stop also stops its hoof sound loop (0: as the PC)."),
        b(Tweak::RightBunkiAnimFix,"Animations at right-hand forks no longer show their back faces (0: as the PC)."),
        b(Tweak::ZPrecisionFix,"The race camera's near plane at 1.0: less flickering of far surfaces (0: 0.1, as the PC)."),
        b(Tweak::StableDrawSort,"Stable order of transparent objects: less flicker on water and glass (0: as the PC)."),
        {"steering_dead_zone","Analog steering dead zone 0..0.9 (off: the PC's 0.2).","0.1",true},
        {"steering_sensitivity","Steering sensitivity 0..10 (5: original center; off: original license setting).","off",false},
        b(Tweak::SteeringCurveBypass,"Analog steering as read, without the game's rate-limited curve (0: the PC's curve)."),
        b(Tweak::RandomHighwayAnimSets,"Random animation sets at highway forks (0: always the same, as the PC)."),
        b(Tweak::MusicWav,"Sound/<name>.flac or Sound/<name>.wav plays instead of the matching track, e.g. a full-length Rush a Difficulty (0: the game's music only)."),
        b(Tweak::DisableStageCulling,"Distant scenery is no longer dropped (0: the PC's culling)."),
        b(Tweak::DisableVehicleLods,"Other cars always use their detailed model (0: distance models, as the PC)."),
        {"draw_distance","Track sections of scenery drawn ahead, 0..1024 (0: the PC's single section).",std::to_string(DefaultDrawDistance?DefaultDrawDistance:16u),DefaultDrawDistance!=0u},
        {"lod_bias","Less scenery detail, 0..3: each step uses the simpler models and drops small objects at half the distance (0: the PC).",std::to_string(DefaultLodBias?DefaultLodBias:1u),DefaultLodBias!=0u},
        b(Tweak::FireworksFix,"The Metropolis goal fireworks drawn properly (0: as the PC)."),
        {"debug_course","Check aid: every Time Attack race runs this stage (palm lake indu alpi snow clou cast ghos fore dese tuli metr ruin cape impe, SP: beac sequ niag lasv alas gran sanf amaz mach yose maya newy prin flor east, OutRun 2 Xbox bonus sections from xbox/data2.cvm: 6a 6b 6c 6d (Scud Race) 7a 7b 7c (Daytona USA 2); scud, dayt: every OutRun race runs that whole bonus course; off: the course chosen).","sequ",false},
        b(Tweak::WaterMipmaps,"Distant water without the white sparkle: the water wave maps get all their mipmap levels (0: the PC's 4)."),
        b(Tweak::ReflectionFreezeFix,"The cars' reflection keeps updating in the Coast 2 Coast connectors between courses (0: it stays frozen there, as the PC)."),
        b(Tweak::WaterBackdropFix,"Fill the missing sky behind the water in Deep Lake when using PC models (0: original PC backdrop)."),
        b(Tweak::CourseGeometryFixes,"Repair authored course geometry defects in the loaded PC and arcade models."),
        b(Tweak::CourseTextureFixes,"Reduce the horizontal stretch on the Alpine slope when using arcade models."),
        b(Tweak::SceneryBehindFix,"Scenery beside and behind the car stays drawn while still in view instead of vanishing at the next track section (0: as the PC)."),
        b(Tweak::MenuSelectionWrap,"The main menu wraps from the last entry to the first and back (0: it stops at the ends, as the PC). The settings menus always wrap."),
        {"anisotropic_filtering","Anisotropic texture filtering 2..16 (0: off, as the PC).",std::to_string(DefaultAnisotropy),DefaultAnisotropy!=0u},
        {"reflection_resolution","Car reflection size 16..4096 (0: the PC's 128).",std::to_string(DefaultReflectionSize?DefaultReflectionSize:1024u),DefaultReflectionSize!=0u},
        {"reflection_update_rate","Share of the reflection faces redrawn each frame, 0..1 (0: the PC's adaptive count).","1",DefaultReflectionRate>0.f},
        {"transparency_supersampling","Smooth edges on see-through textures with MSAA: 1 or 0 (0: off, as the PC).",aa==TransparencyAa::Off?"1":transparency_aa_key(aa),aa!=TransparencyAa::Off},
        {"online_server","Online server (off: the original servers, now closed).",OnlineServerDefault,true},
        {"hd_pack","HD texture pack: load (textures/load), a folder name of packs/ (each pack's own tree inside), or off (the PC textures).","load",true},
    };
}
constexpr const char* TweaksHeader="# ---- Port enhancements (tweaks). 0 or off = the original PC game. A line starting with # is off: remove the # to turn it on.";
// The key a line sets, commented or not ("# key=..." gives key too); empty for other lines.
std::string line_key(std::string l){
    l=trim(l);
    if(!l.empty()&&l[0]=='#'){l.erase(0,1);l=trim(l);}
    const auto eq=l.find('=');if(eq==std::string::npos)return {};
    const auto k=trim(l.substr(0,eq));
    for(const char c:k)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'))return {};
    return k;
}
}
std::string tweaks_missing_lines(const std::string& existing){
    std::vector<std::string> have;bool header=false;
    {std::size_t p=0;while(p<=existing.size()){auto e=existing.find('\n',p);if(e==std::string::npos)e=existing.size();
        const auto l=existing.substr(p,e-p);if(trim(l)==TweaksHeader)header=true;
        const auto k=line_key(l);if(!k.empty())have.push_back(k);p=e+1;}}
    std::string out;
    for(const auto& k:key_lines()){
        if(std::find(have.begin(),have.end(),k.key)!=have.end())continue;
        if(!header){out+=std::string(TweaksHeader)+"\n";header=true;}
        out+=std::string("# ")+k.help+"\n"+(k.active?"":"# ")+k.key+"="+k.on+"\n";
    }
    return out;
}
bool tweaks_write_missing(const std::string& options_path){
    std::string text;
    {std::ifstream in(options_path,std::ios::binary);if(in){text.assign(std::istreambuf_iterator<char>(in),{});}}
    const auto add=tweaks_missing_lines(text);
    if(add.empty())return true;
    const bool crlf=text.find("\r\n")!=std::string::npos;
    std::string a=add;
    if(crlf){std::string c;for(const char ch:a){if(ch=='\n')c+='\r';c+=ch;}a=c;}
    if(!text.empty()&&text.back()!='\n')text+=crlf?"\r\n":"\n";
    const auto temp=options_path+".tmp";
    {std::ofstream f(temp,std::ios::binary|std::ios::trunc);if(!f)return false;f<<text<<a;if(!f.flush())return false;}
    if(std::rename(temp.c_str(),options_path.c_str())!=0){
        std::remove(options_path.c_str());   // Windows' rename does not replace an existing file
        if(std::rename(temp.c_str(),options_path.c_str())!=0){std::remove(temp.c_str());return false;}
    }
    return true;
}
}
