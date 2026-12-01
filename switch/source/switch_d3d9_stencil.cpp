// Port (GPU): the car shadows' darkening quad (4220F0, a full-screen XYZRHW draw with the stencil
// test) limited by the scissor to the screen rectangle of the shadow volumes drawn since the stencil
// was cleared (421A90, vertex program 623E38: position = v0 . c64..c67, so their rectangle is known
// on the CPU). Outside that rectangle the stencil still holds the cleared value; the quad is cut
// only when its stencil test fails on that value (and keeps it), so the image is the same. The quad
// drew one full frame of fragments per car.
#include "switch_d3d9.hpp"
#ifdef __SWITCH__
#include <algorithm>
#include <cmath>
namespace outrun::switch_runtime {
using namespace outrun::platform;
namespace {
// D3DCMPFUNC: reference FUNC stored value.
bool d3d_compare(std::uint32_t f,std::uint32_t ref,std::uint32_t value){
    switch(f){case 1:return false;case 2:return ref<value;case 3:return ref==value;case 4:return ref<=value;
        case 5:return ref>value;case 6:return ref!=value;case 7:return ref>=value;default:return true;}
}
enum Kind : std::uint32_t { KBuffer=1,KDecl,KVs,KPs,KTexture,KSurface };   // SwitchD3D9Device objects (switch_d3d9.cpp)
}
// The draw's state can change the stencil (RS 52 enable, 53..55 fail / z-fail / pass ops, 59 write mask).
bool SwitchD3D9Device::stencil_writes()const{
    return render[52]!=0u&&(render[59]&0xffu)!=0u&&(render[53]!=1u||render[54]!=1u||render[55]!=1u||
        (render[185]&&(render[186]!=1u||render[187]!=1u||render[188]!=1u)));
}
// Clear(D3DCLEAR_STENCIL): the box starts empty when the clear covers the whole depth target.
void SwitchD3D9Device::stencil_box_cleared(std::uint32_t flags,std::uint32_t value){
    if(!(flags&4u))return;
    const bool whole=viewport_[0]==0u&&viewport_[1]==0u&&viewport_[2]>=pc_w_&&viewport_[3]>=pc_h_;
    stencil_box_={whole,true,depth_target_,std::uint8_t(value),{}};
}
void SwitchD3D9Device::stencil_box_join(const DkScissor* r){
    if(!stencil_box_.known||stencil_box_.depth!=depth_target_)return;
    if(!r){stencil_box_.known=false;return;}
    if(!r->width||!r->height)return;
    auto& b=stencil_box_.box;
    if(stencil_box_.empty){b=*r;stencil_box_.empty=false;return;}
    const std::uint32_t l=std::min(b.x,r->x),t=std::min(b.y,r->y);
    const std::uint32_t rr=std::max(b.x+b.width,r->x+r->width),bb=std::max(b.y+b.height,r->y+r->height);
    b={l,t,rr-l,bb-t};
}
// A DrawPrimitiveUP that may write the stencil: a shadow volume joins its rectangle, anything else
// makes the stencil contents unknown.
void SwitchD3D9Device::stencil_box_up(const void* data,std::uint32_t stride,std::uint32_t vertices,bool xyz){
    if(!stencil_box_.known||stencil_box_.depth!=depth_target_||!stencil_writes())return;
    auto* vs=object(vertex_shader);
    DkScissor box{};
    if(xyz&&vs&&vs->kind==KVs&&vs->program.blobs.size()==1u&&vs->program.blobs[0]==72u&&volume_screen_box(data,stride,vertices,box))stencil_box_join(&box);
    else stencil_box_join(nullptr);
}
// The framebuffer rectangle of vertex program 623E38's positions (2 pixels of margin, as
// up_screen_box); false when a vertex is at or behind the eye.
bool SwitchD3D9Device::volume_screen_box(const void* data,std::uint32_t stride,std::uint32_t vertices,DkScissor& box)const{
    if(!data||!vertices||stride<12u)return false;
    const auto& c=vs_constants;
    float x0=1e30f,y0=1e30f,x1=-1e30f,y1=-1e30f;
    const auto* p=static_cast<const std::uint8_t*>(data);
    for(std::uint32_t v=0;v<vertices;++v,p+=stride){
        float q[3];std::memcpy(q,p,12);
        auto dot=[&](unsigned r){return q[0]*c[r][0]+q[1]*c[r][1]+q[2]*c[r][2]+c[r][3];};
        const float cx=dot(64),cy=dot(65),cw=dot(67);
        if(!(cw>1e-4f))return false;
        const float nx=cx/cw,ny=cy/cw;
        if(!std::isfinite(nx)||!std::isfinite(ny))return false;
        x0=std::min(x0,nx);x1=std::max(x1,nx);y0=std::min(y0,ny);y1=std::max(y1,ny);
    }
    const float sx=float(frame_w_)/float(pc_w_),sy=float(frame_h_)/float(pc_h_);
    const float vx=float(frame_x_)+float(viewport_[0])*sx,vy=float(frame_y_)+float(viewport_[1])*sy;
    const float vw=float(viewport_[2])*sx,vh=float(viewport_[3])*sy;
    const float l=std::max(vx,vx+(x0*0.5f+0.5f)*vw-2.f),r=std::min(vx+vw,vx+(x1*0.5f+0.5f)*vw+2.f);
    const float t=std::max(vy,vy+(0.5f-y1*0.5f)*vh-2.f),b=std::min(vy+vh,vy+(0.5f-y0*0.5f)*vh+2.f);
    if(!(r>l)||!(b>t)){box={std::uint32_t(vx),std::uint32_t(vy),0u,0u};return true;}
    box={std::uint32_t(l),std::uint32_t(t),std::uint32_t(std::ceil(r))-std::uint32_t(l),std::uint32_t(std::ceil(b))-std::uint32_t(t)};
    return true;
}
// A stencil-tested draw that keeps the stencil where its test fails: outside the box (the cleared
// value) nothing passes, so its scissor is cut to the box.
void SwitchD3D9Device::stencil_box_limit(DkScissor& sc)const{
    if(!stencil_box_.known||stencil_box_.depth!=depth_target_||!render[52])return;
    if(render[53]!=1u&&(render[59]&0xffu)!=0u)return;                  // a failing pixel would write the stencil
    if(render[185]&&render[186]!=1u&&(render[59]&0xffu)!=0u)return;
    const std::uint32_t mask=render[58]&0xffu;
    if(d3d_compare(render[56],render[57]&mask,stencil_box_.cleared&mask))return;   // the cleared value passes
    if(render[185]&&d3d_compare(render[189],render[57]&mask,stencil_box_.cleared&mask))return;
    if(stencil_box_.empty){sc.width=0;sc.height=0;return;}
    const auto& b=stencil_box_.box;
    const std::uint32_t l=std::max(sc.x,b.x),t=std::max(sc.y,b.y);
    const std::uint32_t r=std::min(sc.x+sc.width,b.x+b.width),bb=std::min(sc.y+sc.height,b.y+b.height);
    sc={l,t,r>l?r-l:0u,bb>t?bb-t:0u};
}
}
#endif
