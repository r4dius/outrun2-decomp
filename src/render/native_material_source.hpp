#pragma once
#include "render/native_mesh_source.hpp"
#include "render/typed_renderer.hpp"
#include <optional>
#include <string>

namespace outrun::render {
struct NativeMaterialTexture {
    typed::TextureHandle texture;std::uint32_t width{},height{},faces{1u};
    bool water_material_only{};
    bool normalized_alpha{};
#if OR2_GAMEPLAY_DIAGNOSTICS
    std::optional<std::uint8_t> diagnostic_alpha_floor{};
#endif
};
// The small authoring tables are imported from the game's resolved executable
// data once. They are asset-format metadata, never queried from a GPU device.
struct NativeMaterialTables {
    std::array<std::uint32_t,16> blend_factors{};
    std::array<std::uint32_t,8> blend_operations{};
    std::array<std::uint32_t,32> layer_modes{};
    float depth_bias_unit{};
};
struct NativeMaterialTail {
    std::array<typed::AuthoredLayerInstruction,9> instructions{};
    std::uint8_t colour_count{},alpha_count{};
};
enum class NativeNearView : std::uint8_t { None, Body, Glass };
struct NativeMaterialPolicy {
    NativeMaterialTables tables;
    // Authored selects the group's initial function. A later game request can
    // supply its explicit source kind, including linked kind 1 and table kinds.
    bool override_vertex_kind{};std::uint32_t vertex_kind{};
    // Effective group type when the game constructed this object's shaders.
    std::optional<std::uint32_t> shader_group_type;
    bool pc_car_lighting{},double_side_fix{},xbox_lighting{},extended_precision{},glow{};
    bool arcade_light_range{true};   // LIGHTING Arcade: arcade materials restore the light range (PC clips it at 1)
    bool combiner_alpha_test{};
    bool reflection_sky{};
    NativeNearView near_view{};
    std::uint32_t resource{};
    bool course_geometry_fixes{};float facade_depth_bias{8.f/16777215.f};
    typed::RasterDesc raster;
    std::array<NativeMaterialTail,2> tail;
    typed::TextureHandle fourth_texture,normal_cube;
    typed::SamplerDesc fourth_sampler;
    typed::Vector reflection_colour{};
    std::uint8_t anisotropy{1u};bool anisotropic_min{},anisotropic_mag{};
    std::uint8_t omitted_combiner_slots{};
};
// Vertex input depends on the authored group and its object shader override.
// The pass and texture policy are resolved independently during material publication.
typed::VertexLayout native_model_vertex_layout(const NativeMeshSource&,std::uint32_t object,
    std::uint32_t group,bool override_kind,std::uint32_t kind,
    std::optional<std::uint32_t> shader_group_type={});
// Compile one (object, group, material, pass-context) at asset preparation time.
// All source data are immutable; texture identities are resolved native owners.
// On rejection output stays unchanged. No shader blobs, device calls, register
// arrays or mutable legacy renderer state are accepted or produced.
bool native_model_material(const NativeMeshSource&,std::uint32_t object,std::uint32_t group,
    std::uint32_t material,typed::View<NativeMaterialTexture>,const NativeMaterialPolicy&,
    typed::MaterialDesc& output,std::string& error)noexcept;
}
