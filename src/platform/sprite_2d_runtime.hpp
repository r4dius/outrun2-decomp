#pragma once
// Native owner of the PC 2D sprite renderer (pc_sprite_2d.hpp) for the
// frontend and the race: the 2D queue state, the sprite banks and the two
// frame-renderer entries that use it:
//   display 428170   the SPRANI instance pool of event 398 (the runtime's
//                    FrontendSprites, event_function36.frontend_sprites);
//   leaf 42D710      the queue flush (0, 0x15) at the end of 449050.
// Sprite banks: when an instance of a bank is first drawn, its SPRANI
// animation (755860[bank-0x20] path) is relocated as 429AC0/429B00 do and
// its XST sprite file is loaded on the renderer's device. The XST is the
// English file the PC resource table 639CB8[bank] names, read from the
// retail tree: a resource-system boundary, not a transliteration of the
// asynchronous loader. A bank whose
// files are missing is reported and its instances are counted, not drawn.
#include "platform/pc_scene_services.hpp"
#include "platform/pc_sprite_2d.hpp"
#include "platform/frontend_text.hpp"
#include "platform/frontend_list.hpp"
#include "platform/frontend_window.hpp"
#include "enhancements/performance_overlay.hpp"
#include "platform/retail_asset_store.hpp"
#include <memory>
#include <vector>
#include <map>
#include <string>
namespace outrun::platform {
struct NativeRuntimeContext;
class PcSceneRenderer;
struct NativeSprite2d {
    PcSprite2dState state;
    enhancements::PerformanceOverlayGeometry performance_overlay;
    enhancements::PerformanceOverlayGeometry debug_overlay;
    enhancements::PerformanceOverlayGeometry online_overlay;   // online_extras' chat and notices
    std::map<std::uint32_t,std::string> bank_status;       // bank -> "loaded ..." or why not
    std::vector<std::shared_ptr<RetailBackgroundRead>> prefetch_reads;   // race-end 2D bank files read during the race
    bool race_end_prefetched{};
    bool arcade_headlight_loaded{};
    std::uint32_t arcade_headlight_texture{};
    std::uint32_t displays{},flushes{},last_flush_draws{},frames_drawn{},inits_398{},controls_398{},last_init_mode{};
    std::string last_error;
    // The frontend UI's text glyphs (42C860 -> 42CFE0) and raw images (42D280 /
    // 42D300) of the current frame, queued at the event-405 display 49E4B0.
    std::vector<FrontendGlyph> glyphs;
    std::vector<FrontendListImage> images;
    std::vector<FrontendWindowIcon> icons;                   // 429530 immediate scene draws
    std::uint32_t ui_displays{},ui_glyphs{},ui_images{},ui_icons{};
    // The open movie (the PC's Bink [95AF18]): the host's decoded frame (RGBA rows, null while
    // no movie is open) and its texture [8A8C04] on the renderer's device, A8R8G8B8 at the
    // frame size (the PC's 640x480 textures hold its 640x480 movies: u = v = 1).
    const std::uint8_t* movie_rgba{};
    std::uint32_t movie_width{},movie_height{};
    std::uint64_t movie_frame{},movie_uploaded{~0ull};
    std::uint32_t movie_texture{},movie_surface{},movie_texture_width{},movie_texture_height{};
    std::uint32_t movie_draws{},movie_uploads{},movie_failures{};
};
NativeSprite2d& native_sprite2d(NativeRuntimeContext&);
// The original arcade light pattern, owned by the sprite runtime's device.
std::uint32_t native_sprite2d_arcade_headlight(NativeRuntimeContext&,PcSceneServices&);
// 755860[bank-0x20]: the SPRANI animation path of a pool bank (null outside 0x20..0x4A).
const char* native_sprite2d_ani_path(std::uint32_t bank);
// Loads a sprite bank (SPRANI animation / XST) on `device` if it is not yet.
void native_sprite2d_ensure_bank(NativeRuntimeContext&,PcSceneServices& device,std::uint32_t bank);
// Port (R101): the frontend's fixed 2D banks read and made ahead from the game host's first frames (each frame, cheap once done)
void native_sprite2d_boot_prefetch(NativeRuntimeContext&);
// Stop and join the shared sprite-prefetch worker on the game thread.
// It can be started again by a later host session.
void native_sprite2d_shutdown_prefetch();
// Port setting (language changed while running): every loaded bank is released and
// reloads on its next use from the XST column of the new language [7D2698].
void native_sprite2d_reload_language(NativeRuntimeContext&,PcSceneServices& device);
// 639CB8[bank]: the English XST of a 2D bank, nullptr when the bank has none.
const char* native_sprite2d_xst_path(std::uint32_t bank);
// Event 398 SPRANI: init 427E30 (the pool allocations are cleared,
// race_hud.hpp sprani_init_427e30, whenever the event is set up) and, in
// GAME (mode 16), control 427F70 (the pool tick with the 427F70 clock);
// outside GAME the frontend owner's pool tick (event 405) runs the pool.
// False for other callbacks.
bool native_sprite2d_event(NativeRuntimeContext&,std::uint32_t callback);
// The frontend UI draw lists of this frame (empty when the UI is not shown).
// In-race text (GAD_PUB 42CCC0 glyphs): their 42CFE0 records into the 2D queue.
void native_sprite2d_glyph_records(NativeRuntimeContext&,PcSceneServices&,const std::vector<FrontendGlyph>&);
void native_sprite2d_set_frontend(NativeRuntimeContext&,const std::vector<FrontendGlyph>&,const std::vector<FrontendListImage>&,
                                  const std::vector<FrontendWindowIcon>&);
// The host's movie frame for 414A40 (rgba null: no movie open, 414A40 draws nothing); `frame`
// changes with each decoded frame. The pointer must stay valid until the next frame is drawn.
void native_sprite2d_set_movie(NativeRuntimeContext&,const std::uint8_t* rgba,std::uint32_t width,std::uint32_t height,std::uint64_t frame);
// Frame renderer displays 428170 (pool), 49E4B0 (frontend UI lists) and 414A40 (the movie
// quad, event 0x196): false for other callbacks.
bool native_sprite2d_display(NativeRuntimeContext&,PcSceneRenderer&,std::uint32_t callback);
// Frame renderer leaf 42D710(0, arg): false for other leaves.
bool native_sprite2d_leaf(NativeRuntimeContext&,PcSceneRenderer&,std::uint32_t pc,std::uint32_t arg);
std::string native_sprite2d_status(const NativeRuntimeContext&);
}
