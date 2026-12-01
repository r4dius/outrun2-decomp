#pragma once
#include <atomic>
#include <cstdint>
namespace outrun::platform {
// Persistent loaded-bank metadata. Native GPU submission is a separate stage.
inline bool g_native_course_preparation=false;
inline bool g_native_course_materials=false;
inline bool g_native_course_submission=false;
inline bool g_native_scene_submission=false; // direct semantic scene path, independent default-Off trial
inline bool g_flat_node_preparation=false; // exact flat-node construction, independent default-Off trial
inline bool g_identity_world_centres=false; // exact identity-world coordinate specialization
inline bool g_render_light_native=false; // bounded Switch directional-light render arithmetic
inline bool g_pixel_uniform_usage=false; // Switch final-module pixel uniform preparation
// Ordinary original-buffer recipe replay remains an explicit diagnostic trial.
inline bool g_prepared_original_recipes=false;
// Direct source-derived material control; live colour/pixel work remains.
inline bool g_static_material_control=false;
// Shared collector remains enabled for same-binary backend/reference trials.
inline std::atomic<bool> g_surface_batches_native{true};
inline bool g_surface_batches=false;
inline bool g_surface_batches_cpu_fast=false;
inline bool g_surface_batches_validate=false;
// Changed only after the diagnostic owner drains pending render work.
inline unsigned g_surface_min_records=4;
inline bool g_surface_index_compact=false;
inline std::atomic<bool> g_surface_index_cache{false};
inline std::atomic<std::uint64_t> g_surface_index_cache_hits{},g_surface_index_cache_checks{};
inline std::atomic<std::uint64_t> g_surface_indices_saved{};
inline std::uint64_t g_surface_batches_runs{},g_surface_batches_records{},g_surface_batches_splits{},g_surface_batches_cpu_draws_saved{},g_surface_batches_cpu_worlds_saved{},g_surface_batches_checks{};
inline std::atomic<std::uint64_t> g_surface_batches_native_runs{},g_surface_batches_reference_runs{};
// Independent measurements; queue owners drain before changing a trial.
inline bool g_race_mapping_revision_fast=false;
inline std::uint64_t g_race_mapping_revision_hits{};
inline bool g_render_opaque_sort=false;
inline bool g_render_prepared_fast=false;
inline bool g_node_matrix_reuse=false;
inline bool g_node_cull_groups=false;
inline std::uint64_t g_node_cull_groups_tested{},g_node_cull_groups_rejected{},g_node_cull_groups_nodes_saved{},g_node_cull_groups_nodes_read{};
inline bool g_ordered_material_programs=false;
inline bool g_ordered_material_validate=false;
inline bool g_object_constants_lazy=false;
inline std::uint64_t g_object_constants_requested{},g_object_constants_computed{};
inline std::uint64_t g_ordered_material_replays{},g_ordered_material_checks{},g_ordered_material_runs{},g_ordered_material_rejections{};
inline std::uint64_t g_render_prepared_dispatch_hits{},g_render_prepared_declaration_hits{},g_render_opaque_reordered{};
}
