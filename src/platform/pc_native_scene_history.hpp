#pragma once
// Direct material history. These pure transitions do not call the compatibility
// material VM, setters, state images or a device. Immutable values are compiled
// once; only source-defined conditional carries are evaluated during submission.
#include "platform/pc_native_submission.hpp"
#include "platform/pc_d3d9_state.hpp"
#include <cstring>

namespace outrun::platform {
inline constexpr std::uint32_t PcSceneNone=~0u,PcSceneUnknown=~1u;

// Load-time layer compiler. Preserve source policy bits separately from the
// normalized sampler values (mirror-once is represented as mirror).
inline native_course_api::SceneLayer pc_scene_compile_layer(const pmt_records::PmtLayer& source,
        bool clamp_lake_v=false)noexcept{
    using namespace native_course_api;
    SceneLayer result;result.texture_slot=source.texture;
    result.source_flags=clamp_lake_v?(source.flags&~0xe000u)|0x6000u:source.flags;
    const auto flags=result.source_flags;
    result.texcoord_kind=flags&0x3ffu;result.matrix_kind=flags&0xf0000000u;
    auto& s=result.sampler;s.address_u=(flags>>10)&7u;s.address_v=(flags>>13)&7u;
    if(s.address_u==5u)s.address_u=2u;if(s.address_v==5u)s.address_v=2u;
    s.lod_bias_word=source.lod_bias;
    result.filter_kind=(flags>>16)&7u;result.mip_filter_kind=(flags>>19)&3u;
    if(result.mip_filter_kind>2u)result.mip_filter_kind=1u;
    result.sampler_write_mask=AddressU|AddressV|MagFilter|MinFilter|MipFilter|LodBias;
    std::memcpy(&result.bump_matrix,&source.bump_matrix,4);
    return result;
}

inline native_course_api::SceneSampler pc_scene_sampler_import(const std::array<std::uint32_t,14>& s)noexcept{
    return {s[1],s[2],s[3],s[4],s[5],s[6],s[7],s[8],s[9],s[10],s[11],s[12],s[13],s[0]};
}
inline std::array<std::uint32_t,14> pc_scene_sampler_export(const native_course_api::SceneSampler& s)noexcept{
    return {s.reserved_word,s.address_u,s.address_v,s.address_w,s.border_rgba,
        s.mag_filter,s.min_filter,s.mip_filter,s.lod_bias_word,s.max_mip_level,
        s.max_anisotropy,s.srgb,s.element_index,s.displacement_offset};
}
inline void pc_scene_material_raster(native_course_api::SceneHistory& h,
        const native_course_api::SceneMaterial& m,const native_course_api::SceneInputs& inputs,
        bool mirrored)noexcept{
    const auto changed=h.material_flags^m.source_flags;
    auto& r=h.raster;
    if(changed&1u)r.specular_enable=m.source_flags&1u;
    if(changed&2u)r.cull_mode=(m.source_flags&2u)?d3d9::CULL_NONE:(mirrored?d3d9::CULL_CCW:d3d9::CULL_CW);
    if(changed&8u)r.base_depth_bias_word=(m.source_flags&8u)?m.enabled_depth_bias_word:0u;
    if(changed&16u)r.fog_enable=(m.source_flags&16u)?0u:h.saved_fog_enable;
    if(changed&0xf00u)r.source_blend=m.source_blend;
    if(changed&0xf000u)r.destination_blend=m.destination_blend;
    if(changed&0x70000u)r.blend_operation=m.blend_operation;
    if(changed&0x18000000u)r.reflection_colour=inputs.reflection_colours[(m.source_flags>>27)&3u];
    // mode transitions need the old material flags; finish the cursor only
    // after pc_scene_material_modes has consumed them.
}
struct PcSceneModeEffects {
    // Uniform generation uses these semantic changes; texture matrices are not
    // reconstructed by running legacy texture-matrix setters.
    std::uint32_t identity_texture_matrices{},environment_texture_matrices{};
};
inline PcSceneModeEffects pc_scene_material_modes(native_course_api::SceneHistory& h,
        const native_course_api::SceneMaterial& m,const native_course_api::SceneInputs& inputs,
        std::uint32_t environment_texture)noexcept{
    PcSceneModeEffects effects;
    if((h.material_flags^m.source_flags)&0x780000u){
        const auto old=(h.material_flags>>19)&15u,now=(m.source_flags>>19)&15u;
        if(old==4u||old==5u){
            if(old==5u)effects.identity_texture_matrices|=2u;
            h.texture_handles[3]=h.saved_texture3;
            h.samplers[3].address_u=h.samplers[3].address_v=h.saved_address3;
            if(old==5u)h.samplers[3].mag_filter=2u;
            else h.texture_keys[2]=PcSceneUnknown;
            h.texture_keys[0]=h.texture_keys[1]=h.texture_keys[3]=PcSceneUnknown;
        }
        if(now==4u){
            h.texture_handles[2]=h.texture_handles[3]=inputs.normal_cube_texture;
            h.samplers[2].address_u=h.samplers[2].address_v=3u;
            h.samplers[3].address_u=h.samplers[3].address_v=3u;
            h.texture_keys[2]=PcSceneNone;h.colour_index=PcSceneUnknown;h.texture_keys[3]=0x7fffffffu;
        }else if(now==5u){
            effects.environment_texture_matrices|=2u;
            h.texture_handles[3]=environment_texture;
            auto& s=h.samplers[3];s.address_u=s.address_v=3u;s.min_filter=s.mag_filter=2u;
            h.texture_keys[1]=PcSceneNone;h.texture_keys[3]=0x7fffffffu;
        }
    }
    h.material_flags=m.source_flags;
    return effects;
}
inline std::uint32_t pc_scene_sampler_transition(native_course_api::SceneSampler& s,
        const native_course_api::SceneLayer& layer,std::uint32_t changed,
        const native_course_api::SceneInputs& inputs,bool authored)noexcept{
    using namespace native_course_api;
    std::uint32_t written=0;
    if(changed&0x1c00u){s.address_u=layer.sampler.address_u;written|=AddressU;}
    if(changed&0xe000u){s.address_v=layer.sampler.address_v;written|=AddressV;}
    const auto aniso=authored?0u:inputs.anisotropy;
    if(changed&0x70000u){
        if(aniso>1u&&layer.filter_kind>=2u){
            s.max_anisotropy=aniso;s.mag_filter=s.min_filter=3u;written|=MaxAnisotropy;
        }else if(layer.filter_kind<3u)s.mag_filter=s.min_filter=layer.filter_kind;
        else{s.mag_filter=inputs.anisotropic_mag?3u:2u;s.min_filter=inputs.anisotropic_min?3u:2u;}
        written|=MagFilter|MinFilter;
    }
    if(changed&0x180000u){
        s.mip_filter=(aniso>1u&&layer.mip_filter_kind==1u)?2u:layer.mip_filter_kind;
        written|=MipFilter;
    }
    return written;
}
// A resolved layer contains the explicit owner/slot-selected texture handle and
// original source key. Resolution is outside this history machine, before an
// asynchronous commit; no bank callback is invoked here.
inline std::uint32_t pc_scene_material_layer(native_course_api::SceneHistory& h,
        const native_course_api::SceneLayer& layer,unsigned stage,std::uint32_t texture,
        std::uint32_t source_key,const native_course_api::SceneInputs& inputs,bool authored)noexcept{
    if(layer.texture_slot==PcSceneNone){
        if(h.texture_keys[stage]!=PcSceneNone){
            h.texture_keys[stage]=PcSceneNone;h.texture_handles[stage]=0u;
            h.layer_flags[stage]=(h.layer_flags[stage]&0xfffffc00u)|0x3e00000u;
        }
        return 0u; // None retains sampler values AND pending filter invalidation.
    }
    if(h.texture_keys[stage]!=source_key){h.texture_keys[stage]=source_key;h.texture_handles[stage]=texture;}
    h.samplers[stage].lod_bias_word=layer.sampler.lod_bias_word;
    auto changed=h.layer_flags[stage]^layer.source_flags;
    const auto bit=1u<<stage;
    if(h.filter_dirty_mask&bit){changed|=0x1f0000u;h.filter_dirty_mask&=~bit;}
    if(bool(h.authored_filter_mask&bit)!=authored){
        h.authored_filter_mask=(h.authored_filter_mask&~bit)|(authored?bit:0u);changed|=0x70000u;
    }
    h.layer_flags[stage]=layer.source_flags;
    return pc_scene_sampler_transition(h.samplers[stage],layer,changed,inputs,authored)|native_course_api::LodBias;
}
inline void pc_scene_cube_sampler_leave(native_course_api::SceneHistory& h,bool arcade_water)noexcept{
    if(!h.environment_sampler_active||arcade_water)return;
    auto& s=h.samplers[3];const auto& saved=h.environment_sampler_backup;
    s.min_filter=saved.min_filter;s.mag_filter=saved.mag_filter;s.mip_filter=saved.mip_filter;
    s.max_anisotropy=saved.max_anisotropy;s.lod_bias_word=saved.lod_bias_word;s.max_mip_level=saved.max_mip_level;
    h.environment_sampler_active=false;
}
inline void pc_scene_cube_sampler_enter(native_course_api::SceneHistory& h,bool arcade_water)noexcept{
    if(!arcade_water)return;
    auto& s=h.samplers[3];
    if(!h.environment_sampler_active){h.environment_sampler_backup=s;h.environment_sampler_active=true;}
    s.min_filter=1u;s.mag_filter=2u;s.mip_filter=0u;s.max_anisotropy=1u;s.lod_bias_word=s.max_mip_level=0u;
}
}
