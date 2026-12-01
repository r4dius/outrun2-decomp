#include "platform/pc_static_material_control.hpp"
#include "platform/pc_render_cpu_cache.hpp"
#include "system/runtime_attribution.hpp"
#include "system/perf.hpp"
#include "support/static_material_scene_inputs.hpp"
#include <zlib.h>

#include "platform/pc_surface_batch_runtime.hpp"
#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/retail_asset_store.hpp"
#include "platform/pc_vertex_constant_usage.hpp"
#include "platform/structural_cpu_trials.hpp"
#include "enhancements/tweaks.hpp"
#include "system/exe_image.hpp"
#include "driving/pc_d3dx.hpp"
#include <atomic>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <string>

#include <new>
#if defined(_MSC_VER)
#include <malloc.h>
#endif
namespace allocation_probe {
thread_local bool forbidden{},expected_mode{};
struct Scope {bool previous;explicit Scope(bool on):previous(forbidden){forbidden=on;}~Scope(){forbidden=previous;}};
std::uint64_t unexpected_rejections{},expected_rejections{};
void check(){if(forbidden){++(expected_mode?expected_rejections:unexpected_rejections);throw std::bad_alloc();}}
}
void* operator new(std::size_t n){allocation_probe::check();if(auto p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete(void* p)noexcept{std::free(p);}void operator delete[](void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}void operator delete[](void* p,std::size_t)noexcept{std::free(p);}
void* operator new(std::size_t n,std::align_val_t a){allocation_probe::check();void* p=nullptr;
#if defined(_MSC_VER)
    p=_aligned_malloc(n?n:1,std::size_t(a));
#else
    if(posix_memalign(&p,std::size_t(a),n?n:1))p=nullptr;
#endif
    if(p)return p;throw std::bad_alloc();}
void* operator new[](std::size_t n,std::align_val_t a){return ::operator new(n,a);}
void aligned_release(void* p)noexcept{
#if defined(_MSC_VER)
    _aligned_free(p);
#else
    std::free(p);
#endif
}
void operator delete(void* p,std::align_val_t)noexcept{aligned_release(p);}void operator delete[](void* p,std::align_val_t)noexcept{aligned_release(p);}
void operator delete(void* p,std::size_t,std::align_val_t)noexcept{aligned_release(p);}void operator delete[](void* p,std::size_t,std::align_val_t)noexcept{aligned_release(p);}
using namespace outrun;
using namespace outrun::platform;
using namespace outrun::platform::pmt_records;

std::uint64_t checks{};
void check(bool result,const char* message){++checks;if(!result)throw std::runtime_error(message);}
struct Cpu {
    std::vector<std::vector<unsigned>> words;
    std::array<float,4> stack{};
    bool cube{},combiner{};
    std::array<unsigned,6> saved{},auxiliary{};
};
Cpu cpu(PcRenderGlobals& g){
    Cpu result;result.auxiliary={g.sky_exposure,g.sampler_filters_dirty,g.authored_sampler_mask,g.pixel_variant,
        unsigned(g.pixel_program_exposure),unsigned(g.pixel_program_exposure_known)};
    g.materialize_pixel_block();for(const auto& range:g.ranges)result.words.push_back(range.words);
    result.stack=g.stack_410dd0;result.cube=g.arcade_cube_sampler_active;
    result.combiner=g.arcade_combiner_constants;result.saved=g.arcade_cube_sampler_saved;return result;
}
bool same(const Cpu& a,const Cpu& b){return a.words==b.words&&!std::memcmp(a.stack.data(),b.stack.data(),16)&&
    a.cube==b.cube&&a.combiner==b.combiner&&a.saved==b.saved&&a.auxiliary==b.auxiliary;}
bool same(const PcSurfaceDeviceSnapshot& a,const PcSurfaceDeviceSnapshot& b){return a.material==b.material&&
    a.vertex_shader==b.vertex_shader&&a.declaration==b.declaration&&a.indices==b.indices&&
    !std::memcmp(a.constants.data(),b.constants.data(),sizeof a.constants)&&
    !std::memcmp(a.streams.data(),b.streams.data(),sizeof a.streams);}
struct Draw {
    std::array<unsigned,6> args{};PcSurfaceDeviceSnapshot device;Cpu cpu;
    std::vector<unsigned> vertex_program,pixel_program;
    std::uint64_t vertex_outputs{};
};
struct Device:PcSoftD3D9Device {
    unsigned fail_at{},attempts{},input_injection{},injected{};
    unsigned declaration_fetches{};
    bool guard_material{};std::uint64_t guarded_direct{};
    std::vector<unsigned> injectable_indices;
    std::uint64_t guard_start{};
    void set_indices(unsigned value)override{
        PcSoftD3D9Device::set_indices(value);
        if(!recording||!globals)return;
        auto& g=*globals;auto& px=g.pixel();const auto& mc=g.material();
        const PcStaticMaterialContext c{g_render_cpu_layers_fast,g.arcade_combiner_constants,g.arcade_cube_sampler_active,false,
            (mc.material_flags>>19)&15u,px.mode,0,px.dirty,(g.sampler_filters_dirty|g.authored_sampler_mask)&~7u,
            px.texture[0].bound>1u||px.texture[1].bound>1u||px.texture[2].bound>1u,false,false};
        if(input_injection&&!injected&&pc_static_material_context_refusal(c)==PcStaticMaterialRefusal::Ready&&
           std::find(injectable_indices.begin(),injectable_indices.end(),value)!=injectable_indices.end()){
            if(input_injection==1)px.dirty=0x12345u;else if(input_injection==2)px.texture[0].bound=9u;else{
                px.applied_mode=input_injection==3?5u:~0u;px.dirty=input_injection==3?0u:1u;
            }++injected;
        }
        // Arm only the real setter-to-DIP material interval. The oracle itself
        // allocates snapshots, so it is deliberately outside this interval.
        if(value&&guard_material){guard_start=pc_static_material_stats().direct_calls;allocation_probe::forbidden=true;}
    }
    PcRenderGlobals* globals{};std::vector<Draw> draws;bool recording{},cpu_per_draw{true};
    Device():PcSoftD3D9Device(16,16){count_only=true;}
    unsigned get_declaration(unsigned handle,PcVertexElement* out)override{
        if(recording)++declaration_fetches;
        return PcSoftD3D9Device::get_declaration(handle,out);
    }
    unsigned draw_indexed_primitive(unsigned type,std::int32_t base,unsigned min,unsigned vertices,unsigned start,unsigned count)override{
        if(!recording)return 0;
        if(allocation_probe::forbidden){guarded_direct+=pc_static_material_stats().direct_calls-guard_start;allocation_probe::forbidden=false;}
        if(fail_at&&++attempts==fail_at)throw std::runtime_error("Controlled original DIP failure");
        Draw draw;draw.args={type,unsigned(base),min,vertices,start,count};draw.device.capture(*this);
        const auto* vs=object(vertex_shader);const auto* ps=object(pixel_shader);
        if(vs)draw.vertex_program=pc_shader_program_tokens(vs->program);
        if(ps)draw.pixel_program=pc_shader_program_tokens(ps->program);
        check(globals,"Missing CPU snapshot owner");if(cpu_per_draw)draw.cpu=::cpu(*globals);
        const auto* ib=object(indices);check(ib,"Original IB unavailable");
        check(type==5u,"Fixture expects original triangle strips");
        check((std::uint64_t(start)+count+2u)*2u<=ib->bytes.size(),"Original strip span unavailable");
        std::uint64_t hash=0xcbf29ce484222325ull;
        for(unsigned k=0;k<count+2u;++k){std::uint16_t index;
            std::memcpy(&index,ib->bytes.data()+std::size_t(start+k)*2u,2u);
            Vertex vertex{};check(shade_vertex(index,base,vertex),"Original vertex input unavailable");
            const auto* bytes=reinterpret_cast<const std::uint8_t*>(&vertex);
            for(unsigned n=0;n<sizeof vertex;++n)hash=(hash^bytes[n])*0x100000001b3ull;
        }
        draw.vertex_outputs=hash;draws.push_back(std::move(draw));return 0;
    }
};

struct QueueInput {unsigned id{},tag{};PcRenderQueue queue;std::vector<unsigned> order,missing;
    std::array<unsigned,32> camera{};std::array<unsigned,12> passes{};std::array<unsigned,11> states{};};
std::vector<QueueInput> inputs(const char* path,unsigned palette){
    auto* file=std::fopen(path,"rb");check(file,"Full captured queue missing");unsigned n;
    check(std::fread(&n,4,1,file)==1&&n==15,"Full queue flush count changed");std::vector<QueueInput> result(n);
    for(auto& input:result){unsigned h[5];check(std::fread(h,sizeof h,1,file)==1,"Queue header truncated");input.id=h[0];input.tag=h[1];
        check(std::fread(input.passes.data(),48,1,file)==1&&std::fread(input.camera.data(),128,1,file)==1&&std::fread(input.states.data(),44,1,file)==1,"Queue context truncated");
        auto& q=input.queue;q.count=q.capacity=h[2];q.matrix_count=q.matrix_capacity=h[3];q.entries.resize(h[2]);q.matrices.resize(h[3]);
        check(std::fread(q.entries.data(),60,h[2],file)==h[2]&&std::fread(q.matrices.data(),64,h[3],file)==h[3],"Full queue body truncated");
        input.missing.resize(h[4]);check(std::fread(input.missing.data(),4,h[4],file)==h[4],"Palette annotation truncated");
        // Foreign missing palette words are explicit finite test inputs, never
        // described as recovered capture data. All captured base worlds stay exact.
        for(auto slot:input.missing){check(slot<q.matrices.size(),"Controlled palette slot outside queue");
            std::array<float,16> m{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
            if(palette==1){m[0]=-.75f;m[5]=1.25f;m[10]=.5f;m[12]=27.125f;m[13]=-3.75f;}
            if(palette==2){m[0]=.125f;m[5]=-2.f;m[10]=3.75f;m[12]=-173.25f;m[14]=91.875f;}
            std::memcpy(q.matrices[slot].data(),m.data(),64);
        }
        input.order.resize(q.count);std::iota(input.order.begin(),input.order.end(),0u);
    }check(std::fgetc(file)==EOF,"Unexpected queue trailing data");std::fclose(file);return result;
}
struct Outcome {Cpu cpu;PcSurfaceDeviceSnapshot device;std::vector<Draw> draws;std::vector<std::vector<unsigned char>> systems;
    std::vector<std::vector<std::array<unsigned,15>>> entries;std::vector<std::vector<std::array<unsigned char,64>>> matrices;
    PcStaticMaterialStats counts;unsigned injected{};std::uint64_t callbacks{},guarded{};std::string error;};
enum class Mutation {None,Palette1,Palette2,LiveAnimation,Lighting,Alternative,ProviderFailure,DipFailure,SourceChange,RuntimeObserver,UnknownSampler,LayerFast,Mirrored,PreparationOOM,AppliedMode,AppliedUnknown,UnknownDirty,UnknownTexture,UnknownProvider};
Outcome run(const char* root,const char* path,bool enabled,Mutation mutation){
    enhancements::set_tweak(enhancements::Tweak::ArcadeModels,false);enhancements::set_tweak(enhancements::Tweak::XboxLighting,true);
    enhancements::set_tweak(enhancements::Tweak::SkyGlow,true);enhancements::set_tweak_anisotropy(0);
    g_static_material_control=false;g_surface_batches=false;g_prepared_original_recipes=false;g_object_constants_lazy=false;
    g_render_cpu_fast=g_render_prepared_fast=g_render_cpu_shape_fast=true;g_render_cpu_layers_fast=false;g_render_cpu_program_fast=false;
    g_ordered_material_programs=g_ordered_material_validate=false;runtime_attribution_set(false);pc_perf_enabled().store(false);allocation_probe::forbidden=false;
    auto queues=inputs(path,mutation==Mutation::Palette1?1:mutation==Mutation::Palette2?2:0);
    RetailAssetStore store;std::string error;check(retail_asset_store_open(store,root,&error),"Owned root unavailable");
    Device device;PcSceneRenderer scene(device);auto& c=scene.flush_context();auto& g=scene.globals();device.globals=&g;
    for(const auto& input:scene_capture::banks){std::vector<unsigned char> bytes;
        check(retail_asset_read_relative_inflated(store,input.path,bytes,128u<<20,&error),"Owned bank read failed");
        check(crc32(0u,bytes.data(),unsigned(bytes.size()))==input.crc,"Actual resolved source differs from captured bank CRC");
        check(scene.load_bank(input.id,std::move(bytes),error),"Actual bank load failed");}
    auto* target=scene.bank_resources(219);check(target,"Target bank unavailable");
    std::uint64_t callbacks=0;c.colour_alt=[&](unsigned,unsigned key,unsigned,unsigned& alt){++callbacks;
        if(mutation==Mutation::ProviderFailure&&device.recording&&callbacks==100)throw std::runtime_error("Controlled provider prefix failure");
        alt=mutation==Mutation::Alternative?key:~0u;return mutation==Mutation::Alternative;};
    g.w(0x740c9c)=1;auto& tf=g.transform();tf.light_enabled[0]=1;tf.light[0].type=3;
    tf.light[0].direction[0]=render_state::bits(-.5416927f);tf.light[0].direction[1]=render_state::bits(-.6427743f);tf.light[0].direction[2]=render_state::bits(.5416736f);
    g.animation_values={.125f,1.375f,2.625f,3.875f};for(unsigned k=0;k<4;++k)g.animation().table[16+2*k]={0,1,k};
    auto context=[&](const QueueInput& input){c.queue_tag=input.tag;driving::PcMatrix16 v,p;std::memcpy(v.data(),input.camera.data(),64);std::memcpy(p.data(),input.camera.data()+16,64);
        render_set_matrix_410f90(c,v,0);render_set_matrix_410f90(c,p,1);
        std::memcpy(&g.pass(0),input.passes.data(),24);std::memcpy(&g.pass(1),input.passes.data()+6,24);
        device.set_render_state(d3d9::RS_ZENABLE,input.states[0]);device.set_render_state(d3d9::RS_ZFUNC,input.states[2]);device.set_render_state(d3d9::RS_CULLMODE,input.states[7]);};
    for(auto& input:queues){context(input);auto warm=input.queue;render_queue_flush_405890(c,warm,input.order);}
    const auto before=pc_static_material_stats();
    std::unique_ptr<PcStaticMaterialBank> owner;PcStaticMaterialScratch scratch;
    for(unsigned index=0;index<6;++index){const auto object=pmt<PmtObject>(target->system,24+60*index);
        for(const auto& primitive:target->prepared_objects[index].primitives){bool any=false,eligible=true;
            for(const auto& pass:primitive.draws)for(const auto& draw:pass){any=true;const auto mat=pmt<PmtMaterial>(target->system,draw.material_offset);
                eligible&=((mat.flags>>19)&15u)==0&&!(mat.layer[0].flags&0xafu)&&mat.layer[0].texture!=~0u&&mat.layer[1].texture==~0u&&mat.layer[2].texture==~0u&&pc_shader_data_u32(0x61e750+((mat.layer[0].flags>>21)&31u)*4u)==4u;
            }
            if(any&&eligible)device.injectable_indices.push_back(pmt_u32(target->system,object.index_buffers+primitive.primitive.group*4u));
        }
    }
    if(enabled){
        if(mutation==Mutation::PreparationOOM){allocation_probe::expected_mode=true;{allocation_probe::Scope fail(true);owner=pc_prepare_static_material_bank(219,*target);}allocation_probe::expected_mode=false;check(!owner,"Optional OOM did not decline");}
        else {owner=pc_prepare_static_material_bank(219,*target);check(owner&&!owner->programs.empty(),"Private source-class preparation failed");}
        target->static_material_control=owner.get();c.static_material_control=owner?&scratch:nullptr;
    }
    if(mutation==Mutation::SourceChange){const auto object=pmt<PmtObject>(target->system,24);target->system[object.materials+4]^=1;}
    if(mutation==Mutation::RuntimeObserver)runtime_attribution_set(true);
    if(mutation==Mutation::UnknownProvider)c.material_programs_safe=false;
    if(mutation==Mutation::LayerFast)g_render_cpu_layers_fast=true;
    if(mutation==Mutation::Lighting){tf.light[0].direction[0]=render_state::bits(.1725f);tf.light[0].diffuse[1]=render_state::bits(.42f);tf.ambient[0]=render_state::bits(.1f);}
    if(mutation==Mutation::LiveAnimation)g.animation_values={3.0625f,2.3125f,1.5625f,.8125f};
    if(mutation==Mutation::DipFailure)device.fail_at=800;
    if(mutation==Mutation::Mirrored)for(auto& input:queues)for(auto& e:input.queue.entries)e[13]|=1u;
    if(mutation==Mutation::UnknownDirty)device.input_injection=1;
    if(mutation==Mutation::UnknownTexture)device.input_injection=2;
    if(mutation==Mutation::AppliedMode)device.input_injection=3;
    if(mutation==Mutation::AppliedUnknown)device.input_injection=4;
    callbacks=0;device.recording=true;device.guard_material=mutation==Mutation::None;g_static_material_control=enabled;Outcome out;
    try{for(auto& input:queues){context(input);
            if(mutation==Mutation::UnknownSampler)g.authored_sampler_mask|=0x80000000u;
            render_queue_flush_405890(c,input.queue,input.order);
        }}catch(const std::exception& e){allocation_probe::forbidden=false;out.error=e.what();}
    allocation_probe::forbidden=false;device.recording=false;runtime_attribution_set(false);c.static_material_control=nullptr;
    const auto after=pc_static_material_stats();
#define DELTA(f) out.counts.f=after.f-before.f
    DELTA(preparations);DELTA(prepared_banks);DELTA(prepared_programs);DELTA(preparation_failures);DELTA(source_checks);DELTA(source_bytes);DELTA(source_fallbacks);DELTA(dispatches);DELTA(guards);DELTA(direct_calls);DELTA(empty_guards);DELTA(empty_cleanups);
#undef DELTA
    for(unsigned i=0;i<after.refusals.size();++i)out.counts.refusals[i]=after.refusals[i]-before.refusals[i];
    out.callbacks=callbacks;out.guarded=device.guarded_direct;out.injected=device.injected;out.cpu=::cpu(g);out.device.capture(device);out.draws=std::move(device.draws);
    for(const auto& bank:scene_capture::banks)out.systems.push_back(scene.bank_resources(bank.id)->system);
    for(const auto& input:queues){out.entries.push_back(input.queue.entries);out.matrices.push_back(input.queue.matrices);}
    pc_static_material_clear_links(*target);g_static_material_control=false;return out;
}
int main(int argc,char** argv){try{
    check(argc==3,"Fixture needs owned root and full captured queue");check(exe_image_autoload(),"Owned executable data unavailable");driving::pc_d3dx_select_cpu_profile(driving::PcD3dxCpuProfile::ReferenceSse);
    const std::array<std::pair<const char*,Mutation>,19> cases{{{"ordinary",Mutation::None},{"foreign_palette1",Mutation::Palette1},{"foreign_palette2",Mutation::Palette2},
        {"live_animation",Mutation::LiveAnimation},{"live_lighting",Mutation::Lighting},{"positive_alternative",Mutation::Alternative},{"provider_prefix",Mutation::ProviderFailure},
        {"DIP_prefix",Mutation::DipFailure},{"source_mutation",Mutation::SourceChange},{"observer",Mutation::RuntimeObserver},{"unknown_sampler",Mutation::UnknownSampler},
        {"layers_fast",Mutation::LayerFast},{"mirrored",Mutation::Mirrored},{"optional_OOM",Mutation::PreparationOOM},{"inherited_applied_mode",Mutation::AppliedMode},
        {"unknown_applied_mode",Mutation::AppliedUnknown},{"unknown_dirty",Mutation::UnknownDirty},{"unknown_texture",Mutation::UnknownTexture},{"unknown_provider",Mutation::UnknownProvider}}};
    for(const auto& [name,mutation]:cases){std::fprintf(stderr,"CASE %s\n",name);const auto a=run(argv[1],argv[2],false,mutation),b=run(argv[1],argv[2],true,mutation);
        check(a.error==b.error,"Exception prefix changed");check(a.callbacks==b.callbacks,"Live callback count/order changed");check(a.systems==b.systems,"Loaded source changed");
        check(a.entries==b.entries&&a.matrices==b.matrices,"Output queues/matrices changed");check(same(a.cpu,b.cpu)&&same(a.device,b.device),"Final CPU/device changed");check(a.draws.size()==b.draws.size(),"DIP count changed");
        for(unsigned i=0;i<a.draws.size();++i){const auto& x=a.draws[i];const auto& y=b.draws[i];
            check(x.args==y.args&&same(x.device,y.device)&&same(x.cpu,y.cpu),"Per-DIP arguments/state/CPU changed");check(x.vertex_program==y.vertex_program&&x.pixel_program==y.pixel_program&&x.vertex_outputs==y.vertex_outputs,"Actual original shader output changed");}
        check(!a.counts.preparations&&!a.counts.dispatches&&!a.counts.source_checks,"Off entered optional work");
        if(mutation==Mutation::None){check(a.error.empty()&&a.draws.size()==1483,"Full source scene did not complete");
            for(unsigned i=0;i<a.draws.size();++i){const auto& d=a.draws[i].args;const auto& e=scene_capture::draws[i];check(d[0]==e[0]&&d[1]==e[1]&&d[4]==e[2]&&d[5]==e[3],"Full captured relative DIP order differs");}
            check(b.counts.direct_calls>1000&&b.counts.source_checks==1&&b.counts.source_bytes==15816,"Wide source class did not become actual direct execution");check(b.guarded>0,"No direct material interval was allocation guarded");
        }
        if(mutation==Mutation::UnknownDirty||mutation==Mutation::UnknownTexture||mutation==Mutation::AppliedMode||mutation==Mutation::AppliedUnknown)
            check(a.injected==1&&b.injected==1,"Actual setter-boundary input was not injected identically");
        if(mutation==Mutation::UnknownDirty||mutation==Mutation::UnknownTexture)check(b.counts.refusals[std::size_t(mutation==Mutation::UnknownDirty?PcStaticMaterialRefusal::UnknownDirty:PcStaticMaterialRefusal::UnknownTextureState)]>0,"Unknown live input did not exercise its refusal");
        if(mutation==Mutation::SourceChange||mutation==Mutation::RuntimeObserver||mutation==Mutation::LayerFast||mutation==Mutation::Mirrored||mutation==Mutation::PreparationOOM||mutation==Mutation::UnknownProvider||mutation==Mutation::UnknownSampler)
            check(!b.counts.direct_calls,"Unsupported state was admitted");
        std::printf("CASE name=%s draws=%zu direct=%llu dispatches=%llu guards=%llu source_checks=%llu source_bytes=%llu callbacks=%llu guarded=%llu error=%u\n",name,a.draws.size(),b.counts.direct_calls,b.counts.dispatches,b.counts.guards,b.counts.source_checks,b.counts.source_bytes,b.callbacks,b.guarded,unsigned(!b.error.empty()));
    }
    check(!allocation_probe::unexpected_rejections,"Steady allocation detected");check(allocation_probe::expected_rejections==1,"Actual optional OOM missing");
    std::printf("Full source material control: cases=%zu checks=%llu allocations=0 expected_OOM=%llu\n",cases.size(),checks,allocation_probe::expected_rejections);return 0;
}catch(const std::exception& e){allocation_probe::forbidden=false;std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
