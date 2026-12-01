#pragma once
// Source-defined 408BB0 + stream cleanup + 408AF0 boundary. This changes only
// observable scalar caches/bindings; no world, palette, colour or light vector
// is reconstructed or imported from the producer's stale compatibility state.
#include "platform/pc_native_pass.hpp"
#include "platform/pc_native_scene_history.hpp"

namespace outrun::platform {
inline bool pc_pass_is_queue_boundary(const native_pass_api::Begin& begin)noexcept{
    return begin.raster.history_mode==native_course_api::SceneHistoryMode::BeginQueue;
}
inline void pc_pass_queue_cleanup_begin(native_course_api::SceneHistory& h,
        PcPassMaterialState& state,native_pass_api::GeometryCarry& geometry,bool xbox_lighting)noexcept{
    // 408BB0: conditional unbinding preserves negative Unknown/None-key stages.
    for(unsigned stage=0;stage<3u;++stage)if(std::int32_t(h.texture_keys[stage])>=0){
        h.texture_handles[stage]=0u;
        if(h.pixel_texture_bound[stage]){h.pixel_texture_bound[stage]=0u;h.pixel_dirty=1u;}
    }
    if(std::int32_t(h.texture_keys[3])>=0)h.texture_handles[3]=h.saved_texture3;
    h.raster.fog_enable=h.saved_fog_enable;
    state.bound_shader=0u; // Device binding only; logical shader/cache survives.
    geometry.streams={};geometry.strides={};geometry.indices=0u;

    // 408AF0: recapture exactly what cleanup left visible. Source AddRef/release
    // of saved_texture3 stays at the lexical queue owner, not this pure helper.
    h.filter_dirty_mask=7u;
    for(auto& flags:h.layer_flags)flags|=0x3e00000u;
    for(auto& key:h.texture_keys)key=PcSceneUnknown;
    h.saved_texture3=h.texture_handles[3];
    h.saved_address3=h.samplers[3].address_u;
    h.saved_fog_enable=h.raster.fog_enable;
    h.colour_index=PcSceneNone;h.colour_object=0u;
    h.colour_source_key=~std::uint64_t{0};h.colour_owner={};
    h.pixel_dirty=1u;
    // New Flush locals, distinct from persistent global combiner interpretation.
    // The first shader may use this reset to invalidate its stage/light latch.
    state.restore_light_range=xbox_lighting;
    h.diffuse_alpha_override=0u;
}
}
