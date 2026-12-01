#pragma once
#include "platform/pc_pass_material_transition.hpp"
#include "platform/pc_native_material.hpp"
#include "platform/pc_pixel_program.hpp"
#include "enhancements/sky_glow.hpp"
#include <vector>

namespace outrun::platform {
struct PcPassProgramDescriptor {
    // A native program key, not a mutable pixel/register image. Values are
    // already in original linker order; packed constant values are independent.
    std::array<PcPassSourceInstruction,9> instruction{};
    // Constant provenance is NOT shader identity. It records which source
    // stage supplied this slot if an actual original block build occurred.
    std::array<std::uint8_t,9> constant_stage{};
    std::uint32_t slots{},bound_mask{},variant{};
};
struct PcPassBuiltBlock {
    PcPassProgramDescriptor descriptor;
    std::array<std::uint32_t,10> packed{};
    bool rebuilt{};
};
inline bool operator==(const PcPassProgramDescriptor& a,const PcPassProgramDescriptor& b)noexcept{
    if(a.slots>9u||b.slots>9u||a.slots!=b.slots||a.bound_mask!=b.bound_mask||a.variant!=b.variant)return false;
    for(unsigned k=0;k<a.slots;++k){const auto& x=a.instruction[k];const auto& y=b.instruction[k];
        if(x.colour_op!=y.colour_op||x.colour_arg!=y.colour_arg||x.alpha_op!=y.alpha_op||x.alpha_arg!=y.alpha_arg)return false;}
    return true;
}
inline bool pc_pass_program_descriptor(const PcPassMaterialState& state,const native_course_api::SceneHistory& h,
        const PcNativePixelContext& context,bool skip,unsigned variant,PcPassProgramDescriptor& out)noexcept{
    if(!state.valid||context.stage3_bound>1u)return false;
    PcPassProgramDescriptor result;result.variant=variant;
    for(unsigned s=0;s<4u;++s){const auto bound=s==3u?context.stage3_bound:h.pixel_texture_bound[s];
        if(bound>1u)return false;result.bound_mask|=bound<<(s*5u);}
    for(unsigned s=0;s<5u;++s){
        if(skip&&s==4u)continue;
        const auto colours=s<3u?state.source_stage[s].colour_count:context.tail[s-3u].colour_count;
        const auto alphas=s<3u?state.source_stage[s].alpha_count:context.tail[s-3u].alpha_count;
        const auto count=std::max(colours,alphas),limit=s<3u?4u:9u;
        if(colours>limit||alphas>limit||count>9u-result.slots)return false;
        for(unsigned k=0;k<count;++k){result.constant_stage[result.slots]=std::uint8_t(s);auto& d=result.instruction[result.slots++];
            if(k<colours){if(s<3u){const auto& e=state.source_stage[s].instruction[k];d.colour_op=e.colour_op;d.colour_arg=e.colour_arg;}
                else{const auto& e=context.tail[s-3u].entry[k];d.colour_op=e.colour_op;d.colour_arg=e.colour_arg;}}
            else{d.colour_op=0xc200000u;d.colour_arg=0xc0u;}
            if(k<alphas){if(s<3u){const auto& e=state.source_stage[s].instruction[k];d.alpha_op=e.alpha_op;d.alpha_arg=e.alpha_arg;}
                else{const auto& e=context.tail[s-3u].entry[k];d.alpha_op=e.alpha_op;d.alpha_arg=e.alpha_arg;}}
            else{d.alpha_op=0x1c301010u;d.alpha_arg=0xc0u;}
        }
    }
    out=result;return true;
}
inline std::vector<std::uint32_t> pc_pass_program_tokens(const PcPassProgramDescriptor& descriptor){
    // Publication only. The source linker consumes named program words. This
    // temporary is never transported, retained as history or built per draw.
    render_state::PixelPipeline pipeline{};auto& block=pipeline.block;
    block.slots=descriptor.slots|0x11100u;block.bound_mask=descriptor.bound_mask;
    for(unsigned k=0;k<descriptor.slots;++k){const auto& e=descriptor.instruction[k];
        block.colour_op[k]=e.colour_op;block.colour_arg[k]=e.colour_arg;block.alpha_op[k]=e.alpha_op;block.alpha_arg[k]=e.alpha_arg;}
    return pc_pixel_program_tokens(pipeline,descriptor.variant);
}
inline bool pc_pass_program_exposure(const PcPassProgramDescriptor& descriptor)noexcept{
    for(unsigned k=0;k<descriptor.slots;++k){const auto& e=descriptor.instruction[k];
        if(enhancements::sky_glow_exposure_op(e.alpha_op,e.alpha_arg))return true;}
    return false;
}
struct PcPassPublishedProgram {
    PcPassProgramDescriptor descriptor;
    std::uint32_t shader{}; // retained compatibility token, separate native ID
    PcPassProgramRef prepared;
    bool exposure{};
    std::uint64_t descriptor_hash{};
};
inline std::uint64_t pc_pass_program_hash(const PcPassProgramDescriptor& descriptor)noexcept{
    std::uint64_t result=0xcbf29ce484222325ull;
    const auto word=[&](std::uint32_t value){result=(result^value)*0x100000001b3ull;};
    word(descriptor.slots);word(descriptor.bound_mask);word(descriptor.variant);
    for(unsigned k=0;k<descriptor.slots&&k<9u;++k){const auto& e=descriptor.instruction[k];
        word(e.colour_op);word(e.colour_arg);word(e.alpha_op);word(e.alpha_arg);}
    return result;
}
inline bool pc_pass_program_catalog_seal(std::vector<PcPassPublishedProgram>& programs){
    // Publication only. No mutation/reallocation of this catalog after seal.
    for(auto& p:programs){if(p.descriptor.slots>9u||!p.shader||!p.prepared.valid())return false;
        p.descriptor_hash=pc_pass_program_hash(p.descriptor);}
    std::sort(programs.begin(),programs.end(),[](const auto& a,const auto& b){return a.descriptor_hash<b.descriptor_hash;});
    return true;
}
inline const PcPassPublishedProgram* pc_pass_program_find(const PcPassProgramDescriptor& descriptor,
        const PcPassPublishedProgram* programs,std::size_t count)noexcept{
    // Immutable publication-time index. Hash collision candidates still require
    // exact equality; there is no material-table/full-descriptor scan per draw.
    if(!count||!programs||descriptor.slots>9u)return nullptr;
    const auto hash=pc_pass_program_hash(descriptor);
    const auto* end=programs+count;
    auto* p=std::lower_bound(programs,end,hash,[](const auto& a,std::uint64_t b){return a.descriptor_hash<b;});
    for(;p!=end&&p->descriptor_hash==hash;++p)if(p->descriptor==descriptor)return p;
    return nullptr;
}
inline bool pc_pass_compile_program(const native_course_api::SceneMaterial& material,
        const PcNativePixelContext& context,PcPassProgramDescriptor& descriptor,std::vector<std::uint32_t>& tokens){
    using namespace native_course_api;
    if(material.source_flags&0x780000u)return false;
    SceneHistory h;PcPassMaterialState state;state.valid=true;
    state.restore_light_range=bool(material.policy_flags&RestoreLightRange);
    h.specular_request=state.restore_light_range?material.light_request:0u;
    SceneInputs inputs;bool dirty=false;
    for(unsigned s=0;s<3u;++s){
        h.texture_keys[s]=PcSceneUnknown;h.pixel_colour_mode[s]=h.pixel_alpha_mode[s]=PcSceneUnknown;
        // Force the source's activation/off branches for this immutable normal
        // form; actual acceptance separately checks its reached descriptor.
        h.layer_flags[s]=material.layers[s].source_flags^0x3ffu^0x3e00000u;
        pc_pass_material_layer(state,h,material,s,0u,material.layers[s].texture_slot,inputs,
            material.layers[s].authored_filter,dirty,nullptr);
    }
    const auto variant=(material.policy_flags&Pixel14?1u:0u)|(material.policy_flags&Glow?2u:0u)|
        (material.policy_flags&RestoreLightRange?4u:0u)|(material.policy_flags&ArcadeLighting?8u:0u);
    if(!pc_pass_program_descriptor(state,h,context,bool(material.policy_flags&SkipFinalAlpha),variant,descriptor))return false;
    tokens=pc_pass_program_tokens(descriptor);return !tokens.empty();
}
}
