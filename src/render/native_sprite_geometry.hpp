#pragma once
#include <array>
#include <cstdint>

namespace outrun::render {
struct NativeSpriteVertex {
    std::array<float,4> position{}; // Screen x/y, depth and reciprocal W.
    std::uint32_t colour{};
    std::array<std::array<float,2>,4> uv{};
};
struct NativeSpriteQuadInput {
    std::array<float,16> transform{};
    std::array<std::array<float,3>,4> corners{};
    std::array<std::array<float,2>,4> uv{}; // Already in vertex/strip order.
    std::uint32_t texture_width{},texture_height{},colour{};
    float screen_scale_x{1.f},screen_scale_y{1.f};
    bool repeat_u_uses_height{};
};
// Source-authored sprite geometry, independent of any device, resource handle,
// pipeline state, shader bytecode or register array. Button-icon replacement
// and placement are explicit later producer operations, not hidden here.
std::array<NativeSpriteVertex,4> native_sprite_quad_geometry(const NativeSpriteQuadInput&);
// Complete 2..4-layer mask chain. Coordinates for mask layers are derived from
// their own transforms/crops; colour is the source bitwise intersection.
std::array<NativeSpriteVertex,4> native_masked_sprite_quad_geometry(
    const std::array<NativeSpriteQuadInput,4>& layers,unsigned count);
}
