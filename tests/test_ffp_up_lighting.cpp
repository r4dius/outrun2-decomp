#include "platform/pc_soft_d3d9.hpp"
#include <cmath>
#include <cstdio>
#include <stdexcept>
using namespace outrun::platform;
namespace {
unsigned checks;
void check(bool ok,const char* message){++checks;if(!ok)throw std::runtime_error(message);}
struct Vertex {float x,y,z;unsigned colour;};
}
int main(){try{
    PcSoftD3D9Device d(32,32);
    d.set_render_state(d3d9::RS_CULLMODE,d3d9::CULL_NONE);d.set_render_state(d3d9::RS_ZENABLE,0);
    d.set_render_state(d3d9::RS_ALPHABLENDENABLE,0);d.set_render_state(147,1);
    d.set_texture_stage_state(0,1,2);d.set_texture_stage_state(0,2,0);
    d.set_texture_stage_state(0,4,2);d.set_texture_stage_state(0,5,0);
    float material[17]{};material[3]=1;material[12]=material[13]=material[14]=.75f;d.set_material(material);
    unsigned light[26]{};light[0]=3;
    for(unsigned i=9;i<12;++i)light[i]=d3d9::u(.1f);
    light[18]=d3d9::u(1.f);d.set_light(0,light);d.light_enable(0,1);
    const Vertex vertices[]{{-.9f,-.9f,.5f,0x80808080},{0,.9f,.5f,0x80808080},{.9f,-.9f,.5f,0x80808080}};
    d.set_fvf(0x42);
    for(bool lit:{false,true,false}){
        d.set_render_state(d3d9::RS_LIGHTING,lit);d.clear(1,0,1,0);d.draw_primitive_up(4,1,vertices,sizeof(Vertex));
        const auto& pixels=d.rgba();const unsigned at=(16*32+16)*4;
        const unsigned expected=lit?204u:128u;
        for(unsigned c=0;c<3;++c)check(std::abs(int(pixels[at+c])-int(expected))<=1,
            "Normal-less UP vertices retain emissive and ambient lighting when D3DRS_LIGHTING is enabled");
        check(pixels[at+3]==128,"Diffuse vertex alpha survives fixed-function lighting");
    }
    // Indexed UP has already performed lighting before expanding its vertices.
    // It must suppress a second lighting evaluation in DrawPrimitiveUP.
    struct NormalVertex {float x,y,z,nx,ny,nz;unsigned colour;};
    const NormalVertex normal_vertices[]{{-.9f,-.9f,.5f,0,0,1,0x80808080},{0,.9f,.5f,0,0,1,0x80808080},{.9f,-.9f,.5f,0,0,1,0x80808080}};
    const unsigned short indices[]{0,1,2};
    d.set_fvf(0x52);d.set_render_state(d3d9::RS_LIGHTING,1);d.clear(1,0,1,0);
    d.draw_indexed_primitive_up(4,0,3,1,indices,0x65,normal_vertices,sizeof(NormalVertex));
    const auto& pixels=d.rgba();for(unsigned c=0;c<3;++c)check(std::abs(int(pixels[(16*32+16)*4+c])-204)<=1,"Indexed UP lighting is evaluated once");
    check(d.get_render_state(d3d9::RS_LIGHTING)==1&&d.fvf()==0x52,"Indexed UP restores lighting and vertex format");
    d.set_fvf(0x42);d.clear(1,0,1,0);
    d.draw_indexed_primitive_up(4,0,3,1,indices,0x65,vertices,sizeof(Vertex));
    for(unsigned c=0;c<3;++c)check(std::abs(int(d.rgba()[(16*32+16)*4+c])-204)<=1,
        "Shared indexed expansion also lights normal-less Switch UP vertices");
    std::printf("ffp_up_lighting: %u checks, missing normals, alpha, toggles and indexed expansion\n",checks);
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
