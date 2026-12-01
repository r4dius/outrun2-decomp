#pragma once
// Typed particles and tire marks (development switch OR2_TYPED_PARTICLES=1 while they are qualified): the draws of
// one particle display (41BD10: tire marks 486450, then 418490's draw functions) become ONE typed pass on the back
// buffer in their original order. Required-native producers record their
// own render inputs. The optional ordinary profile reads the device state
// on its render worker, in order. Both create typed materials and submissions:
//   FVF XYZ | DIFFUSE | TEX1 (0x142, world quads: tire marks, 419DC0's billboards) -> ParticleSubmission, its
//     transform the fixed-function world x view x projection;
//   FVF XYZRHW | DIFFUSE | TEX1 (0x144, 418CF0's and 4197D0's screen quads) -> SpriteSubmission;
//   FVF XYZ | DIFFUSE points (0x42, 41A6F0 / 41AE40 point sprites) -> screen quads expanded here with the D3D9
//     point size (POINTSIZE, POINTSCALE_A/B/C, POINTSIZE_MIN/MAX, the viewport height), SpriteSubmission.
// Pixel work: the fixed-function stage cascade (pixel shader 0) or the EXE program 623830 (blob 54, [95AF9C]), as
// native programs (tools/generate_switch_typed_shaders.py effects 7..10, from tools/switch_typed_effects.txt).
// Textures: bank 0x57's slots through the scene's typed bank publication (NativeModelAssetPolicy::extra_texture_slots,
// Codex); a texture without a typed handle, an unsupported state or a missing program refuses that draw, counted
// and reported, never replayed through D3D9. Soft particles (SoftParticleScope) form their own passes with
// PassDesc::reduced_resolution (the Switch's half image; full resolution elsewhere). World vertices under
// fixed-function lighting (no normals: the PC headlights) are lit here as the compatibility device does (ffp_light).
#include "platform/pc_scene_services.hpp"
#include "platform/pc_render_viewport.hpp"
#include "render/typed_backend.hpp"
#include "render/typed_policy.hpp"
#include "render/typed_renderer.hpp"
#include "platform/pc_d3d9_state.hpp"
#include "platform/pc_effect_lighting.hpp"
#include "platform/pc_effect_pipeline.hpp"
#include "platform/pc_ffp_dead_draw.hpp"
#include "platform/pc_render_raster.hpp"
#include "platform/pc_render_texture_state.hpp"
#include "platform/pc_effect_transforms.hpp"
#include "platform/pc_native_pass_block.hpp"
#include "platform/render_worker.hpp"
#include "driving/pc_d3dx.hpp"
#include "system/perf.hpp"
#include "system/dev_hooks.hpp"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <optional>
#include <unordered_map>
#include <memory>
#include <string>
#include <vector>

namespace outrun::platform::typed_particles {
namespace t=render::typed;
using VertexKind=render::EffectVertexKind;
using PixelProgram=render::EffectPixelProgram;
inline bool requested(){static const bool on=render::typed::family_requested("OR2_TYPED_PARTICLES");return on;}
// Effect ids of the particle programs (vertex function of AuthoredVertexFamily::Fixed): world vertices or screen
// vertices, under the fixed-function cascade or the EXE program 623830.
constexpr std::uint8_t EffectWorldCascade=7,EffectScreenCascade=8,EffectWorldProgram=9,EffectScreenProgram=10;

// The effect parameters of one submitted draw.
struct DrawState {
    struct Tests {
        bool depth{},depth_write{},alpha{},stencil{},fog{};
        std::uint8_t alpha_reference{};
        std::optional<t::Compare> depth_comparison,alpha_comparison;
    } tests;
    struct Blend {
        bool enabled{},separate_alpha{};
        std::optional<t::BlendFactor> source,destination;
        t::BlendOperation operation{};
    } blend;
    t::Cull cull{t::Cull::CounterClockwise};
    std::uint8_t colour_write{};
    render::EffectRasterState effects;
    render::SceneEffectPipeline pipeline;
    std::array<std::uint32_t,4> textures{};
    std::array<render::SceneTextureStage,4> stages;
    std::array<std::optional<render::EffectSampling>,4> samplers;
};
// Only the single-stage UI cascade is proved. A zero-alpha diffuse vertex
// produces zero source weight and a destination weight of one, with no
// depth or stencil write. The UI recorder opens no occlusion queries.
inline bool identity_ui(const DrawState& s,const std::uint8_t* bytes,std::uint32_t vertices,std::uint32_t stride){
    const auto& input=s.pipeline.vertex_input;
    if(input.kind!=VertexKind::Screen||input.uv_sets!=1u||!input.colour||
       s.pipeline.unsupported_vertex_program||s.pipeline.pixel_program!=PixelProgram::Cascade||
       (s.tests.depth&&s.tests.depth_write)||s.tests.stencil||s.tests.fog||
       !s.tests.depth_comparison||!s.tests.alpha_comparison||
       !s.blend.enabled||s.blend.separate_alpha||s.blend.operation!=t::BlendOperation::Add||
       s.blend.source!=t::BlendFactor::SourceAlpha||
       (s.blend.destination!=t::BlendFactor::One&&s.blend.destination!=t::BlendFactor::InverseSourceAlpha))
        return false;
    const auto& stage=s.stages[0];
    if(stage.colour.function!=4u||stage.alpha.function!=4u||stage.transform||stage.coordinates||
       stage.result==5u||s.stages[1].colour.function>1u||
       !ffp_diffuse_texture_pair(stage.colour.first,stage.colour.second)||
       !ffp_diffuse_texture_pair(stage.alpha.first,stage.alpha.second)||
       !ffp_zero_alpha_vertices(bytes,vertices,stride))return false;
    for(const auto& sampler:s.samplers)if(!sampler)return false;
    if(!s.textures[0])return true;
    const auto texture=t::backend().texture_tokens.describe(s.textures[0]);
    return texture&&texture->handle.valid()&&texture->faces==1u&&texture->normalized_samples;
}

inline DrawState read_state(PcSceneServices& d,std::uint32_t exe_program_handle,bool particle_texture_program=false){
    DrawState s;
    const PcD3D9StateDevice* mirror=nullptr;
    if constexpr(!t::native_renderer_required)mirror=d.state_mirror();
    if constexpr(t::native_renderer_required){
        s.pipeline=pc_scene_effect_pipeline().inputs;
        const auto& raster=render::scene_raster_state();
        s.tests={raster.depth_test!=0u,raster.depth_write!=0u,raster.alpha_test!=0u,raster.stencil_test!=0u,
                 raster.fog_enabled!=0u,std::uint8_t(raster.alpha_reference),
                 raster.depth_comparison.value(),raster.alpha_comparison.value()};
        s.blend={raster.blend_enabled!=0u,raster.separate_alpha_blend!=0u,
                 raster.source_blend.value(),raster.destination_blend.value(),
                 raster.blend_operation.value().value_or(t::BlendOperation::Add)};
        s.cull=raster.cull.value().value_or(t::Cull::CounterClockwise);
        s.colour_write=std::uint8_t(raster.colour_write&15u);
        s.effects=raster.effects;
    }else{
        const auto pipe=d.pipeline_bindings();
        s.pipeline.vertex_input=pc_effect_vertex_input(pipe.fvf);
        s.pipeline.unsupported_vertex_program=pipe.vertex_shader!=0u;
        if(pipe.pixel_shader)s.pipeline.pixel_program=pipe.pixel_shader==exe_program_handle?
            PixelProgram::ParticleTexture:PixelProgram::Unsupported;
        const auto read=[&](unsigned key){return mirror?mirror->render[key]:d.get_render_state(key);};
        s.tests={read(7)!=0u,read(14)!=0u,read(15)!=0u,read(52)!=0u,read(28)!=0u,
                 std::uint8_t(read(24)),pc_decode_compare(read(23)),pc_decode_compare(read(25))};
        s.blend={read(27)!=0u,read(206)!=0u,pc_decode_blend_factor(read(19)),pc_decode_blend_factor(read(20)),
                 pc_decode_blend_operation(read(171)).value_or(t::BlendOperation::Add)};
        s.cull=pc_decode_cull(read(22)).value_or(t::Cull::CounterClockwise);
        s.colour_write=std::uint8_t(read(168)&15u);
        auto& effects=s.effects;
        effects.lighting=read(137);effects.specular=read(29);effects.point_scale=read(157);
        effects.tint=read(60);effects.ambient=read(139);
        effects.colour_vertex=read(141);effects.local_viewer=read(142);effects.normalize_normals=read(143);
        for(unsigned i=0;i<4;++i)effects.colour_sources[i]=read(145u+i);
        effects.point_size=d3d9::f(read(154));effects.point_minimum=d3d9::f(read(155));effects.point_maximum=d3d9::f(read(166));
        for(unsigned i=0;i<3;++i)effects.point_attenuation[i]=d3d9::f(read(158u+i));
    }
    if(particle_texture_program)s.pipeline.pixel_program=PixelProgram::ParticleTexture;
    for(std::uint32_t slot=0;slot<4u;++slot){
        if constexpr(t::native_renderer_required){
            const auto& inputs=render::scene_texture_state();
            s.textures[slot]=inputs.texture_tokens[slot];
            s.stages[slot]=inputs.stages[slot];
            s.samplers[slot]=inputs.samplers[slot].effect_sampling();
        }else{
            s.textures[slot]=mirror?mirror->textures[slot]:d.get_texture(slot);
            if(!mirror&&s.textures[slot])d.release(s.textures[slot]);
            const auto stage=[&](unsigned key){return mirror?mirror->stage[slot][key]:d.get_texture_stage_state(slot,key);};
            const auto sampler=[&](unsigned key){return mirror?mirror->sampler[slot][key]:d.get_sampler_state(slot,key);};
            s.stages[slot]={{stage(1),stage(2),stage(3),stage(26)}, {stage(4),stage(5),stage(6),stage(27)},
                            stage(28),stage(11),stage(24),stage(32)};
            const auto address_u=pc_decode_sampler_address(sampler(1));
            const auto address_v=pc_decode_sampler_address(sampler(2));
            if(address_u&&address_v)
                s.samplers[slot]=render::EffectSampling{*address_u,*address_v,pc_decode_sampler_filter(sampler(5)),
                    pc_decode_sampler_filter(sampler(6)),pc_decode_sampler_mip(sampler(7))};
        }
    }
    return s;
}
inline t::Vector colour_vector(std::uint32_t c){return {float((c>>16)&255u)/255.f,float((c>>8)&255u)/255.f,float(c&255u)/255.f,float(c>>24)/255.f};}
// The material of a state (why: the first unsupported field, empty when accepted).
inline t::MaterialDesc material(const DrawState& s,std::string& why){
    t::MaterialDesc m;
    const auto& input=s.pipeline.vertex_input;
    if(input.kind==VertexKind::Unsupported){why="FVF";return m;}
    if(s.pipeline.unsupported_vertex_program){why="vertex shader";return m;}
    if(s.pipeline.pixel_program==PixelProgram::Unsupported){why="pixel shader other than 623830";return m;}
    const bool particle_program=s.pipeline.pixel_program==PixelProgram::ParticleTexture;
    m.program=t::ProgramKind::Particles;
    auto& v=m.model_function.vertex;v.family=t::AuthoredVertexFamily::Fixed;
    const bool world=input.world_space();
    v.function=particle_program?(world?EffectWorldProgram:EffectScreenProgram):(world?EffectWorldCascade:EffectScreenCascade);
    auto& p=m.model_function.pixel;
    if(!particle_program){
        // The cascade: stages up to the first DISABLE (COLOROP <= 1), each op with its arguments, result and coordinate set;
        // a stage without a texture reads opaque white (texture_mask names the textured ones).
        // Canonical values (the same in tools/switch_typed_effects.txt): an argument the operation does not read is 0
        // (SELECTARG1 reads ARG1 only, SELECTARG2 ARG2 only, ARG0 only MULTIPLYADD / LERP), the result is CURRENT (1)
        // or TEMP (5), the coordinate set is the TEXCOORDINDEX's low bits on a textured stage (0 otherwise), and a
        // disabled alpha operation (1) has no arguments.
        p.fixed_function=1;
        auto args=[](std::uint32_t op,std::uint32_t a1,std::uint32_t a2,std::uint32_t a0){
            if(op==2u)a2=0u;
            if(op==3u)a1=0u;
            if(op!=25u&&op!=26u)a0=0u;
            return (a1&255u)|((a2&255u)<<8)|((a0&255u)<<16);};
        for(unsigned k=0;k<4u;++k){
            const auto& q=s.stages[k];
            if(q.colour.function<=1u)break;
            if(q.transform){why="texture transform";return m;}
            if(q.coordinates>>16){why="texture coordinate generation";return m;}
            const bool textured=s.textures[k]!=0u;
            if(k>=3u)for(const auto a:{q.colour.first,q.colour.second,q.colour.third,q.alpha.first,q.alpha.second,q.alpha.third})
                if((a&15u)==6u){why="constant on stage 3";return m;}
            auto& i=p.instructions[k];
            i.colour_operation=q.colour.function;
            i.colour_arguments=args(q.colour.function,q.colour.first,q.colour.second,q.colour.third)|((q.result==5u?5u:1u)<<24);
            const auto aop=q.alpha.function<=1u?1u:q.alpha.function;
            i.alpha_operation=aop;
            i.alpha_arguments=(aop==1u?0u:args(aop,q.alpha.first,q.alpha.second,q.alpha.third))|((textured?q.coordinates&3u:0u)<<24);
            if(textured)p.texture_mask|=std::uint8_t(1u<<k);
            if(k<3u)m.layers[k].constant_a=colour_vector(q.constant);
            ++p.count;
        }
    }else p.texture_mask=s.textures[0]?1u:0u;
    m.final_stage_colour=colour_vector(s.effects.tint);
    // Vertex layout: NativeSpriteVertex for the screen kinds, ParticleVertex for world quads.
    auto& l=m.layout;
    if(world){
        l.count=3;l.strides[0]=std::uint32_t(sizeof(t::ParticleVertex));
        l.elements[0]={t::VertexSemantic::Position,t::VertexComponent::Float,0,0,3,0};
        l.elements[1]={t::VertexSemantic::Colour,t::VertexComponent::ColourBgra8,0,0,4,12};
        l.elements[2]={t::VertexSemantic::TexCoord,t::VertexComponent::Float,0,0,2,16};
    }else{
        const unsigned sets=input.kind==VertexKind::Screen?input.uv_sets:1u;
        l.count=std::uint8_t(2u+sets);l.strides[0]=std::uint32_t(sizeof(render::NativeSpriteVertex));
        l.elements[0]={t::VertexSemantic::ScreenPosition,t::VertexComponent::Float,0,0,4,0};
        l.elements[1]={t::VertexSemantic::Colour,t::VertexComponent::ColourBgra8,0,0,4,16};
        for(unsigned k=0;k<sets;++k)l.elements[2u+k]={t::VertexSemantic::TexCoord,t::VertexComponent::Float,0,std::uint8_t(k),2,std::uint16_t(20u+8u*k)};
        m.uv_count=std::uint8_t(sets);
    }
    if(world)m.uv_count=1;
    // Raster: depth, cull, blend, alpha test, colour writes; stencil and separate alpha blending are not particle states.
    auto& r=m.raster;
    if(s.tests.stencil){why="stencil";return m;}
    // D3DRS_LIGHTING: pretransformed vertices are never lit (D3D9); world vertices and points are lit in record().
    if(s.blend.separate_alpha){why="separate alpha blend";return m;}
    r.cull=s.cull;
    if(!s.tests.depth_comparison||!s.tests.alpha_comparison||!s.blend.source||!s.blend.destination){
        why="state value";return m;
    }
    r.depth_test=s.tests.depth;r.depth_write=s.tests.depth_write;r.depth_comparison=*s.tests.depth_comparison;
    r.blend=s.blend.enabled;r.source_blend=*s.blend.source;r.destination_blend=*s.blend.destination;
    r.blend_operation=s.blend.operation;
    r.alpha_comparison=*s.tests.alpha_comparison;
    r.alpha_test=s.tests.alpha&&r.alpha_comparison!=t::Compare::Always;
    r.alpha_reference=s.tests.alpha_reference;
    r.colour_write=s.colour_write;
    m.variant.fog=s.tests.fog;
    for(unsigned k=0;k<4u;++k){
        if(!s.samplers[k]){why="state value";return m;}
        m.samplers[k]=s.samplers[k]->material_sampler();
    }
    return m;
}
// The material cache key: every state field material() reads.
inline void material_key(const DrawState& s,std::string& k){   // into k (its capacity is reused)
    constexpr std::size_t Words=19u+4u*(12u+1u+1u);
    std::uint32_t w[Words];std::size_t n=0;
    const auto& input=s.pipeline.vertex_input;
    w[n++]=std::uint32_t(input.kind)|(std::uint32_t(input.uv_sets)<<8u)|(std::uint32_t(input.colour)<<16u);
    w[n++]=s.pipeline.unsupported_vertex_program;
    w[n++]=std::uint32_t(s.pipeline.pixel_program);
    w[n++]=s.tests.depth;w[n++]=s.tests.depth_write;w[n++]=s.tests.alpha;
    w[n++]=s.tests.stencil;w[n++]=s.tests.fog;w[n++]=s.tests.alpha_reference;
    w[n++]=s.tests.depth_comparison?std::uint32_t(*s.tests.depth_comparison):~0u;
    w[n++]=s.tests.alpha_comparison?std::uint32_t(*s.tests.alpha_comparison):~0u;
    w[n++]=s.blend.enabled;w[n++]=s.blend.separate_alpha;
    w[n++]=s.blend.source?std::uint32_t(*s.blend.source):~0u;
    w[n++]=s.blend.destination?std::uint32_t(*s.blend.destination):~0u;
    w[n++]=std::uint32_t(s.blend.operation);w[n++]=std::uint32_t(s.cull);w[n++]=s.colour_write;
    for(unsigned slot=0;slot<4u;++slot){
        const auto& stage=s.stages[slot];
        for(const auto* op:{&stage.colour,&stage.alpha}){
            w[n++]=op->function;w[n++]=op->first;w[n++]=op->second;w[n++]=op->third;
        }
        w[n++]=stage.result;w[n++]=stage.coordinates;w[n++]=stage.transform;w[n++]=stage.constant;
        const auto& sampler=s.samplers[slot];
        w[n++]=sampler?(std::uint32_t(sampler->u)|std::uint32_t(sampler->v)<<3u|
                        std::uint32_t(sampler->magnification)<<6u|std::uint32_t(sampler->minimum)<<7u|
                        std::uint32_t(sampler->mip)<<8u):~0u;
        w[n++]=s.textures[slot]?1u:0u;
    }
    w[n++]=s.effects.tint;
    k.assign(reinterpret_cast<const char*>(w),sizeof w);   // the same bytes as one word appended after another
}

// Topology of a D3DPRIMITIVETYPE and its vertex count.
inline bool topology(std::uint32_t type,std::uint32_t count,t::Topology& out,std::uint32_t& vertices){
    switch(type){
    case 1:out=t::Topology::Points;vertices=count;return true;
    case 2:out=t::Topology::Lines;vertices=count*2u;return true;
    case 3:out=t::Topology::LineStrip;vertices=count+1u;return true;
    case 4:out=t::Topology::Triangles;vertices=count*3u;return true;
    case 5:out=t::Topology::TriangleStrip;vertices=count+2u;return true;
    case 6:out=t::Topology::TriangleFan;vertices=count+2u;return true;
    default:return false;
    }
}

// The texture of a device texture handle (the bank 0x57 slot's typed publication; invalid: not published).
using TextureLookup=std::function<t::TextureHandle(std::uint32_t device_texture)>;

// One display's pass under construction (render-worker side when the worker runs).
class Recorder {
public:
    struct Stats { std::uint64_t displays{},draws{},refused{},missing_texture{},missing_backend{},soft_full_resolution{},passes_refused{}; };
    Recorder()=default;
    explicit Recorder(bool ui):ui_(ui){}
    ~Recorder(){
        if(ui_&&OR2_ENV_ON("OR2_TYPED_UI_IDENTITY_STATS"))
            std::fprintf(stderr,"[typed ui identity] draws=%llu vertices=%llu\n",
                static_cast<unsigned long long>(identity_draws_),static_cast<unsigned long long>(identity_vertices_));
    }
    // Producer thread: the draw's vertex bytes are copied now (the particle code rewrites its buffers).
    void draw(PcSceneServices& d,std::shared_ptr<const TextureLookup> textures,std::uint32_t exe_program,bool soft,std::uint32_t type,
              std::uint32_t count,const std::uint8_t* data,std::uint32_t stride,bool particle_texture_program=false){
        t::Topology top;std::uint32_t vertices;
        if(!data||!count||!topology(type,count,top,vertices))return;
        OR2_PERF_ZONE("typed recorder: copy");
        const std::size_t size=std::size_t(vertices)*stride;
        // Recorded now on this thread (the caller's vertices are read before it returns), or on the render worker in
        // order with its commands (a copy of the vertices then).
        if(!(render_worker_running()&&!render_worker_thread())){
            try{record(d,textures.get(),exe_program,soft,top,vertices,stride,data,particle_texture_program);}catch(const std::exception& e){refuse("exception",e.what());}
            return;
        }
        auto bytes=std::make_shared<std::vector<std::uint8_t>>(data,data+size);
        auto* self=this;auto* dev=&d;
        render_worker_submit([self,dev,textures,exe_program,soft,top,vertices,stride,bytes,particle_texture_program]{
            try{self->record(*dev,textures.get(),exe_program,soft,top,vertices,stride,bytes->data(),particle_texture_program);}catch(const std::exception& e){self->refuse("exception",e.what());}});
    }
    // Required-native sprite batches run on the scene producer. Their draw-local
    // state does not need to be installed on the game-facing device.
    void draw_sprite(PcSceneServices& d,const TextureLookup* textures,std::uint32_t texture,std::uint32_t flags,
                     const std::uint8_t* data,std::uint32_t stride){
        const SpriteState sprite{pc_texture_redirect(texture),flags};
        try{record(d,textures,0u,false,t::Topology::TriangleStrip,4u,stride,data,false,&sprite);}
        catch(const std::exception& e){refuse("exception",e.what());}
    }
    // Producer thread: an indexed draw (16-bit indices, DrawIndexedPrimitiveUP), expanded to its vertices in index order.
    void draw_indexed(PcSceneServices& d,std::shared_ptr<const TextureLookup> textures,std::uint32_t exe_program,bool soft,std::uint32_t type,
                      std::uint32_t count,const std::uint8_t* indices,const std::uint8_t* vertex_data,std::uint32_t vertex_count,std::uint32_t stride){
        t::Topology top;std::uint32_t n;
        if(!indices||!vertex_data||!count||!topology(type,count,top,n))return;
        std::vector<std::uint8_t> expanded(std::size_t(n)*stride);
        for(std::uint32_t k=0;k<n;++k){
            std::uint16_t i;std::memcpy(&i,indices+std::size_t(k)*2u,2);
            if(i>=vertex_count){refuse("index outside the vertices");return;}
            std::memcpy(expanded.data()+std::size_t(k)*stride,vertex_data+std::size_t(i)*stride,stride);
        }
        draw(d,std::move(textures),exe_program,soft,type,count,expanded.data(),stride);
    }
    // Producer thread: submit to the active render target, or to the back buffer with the device's viewport.
    // ui / ui_full_frame: the 2D layer's placement (PassDesc::ui_layer), read on the producer thread (thread-local).
    void finish(PcRenderGlobals& g,PcSceneServices& d,bool ui=false,bool ui_full_frame=false){
        auto* self=this;auto* globals=&g;auto* dev=&d;
        auto run=[self,globals,dev,ui,ui_full_frame]{self->submit_passes(*globals,*dev,ui,ui_full_frame,nullptr);};
        if(render_worker_running()&&!render_worker_thread())render_worker_submit(run);else run();
    }
    void finish(PcFlushContext& flush,PcSceneServices& d){
        // Scopes that supply an offscreen destination construct their draws on this thread.
        if(flush.typed_destination)submit_passes(flush.g,d,false,false,&flush);
        else finish(flush.g,d);
    }
    Stats stats()const{return stats_;}
private:
    struct SpriteState {std::uint32_t texture{},flags{};};
    struct Item { bool world{},soft{};std::shared_ptr<t::ParticleSubmission> particles;std::shared_ptr<t::SpriteSubmission> sprites; };
    void refuse(const char* what,const std::string& detail=""){
        draw_refused_=true;
        ++stats_.refused;
        if(stats_.refused<=12u)std::fprintf(stderr,"[typed particles] draw refused: %s%s%s\n",what,detail.empty()?"":" ",detail.c_str());
    }
    t::MaterialHandle material_of(t::Resources& r,const DrawState& s){
        if(owner_!=&r){materials_.clear();owner_=&r;last_key_.clear();}
        // Consecutive draws mostly share their state: the previous draw's material first, then the table; the key
        // is built in a reused buffer (no allocation per draw).
        material_key(s,key_);
        if(!last_key_.empty()&&key_==last_key_)return last_material_;
        if(const auto i=materials_.find(key_);i!=materials_.end()){last_key_=key_;last_material_=i->second;return i->second;}
        const auto& key=key_;
        std::string why;const auto desc=material(s,why);
        t::MaterialHandle h;
        if(why.empty())h=r.create_material(desc);
        if(why.empty()&&log_programs()){   // development: the material's tools/switch_typed_effects.txt line
            const auto& f=desc.model_function;const bool world=f.vertex.function==EffectWorldCascade||f.vertex.function==EffectWorldProgram;
            std::string line=std::string(f.pixel.fixed_function?"cascade ":"program ")+(world?"world ":"screen ")+std::to_string(f.pixel.texture_mask);
            for(unsigned k=0;k<f.pixel.count;++k){char b[64];const auto& i=f.pixel.instructions[k];
                std::snprintf(b,sizeof b," %u 0x%08x %u 0x%08x",i.colour_operation,i.colour_arguments,i.alpha_operation,i.alpha_arguments);line+=b;}
            std::fprintf(stderr,"[typed program line] %s\n",line.c_str());
        }
        if(!why.empty())refuse("state",why);else if(!h.valid())refuse("material (no native program for this cascade or program)");
        materials_[key]=h;   // a refusal is remembered (reported once per state)
        last_key_=key_;last_material_=h;
        return h;
    }
    void record(PcSceneServices& d,const TextureLookup* textures,std::uint32_t exe_program,bool soft,t::Topology top,std::uint32_t vertices,
                std::uint32_t stride,const std::uint8_t* bytes,bool particle_texture_program,const SpriteState* sprite=nullptr){
        OR2_PERF_ZONE("typed recorder draw");
        ++stats_.draws;
        auto& b=render::typed::backend();auto* resources=b.resources.load(std::memory_order_acquire);
        if(!resources||!b.frame.load(std::memory_order_acquire)){++stats_.missing_backend;draw_refused_=true;return;}
        if(soft)++stats_.soft_full_resolution;
        std::optional<PcPerfScope> part;part.emplace([]()->PcPerfZone*{if(!pc_perf_zone_needed())return nullptr;static PcPerfZone z("typed recorder: state");return &z;}());
        auto s=read_state(d,exe_program,particle_texture_program);
        if(sprite){
            s.pipeline={{VertexKind::Screen,1u,true},PixelProgram::Cascade,false};
            s.textures[0]=sprite->texture;
            if(!(sprite->flags&2u)){
                s.cull=t::Cull::None;
                if(sprite->flags&0x10u){
                    s.blend.enabled=true;
                    s.blend.source=t::BlendFactor::SourceAlpha;
                    s.blend.destination=t::BlendFactor::InverseSourceAlpha;
                }
            }
            // Texture times diffuse at stage 0, stage 1 disabled. Preserve
            // inherited sampler, depth and fog choices for this batch.
            auto& stage=s.stages[0];
            stage.colour.function=stage.alpha.function=4u;
            stage.colour.first=stage.alpha.first=2u;
            stage.colour.second=stage.alpha.second=stage.coordinates=0u;
            stage.result=1u;
            s.stages[1].colour.function=s.stages[1].alpha.function=1u;
        }
        if constexpr(t::native_renderer_required){
            if(ui_&&!OR2_ENV_ON("OR2_TYPED_UI_IDENTITY_OFF")&&identity_ui(s,bytes,vertices,stride)){
                if constexpr(!ReleaseBuild){++identity_draws_;identity_vertices_+=vertices;}
                return;
            }
        }
        const auto& input=s.pipeline.vertex_input;
        const auto kind=input.kind;
        part.reset();part.emplace([]()->PcPerfZone*{if(!pc_perf_zone_needed())return nullptr;static PcPerfZone z("typed recorder: material");return &z;}());
        const auto mat=material_of(*resources,s);
        part.reset();part.emplace([]()->PcPerfZone*{if(!pc_perf_zone_needed())return nullptr;static PcPerfZone z("typed recorder: textures+vertices");return &z;}());
        if(!mat.valid()){draw_refused_=true;return;}
        t::TextureBindings bindings;
        for(unsigned k=0;k<4u;++k){
            if(s.pipeline.pixel_program==PixelProgram::ParticleTexture?k>0u:s.stages[k].colour.function<=1u)break;
            if(!s.textures[k])continue;
            const auto h=textures&&*textures?(*textures)(s.textures[k]):t::TextureHandle{};
            if(!h.valid()){++stats_.missing_texture;refuse("texture without a typed publication");return;}
            bindings.textures[k]=h;
        }
        const auto rd=[&](std::size_t at,auto& out){std::memcpy(&out,bytes+at,sizeof out);};
        if(input.world_space()){
            auto& item=current(true,soft);auto& p=*item.particles;
            const auto first=std::uint32_t(p.vertices.size());
            const bool lighting_enabled=s.effects.lighting!=0u;
            const PcD3D9StateDevice* state=nullptr;
            if constexpr(!t::native_renderer_required){
                state=d.state_mirror();
                if(lighting_enabled&&!state){refuse("fixed-function lighting without the device state");return;}
            }
            render::VertexLightingOptions lighting;
            if constexpr(t::native_renderer_required)
                if(lighting_enabled)lighting=pc_effect_lighting_options(s.effects);
            t::Matrix world_view{},clip{};
            const auto& transforms=pc_scene_effect_transforms();
            if constexpr(t::native_renderer_required){
                world_view=render::multiply_row_matrices(transforms.world,transforms.view);
                clip=render::multiply_row_matrices(world_view,transforms.projection);
            }else if(state)clip=state->transform_wvp();
            std::optional<PcPerfScope> path;path.emplace([]()->PcPerfZone*{if(!pc_perf_zone_needed())return nullptr;static PcPerfZone z("typed recorder: world vertices");return &z;}());
            if(OR2_ENV_ON("OR2_TYPED_RECORDER_CENSUS")){   // development: world draws by kind and lighting, their vertices
                static std::uint64_t draws[2][2]{},verts[2][2]{},total=0;
                const unsigned ki=kind==VertexKind::LitCloth?1u:0u,li=lighting_enabled?1u:0u;
                ++draws[ki][li];verts[ki][li]+=vertices;
                if(++total%2000u==0u)std::fprintf(stderr,"[typed recorder census] world draws unlit %llu (%llu vertices) lit %llu (%llu) normals-lit %llu (%llu)\n",
                    (unsigned long long)draws[0][0],(unsigned long long)verts[0][0],(unsigned long long)draws[0][1],(unsigned long long)verts[0][1],
                    (unsigned long long)draws[1][1],(unsigned long long)verts[1][1]);
            }
            if(kind==VertexKind::World&&!lighting_enabled&&stride==sizeof(t::ParticleVertex)){
                // Unlit XYZ | DIFFUSE | TEX1: the D3D9 vertex is the typed vertex (position, colour, uv in that order).
                static_assert(sizeof(t::ParticleVertex)==24u,"FVF 0x142 vertex");
                if(reinterpret_cast<std::uintptr_t>(bytes)%alignof(t::ParticleVertex)==0u){
                    const auto* in=reinterpret_cast<const t::ParticleVertex*>(bytes);   // appended without zero-filling first
                    p.vertices.insert(p.vertices.end(),in,in+vertices);
                }else{
                    p.vertices.resize(p.vertices.size()+vertices);
                    std::memcpy(p.vertices.data()+first,bytes,std::size_t(vertices)*stride);
                }
            }else{
            const bool normals=kind==VertexKind::LitCloth;
            auto unpack=[](std::uint32_t c,float out[4]){for(unsigned k=0;k<4u;++k)out[k]=float((c>>(k==3u?24u:16u-8u*k))&255u)/255.f;};
            for(std::uint32_t k=0;k<vertices;++k){
                t::ParticleVertex v;const std::size_t at=std::size_t(k)*stride;
                float normal[3]{0.f,0.f,0.f};std::uint32_t vertex_specular=0;
                rd(at,v.position);
                if(kind==VertexKind::Position){v.colour=0xffffffffu;v.uv={};}
                else if(normals){rd(at+12,normal);rd(at+24,v.colour);rd(at+28,vertex_specular);rd(at+32,v.uv);}
                else{rd(at+12,v.colour);rd(at+16,v.uv);}
                if(lighting_enabled){
                    float diffuse[4],specular_in[4],lit[4],specular[4];unpack(v.colour,diffuse);unpack(vertex_specular,specular_in);
                    if constexpr(t::native_renderer_required)
                        pc_scene_effect_lighting().shade(transforms.view,world_view,lighting,v.position.data(),
                                                         normal,diffuse,normals?specular_in:nullptr,lit,specular);
                    else state->ffp_light(v.position.data(),normal,diffuse,normals?specular_in:nullptr,lit,specular);
                    if(s.effects.specular&&(specular[0]>0.f||specular[1]>0.f||specular[2]>0.f)){refuse("lit specular (SPECULARENABLE)");return;}
                    auto byte=[](float x){return std::uint32_t(std::min(std::max(x,0.f),1.f)*255.f+.5f);};
                    v.colour=(byte(lit[3])<<24)|(byte(lit[0])<<16)|(byte(lit[1])<<8)|byte(lit[2]);
                }
                p.vertices.push_back(v);
            }
            }
            t::TransformRecord transform;
            transform.clip=driving::pc_d3dx_matrix_transpose(clip);
            p.transforms.push_back(transform);
            t::ParticleDraw dr;dr.material=mat;dr.bindings=bindings;dr.topology=top;dr.first_vertex=first;dr.vertex_count=vertices;
            dr.transform=std::uint32_t(p.transforms.size()-1u);p.draws.push_back(dr);
            return;
        }
        auto& item=current(false,soft);auto& q=*item.sprites;
        const auto first=std::uint32_t(q.vertices.size());
        std::optional<PcPerfScope> path;path.emplace([]()->PcPerfZone*{if(!pc_perf_zone_needed())return nullptr;static PcPerfZone z("typed recorder: screen vertices");return &z;}());
        if(kind==VertexKind::Screen){
            const unsigned sets=input.uv_sets;const bool diffuse=input.colour;const std::size_t uv_at=diffuse?20u:16u;
            for(std::uint32_t k=0;k<vertices;++k){
                render::NativeSpriteVertex v;const std::size_t at=std::size_t(k)*stride;
                rd(at,v.position);if(diffuse)rd(at+16,v.colour);else v.colour=0xffffffffu;
                for(unsigned u=0;u<sets;++u)rd(at+uv_at+8u*u,v.uv[u]);
                q.vertices.push_back(v);
            }
            t::SpriteDraw dr;dr.material=mat;dr.bindings=bindings;dr.topology=top;dr.first_vertex=first;dr.vertex_count=vertices;
            dr.uv_count=std::uint8_t(sets);
            q.draws.push_back(dr);
            return;
        }
        // Point sprites: D3D9's size S = Vh * POINTSIZE * sqrt(1 / (A + B * De + C * De^2)) (POINTSCALEENABLE), clamped to
        // POINTSIZE_MIN..MAX, De the eye distance; each point an S x S screen square with texture coordinates 0..1.
        path.reset();path.emplace([]()->PcPerfZone*{if(!pc_perf_zone_needed())return nullptr;static PcPerfZone z("typed recorder: point vertices");return &z;}());
        if(top!=t::Topology::Points){refuse("points FVF with a non-point primitive");return;}
        const auto& effects=s.effects;
        const float size=effects.point_size,smin=effects.point_minimum,smax=effects.point_maximum;
        const auto [a,bb,c]=effects.point_attenuation;
        const bool scale=effects.point_scale!=0u;
        const auto viewport=pc_render_viewport(d).rect;
        const float vx=float(viewport.x),vy=float(viewport.y),vw=float(viewport.width),vh=float(viewport.height);
        const bool lighting_enabled=effects.lighting!=0u;
        const PcD3D9StateDevice* state=nullptr;
        if constexpr(!t::native_renderer_required){
            state=d.state_mirror();
            if(lighting_enabled&&!state){refuse("fixed-function lighting without the device state");return;}
        }
        render::VertexLightingOptions lighting;
        if constexpr(t::native_renderer_required)
            if(lighting_enabled)lighting=pc_effect_lighting_options(effects);
        t::Matrix m{},eye{},world_view{};
        const auto& transforms=pc_scene_effect_transforms();
        if constexpr(t::native_renderer_required){
            world_view=render::multiply_row_matrices(transforms.world,transforms.view);
            m=render::multiply_row_matrices(world_view,transforms.projection);
            if(scale)eye=driving::pc_d3dx_matrix_multiply(transforms.world,transforms.view);
        }else if(state){
            m=state->transform_wvp();
            if(scale)eye=driving::pc_d3dx_matrix_multiply(state->transform_world,state->transform_view);
        }
        for(std::uint32_t k=0;k<vertices;++k){
            float p3[3];std::uint32_t colour;const std::size_t at=std::size_t(k)*stride;
            std::memcpy(p3,bytes+at,12);std::memcpy(&colour,bytes+at+12,4);
            if(lighting_enabled){   // lit points (the census: 41A6F0 under the scene's lighting): D3D9 lights them with a zero
                             // normal (emissive + ambient); the compatibility devices' prepare_points pass the colour unlit
                const float normal[3]{0.f,0.f,0.f};float diffuse[4],lit[4],specular[4];
                for(unsigned c=0;c<4u;++c)diffuse[c]=float((colour>>(c==3u?24u:16u-8u*c))&255u)/255.f;
                if constexpr(t::native_renderer_required)
                    pc_scene_effect_lighting().shade(transforms.view,world_view,lighting,p3,normal,diffuse,nullptr,lit,specular);
                else state->ffp_light(p3,normal,diffuse,nullptr,lit,specular);
                auto byte=[](float x){return std::uint32_t(std::min(std::max(x,0.f),1.f)*255.f+.5f);};
                colour=(byte(lit[3])<<24)|(byte(lit[0])<<16)|(byte(lit[1])<<8)|byte(lit[2]);
            }
            const float x=p3[0]*m[0]+p3[1]*m[4]+p3[2]*m[8]+m[12],y=p3[0]*m[1]+p3[1]*m[5]+p3[2]*m[9]+m[13];
            const float z=p3[0]*m[2]+p3[1]*m[6]+p3[2]*m[10]+m[14],w=p3[0]*m[3]+p3[1]*m[7]+p3[2]*m[11]+m[15];
            if(!(w>0.f))continue;
            float pixels=size;
            if(scale){   // De: the eye-space distance (world x view)
                const float ex=p3[0]*eye[0]+p3[1]*eye[4]+p3[2]*eye[8]+eye[12];
                const float ey=p3[0]*eye[1]+p3[1]*eye[5]+p3[2]*eye[9]+eye[13];
                const float ez=p3[0]*eye[2]+p3[1]*eye[6]+p3[2]*eye[10]+eye[14];
                const float de=std::sqrt(ex*ex+ey*ey+ez*ez),q2=a+bb*de+c*de*de;
                pixels=q2>0.f?vh*size*std::sqrt(1.f/q2):smax;
            }
            pixels=std::min(std::max(pixels,smin),smax);
            const float rhw=1.f/w,sx=vx+(x*rhw+1.f)*.5f*vw,sy=vy+(1.f-y*rhw)*.5f*vh,sz=z*rhw,h=pixels*.5f;
            const float corners[6][4]{{sx-h,sy-h,0,0},{sx+h,sy-h,1,0},{sx-h,sy+h,0,1},{sx+h,sy-h,1,0},{sx+h,sy+h,1,1},{sx-h,sy+h,0,1}};
            for(const auto& e:corners){
                render::NativeSpriteVertex v;v.position={e[0],e[1],sz,rhw};v.colour=colour;v.uv[0]={e[2],e[3]};q.vertices.push_back(v);
            }
        }
        const auto count=std::uint32_t(q.vertices.size())-first;
        if(!count)return;
        t::SpriteDraw dr;dr.material=mat;dr.bindings=bindings;dr.topology=t::Topology::Triangles;dr.first_vertex=first;dr.vertex_count=count;dr.uv_count=1;
        q.draws.push_back(dr);
    }
    static bool log_programs(){static const bool on=std::getenv("OR2_TYPED_PROGRAM_LINES")!=nullptr;return on;}
    Item& current(bool world,bool soft){
        if(items_.empty()||items_.back().world!=world||items_.back().soft!=soft){
            Item i;i.world=world;i.soft=soft;
            // A display's world vertices are mostly its tire marks (~1,100 vertices a draw): room for a few draws at once.
            if(world){i.particles=std::make_shared<t::ParticleSubmission>();i.particles->vertices.reserve(4096u);}
            else{i.sprites=std::make_shared<t::SpriteSubmission>();i.sprites->family=t::Family::Particles;}
            items_.push_back(std::move(i));
        }
        return items_.back();
    }
    void submit_passes(PcRenderGlobals& g,PcSceneServices& d,bool ui,bool ui_full_frame,PcFlushContext* flush){
        bool accepted=!draw_refused_;
        draw_refused_=false;
        try{accepted=submit(g,d,ui,ui_full_frame,flush)&&accepted;}
        catch(const std::exception& e){items_.clear();refuse("pass exception",e.what());draw_refused_=false;accepted=false;}
        if(!accepted&&flush&&flush->typed_destination_failed)*flush->typed_destination_failed=true;
    }
    bool submit(PcRenderGlobals& g,PcSceneServices& d,bool ui,bool ui_full_frame,PcFlushContext* flush){
        OR2_PERF_ZONE("typed recorder submit");
        ++stats_.displays;
        auto items=std::move(items_);items_.clear();
        if(items.empty())return true;
        auto& b=render::typed::backend();auto* resources=b.resources.load(std::memory_order_acquire);auto* frame=b.frame.load(std::memory_order_acquire);
        if(!resources||!frame){++stats_.missing_backend;return false;}
        const auto* destination=flush?flush->typed_destination:nullptr;
        t::PassDesc pass;
        if(destination)pass=*destination;
        else{
            pass.colour.target=pass.depth.target=resources->back_buffer();
            t::set_pass_viewport(pass,pc_render_viewport(d));
            pass.ui_layer=ui;pass.ui_full_frame=ui_full_frame;
        }
        const auto block=pc_native_pass_block(g,d);   // the device's fog for the draws that fog
        auto refused=[&](const char* what,t::SubmitResult r){
            ++stats_.passes_refused;
            if(stats_.passes_refused<=8u)std::fprintf(stderr,"[typed particles] %s refused (status %u, element %u)\n",what,unsigned(r.status),unsigned(r.element));};
        // One pass per run of soft / ordinary draws (soft: PassDesc::reduced_resolution, the backend's half image).
        bool accepted=true;
        for(std::size_t k=0;k<items.size();){
            pass.reduced_resolution=!destination&&items[k].soft;
            if(const auto r=frame->begin_pass(pass,block);!r){refused("pass",r);return false;}
            bool recorded=false;
            for(;k<items.size()&&(destination||items[k].soft==pass.reduced_resolution);++k){
                auto& i=items[k];
                const auto r=i.world?frame->submit_particles(std::move(i.particles)):frame->submit_sprites(std::move(i.sprites));
                if(r)recorded=true;
                else{refused(i.world?"world quads":"screen quads",r);accepted=false;}
            }
            const auto ended=frame->end_pass();
            if(flush&&flush->typed_pending_clear&&pass.clear_colour){
                if(recorded||ended)flush->typed_pending_clear->consume();
                if(recorded&&ended)flush->typed_pending_clear->merged_with_draw=true;
            }
            if(!ended){refused("end pass",ended);return false;}
        }
        return accepted;
    }
    t::Resources* owner_{};std::unordered_map<std::string,t::MaterialHandle> materials_;
    std::string key_,last_key_;t::MaterialHandle last_material_{};
    std::vector<Item> items_;
    Stats stats_{};
    bool draw_refused_{};
    bool ui_{};
    std::uint64_t identity_draws_{},identity_vertices_{};
};
inline Recorder& recorder(){static Recorder r;return r;}
}
