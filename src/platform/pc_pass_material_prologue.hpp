#pragma once
#include "platform/pc_pass_material_program.hpp"

namespace outrun::platform {
struct PcPassPixelTailCarry {
    std::array<PcPassTailStage,2> tail_stage3_to4{};
    std::uint32_t stage3_bound{};
};
inline bool pc_pass_capture_foreign_program(PcPassPixelTailCarry& foreign,
        const render_state::PixelPipeline& pixel)noexcept{
    if(pixel.texture[3].bound>1u)return false;
    auto result=foreign;result.stage3_bound=pixel.texture[3].bound;
    for(unsigned s=3u;s<5u;++s){const auto& source=pixel.stage[s];auto& target=result.tail_stage3_to4[s-3u];
        if(source.colour_count>9u||source.alpha_count>9u)return false;
        target.colour_count=source.colour_count;target.alpha_count=source.alpha_count;
        target.colour_mode=pixel.colour_mode[s];target.alpha_mode=pixel.alpha_mode[s];
        target.packed_a=source.entry[0].constant_a;target.packed_b=source.entry[0].constant_b;
        for(unsigned k=0;k<std::max(source.colour_count,source.alpha_count);++k){const auto& e=source.entry[k];
            target.instruction[k]={e.colour_op,e.colour_arg,e.alpha_op,e.alpha_arg};}
    }
    foreign=result;return true;
}
inline void pc_pass_apply_pixel_prologue(native_course_api::SceneHistory& h,PcPassPixelTailCarry& foreign,
        const native_course_api::ScenePass& pass)noexcept{
    // blend_40ae80: source mode 12 is unconditional, including Carry. Material
    // alpha scale/write/ref are the explicit ScenePass inputs, not history.
    h.applied_pixel_mode=12u;
    auto& stage=foreign.tail_stage3_to4[1];auto& first=stage.instruction[0];
    if(pass.material_alpha_test){
        const auto op=pass.material_alpha_reference>=0x80u?0x10101230u:0x1c301010u;
        const auto arg=pass.material_alpha_reference>=0x80u?0x4c00u:0xc0u;
        if(stage.alpha_count==1u&&first.alpha_op==op&&first.alpha_arg==arg)return;
        stage.alpha_count=1u;first.alpha_op=op;first.alpha_arg=arg;stage.alpha_mode=0x1bu;h.pixel_dirty=1u;return;
    }
    if(stage.alpha_mode==3u)return;
    stage.alpha_mode=3u;stage.alpha_count=1u;first.alpha_op=0x1c301010u;first.alpha_arg=0xc0u;h.pixel_dirty=1u;
}
inline void pc_pass_apply_prologue_result(native_course_api::SceneHistory& h,bool pass_pixel_dirty_delta)noexcept{
    // Agreed packet adapter: Begin captures the actual post-pass_404600 tail
    // and a before/after tuple/mode delta. Never copy its potentially stale
    // overall px.dirty over the predicted material history.
    h.applied_pixel_mode=12u;if(pass_pixel_dirty_delta)h.pixel_dirty=1u;
}
inline bool pc_pass_restore_tail_program(render_state::PixelPipeline& pixel,const PcNativePixelContext& context,
        std::uint32_t alpha_mode4)noexcept{
    if(context.stage3_bound>1u)return false;
    for(const auto& stage:context.tail)if(stage.colour_count>9u||stage.alpha_count>9u)return false;
    for(unsigned k=0;k<2u;++k){const auto& source=context.tail[k];auto& target=pixel.stage[k+3u];
        target.colour_count=source.colour_count;target.alpha_count=source.alpha_count;
        for(unsigned n=0;n<source.colour_count;++n){target.entry[n].colour_op=source.entry[n].colour_op;target.entry[n].colour_arg=source.entry[n].colour_arg;}
        for(unsigned n=0;n<source.alpha_count;++n){target.entry[n].alpha_op=source.entry[n].alpha_op;target.entry[n].alpha_arg=source.entry[n].alpha_arg;}
    }
    pixel.texture[3].bound=context.stage3_bound;pixel.alpha_mode[4]=alpha_mode4;
    // Source packed constants belong to the current colour carry, not the old
    // publication policy. Do not copy entry.constant_a/b here.
    return true;
}
inline PcNativePixelContext pc_pass_pixel_context(const PcPassPixelTailCarry& foreign,
        const PcNativePixelContext& policy)noexcept{
    auto result=policy;result.stage3_bound=foreign.stage3_bound;
    for(unsigned s=0;s<2u;++s){auto& target=result.tail[s];const auto& source=foreign.tail_stage3_to4[s];
        target={};target.colour_count=source.colour_count;target.alpha_count=source.alpha_count;
        target.entry[0].constant_a=source.packed_a;target.entry[0].constant_b=source.packed_b;
        for(unsigned k=0;k<std::max(source.colour_count,source.alpha_count)&&k<9u;++k){const auto& e=source.instruction[k];
            target.entry[k].colour_op=e.colour_op;target.entry[k].colour_arg=e.colour_arg;
            target.entry[k].alpha_op=e.alpha_op;target.entry[k].alpha_arg=e.alpha_arg;}
    }
    return result;
}
}
