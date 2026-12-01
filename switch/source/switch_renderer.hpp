#pragma once
#include "platform/pc_scene_services_fwd.hpp"
#include "enhancements/video.hpp"
#include "platform/vehicle_visual.hpp"
#include "platform/mesh_preview_pack.hpp"
#include "platform/frontend_sprites.hpp"
#include "platform/frontend_text.hpp"
#include "platform/frontend_images.hpp"
#include "platform/frontend_window.hpp"
#include <array>
#include <cstdint>
#include <functional>
#include <string>

namespace outrun::switch_runtime {
// Configure once while idle, using the resolved per-application user directory.
void switch_renderer_capture_directory(const std::string& directory);
// Widescreen (video settings): the PC 3D scene fills the 16:9 framebuffer with
// a 16:9 camera (Hor+), the pretransformed 2D (HUD, sprites) stays in the
// centred 4:3 rectangle.
inline bool g_widescreen=false;
// With g_widescreen: 16:9, or 21:9 / 32:9 letterboxed in the 16:9 frame (full
// width, width / aspect lines between black bars; enhancements::frame_layout).
inline enhancements::WideAspect g_wide_aspect=enhancements::WideAspect::R16x9;
inline unsigned g_render_scale_percent=100;
// Actual scene rectangle after aspect layout and render scaling, in pixels.
inline std::uint32_t g_scene_render_width{},g_scene_render_height{};
// The PC scene's GPU time of the last measured frame (timestamps), for the dynamic
// resolution of main.cpp (switch_renderer_stats would wait for a pipelined present).
inline std::uint64_t g_last_scene_gpu_ns=0;
// Runtime antialiasing (right stick click): 0 off, 1 MSAA 2x, 2 MSAA 4x,
// 3 FXAA (post-process over the PC frame). Seeded from options.ini at start.
inline unsigned g_aa_mode=0;
constexpr unsigned AaModeCount=4;
// Nonpersistent trials: 0 original/early exit, 1 Tight, 2 Console, 10/12 Quality.
inline unsigned g_fxaa_quality_preset=0;
inline float g_fxaa_quality_subpix=0.5f;
inline float g_fxaa_edge_threshold=0.125f,g_fxaa_dark_threshold=0.0312f;
inline unsigned g_post_aa_mode=0; // FXAA replacement trial: 0 off, 1 SMAA 1x Medium, 2 CMAA2 Medium
inline unsigned g_msaa_samples=0;            // options.ini antialiasing: 0, 2 or 4 (read before the renderer starts)   // 3D render resolution (options.ini), upscaled to the frame

struct SwitchRendererStats {
    std::uint64_t last_gpu_ns{};           // PC scene GPU time of the last measured frame (timestamps)
    std::uint32_t msaa_switches{},fxaa_frames{},fxaa_available{},fxaa_bloom_frames{},scene_target_switches{};
    std::uint32_t fxaa_quality_available{}; // bits 0/1: Quality 10/12; bit 2: Tight; bit 3: Console
    std::uint32_t post_aa_available{},post_aa_bytes{};
    std::uint32_t scaled_scene_frames{};   // frames whose 3D went through the render scale / antialiasing path
    std::uint32_t frames{};
    std::uint32_t unowned_frames{};
    std::uint32_t movie_frames{};
    std::uint32_t frontend_textures{};
    std::uint32_t frontend_scenes{};
    std::uint32_t frontend_draws{};
    std::uint32_t frontend_token{};
    std::uint32_t frontend_scene_width{};
    std::uint32_t frontend_scene_height{};
    std::uint32_t frontend_frames{};
    std::uint32_t frontend_scene_changes{};
    std::uint32_t frontend_animation_updates{};
    float frontend_animation_frame{};
    float frontend_animation_last_frame{};
    std::uint32_t frontend_animation_complete{};
    std::uint32_t frontend_overlay_frames{};
    std::uint32_t frontend_overlay_token{};
    std::uint32_t frontend_overlay_draws{};
    std::uint32_t frontend_instance_frames{},frontend_instances{},frontend_instance_draws{};
    std::uint32_t loading_scenes{};
    std::uint32_t loading_textures{};
    std::uint32_t loading_draws{};
    std::uint32_t loading_frames{};
    std::uint32_t loading_animation_updates{};
    float loading_animation_frame{};
    // Resident images and the frontend descriptor set (at most 256 bound at once).
    std::uint32_t resident_images{};
    std::uint32_t frontend_descriptors{};
    std::uint32_t shared_ui_scenes{},font_textures{},font_draws{},font_frames{},menu_image_draws{};
    std::uint32_t menu_icons{},menu_icon_draws{};
};

struct SwitchRenderer { void* impl{}; };
// Reject unavailable shaders/invalid settings, drain queues, then select the
// trial. This does not enable FXAA or persist options. Preset zero restores it.
bool switch_renderer_set_fxaa_quality(SwitchRenderer&,unsigned preset,float subpix,
    float edge_threshold=0.125f,float dark_threshold=0.0312f);
bool switch_renderer_set_post_aa(SwitchRenderer&,unsigned mode);
// One explicit lossless full-output capture after AA and UI. Main thread only.
bool switch_renderer_request_final_capture(SwitchRenderer&);
// Borrowed pool must outlive the renderer. Binding copies authored timing into
// the native controller pool; rendering consumes its instances, not a menu index.
bool switch_renderer_attach_frontend_sprites(SwitchRenderer& renderer,platform::FrontendSprites& sprites);
// The instance pool is drawn by the ported PC 2D renderer (428170/42D710).
void switch_renderer_set_pc_sprites(SwitchRenderer&,bool on);
// The 2D layer starts (PC 42D710): a scaled / antialiased scene is finished here so the 2D draws at full resolution.
void switch_renderer_scene_to_frame(SwitchRenderer&);
// The frontend glyphs / raw images are drawn by the PC 2D renderer (49E4B0 lists).
void switch_renderer_set_pc_text(SwitchRenderer&,bool on);

// The frontend pack, the START loading picture and the menu graphics/fonts of
// the game data (platform/retail_gpu_cache.hpp builds the START loading picture).
bool switch_renderer_initialize(SwitchRenderer& renderer,const char* frontend_path,std::string& error,
                                const std::vector<std::uint8_t>* start_loading,const char* shared_ui_path,
                                const char* font_path,const char* image_path);
// Copies this frame's real widget submissions. No synthetic labels or menu UI.
bool switch_renderer_set_frontend_glyphs(SwitchRenderer&,const std::vector<platform::FrontendGlyph>&);
bool switch_renderer_set_frontend_images(SwitchRenderer&,const std::vector<platform::FrontendListImage>&);
// Direct 429530 window icons: no allocation in the persistent PC sprite pool.
bool switch_renderer_set_frontend_icons(SwitchRenderer&,const std::vector<platform::FrontendWindowIcon>&);
bool switch_renderer_set_frontend_game_backdrop(SwitchRenderer&,bool);
const platform::FrontendFontPack* switch_renderer_frontend_fonts(const SwitchRenderer&);
bool switch_renderer_set_frontend_visible(SwitchRenderer& renderer,bool visible);
bool switch_renderer_set_movie_frame(SwitchRenderer& renderer,const std::uint8_t* rgba,
                                     unsigned width,unsigned height);
bool switch_renderer_set_start_loading_visible(SwitchRenderer& renderer,bool visible);
bool switch_renderer_set_start_loading_scene(SwitchRenderer& renderer,std::uint32_t scene);
bool switch_renderer_set_frontend_token(SwitchRenderer& renderer,std::uint32_t token);
bool switch_renderer_set_frontend_overlay(SwitchRenderer& renderer,std::uint32_t token,float frame);
// Ported PC renderer (frame renderer 449050 and below) on deko3d: the scene
// callback runs each draw into the 4:3 PC screen rectangle (960x720 centred),
// after the frame clear and before the frontend/UI command lists. The device
// is nullptr when it could not be created (switch_renderer_pc_error says why).
platform::PcSceneServices* switch_renderer_scene_services(SwitchRenderer& renderer);
bool switch_renderer_set_pc_scene(SwitchRenderer& renderer,std::function<void()> scene);
std::string switch_renderer_pc_error(const SwitchRenderer& renderer);
#if OR2_GAMEPLAY_DIAGNOSTICS
// Caller has synchronized both CPU queues before reading backend counters.
std::string switch_renderer_world_early_diagnostics(const SwitchRenderer& renderer);
#endif
// Console diagnostic: next uber pixel shader mode (Minus button).
void switch_renderer_cycle_pc_diag(SwitchRenderer& renderer);
// Development (autoplay "nospec=1"): the PC device uses only its uber shaders.
void switch_renderer_disable_pc_spec();
bool switch_renderer_draw(SwitchRenderer& renderer);
// Control/diagnostic changes occur only after both CPU queues finish the scene.
bool switch_renderer_synchronize(SwitchRenderer& renderer);
SwitchRendererStats switch_renderer_stats(const SwitchRenderer& renderer);
void switch_renderer_shutdown(SwitchRenderer& renderer);

} // namespace outrun::switch_runtime
