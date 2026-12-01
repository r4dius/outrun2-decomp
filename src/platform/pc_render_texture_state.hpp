#pragma once
#include "platform/pc_scene_services.hpp"
#include "platform/pc_render_selectors.hpp"
#include "render/scene_texture_state.hpp"
#include "render/typed_policy.hpp"
#include <utility>

namespace outrun::platform {
inline void pc_add_texture_reference(PcSceneServices& d,std::uint32_t token) {
    if(render::typed::NativeTextureTokens::contains(token))render::typed::backend().texture_tokens.add_ref(token);
    else d.add_ref(token);
}

inline void pc_release_texture_reference(PcSceneServices& d,std::uint32_t token) {
    if(render::typed::NativeTextureTokens::contains(token))render::typed::backend().texture_tokens.release(token);
    else d.release(token);
}

inline void pc_release_bound_texture_reference(PcSceneServices& d,std::uint32_t token) {
    if(render::typed::NativeTextureTokens::contains(token))render::typed::backend().texture_tokens.release(token);
    else d.release_bound_texture_token(token);
}

inline bool pc_owns_texture_binding(const render::SceneTextureState& state,std::uint32_t token) {
    return token&&(state.retain_texture_tokens||render::typed::NativeTextureTokens::contains(token));
}

inline std::uint32_t pc_get_texture(PcSceneServices& d,std::uint32_t slot) {
    if constexpr(render::typed::native_renderer_required){
        const auto& textures=render::scene_texture_state().texture_tokens;
        if(slot>=textures.size())return 0;
        const auto token=textures[slot];
        if(token)pc_add_texture_reference(d,token);
        return token;
    }else return d.get_texture(slot);
}

inline void pc_set_texture(PcSceneServices& d,std::uint32_t slot,std::uint32_t token) {
    if constexpr(render::typed::native_renderer_required){
        auto& state=render::scene_texture_state();
        if(slot>=state.texture_tokens.size())return;
        auto& binding=state.texture_tokens[slot];
        token=pc_texture_redirect(token);
        if(binding==token)return;
        if(pc_owns_texture_binding(state,token))pc_add_texture_reference(d,token);
        const auto previous=std::exchange(binding,token);
        if(pc_owns_texture_binding(state,previous))pc_release_bound_texture_reference(d,previous);
    }else d.set_texture(slot,token);
}

inline void pc_clear_texture_bindings(PcSceneServices& device) {
    auto& state=render::scene_texture_state();
    for(auto& token:state.texture_tokens){
        const auto previous=std::exchange(token,0u);
        if(pc_owns_texture_binding(state,previous))pc_release_bound_texture_reference(device,previous);
    }
}

inline std::uint32_t* pc_texture_stage_word(render::SceneTextureStage& stage,std::uint32_t key) {
    switch(key){
    case 1u:return &stage.colour.function;
    case 2u:return &stage.colour.first;
    case 3u:return &stage.colour.second;
    case 4u:return &stage.alpha.function;
    case 5u:return &stage.alpha.first;
    case 6u:return &stage.alpha.second;
    case 11u:return &stage.coordinates;
    case 24u:return &stage.transform;
    case 26u:return &stage.colour.third;
    case 27u:return &stage.alpha.third;
    case 28u:return &stage.result;
    case 32u:return &stage.constant;
    default:return nullptr;
    }
}

inline std::uint32_t pc_get_texture_stage_state(PcSceneServices& d,std::uint32_t slot,std::uint32_t key) {
    if constexpr(render::typed::native_renderer_required){
        auto& stages=render::scene_texture_state().stages;
        if(slot<stages.size())
            if(const auto* value=pc_texture_stage_word(stages[slot],key))return *value;
        return 0;
    }else return d.get_texture_stage_state(slot,key);
}

inline bool pc_set_native_texture_stage_state(std::uint32_t slot,std::uint32_t key,std::uint32_t value) {
    auto& stages=render::scene_texture_state().stages;
    if(slot>=stages.size())return false;
    if(auto* word=pc_texture_stage_word(stages[slot],key)){*word=value;return true;}
    return false;
}

inline void pc_set_texture_stage_state(PcSceneServices& d,std::uint32_t slot,std::uint32_t key,std::uint32_t value) {
    if constexpr(render::typed::native_renderer_required)(void)pc_set_native_texture_stage_state(slot,key,value);
    else d.set_texture_stage_state(slot,key,value);
}

inline std::optional<render::typed::Address> pc_decode_sampler_address(std::uint32_t value) {
    if(value>=1u&&value<=5u)return render::typed::Address(value-1u);
    return std::nullopt;
}

inline render::typed::Filter pc_decode_sampler_filter(std::uint32_t value) {
    return value>=2u?render::typed::Filter::Linear:render::typed::Filter::Point;
}

inline render::typed::MipFilter pc_decode_sampler_mip(std::uint32_t value) {
    using Mip=render::typed::MipFilter;
    return value==0u?Mip::None:value==1u?Mip::Point:Mip::Linear;
}

inline std::optional<std::uint32_t> pc_native_sampler_word(const render::SceneTextureSampler& s,std::uint32_t key) {
    using namespace d3d9;
    switch(key){
    case SAMP_ADDRESSU:return s.u.encoded();
    case SAMP_ADDRESSV:return s.v.encoded();
    case SAMP_ADDRESSW:return s.w.encoded();
    case SAMP_BORDERCOLOR:return s.border_colour;
    case SAMP_MAGFILTER:return s.magnification.encoded();
    case SAMP_MINFILTER:return s.minimum.encoded();
    case SAMP_MIPFILTER:return s.mip.encoded();
    case SAMP_MIPMAPLODBIAS:return u(s.lod_bias);
    case SAMP_MAXMIPLEVEL:return s.first_mip;
    case SAMP_MAXANISOTROPY:return s.max_anisotropy;
    case 11u:return s.srgb;
    case 12u:return s.element_index;
    case 13u:return s.displacement_offset;
    default:return std::nullopt;
    }
}

inline std::uint32_t pc_get_sampler_state(PcSceneServices& d,std::uint32_t slot,std::uint32_t key) {
    if constexpr(render::typed::native_renderer_required){
        const auto& samplers=render::scene_texture_state().samplers;
        if(slot<samplers.size())
            if(const auto value=pc_native_sampler_word(samplers[slot],key))return *value;
        return 0;
    }else return d.get_sampler_state(slot,key);
}

inline bool pc_set_native_sampler_state(std::uint32_t slot,std::uint32_t key,std::uint32_t value) {
    auto& samplers=render::scene_texture_state().samplers;
    if(slot>=samplers.size())return false;
    auto& s=samplers[slot];
    using namespace d3d9;
    switch(key){
    case SAMP_ADDRESSU:s.u.decode(value,pc_decode_sampler_address(value));return true;
    case SAMP_ADDRESSV:s.v.decode(value,pc_decode_sampler_address(value));return true;
    case SAMP_ADDRESSW:s.w.decode(value,pc_decode_sampler_address(value));return true;
    case SAMP_BORDERCOLOR:s.border_colour=value;return true;
    case SAMP_MAGFILTER:s.magnification.decode(value,pc_decode_sampler_filter(value));return true;
    case SAMP_MINFILTER:s.minimum.decode(value,pc_decode_sampler_filter(value));return true;
    case SAMP_MIPFILTER:s.mip.decode(value,pc_decode_sampler_mip(value));return true;
    case SAMP_MIPMAPLODBIAS:std::memcpy(&s.lod_bias,&value,sizeof(value));return true;
    case SAMP_MAXMIPLEVEL:s.first_mip=value;return true;
    case SAMP_MAXANISOTROPY:s.max_anisotropy=value;return true;
    case 11u:s.srgb=value;return true;
    case 12u:s.element_index=value;return true;
    case 13u:s.displacement_offset=value;return true;
    default:return false;
    }
}

inline void pc_set_sampler_state(PcSceneServices& d,std::uint32_t slot,std::uint32_t key,std::uint32_t value) {
    if constexpr(render::typed::native_renderer_required)(void)pc_set_native_sampler_state(slot,key,value);
    else d.set_sampler_state(slot,key,value);
}
}
