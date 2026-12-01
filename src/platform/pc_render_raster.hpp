#pragma once
#include "platform/pc_scene_services.hpp"
#include "platform/pc_render_selectors.hpp"
#include "render/scene_raster_state.hpp"
#include "render/typed_policy.hpp"

namespace outrun::platform {
// The recovered game saves and restores these values using the original
// numeric selectors. Adapt them only at the input boundary.
inline std::uint32_t* pc_raster_word(render::SceneRasterState& state,std::uint32_t key) {
    using namespace d3d9;
    switch(key){
    case RS_ZENABLE:return &state.depth_test;
    case RS_ZWRITEENABLE:return &state.depth_write;
    case RS_ALPHATESTENABLE:return &state.alpha_test;
    case RS_ALPHAREF:return &state.alpha_reference;
    case RS_STENCILENABLE:return &state.stencil_test;
    case RS_TWOSIDEDSTENCILMODE:return &state.separate_stencil_faces;
    case RS_STENCILREF:return &state.stencil_reference;
    case RS_STENCILMASK:return &state.stencil_read_mask;
    case RS_STENCILWRITEMASK:return &state.stencil_write_mask;
    case RS_FOGENABLE:return &state.fog_enabled;
    case RS_ALPHABLENDENABLE:return &state.blend_enabled;
    case RS_SEPARATEALPHABLENDENABLE:return &state.separate_alpha_blend;
    case RS_SCISSORTESTENABLE:return &state.scissor_enabled;
    case RS_COLORWRITEENABLE:return &state.colour_write;
    case RS_FILLMODE:return &state.fill_mode;
    case RS_SHADEMODE:return &state.shade_mode;
    case 193u:return &state.blend_constant;
    case RS_LIGHTING:return &state.effects.lighting;
    case RS_SPECULARENABLE:return &state.effects.specular;
    case RS_TEXTUREFACTOR:return &state.effects.tint;
    case 139u:return &state.effects.ambient;
    case RS_COLORVERTEX:return &state.effects.colour_vertex;
    case RS_LOCALVIEWER:return &state.effects.local_viewer;
    case 143u:return &state.effects.normalize_normals;
    case 145u:return &state.effects.colour_sources[0];
    case 146u:return &state.effects.colour_sources[1];
    case 147u:return &state.effects.colour_sources[2];
    case 148u:return &state.effects.colour_sources[3];
    case 157u:return &state.effects.point_scale;
    default:return nullptr;
    }
}

inline float* pc_raster_float(render::EffectRasterState& effects,std::uint32_t key) {
    switch(key){
    case 154u:return &effects.point_size;
    case 155u:return &effects.point_minimum;
    case 166u:return &effects.point_maximum;
    case 158u:return &effects.point_attenuation[0];
    case 159u:return &effects.point_attenuation[1];
    case 160u:return &effects.point_attenuation[2];
    default:return nullptr;
    }
}

inline render::RasterChoice<render::typed::Compare>* pc_raster_compare(render::SceneRasterState& state,std::uint32_t key) {
    using namespace d3d9;
    switch(key){
    case RS_ZFUNC:return &state.depth_comparison;
    case RS_ALPHAFUNC:return &state.alpha_comparison;
    case RS_STENCILFUNC:return &state.front.comparison;
    case RS_CCW_STENCILFUNC:return &state.back.comparison;
    default:return nullptr;
    }
}

inline render::RasterChoice<render::typed::StencilOperation>* pc_raster_operation(render::SceneRasterState& state,std::uint32_t key) {
    using namespace d3d9;
    switch(key){
    case RS_STENCILFAIL:return &state.front.fail;
    case RS_STENCILZFAIL:return &state.front.depth_fail;
    case RS_STENCILPASS:return &state.front.pass;
    case RS_CCW_STENCILFAIL:return &state.back.fail;
    case RS_CCW_STENCILZFAIL:return &state.back.depth_fail;
    case RS_CCW_STENCILPASS:return &state.back.pass;
    default:return nullptr;
    }
}

inline std::optional<render::typed::BlendFactor> pc_decode_blend_factor(std::uint32_t word) {
    using Factor=render::typed::BlendFactor;
    if(word>=1u&&word<=11u)return Factor(word-1u);
    if(word==14u)return Factor::Constant;
    if(word==15u)return Factor::InverseConstant;
    return std::nullopt;
}

inline std::optional<render::typed::BlendOperation> pc_decode_blend_operation(std::uint32_t word) {
    if(word>=1u&&word<=5u)return render::typed::BlendOperation(word-1u);
    return std::nullopt;
}

inline std::optional<render::typed::Cull> pc_decode_cull(std::uint32_t word) {
    using namespace d3d9;
    if(word>=CULL_NONE&&word<=CULL_CCW)return render::typed::Cull(word-CULL_NONE);
    return std::nullopt;
}

inline std::optional<render::typed::Compare> pc_decode_compare(std::uint32_t word) {
    if(word>=1u&&word<=8u)return render::typed::Compare(word-1u);
    return std::nullopt;
}

inline std::optional<std::uint32_t> pc_native_raster_word(std::uint32_t key) {
    auto& state=render::scene_raster_state();
    if(const auto* word=pc_raster_word(state,key))return *word;
    if(const auto* scalar=pc_raster_float(state.effects,key))return d3d9::u(*scalar);
    if(const auto* compare=pc_raster_compare(state,key))return compare->encoded();
    if(const auto* operation=pc_raster_operation(state,key))return operation->encoded();
    using namespace d3d9;
    switch(key){
    case RS_SRCBLEND:return state.source_blend.encoded();
    case RS_DESTBLEND:return state.destination_blend.encoded();
    case RS_BLENDOP:return state.blend_operation.encoded();
    case RS_CULLMODE:return state.cull.encoded();
    default:return std::nullopt;
    }
}

inline bool pc_set_native_raster_word(std::uint32_t key,std::uint32_t value) {
    auto& state=render::scene_raster_state();
    if(auto* word=pc_raster_word(state,key)){*word=value;return true;}
    if(auto* scalar=pc_raster_float(state.effects,key)){std::memcpy(scalar,&value,sizeof(value));return true;}
    if(auto* compare=pc_raster_compare(state,key)){compare->decode(value);return true;}
    if(auto* operation=pc_raster_operation(state,key)){operation->decode(value);return true;}
    using namespace d3d9;
    switch(key){
    case RS_SRCBLEND:state.source_blend.decode(value,pc_decode_blend_factor(value));return true;
    case RS_DESTBLEND:state.destination_blend.decode(value,pc_decode_blend_factor(value));return true;
    case RS_BLENDOP:state.blend_operation.decode(value,pc_decode_blend_operation(value));return true;
    case RS_CULLMODE:state.cull.decode(value,pc_decode_cull(value));return true;
    default:return false;
    }
}

inline std::uint32_t pc_get_render_state(PcSceneServices& device,std::uint32_t key) {
    if constexpr(render::typed::native_renderer_required)return pc_native_raster_word(key).value_or(0u);
    else return device.get_render_state(key);
}

inline void pc_set_render_state(PcSceneServices& device,std::uint32_t key,std::uint32_t value) {
    if constexpr(render::typed::native_renderer_required)(void)pc_set_native_raster_word(key,value);
    else device.set_render_state(key,value);
}
}
