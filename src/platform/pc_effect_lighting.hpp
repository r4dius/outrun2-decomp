#pragma once
#include "render/vertex_lighting.hpp"
#include "render/scene_raster_state.hpp"
#include <cstring>

namespace outrun::platform {
inline render::typed::Light pc_effect_light(const std::uint32_t words[26],bool enabled) {
    render::typed::Light light;
    light.enabled=enabled;
    using Kind=render::typed::LightKind;
    light.kind=words[0]==3u?Kind::Directional:words[0]==2u?Kind::Spot:Kind::Point;
    auto copy=[&](auto& dest,unsigned first,unsigned count){
        std::memcpy(dest.data(),words+first,count*sizeof(float));
    };
    copy(light.diffuse,1,4);
    copy(light.specular,5,4);
    copy(light.ambient,9,4);
    copy(light.position,13,3);
    copy(light.direction,16,3);
    std::memcpy(&light.range,words+19,sizeof(float));
    std::memcpy(&light.falloff,words+20,sizeof(float));
    copy(light.attenuation,21,3);
    std::memcpy(&light.theta,words+24,sizeof(float));
    std::memcpy(&light.phi,words+25,sizeof(float));
    return light;
}

inline render::typed::MaterialColours pc_effect_material(const float values[17]) {
    return {{values[0],values[1],values[2],values[3]},
            {values[4],values[5],values[6],values[7]},
            {values[8],values[9],values[10],values[11]},
            {values[12],values[13],values[14],values[15]},values[16]};
}

inline render::VertexLightingOptions pc_effect_lighting_options(const render::EffectRasterState& state) {
    using Source=render::VertexColourSource;
    const auto source=[&](unsigned index){
        if(!state.colour_vertex)return Source::Material;
        const auto word=state.colour_sources[index];
        return word==1u?Source::Diffuse:word==2u?Source::Specular:Source::Material;
    };
    const auto ambient=state.ambient;
    return {{float((ambient>>16)&255u)/255.f,float((ambient>>8)&255u)/255.f,float(ambient&255u)/255.f,0.f},
            source(0),source(1),source(2),source(3),state.normalize_normals!=0u,state.local_viewer!=0u,state.specular!=0u};
}

inline render::VertexLightingOptions pc_effect_lighting_options(const std::array<std::uint32_t,256>& words) {
    render::EffectRasterState state;
    state.ambient=words[139];
    state.colour_vertex=words[141];state.local_viewer=words[142];state.normalize_normals=words[143];
    state.specular=words[29];
    for(unsigned i=0;i<4;++i)state.colour_sources[i]=words[145u+i];
    return pc_effect_lighting_options(state);
}

inline render::VertexLighting& pc_scene_effect_lighting() {
    static thread_local render::VertexLighting lighting;
    return lighting;
}
}
