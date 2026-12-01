#pragma once
// Native raster inputs only. This path never reconstructs a D3D state image.
#include "switch_prepared_pass.hpp"
#include "platform/pc_native_submission.hpp"
#include "platform/pc_render_state.hpp"
#include "platform/pc_d3d9_state.hpp"
#include <algorithm>
#include <exception>
#include <memory>
#include <unordered_map>

namespace outrun::switch_runtime {
struct SwitchNativeRasterPass {
    std::uint32_t fill{},depth_enabled{},depth_write{},depth_compare{},slope_word{};
    std::uint32_t stencil_enabled{},two_sided{},reference{},read_mask{},write_mask{};
    std::array<platform::native_course_api::SceneStencilFace,2> stencil{};
    std::uint32_t blend_enabled{},blend_constant{},diag{};
    template<class F> void each(F f)const noexcept{
        f(fill);f(depth_enabled);f(depth_write);f(depth_compare);f(slope_word);
        f(stencil_enabled);f(two_sided);f(reference);f(read_mask);f(write_mask);
        for(const auto& s:stencil){f(s.compare);f(s.fail);f(s.depth_fail);f(s.pass);}
        f(blend_enabled);f(blend_constant);f(diag);
    }
    bool operator==(const SwitchNativeRasterPass& b)const noexcept{
        if(fill!=b.fill||depth_enabled!=b.depth_enabled||depth_write!=b.depth_write||depth_compare!=b.depth_compare||
           slope_word!=b.slope_word||stencil_enabled!=b.stencil_enabled||two_sided!=b.two_sided||reference!=b.reference||
           read_mask!=b.read_mask||write_mask!=b.write_mask||blend_enabled!=b.blend_enabled||blend_constant!=b.blend_constant||diag!=b.diag)return false;
        for(unsigned k=0;k<2u;++k){const auto& x=stencil[k];const auto& y=b.stencil[k];
            if(x.compare!=y.compare||x.fail!=y.fail||x.depth_fail!=y.depth_fail||x.pass!=y.pass)return false;}
        return true;
    }
};
struct SwitchNativeRasterDraw {
    std::uint32_t cull{},source_blend{},destination_blend{},blend_operation{},colour_write{},bias_word{};
    template<class F> void each(F f)const noexcept{
        f(cull);f(source_blend);f(destination_blend);f(blend_operation);f(colour_write);f(bias_word);
    }
    bool operator==(const SwitchNativeRasterDraw& b)const noexcept{
        return cull==b.cull&&source_blend==b.source_blend&&destination_blend==b.destination_blend&&
            blend_operation==b.blend_operation&&colour_write==b.colour_write&&bias_word==b.bias_word;
    }
};
template<class Key> struct SwitchNativeRasterHash {
    std::size_t operator()(const Key& key)const noexcept{
        std::uint64_t value=0xcbf29ce484222325ull;
        key.each([&](std::uint32_t w){value=(value^w)*0x100000001b3ull;});return std::size_t(value);
    }
};
inline SwitchNativeRasterPass switch_native_raster_pass(const platform::native_course_api::ScenePass& p,unsigned diag)noexcept{
    SwitchNativeRasterPass result;
    result.fill=p.fill_mode;result.depth_enabled=p.depth_enabled;result.depth_write=p.depth_write;
    result.depth_compare=p.depth_compare;result.slope_word=p.depth_slope_bias_word;
    result.stencil_enabled=p.stencil_enabled;result.two_sided=p.two_sided_stencil;
    result.reference=p.stencil_reference&255u;result.read_mask=p.stencil_read_mask;result.write_mask=p.stencil_write_mask;
    result.stencil=p.stencil;result.blend_enabled=p.blend_enabled;result.blend_constant=p.blend_constant_rgba;result.diag=diag;
    return result;
}
inline SwitchNativeRasterDraw switch_native_raster_draw(const platform::native_course_api::SceneMaterialRaster& raster,
        float facade,unsigned colour_write)noexcept{
    // Identical source expression/order: do not fold zero facade into an add,
    // canonicalize signed zeros/NaNs, or move this through double precision.
    float bias=platform::render_state::f32(raster.base_depth_bias_word);
    if(facade)bias=bias+facade;
    return {raster.cull_mode,raster.source_blend,raster.destination_blend,raster.blend_operation,
        colour_write,platform::render_state::bits(bias)};
}
inline SwitchPreparedRaster switch_native_raster_base(const SwitchNativeRasterPass& p){
    SwitchPreparedRaster out;
    auto& rs=out.raster;dkRasterizerStateDefaults(&rs);rs.frontFace=DkFrontFace_CW;
    rs.polygonModeFront=rs.polygonModeBack=p.fill==2u?DkPolygonMode_Line:DkPolygonMode_Fill;
    auto& ds=out.depth;dkDepthStencilStateDefaults(&ds);
    ds.depthTestEnable=p.depth_enabled!=0u;ds.depthWriteEnable=p.depth_write!=0u;
    ds.depthCompareOp=DkCompareOp(std::clamp<std::uint32_t>(p.depth_compare,1u,8u));
    ds.stencilTestEnable=p.stencil_enabled!=0u;
    const auto sop=[](std::uint32_t v){return DkStencilOp(std::clamp<std::uint32_t>(v,1u,8u));};
    const auto& front=p.stencil[0];const auto& back=p.stencil[1];
    ds.stencilFrontFailOp=ds.stencilBackFailOp=sop(front.fail);
    ds.stencilFrontDepthFailOp=ds.stencilBackDepthFailOp=sop(front.depth_fail);
    ds.stencilFrontPassOp=ds.stencilBackPassOp=sop(front.pass);
    ds.stencilFrontCompareOp=ds.stencilBackCompareOp=DkCompareOp(std::clamp<std::uint32_t>(front.compare,1u,8u));
    if(p.two_sided){ds.stencilBackFailOp=sop(back.fail);ds.stencilBackDepthFailOp=sop(back.depth_fail);
        ds.stencilBackPassOp=sop(back.pass);ds.stencilBackCompareOp=DkCompareOp(std::clamp<std::uint32_t>(back.compare,1u,8u));}
    if(p.diag>=4u)ds.depthTestEnable=false;
    out.stencil=ds.stencilTestEnable;
    out.stencil_write=std::uint8_t(p.write_mask);out.stencil_reference=std::uint8_t(p.reference);out.stencil_read=std::uint8_t(p.read_mask);
    dkColorStateDefaults(&out.colour);dkColorStateSetBlendEnable(&out.colour,0,p.blend_enabled!=0u);
    dkColorWriteStateDefaults(&out.write);dkBlendStateDefaults(&out.blend);
    out.slope_bias=platform::render_state::f32(p.slope_word);return out;
}
inline SwitchPreparedRaster switch_native_raster_finish(const SwitchPreparedRaster& base,
        const SwitchNativeRasterPass& p,const SwitchNativeRasterDraw& d){
    auto out=base;
    const auto cull=d.cull;
    out.raster.cullMode=cull==platform::d3d9::CULL_CCW?DkFace_Back:
        cull==platform::d3d9::CULL_CW?DkFace_Front:DkFace_None;
    if(p.diag>=5u)out.raster.cullMode=DkFace_None;
    out.depth_bias=platform::render_state::f32(d.bias_word);
    out.bias=out.depth_bias!=0.f||out.slope_bias!=0.f;
    out.raster.depthBiasEnableMask=out.bias?DkPolygonFlag_All:0;
    dkColorWriteStateSetMask(&out.write,0,d.colour_write&0xfu);
    // Keep floating-point divisions at the same cache-miss phase as the old
    // builder; only integer/default DK state is hoisted into the pass base.
    const auto k=p.blend_constant;
    out.blend_constant={float((k>>16)&255u)/255.f,float((k>>8)&255u)/255.f,float(k&255u)/255.f,float(k>>24)/255.f};
    const auto factor=[](std::uint32_t f){return f>=1u&&f<=11u?DkBlendFactor(f):f==14u?DkBlendFactor_ConstColor:
        f==15u?DkBlendFactor_InvConstColor:DkBlendFactor_One;};
    const auto op=[](std::uint32_t o){return o>=1u&&o<=5u?DkBlendOp(o):DkBlendOp_Add;};
    dkBlendStateSetFactors(&out.blend,factor(d.source_blend),factor(d.destination_blend),factor(d.source_blend),factor(d.destination_blend));
    dkBlendStateSetOps(&out.blend,op(d.blend_operation),op(d.blend_operation));return out;
}

class SwitchNativeRasterCache {
    struct Group {
        SwitchNativeRasterPass key;
        SwitchPreparedRaster base;
        std::unordered_map<SwitchNativeRasterDraw,std::unique_ptr<SwitchPreparedRaster>,SwitchNativeRasterHash<SwitchNativeRasterDraw>> states;
        SwitchNativeRasterDraw last_draw;
        const SwitchPreparedRaster* last{};
    };
    std::unordered_map<SwitchNativeRasterPass,std::unique_ptr<Group>,SwitchNativeRasterHash<SwitchNativeRasterPass>> groups_;
    SwitchNativeRasterPass pass_;
    Group* active_{};
    bool begun_{};
public:
    struct Counts {std::uint64_t begins{},pass_lookups{},pass_misses{},draw_lookups{},last_hits{},hits{},misses{},diag_changes{};} counts;
    struct Result {const SwitchPreparedRaster& raster;bool hit;};
    // No allocation or DK preparation until the first GPU draw. This preserves
    // the old emitter's allocation/error cleanup boundary and empty semantics.
    void begin(const platform::native_course_api::ScenePass& pass,unsigned diag)noexcept{
        pass_=switch_native_raster_pass(pass,diag);active_=nullptr;begun_=true;++counts.begins;
    }
    Result get(const SwitchNativeRasterDraw& draw,unsigned diag){
        if(!begun_)std::terminate();
        if(pass_.diag!=diag){pass_.diag=diag;active_=nullptr;++counts.diag_changes;}
        if(!active_){
            ++counts.pass_lookups;auto at=groups_.find(pass_);
            if(at==groups_.end()){
                auto group=std::make_unique<Group>();group->key=pass_;group->base=switch_native_raster_base(pass_);
                at=groups_.emplace(pass_,std::move(group)).first;++counts.pass_misses;
            }
            active_=at->second.get();
        }
        auto& g=*active_;
        if(g.last&&draw==g.last_draw){++counts.last_hits;++counts.hits;return {*g.last,true};}
        ++counts.draw_lookups;auto at=g.states.find(draw);
        bool hit=at!=g.states.end();
        if(!hit){auto value=std::make_unique<SwitchPreparedRaster>(switch_native_raster_finish(g.base,g.key,draw));
            at=g.states.emplace(draw,std::move(value)).first;++counts.misses;}
        else ++counts.hits;
        g.last_draw=draw;g.last=at->second.get();return {*g.last,hit};
    }
    void clear()noexcept{groups_.clear();active_=nullptr;begun_=false;}
};
}
