#pragma once

#include "render/native_mesh_source.hpp"
#include "render/native_model_parameters.hpp"
#include "render/typed_program_key.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace outrun::render {
// These compiled vertex programs produce the same primary alpha. Their
// fragment cascade multiplies it by texture 0 alpha and the final-stage alpha.
inline bool native_world_alpha_program(std::uint32_t base)noexcept{
    return base==0x5399cf3eu||base==0xecca893fu;
}

inline bool native_world_alpha_inputs_bounded(const NativeMeshSource& source,const MeshSourceGroup& mesh,
                                              const typed::VertexLayout& layout,bool unit_normal=false){
    using namespace typed;
    if(layout.count>layout.elements.size()||layout.strides[0]!=mesh.stride||mesh.vertex_frames.empty())return false;
    const auto end=layout.elements.begin()+layout.count;
    const auto normal=std::find_if(layout.elements.begin(),end,[](const auto& element){
        return element.semantic==VertexSemantic::Normal&&element.semantic_index==0u;
    });
    const auto uv=std::find_if(layout.elements.begin(),end,[](const auto& element){
        return element.semantic==VertexSemantic::TexCoord&&element.semantic_index==0u;
    });
    if(normal==end||normal->stream||normal->components!=3u||normal->component!=VertexComponent::Float||
       normal->offset+3u*sizeof(float)>mesh.stride)return false;
    if(uv==end||uv->stream||uv->components<2u)return false;
    const bool float_uv=uv->component==VertexComponent::Float;
    if(!float_uv&&uv->component!=VertexComponent::NormalizedShort)return false;
    if(uv->offset+2u*(float_uv?sizeof(float):sizeof(std::int16_t))>mesh.stride)return false;
    for(const auto span:mesh.vertex_frames){
        const auto bytes=source.bytes(span);
        if(!bytes.size||bytes.size%mesh.stride)return false;
        for(std::size_t at=0;at<bytes.size;at+=mesh.stride){
            std::array<float,3> values;
            std::memcpy(values.data(),bytes.data+at+normal->offset,sizeof values);
            for(float value:values)if(!std::isfinite(value)||std::abs(value)>2.f)return false;
            if(unit_normal&&double(std::abs(values[0]))+std::abs(values[1])+std::abs(values[2])>1.01)return false;
            if(float_uv){
                // A sampler is not required to return a texel for NaN or
                // infinite coordinates, even when the whole texture is opaque.
                std::array<float,2> coordinate;
                std::memcpy(coordinate.data(),bytes.data+at+uv->offset,sizeof coordinate);
                for(float value:coordinate)if(!std::isfinite(value)||std::abs(value)>65536.f)return false;
            }
        }
    }
    return true;
}

inline bool native_world_alpha_direction_bounded(const typed::TransformRecord& transform)noexcept{
    const auto& direction=transform.object_light_directions[0];
    return std::all_of(direction.begin(),direction.begin()+3u,[](float value){
        return std::isfinite(value)&&std::abs(value)<=2.f;
    });
}

inline bool native_model_alpha_lighting_is_linear(const typed::PassBlock& state,const typed::ColourRecord& colour){
    using namespace typed;
    const auto& light=state.lights[0];
    const auto light_alpha=colour.light_colours==ColourRecord::LightColours::ScaledSpecular?
        light.scaled_specular[3]:light.diffuse[3];
    return light_alpha==1.f&&colour.material.ambient[3]==0.f&&colour.material.emissive[3]==0.f&&
        state.environment_diffuse[3]==0.f&&state.environment_ambient[3]==0.f&&colour.lighting_scale[3]==1.f;
}

inline bool native_world_alpha_test_redundant(const typed::MaterialDesc& material,const typed::PassBlock& state,
        const typed::ColourRecord& colour,const typed::TransformRecord& transform){
    // The finite normal dot product cannot lower max(dot,1). These exact
    // constants then clamp every vertex alpha to one, before interpolation.
    if(!native_model_alpha_lighting_is_linear(state,colour)||colour.material.diffuse[3]!=1.f||
       !native_world_alpha_direction_bounded(transform))return false;
    const auto scale=colour.final_stage_colour[3];
    const auto reference=native_model_alpha_reference(material,state.reflection_alpha);
    // A complete threshold step of margin covers interpolation and the
    // fragment's UNORM8 rounding. Narrower cases keep the original test.
    return scale>0.f&&scale<=1.f&&double(scale)*255.>=double(reference)+1.;
}

inline bool native_sun_glow_elision_enabled() noexcept {
    if constexpr (!typed::native_renderer_required) return false;
#if OR2_GAMEPLAY_DIAGNOSTICS
    static const bool enabled = [] {
        const char* value = std::getenv("OR2_TYPED_SUN_ALPHA_ELISION");
        return !value || value[0] != '0';
    }();
    return enabled;
#else
    return true;
#endif
}

inline bool native_sun_glow_program(std::uint32_t base)noexcept{
    return base==0xb0f7c4b8u||base==0x97110970u;
}

inline bool native_sun_glow_alpha_discarded(const typed::PassBlock& state,const typed::ColourRecord& colour,
                                          const typed::TransformRecord& transform){
    const float alpha=colour.material.diffuse[3];
    if(!(alpha>0.f&&alpha<=3.f/255.f)||!native_model_alpha_lighting_is_linear(state,colour))return false;
    const auto& direction=transform.object_light_directions[0];
    // The prepared mesh has an L1 normal bound of 1.01. These direction
    // components give max(dot,1) <= 1.0201 before interpolation. A normalized
    // sampled alpha cannot amplify the result. 3.061 is below the GEQUAL
    // four cutoff of 3.5 in 8-bit units, with room for rounding.
    return std::all_of(direction.begin(),direction.begin()+3u,[](float value){
        return std::isfinite(value)&&std::abs(value)<=1.01f;
    });
}
}
