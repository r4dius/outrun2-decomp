#include "platform/pc_prospective_shape.hpp"
#include <cstdio>
#include <stdexcept>
using namespace outrun::platform;
namespace ps=prospective_shape;
static unsigned checks;
static void check(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
int main(){try{
    render_state::PixelPipeline pixel{};render_state::MaterialCache material_cache{};render_state::AnimationState animation{};
    for(auto& mode:pixel.colour_mode)mode=ps::Unknown;
    for(auto& mode:pixel.alpha_mode)mode=ps::Unknown;
    for(auto& key:material_cache.texture_key)key=ps::Unknown;
    for(auto& flags:material_cache.layer_flags)flags=0x3e00000u;
    pixel.dirty=1;pixel.stage[4].alpha_count=1;
    pixel.stage[4].entry[0].alpha_op=0x10101230u;pixel.stage[4].entry[0].alpha_arg=0x4c00u;
    material_cache.material_flags=0x5408u;
    pmt_records::PmtMaterial source{};source.flags=0x5408u;
    source.layer[0].flags=(4u<<21)|(1u<<13);source.layer[0].texture=7;
    source.layer[1].texture=source.layer[2].texture=ps::None;
    pmt_records::PmtShaderRecord shader{};shader.vertex_shader=11;shader.declaration=12;shader.keeps_light_state=1;
    auto state=ps::capture(pixel,material_cache,animation,~0u,0,0,true);
    ps::Preconditions conditions;conditions.source=conditions.object_key=conditions.vertex_warm=conditions.shape_fast=true;
    conditions.glow=conditions.xbox=conditions.ps14=true;conditions.namespace_cookie=conditions.observed_namespace=9;
    PcPixelShapeCache::Key expected{};
    expected[0]=0x08040000u;expected[1]=0x100c0u;expected[2]=0x18141010u;expected[3]=0xc0u;
    expected[6]=expected[10]=0x1c301010u;expected[7]=expected[11]=0xc0u;
    expected[18]=0x10101230u;expected[19]=0x4c00u;expected[20]=0x0700022bu;expected[21]=1;
    PcPixelShapeCache cache;cache.remember(cache.slot(expected),expected,{},99,false);
    unsigned readiness=0;const auto ready=[&](unsigned value)noexcept{++readiness;return value==99;};
    const auto predict=[&](const ps::Selector& input,const ps::Preconditions& pre){return ps::predict(input,shader,source,219u<<16,4,pre,cache,ready);};
    const auto first=predict(state,conditions);
    check(first.certificate==ps::Certificate::Complete&&first.key==expected&&first.shader==99,"Exact promoted prospective key failed");
    check(first.reason==ps::Reason::None,"Successful first prediction reported a refusal");
    check(first.structurally_dirty&&!first.dirty_may_vary&&first.after.colour_mode[0]==5,"Shader promotion/reset failed");
    const auto final=predict(first.after,conditions);
    check(final.certificate==ps::Certificate::Complete&&final.key==expected&&!final.structurally_dirty&&final.dirty_may_vary,"Clean final propagation failed");
    check(final.reason==ps::Reason::None,"Successful final prediction reported a refusal");
    auto bad=first.after;bad.cpu_shader=0;
    check(predict(bad,conditions).certificate==ps::Certificate::Unknown,"Clean CPU shader mismatch accepted");
    bad=first.after;bad.device_shader=0;
    check(predict(bad,conditions).certificate==ps::Certificate::Unknown,"Clean device shader mismatch accepted");
    bad.dirty=1;check(predict(bad,conditions).certificate==ps::Certificate::Complete,"Dirty shader repair refused");
    auto absent=conditions;absent.namespace_cookie=0;
    check(predict(state,absent).certificate==ps::Certificate::Unknown,"Unknown namespace accepted");
    absent=conditions;absent.observed_namespace=10;
    check(predict(state,absent).certificate==ps::Certificate::Unknown,"Changed namespace accepted");
    for(unsigned field=0;field<3;++field){absent=conditions;if(field==0)absent.source=false;if(field==1)absent.object_key=false;if(field==2)absent.vertex_warm=false;
        check(predict(state,absent).certificate==ps::Certificate::Unknown,"Missing source/object/vertex proof accepted");}
    for(unsigned field=0;field<3;++field){absent=conditions;if(field==0)absent.shape_fast=false;if(field==1)absent.layers_fast=true;if(field==2)absent.ordered=true;
        check(predict(state,absent).certificate==ps::Certificate::Unknown,"Unqualified optional state machine accepted");}
    bad=state;bad.stages[3].colours=2;
    check(predict(bad,conditions).certificate==ps::Certificate::Unknown,"Complex inherited stage accepted");
    bad=state;bad.bound[3]=2;
    check(predict(bad,conditions).certificate==ps::Certificate::Unknown,"Nonbinary bound accepted");
    bad=state;bad.mode=1;
    check(predict(bad,conditions).certificate==ps::Certificate::Unknown,"Fixed pixel mode accepted");
    bad=state;bad.material_flags|=1u<<19;
    check(predict(bad,conditions).certificate==ps::Certificate::Unknown,"Previous fixed mode accepted");
    auto& collision=cache.entry(cache.slot(expected));collision.key[4]^=1u;
    check(predict(state,conditions).certificate==ps::Certificate::Unknown,"Same-bucket key collision accepted");
    collision.key=expected;collision.shader=0;
    check(predict(state,conditions).certificate==ps::Certificate::Unknown,"Zero shader accepted");
    collision.shader=99;collision.valid=false;
    check(predict(state,conditions).certificate==ps::Certificate::Unknown,"Evicted shape accepted");
    collision.valid=true;
    const auto refused=ps::predict(state,shader,source,219u<<16,4,conditions,cache,[](unsigned)noexcept{return false;});
    check(refused.certificate==ps::Certificate::Unknown&&refused.reason==ps::Reason::ProgramFamilyNotReady,"Missing program-family readiness accepted or misclassified");
    check(ps::Preconditions{}.namespace_cookie==0&&ps::Prediction{}.certificate==ps::Certificate::Unknown,"Default input was authorized");
    check(readiness==3,"Unknown inputs unexpectedly reached the program-ready callback");
    const auto reason=[&](const ps::Selector& input,const ps::Preconditions& pre,ps::Reason expected_reason){
        const auto result=predict(input,pre);check(result.certificate==ps::Certificate::Unknown&&result.reason==expected_reason,"Prediction refusal reason differs");};
    const ps::Reason missing[]{ps::Reason::SourceUnqualified,ps::Reason::ObjectKeyCold,ps::Reason::VertexDeclarationCold,
        ps::Reason::ShapeFastDisabled,ps::Reason::LayersFastEnabled,ps::Reason::OrderedMaterialsEnabled,ps::Reason::GlowDisabled};
    for(unsigned field=0;field<7;++field){absent=conditions;
        if(field==0)absent.source=false;if(field==1)absent.object_key=false;if(field==2)absent.vertex_warm=false;
        if(field==3)absent.shape_fast=false;if(field==4)absent.layers_fast=true;if(field==5)absent.ordered=true;if(field==6)absent.glow=false;
        reason(state,absent,missing[field]);}
    absent=conditions;absent.namespace_cookie=0;reason(state,absent,ps::Reason::NamespaceMissingOrChanged);
    bad=state;bad.mode=1;reason(bad,conditions,ps::Reason::IncomingFixedMode);
    bad=state;bad.material_flags|=1u<<19;reason(bad,conditions,ps::Reason::IncomingMaterialMode);
    bad=state;bad.stages[3].colours=2;reason(bad,conditions,ps::Reason::InitialShapeUnrepresentable);
    bad=state;bad.bound[3]=2;reason(bad,conditions,ps::Reason::InitialShapeUnrepresentable);
    bad=first.after;bad.cpu_shader=0;reason(bad,conditions,ps::Reason::CleanCpuShaderMismatch);
    bad=first.after;bad.device_shader=0;reason(bad,conditions,ps::Reason::CleanDeviceShaderMismatch);
    collision.valid=false;reason(state,conditions,ps::Reason::ShapeSlotCold);collision.valid=true;
    collision.key[4]^=1u;reason(state,conditions,ps::Reason::ShapeKeyCollision);collision.key=expected;
    collision.shader=0;reason(state,conditions,ps::Reason::ShapeShaderZero);collision.shader=99;
    const auto source_reason=[&](const pmt_records::PmtMaterial& value,unsigned mode,ps::Reason expected_reason){
        const auto result=ps::predict(state,shader,value,219u<<16,mode,conditions,cache,ready);
        check(result.certificate==ps::Certificate::Unknown&&result.reason==expected_reason,"Authored-source refusal reason differs");};
    auto unsupported=source;unsupported.flags^=1u;source_reason(unsupported,4,ps::Reason::MaterialFlagsUnsupported);
    unsupported=source;unsupported.layer[0].flags|=1u;source_reason(unsupported,4,ps::Reason::LayerFlagsUnsupported);
    unsupported=source;unsupported.layer[0].texture=ps::None;source_reason(unsupported,4,ps::Reason::TextureMissingOrExtraLayers);
    unsupported=source;unsupported.layer[1].texture=3;source_reason(unsupported,4,ps::Reason::TextureMissingOrExtraLayers);
    source_reason(source,3,ps::Reason::SourceColourModeUnsupported);
    // Reporting is observational: repeated failures leave the input and cache intact.
    const auto unchanged=predict(state,conditions);check(unchanged.certificate==ps::Certificate::Complete&&unchanged.key==expected,"Failure reporting changed a later valid prediction");
    std::printf("prospective_shape PASS %u checks\n",checks);return 0;
}catch(const std::exception& error){std::fprintf(stderr,"FAIL: %s\n",error.what());return 1;}}
