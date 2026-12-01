// Sky Glow may be toggled without restarting the renderer. Exercise a real
// combiner containing the port exposure op, plus glare target ownership.
#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/retail_asset_store.hpp"
#include "platform/pc_glare.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/sky_glow.hpp"
#include "system/exe_image.hpp"
#include "driving/pc_x87.hpp"
#include "platform/pc_vertex_shader_setup.hpp"
#include <cmath>
#include <cstring>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <vector>
using namespace outrun;
namespace {
unsigned checks=0;
void check(bool ok,const char* text){++checks;if(!ok){std::fprintf(stderr,"FAIL: %s\n",text);std::exit(1);}}
struct Device:platform::PcSoftD3D9Device {
    Device():PcSoftD3D9Device(64,48){count_only=true;}
    bool capture{},exposure{},capture_quads{};
    std::vector<std::vector<std::uint8_t>> quads;
    void draw_primitive_up(unsigned type,unsigned count,const void* data,unsigned stride)override{
        if(capture_quads&&type==5&&count==2&&stride==0x34){const auto* p=static_cast<const std::uint8_t*>(data);quads.emplace_back(p,p+4*stride);}
        PcSoftD3D9Device::draw_primitive_up(type,count,data,stride);
    }
    std::vector<std::vector<unsigned>> shaders;
    void set_pixel_shader(unsigned h)override{
        PcSoftD3D9Device::set_pixel_shader(h);
        if(!capture||!h)return;
        const auto* o=object(h);if(!o)return;
        exposure|=o->program.exposure_alpha;
        auto code=o->program.blobs;code.insert(code.begin(),o->program.version);
        if(shaders.empty()||shaders.back()!=code)shaders.push_back(std::move(code));
    }
    void start_capture(){shaders.clear();exposure=false;capture=true;}
    bool dimensions(unsigned h,unsigned w,unsigned height){const auto* o=object(h);return o&&o->texture.width==w&&o->texture.height==height;}
};
void load(platform::PcSceneRenderer& scene,platform::RetailAssetStore& store){
    std::vector<std::uint8_t> bytes;std::string error;
    check(platform::retail_asset_read_relative_inflated(store,"Stage/BEAC/cs_CS_BEAC_pmt.sz",bytes,128u<<20,&error),"Read BEAC PMT");
    check(scene.load_bank(0xdb,std::move(bytes),error),"Load BEAC PMT");
}
void census(Device& d,platform::PcSceneRenderer& r){
    platform::render_pass_record_4044f0(r.globals(),0,0,1,128,15);
    d.start_capture();platform::render_material_census(r.flush_context(),0xdb);d.capture=false;
    check(d.errors.empty(),"All linked combiner shaders are supported");
}
}
static void blur_geometry_cases(bool benchmark){
    using namespace platform;using namespace enhancements;using X=driving::X87;
    const auto saved=tweak_on(Tweak::SkyGlow),saved_models=tweak_on(Tweak::ArcadeModels);
    set_tweak(Tweak::SkyGlow,true);Device d;PcSceneRenderer scene(d);
    auto& g=scene.globals();PcGlareInputs in;in.glare_95af09=1;in.event_flags_79fcd5=2;
    auto setf=[&](unsigned address,float f){std::uint32_t bits;std::memcpy(&bits,&f,4);g.w(address)=bits;};
    setf(0x8a8c20,1);setf(0x8a8c28,1);setf(0x8a8c30,1);setf(0x8a8c4c,.5f);
    setf(0x8a8c44,1.125f);setf(0x8a8c48,.375f);g.w(0x8a8c40)=6;
    if(benchmark){
        constexpr unsigned frames=512;for(unsigned i=0;i<8;++i)glare_render_414f00(scene.flush_context(),in,6);
        const auto begin=std::chrono::steady_clock::now();
        for(unsigned i=0;i<frames;++i)glare_render_414f00(scene.flush_context(),in,6);
        const auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-begin).count();
        std::printf("glow-cpu-benchmark: frames=%u us-per-frame=%.6f\n",frames,double(ns)/frames/1000.);
    }else{
        auto expected=[&](bool glow,unsigned passes,float width,float first,float step){
            std::vector<std::uint8_t> q(0xd0);for(unsigned k=0;k<q.size();k+=4){const auto bits=pc_shader_data_u32(0x623720+k);std::memcpy(q.data()+k,&bits,4);}
            if(glow){sky_glow_quad(q,0x34,0x6c,0x9c,0xa0);width=SkyGlowBlurWidth;}
            const bool arcade=glow&&tweak_on(Tweak::ArcadeModels);
            if(arcade){
                // Lindbergh's 200 x 120 orthographic quad, in D3D9 screen coordinates.
                const float x[2]{-.5f,199.5f},y[2]{-.5f,119.5f};
                const float u[2]{.5f/200,199.5f/200},v[2]{.5f/120,119.5f/120};
                for(unsigned vertex=0;vertex<4;++vertex){
                    const float xy[]{x[vertex%2],y[vertex/2]},uv[]{u[vertex%2],v[vertex/2]};
                    auto* data=q.data()+vertex*0x34;
                    std::memcpy(data,xy,sizeof xy);
                    for(unsigned t=0;t<4;++t)std::memcpy(data+0x14+t*8,uv,sizeof uv);
                }
            }
            float delta=arcade?first:driving::x87_float(X(first)/X(width));std::vector<std::vector<std::uint8_t>> result;
            constexpr float sign[4][2]{{-1,-1},{1,-1},{1,1},{-1,1}};
            for(unsigned i=1;i<passes;++i){
                for(unsigned v=0;v<4;++v)for(unsigned t=0;t<4;++t)for(unsigned e=0;e<2;++e){
                    const auto off=v*0x34+0x14+t*8+e*4;float f;std::memcpy(&f,q.data()+off,4);
                    const float shift=arcade?delta/(e?120.f:200.f):delta;
                    f=arcade?(sign[t][e]<0?f-shift:f+shift):driving::x87_float(sign[t][e]<0?X(f)-X(delta):X(f)+X(delta));std::memcpy(q.data()+off,&f,4);
                }
                delta=arcade?float(delta+step):driving::x87_float(X(step)/X(width)+X(delta));result.push_back(q);
            }
            return result;
        };
        for(bool models:{false,true})for(bool glow:{true,false,true})for(unsigned passes:{2u,6u,3u,1u,65u})for(float width:{320.f,960.f})for(float step:{.375f,.625f}){
            set_tweak(Tweak::ArcadeModels,models);set_tweak(Tweak::SkyGlow,glow);in.width_740c8c=width;g.w(0x8a8c40)=passes;setf(0x8a8c48,step);
            if(glow)(void)sky_glow_target();
            const auto wanted=expected(glow,passes,width,1.125f,step);
            for(unsigned repeat=0;repeat<2;++repeat){
                d.quads.clear();d.capture_quads=true;glare_render_414f00(scene.flush_context(),in,6);d.capture_quads=false;
                check(d.quads.size()==wanted.size()+1,"Blur keeps all passes and one composite");
                for(unsigned i=0;i<wanted.size();++i){
                    if(!models||!glow){check(d.quads[i]==wanted[i],"Blur UVs match original PC x87 operations");continue;}
                    for(unsigned offset=0;offset<wanted[i].size();offset+=4){
                        if(offset%0x34==0x10){
                            check(std::memcmp(d.quads[i].data()+offset,wanted[i].data()+offset,4)==0,"Blur quad retains the packed diffuse color");
                            continue;
                        }
                        float a,b;std::memcpy(&a,d.quads[i].data()+offset,4);std::memcpy(&b,wanted[i].data()+offset,4);
                        check(std::abs(a-b)<=1e-6f,"Blur quad matches the cabinet grid and SSE axis operations");
                    }
                }
            }
        }
    }
    set_tweak(Tweak::SkyGlow,saved);set_tweak(Tweak::ArcadeModels,saved_models);
}
int main(int argc,char** argv){
    using namespace enhancements;
    for(auto requested:{TransparencyAa::Off,TransparencyAa::Sample})for(bool exposure:{false,true})for(bool sample:{false,true}){
        const auto actual=material_transparency_aa(requested,exposure,sample);
        check(sample||actual!=TransparencyAa::Sample,"Unsupported per-sample shading keeps the original alpha test");
        check(requested!=TransparencyAa::Off||actual==TransparencyAa::Off,"Disabled transparency AA remains disabled");
    }
    if(!OR2_ENHANCEMENTS){std::printf("sky_glow_toggle: %u policy checks passed (enhancements disabled)\n",checks);return 0;}
    if(argc<2||!platform::exe_image_autoload()){std::printf("sky_glow_toggle: %u policy checks passed (retail data not supplied)\n",checks);return 0;}
    if(std::strcmp(argv[1],"--blur-benchmark")==0){blur_geometry_cases(true);return 0;}
    blur_geometry_cases(false);
    platform::RetailAssetStore store;std::string error;
    check(platform::retail_asset_store_open(store,argv[1],&error),"Open retail store");
    const bool saved=tweak_on(Tweak::SkyGlow);
    const auto folder=std::filesystem::temp_directory_path()/("or2-sky-toggle-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directory(folder);
    for(unsigned windowed:{1u,257u})for(bool ps14:{false,true}){
        {std::ofstream ini(folder/"outrun2006.ini");ini<<"DX/WINDOWED = "<<windowed<<"\n";}
        check(platform::pc_config_ini_load(folder.string()).windowed_95af08==windowed,"Load original glare preference");
        set_tweak(Tweak::SkyGlow,false);
        Device baseline;platform::PcSceneRenderer fresh(baseline);load(fresh,store);
        fresh.globals().put_byte(0x740c9c,ps14?1:0);
        driving::PcEventControlState events{};fresh.render_frame(events,0x20);census(baseline,fresh);
        check(!baseline.exposure,"Fresh OFF program has no exposure fragment");
        set_tweak(Tweak::SkyGlow,true);
        Device changed;platform::PcSceneRenderer reused(changed);load(reused,store);
        reused.globals().put_byte(0x740c9c,ps14?1:0);
        reused.render_frame(events,0x20);census(changed,reused);
        check(changed.exposure&&changed.shaders!=baseline.shaders,"ON links distinct exposure programs");
        std::size_t off_objects=0,on_objects=0;
        for(unsigned cycle=0;cycle<5;++cycle){
            set_tweak(Tweak::SkyGlow,false);reused.render_frame(events,0x20);census(changed,reused);
            check(changed.shaders==baseline.shaders&&!changed.exposure,"ON to OFF matches a fresh OFF renderer");
            check(reused.globals().w(0x95af08)==windowed,"OFF restores the ini glare switch and preserves other bytes");
            check(reused.globals().sky_reduce_half==0,"OFF deactivates the Sky Glow half-size target");
            const auto target=reused.globals().w(0x8a8c14);
            check(windowed==1?!target:changed.dimensions(target,640,480),"OFF uses original PC glare targets when requested by ini");
            if(cycle)check(changed.live_objects()==off_objects,"Repeated OFF does not leak GPU object owners");
            off_objects=changed.live_objects();
            set_tweak(Tweak::SkyGlow,true);reused.render_photo_pass(events,0x20);census(changed,reused);
            check(changed.exposure&&reused.globals().sky_reduce_half!=0,"Photo and normal frames both reactivate Sky Glow");
            if(cycle)check(changed.live_objects()==on_objects,"Repeated ON reuses linked shaders and targets");
            on_objects=changed.live_objects();
        }
        const auto quality=glow_quality();
        for(auto selected:{GlowQuality::Low,GlowQuality::Medium,GlowQuality::VeryHigh,GlowQuality::High}){
            const auto previous=reused.globals().w(0x8a8c14);
            const auto old_quality=glow_quality();set_glow_quality(selected);
            reused.render_frame(events,0x20);
            const auto target=reused.globals().w(0x8a8c14);
            check(selected==old_quality||target!=previous,"Live bloom quality changes rebuild render targets");
            check(changed.live_objects()==on_objects,"Changing bloom quality does not leak render targets or shader owners");
            check(!sky_glow_target_stale(),"The rendered frame commits its new bloom quality");
        }
        set_glow_quality(quality);
    }
    set_tweak(Tweak::SkyGlow,saved);
    std::filesystem::remove(folder/"outrun2006.ini");std::filesystem::remove(folder);
    std::printf("sky_glow_toggle: %u checks passed\n",checks);
}
