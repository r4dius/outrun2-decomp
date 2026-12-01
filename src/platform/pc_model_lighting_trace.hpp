#pragma once

#if defined(OR2_DEV_REPLAY) && OR2_GAMEPLAY_DIAGNOSTICS
#include "platform/pc_d3d9_state.hpp"
#include "platform/pc_pmt_records.hpp"
#include "platform/render_worker.hpp"
#include "render/native_model_parameters.hpp"
#include "render/typed_renderer.hpp"
#include "system/dev_hooks.hpp"
#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <type_traits>

namespace outrun::platform::model_lighting_trace {

namespace t = render::typed;

// Frame numbers are replay input samples. This diagnostic reads only the serial
// main-pass scene. Keep it disabled in timing runs.
inline std::atomic<unsigned> replay_sample{};
inline unsigned selected_frame(){
    const auto frame=OR2_ENV_COUNT("OR2_TYPED_LIGHT_FRAME");
    if(!frame||render_worker_running())return 0;
    return replay_sample.load(std::memory_order_relaxed)==frame?frame:0;
}

inline unsigned selected_bank(){
    const auto bank=OR2_ENV_COUNT("OR2_TYPED_LIGHT_BANK");
    return bank?bank:2u;
}

struct DrawId {
    unsigned frame,bank,object,node,mesh,group,material,pass;
};

inline DrawId draw_id(unsigned frame,const pmt_records::DrawEntry& entry,unsigned group,unsigned material,unsigned pass){
    return {frame,entry.resource,entry.object,entry.node,entry.mesh,group,material,pass};
}

inline constexpr std::array<unsigned,20> VertexConstants{9,10,16,17,18,19,20,21,26,27,32,37,68,69,70,71,72,73,74,75};

template<class Read>
void write(const char* route,const DrawId& id,const char* kind,unsigned inputs,Read read){
    std::ostringstream line;
    line<<"[model lighting] "<<route<<' '<<id.frame<<' '<<id.bank<<' '<<id.object<<' '<<id.node<<' '
        <<id.mesh<<' '<<id.group<<' '<<id.material<<' '<<id.pass<<' '<<kind<<std::hex;
    for(unsigned k=0;k<inputs;++k){
        const auto value=read(k);
        for(const auto word:value){
            if constexpr(std::is_floating_point_v<decltype(word)>)line<<' '<<d3d9::u(word);
            else line<<' '<<word;
        }
    }
    std::fprintf(stderr,"%s\n",line.str().c_str());
}

using Words=std::array<std::uint32_t,4>;

inline void reference(const DrawId& id,const PcD3D9StateDevice& state){
    write("reference",id,"vs",VertexConstants.size(),[&](unsigned i){return state.vs_constants[VertexConstants[i]];});
    write("reference",id,"ps",state.ps_constants.size(),[&](unsigned i){return state.ps_constants[i];});
    const auto& r=state.render;
    using namespace d3d9;
    const std::array<Words,4> raster{{
        {r[RS_ZENABLE],r[RS_ZWRITEENABLE],r[RS_ZFUNC],r[RS_CULLMODE]},
        {r[RS_ALPHATESTENABLE],r[RS_ALPHAFUNC],r[RS_ALPHAREF],r[RS_COLORWRITEENABLE]},
        {r[RS_ALPHABLENDENABLE],r[RS_SRCBLEND],r[RS_DESTBLEND],r[RS_BLENDOP]},
        {r[RS_FOGENABLE],r[RS_SEPARATEALPHABLENDENABLE],r[RS_STENCILENABLE],r[RS_DEPTHBIAS]}
    }};
    write("reference",id,"raster",raster.size(),[&](unsigned i){return raster[i];});
    write("reference",id,"samplers",12u,[&](unsigned i){
        const auto stage=i/3u;
        const auto& s=state.sampler[stage];
        switch(i%3u){
        case 0u:return Words{state.textures[stage]!=0u,s[SAMP_ADDRESSU],s[SAMP_ADDRESSV],s[SAMP_ADDRESSW]};
        case 1u:return Words{s[SAMP_MAGFILTER],s[SAMP_MINFILTER],s[SAMP_MIPFILTER],s[SAMP_MAXANISOTROPY]};
        default:return Words{s[SAMP_MIPMAPLODBIAS],s[SAMP_MAXMIPLEVEL],s[SAMP_BORDERCOLOR],0u};
        }
    });
}

inline void candidate(const DrawId& id,const t::PassBlock& pass,const t::MaterialDesc& material,
        const t::ModelSubmission& batch,unsigned instance_index){
    const auto& instance=batch.instances[instance_index];
    const auto& colour=batch.colours[instance.colour];
    const auto& transform=batch.transforms[instance.transform];
    const auto& coordinates=batch.texture_coordinates[instance.texture_coordinates];
    const auto reflection=unsigned(material.reflection_colour_source);
    const auto& light=pass.lights[0];
    const std::array<t::Vector,12> lighting{
        reflection?pass.reflection_colours[reflection-1u]:material.reflection_colour,
        pass.reflection_projection,colour.lighting_scale,transform.object_eye,
        colour.material.diffuse,colour.material.ambient,colour.material.emissive,
        colour.light_colours==t::ColourRecord::LightColours::ScaledSpecular?light.scaled_specular:light.diffuse,
        pass.environment_diffuse,pass.environment_ambient,colour.material_light_specular[0],
        transform.object_light_directions[0]};
    write("candidate",id,"vs",VertexConstants.size(),[&](unsigned i){
        if(i<lighting.size())return lighting[i];
        const auto offset=i-unsigned(lighting.size());
        const auto* row=coordinates.matrices[offset/4u].data()+4u*(offset%4u);
        return t::Vector{row[0],row[1],row[2],row[3]};
    });
    write("candidate",id,"ps",8u,[&](unsigned i){
        if(material.model_function.pixel.fixed_function&&i<3u)return colour.ambient_terms[i];
        if(i<6u)return colour.layer_colours[i/2u][i%2u];
        return i==7u?colour.final_stage_colour:t::Vector{};
    });
    // Express native requests in the same field order and numeric units as the reference.
    const auto& r=material.raster;
    const auto blend=[](t::BlendFactor factor){
        const auto value=unsigned(factor);
        return value>=unsigned(t::BlendFactor::Constant)?value+3u:value+1u;
    };
    auto cull=unsigned(r.cull)+1u;
    if(instance.style.mirrored&&cull>1u)cull=5u-cull;
    const std::array<Words,4> raster{{
        {r.depth_test,r.depth_write,unsigned(r.depth_comparison)+1u,cull},
        {r.alpha_test,unsigned(r.alpha_comparison)+1u,render::native_model_alpha_reference(material,pass.reflection_alpha),r.colour_write},
        {r.blend,blend(r.source_blend),blend(r.destination_blend),unsigned(r.blend_operation)+1u},
        {material.variant.fog,0u,r.stencil,d3d9::u(r.depth_bias)}
    }};
    write("candidate",id,"raster",raster.size(),[&](unsigned i){return raster[i];});
    write("candidate",id,"samplers",12u,[&](unsigned i){
        const auto stage=i/3u;
        const auto& s=material.samplers[stage];
        const bool bound=material.textures[stage].valid()||
            (instance.bindings!=t::NoIndex&&batch.bindings[instance.bindings].textures[stage].valid());
        const auto filter=[&](t::Filter value){return value==t::Filter::Point?1u:s.anisotropy>1u?3u:2u;};
        switch(i%3u){
        case 0u:return Words{bound,unsigned(s.u)+1u,unsigned(s.v)+1u,unsigned(s.w)+1u};
        case 1u:return Words{filter(s.magnification),filter(s.minimum),unsigned(s.mip),s.anisotropy};
        default:return Words{d3d9::u(s.lod_bias),0u,s.border_colour,0u};
        }
    });
}

}
#endif
