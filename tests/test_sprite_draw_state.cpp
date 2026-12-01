// Mixed masked/unmasked sprite lists must select the layout of each draw.
// No game loop, audio device, GPU or retail assets are required.
#include "platform/pc_sprite_2d.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include <cstdio>
#include <cstring>
#include <stdexcept>
using namespace outrun;
namespace {
unsigned checks{},failures{};
void check(bool ok,const char* text){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",text);}}
void word(unsigned char* p,unsigned at,unsigned v){std::memcpy(p+at,&v,4);}
void real(unsigned char* p,unsigned at,float v){std::memcpy(p+at,&v,4);}
class Device:public platform::PcSoftD3D9Device {
public:
 Device():PcSoftD3D9Device(64,48){}
 void draw_primitive_up(unsigned type,unsigned n,const void* data,unsigned stride)override{
  layouts.push_back({fvf(),stride});PcSoftD3D9Device::draw_primitive_up(type,n,data,stride);
 }
 std::vector<std::pair<unsigned,unsigned>> layouts;
};
void record(unsigned char* p,unsigned texture,unsigned flags){
 word(p,4,0xffffffff);word(p,8,flags);word(p,12,texture);
 for(unsigned k=0;k<16;++k)real(p,0x14+4*k,k%5==0?1.f:0.f);
 for(unsigned k=0;k<4;++k){real(p,0x54+k*12,k>=2?8.f:0.f);real(p,0x58+k*12,k&1?8.f:0.f);}
 const float uv[]{1,0,1,1,0,1,0,0};for(unsigned k=0;k<8;++k)real(p,0x84+k*4,uv[k]);
 word(p,0xac,3);word(p,0xb0,3);
}
}
int main(){try{
 Device d;platform::PcRenderGlobals globals;platform::PcFlushContext ctx{d,globals,{},{}};
 const auto texture=d.create_texture(8,8,1,0,21,0);
 for(unsigned layers=2;layers<=4;++layers)for(unsigned alpha:{0u,0x80000u}){
  platform::PcSprite2dState s;const auto before=d.layouts.size();
  auto* head=s.nodes.data();auto* mask=head+platform::Pc2dNodeBytes;auto* plain=mask+platform::Pc2dNodeBytes;
  word(head,0,platform::Pc2dNodeBase+platform::Pc2dNodeBytes);
  word(mask,0,platform::Pc2dNodeBase+2*platform::Pc2dNodeBytes);word(mask,12,1);word(plain,12,1);
  record(mask+0x58,texture,0x40041u|alpha);record(plain+0x58,texture,0x41);
  word(mask+0x58,0xb4,platform::Pc2dMaskBase);
  for(unsigned k=0;k<layers-1;++k){auto* r=s.masks_986b34.data()+k*platform::Pc2dRecordBytes;record(r,texture,0x41);
   if(k+2<layers)word(r,0xb4,platform::Pc2dMaskBase+(k+1)*platform::Pc2dRecordBytes);}
  s.heads_956c00[0]=platform::Pc2dNodeBase;s.count_95b220=3;
  platform::pc_2d_flush_42d710(s,ctx,nullptr,0,1,0);
  check(!s.missing,"Mixed sprite list completes without a renderer fault");
  check(d.layouts.size()==before+2,"Masked and ordinary sprites are both drawn");
  if(d.layouts.size()==before+2){
   check(d.layouts[before]==std::pair<unsigned,unsigned>{0x44u+layers*0x100u,20+8*layers},"Mask retains its multi-texture vertex format");
   check(d.layouts[before+1]==std::pair<unsigned,unsigned>{0x144u,28u},"Ordinary sprite restores its own format after the mask");
  }
  check(d.errors.empty(),"No undersized vertex reads after a masked sprite");d.errors.clear();
 }
 std::printf("Sprite draw state: %u checks, %u failures\n",checks,failures);return failures?1:0;
}catch(const std::exception& e){std::fprintf(stderr,"Sprite draw exception: %s\n",e.what());return 2;}}
