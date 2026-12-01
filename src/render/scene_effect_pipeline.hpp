#pragma once
#include <cstdint>

namespace outrun::render {
enum class EffectVertexKind : std::uint8_t { Unsupported, World, Screen, Point, LitCloth, Position };
enum class EffectPixelProgram : std::uint8_t { Cascade, ParticleTexture, Unsupported };

struct EffectVertexInput {
    EffectVertexKind kind{};
    std::uint8_t uv_sets{};
    bool colour{};

    bool world_space() const noexcept {
        return kind==EffectVertexKind::World||kind==EffectVertexKind::LitCloth||kind==EffectVertexKind::Position;
    }
};

struct SceneEffectPipeline {
    EffectVertexInput vertex_input;
    EffectPixelProgram pixel_program{};
    bool unsupported_vertex_program{};
};
}
