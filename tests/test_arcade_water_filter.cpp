// Exercise material sampler transitions with an owned retail water material.
#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/pc_pmt_loader.hpp"
#include "platform/pc_d3d9_state.hpp"
#include "platform/retail_asset_store.hpp"
#include "enhancements/arcade_models.hpp"
#include "enhancements/tweaks.hpp"
#include "system/exe_image.hpp"
#include <cstdio>
#include <cstdlib>
using namespace outrun;
static unsigned checks;
static void check(bool ok,const char* message){++checks;if(!ok){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
int main(int argc,char** argv){try{
    check(argc==2,"Provide the owned PC asset root");
    check(platform::exe_image_loaded(),"Load the owned executable image through OR2_EXE");
    platform::RetailAssetStore store;std::string error;std::vector<std::uint8_t> bytes;
    check(platform::retail_asset_store_open(store,argv[1],&error),"Open owned assets");
    check(platform::retail_asset_read_relative_inflated(store,"STAGE/LAKE/cs_cs_lake_pmt.sz",bytes,128u<<20,&error),"Read actual lake water material");
    platform::PcSoftD3D9Device device(32,24);device.count_only=true;platform::PcSceneRenderer scene(device);
    check(scene.load_bank(0xda,std::move(bytes),error),"Load real PMT resources and shaders");
    auto& ctx=scene.flush_context();auto* bank=ctx.bank(0xda);auto view=bank->view();
    unsigned object=0,material=0;
    for(unsigned i=0;i<bank->object_count_0c&&!object;++i){
        const auto o=view.u32(bank->object_table_20)+i*0x3c,info=view.u32(o+0x18),mats=view.u32(o+0x34);
        for(unsigned k=0;k<view.u32(info+0x2c);++k)if(((view.u32(mats+k*0x58+4)>>19)&15)==5){object=o;material=mats+k*0x58;break;}
    }
    check(object!=0,"Owned course contains a mode-5 water material");
    // Keep one actual object/material. Only the ownership tag and shading mode
    // change, so consecutive calls have identical texture-stage flag words.
    bank->object_count_0c=1;view.put32(bank->object_table_20,object);
    view.put32(view.u32(object+0x18)+0x2c,1);view.put32(object+0x34,material);
    const auto flags=view.u32(material+4);const auto saved=enhancements::tweak_anisotropy();
    enhancements::set_tweak_anisotropy(16);
    auto census=[&]{platform::render_pass_record_4044f0(scene.globals(),0,0,1,128,15);platform::render_material_census(ctx,0xda);};
    auto linear=[&]{return device.get_sampler_state(0,platform::d3d9::SAMP_MINFILTER)==2&&device.get_sampler_state(0,platform::d3d9::SAMP_MAGFILTER)==2;};
    auto anisotropic=[&]{return device.get_sampler_state(0,platform::d3d9::SAMP_MINFILTER)==3&&device.get_sampler_state(0,platform::d3d9::SAMP_MAXANISOTROPY)==16;};
    const std::array<unsigned,6> cube_states{platform::d3d9::SAMP_MINFILTER,platform::d3d9::SAMP_MAGFILTER,platform::d3d9::SAMP_MIPFILTER,platform::d3d9::SAMP_MAXANISOTROPY,platform::d3d9::SAMP_MIPMAPLODBIAS,platform::d3d9::SAMP_MAXMIPLEVEL};
    // Original live GL state: cube max level 0 despite NEAREST_MIPMAP_LINEAR.
    const std::array<unsigned,6> original_cube{2,2,0,4,0xbf000000,1},arcade_cube{1,2,0,1,0,0};
    for(unsigned k=0;k<6;++k)device.set_sampler_state(3,cube_states[k],original_cube[k]);
    auto cube=[&](const auto& expected){for(unsigned k=0;k<6;++k)check(device.get_sampler_state(3,cube_states[k])==expected[k],"Cube sampler transition preserves its original or arcade policy");};
    view.put32(object,0);census();cube(original_cube);check(anisotropic(),"PC water retains the user's optional anisotropy");
    // The glow/headlight UP passes set filters directly between PMT flushes.
    // The next course material may have identical layer flag words.
    device.set_sampler_state(0,platform::d3d9::SAMP_MINFILTER,2);
    device.set_sampler_state(0,platform::d3d9::SAMP_MAGFILTER,2);
    device.set_sampler_state(0,platform::d3d9::SAMP_MIPFILTER,0);
    census();check(anisotropic(),"A new PMT flush restores scenery filtering after a direct effect draw");

    view.put32(object,enhancements::ArcadeObjectLightingTag);census();cube(arcade_cube);check(linear(),"Arcade water retains authored linear bump sampling");
    view.put32(material+4,flags&~(15u<<19));census();cube(original_cube);check(anisotropic(),"Arcade scenery restores anisotropy with unchanged layer flags");
    view.put32(material+4,flags);census();cube(arcade_cube);check(linear(),"Returning to water restores linear filtering");
    platform::render_reset_states_408880(ctx,0);census();cube(arcade_cube);check(linear(),"Pass reset does not lose the water sampling policy");
    view.put32(object,0);census();cube(original_cube);check(anisotropic(),"Mixed bank restores PC sampling after arcade water");
    // Exercise the mountain billboard through real material transitions too.
    check(platform::retail_asset_read_relative_inflated(store,"STAGE/LAKE/cs_cs_lake_pmt.sz",bytes,128u<<20,&error),"Read actual lake backdrop material");
    auto backdrop=[&](unsigned id){
        check(scene.load_bank(id,bytes,error),"Load independent backdrop bank");
        auto* target=ctx.bank(id);auto data=target->view();unsigned found=0;
        for(unsigned i=0;i<target->object_count_0c&&!found;++i){
            const auto o=data.u32(target->object_table_20)+i*0x3c,info=data.u32(o+0x18),mats=data.u32(o+0x34);
            for(unsigned k=0;k<data.u32(info+0x2c);++k)if(data.u32(mats+k*0x58+0x18)==61u&&data.u32(mats+k*0x58+4)==0x5400u){
                target->object_count_0c=1;data.put32(target->object_table_20,o);
                data.put32(data.u32(o+0x18)+0x2c,1);data.put32(o+0x34,mats+k*0x58);found=o;break;}
        }
        check(found!=0,"Backdrop fixture is nonempty");
    };
    backdrop(0x10);backdrop(0x11);
    platform::render_material_census(ctx,0x10);
    check(device.get_sampler_state(0,platform::d3d9::SAMP_ADDRESSV)==3u,"Lake mountain top does not wrap ground texels into the sky");
    platform::render_material_census(ctx,0x11);
    check(device.get_sampler_state(0,platform::d3d9::SAMP_ADDRESSV)==1u,"Unrelated bank restores its authored wrapping");
    enhancements::set_tweak_anisotropy(saved);
    check(device.errors.empty(),"Material transitions introduce no device error");
    std::printf("arcade_water_filter: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Water sampler exception: %s\n",e.what());return 2;}}
