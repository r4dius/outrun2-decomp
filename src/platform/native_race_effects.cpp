#include "platform/pc_scene_services.hpp"
#include "platform/pc_effect_pipeline.hpp"
#include "platform/pc_render_texture_state.hpp"
#include "platform/pc_render_raster.hpp"
#include "platform/pc_effect_transforms.hpp"
#include "platform/render_worker.hpp"
#include "enhancements/tweaks.hpp"
#include <cstring>
#include "runtime/frame_profile.hpp"
#include "system/perf.hpp"
#include "runtime/game_host.hpp"
#include "platform/pc_typed_model_queue.hpp"
#include "driving/pc_wrecker.hpp"
#include "system/port_fault.hpp"
#include "driving/pc_wall_rebound.hpp"
#include "system/dev_hooks.hpp"
#include "platform/bulk_fallback.hpp"
#include "platform/native_race_effects.hpp"
#include "platform/race_ghosts.hpp"
#include "platform/race_end_runtime.hpp"
#include "platform/native_runtime.hpp"
#include "platform/pc_scene_renderer.hpp"
#include "platform/race_area_runtime.hpp"
#include "platform/pc_screen.hpp"
#include "platform/pc_typed_2d.hpp"   // the texture import (the transitional lookup of loader-made textures)
#include "platform/pc_typed_particles.hpp"
#include "platform/soft_particle_context.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <vector>
namespace outrun::platform {
namespace {
constexpr std::uint32_t CarBase=0x60000000u,CameraBase=0x61000000u,Bank57Base=0x62000000u,BankD0Base=0x63000000u;
void put32(std::uint8_t* p,std::uint32_t v){std::memcpy(p,&v,4);}
// PC memory the ported events may touch, over the runtime-owned bytes.
void map_memory(NativeRuntimeContext& c,PcRaceMemory& m,bool particles){
    auto& s=c.race_effects;
    m.clear();
    // The AREA owner's PC memory (area block 7D2D80.., course records, the
    // race-manager block, EXE tables) as its last callback built it; the
    // mappings below shadow it where this module owns the words.
    m.map_regions_of(native_race_area_memory(c,nullptr,false));   // one block
    // The arcade ending's live .data 638DF0.. (4160F0 reads the column [638E9C] in mode 24).
    if(c.race_end)m.map(0x638df0u,c.race_end->state.ending_638df0.data(),c.race_end->state.ending_638df0.size());
    s.scene.work_pointer_79f5ec=c.event_state.slots[387].work_token;
    s.scene.map(m);
    for(std::uint32_t id=0;id<s.event_flags_79fb48.size();++id)s.event_flags_79fb48[id]=c.event_state.slots[id].flags;
    m.map(0x79fb48u,s.event_flags_79fb48.data(),s.event_flags_79fb48.size());
    std::memset(s.mode_78024c.data(),0,s.mode_78024c.size());
    put32(s.mode_78024c.data()+0xc,c.game_mode.game_variant);      // 780258
    put32(s.mode_78024c.data()+0x20,c.mode_state.current);         // 78026C
    m.map(0x78024cu,s.mode_78024c.data(),s.mode_78024c.size());
    auto& car=c.event_function36.car_select;
    std::memset(s.cars_799d18.data(),0,s.cars_799d18.size());
    put32(s.cars_799d18.data(),CarBase);
    m.map(0x799d18u,s.cars_799d18.data(),4);
    m.map(CarBase,car.car_799d18.data(),car.car_799d18.size());
    put32(s.camera_79f574.data(),CameraBase);
    m.map(0x79f574u,s.camera_79f574.data(),4);
    m.map(CameraBase,car.camera_79fe10.data(),car.camera_79fe10.size());
    if(s.lights_899b98)m.map(0x899b98u,s.lights_899b98,0x960);
    if(!particles)return;
    s.particles.map(m);particles_map_tables(m);
    ghost_map_car_tables(m);   // 41C190 (make_occar_param): the model table 650500 (4866C0) and its car data records
    if(s.glow_8a8c18)m.map(PcParticleState::GlowBase,s.glow_8a8c18,PcParticleState::GlowEnd-PcParticleState::GlowBase);
    put32(s.frame_95af0c.data(),c.frame_state.frame_counter_95af0c);
    m.map(0x95af0cu,s.frame_95af0c.data(),4);
    put32(s.network_7f94c0.data(),0);                               // offline: no LAN session object (7F9460+60)
    m.map(0x7f94c0u,s.network_7f94c0.data(),4);
    const auto& o=c.race.camera_override;auto* b=s.override_82e7c0.data();
    std::memset(b,0,s.override_82e7c0.size());
    std::memcpy(b+0x00,&o.w82e7c0,4);std::memcpy(b+0x04,&o.w82e7c4,2);std::memcpy(b+0x08,&o.w82e7c8,4);std::memcpy(b+0x0c,&o.w82e7cc,2);
    std::memcpy(b+0x10,&o.w82e7d0,4);b[0x14]=o.scene_82e7d4;std::memcpy(b+0x18,&o.override_82e7d8,4);std::memcpy(b+0x1c,&o.w82e7dc,2);
    std::memcpy(b+0x20,&o.time_82e7e0,4);std::memcpy(b+0x24,&o.w82e7e4,4);std::memcpy(b+0x28,&o.f82e7e8,4);
    m.map(0x82e7c0u,b,s.override_82e7c0.size());
    // 780140[type] / 780228[type]: the course world's run headers and per-polygon
    // lengths (43D470, inlined by 41BD50 and the smoke / gravel requests), at
    // synthetic bases; 0 for a lane not loaded.
    {auto& world=c.start_mode.scene_owner_course_world;
     std::memset(s.runs_780140.data(),0,16);std::memset(s.runs_780228.data(),0,16);
     bool any=false;for(std::uint32_t k=0;k<4;++k)if(world.lane_loaded(k))any=true;
     if(any){const auto tables=world.tables();
        for(std::uint32_t k=0;k<4;++k){
            const auto& runs=tables.courses[k].runs;
            if(!runs.present||!runs.header.size()||!runs.lengths.size())continue;
            const std::uint32_t h=0x5d300000u+k*0x10000u,l=0x5d400000u+k*0x100000u;
            m.map_const(h,runs.header.data(),runs.header.size());m.map_const(l,runs.lengths.data(),runs.lengths.size());
            put32(s.runs_780140.data()+k*4u,h);put32(s.runs_780228.data()+k*4u,l);
        }}
     m.map(0x780140u,s.runs_780140.data(),16);m.map(0x780228u,s.runs_780228.data(),16);}
    // The player car's body work 82E7F0 (its tyre pointers 82EA38.. and the
    // skid mask 82EE60 feed 41BD50), owned by the car-select/race car state.
    m.map(0x82e7f0u,car.body_82e7f0.data(),car.body_82e7f0.size());
    // Resource 0x57 (particle textures): the PC entry points at the system
    // section and at the texture table header, whose first word is the
    // absolute address of the handle slots (an offset in the native loader).
    PcPmtResources* r=(s.bank&&!s.bank57_failed)?s.bank(0x57):nullptr;
    if(!r)s.bank57_failed=true;
    if(r&&r->texture_table_24){
        std::memset(s.resource_57.data(),0,s.resource_57.size());
        put32(s.resource_57.data(),Bank57Base);
        put32(s.resource_57.data()+0x24,0x62fff000u);
        put32(s.texture_table_57.data(),Bank57Base+r->view().u32(r->texture_table_24));
        m.map(0x7c2800u+0x57u*0x48u,s.resource_57.data(),s.resource_57.size());
        m.map(0x62fff000u,s.texture_table_57.data(),4);
        m.map(Bank57Base,r->system.data(),r->system.size());
    }
    // Mode 24: the ending props bank 0xD0 (420560's six textures), mapped like 0x57 when resident.
    if(c.mode_state.current==24u&&s.bank)
        if(PcPmtResources* d=s.bank(0xd0);d&&d->texture_table_24){
            std::memset(s.resource_d0.data(),0,s.resource_d0.size());
            put32(s.resource_d0.data(),BankD0Base);
            put32(s.resource_d0.data()+0x24,0x63fff000u);
            put32(s.texture_table_d0.data(),BankD0Base+d->view().u32(d->texture_table_24));
            m.map(0x7c2800u+0xd0u*0x48u,s.resource_d0.data(),s.resource_d0.size());
            m.map(0x63fff000u,s.texture_table_d0.data(),4);
            m.map(BankD0Base,d->system.data(),d->system.size());
        }
}
std::uint32_t fault_pc(const std::exception& e){
    // Called inside a catch handler. The Switch build has no RTTI: the active
    // exception is rethrown and matched instead of dynamic_cast.
    (void)e;
    try{throw;}catch(const PcRaceUnmapped& u){OR2_PORT_FAULT();return u.address;}catch(...){OR2_PORT_FAULT();return 0;}
}
// The SPRANI pool services of the particles (41D810 spark flash 0x2C0001):
// the runtime's native pool, as the traffic and race end bindings.
bool sprite_pool(NativeRuntimeContext& c,PcRaceMemory& m,const PcRaceCall& k,std::uint32_t& eax){
    auto& pool=c.event_function36.frontend_sprites;const auto* a=k.args.data();eax=0u;
    switch(k.pc){
    case 0x428320u:{
        FrontendSpriteTiming t{};std::string err;
        if(!pool.bank_scene(a[0],t)&&!native_sprani_bind_bank(c,a[0]>>16,err))throw std::runtime_error("SPRANI bank: "+err);
        eax=pool.create(a[0],a[1],a[2],-1,-1,false,c.event_function36.title_pause_flag_95b214);return true;}
    case 0x4285a0u:if(a[0]<FrontendSprites::Count)pool.release(a[0]);return true;
    case 0x428880u:eax=std::int32_t(a[0])<0?0u:pool.status(a[0]);return true;
    case 0x4287b0u:{
        if(a[0]>=FrontendSprites::Count)return true;
        std::array<float,16> mat{};for(std::uint32_t w=0;w<16;++w)mat[w]=m.f32(a[1]+w*4);
        pool.set_matrix(a[0],mat);return true;}
    default:return false;
    }
}
// Callees the runtime does not answer: counted, then the event is latched.
PcRaceService unported_service(NativeRaceEffectsState& s){
    return [&s](const PcRaceCall& k)->std::uint32_t{
        ++s.unported[k.pc];
        char t[64];std::snprintf(t,sizeof t,"PC callee %08x is not ported natively",k.pc);
        throw std::runtime_error(t);
    };
}
// No native answer: the bulk translation over the effects memory (counted and traced
// once per address by bulk_call), else counted and the event latched.
std::uint32_t fallback(NativeRuntimeContext& c,NativeRaceEffectsState& s,PcRaceMemory& m,PcRaceContext& ctx,const PcRaceCall& k){
    if(k.pc==0x43e3b0u){   // GetCsRoadInfoByCsLen(out 0x64, place, polygon hint) (as the traffic binding)
        const auto tables=c.start_mode.scene_owner_course_world.tables_or_empty();
        driving::PcRoadInfoContext road{tables,ctx.matrices,{c.game_mode.course_runtime.zero_7d3124[1],c.game_mode.course_runtime.zero_7d3178[1]}};
        return driving::pc_get_cs_road_info_by_cs_len(m.bytes(k.args[0],0x64u),m.bytes(k.args[1],0x10u),std::int32_t(k.args[2]),road)?1u:0u;
    }
    if(bulk_translated(k.pc))return bulk_call(m,ctx.service,k,&ctx.matrices,&c.event_function36.pc_crt_random_state);
    return unported_service(s)(k);
}
// IDirect3DTexture9::GetLevelDesc(texture, 0, desc) for a texture of the
// resource 0x57 bank: the level-0 size of a texture created by
// D3DXCreateTextureFromFileInMemoryEx with D3DX_DEFAULT (0xFFFFFFFF, the
// 42E8C0 arguments) is the DDS size rounded up to powers of two.
bool texture_level_desc(NativeRaceEffectsState& s,PcRaceMemory& m,const PcRaceCall& k){
    if(k.pc!=PcParticleGetLevelDesc||k.args[1]!=0u||!s.bank)return false;
    PcPmtResources* r=s.bank(0x57);if(!r||!r->texture_table_24||!r->video)return false;
    const auto v=r->view();
    const std::uint32_t slots=v.u32(r->texture_table_24),count=v.u32(8);
    for(std::uint32_t t=0;t<count;++t){
        if(v.u32(slots+t*4u)!=k.args[0]||!k.args[0])continue;
        const std::uint32_t source=v.u32(r->texture_records_04+t*0x14u+4u);
        if(std::uint64_t(source)+0x14u>r->video_size||std::memcmp(r->video+source,"DDS ",4))return false;
        std::uint32_t h,w;std::memcpy(&h,r->video+source+0xc,4);std::memcpy(&w,r->video+source+0x10,4);
        auto pow2=[](std::uint32_t x){std::uint32_t p=1;while(p<x&&p<0x80000000u)p<<=1;return p;};
        m.put32(k.args[2]+0x18,pow2(w));m.put32(k.args[2]+0x1c,pow2(h));
        return true;
    }
    return false;
}
// Development census (OR2_PARTICLE_STATE_CENSUS=<file>): every distinct D3D9 state a particle or tire-mark draw runs
// under, with its count, for the typed particle materials (most of the state is inherited: 408880's baseline, the
// pixel shader left bound, TFACTOR, fog). Read where the device state is owned (on the render worker when it runs, in
// order after the draw). <file> is rewritten every 512 draws, one line per state, most frequent first:
//   <count> zone=<n> soft=<0|1> prim=<D3DPT> n=<primitives> stride=<bytes> fvf=<hex> vs=<hex> ps=<0|95af9c|h<hex>>
//   tex=<s0>,<s1>,<s2>,<s3> (0 | b57:<slot> | h<hex>)
//   tss<s>=COLOROP,ARG1,ARG2,ALPHAOP,AARG1,AARG2,ARG0,AARG0,RESULTARG,TEXCOORDINDEX,TEXTURETRANSFORMFLAGS,CONSTANT (s 0..3)
//   samp<s>=ADDRESSU,ADDRESSV,MAGFILTER,MINFILTER,MIPFILTER (s 0..3)
//   rs=<D3DRS number>:<hex>,... (z, alpha test/blend, blend factors, cull, fog, TEXTUREFACTOR, lighting, colour
//   write, point sprite size/scale, stencil, separate alpha blend, material sources)
// zone: g_pc_gpu_zone (1 tire marks 486450, 2 418CF0, 3 419210 / 419DC0 / 4197D0, 4 41A6F0, 5 41AE40, 6 others).
struct ParticleCensus {
    std::mutex mutex;std::map<std::string,std::uint64_t> seen;std::uint64_t draws{};
    // A relative file name under the game's own folder (runtime::home(), AGENTS: writes stay in the user directory);
    // an absolute path or one with ".." is refused once.
    static const char* path(){
        static const std::string p=[]{
            const char* v=std::getenv("OR2_PARTICLE_STATE_CENSUS");if(!v||!*v)return std::string();
            const std::string name=v;
            if(name[0]=='/'||name[0]=='\\'||name.find(':')!=std::string::npos||name.find("..")!=std::string::npos){
                std::fprintf(stderr,"[particle census] %s: a relative file name under the game folder is required\n",v);return std::string();}
            auto home=runtime::home();if(!home.empty()&&home.back()!='/'&&home.back()!='\\')home+='/';
            return home+name;}();
        return p.empty()?nullptr:p.c_str();
    }
    void record(PcSceneServices& d,const PcPmtResources* bank57,std::uint32_t ps_95af9c,unsigned zone,bool soft,
                std::uint32_t prim,std::uint32_t count,std::uint32_t stride,bool particle_texture_program){
        std::string k;char b[96];
        auto add=[&](const char* f,auto... v){std::snprintf(b,sizeof b,f,v...);k+=b;};
        const auto pipe=pc_effect_pipeline_trace(d);
        add("zone=%u soft=%u prim=%u n=%u stride=%u fvf=%x vs=%x ",zone,unsigned(soft),prim,count,stride,pipe.fvf,pipe.vertex_shader);
        if(particle_texture_program||(pipe.pixel_shader&&pipe.pixel_shader==ps_95af9c))k+="ps=95af9c";
        else if(!pipe.pixel_shader)k+="ps=0";else add("ps=h%x",pipe.pixel_shader);
        k+=" tex=";
        for(std::uint32_t s=0;s<4u;++s){
            const auto t=pc_get_texture(d,s);
            if(s)k+=",";
            if(!t){k+="0";continue;}
            std::uint32_t slot=~0u;
            if(bank57&&bank57->texture_table_24){
                const auto& bytes=bank57->system;
                const auto table=pmt_records::pmt_u32(bytes,bank57->texture_table_24);
                const auto count=pmt_records::pmt_u32(bytes,8u);
                for(std::uint32_t i=0;i<count;++i)
                    if(pmt_records::pmt_u32(bytes,table+i*4u)==t){slot=i;break;}
            }
            pc_release_texture_reference(d,t);
            if(slot!=~0u)add("b57:%x",slot);else add("h%x",t);
        }
        static constexpr std::uint32_t Tss[]{1,2,3,4,5,6,26,27,28,11,24,32};
        for(std::uint32_t s=0;s<4u;++s){add(" tss%u=",s);for(unsigned i=0;i<12u;++i)add(i?",%x":"%x",pc_get_texture_stage_state(d,s,Tss[i]));}
        static constexpr std::uint32_t Samp[]{1,2,5,6,7};
        for(std::uint32_t s=0;s<4u;++s){add(" samp%u=",s);for(unsigned i=0;i<5u;++i)add(i?",%x":"%x",pc_get_sampler_state(d,s,Samp[i]));}
        static constexpr std::uint32_t Rs[]{7,14,23,15,24,25,27,19,20,171,22,28,35,140,34,36,37,38,48,60,137,29,168,
                                            156,157,154,155,166,158,159,160,52,206,207,208,145,141};
        k+=" rs=";
        for(unsigned i=0;i<sizeof Rs/sizeof Rs[0];++i)add(i?",%u:%x":"%u:%x",Rs[i],pc_get_render_state(d,Rs[i]));
        std::lock_guard<std::mutex> g(mutex);
        ++seen[k];
        if(++draws%512u!=1u)return;
        std::vector<std::pair<std::uint64_t,const std::string*>> rows;
        for(const auto& [key,n]:seen)rows.push_back({n,&key});
        std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.first>b.first;});
        if(std::FILE* f=std::fopen(path(),"w")){
            std::fprintf(f,"# particle draw states: %llu draws, %zu states\n",(unsigned long long)draws,rows.size());
            for(const auto& [n,key]:rows)std::fprintf(f,"%llu %s\n",(unsigned long long)n,key->c_str());
            std::fclose(f);
        }
    }
};
ParticleCensus& particle_census(){static ParticleCensus c;return c;}
// PcSceneServices adapter (SetFVF / SetTransform / DrawPrimitiveUP included).
struct DeviceAdapter:PcParticleDevice{
    PcSceneServices& d;std::uint32_t& dropped;
    const PcPmtResources* bank57{};std::uint32_t ps_95af9c{};   // census and typed particles
    bool typed{};   // typed_particles: the draws go to the typed recorder (the state calls still reach the device)
    bool particle_texture_program{};
    std::shared_ptr<const typed_particles::TextureLookup> textures;   // this display's bank 0x57 publication
    DeviceAdapter(PcSceneServices& dd,std::uint32_t& n):d(dd),dropped(n){}
    std::uint32_t get_render_state(std::uint32_t s)override{return pc_get_render_state(d,s);}
    void set_render_state(std::uint32_t s,std::uint32_t v)override{pc_set_render_state(d,s,v);}
    std::uint32_t get_texture(std::uint32_t s)override{return pc_get_texture(d,s);}
    void set_texture(std::uint32_t s,std::uint32_t t)override{pc_set_texture(d,s,t);}
    std::uint32_t get_texture_stage_state(std::uint32_t s,std::uint32_t t)override{return pc_get_texture_stage_state(d,s,t);}
    void set_texture_stage_state(std::uint32_t s,std::uint32_t t,std::uint32_t v)override{pc_set_texture_stage_state(d,s,t,v);}
    std::uint32_t get_sampler_state(std::uint32_t s,std::uint32_t t)override{return pc_get_sampler_state(d,s,t);}
    void set_sampler_state(std::uint32_t s,std::uint32_t t,std::uint32_t v)override{pc_set_sampler_state(d,s,t,v);}
    void set_transform(std::uint32_t s,const float* m)override{pc_set_effect_transform(d,s,m);}
    void draw_primitive_up(std::uint32_t t,std::uint32_t n,const std::uint8_t* v,std::uint32_t stride)override{
        if(typed)typed_particles::recorder().draw(d,textures,ps_95af9c,g_pc_soft_particles,t,n,v,stride,particle_texture_program);
        else if constexpr(!render::typed::native_renderer_required)d.draw_primitive_up(t,n,v,stride);
        if(ParticleCensus::path()){
            const unsigned zone=g_pc_gpu_zone;const bool soft=g_pc_soft_particles;
            auto* dev=&d;const auto* bank=bank57;const auto ps=ps_95af9c;
            const bool program=particle_texture_program;
            auto read=[dev,bank,ps,zone,soft,t,n,stride,program]{particle_census().record(*dev,bank,ps,zone,soft,t,n,stride,program);};
            if(render_worker_running()&&!render_worker_thread())render_worker_submit(read);else read();
        }
    }
    void set_fvf(std::uint32_t f)override{pc_set_effect_fvf(d,f);}
    void set_vertex_shader(std::uint32_t v)override{pc_set_effect_vertex_shader(d,v);}
    void set_pixel_shader(std::uint32_t v)override{particle_texture_program=false;pc_set_effect_pixel_shader(d,v);}
    void set_particle_texture_program(std::uint32_t shader)override{
        if constexpr(render::typed::native_renderer_required){particle_texture_program=true;pc_set_effect_pixel_shader(d,0u);}
        else set_pixel_shader(shader);
    }
    void release(std::uint32_t o)override{pc_release_texture_reference(d,o);}
};
}
bool native_race_effects_invoke(NativeRuntimeContext& c,std::uint32_t callback,driving::PcMatrixStack& matrices){
    auto& s=c.race_effects;
    const bool scene=callback==0x4afbb0u||callback==0x4afdc0u||callback==0x4afc70u;
    const bool particles=callback==0x41bbf0u||callback==0x41bc60u;
    if(!scene&&!particles)return false;
    if(scene&&s.scene_fault_pc)return true;
    if(particles&&!s.particles_fault.empty())return true;
    PcRaceMemory& m=s.memory;
    try{
        map_memory(c,m,particles);
        // Port: the stutter log times each service of these callbacks ("ev2003:<pc>"; a 134 ms
        // particle-control frame on the Switch, 11-02).
        const bool timed=outrun::runtime::frame_profile_hitches();
        PcRaceContext ctx{m,matrices,[&](const PcRaceCall& k)->std::uint32_t{
            const std::uint64_t t0=timed?OR2_PROFILE_TICK():0u;
            struct Timed{bool on;std::uint32_t pc;std::uint64_t t0;~Timed(){if(on)outrun::runtime::hitch_frame().add(
                outrun::runtime::profile_key(outrun::runtime::ProfileEvent,2003u,pc),OR2_PROFILE_TICK()-t0);}}timing{timed,k.pc,t0};
            if(k.pc==0x424940u){   // race SE queue 9563E8 gated by event 383 (41F5F0 backfire sound 0x51)
                auto& w=c.race.car_world;
                driving::PcSoundQueue q{driving::Bytes(w.sound_entries_9563e8.data(),w.sound_entries_9563e8.size()),
                    driving::Bytes(w.sound_state.data(),w.sound_state.size()),std::uint8_t(c.event_state.slots[383].flags)};
                driving::pc_enqueue_sound(q,k.args[0]);return 0;}
            std::uint32_t eax;if(sprite_pool(c,m,k,eax))return eax;
            if(texture_level_desc(s,m,k))return 0;return fallback(c,s,m,ctx,k);},nullptr};
        switch(callback){
        case 0x4afbb0u:scene_effects_init_4afbb0(ctx,PcSceneEffectsState::WorkBase);++s.scene_inits;break;
        case 0x4afdc0u:scene_effects_control_4afdc0(ctx,PcSceneEffectsState::WorkBase);++s.scene_controls;
            break;
        case 0x4afc70u:scene_effects_destroy_4afc70(m,PcSceneEffectsState::WorkBase);++s.scene_destroys;break;
        case 0x41bbf0u:{PcParticleContext p{ctx,c.event_function36.pc_crt_random_state};particles_init_41bbf0(p);++s.particle_inits;break;}
        default:{PcParticleContext p{ctx,c.event_function36.pc_crt_random_state};
            p.arcade_start_locked=(c.mode_state.current==13u||(c.mode_state.current==16u&&c.game_mode.start_countdown>0))&&
                enhancements::rendering_arcade_models()&&!OR2_ENV_ON("OR2_ARCADE_LEGACY_START_SMOKE");
            particles_control_41bc60(p);++s.particle_controls;break;}
        }
    }catch(const std::exception& e){OR2_PORT_FAULT();
        const std::uint32_t pc=fault_pc(e);
        if(scene){s.scene_fault_pc=pc?pc:callback;s.scene_fault=e.what();}
        else{s.particles_fault_pc=pc?pc:callback;s.particles_fault=e.what();}
        dev_log("race effects fault cb=%x pc=%x: %s",callback,pc,e.what());
    }
    return true;
}
bool native_race_effects_smoke_4208a0(NativeRuntimeContext& c,driving::PcMatrixStack& matrices,std::uint32_t count,
                                      std::uint32_t x,std::uint32_t y,std::uint32_t z,std::uint32_t colour){
    auto& s=c.race_effects;
    if(!s.particles_fault.empty())return false;
    PcRaceMemory& m=s.memory;
    try{
        map_memory(c,m,true);
        PcRaceContext ctx{m,matrices,[&](const PcRaceCall& k)->std::uint32_t{return fallback(c,s,m,ctx,k);},nullptr};
        PcParticleContext p{ctx,c.event_function36.pc_crt_random_state};
        particles_smoke_emit_4208a0(p,count,x,y,z,colour);++s.smoke_emits;
    }catch(const std::exception& e){OR2_PORT_FAULT();
        const std::uint32_t pc=fault_pc(e);
        s.particles_fault_pc=pc?pc:0x4208a0u;s.particles_fault=std::string("4208A0: ")+e.what();
        return false;
    }
    return true;
}
bool native_race_effects_tire_reset(NativeRuntimeContext& c,driving::PcMatrixStack& matrices,std::uint32_t pc_entry){
    auto& s=c.race_effects;
    if(!s.particles_fault.empty())return false;
    PcRaceMemory& m=s.memory;
    try{
        map_memory(c,m,true);
        PcRaceContext ctx{m,matrices,[&](const PcRaceCall& k)->std::uint32_t{return fallback(c,s,m,ctx,k);},nullptr};
        PcParticleContext p{ctx,c.event_function36.pc_crt_random_state};
        if(pc_entry==0x41c420u)particles_tire_smoke_41c420(p);else particles_tire_marks_41fb10(p);
    }catch(const std::exception& e){OR2_PORT_FAULT();
        const std::uint32_t pc=fault_pc(e);
        s.particles_fault_pc=pc?pc:pc_entry;s.particles_fault=std::string(pc_entry==0x41c420u?"41C420: ":"41FB10: ")+e.what();
        return false;
    }
    return true;
}
bool native_race_effects_flare_420560(NativeRuntimeContext& c,driving::PcMatrixStack& matrices){
    auto& s=c.race_effects;
    if(!s.particles_fault.empty())return false;
    PcRaceMemory& m=s.memory;
    try{
        map_memory(c,m,true);
        PcRaceContext ctx{m,matrices,[&](const PcRaceCall& k)->std::uint32_t{return fallback(c,s,m,ctx,k);},nullptr};
        PcParticleContext p{ctx,c.event_function36.pc_crt_random_state};
        particles_flare_420560(p);++s.flare_emits;
    }catch(const std::exception& e){OR2_PORT_FAULT();
        const std::uint32_t pc=fault_pc(e);
        s.particles_fault_pc=pc?pc:0x420560u;s.particles_fault=std::string("420560: ")+e.what();
        return false;
    }
    return true;
}
bool native_race_effects_display(NativeRuntimeContext& c,std::uint32_t callback,PcSceneRenderer& r){
    if(callback!=0x41bd10u)return false;
    OR2_PERF_ZONE("particles display 41bd10");   // sizing a core-2 move (development zone)
    auto& s=c.race_effects;
    if(!s.particles_fault.empty())return true;
    PcRaceMemory& m=s.memory;
    try{
        map_memory(c,m,true);
        auto& g=r.globals();
        if(render_worker_running()){   // Port (render_worker.hpp): the main thread's mirror, no fence
            auto& mirror=render_worker_view_mirror();
            if(!mirror.valid){for(std::uint32_t k=0;k<0x240u;k+=4)mirror.words[k/4u]=g.w(0x95d860u+k);mirror.valid=true;}
            std::memcpy(s.render_95d860.data(),mirror.words.data(),0x240);
        }else for(std::uint32_t k=0;k<0x240u;k+=4)put32(s.render_95d860.data()+k,g.w(0x95d860u+k));
        m.map(0x95d860u,s.render_95d860.data(),s.render_95d860.size());
        put32(s.screen_740c8c.data(),0x44200000u);put32(s.screen_740c8c.data()+4,0x43f00000u);
        m.map_const(0x740c8cu,s.screen_740c8c.data(),8);
        const auto compatibility_shader=r.pixel_shader_95af9c();
        m.put32(0x95af9cu,compatibility_shader);                   // bootstrap 41784F: CreatePixelShader(623830)
        PcRaceService service=[&s,&r,&g](const PcRaceCall& k)->std::uint32_t{
            if(k.pc==PcParticleRenderGlobal){   // a worker command when the render worker runs
                const auto address=k.args[0],value=k.args[1];auto* globals=&g;
                render_worker_submit([globals,address,value]{globals->w(address)=value;});return 0;}
            if(k.pc==0x409df0u){                                  // 409DF0(slot) -> 410F90(current, slot)
                std::array<float,16> m{};const auto top=r.matrices().current();for(unsigned q=0;q<16;++q)m[q]=top.f32(q*4);
                render_set_matrix_410f90(r.flush_context(),m,k.args[0]);return 0;}
            if(k.pc==0x408880u){render_reset_states_408880(r.flush_context(),r.frame().layer_7d25f0);return 0;}
            if(k.pc==0x411060u){                                  // current matrix into 95D9E0, then 411060
                std::array<float,16> m{};const auto top=r.matrices().current();for(unsigned q=0;q<16;++q)m[q]=top.f32(q*4);
                render_set_matrix_410f90(r.flush_context(),m,6);return 0;}
            return unported_service(s)(k);
        };
        PcRaceContext ctx{m,r.matrices(),service,nullptr};
        DeviceAdapter device(r.device(),s.display_dropped);
        device.ps_95af9c=compatibility_shader;
        if(ParticleCensus::path())device.bank57=s.bank?s.bank(0x57):nullptr;
        // Typed particles (pc_typed_particles.hpp): requested and a typed backend published; one pass per display.
        device.typed=typed_particles::requested()&&render::typed::backend().frame.load(std::memory_order_acquire);
        std::shared_ptr<const typed_particles::TextureLookup> textures;
        if(device.typed){
            // Bank 0x57's typed textures: the scene's current publication (its asset lease held by this display's
            // draws), the device handle's slot in the bank's table. Every DDS slot was requested at particle init.
            auto* pmt=s.bank?s.bank(0x57):nullptr;
            // Every DDS slot of the bank, asked once per loaded bank (the scene publishes them with its next cold
            // preparation; until then the textured draws are refused and counted).
            static const PcPmtResources* requested=nullptr;
            if(pmt&&pmt!=requested&&pmt->texture_table_24){
                const auto count=pmt->view().u32(8);std::vector<std::uint32_t> slots(count);
                for(std::uint32_t i=0;i<count;++i)slots[i]=i;
                r.request_typed_model_textures(0x57,{slots.data(),slots.size()});requested=pmt;
            }
            const auto bank=r.typed_model_bank(0x57);
            if(bank.asset&&pmt&&pmt->texture_table_24){
                const auto view=pmt->view();const std::uint32_t table=view.u32(pmt->texture_table_24),n=view.u32(8);
                std::vector<std::uint32_t> handles(n);
                for(std::uint32_t i=0;i<n;++i)handles[i]=pc_texture_redirect(view.u32(table+i*4u));
                textures=std::make_shared<const typed_particles::TextureLookup>(
                    [asset=bank.asset,handles=std::move(handles)](std::uint32_t device_texture){
                        for(std::uint32_t i=0;i<handles.size();++i)if(handles[i]==device_texture)return asset->texture(i);
                        return render::typed::TextureHandle{};});
            }else   // no typed bank publication (no OR2_TYPED_MODELS): the backend's import of the loader's texture
                textures=std::make_shared<const typed_particles::TextureLookup>([](std::uint32_t h){return typed_2d::textures().find(h);});
        }
        device.textures=textures;
        PcParticleContext p{ctx,c.event_function36.pc_crt_random_state,&device,&r.device()};
        particles_display_41bd10(p);++s.particle_displays;
        if(device.typed){
            auto& flush=r.flush_context();
            typed_particles::recorder().finish(flush,r.device());
        }
    }catch(const std::exception& e){OR2_PORT_FAULT();
        const std::uint32_t pc=fault_pc(e);
        s.particles_fault_pc=pc?pc:callback;s.particles_fault=std::string("display: ")+e.what();
    }
    return true;
}
bool native_race_effects_setter(NativeRuntimeContext& c,const PcRaceCall& k,std::uint32_t& eax){
    PcRaceMemory& m=c.race_effects.memory;map_memory(c,m,false);
    return scene_effects_setter(m,k,eax);
}
}
