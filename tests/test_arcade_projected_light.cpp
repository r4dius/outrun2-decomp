// Lindbergh's real road VP195 / FP329 project stage 3 per fragment.
#include "enhancements/arcade_models.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/pc_vertex_shader_setup.hpp"
#include <cstdio>
#include <cstdlib>
using namespace outrun;
using namespace platform;
using namespace platform::pc_shader;
struct Device:PcSoftD3D9Device{Device():PcSoftD3D9Device(8,8){}const PcShaderProgram& program(unsigned h){return object(h)->program;}};
static unsigned checks;
static void check(bool b,const char* m){++checks;if(!b){std::fprintf(stderr,"FAIL: %s\n",m);std::exit(1);}}
int main(int argc,char** argv){try{
    check(argc==3,"Provide owned PC and arcade roots");std::vector<unsigned char> file;
    auto mask=enhancements::arcade_headlight_mask(argv[2]);
    check(mask.size()==128u+256u*256u*4u,"Decode the cabinet's 256-square headlight cookie");
    driving::Bytes image(mask.data(),mask.size());
    check(image.u32(12)==256&&image.u32(16)==256&&image.u32(128)==0,
          "The original cookie has a transparent border");
    check(image.u32(128+4*(128*256+128))!=0,"The original cookie contains the lit center");
    check(enhancements::arcade_model_file(argv[2],"stage/lasv/cs_cs_lasv_pmt.sz",std::string(argv[1])+"/stage/lasv/cs_cs_lasv_pmt.sz",file),"Convert the genuine road");
    driving::Bytes all(file.data(),file.size());auto data=all.sub(16,all.u32(8));
    const auto group=data.sub(data.u32(24+48),44),material=data.sub(data.u32(24+52)+4*88,88);
    check(material.u32(4)==0x5406,"Actual two-sided road material with an additive light map");
    Device d;PcShaderCache cache;std::array<unsigned char,24> record{};driving::Bytes rec(record.data(),record.size());
    PcShaderGlobals globals;globals.arcade_lighting=true;material_setup_40fd70(rec,material,group,d,cache,globals);
    const auto program=d.program(rec.u32(0));std::array<V4,256> c{};c[0]={0,0,0,1};
    c[64]={1,0,0,0};c[65]={0,1,0,0};c[66]={0,0,1,0};c[67]={0,0,0,1};
    c[80]={.3f,0,.5f,2};c[81]={0,.2f,.5f,3};c[82]={0,0,1,0};c[83]={0,0,.1f,1};
    for(unsigned i=0;i<64;++i){VsState v;v.C=c.data();v.V[0]={float(i)-32,2.f,float(i)+10,1};v.V[3]={0,1,0,0};pc_shader_run_vs(program,v);
        for(unsigned j=0;j<4;++j){float expected=0;for(unsigned k=0;k<4;++k)expected+=v.V[0][k]*c[80+j][k];check(std::fabs(v.oT[3][j]-expected)<1e-5f,"Arcade road outputs the original homogeneous light-projector coordinate");}
        check(v.oT[4].w==-4,"Only the arcade projector selects homogeneous division");
    }
    globals.arcade_lighting=false;material_setup_40fd70(rec,material,group,d,cache,globals);VsState pc;pc.C=c.data();pc.V[0]={10,2,20,1};pc_shader_run_vs(d.program(rec.u32(0)),pc);
    check(pc.oT[4].w==0&&pc.oT[3].w==0,"Ordinary PC linked programs retain their original outputs");
    for(float q:{.25f,1.f,4.f,20.f}){
        V4 observed{};PsSampling io;io.arcade_projector=true;
        io.sample=[&](int stage,const V4& coordinate){check(stage==3,"The original light uses texture stage 3");observed=coordinate;return V4{};};
        Ps14State a;a.io=&io;Ps11State b;b.io=&io;
        a.sample(3,{2,3,4,q});check(std::fabs(observed.x-2/q)<1e-6f&&std::fabs(observed.y-3/q)<1e-6f,"PS1.4 divides after interpolation as FP329 does");
        b.sample(3,{2,3,4,q});check(std::fabs(observed.x-2/q)<1e-6f&&std::fabs(observed.y-3/q)<1e-6f,"PS1.1 uses the same original projective convention");
        io.arcade_projector=false;a.sample(3,{2,3,4,q});check(observed.x==2&&observed.y==3,"PC sampling convention remains unchanged");
    }
    // The genuine recorded road combines MODULATE2X, additive light map,
    // then the projected light. Original FP329 saturates each stage.
    std::vector<unsigned> words{0xffff0104u};
    for(unsigned va:{0x61eeacu,0x7f000060u,0x61f1a0u,0x61f0a8u,0x61f1b8u,0x61f0e0u,0x61f218u}){
        const auto t=pc_shader_tokens(va);words.insert(words.end(),t.begin()+1,t.end()-1);
    }
    words.push_back(0xffff);PcShaderProgram road;check(pc_shader_split(words.data(),road),"Split the genuine recorded road combiner");
    for(unsigned i=0;i<256;++i){
        const V4 base{.8f,.4f,.2f,1},map{.6f,.1f,.8f,1},lamp{.3f,.8f,.1f,1};
        PsSampling io;io.arcade_projector=true;io.sample=[&](int n,const V4&){return n==0?base:n==1?map:lamp;};
        std::array<V4,8> constants{};constants[6]={.5f,.5f,.5f,1};
        Ps14State pixel;pixel.io=&io;pixel.PC=constants.data();pixel.VC[0]={float(i)/255,float(i)/255,float(i)/255,1};
        pc_shader_run_ps14(road,pixel);
        for(unsigned j=0;j<3;++j){const float expected=std::min(1.f,std::min(1.f,std::min(1.f,2*base[j]*pixel.VC[0][j])+map[j])+lamp[j]*.5f);check(std::fabs(pixel.R[0][j]-expected)<1e-6f,"Original arcade stage saturation before fog and glow");}
    }
    {
        PsSampling io;io.arcade_projector=true;io.sample=[](int,const V4&){return V4{.1f,.1f,.1f,1};};
        std::array<V4,8> c{};Ps14State pixel;pixel.io=&io;pixel.PC=c.data();pixel.VC[0]={.1f,.1f,.1f,1};pixel.VC[1]={.7f,.4f,.2f,1};
        pc_shader_run_ps14(road,pixel);
        check(pixel.secondary_after_fog.x==.7f&&pixel.secondary_after_fog.y==.4f&&pixel.secondary_after_fog.z==.2f,"FP329 preserves the secondary light outside the fog blend");
        check(std::fabs(pixel.R[0].x-.12f)<1e-6f,"Base lighting excludes the deferred secondary highlight");
    }
    shader_cache_release_40f650(cache,d);
    std::printf("arcade_projected_light: %u checks using the actual Las Vegas road material\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Projector exception: %s\n",e.what());return 2;}}
