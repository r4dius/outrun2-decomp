#pragma once
#include "render/scene_raster_state.hpp"

namespace outrun::render {
struct EffectSampling {
    typed::Address u{},v{};
    typed::Filter magnification{},minimum{};
    typed::MipFilter mip{};

    typed::SamplerDesc material_sampler() const noexcept {
        typed::SamplerDesc result;
        result.u=result.w=u;
        result.v=v;
        result.magnification=magnification;
        result.minimum=minimum;
        result.mip=mip;
        return result;
    }
};

struct SceneTextureSampler {
    RasterChoice<typed::Address> u{typed::Address::Repeat},v{typed::Address::Repeat},w{typed::Address::Repeat};
    RasterChoice<typed::Filter> magnification{typed::Filter::Point,1u},minimum{typed::Filter::Point,1u};
    RasterChoice<typed::MipFilter> mip{typed::MipFilter::None,0u};
    std::uint32_t border_colour{},first_mip{},max_anisotropy{1u},srgb{},element_index{},displacement_offset{};
    float lod_bias{};

    std::optional<EffectSampling> effect_sampling() const noexcept {
        const auto address_u=u.value(),address_v=v.value();
        if(!address_u||!address_v)return std::nullopt;
        return EffectSampling{*address_u,*address_v,*magnification.value(),*minimum.value(),*mip.value()};
    }
};

struct TextureStageOperation {
    std::uint32_t function{1u},first{2u},second{1u},third{};
};

struct SceneTextureStage {
    TextureStageOperation colour,alpha;
    std::uint32_t result{},coordinates{},transform{},constant{};
};

struct SceneTextureState {
    SceneTextureState() {
        stages[0].colour.function=stages[0].alpha.function=4u;
        for(unsigned slot=0;slot<stages.size();++slot)stages[slot].coordinates=slot;
    }
    std::array<SceneTextureSampler,16> samplers;
    std::array<SceneTextureStage,8> stages;
    // Legacy scripts still address the loaded texture records by token.
    // The producer resolves that token to a native binding when it submits.
    std::array<std::uint32_t,16> texture_tokens{};
    bool retain_texture_tokens{};
};

inline SceneTextureState& scene_texture_state() {
    static thread_local SceneTextureState state;
    return state;
}
}
