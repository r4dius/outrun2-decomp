#include "platform/gameplay_diagnostics.hpp"
#include "enhancements/enhancements_menu.hpp"
#include "platform/structural_cpu_trials.hpp"
#include "platform/performance_trials.hpp"   // g_vehicle_detail_distance
#include "platform/render_worker.hpp"
#include "platform/pc_scenery_occlusion.hpp"   // SMALL FAR rows
#include "enhancements/arcade_models.hpp"    // arcade_data_dir: the ARCADE MODELS row's data
#include "enhancements/pad_layout.hpp"   // reset_button_action: the pad's top button
#include "enhancements/button_icons.hpp"
#include "enhancements/camera_views.hpp"
#include "enhancements/hud_widescreen.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/texture_packs.hpp"
#include "enhancements/pack_download.hpp"
#include "enhancements/arcade_models.hpp"
#include "enhancements/vibration.hpp"
#include "enhancements/video.hpp"
#include "system/dev_hooks.hpp"   // DevSwitches: DEBUG COURSE in dev builds only
#include "enhancements/view_editor.hpp"
#include <algorithm>
#include <cmath>
#include <array>
#include <cstdio>

namespace outrun::enhancements {
using Row=EnhancementsRow;
using Page=EnhancementsPage;
namespace gd=platform::gameplay_diag;
namespace {
// The on / off rows and their tweak (tweaks.hpp; the options.ini key is tweak_key).
struct TweakRow { Row row; Tweak tweak; };
constexpr TweakRow TweakRows[]{
    {Row::DirectSteering,Tweak::SteeringCurveBypass},{Row::HudToggle,Tweak::HudToggle},
    {Row::Horn,Tweak::AllowHorn},{Row::CdSwitcher,Tweak::CdSwitcher},{Row::MenuWrap,Tweak::MenuSelectionWrap},{Row::SkipLogos,Tweak::SkipLogos},
    {Row::CustomView,Tweak::CustomView},{Row::LookAround,Tweak::LookAround},
    {Row::SkyGlow,Tweak::SkyGlow},{Row::CarShadow,Tweak::CarBaseShadow},{Row::HdCharacters,Tweak::HiDefCharacters},
    {Row::JpClarissa,Tweak::RestoreJpClarissa},{Row::ArcadeHud,Tweak::ArcadeHud},
    {Row::ForkAnimations,Tweak::RandomHighwayAnimSets},{Row::WideCulling,Tweak::ScreenEdgeCullFix},{Row::LensFlare,Tweak::LensFlarePathFix},{Row::SunFlare,Tweak::SunFlare},{Row::SmoothViews,Tweak::SmoothViewBlend},{Row::XboxLighting,Tweak::XboxLighting},{Row::PspStages,Tweak::PspStagePack},{Row::RenderWorker,Tweak::RenderWorker},
    {Row::Particles,Tweak::ParticleRenderingFix},{Row::TwoSidedLight,Tweak::DoubleSideShadingFix},{Row::Fireworks,Tweak::FireworksFix},
    {Row::NearPlane,Tweak::ZPrecisionFix},{Row::DrawOrder,Tweak::StableDrawSort},{Row::RightForkFix,Tweak::RightBunkiAnimFix},
    {Row::PegasusSound,Tweak::PegasusClopFix},{Row::RearScenery,Tweak::SceneryBehindFix},{Row::CustomMusic,Tweak::MusicWav},
    {Row::WaterBackdropFix,Tweak::WaterBackdropFix},{Row::ReflectionFreeze,Tweak::ReflectionFreezeFix},
    {Row::CourseGeometryFixes,Tweak::CourseGeometryFixes},
    {Row::CourseTextureFixes,Tweak::CourseTextureFixes},
    {Row::OutRunMiles,Tweak::OutRunMiles},{Row::NoTimer,Tweak::NoCountdown},{Row::C2cManual,Tweak::C2cManual},
    {Row::UnlockCars,Tweak::UnlockAllCars},{Row::UnlockCourses,Tweak::UnlockAllCourses},
    {Row::HideOnlineText,Tweak::HideOnlineText},{Row::Holly2,Tweak::HollyCourse2},{Row::CdTitle,Tweak::CdSwitcherTitle},
    {Row::CdShuffle,Tweak::CdSwitcherShuffle},{Row::Upnp,Tweak::Upnp},{Row::ServerNotices,Tweak::ServerNotifications},{Row::OnlineChat,Tweak::OnlineChat}};
// The root page's groups, in their order.
constexpr Page RootPages[]{Page::Graphics,Page::Camera,Page::Game,Page::Fixes};
const TweakRow* tweak_row(Row r){for(const auto& t:TweakRows)if(t.row==r)return &t;return nullptr;}
void save(const char* key,const std::string& value){
    const auto& path=tweaks_options_path();
    if(!path.empty())write_options(path,{{key,value}});
}
std::string number(float v){char t[16];std::snprintf(t,sizeof t,"%g",double(v));return t;}
// The value rows' steps.
// DEAD ZONE: "Off (20%)" (the game's 0.2), then 0% .. 20% by 5% and 30% .. 90% by 10% (steering_dead_zone).
constexpr std::array<int,12> DeadZonePercents{0,5,10,15,20,30,40,50,60,70,80,90};
// REFLECTION FACES: "Auto (Original)" (the PC's 2 or 3 faces a frame), then 1, 2, 3 or all 6 cube faces redrawn each
// frame (reflection_update_rate = faces / 6); REFLECTION SIZE: the cube edge (reflection_resolution, 0: 128).
constexpr std::array<unsigned,6> ReflectionFaces{1,2,3,4,5,6};
constexpr std::array<unsigned,5> ReflectionSizes{128,256,512,1024,2048};
constexpr std::array<int,6> IconOptions{-1,int(ButtonFamily::PlayStation),int(ButtonFamily::Xbox),
                                        int(ButtonFamily::Switch),int(ButtonFamily::Vita),int(ButtonFamily::None)};
constexpr const char* IconKeys[]{"auto","ps","xbox","switch","vita","off"};
// The HD PACK window's rows (Page::HdPacks), one per hd_pack value: Original (off), Game Folder (the
// game's textures/load), the other folders of packs/ (texture_packs.hpp), then hd_packs.txt's packs in
// its order, "dl:<name>" while unavailable locally (pack_download.hpp). A download keeps its row.
// Confirm on a row chooses it or downloads it (then
// chosen, pack_download_poll). At most the slots' count.
constexpr Row PackSlots[]{Row::PackSlot0,Row::PackSlot1,Row::PackSlot2,Row::PackSlot3,Row::PackSlot4,Row::PackSlot5,Row::PackSlot6,Row::PackSlot7};
std::vector<std::string> hd_pack_keys(){
    const auto listed=pack_download_listed(),missing=pack_download_missing();
    const auto& installed=texture_packs_names();
    const auto in=[](const std::vector<std::string>& v,const std::string& n){return std::find(v.begin(),v.end(),n)!=v.end();};
    const auto same=[](const std::vector<std::string>& v,const std::string& n){
        return std::find_if(v.begin(),v.end(),[&](const std::string& o){return pack_same(o,n);});};
    std::vector<std::string> k{"off"};
    if(texture_packs_load_available())k.push_back("load");
    for(const auto& n:installed)if(n!="off"&&n!="load"&&same(listed,n)==listed.end())k.push_back(n);
    for(const auto& n:listed)   // a listed pack installed under another spelling: its folder's name
        if(const auto h=same(installed,n);h!=installed.end())k.push_back(*h);else if(in(missing,n))k.push_back("dl:"+n);
    if(k.size()>std::size(PackSlots))k.resize(std::size(PackSlots));
    return k;
}
int pack_slot(Row r){for(std::size_t i=0;i<std::size(PackSlots);++i)if(PackSlots[i]==r)return int(i);return -1;}
std::string pack_key(Row r){const auto k=hd_pack_keys();const int i=pack_slot(r);return i>=0&&std::size_t(i)<k.size()?k[std::size_t(i)]:std::string();}
// A pack's name as a label: the menus' capitals, without hd_packs.txt's " by <author>".
std::string pack_label(const std::string& key){
    if(key=="off")return "Off";
    if(key=="load")return "GAME FOLDER";
    const std::string n=key.rfind("dl:",0)==0?key.substr(3):key;
    std::string l;for(const char c:n)l.push_back(c>='a'&&c<='z'?char(c-'a'+'A'):c);
    if(const auto by=l.find(" BY ");by!=std::string::npos)l.resize(by);
    return l;
}
// VEHICLE LOD DISTANCE (diagnostics): the other cars' distance models past this many units (0: Off).
constexpr std::array<unsigned,7> VehicleLodDistances{0,50,75,100,150,200,300};
// SMALL FAR TRANSPARENT SCENERY / SMALL FAR CARS (diagnostics; pc_scenery_occlusion.hpp tiny): the sizes.
constexpr std::array<float,5> SmallFarSizes{0.f,4.f,8.f,12.f,16.f};
int step_index(int index,int count,bool next){const int to=index+(next?1:-1);return to<0||to>=count?-1:to;}
}

const char* enhancements_row_label(Row r){
    if(gd::Built&&r>=Row::DiagRender&&r<=Row::DiagAudio)return gd::Labels[unsigned(r)-unsigned(Row::DiagRender)];
    if(gd::Built&&r>=Row::DiagResource0&&r<=Row::DiagResource8){
        static constexpr const char* labels[]{"LIVE OBJECTS","TEXTURES / SURFACES","BUFFERS / SHADERS","HOST PAYLOAD","RESOURCE PAYLOAD","GPU POOL RESERVED","BANKS / PENDING","BANK INPUT BYTES","PROCESS USED / LIMIT"};
        return labels[unsigned(r)-unsigned(Row::DiagResource0)];}

    switch(r){
    case Row::Diagnostics:return "GAMEPLAY DIAGNOSTICS";
    case Row::DiagProfile:return "DETAIL PROFILING";case Row::DiagTiming:return "GROUP CPU TIMING";case Row::DiagCounters:return "WORK COUNTERS";
    case Row::DiagPreset:return "ISOLATION PRESET";case Row::DiagRendering:return "DISPLAY FAMILIES";
    case Row::DiagPasses:return "PASSES / GPU";case Row::DiagUpdates:return "UPDATES / LOADING";
    case Row::DiagTracking:return "TRACK DRAW BINDINGS";
    case Row::DiagAttribution:return "CALL ATTRIBUTION";
    case Row::DiagCpuInputs:return "MANAGER INPUT PREPARATION";
    case Row::DiagObjectConstants:return "LAZY OBJECT CONSTANTS";
    case Row::DiagNodeGroups:return "GROUP VIEW CULLING";
    case Row::DiagSurfaceBatches:return "ORDERED SURFACE BATCHES";
    case Row::DiagSurfaceCpu:return "COAST CPU PREPARATION";
    case Row::DiagSurfaceValidate:return "VALIDATE SURFACES (SLOW)";
    case Row::DiagSurfaceNative:return "SURFACE GPU PATH";
    case Row::DiagSurfaceIndexCompact:return "SURFACE INDEX PACKING";
    case Row::DiagSurfaceIndexCache:return "NATIVE INDEX PROOF CACHE";
    case Row::DiagSurfaceMin:return "MIN SURFACE RECORDS";
    case Row::DiagPreparedRecipes:return "ORIGINAL DRAW REPLAY";
    case Row::DiagWorldDepth:return "WORLD EARLY DEPTH";
    case Row::DiagFlatNodes:return "STATIC NODE PREPARATION";
    case Row::DiagMaterialControl:return "DIRECT MATERIAL CONTROL";
    case Row::DiagIdentityCentres:return "IDENTITY WORLD CENTRES";
    case Row::DiagNativeLight:return "NATIVE LIGHT MATH";
    case Row::DiagPixelUniforms:return "PIXEL UNIFORM USAGE";
    case Row::DiagCourseRain:return "RAIN PROJECTION";
    case Row::DiagCourseSun:return "SUN / FLARE / QUERY";
    case Row::DiagSceneryOcclusion:return "HIDDEN SCENERY FILTER";
    case Row::DiagVehicleLod:return "VEHICLE LOD DISTANCE";
    case Row::DiagBloomFusion:return "BLOOM IN FXAA PASS";
    case Row::DiagBloomOnePass:return "BLOOM ONE-PASS CAPTURE";
    case Row::DiagSmallScenery:return "SMALL FAR TRANSPARENT SCENERY";
    case Row::DiagSmallCars:return "SMALL FAR CARS";
    case Row::DiagQueryNewest:return "QUERY ANSWERS (SUN HALO)";
    case Row::DiagCourseShadow:return "COURSE SHADOW PASS";
    case Row::DiagCourseHeadlights:return "HEADLIGHT PROJECTION";
    case Row::DiagResources:return "RESOURCE SNAPSHOT";case Row::DiagReport:return "PRINT REPORT";
    case Row::Game:return "GAME";case Row::Camera:return "CAMERA";case Row::Graphics:return "GRAPHICS";
    case Row::ArcadeHud:return "HUD";
    case Row::Fixes:return "FIXES";case Row::Back:return "BACK";case Row::Reset:return "RESET";
    case Row::Vibration:return "VIBRATION";case Row::VibrationLevel:return "VIBRATION LEVEL";
    case Row::ButtonIcons:return "BUTTON ICONS";
    case Row::CustomDeadZone:return "DEAD ZONE";case Row::DirectSteering:return "DIRECT STEERING";
    case Row::HudToggle:return "HUD TOGGLE";case Row::Horn:return "HORN";case Row::SmoothViews:return "SMOOTH VIEWS";case Row::CdSwitcher:return "CD SWITCHER";case Row::MenuWrap:return "MAIN MENU WRAP";
    case Row::SkipLogos:return "SKIPPABLE LOGOS";
    case Row::LookAround:return "LOOK AROUND";case Row::CustomView:return "CUSTOM VIEW";case Row::EditView:return "EDIT CUSTOM VIEW";
    case Row::SkyGlow:return "BLOOM";case Row::SunStyle:return "SUN";case Row::CarShadow:return "CAR SHADOW";case Row::HdCharacters:return "HD CHARACTERS";
    case Row::TrafficShadows:return "TRAFFIC SHADOWS";
    case Row::GlowQuality:return "BLOOM QUALITY";
    case Row::SunStrength:return "SUN STRENGTH";case Row::GlowStrength:return "BLOOM STRENGTH";case Row::SmallObjects:return "SMALL OBJECTS";
    case Row::JpClarissa:return "JP CLARISSA";case Row::DrawDistance:return "DRAW DISTANCE";
    case Row::ReflectionFaces:return "REFLECTION FACES";case Row::ReflectionSize:return "CAR REFLECTIONS";case Row::XboxLighting:return "LIGHTING";case Row::PspStages:return "PSP STAGES";case Row::RenderWorker:return "RENDER CORE";case Row::Textures:return "TEXTURES";case Row::HdPack:return "HD PACK";case Row::Models:return "MODELS";case Row::CarLighting:return "CAR LIGHTING";case Row::ForkAnimations:return "FORK ANIMATIONS";
    case Row::WideCulling:return "WIDE CULLING";case Row::LensFlare:return "LENS FLARE";case Row::SunFlare:return "SUN FLARE";case Row::Particles:return "PARTICLES";
    case Row::TwoSidedLight:return "2-SIDED LIGHT";case Row::Fireworks:return "FIREWORKS";case Row::NearPlane:return "NEAR PLANE";
    case Row::DrawOrder:return "DRAW ORDER";case Row::RightForkFix:return "RIGHT FORK";case Row::PegasusSound:return "PEGASUS SOUND";
    case Row::RearScenery:return "REAR SCENERY";
    case Row::WaterBackdropFix:return "WATER BACKDROP";case Row::ReflectionFreeze:return "REFLECTION FREEZE";
    case Row::CourseGeometryFixes:return "COURSE GEOMETRY";
    case Row::CourseTextureFixes:return "COURSE TEXTURES";
    case Row::CustomMusic:return "CUSTOM MUSIC";
    case Row::OutRunMiles:return "OUTRUN MILES";case Row::NoTimer:return "NO TIMER";case Row::C2cManual:return "C2C MANUAL GEARS";
    case Row::UnlockCars:return "I WANT ALL CARS";case Row::UnlockCourses:return "I WANT ALL COURSES";
    case Row::HideOnlineText:return "HIDE ONLINE TEXT";case Row::Holly2:return "ADD HOLLY 2 MISSIONS";
    case Row::Upnp:return "UPNP";case Row::ServerNotices:return "ONLINE NOTICES";case Row::OnlineChat:return "ONLINE CHAT";
    case Row::CdTitle:return "CD TITLE";case Row::CdShuffle:return "CD SHUFFLE";
    case Row::DebugCourse:return "DEBUG COURSE";
    default:
        if(const int i=pack_slot(r);i>=0){static std::string labels[std::size(PackSlots)];labels[i]=pack_label(pack_key(r));return labels[i].c_str();}
    }
    return "";
}
std::vector<Row> enhancements_rows(Page p,bool race){
    std::vector<Row> r;
    switch(p){
    case Page::Root:r={Row::Graphics,Row::Camera,Row::Game,Row::Fixes};break;   // RootPages
    case Page::Diagnostics:if(gd::Built&&race)r={Row::DiagPreset,Row::DiagProfile,Row::DiagTiming,Row::DiagRendering,Row::DiagPasses,Row::DiagUpdates,Row::DiagResources,Row::DiagReport};break;
    case Page::DiagnosticRendering:if(gd::Built&&race)r={Row::DiagWorld,Row::DiagSky,Row::DiagPlayer,Row::DiagTraffic,Row::DiagObjects,Row::DiagParticles,Row::DiagHud};break;
    case Page::DiagnosticPasses:if(gd::Built&&race)r={Row::DiagRender,Row::DiagGpuDraws,Row::DiagComposite,Row::DiagShadows,Row::DiagReflections,Row::DiagBloom,Row::DiagCourseEffects,Row::DiagCourseShadow,Row::DiagCourseSun,Row::DiagCourseRain,Row::DiagCourseHeadlights,Row::DiagSceneryOcclusion,Row::DiagVehicleLod,Row::DiagBloomFusion,Row::DiagBloomOnePass,Row::DiagSmallScenery,Row::DiagSmallCars,Row::DiagQueryNewest};break;
    case Page::DiagnosticUpdates:if(gd::Built&&race)r={Row::DiagSimulation,Row::DiagPlayerUpdate,Row::DiagTrafficUpdate,Row::DiagCourseUpdate,Row::DiagEffectsUpdate,Row::DiagOtherUpdate,Row::DiagPreparation,Row::DiagAudio};break;
    case Page::DiagnosticResources:if(gd::Built&&race)r={Row::DiagResource0,Row::DiagResource1,Row::DiagResource2,Row::DiagResource3,Row::DiagResource4,Row::DiagResource5,Row::DiagResource6,Row::DiagResource7,Row::DiagResource8,Row::DiagTracking,Row::DiagReport};break;
    case Page::Graphics:r={Row::HdPack,Row::Textures,Row::Models,Row::ArcadeHud,Row::XboxLighting,Row::CarLighting,Row::SunStyle,Row::SunStrength,
                           Row::SkyGlow,Row::GlowStrength,Row::GlowQuality,Row::HdCharacters,Row::JpClarissa,Row::CarShadow,Row::TrafficShadows,Row::ReflectionSize,Row::DrawDistance};
#if defined(OR2_VITA)
        r.push_back(Row::PspStages);   // the PSP stages: the Vita only (user 2026-10-20)
#endif
#if defined(OR2_VITA_OPT)
        r.push_back(Row::RenderWorker);   // the Vita's render worker (vita/opt): live on / off
#endif
        break;
    case Page::Camera:
        // No TV / far / heli views (tv_camera, extra_views stay off: the user's choice).
        r={Row::SmoothViews,Row::CustomView};
        if(race&&tweak_on(Tweak::CustomView))r.push_back(Row::EditView);   // the view is in use in the race pause only
        r.push_back(Row::LookAround);
#if !defined(OR2_VITA)
#endif
        break;
    case Page::Game:r={Row::HudToggle,Row::MenuWrap,Row::SkipLogos,Row::ForkAnimations,Row::OutRunMiles,Row::NoTimer,Row::UnlockCars,Row::UnlockCourses,
                       Row::C2cManual,Row::Holly2,Row::Upnp,Row::HideOnlineText,Row::OnlineChat,Row::ServerNotices};
        if(platform::DevSwitches)r.push_back(Row::DebugCourse);   // a test tool: not in shipped builds (r4dius 2026-11-01)
        break;
    case Page::Fixes:r={Row::WideCulling,Row::LensFlare,Row::SunFlare,Row::Particles,Row::TwoSidedLight,Row::Fireworks,Row::NearPlane,
                        Row::DrawOrder,Row::RightForkFix,Row::PegasusSound,Row::RearScenery,Row::WaterBackdropFix,Row::ReflectionFreeze,Row::CourseGeometryFixes,Row::CourseTextureFixes};break;
    case Page::HdPacks:{const auto n=hd_pack_keys().size();for(std::size_t i=0;i<n;++i)r.push_back(PackSlots[i]);break;}
    case Page::Controls:   // after CONFIGURATION and SENSITIVITY
        r={Row::CustomDeadZone,Row::DirectSteering};
        if(vibration_row_available())r.insert(r.end(),{Row::Vibration,Row::VibrationLevel});
        r.insert(r.end(),{Row::ButtonIcons,Row::Horn});break;
    case Page::Audio:r={Row::CustomMusic,Row::CdSwitcher,Row::CdTitle,Row::CdShuffle};break;   // the game's AUDIO window
    }
    // RESET (L1 / F1) and BACK are the window's buttons (settings_rows.cpp menu_build), not rows.
    return r;
}
// DRAW DISTANCE (user 2026-11-30): Very Low is the PC; Low .. Very High keep the game's stage culling and vehicle
// LODs while the extended sections and the SMALL OBJECTS cutoff (small_object_range) grow; Max is everything at
// its most (1024 sections, culling and vehicle LODs off). A lod_bias (the Vita's default) reads as Very Low.
struct DrawDistanceSetting { unsigned sections,small;bool all; };
constexpr DrawDistanceSetting DrawDistanceSettings[]{{0,0,false},{16,1,false},{128,1,false},{128,2,false},{256,2,false},{1024,2,true}};
DrawDistanceLevel draw_distance_level(){
    const unsigned n=tweak_draw_distance(),so=small_object_range();
    if(tweak_on(Tweak::DisableStageCulling)||tweak_on(Tweak::DisableVehicleLods))return DrawDistanceLevel::Max;
    if(tweak_lod_bias()||n==0u)return DrawDistanceLevel::VeryLow;
    if(n<=16u)return DrawDistanceLevel::Low;
    if(n<=128u)return so>=2u?DrawDistanceLevel::High:DrawDistanceLevel::Medium;
    return DrawDistanceLevel::VeryHigh;
}
void set_draw_distance_level(DrawDistanceLevel l){
    const auto& v=DrawDistanceSettings[std::size_t(l)];
    set_tweak_draw_distance(v.sections);set_tweak(Tweak::DisableStageCulling,v.all);set_tweak(Tweak::DisableVehicleLods,v.all);
    set_tweak_lod_bias(0);set_small_object_range(v.small);
    const auto& path=tweaks_options_path();
    if(!path.empty())write_options(path,{{"draw_distance",std::to_string(v.sections)},{"disable_stage_culling",v.all?"1":"0"},
                                         {"disable_vehicle_lods",v.all?"1":"0"},{"lod_bias","0"},{"small_object_range",std::to_string(v.small)}});
}
// CAR REFLECTIONS (user 2026-11-30): the cube edge and the faces redrawn a frame together. Low is the PC (128,
// the game's adaptive count).
struct ReflectionSetting { unsigned edge;float rate; };
constexpr ReflectionSetting ReflectionSettings[]{{128,0.f},{256,2.f/6.f},{512,3.f/6.f},{512,1.f}};
int reflection_level(){
    const unsigned edge=tweak_reflection_size();const float rate=tweak_reflection_rate();
    int best=0;float score=1e9f;
    for(int i=0;i<4;++i){const auto& v=ReflectionSettings[i];
        const float d=std::abs(std::log2(float(edge))-std::log2(float(v.edge)))+std::abs((rate>0.f?rate:0.f)-v.rate)*3.f;
        if(d<score){score=d;best=i;}}
    return best;
}
std::vector<std::string> enhancements_page_keys(Page p){
    switch(p){
    case Page::Graphics:return {"hd_pack","arcade_textures","arcade_models","arcade_hud","car_lighting_pc","xbox_lighting","sun_style","sun_strength","sky_glow","glow_strength","glow_quality","hi_def_characters","restore_jp_clarissa",
                                "car_base_shadow","traffic_shadows","traffic_shadow_distance","reflection_update_rate","reflection_resolution","draw_distance","disable_stage_culling",
                                "disable_vehicle_lods","lod_bias","small_object_range","psp_stage_pack","render_worker"};
    case Page::Camera:return {"smooth_view_blend","custom_view","custom_view_height","custom_view_distance","custom_view_pitch","custom_view_fov",
                              "look_around"};
    case Page::Game:return {"hud_toggle","menu_selection_wrap","skip_logos","random_highway_anim_sets","show_outrun_miles",
                            "disable_countdown_timer","unlock_all_cars","unlock_all_courses","c2c_manual_default","holly_course_2","upnp","hide_online_text","online_chat","server_notifications",
                            "debug_course"};
    case Page::Fixes:return {"screen_edge_cull_fix","lens_flare_path_fix","sun_flare","particle_rendering_fix","double_side_shading_fix",
                             "fireworks_fix","z_precision_fix","stable_draw_sort","right_bunki_anim_fix","pegasus_clop_fix",
                             "scenery_behind_fix","water_backdrop_fix","reflection_freeze_fix","course_geometry_fixes","course_texture_fixes"};
    case Page::Controls:return {"steering_dead_zone","steering_curve_bypass","vibration","vibration_strength",
                                "button_icons","allow_horn"};
    case Page::Audio:return {"music_wav","cd_switcher","cd_switcher_title","cd_switcher_shuffle"};
    default:return {};
    }
}
std::vector<std::string> enhancements_row_keys(Row r){
    switch(r){
    case Row::GlowQuality:return {"glow_quality"};
    case Row::SunStyle:return {"sun_style"};
    case Row::SunStrength:return {"sun_strength"};
    case Row::GlowStrength:return {"glow_strength"};
    case Row::SmallObjects:return {"small_object_range"};
    case Row::TrafficShadows:return {"traffic_shadows","traffic_shadow_distance"};
    case Row::ReflectionFaces:return {"reflection_update_rate"};
    case Row::ReflectionSize:return {"reflection_resolution","reflection_update_rate"};
    case Row::DrawDistance:return {"draw_distance","disable_stage_culling","disable_vehicle_lods","lod_bias","small_object_range"};
    case Row::Vibration:return {"vibration","vibration_strength"};
    case Row::VibrationLevel:return {"vibration_strength"};
    case Row::CustomView:return {"custom_view","custom_view_height","custom_view_distance","custom_view_pitch","custom_view_fov"};
    case Row::CustomDeadZone:return {"steering_dead_zone"};
    case Row::ButtonIcons:return {"button_icons"};
    case Row::HdPack:return {"hd_pack"};
    default:if(const auto* t=tweak_row(r))return {tweak_key(t->tweak)};return {};
    }
}
bool enhancements_activate_pack(Row r){
    const auto key=pack_key(r);if(key.empty())return false;
    if(key.rfind("dl:",0)==0){pack_download_clear_result();return pack_download_start(key.substr(3));}
    texture_packs_select(key);save("hd_pack",key);return true;
}
std::vector<std::string> enhancements_choices(Row r,int& index){
    index=0;
    if(gd::Built&&r==Row::DiagTiming){index=gd::timing.load()?1:0;return {"Off","On"};}
    if(gd::Built&&r==Row::DiagCounters){index=gd::work_counters.load()?1:0;return {"Off","On"};}
    if(gd::Built&&r==Row::DiagProfile){index=int(gd::profile_selection.load());return gd::profile_capabilities==3u?std::vector<std::string>{"Off","CPU","GPU","Both"}:std::vector<std::string>{"Off","CPU"};}
    if(gd::Built&&r==Row::DiagTracking){index=gd::track_resources.load()?1:0;return {"Off","On"};}
    if(gd::Built&&r==Row::DiagAttribution){index=platform::runtime_attribution_enabled()?1:0;return {"Off","On"};}
    if(gd::Built&&r==Row::DiagCpuInputs){index=platform::cpu_inputs_lazy()?1:0;return {"Eager reference","Lazy"};}
    if(gd::Built&&r==Row::DiagObjectConstants){index=platform::g_object_constants_lazy?1:0;return {"Off","On"};}
    if(gd::Built&&r==Row::DiagNodeGroups){index=platform::g_node_cull_groups?1:0;return {"Off","On"};}
    if(gd::Built&&r==Row::DiagSurfaceBatches){index=platform::g_surface_batches?1:0;return {"Off","On"};}
    if(gd::Built&&r==Row::DiagSurfaceCpu){index=platform::g_surface_batches_cpu_fast?1:0;return {"Original","Reduced"};}
    if(gd::Built&&r==Row::DiagSurfaceValidate){index=platform::g_surface_batches_validate?1:0;return {"Off","On"};}
    if(gd::Built&&r==Row::DiagSurfaceNative){index=platform::g_surface_batches_native.load()?1:0;return {"Original draws","Native batches"};}
    if(gd::Built&&r==Row::DiagSurfaceIndexCompact){index=platform::g_surface_index_compact?1:0;return {"Original","Compact"};}
    if(gd::Built&&r==Row::DiagSurfaceIndexCache){index=platform::g_surface_index_cache.load()?1:0;return {"Off","On"};}
    if(gd::Built&&r==Row::DiagSurfaceMin){index=platform::g_surface_min_records==16u?2:platform::g_surface_min_records==8u?1:0;return {"4","8","16"};}
    if(gd::Built&&r==Row::DiagWorldDepth){index=gd::world_depth_applied.load()?1:0;return gd::world_depth_supported.load()?std::vector<std::string>{"Off","On"}:std::vector<std::string>{"Unsupported"};}
    if(gd::Built&&r==Row::DiagPreparedRecipes){index=platform::g_prepared_original_recipes?1:0;return {"Off","On"};}
    if(gd::Built&&r==Row::DiagFlatNodes){index=platform::g_flat_node_preparation?1:0;return {"Off","On"};}
    if(gd::Built&&r==Row::DiagMaterialControl){index=platform::g_static_material_control?1:0;return {"Off","On"};}
    if(gd::Built&&r==Row::DiagIdentityCentres){index=platform::g_identity_world_centres?1:0;return {"Off","On"};}
    if(gd::Built&&r==Row::DiagNativeLight){index=platform::g_render_light_native?1:0;return {"Off","On"};}
    if(gd::Built&&r==Row::DiagPixelUniforms){index=platform::g_pixel_uniform_usage?1:0;return {"Off","On"};}
    if(gd::Built&&r==Row::DiagSceneryOcclusion){index=platform::scenery_occlusion::allowed.load()?1:0;return {"Off","On"};}
    if(gd::Built&&r==Row::DiagBloomFusion){index=platform::g_bloom_fusion_allowed.load()?1:0;return {"Off","On"};}
    if(gd::Built&&r==Row::DiagBloomOnePass){index=platform::g_glow_one_pass_allowed.load()?1:0;return {"Off","On"};}
    if(gd::Built&&r==Row::DiagQueryNewest){index=platform::g_query_newest_answer.load()?1:0;return {"Original","Newest"};}
    if(gd::Built&&(r==Row::DiagSmallScenery||r==Row::DiagSmallCars)){
        namespace so=platform::scenery_occlusion;
        const unsigned bit=r==Row::DiagSmallScenery?so::TinySceneryAlpha:so::TinyVehicles;
        const float px=(so::tiny_cull_mask.load()&bit)?(r==Row::DiagSmallScenery?so::tiny_cull_px:so::tiny_cull_vehicle_px).load():0.f;
        index=0;for(std::size_t k=1;k<SmallFarSizes.size();++k)if(px==SmallFarSizes[k])index=int(k);
        return {"Off","4 px","8 px","12 px","16 px"};}
    if(gd::Built&&r==Row::DiagVehicleLod){
        index=0;for(std::size_t k=1;k<VehicleLodDistances.size();++k)if(platform::g_vehicle_detail_distance==float(VehicleLodDistances[k]))index=int(k);
        return {"Off","50","75","100","150","200","300"};}
    if(gd::Built&&r>=Row::DiagCourseRain&&r<=Row::DiagCourseHeadlights){index=gd::course_wanted(1u<<(unsigned(r)-unsigned(Row::DiagCourseRain)))?1:0;return {"Off","On"};}
    if(gd::Built&&r>=Row::DiagRender&&r<=Row::DiagAudio){index=gd::wanted(gd::Feature(unsigned(r)-unsigned(Row::DiagRender)))?1:0;return {"Off","On"};}
    if(gd::Built&&r>=Row::DiagResource0&&r<=Row::DiagResource8)return {gd::resource_values()[unsigned(r)-unsigned(Row::DiagResource0)]};
    if(gd::Built&&r==Row::DiagPreset){const auto m=gd::requested.load();index=gd::course_requested.load()!=15u?4:m==0?0:m==gd::bit(gd::Feature::GpuDraws)?1:m==gd::bit(gd::Feature::Render)?2:m==((std::uint64_t(1)<<gd::Count)-1)?3:4;return {"All On","GPU Draws Off","Scene Off","Minimal","Custom"};}

    if(r==Row::GlowQuality){const auto q=glow_quality();index=q==GlowQuality::Low?0:q==GlowQuality::Medium?1:q==GlowQuality::High?2:3;return {"Low","Medium","High","Very High"};}
    // SUN STRENGTH: 100% is the sun as drawn, lower values only scale its glow and flare down, Off hides
    // them (the occlusion is the Fixes page's SUN FLARE); BLOOM STRENGTH: Off skips the bloom passes.
    if(r==Row::SunStrength){index=int(sun_strength()/25u);return {"Off","25%","50%","75%","100%"};}
    if(r==Row::GlowStrength){index=int(glow_strength()/25u);return {"Off","25%","50%","75%","100%"};}
    // SMALL OBJECTS: the size cutoff of small scenery, the PC's or 2 / 4 times farther.
    if(r==Row::SmallObjects){index=int(small_object_range());return {"Original","x2","x4"};}
    if(r==Row::SunStyle){index=arcade_sun_style()?1:0;return {"PC","Arcade"};}
    if(r==Row::TrafficShadows){
        index=!tweak_on(Tweak::TrafficShadows)?0:tweak_traffic_shadow_distance()==60u?1:tweak_traffic_shadow_distance()==90u?2:3;
        return {"Off","Low","Medium","High"};
    }
    if(r==Row::Reset){
#if OR2_ENHANCEMENTS
        if(reset_armed(ResetTarget::Page))return {"CONFIRM?"};
#endif
        return {};
    }
    if(r==Row::ArcadeHud&&enhancements_row_unavailable(r))return {"Not Available"};
    if(r==Row::XboxLighting){   // LIGHTING: PC clips the light at 1, Arcade restores its range (both model sets)
        index=xbox_lighting_requested()?1:0;return {"PC","Arcade"};
    }
    if(r==Row::SkyGlow||r==Row::ArcadeHud){index=tweak_on(r==Row::SkyGlow?Tweak::SkyGlow:Tweak::ArcadeHud)?1:0;return {"PC","Arcade"};}
    if(r==Row::NoTimer){index=!tweak_on(Tweak::NoCountdown)?0:countdown_hidden()?2:1;return {"Off","Frozen","Hidden"};}
    if(const auto* t=tweak_row(r)){index=tweak_on(t->tweak)?1:0;return {"Off","On"};}
    switch(r){
    case Row::Vibration:return vibration_choices(index);
    case Row::VibrationLevel:index=int(tweak_vibration_strength()/10u);
        return {"0%","10%","20%","30%","40%","50%","60%","70%","80%","90%","100%"};
    case Row::CustomDeadZone:{
        const float z=tweak_steering_dead_zone(-1.f);
        index=0;
        if(z>=0.f){int best=0;   // the nearest step (options.ini keeps its own value)
            for(std::size_t i=0;i<DeadZonePercents.size();++i)
                if(std::abs(float(DeadZonePercents[i])-z*100.f)<std::abs(float(DeadZonePercents[std::size_t(best)])-z*100.f))best=int(i);
            index=1+best;}
        std::vector<std::string> v{"Off (20%)"};for(const int p:DeadZonePercents)v.push_back(std::to_string(p)+"%");
        return v;
    }
    case Row::DrawDistance:index=int(draw_distance_level());return {"Very Low","Low","Medium","High","Very High","Max"};
    case Row::ReflectionFaces:{
        const float faces=tweak_reflection_rate()*6.f;
        if(faces>0.f){int best=0;   // the nearest step (options.ini keeps its own rate)
            for(std::size_t i=0;i<ReflectionFaces.size();++i)
                if(std::abs(float(ReflectionFaces[i])-faces)<std::abs(float(ReflectionFaces[std::size_t(best)])-faces))best=int(i);
            index=1+best;}
        std::vector<std::string> v{"Auto (Original)"};for(const unsigned n:ReflectionFaces)v.push_back(std::to_string(n));
        return v;
    }
    case Row::ReflectionSize:index=reflection_level();return {"Low","Medium","High","Max"};   // CAR REFLECTIONS
    case Row::ButtonIcons:
        for(std::size_t i=0;i<IconOptions.size();++i)if(IconOptions[i]==button_icons_option())index=int(i);
        return {"Auto","PlayStation","Xbox","Switch","Vita","Off"};
    case Row::Textures:   // arcade_textures
        if(enhancements_row_unavailable(r)){index=0;return {"Not Available"};}
        index=tweak_on(Tweak::ArcadeTextures)?1:0;return {"PC","Arcade"};
    case Row::HdPack:   // hd_pack: the chosen pack; confirm opens the HD PACK window
        if(enhancements_row_unavailable(r)){index=0;return {"Not Available"};}
        return {pack_download_busy()?std::string("Downloading"):pack_label(texture_packs_selected())};
    case Row::Models:     // arcade_models
        if(enhancements_row_unavailable(r)){index=0;return {"Not Available"};}
        index=tweak_on(Tweak::ArcadeModels)?1:0;return {"PC","Arcade"};
    case Row::CarLighting:   // car_lighting_pc is the inverse of the arcade lighting toggle
        if(enhancements_row_unavailable(r)){index=0;return {"Not Available"};}
        index=tweak_on(Tweak::CarLightingPc)?0:1;return {"PC","Arcade"};
    case Row::DebugCourse:{   // Off, then the stages in descriptor order (OutRun 2, then SP)
        index=tweak_debug_course()+1;
        std::vector<std::string> v{"Off"};for(int i=0;i<DebugCourseCount;++i)v.push_back(debug_course_name(i));
        return v;
    }
    default:
        if(pack_slot(r)>=0){   // the HD PACK window: the pack's state
            const auto key=pack_key(r);
            // Text only for a download's progress; the active / to download states are icons
            // (enhancements_hd_pack_icon, drawn by settings_rows.cpp).
            if(key.rfind("dl:",0)==0){
                const auto name=key.substr(3);const auto status=pack_download_status();   // "<name> 45%", "<name> Unpacking 40%", "Download failed"
                if(pack_download_queued(name))return {"Queued"};
                if(pack_download_busy()&&status.rfind(name+" ",0)==0)return {status.substr(name.size()+1)};
                if(!pack_download_busy()&&!status.empty())return {"Failed"};
            }
            return {};
        }
        return {};
    }
}
bool enhancements_row_unavailable(Row r){
    if(r==Row::Textures)return !arcade_textures_available();
    if(r==Row::Models)return !arcade_models_available();
    if(r==Row::ArcadeHud)return !arcade_hud_available();
    if(r==Row::HdPack)return texture_packs_names().empty()&&!texture_packs_load_available()&&pack_download_missing().empty()&&!pack_download_busy();
    if(r==Row::CarLighting)return !arcade_models_available()&&!car_lighting_builtin();   // the built-in table (car_lighting_table.inc)
    if(r==Row::GlowQuality)return !tweak_on(Tweak::SkyGlow);   // the Arcade glow's resolution (the PC glare keeps its 640x480 targets)
    return false;
}
bool enhancements_step(Row r,bool next){
    if constexpr(gd::Built){
        if(r==Row::DiagTiming){if(gd::timing.exchange(next)!=next)++gd::configuration_revision;return true;}
        if(r==Row::DiagCounters)return gd::command(next?"diag counters on":"diag counters off");
        if(r==Row::DiagProfile){const int to=step_index(int(gd::profile_selection.load()),gd::profile_capabilities==3u?4:2,next);return to>=0&&gd::request_profile(unsigned(to));}
        if(r==Row::DiagTracking){if(gd::track_resources.exchange(next)!=next)++gd::configuration_revision;return true;}
        if(r==Row::DiagAttribution)return gd::command(next?"diag attribution on":"diag attribution off");
        if(r==Row::DiagCpuInputs)return gd::command(next?"diag cpu-inputs on":"diag cpu-inputs off");
        if(r==Row::DiagObjectConstants)return gd::command(next?"diag object-constants on":"diag object-constants off");
        if(r==Row::DiagNodeGroups)return gd::command(next?"diag cull-groups on":"diag cull-groups off");
        if(r==Row::DiagSurfaceBatches)return gd::command(next?"diag surface-batches on":"diag surface-batches off");
        if(r==Row::DiagSurfaceCpu)return gd::command(next?"diag surface-cpu on":"diag surface-cpu off");
        if(r==Row::DiagSurfaceValidate)return gd::command(next?"diag surface-validate on":"diag surface-validate off");
        if(r==Row::DiagSurfaceNative)return gd::command(next?"diag surface-native on":"diag surface-native off");
        if(r==Row::DiagSurfaceIndexCompact)return gd::command(next?"diag surface-index-compact on":"diag surface-index-compact off");
        if(r==Row::DiagSurfaceIndexCache)return gd::command(next?"diag surface-index-cache on":"diag surface-index-cache off");
        if(r==Row::DiagWorldDepth)return gd::command(next?"diag world-depth on":"diag world-depth off");
        if(r==Row::DiagPreparedRecipes)return gd::command(next?"diag prepared-recipes on":"diag prepared-recipes off");
        if(r==Row::DiagFlatNodes)return gd::command(next?"diag flat-nodes on":"diag flat-nodes off");
        if(r==Row::DiagMaterialControl)return gd::command(next?"diag material-control on":"diag material-control off");
        if(r==Row::DiagIdentityCentres)return gd::command(next?"diag identity-centres on":"diag identity-centres off");
        if(r==Row::DiagNativeLight)return gd::command(next?"diag native-light on":"diag native-light off");
        if(r==Row::DiagPixelUniforms)return gd::command(next?"diag pixel-uniforms on":"diag pixel-uniforms off");
        if(r==Row::DiagSceneryOcclusion)return gd::command(next?"diag scenery-occlusion on":"diag scenery-occlusion off");
        if(r==Row::DiagBloomFusion)return gd::command(next?"diag bloom-fusion on":"diag bloom-fusion off");
        if(r==Row::DiagBloomOnePass)return gd::command(next?"diag bloom-one-pass on":"diag bloom-one-pass off");
        if(r==Row::DiagQueryNewest)return gd::command(next?"diag query-newest on":"diag query-newest off");
        if(r==Row::DiagSmallScenery||r==Row::DiagSmallCars){   // the size, and the kind's bit with it
            namespace so=platform::scenery_occlusion;
            int index=0;enhancements_choices(r,index);
            const int to=step_index(index,int(SmallFarSizes.size()),next);if(to<0)return false;
            const unsigned bit=r==Row::DiagSmallScenery?so::TinySceneryAlpha:so::TinyVehicles;
            if(to>0)(r==Row::DiagSmallScenery?so::tiny_cull_px:so::tiny_cull_vehicle_px)=SmallFarSizes[std::size_t(to)];
            so::tiny_cull_mask=to>0?(so::tiny_cull_mask.load()|bit):(so::tiny_cull_mask.load()&~bit);
            return true;}
        if(r==Row::DiagVehicleLod){
            int index=0;enhancements_choices(r,index);const int to=step_index(index,int(VehicleLodDistances.size()),next);
            if(to<0)return false;
            char command[40];std::snprintf(command,sizeof command,"diag vehicle-lod %u",VehicleLodDistances[std::size_t(to)]);
            return gd::command(command);
        }
        if(r>=Row::DiagCourseRain&&r<=Row::DiagCourseHeadlights){
            const char* commands[4][2]{{"diag course-rain off","diag course-rain on"},
                {"diag course-sun off","diag course-sun on"},{"diag course-shadow off","diag course-shadow on"},
                {"diag course-headlights off","diag course-headlights on"}};
            return gd::command(commands[unsigned(r)-unsigned(Row::DiagCourseRain)][unsigned(next)]);
        }
        if(r==Row::DiagSurfaceMin){
            int index=0;enhancements_choices(r,index);const int to=step_index(index,3,next);
            const char* commands[]{"diag surface-min 4","diag surface-min 8","diag surface-min 16"};
            return to>=0&&gd::command(commands[to]);
        }
        if(r>=Row::DiagRender&&r<=Row::DiagAudio){const auto f=gd::Feature(unsigned(r)-unsigned(Row::DiagRender));if(gd::wanted(f)==next)return false;gd::enable(f,next);return true;}
        if(r==Row::DiagPreset){int index=0;enhancements_choices(r,index);const int to=step_index(index,4,next);if(to<0)return false;gd::preset(unsigned(to));return true;}
    }

    if(enhancements_row_unavailable(r))return false;   // "Not Available": nothing to switch to
    int index{};const auto values=enhancements_choices(r,index);
    if(values.empty()||r==Row::Reset)return false;
    if(r==Row::Vibration)return vibration_step(next);   // saved by vibration.cpp
    if(r==Row::HdPack||pack_slot(r)>=0)return false;   // chosen by confirm, in the HD PACK window
    const int to=step_index(index,int(values.size()),next);if(to<0)return false;
    if(r==Row::SunStyle){set_arcade_sun_style(to!=0);save("sun_style",to?"1":"0");return true;}
    if(r==Row::SunStrength){
        set_sun_strength(unsigned(to)*25u);
        if(!tweaks_options_path().empty())write_options(tweaks_options_path(),{{"sun_strength",std::to_string(sun_strength())}});
        return true;
    }
    if(r==Row::GlowStrength){set_glow_strength(unsigned(to)*25u);save("glow_strength",std::to_string(unsigned(to)*25u));return true;}
    if(r==Row::SmallObjects){set_small_object_range(unsigned(to));save("small_object_range",std::to_string(to));return true;}
    if(r==Row::SkyGlow)set_sky_glow_fast(false);
    if(r==Row::NoTimer){
        set_tweak(Tweak::NoCountdown,to!=0);set_countdown_hidden(to==2);
        save(tweak_key(Tweak::NoCountdown),to==0?"0":to==1?"1":"hide");
        return true;
    }
    if(const auto* t=tweak_row(r)){
        set_tweak(t->tweak,to!=0);
        // car_base_shadow keeps its strength (a decimal) when it comes back on.
        save(tweak_key(t->tweak),to==0?"0":r==Row::CarShadow?number(car_base_shadow_scale()):"1");
        return true;
    }
    switch(r){
    case Row::TrafficShadows:
        if(to)set_tweak_traffic_shadow_distance(to==1?60u:to==2?90u:120u);
        set_tweak(Tweak::TrafficShadows,to!=0);
        if(!tweaks_options_path().empty())write_options(tweaks_options_path(),
            {{"traffic_shadows",to?"1":"0"},{"traffic_shadow_distance",std::to_string(tweak_traffic_shadow_distance())}});
        break;
    case Row::GlowQuality:{const auto quality=to==0?GlowQuality::Low:to==1?GlowQuality::Medium:to==2?GlowQuality::High:GlowQuality::VeryHigh;
        set_glow_quality(quality);set_sky_glow_fast(false);save("glow_quality",glow_quality_key(quality));break;}
    case Row::VibrationLevel:set_tweak_vibration_strength(unsigned(to)*10u);save("vibration_strength",std::to_string(to*10));break;
    case Row::CustomDeadZone:{const float z=to?float(DeadZonePercents[std::size_t(to-1)])*0.01f:-1.f;set_tweak_steering_dead_zone(z);save("steering_dead_zone",to?number(z):"off");break;}
    case Row::DrawDistance:set_draw_distance_level(DrawDistanceLevel(to));break;
    case Row::ReflectionFaces:{const float rate=to?float(ReflectionFaces[std::size_t(to-1)])/6.f:0.f;
        set_tweak_reflection_rate(rate);save("reflection_update_rate",to?number(rate):"0");break;}
    case Row::ReflectionSize:{const auto& v=ReflectionSettings[std::size_t(to)];   // a new cube at the next reflection frame
        set_tweak_reflection_size(v.edge==128u?0u:v.edge);set_tweak_reflection_rate(v.rate);
        if(!tweaks_options_path().empty())write_options(tweaks_options_path(),{{"reflection_resolution",v.edge==128u?"0":std::to_string(v.edge)},{"reflection_update_rate",number(v.rate)}});
        break;}
    case Row::Textures:set_tweak(Tweak::ArcadeTextures,to!=0);save("arcade_textures",to?"1":"0");texture_packs_changed();break;   // the loaded textures made again (scene renderer)
    case Row::CarLighting:set_tweak(Tweak::CarLightingPc,to==0);save("car_lighting_pc",to==0?"1":"0");break;   // applied to the loaded cars at once (scene renderer)
    case Row::Models:set_tweak(Tweak::ArcadeModels,to!=0);save("arcade_models",to?"1":"0");arcade_models_changed();break;   // the resident models loaded again (scene renderer)
    case Row::ButtonIcons:set_button_icons_option(IconOptions[std::size_t(to)]);button_icons_request_reload();save("button_icons",IconKeys[to]);break;
    case Row::DebugCourse:set_tweak_debug_course(to-1);save("debug_course",debug_course_key(to-1));break;   // the next Time Attack race
    default:return false;
    }
    return true;
}

#if OR2_ENHANCEMENTS
namespace {
EnhancementsMenuState g_state{};
Page g_page{};
std::size_t g_selection{};
ResetTarget g_armed{};
bool g_direct{},g_leave{},g_resume{};   // opened from the Options / pause list; BACK left it; after the view editor
void open(Page p,std::size_t selection){g_page=p;g_selection=selection;g_state=EnhancementsMenuState::Build;}
void back(){
    if(g_page==Page::DiagnosticRendering||g_page==Page::DiagnosticPasses||g_page==Page::DiagnosticUpdates||g_page==Page::DiagnosticResources){open(Page::Diagnostics,0);return;}
    if(g_page==Page::Diagnostics){open(Page::Root,4);return;}
    if(g_page==Page::HdPacks){open(Page::Graphics,0);return;}   // HD PACK's row
    if(g_page==Page::Root){
        if(g_direct){g_direct=false;g_leave=true;g_state=EnhancementsMenuState::Closed;return;}   // the Options / pause list
        g_state=EnhancementsMenuState::Restore;return;}   // SETTINGS again
    std::size_t at=0;   // the group just left
    for(std::size_t i=0;i<std::size(RootPages);++i)if(RootPages[i]==g_page)at=i;
    open(Page::Root,at);
}
}
bool reset_press(ResetTarget t){
    if(g_armed!=t){g_armed=t;return false;}
    g_armed=ResetTarget::None;return true;
}
bool reset_armed(ResetTarget t){return t!=ResetTarget::None&&g_armed==t;}
void reset_disarm(){g_armed=ResetTarget::None;}
void enhancements_menu_start(){reset_disarm();g_direct=false;open(Page::Root,0);}
void enhancements_menu_start_direct(){reset_disarm();g_direct=true;g_leave=false;open(Page::Root,0);}
bool enhancements_menu_take_leave(){const bool l=g_leave;g_leave=false;return l;}
bool enhancements_menu_direct(){return g_direct;}
bool enhancements_menu_take_resume(){
    if(!g_resume)return false;
    g_resume=false;open(Page::Camera,2);return true;   // EDIT CUSTOM VIEW selected (SMOOTH VIEWS, CUSTOM VIEW, EDIT ...)
}
EnhancementsMenuState enhancements_menu_state(){return g_state;}
void enhancements_menu_set_state(EnhancementsMenuState s){g_state=s;}
Page enhancements_menu_page(){return g_page;}
std::size_t enhancements_menu_selection(){return g_selection;}
bool enhancements_reset_armed(){return reset_armed(ResetTarget::Page);}
EnhancementsFooter enhancements_hd_pack_footer(std::size_t row){
    const auto rows=enhancements_rows(Page::HdPacks,false);
    if(row>=rows.size())return {};
    const auto key=pack_key(rows[row]);
    if(key.rfind("dl:",0)==0){   // not the one downloading or one already waiting
        const auto name=key.substr(3);
        if(pack_download_queued(name)||(pack_download_busy()&&pack_download_status().rfind(name+" ",0)==0))return {};
        return {true,"DOWNLOAD"};
    }
    if(key.empty()||key==texture_packs_selected())return {};   // in use
    return {true,"ACTIVATE"};
}
int enhancements_hd_pack_icon(EnhancementsRow r){
    if(pack_slot(r)<0)return 0;
    const auto key=pack_key(r);
    if(key.rfind("dl:",0)==0){int index{};return enhancements_choices(r,index).empty()?2:0;}   // no progress shown: to download
    return key==texture_packs_selected()?1:0;
}
bool reset_button_action(std::uint32_t action){return action==6u||action==9u;}   // F1, or the top face button (feature 0x4000 on every layout since 2026-10-18)
void enhancements_menu_reset(){g_state=EnhancementsMenuState::Closed;g_page=Page::Root;g_selection=0;g_armed=ResetTarget::None;g_direct=g_leave=g_resume=false;}
std::optional<bool> enhancements_menu_action(std::size_t row,std::uint32_t action,const std::function<bool()>& sound){
    const auto rows=enhancements_rows(g_page,hud_race_scene());
    const Row r=row<rows.size()?rows[row]:Row::Back;
    if(action<=5u)reset_disarm();   // another action (not 48F5F0's 12 after a press): RESET no longer armed
    if(reset_button_action(action))action=6;
    switch(action){
    case 6:   // the window's RESET button (Triangle / Y / X, F1), twice (the first shows "CONFIRM?")
        if(g_page==Page::Root)return true;
        if(g_page==Page::HdPacks)return true;   // no RESET: the HD PACK window's only button is confirm
        if(!reset_press(ResetTarget::Page))return sound();
        if(gd::Built&&(g_page==Page::Diagnostics||g_page==Page::DiagnosticRendering||g_page==Page::DiagnosticPasses||g_page==Page::DiagnosticUpdates||g_page==Page::DiagnosticResources)){gd::preset(0);return sound();}
        tweaks_reset(enhancements_page_keys(g_page));
        if(g_page==Page::Controls){set_button_icons_option(-1);button_icons_request_reload();}
        return sound();
    case 0:   // confirm: a group, EDIT VIEW
        switch(r){
        case Row::Diagnostics:if(gd::Built&&hud_race_scene()){open(Page::Diagnostics,0);return sound();}return true;
        case Row::DiagRendering:open(Page::DiagnosticRendering,0);return sound();
        case Row::DiagPasses:open(Page::DiagnosticPasses,0);return sound();
        case Row::DiagUpdates:open(Page::DiagnosticUpdates,0);return sound();
        case Row::DiagResources:gd::report_requested=true;open(Page::DiagnosticResources,0);return sound();
        case Row::DiagReport:gd::report_requested=true;return sound();
        case Row::Game:open(Page::Game,0);return sound();
        case Row::Camera:open(Page::Camera,0);return sound();
        case Row::Graphics:open(Page::Graphics,0);return sound();
        case Row::Fixes:open(Page::Fixes,0);return sound();
        case Row::Back:back();return sound();
        case Row::HdPack:if(enhancements_row_unavailable(r))return true;open(Page::HdPacks,0);return sound();
        case Row::EditView:   // the CUSTOM VIEW editor takes the window; it returns to SETTINGS
            g_state=EnhancementsMenuState::Closed;g_page=Page::Root;g_resume=g_direct;view_editor_start();return sound();
        default:
            if(const auto key=pack_key(r);!key.empty()){   // the HD PACK window
                if(key.rfind("dl:",0)==0){
                    pack_download_clear_result();
                    return pack_download_start(key.substr(3))?sound():true;   // then chosen (pack_download_poll)
                }
                texture_packs_select(key);save("hd_pack",key);return sound();   // listed, then switched at once (texture_packs_poll)
            }
            return true;
        }
    case 1:back();return true;   // the Back button: as BACK
    case 3:case 5:return enhancements_step(r,action==5)?sound():true;
    default:return std::nullopt;
    }
}
#endif
}
