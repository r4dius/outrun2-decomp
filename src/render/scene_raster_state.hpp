#pragma once
#include "render/typed_renderer.hpp"
#include <optional>

namespace outrun::render {
// Preserve an unrecognized authored value until validation can reject it
// or the original game code restores the previous value.
template<class Choice>
class RasterChoice {
public:
    explicit constexpr RasterChoice(Choice value) : value_(value),word_(std::uint32_t(value)+1u) {}
    constexpr RasterChoice(Choice value,std::uint32_t word) : value_(value),word_(word) {}
    std::optional<Choice> value() const noexcept {
        return invalid_ ? std::nullopt : std::optional<Choice>{value_};
    }
    std::uint32_t encoded() const noexcept {
        return word_;
    }
    void decode(std::uint32_t word) noexcept {
        decode(word,word>=1u&&word<=8u?std::optional<Choice>{Choice(word-1u)}:std::nullopt);
    }
    void decode(std::uint32_t word,std::optional<Choice> value) noexcept {
        word_=word;
        invalid_=!value;
        if(value)value_=*value;
    }
private:
    Choice value_;
    bool invalid_{};
    std::uint32_t word_;
};

struct SceneStencilFace {
    RasterChoice<typed::Compare> comparison{typed::Compare::Always};
    RasterChoice<typed::StencilOperation> fail{typed::StencilOperation::Keep};
    RasterChoice<typed::StencilOperation> depth_fail{typed::StencilOperation::Keep};
    RasterChoice<typed::StencilOperation> pass{typed::StencilOperation::Keep};

    std::optional<typed::StencilFace> validated() const noexcept {
        const auto compare=comparison.value();
        const auto f=fail.value(),d=depth_fail.value(),p=pass.value();
        if(!compare||!f||!d||!p)return std::nullopt;
        return typed::StencilFace{*compare,*f,*d,*p};
    }
};

struct EffectRasterState {
    std::uint32_t lighting{1u},specular{},point_scale{};
    std::uint32_t tint{~0u},ambient{};
    std::uint32_t colour_vertex{1u},local_viewer{1u},normalize_normals{};
    std::array<std::uint32_t,4> colour_sources{1u,2u,0u,0u};
    float point_size{},point_minimum{},point_maximum{};
    std::array<float,3> point_attenuation{};
};

struct SceneRasterState {
    SceneRasterState() {
        // Counter-clockwise overrides are unset until explicitly authored.
        back.comparison.decode(0);
        back.fail.decode(0);
        back.depth_fail.decode(0);
        back.pass.decode(0);
    }

    std::uint32_t depth_test{1u},depth_write{1u};
    RasterChoice<typed::Compare> depth_comparison{typed::Compare::LessEqual};
    std::uint32_t alpha_test{},alpha_reference{};
    RasterChoice<typed::Compare> alpha_comparison{typed::Compare::Always};
    std::uint32_t stencil_test{},separate_stencil_faces{},stencil_reference{};
    std::uint32_t stencil_read_mask{~0u},stencil_write_mask{~0u};
    SceneStencilFace front,back;
    std::uint32_t fog_enabled{};
    std::uint32_t blend_enabled{},separate_alpha_blend{},scissor_enabled{},colour_write{15u};
    RasterChoice<typed::BlendFactor> source_blend{typed::BlendFactor::One,2u};
    RasterChoice<typed::BlendFactor> destination_blend{typed::BlendFactor::Zero,1u};
    RasterChoice<typed::BlendOperation> blend_operation{typed::BlendOperation::Add};
    RasterChoice<typed::Cull> cull{typed::Cull::CounterClockwise};
    // Sprite and shadow scopes save these authored modes even though their
    // native programs pick the raster mode at submission.
    std::uint32_t fill_mode{3u},shade_mode{2u},blend_constant{~0u};
    EffectRasterState effects;
};

inline SceneRasterState& scene_raster_state() {
    static thread_local SceneRasterState state;
    return state;
}
}
