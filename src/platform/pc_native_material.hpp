#pragma once
// Pure mode-zero program compilation for persistent course materials. No
// compatibility setter or GPU device call is needed to derive this program.
#include "platform/pc_native_course.hpp"
#include "platform/pc_native_submission.hpp"
#include "platform/pc_d3d9_state.hpp"
#include "platform/pc_pixel_program.hpp"
#include "platform/pc_render_state.hpp"
#include "driving/pc_x87.hpp"

namespace outrun::platform {
struct PcNativePixelContext {
    // Stages 3/4 belong to the pass, not the three PMT material layers. Capture
    // their structure once per context; packed constant values remain live.
    std::array<render_state::CombinerStage,2> tail{};
    std::uint32_t stage3_bound{};
    bool pixel14{},glow{},xbox_lighting{};
    // LIGHTING Arcade (xbox_lighting_requested): arcade materials restore the light range; PC clips it at 1.
    bool arcade_light_range{true};
};
inline bool pc_native_material_pixel_pipeline(const PcNativeCourseMaterial& source,
        const PcNativePixelContext& context,render_state::PixelPipeline& pipeline,
        std::uint32_t& variant)noexcept{
    if(!source.material_compiled||!source.shader.vertex_shader||!source.shader.declaration||context.stage3_bound>1u)return false;
    const bool restore=(source.arcade_lighting&&context.arcade_light_range)||context.xbox_lighting;
    const bool half=restore&&source.shader.keeps_light_state==1u;
    // The material compiler admits exactly stage-mode 4. The original mode
    // selection promotes it to mode 5 when this shader requests half lighting.
    pipeline={};
    pipeline.stage[0].colour_count=pipeline.stage[0].alpha_count=1;
    auto& first=pipeline.stage[0].entry[0];
    first.colour_op=0x08040000u;first.colour_arg=half?0x100c0u:0xc0u;
    first.alpha_op=0x18141010u;first.alpha_arg=0xc0u;
    pipeline.texture[0].bound=1;
    for(unsigned stage=1;stage<3;++stage){
        pipeline.stage[stage].alpha_count=1;
        pipeline.stage[stage].entry[0].alpha_op=0x1c301010u;
        pipeline.stage[stage].entry[0].alpha_arg=0xc0u;
    }
    pipeline.stage[3]=context.tail[0];pipeline.stage[4]=context.tail[1];
    pipeline.texture[3].bound=context.stage3_bound;
    variant=(context.pixel14?1u:0u)|(context.glow?2u:0u)|(restore?4u:0u)|(source.arcade_lighting?8u:0u);
    const bool skip=!context.glow&&((source.material_program.material.layer[0].flags>>8)&1u);
    // Source admission and the retained pass structures must fit the original
    // nine-slot linker. The runtime's broader material path remains the fallback.
    unsigned slots=0;
    for(unsigned stage=0;stage<5;++stage){
        if(skip&&stage==4u)continue;
        const auto& s=pipeline.stage[stage];
        if(s.colour_count>9u||s.alpha_count>9u)return false;
        slots+=std::max(s.colour_count,s.alpha_count);
    }
    if(slots>9u)return false;
    // This helper cannot throw after the explicit structure bounds above.
    pc_pixel_program_build_block(pipeline,skip);
    return true;
}
inline std::vector<std::uint32_t> pc_native_material_pixel_tokens(const PcNativeCourseMaterial& source,
        const PcNativePixelContext& context){
    render_state::PixelPipeline pipeline;std::uint32_t variant{};
    if(!pc_native_material_pixel_pipeline(source,context,pipeline,variant))return {};
    return pc_pixel_program_tokens(pipeline,variant);
}
struct PcNativeMaterialColours {
    std::array<std::array<float,4>,3> vertex{}; // C18, C19, C20.
    std::array<std::array<float,4>,5> specular{}; // C32..C36; mask selects live lights.
    std::array<float,4> stack{};
    std::uint32_t light_mask{},exposure{};
};
// Material colours remain immutable for the loaded generation. Dynamic lights,
// pass alpha scale and the retained no-light stack are explicit inputs.
inline PcNativeMaterialColours pc_native_material_colours(const std::array<float,18>& m,
        const render_state::TransformState& transform,std::uint32_t alpha_scale,
        std::array<float,4> stack){
    using X=driving::X87Render;
    const auto st=[](X value){return driving::x87_float(value);};
    PcNativeMaterialColours result;
    std::memcpy(result.vertex[0].data(),m.data(),16);
    std::memcpy(result.vertex[1].data(),m.data()+4,16);
    std::memcpy(result.vertex[2].data(),m.data()+12,16);
    stack[3]=m[16];
    for(int k=4;k>=0;--k){
        if(!transform.light_enabled[k])continue;
        const auto& light=transform.light[k];
        stack[0]=st(X(render_state::f32(light.specular[0]))*m[8]);
        stack[1]=st(X(m[9])*render_state::f32(light.specular[1]));
        stack[2]=st(X(render_state::f32(light.specular[2]))*m[10]);
        result.specular[k]=stack;result.light_mask|=1u<<k;
    }
    result.stack=stack;
    const X alpha=((X(m[17])+1.0f)*0.25f)*render_state::f32(alpha_scale)*255.0f;
    auto exposure=std::uint32_t(driving::x87_ftol32(alpha));
    if(exposure<1u)exposure=1;else if(exposure>255u)exposure=255;
    result.exposure=exposure;return result;
}

struct PcNativeMaterialPolicy {
    std::uint32_t fog_enable{},anisotropy{};
    bool anisotropic_min{},anisotropic_mag{};
    std::uint32_t draw_flags{}; // Mirrored/near-view instances keep the compatibility path.
};
inline bool pc_native_material_program(const PcNativeCourseMaterial& source,
        const PcNativeMaterialPolicy& policy,std::uint32_t object,std::uint32_t material,
        std::uint32_t pixel_shader,native_course_api::MaterialProgram& result){
    if(!source.material_compiled||!source.shader.vertex_shader||!source.shader.declaration||!pixel_shader||policy.draw_flags)return false;
    using namespace d3d9;
    result={};result.object=object;result.material=material;
    result.vertex_shader=source.shader.vertex_shader;result.declaration=source.shader.declaration;result.pixel_shader=pixel_shader;
    const auto& prepared=source.material_program;const auto flags=prepared.material.flags;
    const auto state=[&](std::uint32_t index,std::uint32_t value){result.render_mask[index/32u]|=1u<<(index%32u);result.render[index]=value;};
    state(RS_SPECULARENABLE,flags&1u);state(RS_CULLMODE,(flags&2u)?CULL_NONE:CULL_CW);
    // DEPTHBIAS is deliberately not an immutable material state: the original
    // writer updates it only when bit 3 changes, retaining the previous value
    // when just the magnitude bits change. The producer must carry that cursor.
    // Facade reflection adds a separate draw-local adjustment afterwards.
    state(RS_FOGENABLE,flags&16u?0u:policy.fog_enable);
    state(RS_SRCBLEND,prepared.source_blend);state(RS_DESTBLEND,prepared.destination_blend);state(RS_BLENDOP,prepared.blend_operation);
    auto& sampler=result.samplers[0];
    sampler[SAMP_ADDRESSU]=prepared.address_u;sampler[SAMP_ADDRESSV]=prepared.address_v;sampler[SAMP_ADDRESSW]=1;
    sampler[SAMP_MIPMAPLODBIAS]=prepared.material.layer[0].lod_bias;sampler[SAMP_MAXANISOTROPY]=1;
    if(policy.anisotropy>1u&&prepared.filter>=2u){sampler[SAMP_MAXANISOTROPY]=policy.anisotropy;sampler[SAMP_MAGFILTER]=sampler[SAMP_MINFILTER]=3;}
    else if(prepared.filter<3u)sampler[SAMP_MAGFILTER]=sampler[SAMP_MINFILTER]=prepared.filter;
    else{sampler[SAMP_MAGFILTER]=policy.anisotropic_mag?3u:2u;sampler[SAMP_MINFILTER]=policy.anisotropic_min?3u:2u;}
    sampler[SAMP_MIPFILTER]=policy.anisotropy>1u&&prepared.mip_filter==1u?2u:prepared.mip_filter;
    // Texture handles are resolved/retained by owner publication. This pure
    // compiler intentionally knows no device namespace or global redirect table.
    return true;
}

inline std::uint32_t pc_native_material_depth_bias(std::uint32_t flags,
        std::uint32_t previous_flags,std::uint32_t previous_bias,float unit){
    if(!((flags^previous_flags)&8u))return previous_bias;
    if(!(flags&8u))return render_state::bits(0.f);
    using X=driving::X87Render;
    return render_state::bits(driving::x87_float(-(X(std::int32_t((flags>>23)&15u))*unit)));
}

inline std::array<float,4> pc_native_material_exposure_constant(std::uint32_t exposure,
        bool arcade,float pc_byte_scale){
    if(arcade)return {0.f,0.f,0.f,exposure==255u?0.f:float(exposure)/255.f};
    using X=driving::X87Render;
    return {0.f,0.f,0.f,driving::x87_float(X(std::int32_t(exposure))*pc_byte_scale)};
}

}
