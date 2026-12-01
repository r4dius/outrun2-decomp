#pragma once
#include "platform/pc_pass_material_program.hpp"

namespace outrun::platform {
struct PcPassPixelWrites {
    bool bind{},light_colours{},half_light{},alpha_state{};
    std::uint32_t shader{},colour_write{},alpha_reference{};
    PcPassProgramRef prepared_program;
};
inline void pc_pass_light_colours(PcPassMaterialState& state,native_course_api::SceneHistory& h,
        bool on,PcPassPixelWrites& writes)noexcept{
    if(on&&h.specular_variant){
        if(h.specular_colours&&!state.restore_light_range)return;
        h.specular_colours=1u;writes.light_colours=true;writes.half_light=true;return;
    }
    if(!h.specular_colours)return;
    h.specular_colours=0u;writes.light_colours=true;writes.half_light=false;
}
inline bool pc_pass_apply_pixel(PcPassMaterialState& state,native_course_api::SceneHistory& h,
        const native_course_api::SceneMaterial& material,const native_course_api::ScenePass& pass,
        const PcNativePixelContext& context,const PcPassPublishedProgram* programs,std::size_t program_count,
        PcPassProgramRef fixed_prepared_program,PcPassPixelWrites& writes,PcPassBuiltBlock* built=nullptr){
    using namespace native_course_api;
    const auto variant=(material.policy_flags&Pixel14?1u:0u)|(material.policy_flags&Glow?2u:0u)|
        (state.restore_light_range?4u:0u)|(material.policy_flags&ArcadeLighting?8u:0u);
    const auto skip=unsigned(bool(material.policy_flags&SkipFinalAlpha));
    if(h.pixel_skip_final!=skip||h.pixel_variant!=variant)h.pixel_dirty=1u;
    h.pixel_skip_final=skip;h.pixel_variant=variant;
    if(!state.pixel_mode){
        if(h.pixel_dirty){
            PcPassProgramDescriptor descriptor;
            if(!pc_pass_program_descriptor(state,h,context,bool(skip),variant,descriptor))return false;
            const auto* program=pc_pass_program_find(descriptor,programs,program_count);
            if(!program||!program->shader||!program->prepared.valid())return false;
            if(built){built->descriptor=descriptor;built->rebuilt=true;}
            state.logical_shader=state.bound_shader=program->shader;
            state.prepared_program=program->prepared;
            state.exposure_program=program->exposure;state.exposure_known=true;
            writes.bind=true;writes.shader=program->shader;writes.prepared_program=program->prepared;
            pc_pass_light_colours(state,h,true,writes);h.applied_pixel_mode=0u;h.pixel_dirty=0u;
        }
        if(!state.prepared_program.valid())return false;
        if(!pass.material_alpha_test)return true;
        // An unchanged incoming program needs certified exposure provenance too.
        if((material.policy_flags&Glow)&&!state.exposure_known)return false;
        writes.alpha_state=true;writes.colour_write=skip?pass.material_colour_write_rgb:pass.material_colour_write;
        writes.alpha_reference=material.policy_flags&Glow?
            enhancements::sky_glow_alpha_ref(state.exposure_program,h.exposure):0x80u;
        return true;
    }
    if(h.applied_pixel_mode==state.pixel_mode)return state.prepared_program.valid();
    if(((material.source_flags>>19)&15u)!=state.pixel_mode||!material.source_pixel_shader||!fixed_prepared_program.valid())return false;
    state.bound_shader=material.source_pixel_shader;writes.bind=true;writes.shader=material.source_pixel_shader;
    // The endpoint must resolve the fixed handle before this helper. A fixed
    // bind cannot accidentally retain the previous combiner's prepared ID.
    state.prepared_program=fixed_prepared_program;writes.prepared_program=fixed_prepared_program;
    pc_pass_light_colours(state,h,false,writes);
    const auto previous=h.applied_pixel_mode;
    if((previous==0u||previous==12u)&&pass.material_alpha_test){
        writes.alpha_state=true;writes.colour_write=pass.material_colour_write_rgb;
        writes.alpha_reference=pass.material_alpha_reference;
    }
    h.applied_pixel_mode=state.pixel_mode;h.pixel_dirty=1u;return true;
}
inline bool pc_pass_certify_clean_seed(PcPassMaterialState& state,const native_course_api::SceneHistory& h,
        const PcNativePixelContext& context,const PcPassPublishedProgram* programs,std::size_t count,
        bool incoming_exposure_known,bool incoming_exposure)noexcept{
    if(!state.valid)return false;
    if(state.pixel_mode||h.pixel_dirty)return false; // fixed/dirty seed certified separately by owner
    PcPassProgramDescriptor descriptor;
    if(!pc_pass_program_descriptor(state,h,context,bool(h.pixel_skip_final),h.pixel_variant,descriptor))return false;
    const auto* program=pc_pass_program_find(descriptor,programs,count);
    if(!program||!program->shader||!program->prepared.valid()||
            program->shader!=state.logical_shader||program->shader!=state.bound_shader)return false;
    if(incoming_exposure_known&&incoming_exposure!=program->exposure)return false;
    state.prepared_program=program->prepared;state.exposure_known=true;state.exposure_program=program->exposure;return true;
}
inline bool pc_pass_certify_fixed_seed(PcPassMaterialState& state,const native_course_api::SceneHistory& h,
        std::uint32_t fixed_handle,PcPassProgramRef prepared,bool exposure_known,bool exposure)noexcept{
    if(!state.valid||!state.pixel_mode||state.pixel_mode>=12u||h.applied_pixel_mode!=state.pixel_mode||
            !fixed_handle||state.bound_shader!=fixed_handle||!prepared.valid())return false;
    state.prepared_program=prepared;state.exposure_known=exposure_known;state.exposure_program=exposure;return true;
}
// Read-only seed capture. Program certification stays with publication owner:
// clean mode-zero requires both actual logical/bound handles to match the
// reached descriptor; retained fixed-mode bindings require a prepared handle.
inline bool pc_pass_capture_material_state(PcPassMaterialState& out,const render_state::PixelPipeline& pixel,
        const render_state::TransformState& transform,bool restore,std::uint32_t logical_shader,
        std::uint32_t bound_shader,const std::array<PcPassBumpMatrix,3>& bump)noexcept{
    PcPassMaterialState result;result.pixel_mode=pixel.mode;result.logical_shader=logical_shader;
    result.bound_shader=bound_shader;result.restore_light_range=restore;result.bump=bump;
    for(unsigned s=0;s<4u;++s){auto& t=result.texture_transform[s];t.source_slot=render_state::load(transform.slot[2u+s]);
        t.type=transform.texture_matrix_type[s];t.mode=transform.texture_matrix_mode[s];t.eye=transform.texture_matrix_eye[s];
        if(pixel.texture[s].bound>1u)return false;
    }
    for(unsigned s=0;s<3u;++s){auto& target=result.source_stage[s];const auto& source=pixel.stage[s];
        if(source.colour_count>4u||source.alpha_count>4u)return false;
        target.colour_count=source.colour_count;target.alpha_count=source.alpha_count;
        for(unsigned k=0;k<std::max(source.colour_count,source.alpha_count);++k){const auto& e=source.entry[k];
            target.instruction[k]={e.colour_op,e.colour_arg,e.alpha_op,e.alpha_arg};}
    }
    result.valid=true;out=result;return true;
}
}
