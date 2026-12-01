#pragma once
// The pass block's semantic producers, shared by every port: the exact arithmetic of the PC writers of the pass
// constants, from their source records, so a typed producer fills render::typed::PassBlock without the
// compatibility flush. Writers: 410810 / 4109C0 / 410B90 (lights, 4107A0 dispatch), 40DD70 (environment colours),
// 40D870 (fog), 4152E0 (glow), 8A8A00 (car reflection). Header-only: no build list changes on any port.
// The flush-state adapter (the bridge while the compatibility flush still owns the mutable state) is
// platform/pc_native_pass_block.hpp; its host check is tests/test_native_pass_block.cpp.
#include "render/typed_renderer.hpp"
#include "driving/pc_d3dx.hpp"
#include "driving/pc_x87.hpp"
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace outrun::render::native_pass {
using X=driving::X87Render;
inline float word_float(std::uint32_t u){float v;std::memcpy(&v,&u,4);return v;}
inline std::uint32_t float_word(float v){std::uint32_t u;std::memcpy(&u,&v,4);return u;}
inline float store(X v){return driving::x87_float(v);}

// D3DLIGHT9 as its 26 words: type, diffuse[4], specular[4], ambient[4], position[3], direction[3], range, falloff,
// attenuation[3], theta, phi (the record 4107A0 receives at +04; render_state::Light has the same layout).
struct LightRecord {std::array<std::uint32_t,26> words{};};
enum LightWord:unsigned {Type=0,Diffuse=1,Specular=5,Ambient=9,Position=13,Direction=16,Range=19,Falloff=20,Attenuation=21,Theta=24,Phi=25};
inline typed::Vector record_vector(const LightRecord& r,unsigned first,unsigned count=4){
    typed::Vector v{};for(unsigned k=0;k<count;++k)v[k]=word_float(r.words[first+k]);return v;
}

// 410810 / 4109C0 / 410B90 light_specular: the diffuse colour scaled by the specular power (record +90) clamped
// to 1..2 and halved, the diffuse alpha's bits kept (95DE84 + slot x 16, the 410D00 specular light colours).
inline typed::Vector scaled_specular(const LightRecord& r,float power){
    X f;
    if(!(std::isnan(power)||power>=1.f))f=X(1.f);   // fcomp 1.0: below -> 1.0 (NaN passes through)
    else if(power>2.f)f=X(2.f);
    else f=X(power);
    f=f*X(0.5f);
    return {store(f*word_float(r.words[Diffuse])),store(f*word_float(r.words[Diffuse+1])),store(f*word_float(r.words[Diffuse+2])),
            word_float(r.words[Diffuse+3])};
}

// One light slot (0 directional, 1..2 spot, 3..4 point) as the lights' vertex constants describe it:
// c21+slot the diffuse (or `specular`), c28+slot-1 the ambient (spot/point), c44+slot-1 {att0, att1, att2, range},
// c48+spot {1/(cos(theta/2)-cos(phi/2)), -cos(phi/2)/(...), falloff, 0} (4109C0; w is an uninitialised stack word
// on the PC, 0 here as in the flush). A disabled slot's terms stay zero: its registers keep older values the
// programs of the pass do not read (4107A0 never hands a disabled spot / point record to 4109C0 / 410B90).
inline typed::Light light(const LightRecord& r,bool enabled,const typed::Vector& specular){
    typed::Light l;l.enabled=enabled;
    const auto type=r.words[Type];
    l.kind=type==2u?typed::LightKind::Spot:type==1u?typed::LightKind::Point:typed::LightKind::Directional;
    l.diffuse=record_vector(r,Diffuse);l.specular=record_vector(r,Specular);l.ambient=record_vector(r,Ambient);
    l.position=record_vector(r,Position,3);l.direction=record_vector(r,Direction,3);l.scaled_specular=specular;
    l.range=word_float(r.words[Range]);l.falloff=word_float(r.words[Falloff]);
    l.theta=word_float(r.words[Theta]);l.phi=word_float(r.words[Phi]);
    for(unsigned k=0;k<3u;++k)l.attenuation[k]=word_float(r.words[Attenuation+k]);
    if(l.kind==typed::LightKind::Directional||!enabled)return l;
    l.attenuation_terms={l.attenuation[0],l.attenuation[1],l.attenuation[2],l.range};
    if(l.kind==typed::LightKind::Spot){
        const float c1=store(driving::x87_cos(X(store(X(l.phi)*0.5f))));
        const X c2=driving::x87_cos(X(store(X(l.theta)*0.5f)));
        const X inv=X(1.0f)/(c2-X(c1));
        l.cone_terms={store(inv),store(-(inv*X(c1))),l.falloff,0.f};
    }
    return l;
}

// 40DD70 + 410810: the environment's light colour and ambient (w 1), the directional light's ambient added
// (ambient_lit, 95DC40), c26 = (light colour - ambient) / 2 and c27 = ambient_lit + c26 (w 0). The PC writes
// c26/c27 when the directional light is added: callers pass the colours current at that moment (40D840 sets
// them before its lights; 410710 callers set the ambient before 410740/4107A0).
inline void environment(typed::PassBlock& b,const typed::Vector& light_colour,const typed::Vector& ambient,const typed::Vector& ambient_lit){
    b.light_colour=light_colour;b.ambient=ambient;b.ambient_lit=ambient_lit;
    for(unsigned k=0;k<3u;++k)b.environment_diffuse[k]=store((X(light_colour[k])-ambient[k])*0.5f);
    b.environment_diffuse[3]=0.f;
    for(unsigned k=0;k<3u;++k)b.environment_ambient[k]=store(X(ambient_lit[k])+b.environment_diffuse[k]);
    b.environment_ambient[3]=0.f;
}
inline typed::Vector ambient_lit(const typed::Vector& ambient,const LightRecord& directional){
    typed::Vector v{};for(unsigned k=0;k<3u;++k)v[k]=store(X(ambient[k])+word_float(directional.words[Ambient+k]));return v;
}

// The light API in source order, for producers that read the records: 40DD70 colours(), 410710 ambient(),
// 410740 reset(), 4107A0 add(). add() assigns slots as 4107A0: a directional record (its enabled word unread) to
// slot 0 when it is the first since reset(), an enabled spot / point record to the next of its two slots (the
// count advances past them too; a disabled one is skipped and takes no slot). The environment terms are computed
// when the directional light is added, from the colours current then, as 410810's c26 / c27.
struct LightSet {
    std::array<typed::Light,5> lights{};std::uint32_t directional{},spot{},point{};
    typed::Vector light_colour{},ambient{},ambient_lit{},environment_diffuse{},environment_ambient{};
    void colours(const typed::Vector& light,const typed::Vector& ambient_colour){light_colour=light;ambient=ambient_colour;}
    void reset(){directional=spot=point=0u;for(auto& l:lights)l.enabled=false;}
    void add(const LightRecord& r,bool record_enabled,float power){
        unsigned slot;
        switch(r.words[Type]){
        case 3:if(directional++>=1u)return;slot=0u;break;
        case 2:if(!record_enabled||spot++>=2u)return;slot=1u+spot-1u;break;
        case 1:if(!record_enabled||point++>=2u)return;slot=3u+point-1u;break;
        default:return;
        }
        lights[slot]=light(r,true,scaled_specular(r,power));
        if(slot)return;
        ambient_lit=native_pass::ambient_lit(ambient,r);
        typed::PassBlock b;environment(b,light_colour,ambient,ambient_lit);
        environment_diffuse=b.environment_diffuse;environment_ambient=b.environment_ambient;
    }
    void apply(typed::PassBlock& b)const{
        b.lights=lights;b.light_colour=light_colour;b.ambient=ambient;b.ambient_lit=ambient_lit;
        b.environment_diffuse=environment_diffuse;b.environment_ambient=environment_ambient;
    }
};

// scn_env_fog record (0x1C bytes at 7D3A10 + environment x 0x1C).
struct FogRecord {std::uint32_t enabled{},mode{};float start{},end{},density{};std::uint32_t colour{};};
// The EXE constants 40D870 reads (pc_shader_data_u32): 619A34 the density threshold, 61F63C/61F640 (EXP) and
// 61F644/61F648 (EXP2) the linear ramp's two densities, 628158/62815C its span, 6280F0 its offset.
struct FogConstants {float minimum_density{},exp_near{},exp_far{},exp2_near{},exp2_far{},exp_span{},exp2_span{},offset{};};
struct FogOptions {bool pixel_fog{},arcade_models{},legacy_pixel{};};
inline typed::Vector fog_colour(std::uint32_t c){
    return {float((c>>16)&255u)/255.f,float((c>>8)&255u)/255.f,float(c&255u)/255.f,float(c>>24)/255.f};
}
// 40D870 as the fixed-function fog it leaves: FOGENABLE, FOGTABLEMODE (None with fog on = the vertex program's
// fog), FOGSTART / FOGEND / FOGDENSITY where the mode reads them, FOGCOLOR, and c12 = {density, -start, -end,
// arcade vertex mode}. Fields a mode does not read keep their defaults (the device keeps older values there).
inline typed::Fog fog(const FogRecord& r,const FogOptions& o,const FogConstants& k){
    typed::Fog f;
    f.enabled=r.enabled&&r.mode&&r.density>k.minimum_density;
    const bool arcade=o.arcade_models&&!o.legacy_pixel;
    f.vertex_terms={r.density,-r.start,-r.end,arcade&&f.enabled?float(r.mode):0.f};
    if(!f.enabled)return f;
    f.colour=fog_colour(r.colour);
    if(arcade||r.mode>3u||!r.mode){f.mode=typed::FogMode::None;f.vertex=true;return f;}
    if(r.mode==3u){f.mode=typed::FogMode::Linear;f.start=-r.start;f.end=-r.end;return f;}
    float density=r.density;
    if(o.arcade_models)density=r.density*(r.mode==1u?0.69314718f:0.83255461f);
    if(o.pixel_fog||o.arcade_models){f.mode=r.mode==1u?typed::FogMode::Exponential:typed::FogMode::ExponentialSquared;f.density=density;return f;}
    // Exponential fog approximated by a linear ramp between two densities.
    const bool exp2=r.mode==2u;
    const X reciprocal=X(1.0f)/X(density);
    const X a=X(exp2?k.exp2_near:k.exp_near)*reciprocal;
    const X b=reciprocal*X(exp2?k.exp2_far:k.exp_far);
    const X q=X(exp2?k.exp2_span:k.exp_span)/(b-a);
    const float qf=store(q);
    float l8=store(X(k.offset)-q*a);
    if(l8>1.0f)l8=1.0f;
    const float inv=store(X(1.0f)/X(qf));
    f.mode=typed::FogMode::Linear;f.start=store((X(1.0f)-X(l8))*X(inv));f.end=store(X(inv)*X(l8));
    return f;
}

// 4152E0: the bright pass's c0..c2 from the glare record (8A8C20 intensity, 8A8C24 colour, 8A8C30 ambient scale,
// 8A8C34 ambient colour) and the EXE scale 6280E0.
struct GlowRecord {float intensity{};std::array<float,3> colour{};float ambient_scale{};std::array<float,3> ambient{};};
inline void glow(typed::PassBlock& b,const GlowRecord& r,float scale_6280e0){
    const X k=X(r.intensity)*X(scale_6280e0);
    for(unsigned c=0;c<3u;++c)b.glow_bright_tint[c]=store(X(r.colour[c])*k+X(0.5f));
    b.glow_bright_tint[3]=1.f;
    const auto n=driving::pc_d3dx_vec3_normalize({r.colour[0],r.colour[1],r.colour[2]});
    for(unsigned c=0;c<3u;++c)b.glow_light_direction[c]=store((X(n[c])+X(1.0f))*X(0.5f));
    b.glow_light_direction[3]=1.f;
    const X s=X(r.ambient_scale);
    for(unsigned c=0;c<3u;++c)b.glow_ambient_tint[c]=store(X(r.ambient[c])*s*X(0.25f));
    b.glow_ambient_tint[3]=0.f;
}
}
