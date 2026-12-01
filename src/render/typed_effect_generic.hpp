#pragma once
// The generic effect cascade program (tools/generate_switch_typed_shaders.py generic_cascade_pixel): one native
// program per vertex kind (world quads, screen quads with 1..4 texture sets) that evaluates ANY Direct3D 9
// fixed-function stage cascade from the material record (typed_gpu_abi.hpp packs the stage words of a fixed-function
// effect material), so an effect material whose specialised cascade program is not in the catalogue is still drawn by
// the same arithmetic instead of being refused. The specialised program stays the first choice (the backends look up
// the material's own key first); this one is the catalogue's completeness guarantee for effect cascades.
#include "render/typed_renderer.hpp"
#include <cstdint>

namespace outrun::render::typed {
// Effect ids of the particle / 2D programs (pc_typed_particles.hpp): world / screen cascade, and their generic forms.
inline constexpr std::uint8_t EffectWorldCascadeId=7,EffectScreenCascadeId=8,EffectWorldGenericId=11,EffectScreenGenericId=12;

// The texture sets of a material's vertex layout.
inline unsigned layout_texture_sets(const MaterialDesc& d){
    unsigned sets=0;
    for(unsigned k=0;k<d.layout.count&&k<d.layout.elements.size();++k)
        if(d.layout.elements[k].semantic==VertexSemantic::TexCoord)++sets;
    return sets;
}
// The descriptor of the generic program for `d` (a fixed-function cascade effect material), or false. Its key is
// computed by the backend's typed_program_key like any other material, and matches the generator's descriptor
// "Effect 9 v 1 <11|12> <sets> 0 0 p 0 15 1 0 0 0 0".
inline bool generic_effect_desc(const MaterialDesc& d,MaterialDesc& out){
    const auto& f=d.model_function;
    if(d.program!=ProgramKind::Particles||f.vertex.family!=AuthoredVertexFamily::Fixed||!f.pixel.fixed_function)return false;
    const bool world=f.vertex.function==EffectWorldCascadeId;
    if(!world&&f.vertex.function!=EffectScreenCascadeId)return false;
    const unsigned sets=world?1u:layout_texture_sets(d);
    if(!sets||sets>4u)return false;
    out=d;
    auto& g=out.model_function;
    g.vertex.function=world?EffectWorldGenericId:EffectScreenGenericId;
    g.vertex.configuration=sets;g.vertex.arcade_lighting=false;g.vertex.double_side_fix=false;
    g.pixel.count=0;g.pixel.instructions={};g.pixel.texture_mask=15u;g.pixel.fixed_function=1;
    g.pixel.extended_precision=false;g.pixel.glow=false;g.pixel.restore_light_range=false;g.pixel.arcade_lighting=false;
    return true;
}
}
