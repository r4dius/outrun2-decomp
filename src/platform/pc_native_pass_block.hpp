#pragma once
// The bridge from the compatibility flush's mutable state to render::typed::PassBlock, until the typed producers
// read the source records themselves (render/native_pass_block.hpp holds the semantic arithmetic both use).
// Sources, as the flush leaves them:
//   camera       95D860 slots 0 / 1, 95DAE0 view x projection, 95DBA0 inverse view, 95DC50 eye (410F90 / 410FF0),
//                95BF98 environment (408A80)
//   lights       95DC68 enabled, 95DC7C D3DLIGHT9 records, 95DE84 power-scaled colours (410740 / 4107A0)
//   colours      95DC20 light colour, 95DC30 ambient, 95DC40 ambient + directional ambient (40DD70 / 410710 / 410810)
//   fog          authored environment from 40D870, with the current draw's fog-enable switch
//   reflection   8A8A04 colour constants (c9 by material bits 27..28), 8A8BDC / 8A8BE0 (c10), 8A8C1C alpha
//   near glass   g_near_glass_opacity (469600) and the near fade constants of pc_pmt_records.hpp
// Call it where the flush state is owned: the render worker, or serial execution (the device's state mirror is
// withheld elsewhere and the fog is then reported unavailable, never guessed).
#include "platform/pc_scene_services.hpp"
#include "render/native_pass_block.hpp"
#include "render/typed_policy.hpp"
#include "enhancements/tweaks.hpp"
#include "platform/pc_d3d9_state.hpp"
#include "render/scene_raster_state.hpp"
#include "platform/pc_pmt_records.hpp"
#include "platform/pc_render_flush.hpp"
#include "platform/pc_vertex_shader_setup.hpp"
#include <cstdio>
#include <string>
#include <vector>

namespace outrun::platform {
struct PcNativePassStatus {
    bool fog_available{};        // the device's state mirror was readable here
    bool environment_current{};  // the directional light was added after the current colours (c26 / c27 match them)
};
namespace native_pass_bridge {
inline render::typed::Matrix matrix(const std::uint32_t (&m)[16]){render::typed::Matrix r{};for(unsigned k=0;k<16u;++k)r[k]=render::native_pass::word_float(m[k]);return r;}
inline render::typed::Vector vector(const std::uint32_t (&v)[4]){render::typed::Vector r{};for(unsigned k=0;k<4u;++k)r[k]=render::native_pass::word_float(v[k]);return r;}
inline render::native_pass::LightRecord record(const render_state::Light& l){
    render::native_pass::LightRecord r;static_assert(sizeof r.words==sizeof l);std::memcpy(r.words.data(),&l,sizeof l);return r;
}
// The slot's kind (4107A0: slot 0 directional, 1..2 spot, 3..4 point), whatever an unused record holds.
inline std::uint32_t slot_type(unsigned slot){return slot==0u?3u:slot<3u?2u:1u;}
}

// The fog the device holds (40D870's states and c12) in the typed fixed-function terms of native_pass::fog.
inline bool pc_native_pass_fog(const PcD3D9StateDevice& s,render::typed::Fog& f){
    using namespace d3d9;namespace np=render::native_pass;
    f={};const auto& c12=s.vs_constants[12];f.vertex_terms={c12[0],c12[1],c12[2],c12[3]};
    f.enabled=s.render[RS_FOGENABLE]!=0u;
    if(!f.enabled)return true;
    f.colour=np::fog_colour(s.render[RS_FOGCOLOR]);
    switch(s.render[RS_FOGTABLEMODE]){
    case 0:f.mode=render::typed::FogMode::None;f.vertex=true;break;
    case 1:f.mode=render::typed::FogMode::Exponential;f.density=np::word_float(s.render[RS_FOGDENSITY]);break;
    case 2:f.mode=render::typed::FogMode::ExponentialSquared;f.density=np::word_float(s.render[RS_FOGDENSITY]);break;
    case 3:f.mode=render::typed::FogMode::Linear;f.start=np::word_float(s.render[RS_FOGSTART]);f.end=np::word_float(s.render[RS_FOGEND]);break;
    default:return false;   // not a mode 40D870 writes
    }
    return true;
}
inline render::native_pass::FogConstants pc_native_pass_fog_constants(){
    auto f=[](std::uint32_t va){return render::native_pass::word_float(pc_shader_data_u32(va));};
    return {f(0x619a34u),f(0x61f63cu),f(0x61f640u),f(0x61f644u),f(0x61f648u),f(0x628158u),f(0x62815cu),f(0x6280f0u)};
}

inline const render::typed::Vector& pc_native_pass_lighting_scale(bool scaled_specular){
    static const auto scales=[] {
        std::array<render::typed::Vector,2> values{};
        for(unsigned variant=0;variant<values.size();++variant)
            for(unsigned lane=0;lane<values[variant].size();++lane)
                values[variant][lane]=render::native_pass::word_float(pc_shader_data_u32(0x6222ccu+variant*16u+lane*4u));
        return values;
    }();
    return scales[scaled_specular];
}

inline render::typed::PassBlock pc_native_pass_block(PcRenderGlobals& g,PcSceneServices& d,PcNativePassStatus* status=nullptr){
    namespace np=render::native_pass;namespace nb=native_pass_bridge;
    render::typed::PassBlock b;PcNativePassStatus st;
    const auto& tf=g.transform();const auto& view=g.view();const auto& reflection=g.reflection();
    b.camera.view=nb::matrix(tf.slot[0]);b.camera.projection=nb::matrix(tf.slot[1]);
    b.camera.view_projection=nb::matrix(tf.view_projection);b.camera.inverse_view=nb::matrix(tf.inverse_view);
    b.camera.environment=nb::matrix(view.environment);
    b.camera.world_position={np::word_float(tf.eye[0]),np::word_float(tf.eye[1]),np::word_float(tf.eye[2]),1.f};
    for(unsigned slot=0;slot<5u;++slot){
        auto r=nb::record(tf.light[slot]);r.words[np::Type]=nb::slot_type(slot);
        b.lights[slot]=np::light(r,tf.light_enabled[slot]!=0u,nb::vector(tf.light_specular[slot]));
    }
    np::environment(b,nb::vector(tf.light_colour),nb::vector(tf.ambient),nb::vector(tf.ambient_lit));
    if(tf.light_enabled[0]){
        const auto lit=np::ambient_lit(b.ambient,nb::record(tf.light[0]));
        st.environment_current=std::memcmp(lit.data(),b.ambient_lit.data(),12)==0;
    }
    b.lighting_scale=pc_native_pass_lighting_scale(false);
    if constexpr(render::typed::native_renderer_required){
        b.fog.vertex_terms=g.native_fog.vertex_terms;
        if(render::scene_raster_state().fog_enabled){
            b.fog=g.native_fog;
            b.fog.enabled=true;
            b.fog.vertex=b.fog.mode==render::typed::FogMode::None;
        }
        st.fog_available=true;
    }else if(const auto* mirror=d.state_mirror()){
        st.fog_available=pc_native_pass_fog(*mirror,b.fog);
    }
    {const float scale=np::word_float(reflection.unknown_8a8bd0[3]),w=np::word_float(reflection.unknown_8a8bd0[4]);   // 8A8BDC, 8A8BE0
     b.reflection_projection={scale,scale,scale,w};}
    for(unsigned k=0;k<4u;++k)b.reflection_colours[k]=nb::vector(reflection.colour_constant[k]);
    b.reflection_alpha=np::word_float(reflection.alpha);
    b.restore_light_range=enhancements::tweak_on(enhancements::Tweak::XboxLighting);
    b.arcade_lighting=enhancements::rendering_arcade_models();
    b.near_glass_opacity=pmt_records::g_near_glass_opacity;b.near_fade_start=pmt_records::NearFadeStart;b.near_fade_length=pmt_records::NearFadeLength;
    if(status)*status=st;
    return b;
}

// The carried values a model producer starts its pass from, as the flush leaves them (all read, none written):
// 95DBE0 the last inverse world (411060 keeps it when a world is singular), 410DD0's stack vector (xyz of the last
// lit light's specular x material, w the power), 89BDB4 / 89EDB8 the texture animation frame and clock, and the
// texture transform state of stages 0..3 (95D8E0.. slots 2..5, 95DED4 types, 95DEE4 modes, 95DEF4 eye flags).
struct PcNativePassSeeds {
    render::typed::Matrix inverse_world{};render::typed::Vector specular{};
    std::uint32_t animation_frame{},animation_clock{};
    std::array<render::typed::Matrix,4> texture_matrices{};
    std::array<std::uint32_t,4> texture_matrix_type{},texture_matrix_mode{},texture_matrix_eye{};
};
inline PcNativePassSeeds pc_native_pass_seeds(PcRenderGlobals& g){
    namespace nb=native_pass_bridge;
    PcNativePassSeeds s;const auto& tf=g.transform();const auto& anim=g.animation();
    s.inverse_world=nb::matrix(tf.inverse_world);s.specular=g.stack_410dd0;
    s.animation_frame=anim.frame;s.animation_clock=anim.clock;
    for(unsigned k=0;k<4u;++k){
        s.texture_matrices[k]=nb::matrix(tf.slot[2u+k]);
        s.texture_matrix_type[k]=tf.texture_matrix_type[k];s.texture_matrix_mode[k]=tf.texture_matrix_mode[k];s.texture_matrix_eye[k]=tf.texture_matrix_eye[k];
    }
    return s;
}

// Host check: the pass registers and fog states the compatibility flush uploaded against the block, field by field
// (c10, c12, c21..25 by the 410D00 colour policy, c26 / c27, c28..31, c44..47, c48 / c49, the fog states). Lights
// the flush left disabled are skipped (their registers keep older values); c10 only when `reflection` (the car
// reflection pass writes it). Returns the mismatches.
inline std::vector<std::string> pc_native_pass_block_check(const render::typed::PassBlock& b,const PcD3D9StateDevice& s,
        bool specular_colours,bool reflection=false){
    std::vector<std::string> out;
    auto same=[&](unsigned reg,const render::typed::Vector& v,const char* what){
        if(std::memcmp(s.vs_constants[reg].data(),v.data(),16)==0)return;
        char line[192];const auto& r=s.vs_constants[reg];
        std::snprintf(line,sizeof line,"c%u %s: flush (%.9g %.9g %.9g %.9g) block (%.9g %.9g %.9g %.9g)",reg,what,
                      double(r[0]),double(r[1]),double(r[2]),double(r[3]),double(v[0]),double(v[1]),double(v[2]),double(v[3]));
        out.emplace_back(line);
    };
    if(reflection)same(10,b.reflection_projection,"reflection projection");
    same(12,b.fog.vertex_terms,"vertex fog");
    for(unsigned k=0;k<5u;++k){
        const auto& l=b.lights[k];if(!l.enabled)continue;
        same(21+k,specular_colours?l.scaled_specular:l.diffuse,"light colour");
        if(k>=1u)same(27+k,l.ambient,"light ambient");
        if(k>=1u)same(43+k,l.attenuation_terms,"attenuation");
        if(k==1u||k==2u)same(47+k,l.cone_terms,"cone");
    }
    if(b.lights[0].enabled){same(26,b.environment_diffuse,"environment diffuse");same(27,b.environment_ambient,"environment ambient");}
    render::typed::Fog fog;
    if(!pc_native_pass_fog(s,fog))out.emplace_back("fog: table mode outside 40D870's");
    else if(fog.enabled!=b.fog.enabled||fog.mode!=b.fog.mode||fog.vertex!=b.fog.vertex||
            (fog.enabled&&(std::memcmp(fog.colour.data(),b.fog.colour.data(),16)||
                           (fog.mode==render::typed::FogMode::Linear&&(fog.start!=b.fog.start||fog.end!=b.fog.end))||
                           ((fog.mode==render::typed::FogMode::Exponential||fog.mode==render::typed::FogMode::ExponentialSquared)&&fog.density!=b.fog.density)))){
        char line[192];
        std::snprintf(line,sizeof line,"fog states: flush on %d mode %u start %.9g end %.9g density %.9g, block on %d mode %u start %.9g end %.9g density %.9g",
                      int(fog.enabled),unsigned(fog.mode),double(fog.start),double(fog.end),double(fog.density),
                      int(b.fog.enabled),unsigned(b.fog.mode),double(b.fog.start),double(b.fog.end),double(b.fog.density));
        out.emplace_back(line);
    }
    return out;
}
}
