#pragma once
// Bounded prospective combiner selection for ordinary coastal replay.
// Unknown inputs retain the ordinary path; this does not authorize resource
// lifetime, observers, transport capacity or backend execution on its own.
#include "platform/pc_render_state.hpp"
#include "platform/pc_pmt_records.hpp"
#include "platform/pc_pixel_shape_cache.hpp"
#include "platform/pc_prepared_recipe.hpp"
#include <array>
#include <cstdint>

namespace outrun::platform::prospective_shape {
using U=std::uint32_t;
constexpr U Unknown=~1u,None=~0u;
enum class Certificate { Unknown, Complete };
using Reason=PcPreparedPredictionReason;
struct Stage {U colours{},alphas{},colour_op{},colour_arg{},alpha_op{},alpha_arg{};};
struct Selector {
    std::array<Stage,5> stages;
    std::array<U,5> colour_mode{},alpha_mode{};
    std::array<U,4> bound{};
    std::array<U,3> texture{},layer{};
    U material_flags{},mode{},dirty{},variant{},request{},cpu_shader{},device_shader{};
    bool restore{};
};
inline Selector capture(const render_state::PixelPipeline& p,const render_state::MaterialCache& m,
        const render_state::AnimationState& a,U variant,U cpu_shader,U device_shader,bool restore){
    Selector s;s.colour_mode={p.colour_mode[0],p.colour_mode[1],p.colour_mode[2],p.colour_mode[3],p.colour_mode[4]};
    s.alpha_mode={p.alpha_mode[0],p.alpha_mode[1],p.alpha_mode[2],p.alpha_mode[3],p.alpha_mode[4]};
    for(unsigned k=0;k<5;++k){const auto& t=p.stage[k];const auto& e=t.entry[0];
        s.stages[k]={t.colour_count,t.alpha_count,e.colour_op,e.colour_arg,e.alpha_op,e.alpha_arg};}
    for(unsigned k=0;k<4;++k)s.bound[k]=p.texture[k].bound;
    for(unsigned k=0;k<3;++k){s.texture[k]=m.texture_key[k];s.layer[k]=m.layer_flags[k];}
    s.material_flags=m.material_flags;s.mode=p.mode;s.dirty=p.dirty;s.variant=variant;s.request=a.specular_request;
    s.cpu_shader=cpu_shader;s.device_shader=device_shader;s.restore=restore;return s;
}
inline bool key(const Selector& p,U variant,bool skip,PcPixelShapeCache::Key& out){
    out={};U counts=0,bound=0;
    for(unsigned k=0;k<5;++k){const auto& s=p.stages[k];if(s.colours>1||s.alphas>1)return false;
        counts|=(s.colours|(s.alphas<<1))<<(k*2);
        if(s.colours){out[k*4]=s.colour_op;out[k*4+1]=s.colour_arg;}
        if(s.alphas){out[k*4+2]=s.alpha_op;out[k*4+3]=s.alpha_arg;}}
    for(unsigned k=0;k<4;++k){if(p.bound[k]>1)return false;bound|=p.bound[k]<<k;}
    out[20]=counts|(U(skip)<<16)|(variant<<24);out[21]=bound;return true;
}
struct Preconditions {
    bool source{},object_key{},vertex_warm{},shape_fast{},layers_fast{},ordered{},glow{},xbox{},ps14{};
    std::uint64_t namespace_cookie{},observed_namespace{};
};
struct Prediction {
    Certificate certificate{Certificate::Unknown};Selector after;
    PcPixelShapeCache::Key key{};U variant{},shader{};bool structurally_dirty{},dirty_may_vary{};
    Reason reason{Reason::SourceUnqualified};
};
namespace detail {
inline Prediction predict_shape(Selector p,const pmt_records::PmtShaderRecord& shader,
        const pmt_records::PmtMaterial& material,U id_high,U source_mode,const Preconditions& c,
        const PcPixelShapeCache& shapes){
    Prediction result;result.after=p;
    const auto& layer=material.layer[0];
    // Keep only the default ordinary coastal path. Other mode families must
    // run ordinarily; observing a warm unrelated program cannot authorize it.
    if(!c.source)result.reason=Reason::SourceUnqualified;
    else if(!c.object_key)result.reason=Reason::ObjectKeyCold;
    else if(!c.vertex_warm)result.reason=Reason::VertexDeclarationCold;
    else if(!c.shape_fast)result.reason=Reason::ShapeFastDisabled;
    else if(c.layers_fast)result.reason=Reason::LayersFastEnabled;
    else if(c.ordered)result.reason=Reason::OrderedMaterialsEnabled;
    else if(!c.glow)result.reason=Reason::GlowDisabled;
    else if(!c.namespace_cookie||c.namespace_cookie!=c.observed_namespace)result.reason=Reason::NamespaceMissingOrChanged;
    else if(p.mode)result.reason=Reason::IncomingFixedMode;
    else if((p.material_flags>>19)&15u)result.reason=Reason::IncomingMaterialMode;
    else if((material.flags&~0x07800000u)!=0x5408u)result.reason=Reason::MaterialFlagsUnsupported;
    else if(layer.flags&0xafu)result.reason=Reason::LayerFlagsUnsupported;
    else if(layer.texture==None||material.layer[1].texture!=None||material.layer[2].texture!=None)result.reason=Reason::TextureMissingOrExtraLayers;
    else if(source_mode!=4u)result.reason=Reason::SourceColourModeUnsupported;
    else result.reason=Reason::None;
    if(result.reason!=Reason::None)return result;
    PcPixelShapeCache::Key initial;if(!key(p,0,false,initial)){result.reason=Reason::InitialShapeUnrepresentable;return result;}
    bool dirty=p.dirty!=0;
    const auto touch=[&]{dirty=true;};
    const bool restore=c.xbox;const U request=restore?shader.keeps_light_state:0u;
    if(p.restore!=restore||p.request!=request){p.colour_mode[0]=Unknown;p.layer[0]|=0x3e00000u;touch();}
    p.restore=restore;p.request=shader.keeps_light_state?request:0u;
    const auto colour=[&](unsigned s,U mode){
        if(s==0&&restore&&mode==4u&&p.request==1u)mode=5u;
        if(p.colour_mode[s]==mode)return;
        p.colour_mode[s]=mode;touch();auto& t=p.stages[s];
        if(s&&mode==3u){t.colours=0;return;}
        // Only mode4 (or its request-driven mode5 promotion) and None layers.
        t.colours=1;t.colour_op=((s?12u:4u)<<16)|((s+8u)<<24);
        t.colour_arg=mode==5u?0x100c0u:0xc0u;
    };
    const auto alpha=[&](unsigned s,U mode){
        if(p.alpha_mode[s]==mode)return;p.alpha_mode[s]=mode;touch();auto& t=p.stages[s];
        t.alphas=1;t.alpha_arg=0xc0u;t.alpha_op=mode==3u?((s?12u:4u)<<24)|0x10301010u:
            ((s?12u:4u)<<16)|((s+8u)<<24)|0x10101010u;
    };
    const U texture=layer.texture|id_high;
    if(p.texture[0]!=texture){p.texture[0]=texture;if(p.bound[0]!=1u){p.bound[0]=1;touch();}}
    const U changed=p.layer[0]^layer.flags;
    if(changed){
        const U off=~layer.flags&(changed&0x3ffu);
        if(off&0x20u){colour(0,source_mode);alpha(0,4);}
        if(off&1u)colour(0,source_mode);
        if(off&0x8eu){colour(0,source_mode);alpha(0,4);}
        if(changed&0x3e00000u){colour(0,source_mode);alpha(0,4);}
        p.layer[0]=layer.flags;
    }
    for(unsigned s=1;s<3;++s){if(p.texture[s]==None)continue;p.texture[s]=None;
        if(p.bound[s]){p.bound[s]=0;touch();}colour(s,3);alpha(s,3);
        p.layer[s]=(p.layer[s]&0xfffffc00u)|0x3e00000u;}
    p.material_flags=material.flags;
    result.variant=(c.ps14?1u:0u)|2u|(restore?4u:0u);
    if(p.variant!=result.variant)touch();
    if(!key(p,result.variant,false,result.key)){result.reason=Reason::FinalShapeUnrepresentable;return result;}
    const auto& entry=const_cast<PcPixelShapeCache&>(shapes).entry(shapes.slot(result.key));
    if(!entry.valid){result.reason=Reason::ShapeSlotCold;return result;}
    if(entry.key!=result.key){result.reason=Reason::ShapeKeyCollision;return result;}
    if(!entry.shader){result.reason=Reason::ShapeShaderZero;return result;}
    if(!dirty&&p.cpu_shader!=entry.shader){result.reason=Reason::CleanCpuShaderMismatch;return result;}
    if(!dirty&&p.device_shader!=entry.shader){result.reason=Reason::CleanDeviceShaderMismatch;return result;}
    p.dirty=0;p.variant=result.variant;p.cpu_shader=p.device_shader=entry.shader;
    result.after=p;result.shader=entry.shader;result.structurally_dirty=dirty;result.dirty_may_vary=!dirty;
    result.certificate=Certificate::Complete;return result;
}
} // namespace detail

// The shape hit alone is not a program certificate. The caller supplies the
// nonallocating, nonthrowing current VS/PS/declaration-family check, after
// validating the live renderer namespace, source and symbolic-object key.
template<class ProgramReady>
Prediction predict(Selector state,const pmt_records::PmtShaderRecord& shader,
        const pmt_records::PmtMaterial& material,U id_high,U source_mode,
        const Preconditions& conditions,const PcPixelShapeCache& shapes,
        ProgramReady&& program_ready) noexcept {
    static_assert(noexcept(program_ready(U{})),"Program readiness must not throw");
    auto result=detail::predict_shape(state,shader,material,id_high,source_mode,conditions,shapes);
    if(result.certificate==Certificate::Complete&&!program_ready(result.shader)){
        result.certificate=Certificate::Unknown;result.reason=Reason::ProgramFamilyNotReady;
    }
    return result;
}
} // namespace outrun::platform::prospective_shape
