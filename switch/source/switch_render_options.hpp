#pragma once
#include <atomic>
#include <cstdint>
#include <string>

namespace outrun::switch_runtime {
// This frame's scene composite can add the bloom (switch_renderer: FXAA with the default program);
// set by the renderer before the scene is recorded, read by defer_additive_composite.
inline std::atomic<bool> g_bloom_fusion_frame{false};
// Development switch (autoplay.txt "nospec=1"): every program uses the uber shaders.
inline bool g_pc_spec_disabled=false;
// Bound-state / attribute / sampler caches of SwitchD3D9Device (options.ini state_cache=0 turns them off).
#ifndef OR2_STATE_CACHE_DEFAULT
#define OR2_STATE_CACHE_DEFAULT true
#endif
inline bool g_pc_state_cache=OR2_STATE_CACHE_DEFAULT;
// GPU cost of the stencil draws (car shadow volumes: colour writes off; the
// darkening quad: colour writes on), measured with SamplesPassed reports around
// each draw and shown in the performance overlay. [0] volumes, [1] darkening.
// [2..7]: the draw groups of platform::g_pc_gpu_zone 1..6 (tire marks, particles).
struct PcStencilProbe { double ms[8]{}; std::uint64_t samples[8]{}; unsigned draws[8]{}; };
inline PcStencilProbe g_pc_stencil_probe;
// Fragment shader of the particles' 623830 draws (DrawPrimitiveUP): 0 the
// specialised uber program, 1 pc_particle_lean (full resolution), 2
// pc_particle_half (half-resolution pass with a half-resolution depth,
// composited over the scene, draw_particles_half). Console, camera in the beach
// smoke at 307 MHz: 14.7 ms (1) against 2.9 ms (2), the same image. X + Y
// cycles it on the console (overlay line PM).
inline unsigned g_pc_particle_mode=2;
// The render thread (switch_d3d9_relay.hpp) replays the draws on core 1: their
// device time goes to this counter instead of the main thread's frame profile.
inline thread_local bool g_pc_device_worker=false;
// options.ini render_thread (1 default): the D3D9 encoding on core 1 (switch_d3d9_relay.hpp).
inline bool g_render_thread=true;
// options.ini pipelined_present (1 default, with the render thread): a race frame's
// end, submit and present run on the render thread behind the scene's packets, and
// the main thread starts the next frame at once (switch_renderer.cpp).
inline bool g_pipelined_present=true;
// options.ini render_worker (0 default, development): the PC renderer traversal on core 2
// (platform/render_worker.hpp), in front of the render thread.
inline bool g_render_worker=false;
// options.ini gpu_phases=1 (development): GPU timestamps at every frame phase (live log). Off by
// default: the 11-02 console test made even the menus crawl with them on.
inline bool g_gpu_phases=false;
inline bool g_pc_ffp_early=true;
inline bool g_pc_ffp_hot=false; // Startup selects the guarded native-measured fast path.
inline bool g_pc_ui_identity_skip=true; // Proved zero-alpha UP draws; false retains all original draws.
inline bool g_pc_dead_uniforms=true; // Skip data not read by the final specialized shaders.
inline std::string g_texture_dump_dir; // Development (switch_flags dump_textures): 512x256 file textures' first level written there
inline bool g_trace_untextured_2d=false; // Development (switch_flags untextured_2d): 2D quads not at the origin drawn without their texture
inline bool g_pc_pixel_alpha_early=false; // Additional programmable-alpha trial, Off by default.
#if OR2_GAMEPLAY_DIAGNOSTICS
inline bool g_pc_sky_alpha_only=false; // Sampled alpha-only sky trial, Off by default.
inline bool g_pc_world_early=false; // Read-only depth fragment companion, Off by default.
#endif
inline bool g_glow_fused_capture=true;
inline std::atomic<std::uint64_t> g_pc_device_worker_ticks{0};
}
