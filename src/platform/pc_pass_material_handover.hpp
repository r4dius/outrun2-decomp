#pragma once
#include "platform/pc_pass_material_evaluate.hpp"

namespace outrun::platform {
// Accumulate actual last writes while the output owner evaluates accepted
// draws. The final handover consumes this once; it never interprets the source
// material list again. Source-history fields are already in SceneHistory/state.
struct PcPassMaterialHandover {
    PcPassMaterialWrites source;
    PcPassBuiltBlock block;
    PcSceneMaterialUniforms colour;
    bool colour_written{},ambient_written{},light_written{},half_light{},reflection_written{};
    std::array<native_course_api::SceneVector,3> ambient{};
    std::uint32_t pixel_colour_mask{};
    bool alpha_written{};
    std::uint32_t colour_write{},alpha_reference{};
    void append_source(const PcPassMaterialWrites& writes)noexcept{
        for(unsigned s=0;s<4u;++s)if(writes.texture_matrix_mask&(1u<<s))source.texture_matrix[s]=writes.texture_matrix[s];
        source.texture_matrix_mask|=writes.texture_matrix_mask;source.bump_mask|=writes.bump_mask;
        source.clear_animation_latches=source.clear_animation_latches||writes.clear_animation_latches;
    }
    void append(const PcPassMaterialResult& result)noexcept{
        if(result.block.rebuilt)block=result.block;
        append_source(result.source);
        if(result.colour_written){colour=result.colour;colour_written=true;}
        if(result.ambient_written){ambient=result.colour.ambient_pixel;ambient_written=true;}
        if(result.pixel.light_colours){light_written=true;half_light=result.pixel.half_light;}
        reflection_written=reflection_written||result.reflection_written;
        pixel_colour_mask|=result.pixel_colour_mask;
        if(result.pixel.alpha_state){alpha_written=true;colour_write=result.pixel.colour_write;alpha_reference=result.pixel.alpha_reference;}
    }
};
inline void pc_pass_restore_built_block(const PcPassBuiltBlock& from,render_state::CombinerBlock& to)noexcept{
    // Only when an actual source rebuild occurred; fixed-mode stage changes
    // alone must not replace the original stale block. Reserved words survive.
    if(!from.rebuilt)return;
    for(unsigned k=0;k<9u;++k){
        if(k<from.descriptor.slots){const auto& e=from.descriptor.instruction[k];const auto stage=from.descriptor.constant_stage[k];
            to.colour_op[k]=e.colour_op;to.colour_arg[k]=e.colour_arg;to.alpha_op[k]=e.alpha_op;to.alpha_arg[k]=e.alpha_arg;
            to.constant_a[k]=from.packed[2u*stage];to.constant_b[k]=from.packed[2u*stage+1u];
        }else{to.colour_op[k]=to.colour_arg[k]=to.alpha_op[k]=to.alpha_arg[k]=to.constant_a[k]=to.constant_b[k]=0u;}
    }
    to.slots=from.descriptor.slots|0x11100u;to.bound_mask=from.descriptor.bound_mask;
}
}
