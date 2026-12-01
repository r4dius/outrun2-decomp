#pragma once
// Port enhancements (not in the PC game) chosen from the OutRun2006Tweaks list
// Each one has an options.ini key, on by default unless said otherwise; 0 restores the PC's
// behaviour. tweaks_write_missing lists them all in options.ini (off ones commented):
//   screen_edge_cull_fix=1   4F0E40's objects (traffic, gates) are culled at the
//                            edges of the Hor+ wide view instead of the 4:3 one
//                            (no effect at 4:3)
//   skip_logos=1             a new press skips the boot logo on screen (boot_logos.hpp);
//                            the older values button / always read as 1, off as 0
//   transparency_supersampling=1   (0 by default on the Switch) with MSAA, alpha-tested draws (barriers, track-edge
//                            cloth) take their alpha test per sample: smooth cut-out
//                            edges; "coverage" = alpha-to-coverage instead (cheaper,
//                            for comparison); 0 = the PC's one test per pixel. No
//                            effect without MSAA.
//   online_server=clarissa.port0.org   the online modes (Demonware login, lobbies, rankings)
//                            resolve the community replacement server for the Demonware
//                            names (pc_network.cpp, 5349B0's lookup); the player signs in
//                            through the game's own screens. off = the original names
//   protect_login_data=1     the stored online login is kept encrypted with a per-device key
//                            instead of plain text; 0 = the original plain storage
//   lens_flare_path_fix=1    44A630 reads \common\lens_flare_offset.bin, which the retail data
//                            ships in Media: the flare offset table stays cleared (no lens
//                            flare). On: \media\lens_flare_offset.bin when \common\ has none
//   sky_glow=1               the console's sky / track glow (sky-glow.patch): the glare
//                            (414C00..416060) on unless outrun2006.ini's DX/WINDOWED byte 1
//                            ([95AF09]) says otherwise, opaque scenery writing its exposure
//                            (40B200's empty exposure fragment linked as r0.a *= c7.a, 408F56's
//                            keep-alpha bit ignored, the alpha reference 1 or half the
//                            exposure), the race clear's alpha the sky exposure, 160x120 glow
//                            targets reached in two 2x steps, the blur at the console's
//                            proportion. 0 = the PC (no glow with the retail ini)
//   car_base_shadow=1        the dark base shadow model under the car (layout +0C): the PC
//                            calls 49A650, a bare RET, where the console versions drew it
//                            (469EB4 race, 46AC76 / 46B766 car select). On: drawn under the
//                            car matrix +B0 raised 0.05 through 4056D0 with the call's alpha;
//                            a decimal value (0.5 = the Xbox look) scales that alpha. 0 = no
//                            shadow (the PC)
//   particle_rendering_fix=1 418CF0's screen quads (grass and other sized particles) are placed
//                            and sized with [740C8C] / [740C90] where the code expects half the
//                            screen (the PC holds the full one): twice the offset, mostly off
//                            screen. On: position and size halved (at 419009). 0 = the PC
//   double_side_shading_fix=1  double-side materials (40DE10: material +4 bit 2) link the
//                            lighting fragments 73F04C / 73F050 (61FBE8 / 61FDC8), which flip
//                            the light direction: cutscene characters and some stage models
//                            shaded wrong. On: 40E140 links the one-side fragments 73F044 /
//                            73F048 (61FB48 / 61FC88) for them. 0 = the PC
//   hi_def_characters=1      the in-car characters use the detailed sets the PC keeps for the
//                            mode-3 race (654860 records): driver Alberto 11 -> 12 (487EE0's
//                            6549B0[0] and 487F41), passenger Jennifer 9 -> 10 (6549C8[3],
//                            48803A), Clarissa 5 -> 7 (6549C8[4]) and 6 -> 8 (488044). The
//                            \chr\ CHR_DR_GH00 files lack the hair motions: their \Media\
//                            copies are read when the data has them. 0 = the PC
//   restore_jp_clarissa=1    Clarissa as in the Japanese release instead of the USA model:
//                            the OUTRUN2SP passenger sets 6 -> 5 (488044) and 8 -> 7 (48804E,
//                            mode 3), and the arcade ending's third character set as the second
//                            ([7D3A7C] 3 -> 2 at 4529A5, 5A4618[1] 0xCF -> 0xCE, 4B5AE6's
//                            0xE -> 0xF skipped). 0 = the PC's USA Clarissa
//   vibration=1              the pad's motors (vibration.hpp); vibration_strength=0..100 their
//                            speed in percent (100). 0 = none, as the PC. Pads with actuators
//                            (Switch HD Rumble, DualSense) get HD frames (vibration.hpp)
//   hud_toggle=1             F10 / right stick click hides or shows the race HUD with a 0.3 s
//                            fade (hud_toggle.hpp). 0 = no key, as the PC
//   extra_views=1            the race view cycle also takes the game's unused chase views 4 / 3
//   tv_camera=1              a TV view: fixed points on the course looking at the car
//   custom_view=1            CUSTOM VIEW, set with custom_view_height / _distance / _pitch / _fov
//                            (Options > Settings, race pause)
//   cd_switcher=1            X / Z (pad D-pad up) step the race music to the next / previous
//                            unlocked track (cd_switcher.hpp). 0 = the race keeps its track
//   file_load_slice_fix=1    42E0D0's object / texture workers (42E4F0 / 42E8C0) stop being
//                            called once done instead of until the [628064] slice ends
//   pegasus_clop_fix=1       the Pegasus stop event (44BCC0) also stops the hoof loop 0x8D
//   right_bunki_anim_fix=1   rendition objects mirrored for the right-hand fork no longer get
//                            44F6DC's front-face cull flag (+90), which turned their animations
//                            inside out
//   z_precision_fix=1        the race camera's near plane (camera_znear.hpp): 1.0 for the views
//                            from behind / bumper in a race and at the goal instead of 0.1
//   anisotropic_filtering=16 the materials' linear / anisotropic texture filters (409430,
//                            sampler flags bits 16..18 >= 2) become anisotropic at this level
//                            (2..16; 4 by default on the Switch), and a POINT mip filter LINEAR
//                            (bits 19..20 = 1). 0 = the PC (no anisotropy, point mip steps)
//   reflection_resolution=1024  the car reflection cube map's edge (413B50 / 417A69: 128) and
//                            its depth buffer; 0 = 128 (the default on the Switch)
//   reflection_update_rate=1 the share of the cube redrawn per frame (6 faces x rate, the
//                            fraction carried over) instead of 414478's 3, or 2 after a slow
//                            cube; 0 = the PC's count (the default on the Switch)
//   stable_draw_sort=1       405830 sorts the blended draws by node centre depth minus the node
//                            radius (the far edge: a large plane no longer jumps ahead of what
//                            sits on it), ties in queue order, instead of 4499E0's quicksort of
//                            the centre depth
//   steering_dead_zone=0.1   the analog steering dead zone of 453860 (5B0068: 0.2; 62817C:
//                            0.0078125 for a device whose config flag bit 0 is set), any decimal
//                            0..0.9 for every device; off = the PC's
//   steering_curve_bypass=1  the analog steering goes to the game as read instead of through
//                            4537C0's rate-limited curve (pads; a device with config flag bit 0
//                            already bypasses it); 0 = the PC
//   random_highway_anim_sets=1  the fork animation set 44D410 picks by the mode ([780258], 44D429)
//                            comes from any of the four sets instead, a hash of the fork's
//                            counters (7D3088 / 7D3094): varied, but the same on every run
//                            (replays and draw-hash checks stay deterministic)
//   music_wav=1              a track (Sound/<name>.ogg, 771AD8) plays from Sound/<name>.flac or .wav (CUSTOM MUSIC)
//                            when the player has one (music-wav.patch): a full-length Rush a
//                            Difficulty 1989, or any replacement
//   disable_stage_culling=1  every node of an object is drawn (404D10 / 40501F: the 404B00
//                            frustum / distance test no longer drops a node; a culled node draws
//                            its first LOD), so distant scenery no longer pops in; the draw
//                            queues grow (0x800 / 0x1800). 0 = the PC (and the Switch's default)
//   disable_vehicle_lods=1   the cars of 4AE4xx (traffic and the other cars) draw their first
//                            LOD (4AE4E9: [car+328]) instead of the distance one. 0 = the PC
//                            (and the Switch's default)
//   menu_selection_wrap=0    off by default (the user's choice); 1: the carousel menus (51BB10 /
//                            51BBA0) wrap from the last entry to the first and back (menu-wrap.patch);
//                            0 = the PC, stopping at the ends
//   draw_distance=16         stage objects draw the scenery of the next N track sections, not the
//                            car's only (draw_distance.hpp); 0..1024, 0 = the PC (and the Switch's
//                            default)
//   fireworks_fix=1          Metropolis' fireworks (44E179): stage object 1A000A with a fixed node
//                            list in place of 630001 drawn without one (fireworks.hpp); 0 = the PC
//   water_mipmaps=1          a water bump map (layer 0 of a mode-5 material) gets its whole mip chain
//                            (pc_pmt_loader): distant water no longer sparkles; 0 = the PC's 4 levels
//   reflection_freeze_fix=1  the cars' reflection keeps updating in the Coast 2 Coast connectors (0: frozen there, as the PC)
//   water_backdrop_fix=1     fill the missing lower sky behind the water in Deep Lake's PC scenery
//   scenery_behind_fix=1     stage objects also draw the node lists of the track sections just
//                            behind the car (draw_distance.hpp scenery_behind_sections), so
//                            scenery still in view no longer vanishes when the car enters the
//                            next section; 0 = the PC
// Read at boot (boot_logos_boot), before the first race.
#include "enhancements/config.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace outrun::enhancements {
enum class Tweak : std::uint8_t { ScreenEdgeCullFix, SkipLogos, ProtectLoginData, LensFlarePathFix, SkyGlow, CarBaseShadow, ParticleRenderingFix, DoubleSideShadingFix, HiDefCharacters, RestoreJpClarissa, Vibration, FileLoadSliceFix, PegasusClopFix, RightBunkiAnimFix, ZPrecisionFix, StableDrawSort, SteeringCurveBypass, RandomHighwayAnimSets, MusicWav, DisableStageCulling, DisableVehicleLods, MenuSelectionWrap, FireworksFix, HudToggle, TvCamera, ExtraViews, CustomView, CdSwitcher, SunFlare, XboxLighting, AllowHorn, SmoothViewBlend, PspStagePack, ArcadeTextures, ArcadeModels, RenderWorker, LookAround, OutRunMiles, NoCountdown, C2cManual, HideOnlineText, CdSwitcherTitle, CdSwitcherShuffle, HollyCourse2, Upnp, ServerNotifications, OnlineChat, UnlockAllCars, UnlockAllCourses, LogFile, CarLightingPc, WaterMipmaps, SceneryBehindFix, ArcadeHud, WaterBackdropFix, CourseGeometryFixes, CourseTextureFixes, TrafficShadows, ReflectionFreezeFix, Count };
enum class TransparencyAa : std::uint8_t { Off, Sample };
// The per-sample alpha test where the device has sample shading, else the original pixel alpha
// test (exposure_alpha: Sky Glow's materials, kept as a parameter for the callers).
inline TransparencyAa material_transparency_aa(TransparencyAa requested,bool exposure_alpha,bool sample_shading){
    (void)exposure_alpha;
    return requested!=TransparencyAa::Off&&sample_shading?TransparencyAa::Sample:TransparencyAa::Off;
}
constexpr const char* OnlineServerDefault="clarissa.port0.org";
#if OR2_ENHANCEMENTS
const char* tweak_key(Tweak);
bool tweak_on(Tweak);
// Rendering follows resident models while a background model switch is pending.
bool rendering_arcade_models();
bool xbox_lighting_requested(); // The saved PC preference, including while arcade models are resident.
// LIGHTING for arcade materials: true restores their light range (Arcade), false clips it at 1 (PC). Always true
// where the native renderer is required: its precompiled program catalogue has no unrestored arcade programs yet.
bool arcade_light_range();
void set_arcade_models_rendering_override(const void* owner,int active); // -1 releases this owner's override
void set_tweak(Tweak,bool);
bool tweak_default(Tweak);
// RESET rows: each options.ini key back to its default (on / off tweaks, vibration_strength,
// steering_dead_zone, draw_distance, reflection_update_rate, anisotropic_filtering,
// transparency_supersampling, car_base_shadow's strength, custom_view_*, button_icons), applied
// and written to options.ini. Unknown keys are skipped.
void tweaks_reset(const std::vector<std::string>& keys);
// Reads every tweak key of an options.ini (missing keys keep their default).
void tweaks_load(const std::string& options_path);
void tweaks_disable_unavailable_arcade();
const std::string& tweaks_options_path();
// CUSTOM VIEW's values saved to options.ini (camera_views.hpp keeps them).
void save_custom_view();   // the file tweaks_load read last (empty before)
// custom_view_start: Settings > CAMERA's "Custom" choice after the game's three (the licence keeps External).
bool custom_view_start_available();
void set_custom_view_start(bool on);   // saved to options.ini at once
// Appends to options.ini (created when missing) each tweak key it lacks, active or commented
// ("# key=..." for one off by default), with a line of help, under one header; lines already there
// (the user's, commented or not) stay as they are. False when the file cannot be written.
bool tweaks_write_missing(const std::string& options_path);
// The text tweaks_write_missing would append to `existing` options.ini text.
std::string tweaks_missing_lines(const std::string& existing);
// GpuVideoBackend::parse_option and the ports' loops: true for a tweak key with a 0/1 value.
bool is_tweak_option(const std::string& key,const std::string& value);
// The x half-width of the screen 4F0E40 culls against: 320 (5DA2D4 / 6281C8) at 4:3
// or with screen_edge_cull_fix=0, else the Hor+ view's (platform::g_pc_view_half_width).
float tweak_cull_half_width();
// The character set (654860 record) 487C30 is given: 487EE0's for the driver, 487F50's for the
// passenger, with hi_def_characters' detailed sets; the set itself otherwise.
std::uint32_t tweak_chrset(std::uint32_t set,bool driver);
// Every set hi_def_characters / restore_jp_clarissa can pick from `set` (the race loads them all, so a
// change in the pause menu swaps the model at once), and whether this race's driver / passenger has them.
std::vector<std::uint32_t> tweak_chrset_variants(std::uint32_t set,bool driver);
void set_chr_variants_loaded(bool driver,bool loaded);
bool chr_variants_loaded(bool driver);
// A character file to open before the game's name (4239C0 from 488B80): the \Media\ copy of
// \chr\CHR_DR_GH00.bin / _USA.bin with hi_def_characters; empty otherwise.
std::string tweak_chr_file(const std::string& name);
// Every tweak key off (the PC's behaviour), for the original-code oracle.
void tweaks_all_off();
unsigned tweak_reflection_size();               // the cube edge: 128 with the key at 0
void set_tweak_reflection_size(unsigned);       // 0 or 16..4096
// True once after the cube edge changed (REFLECTION SIZE): the reflection frame rebuilds its cube.
bool tweak_reflection_size_take_change();
// The faces 414340 draws this frame: `original` with reflection_update_rate 0, else 6 x rate
// plus the fraction left from the previous frames.
unsigned tweak_reflection_faces(unsigned original);
void set_tweak_reflection_rate(float);          // 0..1
float tweak_reflection_rate();                  // 0: the game's own count
// The steering dead zone 453860 uses, `original` when steering_dead_zone is off.
float tweak_steering_dead_zone(float original);
void set_tweak_steering_dead_zone(float zone);  // < 0: off
int tweak_steering_sensitivity();  // -1: retain the legacy profile, otherwise 0..10
void set_tweak_steering_sensitivity(int);
// The mode 44D410 indexes its fork animation table with: `mode`, or with
// random_highway_anim_sets one of the four sets chosen from the fork's counters.
std::uint32_t tweak_highway_anim_set(std::uint32_t mode,std::uint32_t a,std::uint32_t b);
unsigned tweak_draw_distance();                 // draw_distance: 0 (the PC) .. 1024 sections
unsigned tweak_traffic_shadow_distance();       // camera-depth metres: 60, 90 or 120; fade starts halfway
void set_tweak_traffic_shadow_distance(unsigned);
unsigned tweak_lod_bias();                      // lod_bias: 0 (the PC) .. 3 (pc_render_queue.cpp 404B00)
void set_tweak_lod_bias(unsigned);
void set_tweak_draw_distance(unsigned);
unsigned tweak_anisotropy();                   // anisotropic_filtering: 0 (off) or 2..16
void set_tweak_anisotropy(unsigned);
unsigned tweak_vibration_strength();          // vibration_strength, 0..100
void set_tweak_vibration_strength(unsigned);
// debug_course (a check aid, off by default; Options > Enhancements > GAME > DEBUG COURSE): a Time
// Attack race runs this stage whatever course its menu chose. The stage is the 6A54E0 descriptor
// index 0..29 (0..14 OutRun 2, 15..29 OutRun 2 SP, debug_course_name), then 30..36 the OutRun 2 Xbox
// bonus sections 6A..7C (Scud Race, Daytona USA 2: enhancements/xbox_stages.hpp, raced in a course's
// slot), then 37 / 38 the whole bonus courses Scud Race / Daytona USA 2 for an OutRun race
// (platform/xbox_course_slot.hpp), -1 off; options.ini keeps its folder name (debug_course_key:
// palm .. east, 6a .. 7c, scud, dayt) or off.
constexpr int DebugCourseCount=39,DebugCourseXboxFirst=30,DebugCourseXboxCourseFirst=37;
int tweak_debug_course();
void set_tweak_debug_course(int stage);
const char* debug_course_key(int stage);    // "palm" .. "east"
const char* debug_course_name(int stage);   // "PALM BEACH" .. "EASTER ISLAND"
// The ending's character resource 4527F0 requests from 5A4618[index]: 0xCE (obj_chr_gal) for the
// USA 0xCF of index 1 with restore_jp_clarissa; `id` otherwise.
std::uint32_t tweak_ending_character(std::uint32_t index,std::uint32_t id);
// The 73F044 lighting fragment index 40E140 links for (config >> 5) & 0xF: 2 / 3 read as 0 / 1
// with double_side_shading_fix, the index itself otherwise.
std::uint32_t tweak_light_fragment(std::uint32_t index);
// The 95AF08 dword (418080 / 40E4D0, DX/WINDOWED) the game sees: byte 1 (the glare switch
// 95AF09) set to 1 when the ini leaves it at 0 (BLOOM Off is glow_strength=0); the ini's value otherwise.
std::uint32_t tweak_windowed_95af08(std::uint32_t ini_value);
// car_base_shadow: the 4056D0 value (float bits) of the shadow draw for the alpha the
// original call passes (469E9E's [esp+14], 1.0 at car select); 0 when the tweak is off.
std::uint32_t car_base_shadow_value(float alpha);
float car_base_shadow_scale();               // the key's decimal, 1 for "1"
void set_car_base_shadow_scale(float);       // (0, 1]
// Legacy sky_glow=fast imports the Low quality unless glow_quality is explicit.
bool sky_glow_fast();
void set_sky_glow_fast(bool);
// NO TIMER Hidden (disable_countdown_timer=hide): the frozen race timer is not drawn either
// (its HUD block and seconds); false while NO TIMER is off.
bool countdown_hidden();
void set_countdown_hidden(bool);
// Shared PC/arcade bloom sampling: Low 200x120, Medium 400x240, High quarter output (default),
// VeryHigh half output. The selected lighting profile and blur radius remain.
enum class GlowQuality : std::uint8_t { Low, High, VeryHigh, Medium };
GlowQuality glow_quality();
void set_glow_quality(GlowQuality);
const char* glow_quality_key(GlowQuality);
// Sun rendering profile: Auto follows Models; explicit choices stay independent.
void set_arcade_sun_style(bool);
bool arcade_sun_style();
// SUN STRENGTH (sun_strength) scales the sun's glow and flare sprites; BLOOM STRENGTH (glow_strength)
// scales the bloom composite, 0 skipping its passes. Percent, 0..100 in steps of 25.
unsigned sun_strength();
void set_sun_strength(unsigned);
// SMALL OBJECTS (small_object_range): 0 the PC's size cutoff, 1 / 2 small nodes kept 2 / 4 times farther.
unsigned small_object_range();
void set_small_object_range(unsigned);
unsigned glow_strength();
void set_glow_strength(unsigned);
TransparencyAa transparency_aa();   // transparency_supersampling
// Its default when options.ini has no key: Sample, Off on the Switch (MSAA 4x + per sample
// measured at 26..53 fps in race against 59..60 without it).
TransparencyAa transparency_aa_default();
void set_transparency_aa(TransparencyAa);
const char* transparency_aa_key(TransparencyAa);   // options.ini values: 0, 1
// online_server: the replacement server's host name; empty when the option is off ("off" / "0").
const std::string& online_server();
void set_online_server(const std::string& host);
#else
// The original game: every tweak off, the PC's values.
inline const char* tweak_key(Tweak){return "";}
inline bool tweak_default(Tweak){return false;}
inline void tweaks_reset(const std::vector<std::string>&){}
inline bool tweak_on(Tweak){return false;}
inline bool rendering_arcade_models(){return false;}
inline bool xbox_lighting_requested(){return false;}
inline bool arcade_light_range(){return true;}
inline void set_arcade_models_rendering_override(const void*,int){}
inline void set_tweak(Tweak,bool){}
inline void tweaks_load(const std::string&){}
inline void tweaks_disable_unavailable_arcade(){}
inline const std::string& tweaks_options_path(){static const std::string none;return none;}
inline void save_custom_view(){}
inline bool custom_view_start_available(){return false;}
inline void set_custom_view_start(bool){}
inline bool tweaks_write_missing(const std::string&){return true;}
inline std::string tweaks_missing_lines(const std::string&){return {};}
inline bool is_tweak_option(const std::string&,const std::string&){return false;}
inline float tweak_cull_half_width(){return 320.0f;}
inline std::uint32_t tweak_chrset(std::uint32_t set,bool){return set;}
inline std::vector<std::uint32_t> tweak_chrset_variants(std::uint32_t set,bool){return {set};}
inline void set_chr_variants_loaded(bool,bool){}
inline bool chr_variants_loaded(bool){return false;}
inline std::string tweak_chr_file(const std::string&){return {};}
inline void tweaks_all_off(){}
inline unsigned tweak_reflection_size(){return 0x80u;}   // 413B50 / 417A69
inline void set_tweak_reflection_size(unsigned){}
inline bool tweak_reflection_size_take_change(){return false;}
inline unsigned tweak_reflection_faces(unsigned original){return original;}
inline void set_tweak_reflection_rate(float){}
inline float tweak_reflection_rate(){return 0.f;}
inline float tweak_steering_dead_zone(float original){return original;}
inline void set_tweak_steering_dead_zone(float){}
inline int tweak_steering_sensitivity(){return -1;}
inline void set_tweak_steering_sensitivity(int){}
inline std::uint32_t tweak_highway_anim_set(std::uint32_t mode,std::uint32_t,std::uint32_t){return mode;}
inline unsigned tweak_draw_distance(){return 0u;}
inline unsigned tweak_traffic_shadow_distance(){return 60u;}
inline void set_tweak_traffic_shadow_distance(unsigned){}
inline unsigned tweak_lod_bias(){return 0u;}
inline void set_tweak_lod_bias(unsigned){}
inline void set_tweak_draw_distance(unsigned){}
inline unsigned tweak_anisotropy(){return 0u;}
inline void set_tweak_anisotropy(unsigned){}
inline unsigned tweak_vibration_strength(){return 0u;}
inline void set_tweak_vibration_strength(unsigned){}
constexpr int DebugCourseCount=39,DebugCourseXboxFirst=30,DebugCourseXboxCourseFirst=37;
inline int tweak_debug_course(){return -1;}
inline void set_tweak_debug_course(int){}
inline const char* debug_course_key(int){return "";}
inline const char* debug_course_name(int){return "";}
inline std::uint32_t tweak_ending_character(std::uint32_t,std::uint32_t id){return id;}
inline std::uint32_t tweak_light_fragment(std::uint32_t index){return index;}
inline std::uint32_t tweak_windowed_95af08(std::uint32_t ini_value){return ini_value;}
inline std::uint32_t car_base_shadow_value(float){return 0u;}
inline float car_base_shadow_scale(){return 1.0f;}
inline void set_car_base_shadow_scale(float){}
inline bool sky_glow_fast(){return false;}
inline void set_sky_glow_fast(bool){}
inline bool countdown_hidden(){return false;}
inline void set_countdown_hidden(bool){}
enum class GlowQuality : std::uint8_t { Low, High, VeryHigh, Medium };
inline GlowQuality glow_quality(){return GlowQuality::High;}
inline void set_glow_quality(GlowQuality){}
inline const char* glow_quality_key(GlowQuality){return "high";}
inline void set_arcade_sun_style(bool){}
inline bool arcade_sun_style(){return false;}
inline unsigned sun_strength(){return 100u;}
inline unsigned small_object_range(){return 0u;}
inline void set_small_object_range(unsigned){}
inline void set_sun_strength(unsigned){}
inline unsigned glow_strength(){return 100u;}
inline void set_glow_strength(unsigned){}
inline TransparencyAa transparency_aa(){return TransparencyAa::Off;}
inline TransparencyAa transparency_aa_default(){return TransparencyAa::Off;}
inline void set_transparency_aa(TransparencyAa){}
inline const char* transparency_aa_key(TransparencyAa){return "0";}
inline const std::string& online_server(){static const std::string none;return none;}   // the original server names
inline void set_online_server(const std::string&){}
#endif
}
