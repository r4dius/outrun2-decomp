#include "platform/pc_dds_alpha_floor.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <random>
using namespace outrun::platform;
unsigned checks=0;
unsigned original(const PcDdsTexture& t){
 unsigned lo=255;
 for(const auto& face:t.faces)for(const auto& lv:face){const auto* d=lv.data.data();const auto n=lv.data.size();
  switch(t.format){
  case PcDdsTexture::Format::rgba8:for(std::size_t i=3;i<n;i+=4)lo=std::min<unsigned>(lo,d[i]);break;
  case PcDdsTexture::Format::bc1:for(std::size_t b=0;b+8<=n;b+=8){const unsigned a=d[b]|d[b+1]<<8,c=d[b+2]|d[b+3]<<8;if(a>c)continue;for(unsigned k=0;k<4;++k)for(unsigned j=0;j<4;++j)if(((d[b+4+k]>>(j*2))&3u)==3u)lo=0;}break;
  case PcDdsTexture::Format::bc2:for(std::size_t b=0;b+16<=n;b+=16)for(unsigned k=0;k<8;++k)lo=std::min(lo,std::min(d[b+k]&15u,unsigned(d[b+k]>>4))*17u);break;
  case PcDdsTexture::Format::bc3:for(std::size_t b=0;b+16<=n;b+=16)lo=std::min(lo,d[b]>d[b+1]?unsigned(d[b+1]):0u);break;
  default:lo=0;break;
  }
  if(!lo)return 0;
 }
 return lo;
}
void check(const PcDdsTexture& t){++checks;if(pc_dds_alpha_floor(t)!=original(t)){std::fprintf(stderr,"FAIL alpha floor %u\n",checks);std::exit(1);}}
volatile unsigned sink;
int main(){
 std::mt19937 random(0x0a1fa);PcDdsTexture t;
 for(auto format:{PcDdsTexture::Format::bc1,PcDdsTexture::Format::bc2,PcDdsTexture::Format::bc3,PcDdsTexture::Format::rgba8}){
  t.format=format;for(unsigned run=0;run<10000;++run){t.faces.resize(1+random()%6);for(auto& face:t.faces){face.resize(1+random()%5);for(auto& lv:face){lv.data.resize(random()%257);for(auto& v:lv.data)v=std::uint8_t(random());}}check(t);}
 }
 // Both BC1 endpoint orderings and every packed selector byte.
 t.faces={{{4,4,std::vector<std::uint8_t>(8,0)}}};t.format=PcDdsTexture::Format::bc1;
 for(unsigned selectors=0;selectors<256;++selectors)for(unsigned position=4;position<8;++position)for(bool opaque:{false,true}){auto& bytes=t.faces[0][0].data;bytes.assign(8,0);bytes[0]=opaque?2:0;bytes[2]=1;bytes[position]=std::uint8_t(selectors);check(t);}
 for(auto format:{PcDdsTexture::Format::bc1,PcDdsTexture::Format::bc2,PcDdsTexture::Format::bc3})for(bool transparent:{false,true}){
  t.format=format;t.faces={{{1024,1024,std::vector<std::uint8_t>(format==PcDdsTexture::Format::bc1?524288:1048576,255)}}};
  auto& data=t.faces[0][0].data;const unsigned stride=format==PcDdsTexture::Format::bc1?8:16;
  for(unsigned i=0;i<data.size();i+=stride){data[i]=255;data[i+1]=format==PcDdsTexture::Format::bc3?200:255;if(format==PcDdsTexture::Format::bc1){data[i+2]=0;data[i+3]=0;}}
  if(transparent){if(format==PcDdsTexture::Format::bc1){data[0]=0;data[1]=0;data[2]=255;data[3]=255;}else data[1]=0;}
  check(t);double times[2]{};
  for(unsigned mode=0;mode<2;++mode){const auto begin=std::chrono::steady_clock::now();for(unsigned run=0;run<100;++run)sink=mode?pc_dds_alpha_floor(t):original(t);times[mode]=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();}
  std::printf("Alpha floor format=%u transparent=%u: original %.3f optimized %.3f ms (kernel only)\n",unsigned(format),unsigned(transparent),times[0],times[1]);
 }
 std::printf("Conservative DDS alpha floor: %u exact checks\n",checks);
}
