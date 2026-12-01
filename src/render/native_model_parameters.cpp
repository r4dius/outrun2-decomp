#include "render/native_model_parameters.hpp"
#include "driving/pc_d3dx.hpp"
#include "driving/pc_x87.hpp"
#include "enhancements/sky_glow.hpp"
#include <algorithm>

namespace outrun::render {
namespace {
std::uint32_t material_exposure(float exposure_alpha,float scale){
    using X=driving::X87Render;
    const X scaled=((X(exposure_alpha)+1.0f)*0.25f)*X(scale)*255.0f;
    return std::clamp(std::uint32_t(driving::x87_ftol32(scaled)),1u,255u);
}
}
std::uint8_t native_model_alpha_reference(const typed::MaterialDesc& material,float reflection_alpha){
    using Source=typed::AlphaReferenceSource;
    switch(material.raster.alpha_reference_source){
    case Source::GlowCoverage:return std::uint8_t(enhancements::sky_glow_alpha_ref(false,1u));
    case Source::GlowExposure:return std::uint8_t(enhancements::sky_glow_alpha_ref(true,
        material_exposure(material.colours.exposure_alpha,reflection_alpha)));
    default:return material.raster.alpha_reference;
    }
}
typed::TransformRecord native_model_transform_parameters(const typed::PassBlock& pass,const typed::Matrix& world,
        typed::Matrix& inverse_carry,bool* invertible){
    auto candidate=inverse_carry;
    const bool has_inverse=driving::render_math::matrix_inverse(candidate,world);
    if(invertible)*invertible=has_inverse;
    if(has_inverse)inverse_carry=candidate;
    return native_model_transform_from_inverse(pass,world,inverse_carry);
}
typed::TransformRecord native_model_transform_from_inverse(const typed::PassBlock& pass,const typed::Matrix& world,
        const typed::Matrix& inverse_world){
    typed::TransformRecord result;result.world=world;
    result.world_view=driving::render_math::matrix_multiply(world,pass.camera.view);
    result.clip=driving::pc_d3dx_matrix_transpose(driving::render_math::matrix_multiply(world,pass.camera.view_projection));
    result.inverse_world=inverse_world;
    const auto eye=driving::render_math::vec3_transform_coord({pass.camera.world_position[0],pass.camera.world_position[1],pass.camera.world_position[2]},inverse_world);
    result.object_eye={eye[0],eye[1],eye[2],0.f};
    for(unsigned index=0;index<pass.lights.size();++index){const auto& light=pass.lights[index];if(!light.enabled)continue;
        if(light.kind!=typed::LightKind::Point){
            const auto direction=driving::render_math::vec3_normalize(driving::render_math::vec3_transform_normal(
                {light.direction[0],light.direction[1],light.direction[2]},inverse_world));
            result.object_light_directions[index]={direction[0],direction[1],direction[2],0.f};result.light_direction_mask|=std::uint8_t(1u<<index);
        }
        if(light.kind!=typed::LightKind::Directional){
            const auto position=driving::render_math::vec3_transform_coord({light.position[0],light.position[1],light.position[2]},inverse_world);
            result.object_light_positions[index]={position[0],position[1],position[2],0.f};result.light_position_mask|=std::uint8_t(1u<<index);
        }
    }
    return result;
}
typed::Vector native_model_packed_colour(std::uint32_t value,NativeColourEncoding encoding,float pc_byte_scale){
    using X=driving::X87Render;
    const auto channel=[&](std::uint32_t byte){
        if(encoding==NativeColourEncoding::ArcadeTable)return byte==255u?0.f:float(byte)/255.f;
        return driving::x87_float(X(std::int32_t(byte))*X(pc_byte_scale));
    };
    return {channel((value>>16u)&255u),channel((value>>8u)&255u),channel(value&255u),channel(value>>24u)};
}
typed::ColourRecord native_model_colour_parameters(const typed::MaterialDesc& material,const typed::PassBlock& pass,
        const NativeModelColourPolicy& policy,typed::Vector& specular_carry){
    using X=driving::X87Render;
    const auto store=[](X value){return driving::x87_float(value);};
    typed::ColourRecord output;output.material=material.colours;
    if(policy.override_diffuse_alpha)output.material.diffuse[3]=policy.diffuse_alpha;
    specular_carry[3]=material.colours.power;
    for(int index=4;index>=0;--index){const auto& light=pass.lights[unsigned(index)];if(!light.enabled)continue;
        specular_carry[0]=store(X(light.specular[0])*material.colours.specular[0]);
        specular_carry[1]=store(X(material.colours.specular[1])*light.specular[1]);
        specular_carry[2]=store(X(light.specular[2])*material.colours.specular[2]);
        output.material_light_specular[unsigned(index)]=specular_carry;
    }
    if(policy.ambient_pass){
        for(unsigned component=0;component<3u;++component){
            output.ambient_terms[0][component]=store(X(pass.lights[0].diffuse[component])*X(material.colours.diffuse[component]));
            output.ambient_terms[1][component]=store(X(pass.ambient_lit[component])*X(material.colours.ambient[component])+X(material.colours.emissive[component]));
        }
        output.ambient_terms[0][3]=output.material.diffuse[3];output.ambient_terms[2]=specular_carry;
    }
    const auto alpha=material_exposure(material.colours.exposure_alpha,policy.alpha_scale);
    output.exposure=alpha;output.final_stage_colour=native_model_packed_colour(alpha<<24u,policy.encoding,policy.packed_byte_scale);
    output.lighting_scale=policy.lighting_scale;output.light_colours=policy.light_colours;
    for(unsigned layer=0;layer<3u;++layer)output.layer_colours[layer]={material.layers[layer].constant_a,material.layers[layer].constant_b};
    return output;
}
}
