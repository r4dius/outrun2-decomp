#pragma once
// ENHANCEMENTS sits below AUDIO in Options and in the race pause menu. It uses the game's
// list, window, font and arrows (settings_rows.cpp). Its root lists four groups. Left / Right
// changes and saves a value immediately. Back from the root returns to the parent menu.
//   GRAPHICS  HD PACK, ARCADE TEXTURES, ARCADE MODELS, ARCADE HUD, ARCADE CAR LIGHTING,
//             ARCADE SKY GLOW, ARCADE SUN STYLE, XBOX LIGHTING, BLOOM QUALITY, HD CHARACTERS, JP CLARISSA, CAR SHADOW,
//             REFLECTION FACES, REFLECTION SIZE, DRAW DISTANCE (Lowest .. Max over draw_distance,
//             disable_stage_culling, disable_vehicle_lods and lod_bias), PSP STAGES (RENDER CORE: Vita)
//   CAMERA    SMOOTH VIEWS, CUSTOM VIEW, EDIT CUSTOM VIEW (in a race's pause only: the CUSTOM VIEW
//             editor), LOOK AROUND
//   GAME      HUD TOGGLE, MENU WRAP, SKIPPABLE LOGOS, FORK ANIMATIONS, OUTRUN MILES, NO TIMER,
//             C2C MANUAL GEARS, ADD HOLLY 2 MISSIONS, UPNP, HIDE ONLINE TEXT, ONLINE CHAT,
//             ONLINE NOTICES, DEBUG COURSE
//             (Off or one of the 30 stages: every Time Attack race runs it, tweaks.hpp debug_course)
//   FIXES     WIDE CULLING, LENS FLARE, SUN FLARE, PARTICLES, 2-SIDED LIGHT, FIREWORKS, NEAR PLANE,
//             DRAW ORDER, RIGHT FORK, PEGASUS SOUND, REAR SCENERY, WATER BACKDROP, REFLECTION FREEZE,
//             COURSE GEOMETRY, COURSE TEXTURES
// The game's own Options windows get rows too (settings_rows.cpp SettingsAccess::extra_*), the
// pages Controls and Audio, never opened from the root:
//   CONTROLS  (after CONFIGURATION, SENSITIVITY) DEAD ZONE (Off = the game's 20%, then
//             0% .. 20% by 5%, 30% .. 90% by 10%), DIRECT STEERING, VIBRATION, VIBRATION LEVEL,
//             BUTTON ICONS, HORN
//   AUDIO     (after the volumes) CUSTOM MUSIC, CD SWITCHER, CD TITLE, CD SHUFFLE
// Each page has RESET (its rows back to their defaults, after a second press: "CONFIRM?" first)
// and BACK as the window's buttons. SETTINGS, Controls and Audio get the same RESET (reset_press
// below); Controls > Configuration already has the game's own DEFAULT row.
// The image output rows (resolution, anti-aliasing, frame rate, texture filter ...) and LANGUAGE
// stay in SETTINGS. Left out (options.ini only): protect_login_data, online_server,
// file_load_slice_fix, tv_camera / extra_views (TV and
// far / heli views: refused, off by default and not reachable here), the car_base_shadow decimal, the
// cd_switcher_*_key assignments and the custom_view_* numbers (the editor).
#include "enhancements/config.hpp"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace outrun::enhancements {
// The window's name on its entry and its title (translated by ui_text).
constexpr const char* EnhancementsMenuName="ENHANCEMENTS";
// HdPacks: GRAPHICS > HD PACK's own window (a row per pack, texture_packs.hpp / pack_download.hpp).
enum class EnhancementsPage : std::uint8_t { Root, Graphics, Camera, Game, Fixes, Controls, Audio, HdPacks, Diagnostics, DiagnosticRendering, DiagnosticPasses, DiagnosticUpdates, DiagnosticResources };
enum class EnhancementsRow : std::uint8_t {
    Game, Camera, Graphics, Fixes, Back, Reset,
    Vibration, VibrationLevel, ButtonIcons, CustomDeadZone, DirectSteering, HudToggle,
    CdSwitcher, MenuWrap, SkipLogos,
    CustomView, EditView,
    SkyGlow, SunStyle, CarShadow, HdCharacters, JpClarissa, DrawDistance, ReflectionFaces, ReflectionSize, XboxLighting,
    ForkAnimations,
    WideCulling, LensFlare, SunFlare, Particles, TwoSidedLight, Fireworks, NearPlane, DrawOrder, RightForkFix,
    PegasusSound, CustomMusic,
    Horn, SmoothViews, PspStages, Textures, HdPack, Models, CarLighting, RenderWorker, LookAround,
    OutRunMiles, NoTimer, C2cManual, HideOnlineText, Holly2, CdTitle, CdShuffle, Upnp, ServerNotices, OnlineChat,
    DebugCourse, RearScenery, ArcadeHud,
    PackSlot0, PackSlot1, PackSlot2, PackSlot3, PackSlot4, PackSlot5, PackSlot6, PackSlot7,   // HdPacks' rows
    WaterBackdropFix,ReflectionFreeze,
    CourseGeometryFixes,
    CourseTextureFixes, TrafficShadows, GlowQuality, SunStrength, GlowStrength, SmallObjects,
    Diagnostics, DiagPreset, DiagRendering, DiagPasses, DiagUpdates, DiagResources, DiagReport, DiagTracking, DiagTiming, DiagCounters, DiagProfile, DiagAttribution, DiagObjectConstants, DiagNodeGroups, DiagCpuInputs,
    DiagSurfaceBatches, DiagSurfaceCpu, DiagSurfaceValidate, DiagSurfaceNative,
    DiagSurfaceIndexCompact, DiagSurfaceIndexCache, DiagSurfaceMin,
    DiagPreparedRecipes, DiagWorldDepth, DiagFlatNodes, DiagMaterialControl, DiagIdentityCentres, DiagNativeLight, DiagPixelUniforms,
    DiagCourseRain, DiagCourseSun, DiagCourseShadow, DiagCourseHeadlights,
    DiagRender, DiagWorld, DiagSky, DiagPlayer, DiagTraffic, DiagObjects, DiagParticles, DiagShadows, DiagReflections,
    DiagBloom, DiagHud, DiagCourseEffects, DiagGpuDraws, DiagComposite, DiagSimulation, DiagPlayerUpdate,
    DiagTrafficUpdate, DiagCourseUpdate, DiagEffectsUpdate, DiagOtherUpdate, DiagPreparation, DiagAudio,
    DiagResource0, DiagResource1, DiagResource2, DiagResource3, DiagResource4, DiagResource5, DiagResource6, DiagResource7, DiagResource8,
    DiagSceneryOcclusion, DiagVehicleLod, DiagBloomFusion, DiagBloomOnePass, DiagSmallScenery, DiagSmallCars, DiagQueryNewest,
    UnlockCars, UnlockCourses,

};
// The window's state: Build / Restore are done by its next display (settings_rows.cpp).
enum class EnhancementsMenuState : std::uint8_t { Closed, Build, Open, Restore };
const char* enhancements_row_label(EnhancementsRow);
// The rows of a page on this platform and in this scene (`race`: the race pause), BACK last.
std::vector<EnhancementsRow> enhancements_rows(EnhancementsPage,bool race);
// A row's values and the current one; empty for a group / BACK / EDIT VIEW row (no value), and
// for RESET unless armed ({"CONFIRM?"}).
std::vector<std::string> enhancements_choices(EnhancementsRow,int& index);
// One step of a value row: applied and saved; false at either end (no wrap) or for no value.
bool enhancements_step(EnhancementsRow,bool next);
std::vector<std::string> enhancements_row_keys(EnhancementsRow);
bool enhancements_activate_pack(EnhancementsRow);
// A row whose data the player does not have (TEXTURES / MODELS without the arcade files): its value
// reads "Not Available", greyed, and cannot be changed.
bool enhancements_row_unavailable(EnhancementsRow);
// DRAW DISTANCE's levels: Lowest / Low (the PC's section, simpler models and small objects dropped
// at a quarter / half the distance: lod_bias 2 / 1, the Vita's default Low), Off (the PC: one
// section, its culling and LODs), Normal (16 sections), Near (16, no distance or size culling,
// detailed cars: the PS4's default), Medium (128; the former PlayStation default of 64 reads as it),
// Far (256: High in the menu and the default outside the light builds), Very Far (512), Max (1024).
// Menu labels for the extended levels are Low / Medium / High / Very High / Max.
// Near and above still drop nodes outside the view (pc_render_queue.cpp). The former
// Far 64 / 256 / 1024 (more sections with the culling) read as Normal (tweaks_load).
enum class DrawDistanceLevel : std::uint8_t { VeryLow, Low, Medium, High, VeryHigh, Max };   // DrawDistanceSettings (enhancements_menu.cpp)
DrawDistanceLevel draw_distance_level();
void set_draw_distance_level(DrawDistanceLevel);   // the section, culling and LOD keys, applied and saved
// The options.ini keys a page's RESET puts back (tweaks_reset).
std::vector<std::string> enhancements_page_keys(EnhancementsPage);
// The RESET rows: a first confirm arms the window's RESET (its value shows "CONFIRM?"), the second
// resets; any other action disarms it.
enum class ResetTarget : std::uint8_t { None, Settings, Controls, Audio, Page };
#if OR2_ENHANCEMENTS
bool reset_press(ResetTarget);   // true: reset now (second press); false: armed
bool reset_armed(ResetTarget);
void reset_disarm();
constexpr bool ResetRows=true;
void enhancements_menu_start();   // the SETTINGS row confirmed
// The Options / race pause list (4D5E40 / 4D7300): ENHANCEMENTS is its own entry after AUDIO (a
// text row), opening the menu in the SETTINGS window; BACK on its root page leaves to the list.
constexpr bool EnhancementsTitleEntry=true;
void enhancements_menu_start_direct();
bool enhancements_menu_take_leave();   // true once BACK left the root page of a direct menu
bool enhancements_menu_direct();
// After the CUSTOM VIEW editor of a direct menu: the CUSTOM CAMERA page again (SettingsAccess::editor_restore).
bool enhancements_menu_take_resume();
EnhancementsMenuState enhancements_menu_state();
void enhancements_menu_set_state(EnhancementsMenuState);
EnhancementsPage enhancements_menu_page();
std::size_t enhancements_menu_selection();   // the row to select when the page is built
// 4D86F0 while the window is open (the race pause: hud_race_scene): the list row and the 48F5F0 action (0 confirm, 1 back,
// 3 / 5 left / right). Empty for an action the list keeps (2 / 4: up / down); `sound` is 4249F0(1).
std::optional<bool> enhancements_menu_action(std::size_t row,std::uint32_t action,const std::function<bool()>& sound);
void enhancements_menu_reset();   // closed, root page (tests)
bool enhancements_reset_armed();   // the page's RESET button was pressed once ("CONFIRM?")
// A 48F5F0 action of the windows' RESET button: the pad's top face button (Triangle, Xbox Y,
// Switch X: features 0x4000 / 0x8000, actions 9 / 8) or F1 / L1 (action 6, the PC's keys).
bool reset_button_action(std::uint32_t action);
// The HD PACK window's left button (confirm) for its selected row: DOWNLOAD on a pack to download,
// ACTIVATE on another installed one, none on the pack in use or one downloading / waiting.
struct EnhancementsFooter { bool shown{};std::string text; };
EnhancementsFooter enhancements_hd_pack_footer(std::size_t row);
// The icon at a HD PACK window row's value: 0 none, 1 in use (a check), 2 to download (an arrow).
int enhancements_hd_pack_icon(EnhancementsRow);
#else
inline bool reset_press(ResetTarget){return false;}
inline bool reset_armed(ResetTarget){return false;}
inline void reset_disarm(){}
constexpr bool ResetRows=false;   // the original game: no RESET rows
inline void enhancements_menu_start(){}
constexpr bool EnhancementsTitleEntry=false;
inline void enhancements_menu_start_direct(){}
inline bool enhancements_menu_take_leave(){return false;}
inline bool enhancements_menu_direct(){return false;}
inline bool enhancements_menu_take_resume(){return false;}
inline EnhancementsMenuState enhancements_menu_state(){return EnhancementsMenuState::Closed;}
inline void enhancements_menu_set_state(EnhancementsMenuState){}
inline EnhancementsPage enhancements_menu_page(){return EnhancementsPage::Root;}
inline std::size_t enhancements_menu_selection(){return 0;}
inline std::optional<bool> enhancements_menu_action(std::size_t,std::uint32_t,const std::function<bool()>&){return std::nullopt;}
inline void enhancements_menu_reset(){}
inline bool enhancements_reset_armed(){return false;}
inline bool reset_button_action(std::uint32_t){return false;}
#endif
}
