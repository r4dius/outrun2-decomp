#pragma once
#include <atomic>

namespace outrun::platform {
// Exact loading changes and optional visual/scheduling comparisons. Controls
// are applied between frames after the render queues have been drained.
inline bool g_pmt_bounds_sliced=false; // peak-cost experiment, measured separately from total CPU work
inline float g_vehicle_detail_distance=0.f; // zero retains the selected vehicle-LOD setting
// A backend may fold the bloom composite into its scene composite pass (pc_d3d9.hpp
// defer_additive_composite; the Switch's FXAA). "diag bloom-fusion off" keeps the original pass.
inline std::atomic<bool> g_bloom_fusion_allowed{true};
// A backend may capture the High/Very High sky glow in one pass (pc_d3d9.hpp stretch_rect_twice,
// the Switch's glow capture shader). Off: its Switch result shows a blue wash at High (cause not
// found yet); "diag bloom-one-pass on" selects it again for that investigation.
inline std::atomic<bool> g_glow_one_pass_allowed{false};
// Switch occlusion queries issued again before their answer (the sun's, every frame): answered from the
// newest issue the GPU has written (on) or only from the latest issue, as before 2026-11-22 (off).
// "diag query-newest on/off", the diagnostic menu's QUERY ANSWERS row.
inline std::atomic<bool> g_query_newest_answer{true};
inline unsigned g_reflection_face_budget=0; // zero retains the selected update rate
// Read by the relay worker; 0 original policy, 1 bounded spin, 2 immediate sleep.
inline std::atomic<unsigned> g_relay_idle_policy{0};
inline bool g_relay_coalesce_clear=false;
inline bool g_fxaa_early_exit=false;
inline bool g_glare_target_reuse=true; // share the unused direct bright-pass scratch owner
inline bool g_pixel_block_index=true; // exact FIFO lookup; independent reference control
inline std::atomic<bool> g_loading_trace{false};
inline std::atomic<bool> g_inflate_reuse{false};
}
