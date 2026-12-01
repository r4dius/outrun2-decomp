#include "platform/pc_ffp_dead_draw.hpp"
#include <array>
#include <cstdio>
#include <limits>
#include <stdexcept>
namespace {
using Render=std::array<unsigned,256>;using Stages=std::array<std::array<unsigned,33>,8>;
struct Vertex{float x,y,z,rhw;unsigned colour;float u,v;};static_assert(sizeof(Vertex)==28);
unsigned checks{};
void check(bool yes,const char* why){++checks;if(!yes)throw std::runtime_error(why);}
}
int main(){try{
 Render render{};Stages stages{};render[27]=1;render[19]=5;render[20]=6;render[171]=1;
 stages[0][1]=stages[0][4]=4;stages[0][2]=stages[0][5]=2;stages[1][1]=1;
 Vertex vertices[]{{0,0,.5f,1,0x00ffffff,0,0},{8,0,.5f,1,0x00123456,1,0},{0,8,.5f,1,0x00ff0000,0,1},{8,8,.5f,1,0x00000000,1,1}};
 auto skip=[&](unsigned ps=0,unsigned fvf=0x144,unsigned stride=28,bool query=false){return outrun::platform::ffp_zero_alpha_up_can_skip(render,stages,ps,fvf,vertices,4,stride,query);};
 for(unsigned destination: {2u,6u})for(unsigned texture_first=0;texture_first<2;++texture_first){
  render[20]=destination;stages[0][2]=stages[0][5]=texture_first?2u:0u;stages[0][3]=stages[0][6]=texture_first?0u:2u;
  check(skip(),"Source alpha zero with either operand order is an identity");
 }
 const auto r=render;const auto s=stages;
 for(unsigned key: {52u,28u,206u,26u,194u}){render[key]=1;check(!skip(),"Stencil/fog/separate alpha/dither/sRGB must retain the draw");render=r;}
 check(!skip(0,0x144,28,true),"Observable occlusion or diagnostic sample counts keep the draw");
 render[29]=1;check(skip(),"FVF0x144 has no specular vertex; its shader emits zero specular");render=r;
 render[7]=render[14]=1;check(!skip(),"Depth-writing draw remains");render[7]=0;check(skip(),"Disabled depth cannot write even with ZWRITE set");render=r;
 for(unsigned factor=1;factor<=16;++factor){render[19]=factor;check(skip()==(factor==5),"Only source alpha blend is proved");}render=r;
 for(unsigned factor=1;factor<=16;++factor){render[20]=factor;check(skip()==(factor==2||factor==6),"Only identity destination factors are proved");}render=r;
 for(unsigned op=0;op<=6;++op){render[171]=op;check(skip()==(op==1),"Only ADD is proved");}render=r;
 check(!skip(1),"Bound pixel shader falls back");check(!skip(0,0x244),"Multi-stage vertex format falls back");check(!skip(0,0x144,32),"Unknown layout falls back");
 for(unsigned i=0;i<4;++i){vertices[i].colour|=0x01000000u;check(!skip(),"Any visible-alpha vertex keeps the draw");vertices[i].colour&=0xffffffu;}
 for(unsigned key: {1u,4u}){stages[0][key]=2;check(!skip(),"Unknown stage operation falls back");stages=s;}
 for(unsigned key: {2u,3u,5u,6u}){stages[0][key]|=16;check(!skip(),"Complemented arguments fall back");stages=s;}
 stages[1][1]=4;check(!skip(),"A second stage can replace alpha");stages=s;stages[0][28]=5;check(!skip(),"Temporary result target falls back");stages=s;
 const auto vertex=vertices[0];
 for(unsigned at: {0u,4u,8u,12u,20u,24u}){float nan=std::numeric_limits<float>::quiet_NaN();std::memcpy(reinterpret_cast<unsigned char*>(vertices)+at,&nan,4);check(!skip(),"Nonfinite vertex values fall back");vertices[0]=vertex;}
 vertices[0].rhw=0;check(!skip(),"Nonpositive reciprocal W falls back");vertices[0]=vertex;
 std::printf("FFP dead-draw proof: %u guard/layout checks\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FFP dead-draw proof: %s\n",e.what());return 1;}}
