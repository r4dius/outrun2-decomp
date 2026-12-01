#pragma once
// Semantic inputs for direct native shaders. No compatibility register array,
// state image, device setter or original material/transform VM is used here.
#include "platform/pc_native_submission.hpp"
#include "platform/pc_native_scene_inverse.hpp"
#include "driving/pc_d3dx.hpp"
#include "driving/pc_x87.hpp"
#include <cstring>

namespace outrun::platform {
struct PcSceneObjectUniforms {
    native_course_api::SceneMatrix world_view{},clip_transform{},inverse_world{};
    native_course_api::SceneVector eye{};
    // Direction occupies k, position k+2, in original enabled-light order.
    // The mask leaves unread/unwritten values in the native uniform owner alone.
    std::array<native_course_api::SceneVector,7> light_vectors{};
    std::uint32_t light_vector_mask{};
};
inline PcSceneObjectUniforms pc_scene_object_uniforms(const native_course_api::SceneInputs& inputs,
        const native_course_api::SceneMatrix& world,native_course_api::SceneMatrix& inverse_carry,bool inverse_is_current=false,
        PcWorldInverseCache* inverse_cache=nullptr,PcWorldInverseCache::Counters* inverse_observer=nullptr){
    PcSceneObjectUniforms out;
    out.world_view=driving::render_math::matrix_multiply(world,inputs.view);
    out.clip_transform=driving::pc_d3dx_matrix_transpose(driving::render_math::matrix_multiply(world,inputs.view_projection));
    auto inverse=inverse_carry;
    if(!inverse_is_current){
        if(inverse_cache){if(inverse_cache->inverse_prepared(inverse,world,inverse_observer))inverse_carry=inverse;}
        else{
            if(inverse_observer){++inverse_observer->requests;++inverse_observer->calculations;}
            if(driving::render_math::matrix_inverse(inverse,world))inverse_carry=inverse;
        }
    }
    out.inverse_world=inverse_carry;
    const auto eye=driving::render_math::vec3_transform_coord({inputs.eye[0],inputs.eye[1],inputs.eye[2]},inverse_carry);
    out.eye={eye[0],eye[1],eye[2],0.f};
    for(unsigned k=0;k<5u;++k){
        const auto& light=inputs.lights[k];if(!light.enabled)continue;
        if(light.type!=1u){
            auto direction=driving::render_math::vec3_transform_normal({light.direction[0],light.direction[1],light.direction[2]},inverse_carry);
            direction=driving::render_math::vec3_normalize(direction);
            out.light_vectors[k]={direction[0],direction[1],direction[2],0.f};out.light_vector_mask|=1u<<k;
        }
        if(light.type!=3u){
            const auto position=driving::render_math::vec3_transform_coord({light.position[0],light.position[1],light.position[2]},inverse_carry);
            out.light_vectors[k+2u]={position[0],position[1],position[2],0.f};out.light_vector_mask|=1u<<(k+2u);
        }
    }
    return out;
}
struct PcSceneMaterialUniforms {
    // Diffuse/ambient/emissive are immutable and can be stored at publication;
    // the lighting products are internable per material/environment, not instance.
    native_course_api::SceneVector diffuse{},ambient{},emissive{};
    std::array<native_course_api::SceneVector,5> specular{};
    native_course_api::SceneVector stack{};
    std::array<native_course_api::SceneVector,3> ambient_pixel{};
    std::uint32_t light_mask{},exposure{};
};
inline PcSceneMaterialUniforms pc_scene_material_uniforms(const native_course_api::SceneMaterial& material,
        const native_course_api::SceneInputs& inputs,float alpha_scale,
        const native_course_api::SceneVector& stack_carry,bool ambient_pass,
        const float* diffuse_alpha_override=nullptr){
    using X=driving::X87Render;
    const auto st=[](X value){return driving::x87_float(value);};
    PcSceneMaterialUniforms out;const auto& m=material.colours;
    std::memcpy(out.diffuse.data(),m.data(),16);std::memcpy(out.ambient.data(),m.data()+4,16);
    std::memcpy(out.emissive.data(),m.data()+12,16);
    if(diffuse_alpha_override)out.diffuse[3]=*diffuse_alpha_override;
    auto stack=stack_carry;stack[3]=m[16];
    for(int k=4;k>=0;--k){
        const auto& light=inputs.lights[k];if(!light.enabled)continue;
        stack[0]=st(X(light.specular[0])*m[8]);stack[1]=st(X(m[9])*light.specular[1]);stack[2]=st(X(light.specular[2])*m[10]);
        out.specular[k]=stack;out.light_mask|=1u<<k;
    }
    out.stack=stack;
    if(ambient_pass){
        const auto& light=inputs.lights[0];
        out.ambient_pixel[0]={st(X(light.diffuse[0])*m[0]),st(X(light.diffuse[1])*m[1]),st(X(light.diffuse[2])*m[2]),out.diffuse[3]};
        out.ambient_pixel[1]={st(X(inputs.ambient_lit[0])*m[4]+m[12]),st(X(inputs.ambient_lit[1])*m[5]+m[13]),
            st(X(inputs.ambient_lit[2])*m[6]+m[14]),0.f};
        out.ambient_pixel[2]=stack;
    }
    const X alpha=((X(m[17])+1.0f)*0.25f)*alpha_scale*255.0f;
    auto exposure=std::uint32_t(driving::x87_ftol32(alpha));
    if(exposure<1u)exposure=1u;else if(exposure>255u)exposure=255u;
    out.exposure=exposure;return out;
}
inline native_course_api::SceneAnimation pc_scene_animation_sample(float sample){
    using X=driving::X87Render;
    const X value=X(sample);const auto whole=std::uint32_t(driving::x87_ftol32(value));
    X integer=X(std::int32_t(whole));if(std::int32_t(whole)<0)integer+=X(4294967296.0f);
    const X fraction=value-integer;
    return {whole,{driving::x87_float(X(1.0f)-fraction),driving::x87_float(fraction),0.f,0.f}};
}
}
