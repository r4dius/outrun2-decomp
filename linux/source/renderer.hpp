#include "enhancements/fsr_types.hpp"
#pragma once
#include "platform/vehicle_visual.hpp"
#include "platform/mesh_preview_pack.hpp"
#include "platform/frontend_sprites.hpp"
#include "platform/frontend_text.hpp"
#include "platform/frontend_images.hpp"
#include "platform/frontend_window.hpp"
#include <array>
namespace outrun::render { class VulkanD3D9Device; }
#include <cstdint>
#include <functional>
#include <string>
namespace outrun::platform { class PcD3D9Device; }

namespace outrun::linux_runtime {
// The PC's 640x480 raster, presented centred 4:3 unless 16:9 is chosen.
// 16:9 (Options > Settings, OpenGL backend): the 3D scene full width, the 2D layer 4:3.
inline bool g_widescreen=false;
struct LinuxRenderer;
bool linux_renderer_frame_generation_available(const LinuxRenderer&);
// DLSS Frame Generation: the largest factor, 0 for none (a screen under 120 Hz: none).
unsigned linux_renderer_dlss_generation_max(const LinuxRenderer&);
bool linux_renderer_fsr_available(const LinuxRenderer&);
std::vector<enhancements::FsrVersion> linux_renderer_fsr_versions(const LinuxRenderer&);
bool linux_renderer_set_fsr(LinuxRenderer&,const enhancements::FsrSettings&);


struct LinuxRendererStats {
    std::uint64_t presentations{},generated_frames{};
    std::uint64_t last_gpu_ns{};           // PC scene GPU time of the last measured frame (timestamps)
    std::uint64_t last_record_ns{},last_present_ns{}; // CPU wall times; may include waits inside the driver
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
    // Resident images and the frontend descriptor set.
    std::uint32_t resident_images{};
    std::uint32_t frontend_descriptors{};
    std::uint32_t shared_ui_scenes{},font_textures{},font_draws{},font_frames{},menu_image_draws{};
    std::uint32_t menu_icons{},menu_icon_draws{};
};

struct LinuxRenderer { void* impl{}; };
// Options > Settings enhancement rows (OpenGL backend): the 3D resolution (back
// buffer pixels), 16:9 and the antialiasing (MSAA 1 / 2 / 4 samples, or FXAA),
// applied before the next frame.
void linux_renderer_set_video(LinuxRenderer&,unsigned width,unsigned height,bool widescreen,unsigned msaa,bool fxaa);
// The 2D layer starts (PC 42D710): the 3D scene's MSAA resolve or FXAA.
void linux_renderer_scene_to_frame(LinuxRenderer&);
// Borrowed pool must outlive the renderer. Binding copies authored timing into
// the native controller pool; rendering consumes its instances, not a menu index.
bool linux_renderer_attach_frontend_sprites(LinuxRenderer& renderer,platform::FrontendSprites& sprites);
// The instance pool is drawn by the ported PC 2D renderer (428170/42D710).
void linux_renderer_set_pc_sprites(LinuxRenderer&,bool on);
// The 2D layer starts (PC 42D710): a scaled / antialiased scene is finished here so the 2D draws at full resolution.
// The frontend glyphs / raw images are drawn by the PC 2D renderer (49E4B0 lists).
void linux_renderer_set_pc_text(LinuxRenderer&,bool on);

// The frontend pack, the START loading picture and the menu graphics/fonts of
// the game data (platform/retail_gpu_cache.hpp builds the START loading picture).
bool linux_renderer_initialize(LinuxRenderer& renderer,const char* frontend_path,std::string& error,
                         const std::vector<std::uint8_t>* start_loading,const char* shared_ui_path,
                         const char* font_path,const char* image_path);
// Copies this frame's real widget submissions. No synthetic labels or menu UI.
bool linux_renderer_set_frontend_glyphs(LinuxRenderer&,const std::vector<platform::FrontendGlyph>&);
bool linux_renderer_set_frontend_images(LinuxRenderer&,const std::vector<platform::FrontendListImage>&);
// Direct 429530 window icons: no allocation in the persistent PC sprite pool.
bool linux_renderer_set_frontend_icons(LinuxRenderer&,const std::vector<platform::FrontendWindowIcon>&);
bool linux_renderer_set_frontend_game_backdrop(LinuxRenderer&,bool);
const platform::FrontendFontPack* linux_renderer_frontend_fonts(const LinuxRenderer&);
bool linux_renderer_set_frontend_visible(LinuxRenderer& renderer,bool visible);
bool linux_renderer_set_movie_frame(LinuxRenderer& renderer,const std::uint8_t* rgba,
                                     unsigned width,unsigned height);
bool linux_renderer_set_start_loading_visible(LinuxRenderer& renderer,bool visible);
bool linux_renderer_set_start_loading_scene(LinuxRenderer& renderer,std::uint32_t scene);
bool linux_renderer_set_frontend_token(LinuxRenderer& renderer,std::uint32_t token);
bool linux_renderer_set_frontend_overlay(LinuxRenderer& renderer,std::uint32_t token,float frame);
// Ported PC renderer (frame renderer 449050 and below) on the CPU device: the scene
// callback runs each draw into the 4:3 PC screen rectangle (960x720 centred),
// after the frame clear and before the frontend/UI command lists. The device
// is nullptr when it could not be created (linux_renderer_pc_error says why).
platform::PcD3D9Device* linux_renderer_pc_device(LinuxRenderer& renderer);
// The Vulkan device itself (not the render-thread relay the game draws with), for its own queries.
render::VulkanD3D9Device* linux_renderer_api_device(LinuxRenderer& renderer);
// The scene camera for temporal upscaling, in packet order when the render thread records a scene.
void linux_renderer_set_fsr_camera(LinuxRenderer&,float near_z,float far_z,float fov,bool cut);
bool linux_renderer_set_pc_scene(LinuxRenderer& renderer,std::function<void()> scene);
std::string linux_renderer_pc_error(const LinuxRenderer& renderer);
bool linux_renderer_draw(LinuxRenderer& renderer);
LinuxRendererStats linux_renderer_stats(const LinuxRenderer& renderer);
void linux_renderer_shutdown(LinuxRenderer& renderer);

} // namespace outrun::linux_runtime
