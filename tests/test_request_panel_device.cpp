// The C2C request row panel (481810 -> 505E90 at once in the PC) on the renderer's device. In
// mode 0x10, within 0x1E segments of the current row (type outside 5..7), 505E90 saves six render
// states (GetRenderState +E8), sets them (+E4, the texture factor = the row colour), the texture
// stages (+10C), FVF XYZ (+164), no vertex shader (+170), no texture (+104), pushes an identity
// (409F30), SetTransform(world) (409E00(6)), draws the strip B+1A4 as a triangle strip
// (DrawPrimitiveUP +14C, 2 x the row's segments, stride 12), pops (40A010), 410670 and restores the
// six states. Before the fix these device calls reached the photo COM emulation, which answered
// only +98 / +94 / +C0 / +BC: the first panel latched the race traffic module.
#include "platform/native_runtime.hpp"
#include "platform/race_traffic_runtime.hpp"
#include "platform/race_area_runtime.hpp"
#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>
using namespace outrun;
using namespace outrun::platform;
namespace {
unsigned checks{},failures{};
void check(bool ok,const char* text){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",text);}}
struct Log:PcSoftD3D9Device {
    Log():PcSoftD3D9Device(64,48){}
    std::vector<std::array<std::uint32_t,4>> tss,rs;std::vector<std::uint32_t> fvf,vs,tex;
    std::uint32_t draws{},type{},count{},stride{};std::vector<std::uint8_t> data;bool world{};float wm[16]{};
    void set_render_state(std::uint32_t s,std::uint32_t v)override{rs.push_back({s,v,0,0});PcSoftD3D9Device::set_render_state(s,v);}
    void set_texture_stage_state(std::uint32_t s,std::uint32_t t,std::uint32_t v)override{tss.push_back({s,t,v,0});PcSoftD3D9Device::set_texture_stage_state(s,t,v);}
    void set_fvf(std::uint32_t v)override{fvf.push_back(v);PcSoftD3D9Device::set_fvf(v);}
    void set_vertex_shader(std::uint32_t v)override{vs.push_back(v);PcSoftD3D9Device::set_vertex_shader(v);}
    void set_texture(std::uint32_t s,std::uint32_t t)override{tex.push_back(s<<16|t);PcSoftD3D9Device::set_texture(s,t);}
    void set_transform(std::uint32_t state,const float m[16])override{if(state==0x100u){world=true;std::memcpy(wm,m,64);}PcSoftD3D9Device::set_transform(state,m);}
    void draw_primitive_up(std::uint32_t t,std::uint32_t n,const void* d,std::uint32_t s)override{
        ++draws;type=t;count=n;stride=s;const auto* b=static_cast<const std::uint8_t*>(d);data.assign(b,b+std::size_t(n+2u)*s);}
};
void put32(std::vector<std::uint8_t>& v,std::uint32_t at,std::uint32_t x){std::memcpy(v.data()+at,&x,4);}
void put16(std::vector<std::uint8_t>& v,std::uint32_t at,std::uint16_t x){std::memcpy(v.data()+at,&x,2);}
}
int main(){
    Log dev;PcSceneRenderer r(dev);
    auto c=std::make_unique<NativeRuntimeContext>();
    c->mode_state.current=0x10u;
    auto& t=native_race_traffic(*c);auto& B=t.requests_7f9460;const std::uint32_t Base=NativeRaceTraffic::RequestsBase;
    const std::uint32_t row=0x6000u,car=0x7000u;
    put32(B,0x80u,Base+row);put32(B,0x7660u,Base+car);
    put16(B,row+0u,10u);put16(B,row+2u,11u);put32(B,row+8u,1u);put32(B,row+0xcu,1u);   // segments 10..11, type 1, panel mode 1
    put16(B,car+0x64u,9u);                                                               // the player 1 segment before it, +5C = 0
    const float rate=0.0f,fade=1.0f;std::memcpy(B.data()+0x3a10u,&rate,4);std::memcpy(B.data()+0x3a0cu,&fade,4);
    for(std::uint32_t i=0;i<12u;++i){const float f=float(i)*0.5f-1.0f;std::memcpy(B.data()+0x1a4u+i*4u,&f,4);}   // the 4 strip vertices
    const std::vector<std::uint8_t> strip(B.begin()+0x1a4,B.begin()+0x1a4+48);
    (void)native_race_area_memory(*c,&r,true);   // the AREA image the traffic run maps: 78024C / 780258 / 78026C (mode 0x10) as the game builds it
    for(std::uint32_t s:{0x1bu,0x13u,0x14u,0x18u,0xeu,0x3cu})dev.PcSoftD3D9Device::set_render_state(s,0x100u+s);   // states to be restored
    dev.rs.clear();dev.tss.clear();dev.fvf.clear();dev.vs.clear();dev.tex.clear();dev.draws=0;dev.world=false;   // only the 481810 run below
    const bool ran=native_race_requests_display(*c,r);
    check(ran&&!t.latched,"481810 with a row panel runs without latching the traffic module");
    if(!t.error.empty())std::fprintf(stderr,"traffic error: %s\n",t.error.c_str());
    const std::array<std::uint32_t,4> want_tss[6]{{0,5,3,0},{0,2,3,0},{0,1,2,0},{0,4,2,0},{1,1,1,0},{1,4,1,0}};
    check(dev.tss.size()==6u,"six texture stage states");
    for(unsigned i=0;i<6u&&i<dev.tss.size();++i)check(dev.tss[i]==want_tss[i],"texture stage state in 505E90 order");
    check(dev.fvf.size()==1u&&dev.fvf[0]==2u,"FVF XYZ");
    check(dev.vs.size()==1u&&dev.vs[0]==0u,"no vertex shader");
    check(dev.tex.size()==1u&&dev.tex[0]==0u,"stage 0 texture NULL");
    check(dev.world,"SetTransform(world) from 409E00(6)");
    check(dev.draws==1u&&dev.type==5u&&dev.count==2u&&dev.stride==12u,"one triangle strip of 2 primitives, stride 12");
    check(dev.data==strip,"the strip vertices are the guest B+1A4 bytes");
    check(dev.rs.size()==12u,"six states set, six restored");
    if(dev.rs.size()==12u){
        const std::uint32_t s[6]{0x1bu,0x13u,0x14u,0x18u,0xeu,0x3cu},v[5]{1u,5u,6u,0u,0u};
        for(unsigned i=0;i<6u;++i){check(dev.rs[i][0]==s[i],"set order");if(i<5u)check(dev.rs[i][1]==v[i],"set value");
            check(dev.rs[6+i][0]==s[i]&&dev.rs[6+i][1]==0x100u+s[i],"restored to the saved value");}
    }
    check(r.flush_context().g.w(0x89ede0u)==0u&&r.flush_context().g.w(0x89ede8u)==0u,"410670 on the renderer's globals");
    std::printf("request panel device: %u checks, %u failures\n",checks,failures);
    return failures?1:0;
}
