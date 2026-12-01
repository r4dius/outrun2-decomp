#include "platform/pc_scene_services.hpp"
#include "platform/pc_scene_environment.hpp"
#include "platform/pc_render_raster.hpp"
#include "platform/race_area.hpp"
#include "driving/pc_course_query.hpp"
#include "driving/pc_x87.hpp"
#include <cstring>
#include <stdexcept>
namespace outrun::platform {
using driving::Bytes;
namespace {
// x87 register value: every arithmetic step rounds to the precision control
// (24-bit after the Direct3D device is created without FPU_PRESERVE).
using X=driving::X87;
constexpr std::uint32_t kOne=0x3f800000u;
// 44A910: gate class of the root modes 3..0x24 (0 bridge, 1 update, 2 timer, 3 fog off).
constexpr std::uint8_t kModeGate44a910[34]{0,3,3,3,3,3,3,1,3,3,2,2,1,1,1,1,1,1,1,3,1,1,3,3,1,1,3,3,3,1,1,1,1,1};
Bytes lights(PcSceneEnvironment& e){return Bytes(e.lights_899b98.data(),e.lights_899b98.size());}
Bytes record(PcSceneEnvironment& e,std::uint32_t address){return lights(e).sub(address-0x899b98u,0xa0);}
void direction(Bytes r,float pitch,float yaw,driving::PcMatrixStack& m){
    r.putf(0x84,pitch);r.putf(0x88,yaw);
    const auto v=driving::environment_direction_44a430(pitch,yaw,m);
    r.putf(0x44,v.x);r.putf(0x48,v.y);r.putf(0x4c,v.z);
}
float bits(std::uint32_t u){float f;std::memcpy(&f,&u,4);return f;}
}
void scene_environment_fog_defaults_4518e0(PcSceneEnvironment& e){
    Bytes fog(e.fog_7d3a10.data(),e.fog_7d3a10.size());
    for(unsigned r=0;r<3;++r){
        fog.put32(r*0x1c,0);fog.put32(r*0x1c+0x14,0x00ffffffu);
        for(unsigned k=0;k<3;++k)fog.put8(r*0x1c+0x18+k,0xff);
        e.fog_lists_7d3a00[r]=0;
    }
}
void scene_environment_lights_407940(PcSceneEnvironment& e,PcSceneServices& device,driving::PcMatrixStack& m){
    // Three sun lights (directional, enabled, white diffuse/specular).
    for(std::uint32_t a=0x899b98;a<0x899d78;a+=0xa0){
        Bytes r=record(e,a);
        r.put32(0,1);r.put32(4,3);
        direction(r,bits(0x3f490fdbu),bits(0xc016cbe4u),m);
        r.put32(0x8c,0x43960000u);
        for(unsigned o=0x08;o<=0x20;o+=4)r.put32(o,kOne);
        for(unsigned o=0x24;o<=0x34;o+=4)r.put32(o,0);
        r.put32(0x90,kOne);for(unsigned o=0x94;o<=0x9c;o+=4)r.put32(o,0);
    }
    // Six local point lights (899D78): disabled, attenuation 1, 1, 2^-23.
    for(std::uint32_t a=0x899d78;a<0x89a118;a+=0xa0){
        Bytes r=record(e,a);
        r.put32(0,0);r.put32(4,1);r.put32(0x50,kOne);r.put32(0x58,kOne);r.put32(0x5c,kOne);r.put32(0x60,0x34000000u);
        for(unsigned o=0x18;o<=0x34;o+=4)r.put32(o,0);
        r.put32(0x90,kOne);for(unsigned o=0x94;o<=0x9c;o+=4)r.put32(o,0);
    }
    // Six further lights (89A138): disabled, pointing down.
    for(std::uint32_t a=0x89a138;a<0x89a4b8;a+=0xa0){
        Bytes r=record(e,a);
        r.put32(0,0);direction(r,bits(0x3fc90fdbu),0.f,m);
        r.put32(0x90,kOne);for(unsigned o=0x94;o<=0x9c;o+=4)r.put32(o,0);
    }
    // Colours of the three sun records (40DD70 inputs).
    for(std::uint32_t a:{0x899b98u,0x899c38u,0x899cd8u})for(unsigned o=0x6c;o<=0x80;o+=4)record(e,a).put32(o,kOne);
    pc_set_render_state(device,0x89,1);
    e.sun_lists_7d26a8={0,0,0};                                  // 449F80
}
void scene_environment_positions_408310(Bytes lights_899b98){
    for(std::uint32_t a:{0x899c38u,0x899cd8u}){
        Bytes r=lights_899b98.sub(a-0x899b98u,0xa0);
        for(unsigned k=0;k<3;++k)r.putf(0x38+k*4,static_cast<float>(-(X(r.f32(0x44+k*4))*X(r.f32(0x8c)))));
    }
}
void scene_environment_init_449fc0(PcSceneEnvironment& e,PcSceneServices& device,driving::PcMatrixStack& m){
    scene_environment_fog_defaults_4518e0(e);
    scene_environment_lights_407940(e,device,m);
    e.flags_7d28b0={1,1,1,1,1,1};e.phase_7d28c8=3;
}
namespace {
// 451890 / 449FA0 / 449FB0 list pointers as views: the bytes from a down to the end of the newest
// region holding it (an empty view when unmapped).
Bytes rest(const PcRaceMemory& m,std::uint32_t a){
    if(!a)return Bytes(nullptr,0);
    const auto& rs=m.regions();
    for(auto r=rs.rbegin();r!=rs.rend();++r)
        if(r->data&&a>=r->base&&std::uint64_t(a)<std::uint64_t(r->base)+r->size)return Bytes(r->data+(a-r->base),r->size-(a-r->base));
    return Bytes(nullptr,0);
}
// 44A8DF's car / camera / 44C610 record views, at most n bytes.
Bytes bounded(const PcRaceMemory& m,std::uint32_t a,std::size_t n){auto b=rest(m,a);return b.size()>n?b.sub(0,n):b;}
void positions_408310(PcRaceMemory& m){scene_environment_positions_408310(m.bytes(0x899b98u,0x960u));}
// EAX as 44A000 leaves it (44A8DF's 408310 tail keeps it): by the phase it found, 44C640's AL over
// the running EAX (phase 0: the second call), 44C610's AX over the record pointer (phase 1), or the
// phase minus 2 its decrements leave.
std::uint32_t eax_44a000(const PcRaceMemory& m,std::uint32_t phase,bool area,std::uint32_t p){
    const bool record=area&&p;
    if(phase==0u){
        const std::uint32_t r1=record?((p&~0xffu)|m.u8(p+2u)):2u;   // eax was 0 (phase - 0)
        const std::uint32_t e=(r1&0xffff0000u)|std::uint16_t(std::int16_t(std::int8_t(r1&0xffu)));   // movsx ax,al
        const std::uint32_t e1=e*0x3cu;                                                         // imul eax,eax,3C
        return record?((p&~0xffu)|m.u8(p+2u)):area?2u:((e1&~0xffu)|2u);
    }
    if(phase==1u)return record?((p&0xffff0000u)|m.u16(p)):0x64u;
    return phase-2u;
}
std::uint32_t update_44a8df(PcRaceContext& ctx){
    auto& m=ctx.m;
    driving::PcEnvironmentFrame f{};
    for(unsigned k=0;k<3;++k){f.fog_lists[k]=rest(m,m.u32(0x7d3a00u+k*4u));f.sun_lists[k]=rest(m,m.u32(0x7d26a8u+k*4u));}   // 451890 / 449FA0
    f.light_list=rest(m,m.u32(0x7d26b4u));                                                                               // 449FB0
    f.vehicle=bounded(m,m.u32(0x799d18u),0x10f0u);f.camera=bounded(m,m.u32(0x79f574u),0x3b4u);
    f.flags_7d28b0=m.bytes(0x7d28b0u,24);f.nearest_7d2d58=m.bytes(0x7d2d58u,24);f.lights_899d78=m.bytes(0x899d78u,6u*0xa0u);
    driving::PcEnvironmentBlendContext c{m.u32(0x7d28c8u),m.i16(0x7d2934u),m.f32(0x7d28d8u),
        m.bytes(0x7d26d0u,0x1e0u),m.bytes(0x7d28e0u,0x54u),m.bytes(0x899b98u,3u*0xa0u),m.bytes(0x7d3a10u,0x54u),
        m.bytes(0x7d2da0u,64u),ctx.matrices};
    // the primary collision course (type 0): 780140 header, 780228 lengths, 780218 ranges, 780238
    // total, 780190 forced ranges, 780100 kinds, 780110 polygons, 780120 normals, 7801F8 area lists
    const driving::CourseCollisionTables primary{
        driving::CourseRunTables{rest(m,m.u32(0x780140u)),rest(m,m.u32(0x780228u)),rest(m,m.u32(0x780218u)),
            m.i32(0x780238u),m.u8(0x780190u)!=0u,true},
        rest(m,m.u32(0x780100u)),rest(m,m.u32(0x780110u)),rest(m,m.u32(0x780120u)),rest(m,m.u32(0x7801f8u)),0u,true};
    // 44C610 / 44C640: the AREA event 390's flags and its record [[[7D3188]+14]+58]
    // (44A000 calls them in its phases 0 and 1 only: the chain is not read otherwise)
    const std::uint32_t phase=c.phase_7d28c8;   // 4517D0 / 449F50 only read it
    driving::PcEnvironmentTransition t{};
    bool area=false;std::uint32_t p=0;
    if(phase<=1u){
        t.mode_79fcce=m.u8(0x79fcceu);area=(t.mode_79fcce&3u)==2u;
        if(area){
            const std::uint32_t a=m.u32(0x7d3188u),b=m.u32(a+0x14u);p=m.u32(b+0x58u);
            if(p)t.record=bounded(m,p,4u);
        }
    }
    driving::course_environment_update_44a8df(f,primary,t,c);
    m.put32(0x7d28c8u,c.phase_7d28c8);m.put16(0x7d2934u,std::uint16_t(c.time_7d2934));m.putf(0x7d28d8u,c.duration_7d28d8);
    return eax_44a000(m,phase,area,p);
}
}
std::uint32_t course_environment_frame_44a890(PcRaceContext& ctx){
    auto& m=ctx.m;
    auto call=[&](std::uint32_t pc){PcRaceCall k{};k.pc=pc;return ctx.service(k);};
    auto fog_off=[&]{for(unsigned r=0;r<3;++r)m.put32(0x7d3a10u+r*0x1cu,0);};   // 4518C0
    const std::uint32_t index=m.u32(0x78026cu)-3u;
    std::uint8_t gate=index>0x21u?3u:kModeGate44a910[index];
    // EAX: 408310 leaves the caller's (4518C0's 0, 49B2D0's answer, 44A000's)
    if(gate==0u){if(call(0x49eed0u)==1u){fog_off();positions_408310(m);return 0u;}gate=2u;}
    if(gate==2u){
        const std::uint32_t race=m.u32(0x780258u);
        const std::uint32_t timer=call(0x49b2d0u);
        if(race==3u||race==4u){if(std::uint16_t(timer)==0x168u){positions_408310(m);return timer;}}
        else if(std::uint16_t(timer)==0x12cu){positions_408310(m);return timer;}
        const std::uint32_t eax=update_44a8df(ctx);positions_408310(m);return eax;
    }
    if(gate==1u){const std::uint32_t eax=update_44a8df(ctx);positions_408310(m);return eax;}
    fog_off();positions_408310(m);return 0u;
}
}
