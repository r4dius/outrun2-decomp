#pragma once
// GPU layout of the typed renderer's named inputs, shared by the native backends (Switch deko3d: switch_typed_frame.cpp;
// Vulkan: src/render/vulkan/vk_typed.cpp) and their generated programs (tools/generate_switch_typed_shaders.py: the
// GLSL blocks declare the same fields in the same order; the static_asserts pin the sizes). Only vec4/mat4 fields, so
// std140 and the C++ layout agree. Converted from the typed:: records once per pass / submission, never per draw.
#include "render/typed_renderer.hpp"
#include "render/native_model_parameters.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace outrun::render::typed_gpu {
using Vec4=float[4];using Mat4=float[16];

struct GpuLight {                          // 7 vec4 + 3 vec4 = 160 bytes
    Vec4 diffuse,specular,ambient,position,direction,scaled_specular;
    Vec4 range_falloff_theta_phi;          // range, falloff, theta, phi
    Vec4 attenuation;                      // x,y,z attenuation, w = kind (0 directional, 1 spot, 2 point), negative when disabled
    Vec4 attenuation_terms,cone_terms;
};
static_assert(sizeof(GpuLight)==160);
// Uniform block 0 (vertex and fragment): the pass.
struct GpuPass {
    Mat4 view,projection,view_projection,inverse_view,environment;   // 320
    Vec4 world_position;
    GpuLight lights[5];                                              // 800
    // The pixel epilogue's fog, as the retail D3D9 fixed stage: colour rgb + end (w); params: mode (0 off, 1 exp, 2 exp2,
    // 3 linear table fog, 4 the vertex fog), start, density, 1 (eye-depth based).
    Vec4 fog_colour,fog_params,fog_vertex_terms;
    Vec4 light_colour,ambient,ambient_lit,environment_diffuse,environment_ambient,lighting_scale;
    Vec4 reflection_projection,reflection_colours[4];
    Vec4 glow_bright_tint,glow_light_direction,glow_ambient_tint;
    Vec4 flags;                       // x arcade lighting, y restore light range, z fog enabled, w reflection alpha
    Vec4 near_glass;                  // x opacity, y fade start, z fade length
    Vec4 viewport_fix;                // x 1/width, y 1/height (engine pixel centres -> hardware), z,w target size
    // Pretransformed (XYZRHW) vertices, as the compatibility device's fixed-function vertex program: clip x =
    // (x + z) * x - 1, clip y = 1 - (y + w) * y, with x,y = 2 / the pass viewport in engine pixels and z,w = minus its
    // origin; the D3D9 pixel-centre offset (half a target pixel) is viewport_fix's, applied by every program.
    Vec4 screen;
};
static_assert(sizeof(GpuPass)%16==0);
// Storage table 0: transforms.
struct GpuTransform {
    Mat4 clip;
    Vec4 object_eye,object_light_directions[5],object_light_positions[5];
    std::uint32_t light_direction_mask,light_position_mask,pad[2];
};
static_assert(sizeof(GpuTransform)==256);
static_assert(offsetof(GpuTransform,clip)==0&&offsetof(GpuTransform,object_eye)==64&&
    offsetof(GpuTransform,object_light_directions)==80&&offsetof(GpuTransform,object_light_positions)==160&&
    offsetof(GpuTransform,light_direction_mask)==240);
// Storage table 1: colour rows.
struct GpuColour {
    Vec4 diffuse,ambient,specular,emissive;
    Vec4 power_exposure;              // x power, y exposure alpha, z exposure (integer as float), w 1 = scaled specular light colours
    Vec4 material_light_specular[5],ambient_terms[3],layer_colours[6];
    Vec4 final_stage_colour,lighting_scale;
};
static_assert(sizeof(GpuColour)==336);
// Storage table 2: texture coordinate matrices.
struct GpuTexCoords { Mat4 matrices[4]; };
// Storage table 3: palette matrices, flattened (an instance names its first matrix and its count).
// Storage table 4: instances.
struct GpuInstance {
    std::uint32_t transform,colour,palette_first,palette_count;
    std::uint32_t texture_coordinates,flags,animation_frame,pad;
    float weights[2],pad2[2];
};
static_assert(sizeof(GpuInstance)==48);
enum InstanceFlag:std::uint32_t { Mirrored=1u,NearGlass=2u,NearPart=4u,ReflectionSky=8u,ReflectionSkyFade=16u };
// Storage table 5: materials of the submission.
struct GpuLayer { Vec4 ops;Vec4 constant_a,constant_b,bump;Vec4 bump_luminance; };   // ops: colour, alpha, coordinates, uv set (+16 projected)
struct GpuMaterial {
    Vec4 diffuse,ambient,specular,emissive;Vec4 power_alpha;          // x power, y exposure alpha, z alpha reference (0..255), w D3DCMP function (8 always)
    GpuLayer layers[3];
    Vec4 reflection_colour,final_stage_colour,vertex_colour_a,vertex_colour_b;
    Vec4 variant;                     // x lighting, y flags and reflection colour source (bits 8..10), z uv count, w alpha mask
    Vec4 stage_kinds;                 // 1 where the stage samples a cube map
};
static_assert(sizeof(GpuMaterial)%16==0);

namespace detail {
inline void copy4(Vec4 d,const render::typed::Vector& s){std::memcpy(d,s.data(),16);}
inline void copy16(Mat4 d,const render::typed::Matrix& s){std::memcpy(d,s.data(),64);}
}
using detail::copy4;using detail::copy16;
// tw, th: the pass viewport in target pixels; viewport: the pass viewport in engine pixels (x, y, width, height).
inline void convert(const render::typed::PassBlock& b,float tw,float th,const float viewport[4],GpuPass& g){
    std::memset(&g,0,sizeof g);
    copy16(g.view,b.camera.view);copy16(g.projection,b.camera.projection);copy16(g.view_projection,b.camera.view_projection);
    copy16(g.inverse_view,b.camera.inverse_view);copy16(g.environment,b.camera.environment);copy4(g.world_position,b.camera.world_position);
    for(unsigned k=0;k<5u;++k){
        const auto& l=b.lights[k];auto& o=g.lights[k];
        copy4(o.diffuse,l.diffuse);copy4(o.specular,l.specular);copy4(o.ambient,l.ambient);copy4(o.position,l.position);
        copy4(o.direction,l.direction);copy4(o.scaled_specular,l.scaled_specular);
        o.range_falloff_theta_phi[0]=l.range;o.range_falloff_theta_phi[1]=l.falloff;o.range_falloff_theta_phi[2]=l.theta;o.range_falloff_theta_phi[3]=l.phi;
        o.attenuation[0]=l.attenuation[0];o.attenuation[1]=l.attenuation[1];o.attenuation[2]=l.attenuation[2];
        o.attenuation[3]=l.enabled?float(unsigned(l.kind)):-1.f;
        copy4(o.attenuation_terms,l.attenuation_terms);copy4(o.cone_terms,l.cone_terms);
    }
    // As SwitchD3D9Device::push_ps_fixed: FOGENABLE with FOGTABLEMODE (or 4: the vertex fog), FOGSTART, FOGDENSITY, w-fog;
    // the colour's w is FOGEND.
    copy4(g.fog_colour,b.fog.colour);g.fog_colour[3]=b.fog.end;
    g.fog_params[0]=!b.fog.enabled?0.f:b.fog.mode!=render::typed::FogMode::None?float(unsigned(b.fog.mode)):4.f;
    g.fog_params[1]=b.fog.start;g.fog_params[2]=b.fog.density;g.fog_params[3]=1.f;
    copy4(g.fog_vertex_terms,b.fog.vertex_terms);
    copy4(g.light_colour,b.light_colour);copy4(g.ambient,b.ambient);copy4(g.ambient_lit,b.ambient_lit);
    copy4(g.environment_diffuse,b.environment_diffuse);copy4(g.environment_ambient,b.environment_ambient);copy4(g.lighting_scale,b.lighting_scale);
    copy4(g.reflection_projection,b.reflection_projection);for(unsigned k=0;k<4u;++k)copy4(g.reflection_colours[k],b.reflection_colours[k]);
    copy4(g.glow_bright_tint,b.glow_bright_tint);copy4(g.glow_light_direction,b.glow_light_direction);copy4(g.glow_ambient_tint,b.glow_ambient_tint);
    g.flags[0]=b.arcade_lighting?1.f:0.f;g.flags[1]=b.restore_light_range?1.f:0.f;g.flags[2]=b.fog.enabled?1.f:0.f;g.flags[3]=b.reflection_alpha;
    g.near_glass[0]=b.near_glass_opacity;g.near_glass[1]=b.near_fade_start;g.near_glass[2]=b.near_fade_length;
    g.viewport_fix[0]=tw>0.f?1.f/tw:0.f;g.viewport_fix[1]=th>0.f?1.f/th:0.f;g.viewport_fix[2]=tw;g.viewport_fix[3]=th;
    const float vw=viewport[2],vh=viewport[3];
    g.screen[0]=vw>0.f?2.f/vw:0.f;g.screen[1]=vh>0.f?2.f/vh:0.f;
    g.screen[2]=-viewport[0];g.screen[3]=-viewport[1];   // the half-pixel offset comes from viewport_fix, as for every program
}
inline void convert(const render::typed::TransformRecord& r,GpuTransform& g){
    copy16(g.clip,r.clip);
    copy4(g.object_eye,r.object_eye);
    for(unsigned k=0;k<5u;++k){copy4(g.object_light_directions[k],r.object_light_directions[k]);copy4(g.object_light_positions[k],r.object_light_positions[k]);}
    g.light_direction_mask=r.light_direction_mask;g.light_position_mask=r.light_position_mask;g.pad[0]=g.pad[1]=0;
}
inline void convert(const render::typed::ColourRecord& r,GpuColour& g){
    copy4(g.diffuse,r.material.diffuse);copy4(g.ambient,r.material.ambient);copy4(g.specular,r.material.specular);copy4(g.emissive,r.material.emissive);
    g.power_exposure[0]=r.material.power;g.power_exposure[1]=r.material.exposure_alpha;g.power_exposure[2]=float(r.exposure);
    g.power_exposure[3]=r.light_colours==render::typed::ColourRecord::LightColours::ScaledSpecular?1.f:0.f;
    for(unsigned k=0;k<5u;++k)copy4(g.material_light_specular[k],r.material_light_specular[k]);
    for(unsigned k=0;k<3u;++k){copy4(g.ambient_terms[k],r.ambient_terms[k]);copy4(g.layer_colours[2*k],r.layer_colours[k][0]);copy4(g.layer_colours[2*k+1],r.layer_colours[k][1]);}
    copy4(g.final_stage_colour,r.final_stage_colour);copy4(g.lighting_scale,r.lighting_scale);
}
inline void convert(const render::typed::MaterialDesc& m,const bool cube[4],GpuMaterial& g,float reflection_alpha=1.f){
    std::memset(&g,0,sizeof g);
    copy4(g.diffuse,m.colours.diffuse);copy4(g.ambient,m.colours.ambient);copy4(g.specular,m.colours.specular);copy4(g.emissive,m.colours.emissive);
    g.power_alpha[0]=m.colours.power;g.power_alpha[1]=m.colours.exposure_alpha;
    // The pixel epilogue's D3D9 alpha test: reference in 0..255, D3DCMP numbering (Never 1 .. Always 8).
    const auto ref=m.raster.alpha_reference_source==render::typed::AlphaReferenceSource::Fixed
        ?m.raster.alpha_reference:native_model_alpha_reference(m,reflection_alpha);
    g.power_alpha[2]=float(ref);g.power_alpha[3]=m.raster.alpha_test?float(unsigned(m.raster.alpha_comparison)+1u):8.f;
    for(unsigned k=0;k<3u;++k){
        const auto& l=m.layers[k];auto& o=g.layers[k];
        o.ops[0]=float(unsigned(l.colour));o.ops[1]=float(unsigned(l.alpha));o.ops[2]=float(unsigned(l.coordinates));o.ops[3]=float(l.uv_set+(l.projected?16u:0u));
        copy4(o.constant_a,l.constant_a);copy4(o.constant_b,l.constant_b);std::memcpy(o.bump,l.bump.data(),16);
        o.bump_luminance[0]=l.bump_luminance[0];o.bump_luminance[1]=l.bump_luminance[1];
    }
    // Fixed-function effect materials: their stage words for the generic cascade program (render/typed_effect_generic.hpp)
    // in slots these materials do not use: stage s < 3 in layers[s].bump (colour op, colour args, alpha op, alpha args as
    // raw words), stage 3 in layers[0..1].bump_luminance.zw, the stage count and the textured-stage mask in
    // layers[2].bump_luminance.zw.
    if(m.program==render::typed::ProgramKind::Particles&&m.model_function.pixel.fixed_function){
        const auto& p=m.model_function.pixel;
        auto word=[](float& at,std::uint32_t v){std::memcpy(&at,&v,4);};
        for(unsigned s=0;s<4u&&s<p.count;++s){
            const auto& i=p.instructions[s];
            float* at[4]{&g.layers[s<3u?s:0u].bump[0],&g.layers[s<3u?s:0u].bump[1],&g.layers[s<3u?s:0u].bump[2],&g.layers[s<3u?s:0u].bump[3]};
            if(s==3u){at[0]=&g.layers[0].bump_luminance[2];at[1]=&g.layers[0].bump_luminance[3];at[2]=&g.layers[1].bump_luminance[2];at[3]=&g.layers[1].bump_luminance[3];}
            word(*at[0],i.colour_operation);word(*at[1],i.colour_arguments);word(*at[2],i.alpha_operation);word(*at[3],i.alpha_arguments);
        }
        word(g.layers[2].bump_luminance[2],p.count);word(g.layers[2].bump_luminance[3],p.texture_mask);
    }
    copy4(g.reflection_colour,m.reflection_colour);copy4(g.final_stage_colour,m.final_stage_colour);
    copy4(g.vertex_colour_a,m.vertex_colour_a);copy4(g.vertex_colour_b,m.vertex_colour_b);
    const auto& v=m.variant;
    g.variant[0]=float(unsigned(v.lighting));
    g.variant[1]=float((v.arcade_lighting?1u:0u)|(v.restore_light_range?2u:0u)|(v.legacy_colour_bytes?4u:0u)|(v.fog?8u:0u)|
                       (v.morph?16u:0u)|(v.palette?32u:0u)|(v.vertex_colours?64u:0u)|
                       (m.raster.blend&&!v.near_fade_replaces_alpha?128u:0u)|
                       (unsigned(m.reflection_colour_source)<<8u));
    g.variant[2]=float(m.uv_count);g.variant[3]=m.alpha_mask?1.f:0.f;
    for(unsigned s=0;s<4u;++s)g.stage_kinds[s]=cube[s]?1.f:0.f;
}
inline void pack_material(const render::typed::MaterialDesc& desc,unsigned cube_mask,GpuMaterial& packed,float reflection_alpha=1.f){
    const bool cube[4]{(cube_mask&1u)!=0u,(cube_mask&2u)!=0u,(cube_mask&4u)!=0u,(cube_mask&8u)!=0u};
    convert(desc,cube,packed,reflection_alpha);
}
inline void write_material(const GpuMaterial& packed,const render::typed::MaterialDesc& desc,
                           float reflection_alpha,std::uint8_t* out){
    std::memcpy(out,&packed,sizeof packed);
    if(desc.raster.alpha_reference_source==render::typed::AlphaReferenceSource::GlowExposure){
        const auto reference=float(native_model_alpha_reference(desc,reflection_alpha));
        std::memcpy(out+offsetof(GpuMaterial,power_alpha)+2u*sizeof(float),&reference,sizeof reference);
    }
}
}
