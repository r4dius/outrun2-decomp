#include "platform/pc_static_material_control.hpp"
#include "platform/pc_render_cpu_cache.hpp"
#include "system/runtime_attribution.hpp"
#include "system/perf.hpp"
#include "support/static_material_control_order.hpp"
#include "support/static_material_control_narrow_order.hpp"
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
            (mc.material_flags>>19)&15u,px.mode,px.applied_mode,px.dirty,(g.sampler_filters_dirty|g.authored_sampler_mask)&~7u,
            px.texture[0].bound>1u||px.texture[1].bound>1u||px.texture[2].bound>1u,false,false};
        if(input_injection&&!injected&&pc_static_material_context_refusal(c)==PcStaticMaterialRefusal::Ready&&
           std::find(injectable_indices.begin(),injectable_indices.end(),value)!=injectable_indices.end()){
            if(input_injection==1)px.dirty=0x12345u;else px.texture[0].bound=9u;++injected;
        }
        // Arm only the real setter-to-DIP material interval. The oracle itself
        // allocates snapshots, so it is deliberately outside this interval.
        if(guard_material){guard_start=pc_static_material_stats().direct_calls;allocation_probe::forbidden=true;}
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
struct Outcome {
    Cpu cpu;PcSurfaceDeviceSnapshot device;std::vector<Draw> draws;std::vector<std::uint8_t> system;
    decltype(PcRenderQueue::entries) queue_entries;decltype(PcRenderQueue::matrices) queue_matrices;
    PcStaticMaterialStats counts;unsigned injected{},declaration_fetches{};std::uint64_t guarded_direct{},declaration_hits{},dispatch_hits{};
    std::uint64_t callbacks{};std::string error;bool active{},original_memos_untouched{};std::size_t source_bytes{},descriptor_bytes{};
};
enum class Mutation {
    None,Lighting,AmbientAlpha,Alternative,NegativeAlternative,ProviderThrows,SamplerDirty,Anisotropy,
    InheritedStages,FixedCleanup,LayerReuse,ShapeOriginal,OrderedOriginal,UnknownProvider,SourceChanged,
    Mirrored,ReplacementBank,ArcadeSamplerRestore,NoGlow,ShaderLightRestoreOff,PreparedOriginal,ColdPixel,
    AuthoredSamplerEdges,InheritedCoordinateOff,ComplexSourceLayer,
    PreparationRefused,PreparationThrows,ShortInterleave,LongInterleave,RuntimeObserver,UnknownSampler,UnknownDirty,UnknownTexture,ActualPreparationOOM,DrawFailure,NarrowCohort,
};
Outcome run(const char* root,const char* queue,Mutation mutation,bool enabled,bool cpu_per_draw){
    enhancements::set_tweak(enhancements::Tweak::ArcadeModels,false);
    enhancements::set_tweak(enhancements::Tweak::XboxLighting,true);
    enhancements::set_tweak(enhancements::Tweak::SkyGlow,true);enhancements::set_tweak_anisotropy(0);
    g_surface_batches=false;g_prepared_original_recipes=false;g_render_cpu_shape_fast=true;g_render_cpu_layers_fast=false;
    g_render_cpu_program_fast=false;g_ordered_material_programs=false;g_ordered_material_validate=false;
    runtime_attribution_set(false);allocation_probe::forbidden=false;g_static_material_control=false;
    g_object_constants_lazy=false;pc_perf_enabled().store(false);
    g_render_cpu_fast=true;g_render_prepared_fast=true;g_render_cpu_colour_fast=std::getenv("OR2_PROBE_COLOUR_FAST")!=nullptr;
    RetailAssetStore store;std::string error;check(retail_asset_store_open(store,root,&error),"Owned data root missing");
    std::vector<std::uint8_t> bytes;check(retail_asset_read_relative_inflated(store,"Stage/BEAC/cs_CS_BEAC_pmt.sz",bytes,128u<<20,&error),"Owned static bank missing");
    Device device;device.cpu_per_draw=cpu_per_draw;PcSceneRenderer scene(device);check(scene.load_bank(219,std::move(bytes),error),"Owned bank load failed");
    auto& context=scene.flush_context();auto& g=scene.globals();auto* bank=scene.bank_resources(219);device.globals=&g;
    PcRenderQueue source;auto* f=std::fopen(queue,"rb");check(f,"Retained queue missing");unsigned count;
    check(std::fread(&count,4,1,f)==1,"Queue header missing");
    source.count=source.capacity=source.matrix_count=source.matrix_capacity=count;source.entries.resize(count);source.matrices.resize(count);
    for(unsigned i=0;i<count;++i){check(std::fread(source.entries[i].data(),60,1,f)==1&&std::fread(source.matrices[i].data(),64,1,f)==1,"Queue truncated");
        reinterpret_cast<DrawEntry*>(source.entries[i].data())->matrix=i;}
    std::fclose(f);std::vector<unsigned> order(count);std::iota(order.begin(),order.end(),0u);
    if(mutation==Mutation::NarrowCohort){
        unsigned kept=0;
        for(unsigned i=0;i<source.count;++i){const auto& entry=source.entries[i];
            if(entry[5]!=24u&&entry[5]!=204u&&entry[5]!=264u)continue;
            const auto matrix=source.matrices[entry[1]];source.entries[kept]=entry;source.entries[kept][1]=kept;source.matrices[kept]=matrix;++kept;
        }
        source.count=source.matrix_count=kept;order.resize(kept);std::iota(order.begin(),order.end(),0u);
    }
    std::uint64_t callbacks=0;
    context.colour_alt=[&](unsigned,unsigned key,unsigned,unsigned& alternative){
        ++callbacks;if(mutation==Mutation::ProviderThrows&&device.recording&&callbacks==3)throw std::runtime_error("Controlled colour provider failure");
        if(mutation==Mutation::Alternative){alternative=(219u<<16)|(((key&0xffffu)+1u)%pmt_u32(bank->system,8));return true;}
        alternative=~0u;return mutation==Mutation::NegativeAlternative;
    };
    g.pass(0)={1,0,1,31,1,15};g.pass(1)={1,1,1,8,0,7};g.w(0x740c9c)=1;
    driving::PcMatrix16 view,projection;std::memcpy(view.data(),static_material_capture::view.data(),64);
    std::memcpy(projection.data(),static_material_capture::projection.data(),64);
    render_set_matrix_410f90(context,view,0);render_set_matrix_410f90(context,projection,1);
    auto& tf=g.transform();tf.light_enabled[0]=1;tf.light[0].type=3;
    tf.light[0].direction[0]=render_state::bits(-.5416927f);tf.light[0].direction[1]=render_state::bits(-.6427743f);tf.light[0].direction[2]=render_state::bits(.5416736f);
    // Both fresh owners get identical ordinary warm history, never a candidate-only warmup.
    {auto warm=source;render_queue_flush_405890(context,warm,order);}
    if(mutation==Mutation::AuthoredSamplerEdges||mutation==Mutation::ComplexSourceLayer){
        for(unsigned object:{24u,84u,144u,204u,264u,324u}){const auto o=pmt<PmtObject>(bank->system,object);const auto n=pmt_u32(bank->system,o.info+0x2c);
            for(unsigned m=0;m<n;++m){const auto at=o.materials+m*sizeof(PmtMaterial)+8u;
                auto flags=pmt_u32(bank->system,at);
                if(mutation==Mutation::AuthoredSamplerEdges)flags=(flags&~0x1ffc00u)|0xf0000000u|(5u<<10)|(5u<<13)|(3u<<16)|(3u<<19);
                else flags|=4u;
                std::memcpy(bank->system.data()+at,&flags,4);
            }
        }
    }
    const auto stats_before=pc_static_material_stats();
    std::unique_ptr<PcStaticMaterialBank> owner;PcStaticMaterialScratch scratch;
    // Build a test-only injection allowlist from the actual ordinary source.
    // No runtime admission or test hook is added to Flush.
    for(auto index:PcStaticMaterialObjects){const auto object=pmt<PmtObject>(bank->system,24+60*index);
        for(const auto& primitive:bank->prepared_objects[index].primitives){
            bool eligible=true,any=false;
            for(const auto& pass:primitive.draws)for(const auto& draw:pass){any=true;const auto m=pmt<PmtMaterial>(bank->system,draw.material_offset);
                eligible&=((m.flags>>19)&15u)==0&&!(m.layer[0].flags&0xafu)&&m.layer[0].texture!=~0u&&
                    m.layer[1].texture==~0u&&m.layer[2].texture==~0u&&pc_shader_data_u32(0x61e750u+((m.layer[0].flags>>21)&31u)*4u)==4u;
            }
            if(eligible&&any)device.injectable_indices.push_back(pmt_u32(bank->system,object.index_buffers+primitive.primitive.group*4u));
        }
    }
    if(enabled){
        if(mutation==Mutation::ActualPreparationOOM){allocation_probe::expected_mode=true;
            {const allocation_probe::Scope scope(true);owner=pc_prepare_static_material_bank(219,*bank);}
            allocation_probe::expected_mode=false;check(!owner,"Actual optional preparation OOM did not decline");
        }else if(mutation==Mutation::PreparationRefused){owner=pc_prepare_static_material_bank(220,*bank);check(!owner,"Unqualified bank preparation unexpectedly succeeded");}
        else if(mutation==Mutation::PreparationThrows){owner=pc_prepare_static_material_bank(219,*bank,[](unsigned)->unsigned{throw std::bad_alloc();});check(!owner,"Optional source exception did not decline");}
        else {owner=pc_prepare_static_material_bank(219,*bank);
            if(mutation==Mutation::ComplexSourceLayer)check(!owner,"Entirely unsupported source unexpectedly prepared an owner");
            else check(owner&&owner->programs.size()==165,"Qualified source preparation failed");
        }
        bank->static_material_control=owner.get();
    }
    std::unique_ptr<PcPmtResources> replacement;
    switch(mutation){
    case Mutation::Lighting:tf.light[0].direction[0]=render_state::bits(.13f);tf.light[0].diffuse[1]=render_state::bits(.52f);break;
    case Mutation::AmbientAlpha:tf.ambient[0]=render_state::bits(.25f);g.pixel().alpha_scale=render_state::bits(.625f);break;
    case Mutation::SamplerDirty:g.sampler_filters_dirty=7u;g.authored_sampler_mask=7u;break;
    case Mutation::Anisotropy:enhancements::set_tweak_anisotropy(16);g.sampler_filters_dirty=7u;break;
    case Mutation::InheritedStages:g.pixel().colour_mode[3]=g.pixel().colour_mode[4]=1;g.pixel().alpha_mode[3]=g.pixel().alpha_mode[4]=1;g.pixel().dirty=1;break;
    case Mutation::InheritedCoordinateOff:g.material().layer_flags[0]|=0xafu;tf.texture_matrix_type[0]=0x30000u;break;
    case Mutation::FixedCleanup:g.material().material_flags|=4u<<19;g.pixel().mode=4;break;
    case Mutation::LayerReuse:g_render_cpu_layers_fast=true;break;
    case Mutation::ShapeOriginal:g_render_cpu_shape_fast=false;break;
    case Mutation::OrderedOriginal:g_ordered_material_programs=true;break;
    case Mutation::UnknownProvider:context.material_programs_safe=false;break;
    case Mutation::SourceChanged:{const auto o=pmt<PmtObject>(bank->system,204);bank->system[o.materials+81u*sizeof(PmtMaterial)+4u]^=1u;break;}
    case Mutation::Mirrored:for(auto& e:source.entries)reinterpret_cast<DrawEntry*>(e.data())->flags=1u;break;
    case Mutation::ReplacementBank:replacement=std::make_unique<PcPmtResources>(*bank);context.bank=[&](unsigned id){return id==219?replacement.get():nullptr;};break;
    case Mutation::ArcadeSamplerRestore:g.arcade_cube_sampler_active=true;g.arcade_cube_sampler_saved={2,1,0,1,0,0};break;
    case Mutation::NoGlow:enhancements::set_tweak(enhancements::Tweak::SkyGlow,false);break;
    case Mutation::ShaderLightRestoreOff:enhancements::set_tweak(enhancements::Tweak::XboxLighting,false);break;
    case Mutation::PreparedOriginal:g_render_prepared_fast=false;break;
    case Mutation::ColdPixel:g.pixel_shapes=PcPixelShapeCache{};g_render_cpu_shape_fast=false;break;
    case Mutation::RuntimeObserver:runtime_attribution_set(true);break;
    case Mutation::UnknownSampler:g.sampler_filters_dirty|=0x80000000u;g.authored_sampler_mask|=0x80000000u;break;
    case Mutation::UnknownDirty:device.input_injection=1;break;
    case Mutation::UnknownTexture:device.input_injection=2;break;
    case Mutation::DrawFailure:device.fail_at=3;break;
    case Mutation::ShortInterleave:case Mutation::LongInterleave:{
        std::array<std::array<unsigned,15>,3> entries;std::array<std::array<unsigned char,64>,3> matrices;
        for(unsigned k=0;k<3;++k){const unsigned object=std::array<unsigned,3>{204,264,24}[k];unsigned at=0;while(at<source.count&&source.entries[at][5]!=object)++at;check(at<source.count,"Interleave source absent");entries[k]=source.entries[at];matrices[k]=source.matrices[source.entries[at][1]];}
        source.count=source.matrix_count=mutation==Mutation::ShortInterleave?12:200;order.resize(source.count);
        for(unsigned n=0;n<source.count;++n){source.entries[n]=entries[n%3];source.entries[n][1]=n;source.matrices[n]=matrices[n%3];order[n]=n;}
        break;}
    default:break;
    }
    // These two optional memos are independent of the loader's geometry plans
    // and material links. Poison them to prove the original lookup paths are
    // still selected when their reuse switch is Off.
    std::vector<std::array<unsigned,3>> declaration_memos;
    if(mutation==Mutation::PreparedOriginal){
        g.declaration_sizes.clear();source.dispatch_revision=0x4a33u;
        source.dispatch.assign(source.count,PcRenderQueue::Dispatch{bank,0x80000000u,0x6b55u});
        for(auto& object:bank->prepared_objects)for(auto& primitive:object.primitives)for(auto& pass:primitive.draws)for(auto& draw:pass){
            draw.declaration_known=true;draw.declaration_bytes=0x7ffffffcu;
            declaration_memos.push_back({draw.declaration_handle,draw.declaration_bytes,unsigned(draw.declaration_known)});
        }
    }
    const auto dispatch_revision=source.dispatch_revision;const auto dispatch_memos=source.dispatch;
    const auto declaration_hits_before=g_render_prepared_declaration_hits,dispatch_hits_before=g_render_prepared_dispatch_hits;
    Outcome out;out.source_bytes=owner?owner->source.bytes():0;out.descriptor_bytes=owner?owner->programs.size()*sizeof(PcStaticMaterialProgram):0;
    g_static_material_control=enabled;context.static_material_control=enabled&&owner?&scratch:nullptr;
    out.active=context.static_material_control!=nullptr;callbacks=0;device.recording=true;device.guard_material=mutation==Mutation::None;
    try{render_queue_flush_405890(context,source,order);}catch(const std::exception& e){allocation_probe::forbidden=false;out.error=e.what();}
    allocation_probe::forbidden=false;device.recording=false;context.static_material_control=nullptr;
    out.injected=device.injected;out.guarded_direct=device.guarded_direct;out.callbacks=callbacks;
    out.declaration_fetches=device.declaration_fetches;out.declaration_hits=g_render_prepared_declaration_hits-declaration_hits_before;
    out.dispatch_hits=g_render_prepared_dispatch_hits-dispatch_hits_before;
    if(mutation==Mutation::PreparedOriginal){
        out.original_memos_untouched=source.dispatch_revision==dispatch_revision&&source.dispatch.size()==dispatch_memos.size();
        for(unsigned i=0;i<source.dispatch.size()&&i<dispatch_memos.size();++i){const auto& a=source.dispatch[i];const auto& b=dispatch_memos[i];
            out.original_memos_untouched&=a.bank==b.bank&&a.flags==b.flags&&a.revision==b.revision;
        }
        unsigned memo=0;
        for(const auto& object:bank->prepared_objects)for(const auto& primitive:object.primitives)for(const auto& pass:primitive.draws)for(const auto& draw:pass)
            out.original_memos_untouched&=declaration_memos[memo++]==std::array<unsigned,3>{draw.declaration_handle,draw.declaration_bytes,unsigned(draw.declaration_known)};
    }
    const auto after=pc_static_material_stats();
#define DELTA(field) out.counts.field=after.field-stats_before.field
    DELTA(preparations);DELTA(prepared_banks);DELTA(prepared_programs);DELTA(preparation_failures);
    DELTA(source_checks);DELTA(source_bytes);DELTA(source_fallbacks);DELTA(program_fallbacks);DELTA(unavailable_flushes);
    DELTA(dispatches);DELTA(guards);DELTA(direct_calls);DELTA(empty_guards);DELTA(empty_cleanups);
#undef DELTA
    for(unsigned i=0;i<after.refusals.size();++i)out.counts.refusals[i]=after.refusals[i]-stats_before.refusals[i];
    out.cpu=::cpu(g);out.device.capture(device);out.system=bank->system;out.draws=std::move(device.draws);out.queue_entries=source.entries;out.queue_matrices=source.matrices;
    pc_static_material_clear_links(*bank);g_static_material_control=false;return out;
}
int main(int argc,char** argv){try{
    check(argc==3,"Fixture needs owned game root and retained queue");check(exe_image_autoload(),"Owned executable image missing");
    driving::pc_d3dx_select_cpu_profile(driving::PcD3dxCpuProfile::ReferenceSse);
    const std::array<std::pair<const char*,Mutation>,40> cases{{
        {"ordinary",Mutation::None},{"live_lighting",Mutation::Lighting},{"ambient_alpha",Mutation::AmbientAlpha},
        {"positive_alternative",Mutation::Alternative},{"negative_alternative",Mutation::NegativeAlternative},
        {"throwing_provider",Mutation::ProviderThrows},{"sampler_dirty",Mutation::SamplerDirty},{"anisotropy16",Mutation::Anisotropy},
        {"inherited_stages",Mutation::InheritedStages},{"fixed_mode_cleanup",Mutation::FixedCleanup},{"layer_reuse",Mutation::LayerReuse},
        {"shape_original",Mutation::ShapeOriginal},{"ordered_original",Mutation::OrderedOriginal},{"unknown_provider",Mutation::UnknownProvider},
        {"material_source_changed",Mutation::SourceChanged},{"mirrored_original",Mutation::Mirrored},{"bank_replacement",Mutation::ReplacementBank},
        {"arcade_sampler_restore",Mutation::ArcadeSamplerRestore},{"glow_off",Mutation::NoGlow},{"xbox_lighting_off",Mutation::ShaderLightRestoreOff},
        {"prepared_original",Mutation::PreparedOriginal},{"cold_pixel_original",Mutation::ColdPixel},
        {"authored_sampler_edges",Mutation::AuthoredSamplerEdges},{"inherited_coordinates_off",Mutation::InheritedCoordinateOff},
        {"complex_source_layer_original",Mutation::ComplexSourceLayer},
        {"preparation_refused_original",Mutation::PreparationRefused},{"preparation_throws_original",Mutation::PreparationThrows},
        {"short_interleave",Mutation::ShortInterleave},{"long_interleave",Mutation::LongInterleave},
        {"runtime_observer",Mutation::RuntimeObserver},{"unknown_sampler",Mutation::UnknownSampler},
        {"unknown_dirty",Mutation::UnknownDirty},{"unknown_texture",Mutation::UnknownTexture},
        {"actual_preparation_oom",Mutation::ActualPreparationOOM},{"DIP_prefix_failure",Mutation::DrawFailure},
        {"wholechain_ordinary",Mutation::None},{"wholechain_alternative",Mutation::Alternative},
        {"wholechain_sampler",Mutation::AuthoredSamplerEdges},{"wholechain_source_fallback",Mutation::SourceChanged},{"narrow_original_cohort",Mutation::NarrowCohort},
    }};
    for(const auto& [name,mutation]:cases){
        const bool cpu_per_draw=std::strncmp(name,"wholechain_",11)!=0;
        std::fprintf(stderr,"CASE %s\n",name);const auto original=run(argv[1],argv[2],mutation,false,cpu_per_draw);
        const auto candidate=run(argv[1],argv[2],mutation,true,cpu_per_draw);
        check(original.queue_entries==candidate.queue_entries&&original.queue_matrices==candidate.queue_matrices,"Full output queue changed");
        check(original.error==candidate.error,"Original exception behavior differs");check(same(original.cpu,candidate.cpu),"Final raw CPU state differs");
        check(same(original.device,candidate.device),"Final complete device state differs");check(original.system==candidate.system,"Loaded source bytes differ");
        check(original.callbacks==candidate.callbacks,"Live colour-provider invocation behavior differs");
        check(original.draws.size()==candidate.draws.size(),"Original DIP count differs");
        for(unsigned i=0;i<original.draws.size();++i){const auto& a=original.draws[i];const auto& b=candidate.draws[i];
            check(a.args==b.args,"Original DIP arguments/order differ");check(same(a.device,b.device),"Per-original-DIP full device state differs");
            check(a.vertex_program==b.vertex_program&&a.pixel_program==b.pixel_program,"Actual created original shader program differs");
            check(same(a.cpu,b.cpu),"Per-original-DIP raw CPU state differs");check(a.vertex_outputs==b.vertex_outputs,"Original vertex shader output differs");}
        check(original.counts.dispatches==0&&original.counts.guards==0&&original.counts.source_checks==0&&original.counts.preparations==0,
            "Off enters no optional preparation/dispatch/source work");
        if(mutation==Mutation::UnknownDirty||mutation==Mutation::UnknownTexture){
            check(original.injected==1&&candidate.injected==1,"Adversarial field was not injected at an ordinary material boundary");
            check(candidate.counts.refusals[std::size_t(mutation==Mutation::UnknownDirty?PcStaticMaterialRefusal::UnknownDirty:PcStaticMaterialRefusal::UnknownTextureState)]>0,
                "Unknown live input did not exercise the actual shared guard");
        }
        if(mutation==Mutation::None){
            check(original.draws.size()==static_material_capture::draws.size(),"Retained source DIP count differs");
            for(unsigned i=0;i<original.draws.size();++i){const auto& a=original.draws[i].args;const auto& b=static_material_capture::draws[i];
                check(a[0]==b[0]&&a[1]==b[1]&&a[4]==b[2]&&a[5]==b[3],"Original DIP order differs from retained census");}
            check(candidate.counts.direct_calls>300,"Actual static32 source workload was not covered");
            check(candidate.counts.source_checks==1&&candidate.counts.source_bytes==15816,"Exact once-per-Flush source read set changed");
            check(candidate.guarded_direct>0,"No actual direct material call ran under fail-on-new");
        }
        if(mutation==Mutation::NarrowCohort){
            check(original.draws.size()==static_material_narrow_capture::draws.size(),"Narrow retained source DIP count differs");
            for(unsigned i=0;i<original.draws.size();++i){const auto& a=original.draws[i].args;const auto& b=static_material_narrow_capture::draws[i];
                check(a[0]==b[0]&&a[1]==b[1]&&a[4]==b[2]&&a[5]==b[3],"Narrow original DIP order differs from retained census");}
            check(candidate.counts.direct_calls>300&&candidate.counts.source_checks==1&&candidate.counts.source_bytes==15816,"Narrow subset lost prepared execution");
        }
        if(mutation==Mutation::PreparedOriginal){
            check(original.draws.size()==static_material_capture::draws.size(),"Original declaration/dispatch path lost DIPs");
            check(original.original_memos_untouched&&candidate.original_memos_untouched,"Disabled declaration/dispatch memos were read or rewritten");
            check(original.declaration_hits==0&&candidate.declaration_hits==0&&original.dispatch_hits==0&&candidate.dispatch_hits==0,
                "Disabled declaration/dispatch memo recorded a reuse hit");
            check(original.declaration_fetches>0&&original.declaration_fetches==candidate.declaration_fetches,
                "Original declaration lookup was bypassed by independent material control");
            check(candidate.counts.direct_calls>300&&candidate.counts.source_checks==1&&candidate.counts.source_bytes==15816,
                "Independent material links lost compatibility with original declaration/dispatch lookup");
        }
        if(mutation==Mutation::UnknownProvider||mutation==Mutation::SourceChanged||mutation==Mutation::ReplacementBank||
           mutation==Mutation::OrderedOriginal||mutation==Mutation::Mirrored||mutation==Mutation::ComplexSourceLayer||
           mutation==Mutation::PreparationRefused||mutation==Mutation::PreparationThrows||mutation==Mutation::ActualPreparationOOM||
           mutation==Mutation::LayerReuse||mutation==Mutation::RuntimeObserver)
            check(candidate.counts.direct_calls==0,"Unsupported context did not retain ordinary execution");
        std::printf("CASE name=%s draws=%zu direct=%llu dispatches=%llu guards=%llu source_checks=%llu source_bytes=%llu empty_guards=%llu empty_cleanups=%llu guarded=%llu callbacks=%llu error=%u\n",
            name,original.draws.size(),candidate.counts.direct_calls,candidate.counts.dispatches,candidate.counts.guards,candidate.counts.source_checks,
            candidate.counts.source_bytes,candidate.counts.empty_guards,candidate.counts.empty_cleanups,candidate.guarded_direct,candidate.callbacks,unsigned(!candidate.error.empty()));
        if(mutation==Mutation::PreparedOriginal)std::printf("ORIGINAL_LOOKUPS declaration_fetches=%u/%u declaration_hits=%llu/%llu dispatch_hits=%llu/%llu memos_untouched=%u/%u direct=%llu\n",
            original.declaration_fetches,candidate.declaration_fetches,original.declaration_hits,candidate.declaration_hits,original.dispatch_hits,candidate.dispatch_hits,
            unsigned(original.original_memos_untouched),unsigned(candidate.original_memos_untouched),candidate.counts.direct_calls);
    }
    check(allocation_probe::unexpected_rejections==0,"Steady material kernel or original handler allocated");
    check(allocation_probe::expected_rejections>0,"Actual optional OOM control missing");
    std::printf("ALLOCATIONS unexpected=%llu expected=%llu\n",allocation_probe::unexpected_rejections,allocation_probe::expected_rejections);
    std::printf("PROOF PASS cases=%zu checks=%llu\n",cases.size(),checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
