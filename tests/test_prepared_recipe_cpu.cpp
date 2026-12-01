#include "platform/pc_prepared_recipe.hpp"
#include "platform/pc_prepared_recipe_factory.hpp"
#include "platform/pc_surface_batch_runtime.hpp"
#include "support/prepared_recipe_camera.hpp"
#include "support/prepared_device_forwarder.hpp"
#include "render/d3d9_relay.hpp"
#include "enhancements/hud_widescreen.hpp"
#include "enhancements/fsr_motion.hpp"
#include "platform/soft_particle_context.hpp"
#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/retail_asset_store.hpp"
#include "platform/pc_vertex_constant_usage.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/arcade_models.hpp"
#include "system/exe_image.hpp"
#include "driving/pc_d3dx.hpp"
#include <cstdio>
#include <stdexcept>
#include <memory>
#include <cstdlib>
#if defined(_MSC_VER)
#include <malloc.h>
#endif
namespace allocation_proof {
inline thread_local bool forbidden{};
inline std::atomic<unsigned> rejected{};
void check(){if(forbidden){++rejected;throw std::bad_alloc();}}
void* aligned(std::size_t bytes,std::size_t alignment){
#if defined(_MSC_VER)
    return _aligned_malloc(bytes?bytes:1,alignment);
#else
    void* p=nullptr;return posix_memalign(&p,alignment,bytes?bytes:1)?nullptr:p;
#endif
}
void free_aligned(void* p)noexcept{
#if defined(_MSC_VER)
    _aligned_free(p);
#else
    std::free(p);
#endif
}
}
void* operator new(std::size_t bytes){allocation_proof::check();if(void* p=std::malloc(bytes?bytes:1))return p;throw std::bad_alloc();}
void* operator new[](std::size_t bytes){return ::operator new(bytes);}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete[](void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}
void operator delete[](void* p,std::size_t)noexcept{std::free(p);}
void* operator new(std::size_t bytes,std::align_val_t alignment){allocation_proof::check();if(void* p=allocation_proof::aligned(bytes,std::size_t(alignment)))return p;throw std::bad_alloc();}
void* operator new[](std::size_t bytes,std::align_val_t alignment){return ::operator new(bytes,alignment);}
void operator delete(void* p,std::align_val_t)noexcept{allocation_proof::free_aligned(p);}
void operator delete[](void* p,std::align_val_t)noexcept{allocation_proof::free_aligned(p);}
void operator delete(void* p,std::size_t,std::align_val_t)noexcept{allocation_proof::free_aligned(p);}
void operator delete[](void* p,std::size_t,std::align_val_t)noexcept{allocation_proof::free_aligned(p);}
using namespace outrun;
using namespace platform;
using namespace platform::pmt_records;
std::atomic<unsigned> checks{};
void check(bool result,const char* message){++checks;if(!result)throw std::runtime_error(message);}
struct Draw {
    std::array<unsigned,6> args{};
    PcSurfaceDeviceSnapshot state;
    PcVertexConstantUsage usage;
    std::uint64_t vertices{};unsigned ui{},soft{};std::uint64_t temporal{};
};
struct Device:PcSoftD3D9Device {
    std::atomic<std::uint64_t> resource_epoch{1};
    bool supported{true};
    PcPreparedRecipeSupport prepared_recipe_support()const noexcept override{return {supported?PcPreparedRecipeStateSettersNoThrow:0u,nullptr,0};}
    unsigned fail_draw{},draw_attempts{};
    unsigned fail_sampler{},sampler_attempts{};
    std::uint64_t setter_calls{},constant_bytes{};
    void set_render_state(unsigned a,unsigned b)override{++setter_calls;PcSoftD3D9Device::set_render_state(a,b);}
    void set_texture_stage_state(unsigned a,unsigned b,unsigned c)override{++setter_calls;PcSoftD3D9Device::set_texture_stage_state(a,b,c);}
    void set_sampler_state(unsigned a,unsigned b,unsigned c)override{++setter_calls;if(fail_sampler&&++sampler_attempts==fail_sampler)throw std::runtime_error("Injected unknown state-setter failure");PcSoftD3D9Device::set_sampler_state(a,b,c);}
    void set_texture(unsigned a,unsigned b)override{++setter_calls;PcSoftD3D9Device::set_texture(a,b);}
    void set_vertex_shader_constant_f(unsigned a,const float* b,unsigned c)override{++setter_calls;constant_bytes+=c*16u;PcSoftD3D9Device::set_vertex_shader_constant_f(a,b,c);}
    void set_pixel_shader_constant_f(unsigned a,const float* b,unsigned c)override{++setter_calls;constant_bytes+=c*16u;PcSoftD3D9Device::set_pixel_shader_constant_f(a,b,c);}
    void set_vertex_shader(unsigned a)override{++setter_calls;PcSoftD3D9Device::set_vertex_shader(a);}
    void set_pixel_shader(unsigned a)override{++setter_calls;PcSoftD3D9Device::set_pixel_shader(a);}
    void set_vertex_declaration(unsigned a)override{++setter_calls;PcSoftD3D9Device::set_vertex_declaration(a);}
    void set_stream_source(unsigned a,unsigned b,unsigned c,unsigned d)override{++setter_calls;PcSoftD3D9Device::set_stream_source(a,b,c,d);}
    void set_indices(unsigned a)override{++setter_calls;PcSoftD3D9Device::set_indices(a);}

    std::vector<Draw> draws;
    Device():PcSoftD3D9Device(64,64){count_only=true;}
    std::uint8_t* lock(unsigned handle,unsigned offset,unsigned bytes,unsigned flags)override{
        auto* data=PcSoftD3D9Device::lock(handle,offset,bytes,flags);if(data)++resource_epoch;return data;
    }
    void unlock(unsigned handle)override{PcSoftD3D9Device::unlock(handle);++resource_epoch;}
    void release(unsigned handle)override{const auto* value=object(handle);const bool final=value&&value->refs==1;
        PcSoftD3D9Device::release(handle);if(final)++resource_epoch;}
    void create_next_as(unsigned handle)override{if(handle)++resource_epoch;PcSoftD3D9Device::create_next_as(handle);}
    unsigned references(unsigned handle)const{const auto* value=object(handle);return value?value->refs:0;}
    std::vector<std::uint8_t> buffer_bytes(unsigned handle)const{const auto* value=object(handle);return value?value->bytes:std::vector<std::uint8_t>{};}
    unsigned draw_indexed_primitive(unsigned type,std::int32_t base,unsigned min,unsigned vertices,unsigned start,unsigned count)override{
        ++draw_attempts;if(fail_draw&&draw_attempts==fail_draw)throw std::bad_alloc();
        Draw draw;draw.ui=enhancements::ui_layer_context();draw.soft=g_pc_soft_particles;draw.temporal=enhancements::fsr_draw_identity();draw.args={type,unsigned(base),min,vertices,start,count};draw.state.capture(*this);
        auto* vs=object(vertex_shader);check(vs,"Draw has no original vertex shader");
        const auto words=pc_shader_program_tokens(vs->program);draw.usage=pc_vertex_constant_usage(words.data(),words.size());
        draw.usage.registers[0]|=std::uint64_t(1)<<12; // Appended fog input.
        const auto* ib=object(indices);check(ib,"Draw has no original index buffer");
        std::uint64_t hash=0xcbf29ce484222325ull;
        for(unsigned k=0;k<count+2;++k){std::uint16_t index;std::memcpy(&index,ib->bytes.data()+std::size_t(start+k)*2,2);
            Vertex vertex{};check(shade_vertex(index,base,vertex),"Original vertex input is unavailable");
            const auto* bytes=reinterpret_cast<const std::uint8_t*>(&vertex);
            for(unsigned i=0;i<sizeof vertex;++i)hash=(hash^bytes[i])*0x100000001b3ull;
        }
        draw.vertices=hash;draws.push_back(std::move(draw));return 0;
    }
};
struct Cpu {
    std::vector<std::vector<unsigned>> words;
    std::array<float,4> stack{};
    bool cube{},combiner{};
    std::array<unsigned,6> saved{};
    std::array<unsigned,6> auxiliary{};
};
Cpu cpu(PcRenderGlobals& g){Cpu result;
    result.auxiliary={g.sky_exposure,g.sampler_filters_dirty,g.authored_sampler_mask,g.pixel_variant,unsigned(g.pixel_program_exposure),unsigned(g.pixel_program_exposure_known)};
    g.materialize_pixel_block();
    for(const auto& range:g.ranges)result.words.push_back(range.words);
    result.stack=g.stack_410dd0;result.cube=g.arcade_cube_sampler_active;result.combiner=g.arcade_combiner_constants;result.saved=g.arcade_cube_sampler_saved;return result;}
void restore(PcRenderGlobals& g,const Cpu& state){g.materialize_pixel_block();
    for(unsigned i=0;i<state.words.size();++i)std::memcpy(g.ranges[i].words.data(),state.words[i].data(),state.words[i].size()*4);
    g.stack_410dd0=state.stack;g.arcade_cube_sampler_active=state.cube;g.arcade_combiner_constants=state.combiner;g.arcade_cube_sampler_saved=state.saved;
    g.sky_exposure=state.auxiliary[0];g.sampler_filters_dirty=state.auxiliary[1];g.authored_sampler_mask=state.auxiliary[2];g.pixel_variant=state.auxiliary[3];
    g.pixel_program_exposure=state.auxiliary[4]!=0;g.pixel_program_exposure_known=state.auxiliary[5]!=0;}
bool same(const Cpu& a,const Cpu& b){return a.words==b.words&&!std::memcmp(a.stack.data(),b.stack.data(),16)&&a.cube==b.cube&&a.combiner==b.combiner&&a.saved==b.saved&&a.auxiliary==b.auxiliary;}
bool same(const PcSurfaceDeviceSnapshot& a,const PcSurfaceDeviceSnapshot& b){return a.material==b.material&&a.vertex_shader==b.vertex_shader&&a.declaration==b.declaration&&a.indices==b.indices&&
    !std::memcmp(a.constants.data(),b.constants.data(),sizeof a.constants)&&!std::memcmp(a.streams.data(),b.streams.data(),sizeof a.streams);}
void ordered(const std::vector<Draw>& a,const std::vector<Draw>& b){
    check(a.size()==b.size(),"Ordered original DIP count differs");
    for(unsigned i=0;i<a.size();++i){
        check(a[i].ui==b[i].ui&&a[i].soft==b[i].soft&&a[i].temporal==b[i].temporal,"Captured TLS draw context differs");
        check(a[i].args==b[i].args,"Original indexed DIP arguments/order differ");
        const auto& x=a[i].state;const auto& y=b[i].state;
        if(!(x.material==y.material)){std::fprintf(stderr,"material mismatch draw%u\n",i);throw std::runtime_error("Full render/PS/sampler/texture state differs");}
        check(x.vertex_shader==y.vertex_shader&&x.declaration==y.declaration&&x.indices==y.indices&&!std::memcmp(x.streams.data(),y.streams.data(),sizeof x.streams),"Original shader/VB/IB/declaration bindings differ");
        for(unsigned reg=0;reg<256;++reg)if(a[i].usage.uses(reg)||b[i].usage.uses(reg)){
            if(std::memcmp(x.constants[reg].data(),y.constants[reg].data(),16)){std::fprintf(stderr,"VS mismatch draw%u C%u\n",i,reg);throw std::runtime_error("Consumed original vertex constant differs");}}
        check(a[i].vertices==b[i].vertices,"Complete original ordered vertex shader outputs differ");
    }
}

struct ObservedTransport final:PcPreparedRecipeTransport {
    PcPreparedRecipeTransport& inner;
    bool forbid{true},refuse_reservation{},refuse_commit{};
    explicit ObservedTransport(PcPreparedRecipeTransport& t):inner(t){}
    bool register_owner(const std::shared_ptr<PcPreparedRecipeOwner>& o,const unsigned* h,std::size_t n)override{return inner.register_owner(o,h,n);}
    bool reserve_prepared(const std::shared_ptr<const PcPreparedRecipeOwner>& o,unsigned n,PcPreparedRecipeToken& t)override{
        if(refuse_reservation)return false;const bool accepted=inner.reserve_prepared(o,n,t);allocation_proof::forbidden=accepted&&forbid;return accepted;}
    bool commit_prepared(PcPreparedRecipeToken t,const PcPreparedRecipeFrameView& v)override{
        if(refuse_commit){allocation_proof::forbidden=false;inner.cancel_prepared(t);return false;}
        try{const bool result=inner.commit_prepared(t,v);allocation_proof::forbidden=false;return result;}catch(...){allocation_proof::forbidden=false;throw;}}
    void cancel_prepared(PcPreparedRecipeToken t)noexcept override{allocation_proof::forbidden=false;inner.cancel_prepared(t);}
    void retire_prepared_owners()override{allocation_proof::forbidden=false;inner.retire_prepared_owners();}
};
struct ObservedDevice final:outrun::test_support::PreparedDeviceForwarder {
    ObservedTransport& observed;
    ObservedDevice(PcD3D9Device& d,ObservedTransport& t):PreparedDeviceForwarder(d),observed(t){}
    outrun::platform::PcPreparedRecipeSupport prepared_recipe_support()const noexcept override{auto s=inner().prepared_recipe_support();if(s.transport)s.transport=&observed;return s;}
};
int main(int argc,char** argv){try{
    check(argc==3&&exe_image_autoload(),"Owned game root, executable image and retained queue are required");
    enhancements::set_tweak(enhancements::Tweak::ArcadeModels,false);enhancements::set_tweak(enhancements::Tweak::XboxLighting,true);enhancements::set_tweak(enhancements::Tweak::SkyGlow,true);
    g_surface_batches=false;g_render_cpu_shape_fast=true;g_render_cpu_layers_fast=false;runtime_attribution_set(false);
    driving::pc_d3dx_select_cpu_profile(driving::PcD3dxCpuProfile::ReferenceSse);
    RetailAssetStore store;std::string error;check(retail_asset_store_open(store,argv[1],&error),"Owned root missing");std::vector<std::uint8_t> bytes;
    check(retail_asset_read_relative_inflated(store,"Stage/BEAC/cs_CS_BEAC_pmt.sz",bytes,128u<<20,&error),"Owned coastal bank missing");
    Device device;outrun::render::D3D9Relay relay(device);ObservedTransport transport(relay);ObservedDevice facade(relay,transport);PcSceneRenderer scene(facade);
    check(scene.load_bank(219,std::move(bytes),error),"Owned bank load failed");relay.drain();
    auto& c=scene.flush_context();auto& g=scene.globals();std::unique_ptr<PcPreparedRecipeController> controller;
    struct Cleanup {outrun::render::D3D9Relay& relay;PcFlushContext& context;std::unique_ptr<PcPreparedRecipeController>& controller;
        ~Cleanup(){allocation_proof::forbidden=false;context.prepared_recipes=nullptr;try{relay.retire_prepared_owners();controller.reset();relay.drain();}catch(...){std::terminate();}g_prepared_original_recipes=false;}} cleanup{relay,c,controller};
    unsigned provider_mode=0,provider_failure=0;bool positive_colour33=false;
    c.colour_alt=[&](unsigned list,unsigned key,unsigned index,unsigned& alternative){check(list==0x5d0fbcu&&(index==32u||(positive_colour33&&index==33u)),"Retained list/index changed");
        if(positive_colour33&&index==33u){alternative=key;return true;}
        if(key==provider_failure)throw std::runtime_error("Controlled colour provider error");alternative=provider_mode==2?key:~0u;return provider_mode!=0;};
    PcRenderQueue source;auto* file=std::fopen(argv[2],"rb");check(file,"Retained queue missing");unsigned count=0;check(std::fread(&count,4,1,file)==1,"Queue header missing");
    source.count=source.capacity=source.matrix_count=source.matrix_capacity=count;source.entries.resize(count);source.matrices.resize(count);
    for(unsigned i=0;i<count;++i){check(std::fread(source.entries[i].data(),60,1,file)==1&&std::fread(source.matrices[i].data(),64,1,file)==1,"Queue truncated");reinterpret_cast<DrawEntry*>(source.entries[i].data())->matrix=i;}std::fclose(file);
    std::vector<unsigned> order(count);for(unsigned i=0;i<count;++i)order[i]=i;
    g.pass(0).enabled=0;g.pass(1)={1,1,0,8,0,7};g.w(0x740c9c)=1;
    driving::PcMatrix16 view,projection;std::memcpy(view.data(),CapturedView.data(),64);std::memcpy(projection.data(),CapturedProjection.data(),64);
    render_set_matrix_410f90(c,view,0);render_set_matrix_410f90(c,projection,1);
    auto& tf=g.transform();tf.light_enabled[0]=1;tf.light[0].type=3;
    tf.light[0].direction[0]=render_state::bits(-.5416927f);tf.light[0].direction[1]=render_state::bits(-.6427743f);tf.light[0].direction[2]=render_state::bits(.5416736f);
    g.animation_values={1.125f,1.375f,1.625f,1.875f};for(unsigned k=0;k<4;++k)g.animation().table[16+2*k]={0,1,k};
    auto warm=source;render_queue_flush_405890(c,warm,order);relay.drain();check(device.draws.size()==542,"Owned ordinary queue changed");
    std::vector<std::uint8_t> second_bank;check(retail_asset_read_relative_inflated(store,"Stage/BEAC/cs_CS_BEAC_pmt.sz",second_bank,128u<<20,&error),"Second owned bank read failed");
    check(scene.load_bank(220,std::move(second_bank),error),"Second owned bank load failed");relay.drain();
    const auto initial=cpu(g);Device initial_device;static_cast<PcD3D9StateDevice&>(initial_device)=static_cast<const PcD3D9StateDevice&>(device);
    auto reset=[&]{relay.drain();restore(g,initial);static_cast<PcD3D9StateDevice&>(relay)=static_cast<const PcD3D9StateDevice&>(initial_device);
        static_cast<PcD3D9StateDevice&>(device)=static_cast<const PcD3D9StateDevice&>(initial_device);device.draws.clear();device.fail_draw=device.draw_attempts=0;};
    std::function<void()> setup;unsigned draw_failure=0;
    struct Result {std::vector<Draw> draws;Cpu globals;PcSurfaceDeviceSnapshot state;decltype(source.entries) entries;decltype(source.matrices) matrices;std::string error;PcPreparedRecipeStats before,after;PcPreparedRecipeReasonStats reasons_before,reasons_after;};
    auto execute=[&](bool enabled,const PcRenderQueue& input){reset();if(setup)setup();g_prepared_original_recipes=enabled;device.fail_draw=draw_failure;
        if(enabled&&!controller)controller=std::make_unique<PcPreparedRecipeController>(facade.prepared_recipe_support());c.prepared_recipes=controller.get();
        auto queue=input;std::vector<unsigned> sequence(queue.count);for(unsigned i=0;i<queue.count;++i)sequence[i]=i;
        Result result;result.reasons_before=pc_prepared_recipe_reason_stats();result.before=pc_prepared_recipe_stats();try{render_queue_flush_405890(c,queue,sequence);}catch(const std::exception& e){result.error=e.what();}
        try{relay.drain();}catch(const std::exception& e){if(result.error.empty())result.error=e.what();}
        result.after=pc_prepared_recipe_stats();result.reasons_after=pc_prepared_recipe_reason_stats();result.draws=device.draws;result.globals=cpu(g);result.state.capture(device);result.entries=queue.entries;result.matrices=queue.matrices;return result;};
    auto compare=[&](const char* name,const PcRenderQueue& queue,bool require_reuse){const auto original=execute(false,queue),reuse=execute(true,queue);ordered(original.draws,reuse.draws);
        check(original.error==reuse.error,"Producer/worker error differs");check(same(original.globals,reuse.globals)&&same(original.state,reuse.state),"Full final CPU/device state differs");
        check(original.entries==reuse.entries&&original.matrices==reuse.matrices,"Queue pass/matrix state differs");
        check(original.after.runs==original.before.runs&&original.after.source_checks==original.before.source_checks&&original.after.preparations==original.before.preparations,"Default Off performed recipe work");
        const auto& a=original.reasons_before;const auto& b=original.reasons_after;
        check(a.decisions==b.decisions&&a.first_prediction==b.first_prediction&&a.final_prediction==b.final_prediction&&a.scan_stops==b.scan_stops&&a.exclusions==b.exclusions&&
            a.flushes==b.flushes&&a.attempts==b.attempts&&a.scanned_nodes==b.scanned_nodes&&a.phase_samples==b.phase_samples&&a.predictions==b.predictions,"Off updated optional reason counters");
        const auto sum=[](const auto& values){std::uint64_t total=0;for(auto value:values)total+=value;return total;};
        const auto& x=reuse.reasons_before;const auto& y=reuse.reasons_after;
        check(sum(y.decisions)-sum(x.decisions)==y.attempts-x.attempts,"Attempt decisions do not partition enabled attempts");
        check(sum(y.first_prediction)+sum(y.final_prediction)-sum(x.first_prediction)-sum(x.final_prediction)==y.predictions-x.predictions,"Prediction counters do not partition predictions");
        check(y.decisions[std::size_t(PcPreparedRecipeReason::Accepted)]-x.decisions[std::size_t(PcPreparedRecipeReason::Accepted)]==reuse.after.runs-reuse.before.runs,"Accepted reasons disagree with real consumed packets");
        check(y.scanned_nodes-x.scanned_nodes<=4u*queue.count,"Refusal rescanned a prefix quadratically");
        if(require_reuse)check(reuse.after.runs>reuse.before.runs&&reuse.after.draws>reuse.before.draws,"Reuse request accepted no real worker packets");
        std::printf("%s: %zu ordered original DIPs; accepted=%llu full final state/prefix/queue/context exact\n",name,reuse.draws.size(),static_cast<unsigned long long>(reuse.after.runs-reuse.before.runs));return reuse;};
    const auto off=execute(false,source);check(!controller&&off.after.runs==off.before.runs&&off.after.preparations==off.before.preparations&&off.after.source_checks==off.before.source_checks,"Off created owner/pool/source work");
    g.pixel_shapes=PcPixelShapeCache{};const auto cold=execute(true,source);check(cold.draws.size()==542&&cold.after.runs>cold.before.runs&&cold.reasons_after.decisions[std::size_t(PcPreparedRecipeReason::FirstPredictionUnknown)]>cold.reasons_before.decisions[std::size_t(PcPreparedRecipeReason::FirstPredictionUnknown)],"Cold first shape did not fall back then admit a later warm suffix");
    compare("warm_original_modules",source,true);compare("repeat_registered_owner",source,true);
    for(unsigned k=0;k<4;++k){g.animation_values={float(k)+.0625f,float(k)+.3125f,float(k)+.5625f,float(k)+.8125f};compare("live_animation",source,true);}
    for(unsigned k=1;k<=2;++k){setup=[&,k]{auto camera=view;camera[12]+=k*.125f;camera[14]-=k*.25f;render_set_matrix_410f90(c,camera,0);};compare("live_camera",source,true);}setup={};
    auto sentinel=source;for(auto& e:sentinel.entries)reinterpret_cast<DrawEntry*>(e.data())->pass=0x5a5a5a5a;compare("all_queue_pass_writes",sentinel,true);
    auto malformed=source;reinterpret_cast<DrawEntry*>(malformed.entries[100].data())->mesh=~0u;compare("later_mesh_error_prefix",malformed,false);
    auto bad_matrix=source;reinterpret_cast<DrawEntry*>(bad_matrix.entries[100].data())->matrix=~0u;compare("later_matrix_error_prefix",bad_matrix,false);
    draw_failure=200;const auto failures=pc_prepared_recipe_stats().failed_draws;compare("middle_worker_error_suffix",source,true);check(pc_prepared_recipe_stats().failed_draws==failures+1,"Worker recipe exception boundary untested");draw_failure=0;
    provider_mode=1;compare("fresh_None_colour",source,true);provider_mode=2;compare("fresh_positive_colour_fallback",source,false);provider_mode=0;
    for(unsigned ui=0;ui<4;++ui)for(unsigned soft=0;soft<2;++soft){const enhancements::UiLayerFlushScope layer(ui&1,(ui&2)!=0);const SoftParticleScope particle(soft!=0);compare("TLS_context",source,true);}
    for(bool compact:{false,true}){relay.drain();outrun::render::g_relay_compact_packets=compact;outrun::render::g_relay_coalesce_states=compact;outrun::render::g_relay_defer_constants=compact;
        setup=[&]{const float x[4]{.25f,.5f,.75f,1};relay.set_vertex_shader_constant_f(12,x,1);relay.set_pixel_shader_constant_f(6,x,1);};compare("pending_uniforms_compact_coalescer",source,true);setup={};}
    relay.drain();outrun::render::g_relay_compact_packets=false;outrun::render::g_relay_coalesce_states=false;outrun::render::g_relay_defer_constants=false;
    using Reason=PcPreparedRecipeReason;using PredictionReason=PcPreparedPredictionReason;
    const auto decisions=[](const Result& r,Reason reason){return r.reasons_after.decisions[std::size_t(reason)]-r.reasons_before.decisions[std::size_t(reason)];};
    const auto first_reason=[](const Result& r,PredictionReason reason){return r.reasons_after.first_prediction[std::size_t(reason)]-r.reasons_before.first_prediction[std::size_t(reason)];};
    PcRenderQueue coast_only=source;coast_only.entries.clear();coast_only.matrices.clear();
    for(unsigned n=0;n<source.count;++n){const auto& e=*reinterpret_cast<const DrawEntry*>(source.entries[n].data());
        if(pmt_u32(c.bank(e.resource)->system,e.node)!=0x2au)continue;
        auto copy=source.entries[n];reinterpret_cast<DrawEntry*>(copy.data())->matrix=unsigned(coast_only.entries.size());
        coast_only.entries.push_back(copy);coast_only.matrices.push_back(source.matrices[e.matrix]);}
    coast_only.count=coast_only.capacity=coast_only.matrix_count=coast_only.matrix_capacity=unsigned(coast_only.entries.size());
    setup=[&]{g.pixel().mode=1;g.material().material_flags=(g.material().material_flags&~0x780000u)|0x80000u;};
    const auto incoming=compare("incoming_mode_then_eligible_suffix",coast_only,true);setup={};
    check(first_reason(incoming,PredictionReason::IncomingFixedMode)==1&&decisions(incoming,Reason::FirstPredictionUnknown)==1,"Incoming fixed-mode refusal was not scoped to the first entry");
    check(incoming.reasons_after.scan_stops[std::size_t(PcPreparedScanStop::QueueEnd)]==incoming.reasons_before.scan_stops[std::size_t(PcPreparedScanStop::QueueEnd)]+1,"Successful suffix did not report its queue-end scan stop");
    setup=[&]{g.pixel_shapes=PcPixelShapeCache{};};const auto cold_suffix=compare("cold_first_shape_later_warm_suffix",coast_only,true);setup={};
    check(first_reason(cold_suffix,PredictionReason::ShapeSlotCold)==1,"Cold shape refusal reason differs");
    setup=[&]{g.pixel().mode=1;g.material().material_flags=0x5408u;};const auto persistent=compare("persistent_unknown_bounded_scan",coast_only,false);setup={};
    check(first_reason(persistent,PredictionReason::IncomingFixedMode)==coast_only.count&&decisions(persistent,Reason::FirstPredictionUnknown)==coast_only.count,"Persistent first Unknown was not checked once per entry");
    check(persistent.reasons_after.scanned_nodes==persistent.reasons_before.scanned_nodes&&persistent.reasons_after.phase_samples==persistent.reasons_before.phase_samples,"Persistent first Unknown performed a long scan or sampled phases");
    setup=[&]{g.pixel().mode=5;g.material().material_flags=(g.material().material_flags&~0x780000u)|(5u<<19);g.transform().texture_matrix_eye[1]=1;};
    const auto eye=compare("incoming_texture_eye_then_plain_suffix",coast_only,true);setup={};
    check(decisions(eye,Reason::TextureMatrixEye)==1,"Inherited eye-coordinate refusal blocked a later plain suffix");
    auto other_context=coast_only;reinterpret_cast<DrawEntry*>(other_context.entries[0].data())->colour=33;positive_colour33=true;
    const auto colour=compare("positive_colour_then_other_context",other_context,true);
    check(decisions(colour,Reason::PositiveColourAlternative)==1,"Positive colour was not limited to its exact context");
    auto other_owner=coast_only;auto prefix=coast_only.entries[0];auto& prefix_entry=*reinterpret_cast<DrawEntry*>(prefix.data());prefix_entry.resource=220;prefix_entry.id_high=220u<<16;prefix_entry.colour=33;
    other_owner.entries.insert(other_owner.entries.begin(),prefix);other_owner.matrices.insert(other_owner.matrices.begin(),coast_only.matrices[0]);
    for(unsigned n=0;n<other_owner.entries.size();++n)reinterpret_cast<DrawEntry*>(other_owner.entries[n].data())->matrix=n;
    other_owner.count=other_owner.capacity=other_owner.matrix_count=other_owner.matrix_capacity=unsigned(other_owner.entries.size());
    const auto unrelated=compare("positive_colour_then_unrelated_owner",other_owner,true);positive_colour33=false;
    check(decisions(unrelated,Reason::PositiveColourAlternative)==1,"A refused owner disabled an unrelated owner");
    transport.refuse_reservation=true;const auto pool_refusal=compare("transport_refusal_latches_flush",source,false);transport.refuse_reservation=false;
    check(decisions(pool_refusal,Reason::TransportReservationRefused)==1&&decisions(pool_refusal,Reason::AlreadyBlocked)>0,"Transport refusal did not bound retries");
    transport.refuse_commit=true;const auto commit_refusal=compare("commit_refusal_complete_reference",source,false);transport.refuse_commit=false;
    check(decisions(commit_refusal,Reason::CommitRefused)>0&&decisions(commit_refusal,Reason::Accepted)==0,"Commit refusal was counted as accepted");
    provider_failure=(219u<<16)|148u;const auto provider_error=compare("later_provider_error_prefix",source,false);provider_failure=0;
    check(!provider_error.error.empty()&&decisions(provider_error,Reason::ColourProviderException)==1&&provider_error.reasons_after.flushes==provider_error.reasons_before.flushes+1,"Original provider error did not merge its Flush reasons");
    setup=[&]{g_render_cpu_shape_fast=false;};const auto excluded=compare("shape_disabled_exclusion",source,false);setup={};g_render_cpu_shape_fast=true;
    check(excluded.reasons_after.exclusions[std::size_t(PcPreparedRecipeExclusion::ShapeFastDisabled)]==excluded.reasons_before.exclusions[std::size_t(PcPreparedRecipeExclusion::ShapeFastDisabled)]+1,"Constructor exclusion reason differs");
    const auto retire_controller=[&]{relay.retire_prepared_owners();c.prepared_recipes=nullptr;controller.reset();relay.drain();};
    auto original_bank=c.bank;auto* alias_bank=original_bank(220);
    c.bank=[&,original_bank](unsigned resource)->PcPmtResources*{return resource>=1000&&resource<4096?alias_bank:original_bank(resource);};
    const auto aliases=[&](unsigned number){PcRenderQueue queue=coast_only;queue.entries.clear();queue.matrices.clear();
        for(unsigned n=0;n<number;++n){auto copy=coast_only.entries[0];auto& e=*reinterpret_cast<DrawEntry*>(copy.data());e.resource=1000+n;e.id_high=e.resource<<16;
            queue.entries.push_back(copy);queue.matrices.push_back(coast_only.matrices[0]);}
        queue.entries.insert(queue.entries.end(),coast_only.entries.begin(),coast_only.entries.end());queue.matrices.insert(queue.matrices.end(),coast_only.matrices.begin(),coast_only.matrices.end());
        for(unsigned n=0;n<queue.entries.size();++n)reinterpret_cast<DrawEntry*>(queue.entries[n].data())->matrix=n;
        queue.count=queue.capacity=queue.matrix_count=queue.matrix_capacity=unsigned(queue.entries.size());return queue;};
    const auto alias_only=[&](unsigned resource){auto queue=coast_only;for(auto& bytes:queue.entries){auto& e=*reinterpret_cast<DrawEntry*>(bytes.data());e.resource=resource;e.id_high=resource<<16;}return queue;};
    const auto object_at=reinterpret_cast<const DrawEntry*>(coast_only.entries[0].data())->object;
    const auto original_tag=pmt_u32(alias_bank->system,object_at);const auto arcade_tag=enhancements::ArcadeObjectLightingTag;
    std::memcpy(alias_bank->system.data()+object_at,&arcade_tag,4);retire_controller();
    const auto cheap_queue=aliases(20);const auto cheap_cold=compare("cheap_structural_refusals_then_cold_owner",cheap_queue,true);
    check(decisions(cheap_cold,Reason::StructuralUnsupported)==20&&cheap_cold.after.preparation_failures==cheap_cold.before.preparation_failures&&cheap_cold.after.preparations==cheap_cold.before.preparations+1,"Cheap refusals allocated recipes or blocked a cold eligible owner");
    const auto cheap_repeat=compare("cheap_structural_refusals_repeat",cheap_queue,true);
    check(cheap_repeat.after.preparation_failures==cheap_repeat.before.preparation_failures&&cheap_repeat.after.preparations==cheap_repeat.before.preparations,"Persistent structural refusals repeated metadata preparation");
    std::memcpy(alias_bank->system.data()+object_at,&original_tag,4);
    compare("new_owner_after_structural_context_change",alias_only(3000),true);
    retire_controller();
    const auto object=pmt<PmtObject>(alias_bank->system,object_at);const auto nodes=pmt_node_count(alias_bank->system.data(),alias_bank->system.size(),object);unsigned matrix_at=0;
    for(unsigned n=0;n<nodes;++n){const auto node=pmt<PmtNode>(alias_bank->system,object.nodes+n*sizeof(PmtNode));if(node.flags==0x2au&&node.matrix>=0){matrix_at=object.matrices+unsigned(node.matrix)*64;break;}}
    check(matrix_at!=0,"Deep unsupported control has no world matrix");const auto old_matrix_word=pmt_u32(alias_bank->system,matrix_at);const unsigned nan_word=0x7fc00000u;
    std::memcpy(alias_bank->system.data()+matrix_at,&nan_word,4);
    const auto extreme_queue=aliases(560);const auto first_overflow=compare("negative_memo_fill_and_budget",extreme_queue,false);
    check(controller->rejected_owner_count==512&&first_overflow.after.preparation_failures-first_overflow.before.preparation_failures==528&&decisions(first_overflow,Reason::PreparationMemoCapacity)>0,"Exact negative memo did not fill or bound overflow preparation");
    check(controller->preparation_resume==528,"Overflow did not resume at the first deferred candidate");
    for(unsigned frame=0;frame<2;++frame){const auto progress=compare("negative_memo_deferred_progress",extreme_queue,false);
        check(progress.after.preparation_failures-progress.before.preparation_failures==16&&decisions(progress,Reason::PreparationDeferred)>0,"Overflow progression repeated an earlier failed prefix or exceeded its budget");}
    const auto recovered=compare("negative_memo_cold_owner_eventually_admitted",extreme_queue,true);
    check(recovered.after.preparation_failures==recovered.before.preparation_failures&&controller->preparation_resume==0,"Deferred cursor did not wrap after admitting the cold suffix");
    const auto covered=compare("negative_memo_known_failures_do_not_repeat",aliases(512),true);
    check(covered.after.preparation_failures==covered.before.preparation_failures&&decisions(covered,Reason::PreviouslyRejectedOwner)==512,"Persistent exact negatives repeated failed factory work");
    std::memcpy(alias_bank->system.data()+matrix_at,&old_matrix_word,4);
    compare("new_uncached_owner_after_overflow_context_change",alias_only(3000),true);
    const auto conservative=compare("negative_answer_remains_ordinary_until_retirement",alias_only(1000),false);
    check(decisions(conservative,Reason::PreviouslyRejectedOwner)==coast_only.count&&conservative.after.preparations==conservative.before.preparations,"Negative metadata was treated as a new positive certificate");
    retire_controller();compare("retirement_clears_conservative_negatives",alias_only(1000),true);
    c.bank=std::move(original_bank);retire_controller();compare("restore_primary_owner_after_alias_controls",source,true);
    const auto* owner219=controller->owners[0].get();for(const auto& owner:controller->owners)if(owner&&owner->resource==219)owner219=owner.get();
    check(owner219&&owner219->cpu,"Owned source mutation control has no retained owner");
    const auto material_at=owner219->cpu->meshes[0].material_offsets[0];const auto bias_at=material_at+offsetof(PmtMaterial,layer)+offsetof(PmtLayer,lod_bias);
    auto* bank219=c.bank(219);const auto old_bias=pmt_u32(bank219->system,bias_at);const unsigned changed_bias=0x3e800000u;std::memcpy(bank219->system.data()+bias_at,&changed_bias,4);
    const auto changed_source=compare("source_mutation_latches_and_merges",source,false);std::memcpy(bank219->system.data()+bias_at,&old_bias,4);
    check(decisions(changed_source,Reason::SourceIdentityOrBytesChanged)==1&&decisions(changed_source,Reason::AlreadyBlocked)>0&&controller->retire_requested,"Source mutation did not latch retirement");
    for(unsigned i=0;i<unsigned(Reason::Count);++i)check(std::strcmp(pc_prepared_recipe_reason_name(Reason(i)),"Invalid")!=0,"Decision name missing");
    for(unsigned i=0;i<unsigned(PredictionReason::Count);++i)check(std::strcmp(pc_prepared_prediction_reason_name(PredictionReason(i)),"Invalid")!=0,"Prediction name missing");
    for(unsigned i=0;i<unsigned(PcPreparedScanStop::Count);++i)check(std::strcmp(pc_prepared_scan_stop_name(PcPreparedScanStop(i)),"Invalid")!=0,"Scan-stop name missing");
    for(unsigned i=0;i<unsigned(PcPreparedRecipeExclusion::Count);++i)check(std::strcmp(pc_prepared_recipe_exclusion_name(PcPreparedRecipeExclusion(i)),"Invalid")!=0,"Exclusion name missing");
    check(allocation_proof::rejected==0,"A production anchor or commit allocated after reservation");
    std::printf("Prepared recipe CPU: %u atomic checks; actual shared Flush/factory/common relay, zero post-reservation new attempts\n",checks.load());return 0;
}catch(const std::exception& e){allocation_proof::forbidden=false;std::fprintf(stderr,"Prepared recipe CPU: %s\n",e.what());return 1;}}
