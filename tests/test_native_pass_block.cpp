// The typed pass block against the compatibility flush (host, needs OR2_EXE): the environment writers 40D840
// (40D870 fog, 40DD70 colours, 410740 / 4107A0 lights) and 410710 run on a state device over random records, then
// 1. the flush-state adapter's block (platform/pc_native_pass_block.hpp) matches every pass register and fog
//    state the flush uploaded (c12, c21..31, c44..49, the fog states), bit for bit;
// 2. the record-side producers (render/native_pass_block.hpp) give the same lights and fog from the source
//    records alone, which typed producers will read without the flush;
// 3. the adapter reports a stale c26 / c27 (ambient changed after the directional light) instead of hiding it.
#include "platform/pc_native_pass_block.hpp"
#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "enhancements/tweaks.hpp"
#include "system/exe_image.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace outrun;
using namespace outrun::platform;
namespace np=render::native_pass;
namespace typed=render::typed;

static unsigned checks,failures;
static void check(bool ok,const char* what){++checks;if(!ok){++failures;if(failures<40)std::fprintf(stderr,"FAIL %s\n",what);}}
static std::uint32_t seed=0x2545f491u;
static std::uint32_t next(){seed=seed*1664525u+1013904223u;return seed;}
static float uniform(float lo,float hi){return lo+(hi-lo)*float(next()>>8)/float(1u<<24);}

// One 0xA0 environment light record: +00 enabled, +04 D3DLIGHT9, +6C light colour, +78 ambient, +90 power.
static void light_record(driving::Bytes b,std::uint32_t type,bool enabled){
    b.put32(0,enabled?1u:0u);b.put32(4,type);
    for(unsigned k=0;k<12;++k)b.putf(8+k*4,uniform(0.f,1.2f));          // diffuse, specular, ambient
    for(unsigned k=0;k<6;++k)b.putf(0x38+k*4,uniform(-50.f,50.f));      // position, direction
    b.putf(0x50,uniform(10.f,300.f));b.putf(0x54,uniform(0.5f,2.f));    // range, falloff
    for(unsigned k=0;k<3;++k)b.putf(0x58+k*4,uniform(0.f,0.1f));        // attenuation
    const float phi=uniform(0.4f,1.4f);b.putf(0x64,phi*uniform(0.2f,0.9f));b.putf(0x68,phi);   // theta < phi
    for(unsigned k=0;k<6;++k)b.putf(0x6c+k*4,uniform(0.f,1.f));         // light colour, ambient
    const float powers[]{0.25f,1.f,1.5f,2.f,3.5f};b.putf(0x90,powers[next()%5u]);
}
static np::LightRecord record_of(driving::Bytes b){np::LightRecord r;for(unsigned k=0;k<26;++k)r.words[k]=b.u32(4+k*4);return r;}
static bool same(const typed::Vector& a,const typed::Vector& b){return std::memcmp(a.data(),b.data(),16)==0;}
static bool same_light(const typed::Light& a,const typed::Light& b){
    return a.kind==b.kind&&a.enabled==b.enabled&&same(a.diffuse,b.diffuse)&&same(a.specular,b.specular)&&same(a.ambient,b.ambient)&&
           same(a.scaled_specular,b.scaled_specular)&&same(a.attenuation_terms,b.attenuation_terms)&&same(a.cone_terms,b.cone_terms)&&
           a.range==b.range&&a.falloff==b.falloff&&a.theta==b.theta&&a.phi==b.phi;
}

int main(){try{
    if(!exe_image_autoload()){std::fprintf(stderr,"native_pass_block: OR2_EXE (the owned EXE or its cache) is required\n");return 1;}
    PcSoftD3D9Device device(16,16);PcSceneRenderer scene(device);auto& c=scene.flush_context();
    std::vector<std::uint8_t> lights(0x960),fog(0x54);
    driving::Bytes lv(lights.data(),lights.size()),fv(fog.data(),fog.size());
    const auto constants=pc_native_pass_fog_constants();
    const bool prior_arcade=enhancements::tweak_on(enhancements::Tweak::ArcadeModels);
    // Environment 0's slots: 899B98 directional, 89A138 / 89A1D8 spots, 899D78 / 899E18 points.
    const std::uint32_t offsets[5]{0x0u,0x5a0u,0x640u,0x1e0u,0x280u},types[5]{3u,2u,2u,1u,1u};
    unsigned cases=0,fog_cases[5]{};
    for(unsigned round=0;round<600u;++round){
        for(unsigned s=0;s<5u;++s)light_record(lv.sub(offsets[s],0xa0),types[s],s==0u||next()%4u!=0u);
        // Fog: every mode 0..4, on/off, densities either side of the 619A34 threshold.
        const std::uint32_t mode=next()%5u;
        np::FogRecord fr{next()%5u!=0u?1u:0u,mode,uniform(0.f,200.f),uniform(200.f,4000.f),
                         next()%6u==0u?constants.minimum_density*0.5f:uniform(0.0001f,0.01f),next()};
        fv.put32(0,fr.enabled);fv.put32(4,fr.mode);fv.putf(8,fr.start);fv.putf(12,fr.end);fv.putf(16,fr.density);fv.put32(20,fr.colour);
        const bool pixel_fog=next()%2u!=0u,arcade=next()%3u==0u;
        enhancements::set_tweak(enhancements::Tweak::ArcadeModels,arcade);
        PcEnvironmentRenderTables tables{lv,fv,std::uint8_t(pixel_fog?1u:0u)};
        render_environment_40d840(c,0,2,tables);
        ++cases;++fog_cases[mode];

        // 1. The adapter against the registers and states the flush uploaded.
        PcNativePassStatus status;
        const auto block=pc_native_pass_block(c.g,device,&status);
        check(status.fog_available,"the state device's mirror is readable");
        check(status.environment_current,"c26 / c27 follow the current colours after 40D840");
        const auto problems=pc_native_pass_block_check(block,device,c.g.animation().specular_colours!=0u);
        for(const auto& p:problems)std::fprintf(stderr,"round %u: %s\n",round,p.c_str());
        check(problems.empty(),"adapter block = flush registers and fog states");
        // 2. The record-side producers alone, in 40D840's order (40DD70, 410740, 4107A0 x 5).
        {   np::LightSet set;const auto d=lv.sub(0,0xa0);
            set.colours({d.f32(0x6c),d.f32(0x70),d.f32(0x74),1.f},{d.f32(0x78),d.f32(0x7c),d.f32(0x80),1.f});
            set.reset();
            for(unsigned s=0;s<5u;++s){const auto b=lv.sub(offsets[s],0xa0);set.add(record_of(b),b.u32(0)!=0u,b.f32(0x90));}
            typed::PassBlock e;set.apply(e);
            for(unsigned s=0;s<5u;++s){
                check(e.lights[s].enabled==block.lights[s].enabled,"record slot enabled = flush slot enabled");
                if(e.lights[s].enabled)check(same_light(e.lights[s],block.lights[s]),"record light = flush light");
            }
            check(same(e.environment_diffuse,block.environment_diffuse)&&same(e.environment_ambient,block.environment_ambient)&&
                  same(e.ambient_lit,block.ambient_lit)&&same(e.ambient,block.ambient)&&same(e.light_colour,block.light_colour),
                  "record environment = flush environment");
        }
        {   auto from_record=block;
            from_record.fog=np::fog(fr,{pixel_fog,arcade,false},constants);
            const auto fog_problems=pc_native_pass_block_check(from_record,device,c.g.animation().specular_colours!=0u);
            for(const auto& p:fog_problems)std::fprintf(stderr,"round %u fog record mode %u on %u pixel %d arcade %d: %s\n",round,fr.mode,fr.enabled,int(pixel_fog),int(arcade),p.c_str());
            check(fog_problems.empty(),"record fog = flush fog states and c12");
        }
    }
    // 3. 410710 after the directional light: the PC keeps the older c26 / c27; the adapter says so.
    {   enhancements::set_tweak(enhancements::Tweak::ArcadeModels,false);
        PcEnvironmentRenderTables tables{lv,fv,0};render_environment_40d840(c,0,2,tables);
        render_light_ambient_410710(c,{0.31f,0.27f,0.19f,1.f});
        PcNativePassStatus status;(void)pc_native_pass_block(c.g,device,&status);
        check(!status.environment_current,"ambient changed after the directional light is reported");
        // ... and 410740 / 4107A0 after it (race_course_passes' order) makes it current again.
        render_lights_reset_410740(c);render_light_add_4107a0(c,lv.sub(0,0x94));
        const auto block=pc_native_pass_block(c.g,device,&status);
        check(status.environment_current,"410710 then 410740 / 4107A0: current");
        check(pc_native_pass_block_check(block,device,false).empty(),"410710 then 410740 / 4107A0: registers match");
    }
    // 4. The producer seeds: a texture matrix (410F90 slot 2) and a world (slot 6, its inverse kept in 95DBE0).
    {   std::array<float,16> texture{},world{};
        for(unsigned k=0;k<16u;++k)texture[k]=uniform(-2.f,2.f);
        world={2.f,0.f,0.f,0.f, 0.f,4.f,0.f,0.f, 0.f,0.f,8.f,0.f, 1.f,2.f,3.f,1.f};
        render_set_matrix_410f90(c,texture,2);render_set_matrix_410f90(c,world,6);
        const auto seeds=pc_native_pass_seeds(c.g);
        check(std::memcmp(seeds.texture_matrices[0].data(),texture.data(),64)==0,"seed texture matrix = 410F90 slot 2");
        check(seeds.inverse_world[0]==.5f&&seeds.inverse_world[5]==.25f&&seeds.inverse_world[10]==.125f&&seeds.inverse_world[12]==-.5f,
              "seed inverse world = 411060's inverse");
    }
    enhancements::set_tweak(enhancements::Tweak::ArcadeModels,prior_arcade);
    std::printf("native_pass_block: %u checks, %u failures; %u environments (fog modes 0..4: %u %u %u %u %u)\n",
                checks,failures,cases,fog_cases[0],fog_cases[1],fog_cases[2],fog_cases[3],fog_cases[4]);
    return failures?1:0;
}catch(const std::exception& e){std::fprintf(stderr,"native_pass_block: %s\n",e.what());return 1;}}
