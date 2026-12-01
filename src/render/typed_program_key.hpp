#pragma once
#include "render/typed_renderer.hpp"

namespace outrun::render::typed {

// Canonical FNV-1a byte order shared with tools/generate_switch_typed_shaders.py.
inline std::uint32_t authored_program_key(const MaterialDesc& descriptor){
    std::uint32_t hash=2166136261u;
    const auto byte=[&](std::uint32_t value){hash=(hash^(value&255u))*16777619u;};
    const auto word=[&](std::uint32_t value){for(unsigned k=0;k<4u;++k)byte(value>>(8u*k));};
    const auto& vertex=descriptor.model_function.vertex;
    const auto& pixel=descriptor.model_function.pixel;
    byte(unsigned(descriptor.program));
    byte(unsigned(vertex.family));
    byte(vertex.function);
    word(vertex.configuration);
    byte(vertex.arcade_lighting);
    byte(vertex.double_side_fix);
    byte(pixel.count);
    for(unsigned k=0;k<pixel.count&&k<pixel.instructions.size();++k){
        const auto& instruction=pixel.instructions[k];
        word(instruction.colour_operation);
        word(instruction.colour_arguments);
        word(instruction.alpha_operation);
        word(instruction.alpha_arguments);
        byte(instruction.constant_layer);
    }
    byte(pixel.texture_mask);
    byte(pixel.fixed_function);
    byte(pixel.extended_precision);
    byte(pixel.glow);
    byte(pixel.restore_light_range);
    byte(pixel.arcade_lighting);
    return hash;
}

inline std::uint32_t authored_program_variant_key(std::uint32_t base,bool alpha_test,unsigned cube_mask){
    for(const unsigned byte:{alpha_test?1u:0u,cube_mask&15u})base=(base^byte)*16777619u;
    return base;
}

}
