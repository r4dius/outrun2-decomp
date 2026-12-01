// Real device ownership checks for direct bloom scratch sharing and fallback.
#include "platform/pc_glare.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/performance_trials.hpp"
#include "platform/port_bench.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/sky_glow.hpp"
#include "render/typed_backend.hpp"
#include "system/exe_image.hpp"
#include <cstdio>
#include <cstdlib>
using namespace outrun;
unsigned checks=0;
void check(bool ok){++checks;if(!ok){std::fprintf(stderr,"FAIL glare ownership %u\n",checks);std::exit(1);}}
namespace {
namespace t=render::typed;
struct GlowResources final:t::Resources {
    unsigned next{1u},targets{},textures{},materials{};
    t::MeshHandle create_mesh(const t::MeshDesc&)override{return {};}
    t::TextureHandle create_texture(const t::TextureDesc&)override{return {};}
    t::MaterialHandle create_material(const t::MaterialDesc&)override{++materials;return {next++,1u};}
    t::TargetHandle create_target(const t::TargetDesc&)override{++targets;return {next++,1u};}
    t::TargetHandle back_buffer()const override{return {0u,1u};}
    t::TextureHandle target_texture(t::TargetHandle,t::TargetAspect)override{++textures;return {next++,1u};}
    void release(t::MeshHandle)override{}
    void release(t::TextureHandle)override{--textures;}
    void release(t::MaterialHandle)override{--materials;}
    void release(t::TargetHandle)override{--targets;}
};
struct GlowFrame final:t::Frame {
    bool refuse_capture{};
    unsigned resolves{},quads{};
    t::SubmitResult begin_pass(const t::PassDesc&,const t::PassBlock&)override{return {};}
    t::SubmitResult end_pass()override{return {};}
    t::SubmitResult submit_models(std::shared_ptr<const t::ModelSubmission>)override{return {t::SubmitStatus::InvalidPass,0u};}
    t::SubmitResult submit_sprites(std::shared_ptr<const t::SpriteSubmission>)override{++quads;return {};}
    t::SubmitResult submit_particles(std::shared_ptr<const t::ParticleSubmission>)override{return {t::SubmitStatus::InvalidPass,0u};}
    t::SubmitResult submit_shadows(std::shared_ptr<const t::ShadowSubmission>)override{return {t::SubmitStatus::InvalidPass,0u};}
    t::SubmitResult resolve(const t::ResolveDesc&)override{
        ++resolves;
        if(refuse_capture)return {t::SubmitStatus::InvalidResource,0u};
        return {};
    }
    void synchronize()override{}
};
void native_glow_ownership(){
    using namespace platform;
    using namespace enhancements;
    set_tweak(Tweak::SkyGlow,true);
    set_tweak(Tweak::ArcadeModels,false);
    set_glow_quality(GlowQuality::High);
    PcSoftD3D9Device device(64,48);
    device.count_only=true;
    PcRenderGlobals globals;
    PcFlushContext context{device,globals,{},{}};
    PcGlareInputs input;
    input.glare_95af09=1;
    input.event_flags_79fcd5=2;
    GlowResources resources;
    GlowFrame frame;
    t::publish_backend(&resources,&frame,"glare owner fixture");
    const auto initial=device.live_objects();
    glare_init_414ce0(context,input);
    globals.w(0x8a8c40)=2;
    check(device.live_objects()==initial);
    glare_capture_414e50(context,input);
    glare_render_414f00(context,input,6);
    check(frame.resolves==1u&&frame.quads>=2u);
    check(!globals.w(0x8a8c14)&&!globals.w(0x8a8c64)&&device.live_objects()==initial);
    check(resources.targets==4u&&resources.textures==3u);

    const auto native_quads=frame.quads;
    frame.refuse_capture=true;
    glare_capture_414e50(context,input);
    glare_render_414f00(context,input,6);
    check(frame.resolves==2u&&frame.quads==native_quads);
    check(globals.w(0x8a8c14)&&globals.w(0x8a8c64)&&device.live_objects()>initial);
    check(device.errors.empty());
    glare_release_414df0(context,input);
    check(resources.targets==0u&&resources.textures==0u&&resources.materials==0u&&device.live_objects()==initial);
    t::withdraw_backend();
}
}
int main(){using namespace platform;using namespace enhancements;
#if defined(_WIN32)
 _putenv_s("OR2_TYPED_GLOW","1");
#else
 setenv("OR2_TYPED_GLOW","1",1);
#endif
 check(exe_image_loaded());const auto old_glow=tweak_on(Tweak::SkyGlow),old_models=tweak_on(Tweak::ArcadeModels);const auto old_quality=glow_quality();
 set_tweak(Tweak::SkyGlow,true);PcSoftD3D9Device device(64,48);device.count_only=true;PcRenderGlobals globals;PcFlushContext context{device,globals,{},{}};
 PcGlareInputs input;input.glare_95af09=1;input.event_flags_79fcd5=2;
 g_glare_target_reuse=true;glare_init_414ce0(context,input);globals.w(0x8a8c40)=2;
 for(bool models:{false,true})for(auto quality:{GlowQuality::Low,GlowQuality::Medium,GlowQuality::High,GlowQuality::VeryHigh}){
  set_tweak(Tweak::ArcadeModels,models);set_glow_quality(quality);glare_release_targets_414c80(context,input);glare_create_targets_414c00(context,input);
  glare_render_414f00(context,input,6);const auto shared_objects=device.live_objects();check(globals.w(0x8a8c10)==globals.w(0x8a8c68));
  for(unsigned cycle=0;cycle<4;++cycle){
   g_glare_target_reuse=false;glare_render_414f00(context,input,6);check(globals.w(0x8a8c10)!=globals.w(0x8a8c68));check(device.live_objects()==shared_objects+1);
   unsigned a=0,b=0,c=0,d=0;check(device.texture_level_size(globals.w(0x8a8c10),0,a,b)&&device.texture_level_size(globals.w(0x8a8c68),0,c,d)&&a==c&&b==d);
   g_glare_target_reuse=true;glare_render_414f00(context,input,6);check(globals.w(0x8a8c10)==globals.w(0x8a8c68)&&device.live_objects()==shared_objects);
   g_bench_legacy=true;glare_render_414f00(context,input,6);check(globals.w(0x8a8c10)!=globals.w(0x8a8c68)&&device.live_objects()==shared_objects+1);
   g_bench_legacy=false;glare_render_414f00(context,input,6);check(globals.w(0x8a8c10)==globals.w(0x8a8c68)&&device.live_objects()==shared_objects);check(device.errors.empty());
  }
 }
 glare_release_targets_414c80(context,input);for(auto address:{0x8a8c70u,0x8a8c64u,0x8a8c0cu,0x8a8c60u})if(globals.w(address))device.release(globals.w(address));if(globals.arcade_glow_shader)device.release(globals.arcade_glow_shader);
 check(device.errors.empty());
 native_glow_ownership();
 set_tweak(Tweak::SkyGlow,old_glow);set_tweak(Tweak::ArcadeModels,old_models);set_glow_quality(old_quality);
 std::printf("Bloom scratch sharing: %u ownership/dimension checks, both model profiles, four qualities, repeated original/shared/legacy transitions\n",checks);
}
