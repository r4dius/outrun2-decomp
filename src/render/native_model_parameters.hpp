#pragma once
#include "render/typed_renderer.hpp"

namespace outrun::render {
enum class NativeColourEncoding {PcProduct,ArcadeTable};
struct NativeModelColourPolicy {
    float alpha_scale{1.f},packed_byte_scale{1.f/255.f};
    bool ambient_pass{},override_diffuse_alpha{};float diffuse_alpha{};
    NativeColourEncoding encoding{NativeColourEncoding::PcProduct};
    typed::Vector lighting_scale{};
    typed::ColourRecord::LightColours light_colours{};
};
// Evaluate named per-instance inputs once for an effective world transform.
// Singular inverses preserve the explicit source carry, matching game math.
typed::TransformRecord native_model_transform_parameters(const typed::PassBlock&,const typed::Matrix& world,
    typed::Matrix& inverse_carry,bool* invertible=nullptr);
typed::TransformRecord native_model_transform_from_inverse(const typed::PassBlock&,const typed::Matrix& world,
    const typed::Matrix& inverse_world);
// Material/environment products belong to a cached colour row, not a per-draw
// register upload. The caller owns the source carry and cache invalidation key.
typed::ColourRecord native_model_colour_parameters(const typed::MaterialDesc&,const typed::PassBlock&,
    const NativeModelColourPolicy&,typed::Vector& specular_carry);
typed::Vector native_model_packed_colour(std::uint32_t,NativeColourEncoding,float pc_byte_scale);
std::uint8_t native_model_alpha_reference(const typed::MaterialDesc&,float reflection_alpha);
}
