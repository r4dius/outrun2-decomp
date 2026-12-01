#include "platform/gameplay_diagnostics.hpp"
#include "platform/soft_particle_context.hpp"
#include "platform/performance_trials.hpp"
#include "enhancements/performance_overlay.hpp"
// SwitchD3D9Relay: see switch_d3d9_relay.hpp.
#include "enhancements/hud_widescreen.hpp"
#include "switch_d3d9_relay.hpp"
#include "runtime/frame_profile.hpp"   // stutter log keys ev3009 (development)
#include "render/d3d9_state_packet.hpp"
#include "render/typed_policy.hpp"
#include "render/d3d9_compact_packets.hpp"
#include "platform/pc_surface_batch_reference.hpp"
#include "platform/pc_prepared_recipe_replay.hpp"
#ifdef __SWITCH__
#include "runtime/frame_profile.hpp"
#include <algorithm>
#include <cstring>
#include <limits>
#include <stdexcept>
namespace outrun::switch_runtime {
using namespace outrun::platform;
using runtime::frame_profile;
namespace {
constexpr std::size_t Header=16;                          // op, size; the payload stays 16-byte aligned
constexpr std::size_t align16(std::size_t n){return (n+15u)&~std::size_t(15);}
struct Reader {
    const std::uint8_t* p;
    std::uint32_t u(){std::uint32_t v;std::memcpy(&v,p,4);p+=4;return v;}
    std::int32_t i(){return std::int32_t(u());}
    float f(){float v;std::memcpy(&v,p,4);p+=4;return v;}
};
}
SwitchD3D9Relay::SwitchD3D9Relay(SwitchD3D9Device& device):d_(device),ring_(RingSize){
    mutexInit(&mutex_);condvarInit(&wake_);condvarInit(&drained_);mutexInit(&query_mutex_);
    // Cold before start: the actual renderer creates Relay before any queries.
    // An existing/foreign Device query namespace cannot be reconstructed here.
    native_pass_query_scope_known_=device.native_query_namespace_empty();
    device.native_pass_set_source_write_guard(this,&source_write_ready,&source_write_known); // BEFORE worker start
    native_pass_buffer_scope_known_=device.native_pass_source_write_known(); // poisoned/detached namespace stays closed
    // Guard installation is AFTER all fallible member initialization. No
    // throwing operation follows it; start() is a separate fully-owned phase.
}
SwitchD3D9Relay::~SwitchD3D9Relay(){
    if(!started_){native_transport_.detach_scene();d_.native_pass_clear_source_write_guard(this);return;}
    try{if(prepared_pool_.has_leases())retire_prepared_owners();else drain();}catch(...){}
    // Scheduler detach must run while this distinct Relay is still alive and
    // able to settle callbacks. Later publication retires see a tombstone.
    native_transport_.detach_scene();
    d_.native_pass_clear_source_write_guard(this);
    quit_.store(true,std::memory_order_seq_cst);
    mutexLock(&mutex_);condvarWakeAll(&wake_);mutexUnlock(&mutex_);
    threadWaitForExit(&thread_);threadClose(&thread_);
}
bool SwitchD3D9Relay::start(std::string& error){
    // Core 1 (the asset reader's core, idle in a race), one step above its priority.
    if(R_FAILED(threadCreate(&thread_,&SwitchD3D9Relay::worker_entry,this,nullptr,0x40000,0x2b,1))){
        native_pass_worker_failure_.store(true,std::memory_order_release);
        error="cannot start the render thread";return false;
    }
    if(R_FAILED(threadStart(&thread_))){
        threadClose(&thread_); // a created-but-not-started native thread still owns storage
        native_pass_worker_failure_.store(true,std::memory_order_release);
        error="cannot start the render thread";return false;
    }
    started_=true;return true;
}
void SwitchD3D9Relay::worker_entry(void* self){
    g_pc_device_worker=true;
    static_cast<SwitchD3D9Relay*>(self)->worker_loop();
}
void SwitchD3D9Relay::worker_loop(){
    std::uint64_t done=done_.load(std::memory_order_relaxed);
    for(;;){
        enhancements::performance_core_poll();
        std::uint64_t pub=published_.load(std::memory_order_acquire);
        if(pub==done){
            const auto policy=g_relay_idle_policy.load(std::memory_order_relaxed);
            const auto idle=policy==1u?armGetSystemTick():0ull;
            for(unsigned spin=0;spin<20000u&&pub==done&&!quit_.load(std::memory_order_relaxed);++spin){
                if(policy==2u||(policy==1u&&(spin&31u)==0u&&armGetSystemTick()-idle>=384u))break;
                pub=published_.load(std::memory_order_acquire);
            }
            if(pub==done){
                mutexLock(&mutex_);
                sleeping_.store(true,std::memory_order_seq_cst);
                while((pub=published_.load(std::memory_order_seq_cst))==done&&!quit_.load(std::memory_order_seq_cst))
                    condvarWait(&wake_,&mutex_);
                sleeping_.store(false,std::memory_order_relaxed);
                mutexUnlock(&mutex_);
                if(pub==done)return;                          // quit
            }
        }
        while(done<pub){
            const auto remaining=std::min<std::uint64_t>(pub-done,RingSize-done%RingSize);
            const std::uint8_t* p=ring_.data()+done%RingSize;
            if(remaining<Header){
                if(!failed_.load()){failure_="render thread: truncated packet header";native_pass_worker_failure_.store(true,std::memory_order_release);failed_.store(true,std::memory_order_release);}
                done=pub;done_.store(done,std::memory_order_release);break;
            }
            std::uint32_t size;std::memcpy(&size,p+4,4);
            if(size<Header||size%16u||size>remaining){
                if(!failed_.load()){failure_="render thread: invalid packet/ring bounds";native_pass_worker_failure_.store(true,std::memory_order_release);failed_.store(true,std::memory_order_release);}
                done=pub;done_.store(done,std::memory_order_release);break;
            }
            try{execute(p);}
            catch(const std::exception& e){if(!failed_.load()){failure_=e.what();native_pass_worker_failure_.store(true,std::memory_order_release);failed_.store(true,std::memory_order_release);}}
            catch(...){if(!failed_.load()){failure_="render thread: unknown failure";native_pass_worker_failure_.store(true,std::memory_order_release);failed_.store(true,std::memory_order_release);}}
            done+=size;
            done_.store(done,std::memory_order_release);
        }
        // Caught up: wake a drain() asleep on it (the fence orders done_ before draining_, as its
        // draining_ store before its done_ load).
        std::atomic_thread_fence(std::memory_order_seq_cst);
        if(draining_.load(std::memory_order_relaxed)){mutexLock(&mutex_);condvarWakeOne(&drained_);mutexUnlock(&mutex_);}
    }
}
void SwitchD3D9Relay::wait_space(std::uint64_t needed){
    if(write_+needed-done_.load(std::memory_order_acquire)<=RingSize)return;
    publish(true);                                       // the worker is a ring behind
    const std::uint64_t t0=OR2_PROFILE_TICK();
    {OR2_PERF_WAIT("Switch relay ring wait");
     while(write_+needed-done_.load(std::memory_order_acquire)>RingSize)svcSleepThread(0);}
    ++stats_.waits;stats_.wait_ticks+=OR2_PROFILE_TICK()-t0;
    // stutter log "ev3009:1": the main thread waited for ring space (development)
    if(outrun::runtime::frame_profile_hitches())outrun::runtime::hitch_frame().add(outrun::runtime::profile_key(outrun::runtime::ProfileEvent,3009u,1u),OR2_PROFILE_TICK()-t0);
}
std::uint8_t* SwitchD3D9Relay::reserve(Op op,std::size_t payload){flush_uniforms();flush_batch();return reserve_ring(op,payload);}
void SwitchD3D9Relay::flush_uniforms(){
    stats_.uniforms_elided+=pending_vs_.flush([&](unsigned start,unsigned count){
        auto* p=batched(OpVsConst,16u+std::size_t(count)*16u);const std::uint32_t h[]{start,count};
        std::memcpy(p,h,8);std::memcpy(p+16,vs_constants[start].data(),std::size_t(count)*16u);
    });
    stats_.uniforms_elided+=pending_ps_.flush([&](unsigned start,unsigned count){
        auto* p=batched(OpPsConst,16u+std::size_t(count)*16u);const std::uint32_t h[]{start,count};
        std::memcpy(p,h,8);std::memcpy(p+16,ps_constants[start].data(),std::size_t(count)*16u);
    });
}
void SwitchD3D9Relay::finish_state_record(){
    if(batch_compact_&&render::g_relay_coalesce_states)if(const auto bytes=state_coalescer_.finish<Op>(batch_)){
        --stats_.packets;stats_.bytes-=bytes;++stats_.state_elided;
    }
}
std::uint8_t* SwitchD3D9Relay::batched(Op op,std::size_t payload){
    finish_state_record();
    const bool compact=render::g_relay_compact_packets;
    if(!batch_.empty()&&batch_compact_!=compact)flush_batch();
    batch_compact_=compact;
    const std::size_t size=compact?render::d3d9_compact_size(op,payload):align16(Header+payload);
    if(batch_.size()+size>(64u<<10))flush_batch();
    std::uint8_t* p=batch_.append(size,render::g_relay_batch_reuse);
    if(compact){
        if(render::g_relay_coalesce_states)state_coalescer_.remember(op,batch_.size()-size,size);
        const bool context=!render::d3d9_plain_state(op);
        ++stats_.packets;stats_.bytes+=size;last_recorded_op_=op;
        return render::d3d9_compact_header(p,op,payload,context?enhancements::ui_layer_context():0u,context?std::uint32_t(platform::g_pc_soft_particles):0u);
    }
    const bool context=!render::g_relay_context_fast||!render::d3d9_plain_state(op);
    const std::uint32_t head[4]{op,std::uint32_t(size),context?enhancements::ui_layer_context():0u,context?std::uint32_t(platform::g_pc_soft_particles):0u};std::memcpy(p,head,sizeof head);
    ++stats_.packets;stats_.bytes+=size;
    last_recorded_op_=op;return p+Header;
}
void SwitchD3D9Relay::flush_batch(){
    finish_state_record();
    if(batch_.empty())return;
    if(batch_compact_){
        const auto size=std::uint32_t(batch_.size());auto* p=reserve_ring(OpCompactBatch,4u+size);
        std::memcpy(p,&size,4);std::memcpy(p+4,batch_.data(),size);batch_.clear();state_coalescer_.reset();return;
    }
    auto* p=reserve_ring(OpBatch,batch_.size());std::memcpy(p,batch_.data(),batch_.size());batch_.clear();state_coalescer_.reset();
}
std::uint8_t* SwitchD3D9Relay::reserve_ring(Op op,std::size_t payload){
    const std::size_t size=align16(Header+payload);
    if(size>RingSize/2u)throw std::runtime_error("render thread: packet larger than the ring");
    std::size_t at=std::size_t(write_%RingSize);
    if(at+size>RingSize){                                // the packet does not fit before the end: pad to it
        const std::uint32_t pad[2]{OpPad,std::uint32_t(RingSize-at)};
        wait_space(pad[1]);
        std::memcpy(ring_.data()+at,pad,8);write_+=pad[1];publish(true);at=0;
    }
    wait_space(size);
    std::uint8_t* p=ring_.data()+at;
    // Use the existing header padding: no extra packet, allocation or wait.
    const bool context=op!=OpCompactBatch&&(!render::g_relay_context_fast||(!render::d3d9_plain_state(op)&&op!=OpBatch));
    const std::uint32_t head[4]{op,std::uint32_t(size),context?enhancements::ui_layer_context():0u,context?std::uint32_t(platform::g_pc_soft_particles):0u};std::memcpy(p,head,sizeof head);
    write_+=size;
    if(op==OpCompactBatch)stats_.bytes+=size-(payload-4u);
    else if(op!=OpBatch){++stats_.packets;stats_.bytes+=size;}else stats_.bytes+=Header;   // a batch's packets are counted by batched()
    last_recorded_op_=op;return p+Header;
}
void SwitchD3D9Relay::publish(bool force){
    if(write_==last_published_||(!force&&write_-last_published_<(render::g_relay_grouped_publish?1024u:8192u)))return;
    last_published_=write_;
    ++stats_.publications;
    published_.store(write_,std::memory_order_seq_cst);
    if(sleeping_.load(std::memory_order_seq_cst)){++stats_.wakeups;mutexLock(&mutex_);condvarWakeOne(&wake_);mutexUnlock(&mutex_);}
}
void SwitchD3D9Relay::drain(){
    flush_uniforms();
    last_recorded_op_=~0u;
    flush_batch();publish(true);
    if(done_.load(std::memory_order_acquire)!=write_){
        const std::uint64_t t0=OR2_PROFILE_TICK();
        // A short spin for a nearly done replay, then asleep until the render thread catches up: the
        // wait is mostly the previous frame's present (vertical sync), a whole core spun.
        const std::uint64_t s0=armGetSystemTick();   // 19.2 MHz: 384 ticks = 20 us
        {OR2_PERF_WAIT("Switch relay drain wait");
        while(done_.load(std::memory_order_acquire)!=write_){
            if(armGetSystemTick()-s0<384u){svcSleepThread(0);continue;}
            OR2_PERF_WAIT("Switch relay drain sleep");
            mutexLock(&mutex_);
            draining_.store(true,std::memory_order_seq_cst);
            while(done_.load(std::memory_order_seq_cst)!=write_)condvarWait(&drained_,&mutex_);
            draining_.store(false,std::memory_order_relaxed);
            mutexUnlock(&mutex_);
            break;
        }}
        ++stats_.waits;stats_.wait_ticks+=OR2_PROFILE_TICK()-t0;
        // stutter log "ev3009:2": the main thread waited for the worker to drain (a sync, development)
        if(outrun::runtime::frame_profile_hitches())outrun::runtime::hitch_frame().add(outrun::runtime::profile_key(outrun::runtime::ProfileEvent,3009u,2u),OR2_PROFILE_TICK()-t0);
    }
    // The device's draw time of the replayed packets, in the frame profile of the main thread.
    if(const auto t=g_pc_device_worker_ticks.exchange(0,std::memory_order_relaxed))
        frame_profile().add(runtime::profile_key(runtime::ProfileRenderer,0,runtime::ProfDeviceDraw),t);
    if(failed_.load(std::memory_order_acquire)){
        auto prepared=prepared_draw_error_;prepared_draw_error_=nullptr;
        failed_.store(false);
        if(prepared){
            try{std::rethrow_exception(prepared);}
            catch(const std::exception& error){throw std::runtime_error(error.what());}
            catch(...){throw std::runtime_error("render thread: unknown failure");}
        }
        throw std::runtime_error(failure_);}
}
// Development: the caller of the last sync (stutter log ev3018:<return address - relay_sync_anchor>).
void relay_sync_anchor(){}
void SwitchD3D9Relay::sync(){
    ++stats_.syncs;
    const bool timed=outrun::runtime::frame_profile_hitches();const std::uint64_t t0=timed?OR2_PROFILE_TICK():0u;
    drain();
    if(timed){
        const auto from=reinterpret_cast<std::uintptr_t>(__builtin_return_address(0))-reinterpret_cast<std::uintptr_t>(&relay_sync_anchor);
        outrun::runtime::hitch_frame().add(outrun::runtime::profile_key(outrun::runtime::ProfileEvent,3018u,std::uint32_t(from)&0xffffffu),OR2_PROFILE_TICK()-t0);
    }
}
void SwitchD3D9Relay::frame_begun(std::uint32_t pc_w,std::uint32_t pc_h){
    last_recorded_op_=~0u;
    if constexpr(!render::typed::native_renderer_required){
        const std::uint32_t full[6]{0,0,pc_w?pc_w:640u,pc_h?pc_h:480u,0,0x3f800000u};
        PcD3D9Device::set_viewport(full);
    }
    colour_target_=SwitchD3D9Device::BackBuffer;depth_target_=SwitchD3D9Device::DepthBuffer;
    frame_active_=true;
}
void SwitchD3D9Relay::enqueue(std::function<void()> fn){
    auto* heap=new std::function<void()>(std::move(fn));
    auto* p=reserve(OpCall,sizeof heap);std::memcpy(p,&heap,sizeof heap);publish(true);
}
void SwitchD3D9Relay::enqueue_raw(void (*fn)(void*),void* argument){
    auto* p=reserve(OpRawCall,sizeof fn+sizeof argument);std::memcpy(p,&fn,sizeof fn);std::memcpy(p+sizeof fn,&argument,sizeof argument);publish(true);
}

// ---- replay (core 1) ----
void SwitchD3D9Relay::execute(const std::uint8_t* packet){
    std::uint32_t op;std::memcpy(&op,packet,4);
    if(op==OpPad)return;   // padding has no draw context
    if(op==OpCompactBatch){
        std::uint32_t size,bytes;std::memcpy(&size,packet+4,4);std::memcpy(&bytes,packet+Header,4);
        if(size<Header+4u||bytes>size-Header-4u)throw std::runtime_error("Invalid compact batch bounds");
        render::d3d9_replay_compact<Op>(d_,packet+Header+4,bytes,[this](const std::uint8_t* draw){execute(draw);});return;
    }
    if(render::g_relay_context_fast){
        if(op==OpBatch){std::uint32_t size;std::memcpy(&size,packet+4,4);
            for(const std::uint8_t* q=packet+Header;q<packet+size;){std::uint32_t n;std::memcpy(&n,q+4,4);execute(q);q+=n;}
            return;
        }
        if(render::d3d9_replay_plain_state(d_,Op(op),packet+Header))return;
    }
    const platform::gameplay_diag::ReplayScope diagnostic_replay;
    std::uint32_t ui;std::memcpy(&ui,packet+8,4);
    const enhancements::UiLayerFlushScope layer((ui&1u)!=0,(ui&2u)!=0);   // restore even when replay throws
    std::uint32_t soft;std::memcpy(&soft,packet+12,4);
    const platform::SoftParticleScope particles(soft!=0);
    Reader r{packet+Header};
    auto& d=d_;
    switch(op){
    case OpPad:break;
    case OpPreparedRecipe:{
        std::uint32_t bytes;std::memcpy(&bytes,packet+4,4);
        if(bytes!=align16(Header+sizeof(PcPreparedRecipeToken))){
            pc_prepared_recipe_note_failed_packet();throw std::runtime_error("Invalid prepared recipe packet size");}
        PcPreparedRecipeToken token;std::memcpy(&token,packet+Header,sizeof token);
        const auto* frame=prepared_pool_.get(token);
        if(!frame){pc_prepared_recipe_note_failed_packet();throw std::runtime_error("Invalid prepared recipe token");}
        const auto result=pc_replay_prepared_recipe(d,*frame,[&](std::exception_ptr error)noexcept{
            // Retain the first error without allocating on the worker. Format
            // it only after drain has consumed the complete ordered suffix.
            if(!failed_.load()){prepared_draw_error_=error;native_pass_worker_failure_.store(true,std::memory_order_release);failed_.store(true,std::memory_order_release);}
        });
        prepared_pool_.completed(token,result.draws,result.failed_draws);break;}
    case OpSurfaceBatch:{
        std::uint32_t size;std::memcpy(&size,packet+4,4);PcSurfaceBatch batch;
        if(size<Header||size>RingSize/2u||!pc_surface_batch_detail::read_inline_validated_transport(packet+Header,size-Header,batch))
            throw std::runtime_error("Invalid inline surface batch");
        if(!g_surface_batches_native.load(std::memory_order_relaxed)||!d.try_draw_surface_batch(batch))
            if(!pc_draw_surface_batch_reference(d,batch))throw std::runtime_error("Invalid surface batch reference replay");
        break;}
    case OpAddRef:d.add_ref(r.u());break;
    case OpRelease:d.release(r.u());break;
    case OpBatch:{std::uint32_t size;std::memcpy(&size,packet+4,4);
        for(const std::uint8_t* q=packet+Header;q<packet+size;){std::uint32_t n;std::memcpy(&n,q+4,4);execute(q);q+=n;}
        break;}
    case OpRenderState:{const auto s=r.u();d.set_render_state(s,r.u());break;}
    case OpTexture:{const auto s=r.u();d.set_texture(s,r.u());break;}
    case OpStageState:{const auto s=r.u(),t=r.u();d.set_texture_stage_state(s,t,r.u());break;}
    case OpSamplerState:{const auto s=r.u(),t=r.u();d.set_sampler_state(s,t,r.u());break;}
    case OpDeclaration:d.set_vertex_declaration(r.u());break;
    case OpVertexShader:d.set_vertex_shader(r.u());break;
    case OpPixelShader:d.set_pixel_shader(r.u());break;
    case OpStream:{const auto s=r.u(),b=r.u(),o=r.u();d.set_stream_source(s,b,o,r.u());break;}
    case OpIndices:d.set_indices(r.u());break;
    case OpFvf:d.set_fvf(r.u());break;
    case OpTransform:{const auto s=r.u();r.p+=12;d.set_transform(s,reinterpret_cast<const float*>(r.p));break;}
    case OpLight:{const auto i=r.u();r.p+=12;d.set_light(i,reinterpret_cast<const std::uint32_t*>(r.p));break;}
    case OpLightEnable:{const auto i=r.u();d.light_enable(i,r.u());break;}
    case OpMaterial:d.set_material(reinterpret_cast<const float*>(r.p));break;
    case OpVsConst:{const auto s=r.u(),n=r.u();r.p+=8;d.set_vertex_shader_constant_f(s,reinterpret_cast<const float*>(r.p),n);break;}
    case OpPsConst:{const auto s=r.u(),n=r.u();r.p+=8;d.set_pixel_shader_constant_f(s,reinterpret_cast<const float*>(r.p),n);break;}
    case OpViewport:d.set_viewport(reinterpret_cast<const std::uint32_t*>(r.p));break;
    case OpRenderTarget:{const auto i=r.u();d.set_render_target(i,r.u());break;}
    case OpDepthSurface:d.set_depth_stencil_surface(r.u());break;
    case OpClear:{const auto fl=r.u(),c=r.u();const float z=r.f();d.clear(fl,c,z,r.u());break;}
    case OpDip:{const auto t=r.u();const auto b=r.i();const auto mi=r.u(),v=r.u(),s=r.u();d.draw_indexed_primitive(t,b,mi,v,s,r.u());break;}
    case OpDpUp:{const auto t=r.u(),c=r.u(),st=r.u();r.p+=4;d.draw_primitive_up(t,c,r.p,st);break;}
    case OpDipUp:{
        const auto t=r.u(),mv=r.u(),v=r.u(),c=r.u(),fmt=r.u(),st=r.u(),ib=r.u();r.p+=4;
        const std::uint8_t* idx=r.p;const std::uint8_t* vtx=r.p+align16(ib);
        d.draw_indexed_primitive_up(t,mv,v,c,idx,fmt,vtx,st);break;}
    case OpStretch:{
        const auto src=r.u(),dst=r.u(),filter=r.u(),flags=r.u();
        std::int32_t a[4],b[4];for(auto& x:a)x=r.i();for(auto& x:b)x=r.i();
        if(flags&4u){d.stretch_rect_twice(src,std::uint32_t(a[0]),std::uint32_t(a[1]),dst);break;}   // a = the intermediate size
        d.stretch_rect(src,(flags&1u)?a:nullptr,dst,(flags&2u)?b:nullptr,filter);break;}
    case OpQueryIssue:{
        const auto q=r.u(),flags=r.u(),issue=r.u();d.query_issue(q,flags);
        if(flags&2u){const double density=d.occlusion_sample_density();
            mutexLock(&query_mutex_);density_=density;density_known_=true;mutexUnlock(&query_mutex_);}
        worker_issue_[q]=issue;
        if(flags&1u)worker_ended_.push_back({q,issue});
        resolve_ended_queries(d);
        break;}
    case OpDeferComposite:{const auto texture=r.u(),src=r.u();(void)d.defer_additive_composite(texture,src,2u);break;}
    case OpCreateQuery:r.u();(void)d.create_occlusion_query();break;
    case OpQueryPoll:{
        const auto q=r.u(),issue=r.u();std::uint32_t samples=0;const auto status=d.query_get_data(q,samples);
        mutexLock(&query_mutex_);query_answers_[q]={issue,status,samples};mutexUnlock(&query_mutex_);break;}
    case OpSpriteTransform:d.sprite()->set_transform(reinterpret_cast<const float*>(r.p));break;
    case OpSpriteBegin:d.sprite()->begin(r.u());break;
    case OpSpriteDraw:{
        const auto tex=r.u(),colour=r.u(),flags=r.u();r.u();
        std::int32_t rect[4];for(auto& x:rect)x=r.i();
        float c[3],p[3];for(auto& x:c)x=r.f();for(auto& x:p)x=r.f();
        d.sprite()->draw(tex,(flags&1u)?rect:nullptr,(flags&2u)?c:nullptr,(flags&4u)?p:nullptr,colour);break;}
    case OpSpriteEnd:d.sprite()->end();break;
    case OpRawCall:{void (*fn)(void*);void* argument;std::memcpy(&fn,r.p,sizeof fn);std::memcpy(&argument,r.p+sizeof fn,sizeof argument);fn(argument);break;}
    case OpCall:{std::function<void()>* fn;std::memcpy(&fn,r.p,sizeof fn);
        struct Free{std::function<void()>* f;~Free(){delete f;}} free{fn};(*fn)();break;}
    default:throw std::runtime_error("render thread: unknown packet");
    }
}

// ---- recording (core 0) ----
PcPreparedRecipeSupport SwitchD3D9Relay::prepared_recipe_support()const noexcept{
    if(!started_||shadow_only_||!prepared_pool_.namespace_cookie()||!d_.state_mirror()||
       !(d_.prepared_recipe_support().flags&PcPreparedRecipeStateSettersNoThrow))return {};
    return {PcPreparedRecipeStateSettersNoThrow|PcPreparedRecipeOwnedTransport,
        const_cast<SwitchD3D9Relay*>(this),prepared_pool_.namespace_cookie()};
}
bool SwitchD3D9Relay::register_owner(const std::shared_ptr<PcPreparedRecipeOwner>& owner,
        const std::uint32_t* handles,std::size_t count){
    if(!prepared_recipe_support().transport)return false;
    try{batch_.reserve_storage(64u<<10);}catch(const std::bad_alloc&){return false;}
    flush_uniforms();flush_batch();
    const auto acquired=prepared_pool_.register_owner(owner,this,
        [](void* target,std::uint32_t handle){auto& relay=*static_cast<SwitchD3D9Relay*>(target);
            auto* out=relay.reserve_ring(OpAddRef,4);std::memcpy(out,&handle,4);},
        [](void* target,std::uint32_t handle)noexcept{auto& relay=*static_cast<SwitchD3D9Relay*>(target);
            // Fixed-size raw ring commands cannot allocate. Publication is
            // performed by the enclosing operation after lease accounting.
            try{auto* out=relay.reserve_ring(OpRelease,4);std::memcpy(out,&handle,4);}
            catch(...){if(!relay.prepared_release_failure_)relay.prepared_release_failure_=std::current_exception();}},handles,count);
    publish(true);
    if(prepared_release_failure_){auto error=prepared_release_failure_;prepared_release_failure_=nullptr;std::rethrow_exception(error);}
    return acquired;
}
bool SwitchD3D9Relay::reserve_prepared(const std::shared_ptr<const PcPreparedRecipeOwner>& owner,
        std::uint32_t maximum_count,PcPreparedRecipeToken& token){
    if(!prepared_recipe_support().transport||!prepared_pool_.reserve(owner,maximum_count,token))return false;
    // Allocate before consuming any pending uniform/state bits. Failure leaves
    // their complete original prefix available to the ordinary path.
    try{batch_.reserve_storage(64u<<10);}catch(const std::bad_alloc&){prepared_pool_.cancel(token);return false;}
    try{flush_uniforms();flush_batch();}catch(...){prepared_pool_.cancel(token);throw;}
    return true;
}
bool SwitchD3D9Relay::commit_prepared(PcPreparedRecipeToken token,const PcPreparedRecipeFrameView& view){
    if(!prepared_pool_.stage(token,view)){prepared_pool_.cancel(token);return false;}
    // Staged frames become consumer-visible only after the ring token exists.
    try{
        auto* out=reserve(OpPreparedRecipe,sizeof token);std::memcpy(out,&token,sizeof token);
    }catch(...){prepared_pool_.cancel(token);throw;}
    prepared_pool_.publish(token);publish(!render::g_relay_grouped_publish);return true;
}
void SwitchD3D9Relay::retire_prepared_owners(){
    if(!prepared_pool_.has_leases()&&!prepared_release_failure_){prepared_pool_.invalidate_namespace();return;}
    std::exception_ptr failure;
    try{drain();}catch(...){failure=std::current_exception();}
    prepared_pool_.retire_leases();
    try{drain();}catch(...){if(!failure)failure=std::current_exception();}
    prepared_pool_.invalidate_namespace();
    if(!failure)failure=prepared_release_failure_;prepared_release_failure_=nullptr;
    if(failure)std::rethrow_exception(failure);
}
// A set to the value already set makes no packet (the relay's state is the device's).
// The typed draws read producer state and submit final parameters to the backend. Only the
// compatibility renderer needs a second copy of fixed-function and shader constant state.
void SwitchD3D9Relay::set_render_state(std::uint32_t s,std::uint32_t v){
    if(!shadow_only_&&s<render.size()&&render[s]==v)return;
    PcD3D9StateDevice::set_render_state(s,v);if(!render::typed::native_renderer_required&&!shadow_only_)batch_words(OpRenderState,s,v);}
void SwitchD3D9Relay::set_texture(std::uint32_t s,std::uint32_t t){
    t=pc_texture_redirect(t);   // Port: TEXTURES changed in a race (pc_d3d9.hpp)
    if(!shadow_only_&&s<textures.size()&&textures[s]==t)return;
    PcD3D9StateDevice::set_texture(s,t);if(!shadow_only_)batch_words(OpTexture,s,t);}
void SwitchD3D9Relay::set_texture_stage_state(std::uint32_t s,std::uint32_t t,std::uint32_t v){
    if(!shadow_only_&&s<stage.size()&&t<stage[0].size()&&stage[s][t]==v)return;
    PcD3D9StateDevice::set_texture_stage_state(s,t,v);if(!render::typed::native_renderer_required&&!shadow_only_)batch_words(OpStageState,s,t,v);}
void SwitchD3D9Relay::set_sampler_state(std::uint32_t s,std::uint32_t t,std::uint32_t v){
    if(!shadow_only_&&s<sampler.size()&&t<sampler[0].size()&&sampler[s][t]==v)return;
    PcD3D9StateDevice::set_sampler_state(s,t,v);if(!render::typed::native_renderer_required&&!shadow_only_)batch_words(OpSamplerState,s,t,v);}
void SwitchD3D9Relay::set_vertex_declaration(std::uint32_t v){if(declaration==v)return;PcD3D9StateDevice::set_vertex_declaration(v);batch_words(OpDeclaration,v);}
void SwitchD3D9Relay::set_vertex_shader(std::uint32_t v){if(vertex_shader==v)return;PcD3D9StateDevice::set_vertex_shader(v);batch_words(OpVertexShader,v);}
void SwitchD3D9Relay::set_pixel_shader(std::uint32_t v){if(pixel_shader==v)return;PcD3D9StateDevice::set_pixel_shader(v);batch_words(OpPixelShader,v);}
void SwitchD3D9Relay::set_stream_source(std::uint32_t s,std::uint32_t b,std::uint32_t o,std::uint32_t st){
    if(s<streams.size()){const auto& current=streams[s];if(current.buffer==b&&current.offset==o&&current.stride==st)return;}
    PcD3D9StateDevice::set_stream_source(s,b,o,st);batch_words(OpStream,s,b,o,st);}
void SwitchD3D9Relay::set_indices(std::uint32_t b){if(indices==b)return;PcD3D9StateDevice::set_indices(b);batch_words(OpIndices,b);}
void SwitchD3D9Relay::set_fvf(std::uint32_t v){if(fvf_==v)return;PcD3D9StateDevice::set_fvf(v);batch_words(OpFvf,v);}
void SwitchD3D9Relay::set_transform(std::uint32_t state,const float m[16]){
    // The shadow already represents every queued setter, including draws not yet replayed.
    // Bitwise equality preserves signed zero and NaN payloads in the D3D state.
    const auto* current=state==0x100u?&transform_world:state==2u?&transform_view:state==3u?&transform_proj:nullptr;
    if(current&&std::memcmp(current->data(),m,64)==0)return;
    PcD3D9StateDevice::set_transform(state,m);
    if constexpr(render::typed::native_renderer_required)return;
    auto* p=batched(OpTransform,16+64);std::memcpy(p,&state,4);std::memcpy(p+16,m,64);}
void SwitchD3D9Relay::set_light(std::uint32_t i,const std::uint32_t* l){
    if(i<lights.size()&&std::memcmp(lights[i].data(),l,26*4)==0)return;
    PcD3D9StateDevice::set_light(i,l);
    if constexpr(render::typed::native_renderer_required)return;
    auto* p=batched(OpLight,16+26*4);std::memcpy(p,&i,4);std::memcpy(p+16,l,26*4);}
void SwitchD3D9Relay::light_enable(std::uint32_t i,std::uint32_t on){
    if(i<light_on.size()&&light_on[i]==on)return;
    PcD3D9StateDevice::light_enable(i,on);
    if constexpr(!render::typed::native_renderer_required)batch_words(OpLightEnable,i,on);}
void SwitchD3D9Relay::set_material(const float m[17]){
    if(std::memcmp(material.data(),m,17*4)==0)return;
    PcD3D9StateDevice::set_material(m);
    if constexpr(render::typed::native_renderer_required)return;
    auto* p=batched(OpMaterial,17*4);std::memcpy(p,m,17*4);}
void SwitchD3D9Relay::set_vertex_shader_constant_f(std::uint32_t start,const float* data,std::uint32_t n){
    // The PC relay's filter (src/render/d3d9_relay.cpp): a range the render thread already holds
    // is not sent again (the game sets the same constants per material, 11-02).
    if(n&&start+n<=vs_constants.size()&&std::memcmp(vs_constants[start].data(),data,std::size_t(n)*16)==0)return;
    PcD3D9StateDevice::set_vertex_shader_constant_f(start,data,n);
    if constexpr(render::typed::native_renderer_required)return;
    static_assert(std::tuple_size_v<decltype(vs_constants)> == 256);
    if(render::g_relay_defer_constants&&n&&start<vs_constants.size()&&n<=vs_constants.size()-start){pending_vs_.mark(start,n);return;}
    auto* p=batched(OpVsConst,16+std::size_t(n)*16);const std::uint32_t h[2]{start,n};std::memcpy(p,h,8);
    if(n)std::memcpy(p+16,data,std::size_t(n)*16);}
void SwitchD3D9Relay::set_pixel_shader_constant_f(std::uint32_t start,const float* data,std::uint32_t n){
    // The PC relay's filter (src/render/d3d9_relay.cpp): a range the render thread already holds
    // is not sent again (the game sets the same constants per material, 11-02).
    if(n&&start+n<=ps_constants.size()&&std::memcmp(ps_constants[start].data(),data,std::size_t(n)*16)==0)return;
    PcD3D9StateDevice::set_pixel_shader_constant_f(start,data,n);
    if constexpr(render::typed::native_renderer_required)return;
    static_assert(std::tuple_size_v<decltype(ps_constants)> == 8);
    if(render::g_relay_defer_constants&&n&&start<ps_constants.size()&&n<=ps_constants.size()-start){pending_ps_.mark(start,n);return;}
    auto* p=batched(OpPsConst,16+std::size_t(n)*16);const std::uint32_t h[2]{start,n};std::memcpy(p,h,8);
    if(n)std::memcpy(p+16,data,std::size_t(n)*16);}
void SwitchD3D9Relay::set_viewport(const std::uint32_t v[6]){
    PcD3D9Device::set_viewport(v);
    auto* p=reserve(OpViewport,24);std::memcpy(p,v,24);publish();}
void SwitchD3D9Relay::set_render_target(std::uint32_t index,std::uint32_t surface){
    if(index==0u&&surface)colour_target_=surface;
    words(OpRenderTarget,index,surface);}
void SwitchD3D9Relay::set_depth_stencil_surface(std::uint32_t surface){depth_target_=surface;words(OpDepthSurface,surface);}
void SwitchD3D9Relay::clear(std::uint32_t flags,std::uint32_t colour,float z,std::uint32_t stencil){
    std::uint32_t zu;std::memcpy(&zu,&z,4);
    const std::array<std::uint32_t,4> key{flags,colour,zu,stencil};
    if(g_relay_coalesce_clear&&last_recorded_op_==OpClear&&last_clear_==key){++stats_.clear_elided;return;}
    words(OpClear,flags,colour,zu,stencil);last_clear_=key;publish(true);}
std::uint32_t SwitchD3D9Relay::draw_indexed_primitive(std::uint32_t type,std::int32_t base,std::uint32_t min_index,std::uint32_t vertices,
                                                      std::uint32_t start,std::uint32_t count){
    const outrun::platform::gameplay_diag::DrawScope diagnostic_draw(count);if(!diagnostic_draw){return 0u;}
    diagnostic_draw_bindings();

    flush_uniforms();
    batch_words(OpDip,type,std::uint32_t(base),min_index,vertices,start,count);   // with its state changes
    flush_batch();publish(!render::g_relay_grouped_publish);
    return 0u;                                            // the game does not read the HRESULT
}
bool SwitchD3D9Relay::try_draw_surface_batch(const PcSurfaceBatch& batch){
    const auto bytes=pc_surface_batch_inline_size(batch.record_count,batch.index_count);
    if(!bytes||bytes>RingSize/2u-Header||!pc_surface_batch_valid(batch))return false;
    if constexpr(gameplay_diag::Built)if(gameplay_diag::track_resources.load(std::memory_order_relaxed))return false;
    bool allowed=true;
    for(unsigned draw=0;draw<batch.record_count;++draw){
        const gameplay_diag::DrawScope scope(batch.ranges[draw].primitives);allowed=bool(scope)&&allowed;
    }
    if(!allowed)return true;
    auto* destination=reserve(OpSurfaceBatch,bytes);
    pc_surface_batch_detail::write_validated(destination,bytes,batch);
    publish(!render::g_relay_grouped_publish);return true;
}
namespace {
std::uint32_t up_vertices(std::uint32_t type,std::uint32_t count){
    return type==1?count:type==2?count*2u:type==3?count+1u:type==4?count*3u:(type==5||type==6)?count+2u:0u;}
}
void SwitchD3D9Relay::draw_primitive_up(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride){
    const outrun::platform::gameplay_diag::DrawScope diagnostic_draw(count);if(!diagnostic_draw){return;}
    diagnostic_draw_bindings();

    if(!data||!count)return;
    const std::size_t bytes=std::size_t(up_vertices(type,count))*stride;
    auto* p=reserve(OpDpUp,16+bytes);const std::uint32_t h[3]{type,count,stride};std::memcpy(p,h,12);
    if(bytes)std::memcpy(p+16,data,bytes);
    publish(!render::g_relay_grouped_publish);
}
void SwitchD3D9Relay::draw_indexed_primitive_up(std::uint32_t type,std::uint32_t min_vertex,std::uint32_t vertices,std::uint32_t count,
                                                const void* indices,std::uint32_t index_format,const void* data,std::uint32_t stride){
    const outrun::platform::gameplay_diag::DrawScope diagnostic_draw(count);if(!diagnostic_draw){return;}
    diagnostic_draw_bindings();

    if(!count||!indices||!data)return;
    const std::size_t total=type==4?std::size_t(count)*3:(type==5||type==6)?std::size_t(count)+2:0;
    if(!total){PcD3D9StateDevice::draw_indexed_primitive_up(type,min_vertex,vertices,count,indices,index_format,data,stride);return;}   // its error
    const std::size_t isize=index_format==0x66u?4u:2u,ibytes=total*isize;
    std::uint32_t top=0;
    for(std::size_t i=0;i<total;++i)top=std::max(top,index_format==0x66u?static_cast<const std::uint32_t*>(indices)[i]:std::uint32_t(static_cast<const std::uint16_t*>(indices)[i]));
    const std::size_t vbytes=(std::size_t(top)+1u)*stride;
    auto* p=reserve(OpDipUp,32+align16(ibytes)+vbytes);
    const std::uint32_t h[7]{type,min_vertex,vertices,count,index_format,stride,std::uint32_t(ibytes)};std::memcpy(p,h,28);
    std::memcpy(p+32,indices,ibytes);std::memcpy(p+32+align16(ibytes),data,vbytes);publish(!render::g_relay_grouped_publish);
}
void SwitchD3D9Relay::stretch_rect(std::uint32_t src,const std::int32_t* src_rect,std::uint32_t dst,const std::int32_t* dst_rect,std::uint32_t filter){
    auto* p=reserve(OpStretch,48);
    const std::uint32_t h[4]{src,dst,filter,(src_rect?1u:0u)|(dst_rect?2u:0u)};std::memcpy(p,h,16);
    if(src_rect)std::memcpy(p+16,src_rect,16);
    if(dst_rect)std::memcpy(p+32,dst_rect,16);
    publish(true);
}
// The glow capture's one pass: OpStretch with flags 4, the intermediate size in the first rectangle.
void SwitchD3D9Relay::stretch_rect_twice(std::uint32_t src,std::uint32_t mid_w,std::uint32_t mid_h,std::uint32_t dst){
    auto* p=reserve(OpStretch,48);
    const std::uint32_t h[8]{src,dst,2u,4u,mid_w,mid_h,0u,0u};std::memcpy(p,h,32);std::memset(p+32,0,16);
    publish(true);
}
// The issue rides with the draws around it (ordinary grouped publication): forcing a publication and
// a possible worker wake-up per issue cost one per draw once the extended scenery's occlusion feedback
// (platform/pc_scenery_occlusion.hpp) counted every added node's draws. Answers are read frames later.
void SwitchD3D9Relay::scene_query_created(std::uint32_t handle)noexcept{
    if(!handle)return;
    if(handle<SwitchD3D9Device::QueryBase||handle-SwitchD3D9Device::QueryBase>=SwitchD3D9Device::MaxQueries){native_pass_query_scope_known_=false;return;}
    try{if(!native_pass_query_scopes_.emplace(handle,false).second)native_pass_query_scope_known_=false;}
    catch(...){native_pass_query_scope_known_=false;} // Ordinary creation still runs.
}
void SwitchD3D9Relay::scene_query_issued(std::uint32_t handle,std::uint32_t flags)noexcept{
    const auto found=native_pass_query_scopes_.find(handle);
    if(!flags||(flags&~3u)||handle<SwitchD3D9Device::QueryBase||
       handle-SwitchD3D9Device::QueryBase>=SwitchD3D9Device::MaxQueries||found==native_pass_query_scopes_.end()){
        native_pass_query_scope_known_=false;return;
    }
    auto& active=found->second;
    if((flags&2u)&&!active){active=true;++native_pass_active_queries_;}
    if((flags&1u)&&active){active=false;--native_pass_active_queries_;}
}
void SwitchD3D9Relay::query_issue(std::uint32_t q,std::uint32_t flags){
    scene_query_issued(q,flags); // BEFORE packet visibility, even before discovery
    try{++stats_.q_issued;const auto issue=++query_issues_[q];words(OpQueryIssue,q,flags,issue);publish(false);}
    catch(...){native_pass_query_scope_known_=false;throw;}
}
// Worker: the answers of ended queries, oldest first, as the device can give them (a query issued
// frames ago); GetData then finds them without a poll packet and a second request. Stops at the
// first one the GPU has not reached (queries end in order). One re-issued since still gives its
// answer: the device answers from the query's newest written issue (SwitchD3D9Device::QuerySlots), so a
// query issued again every frame (the sun's) is answered three frames late instead of never.
void SwitchD3D9Relay::resolve_ended_queries(SwitchD3D9Device& d){
    bool locked=false;
    while(!worker_ended_.empty()){
        const auto [q,issue]=worker_ended_.front();
        if(const auto it=worker_issue_.find(q);it==worker_issue_.end()||
           (!platform::g_query_newest_answer.load(std::memory_order_relaxed)&&it->second!=issue)){worker_ended_.pop_front();continue;}
        std::uint32_t samples=0;const auto status=d.query_get_data(q,samples);
        if(status==1u)break;
        if(!locked){mutexLock(&query_mutex_);locked=true;}
        query_answers_[q]={issue,status,samples};worker_ended_.pop_front();
    }
    if(locked)mutexUnlock(&query_mutex_);
}
// GetData: the worker's answer for the latest issue, else S_FALSE and a poll packet
// (one per issue in flight), as a query the GPU has not finished (the sun flare
// 4114E0 / 40CBC0 asks again next frame).
std::uint32_t SwitchD3D9Relay::query_get_data(std::uint32_t q,std::uint32_t& samples){
    samples=0;++stats_.q_get;
    const auto it=query_issues_.find(q);
    if(it==query_issues_.end()){sync();const auto st=d_.query_get_data(q,samples);++(st==0u?stats_.q_answered:stats_.q_pending);return st;}   // never issued here: the device's answer
    const auto issue=it->second;
    mutexLock(&query_mutex_);
    // (the newest answer the worker has, of this issue or an earlier one: see resolve_ended_queries)
    if(const auto a=query_answers_.find(q);a!=query_answers_.end()&&(platform::g_query_newest_answer.load(std::memory_order_relaxed)?a->second.issue<=issue:a->second.issue==issue)&&a->second.status!=1u){
        samples=a->second.samples;const auto status=a->second.status;mutexUnlock(&query_mutex_);if(status==0u)++stats_.q_answered;return status;}
    mutexUnlock(&query_mutex_);
    auto& polled=query_polled_[q];
    if(polled.issue!=issue||done_.load(std::memory_order_acquire)>=polled.at){   // no poll of this issue still waiting in the ring
        words(OpQueryPoll,q,issue);publish(false);polled={issue,write_};++stats_.q_polls;}   // published with the next commands
    ++stats_.q_pending;return 1u;
}
double SwitchD3D9Relay::occlusion_sample_density(){
    mutexLock(&query_mutex_);const bool known=density_known_;const double d=density_;mutexUnlock(&query_mutex_);
    if(known)return d;
    sync();return d_.occlusion_sample_density();
}

// Calls that create or change device objects: replay everything first.
// Buffers, declarations and shaders without a wait (as the texture files below): the handle the
// device gives its next object, the object made by the worker in packet order.
std::uint32_t SwitchD3D9Relay::next_created(){
    if(!next_handle_){sync();next_handle_=d_.next_handle();}
    const std::uint32_t h=next_handle_++;
    if(known_.size()<h)known_.resize(h);
    known_[h-1]=Known{};
    return h;
}
std::uint32_t SwitchD3D9Relay::create_buffer_later(std::uint32_t size,bool index_buffer){
    if constexpr(render::typed::native_renderer_required)return 0u;
    const std::uint32_t h=next_created();
    Known* k=&known_[h-1];k->known=true;k->buffer=true;k->size=size;k->pending=true;k->index_buffer=index_buffer;
    enqueue([this,h,size,k]{
        const auto got=d_.create_vertex_buffer(size,0,0,0);
        if(!got){const PcVertexElement end{0xffu,0,17,0,0,0};   // no memory: a stand-in keeps the handles in order
            if(d_.create_vertex_declaration(&end)!=h)throw std::runtime_error("render thread: buffer handle out of order");
            return;}
        if(got!=h)throw std::runtime_error("render thread: buffer handle out of order");
        k->cpu=d_.lock(h,0,0,0);
        // The allocation remains persistently mapped. This pointer lookup is
        // not an index write that stays open for the allocation's lifetime.
        // This is ONLY a persistent pointer lookup, not a caller write. The
        // original code closed only IB and left every VB permanently locked.
        if(k->cpu)d_.unlock(h);});
    k->at=write_;
    return h;
}
std::uint32_t SwitchD3D9Relay::create_vertex_buffer(std::uint32_t a,std::uint32_t,std::uint32_t,std::uint32_t){return create_buffer_later(a);}
std::uint32_t SwitchD3D9Relay::create_index_buffer(std::uint32_t a,std::uint32_t,std::uint32_t,std::uint32_t){return create_buffer_later(a,true);}   // the device's index buffer is its vertex buffer
std::uint32_t SwitchD3D9Relay::create_vertex_declaration(const PcVertexElement* e){
    if constexpr(render::typed::native_renderer_required)return 0u;
    std::vector<PcVertexElement> list;for(;;++e){list.push_back(*e);if(e->stream==PcDeclEndStream)break;}
    const std::uint32_t h=next_created();
    auto& k=known_[h-1];k.known=true;k.elements=list;
    enqueue([this,h,list=std::move(list)]{
        if(d_.create_vertex_declaration(list.data())!=h)throw std::runtime_error("render thread: declaration handle out of order");});
    return h;
}
namespace {
// The tokens of a shader the device accepts (its own test: EXE blobs, at most 16), else empty.
std::vector<std::uint32_t> accepted_shader(const std::uint32_t* t){
    PcShaderProgram p;if(!t||!pc_shader_split(t,p)||p.blobs.size()>16)return {};
    std::vector<std::uint32_t> v;for(std::size_t k=0;;++k){v.push_back(t[k]);if(t[k]==0x0000ffffu)break;}
    return v;
}
}
std::uint32_t SwitchD3D9Relay::create_vertex_shader(const std::uint32_t* t){
    if constexpr(render::typed::native_renderer_required)return 0u;
    auto tokens=accepted_shader(t);
    if(tokens.empty()){sync();return created(d_.create_vertex_shader(t));}   // refused: in place (its error)
    const std::uint32_t h=next_created();known_[h-1].known=true;
    enqueue([this,h,tokens=std::move(tokens)]{if(d_.create_vertex_shader(tokens.data())!=h)throw std::runtime_error("render thread: shader handle out of order");});
    return h;
}
std::uint32_t SwitchD3D9Relay::create_pixel_shader(const std::uint32_t* t){
    if constexpr(render::typed::native_renderer_required)return 0u;
    auto tokens=accepted_shader(t);
    if(tokens.empty()){sync();return created(d_.create_pixel_shader(t));}
    const std::uint32_t h=next_created();known_[h-1].known=true;
    enqueue([this,h,tokens=std::move(tokens)]{if(d_.create_pixel_shader(tokens.data())!=h)throw std::runtime_error("render thread: shader handle out of order");});
    return h;
}
// Texture files without a wait: decoded here while the worker replays, the image and its upload made
// by the worker in packet order (before any draw that binds it). The handle is the one the device
// gives its next object: every other object is created by the calls here after a drain (created()).
std::uint32_t SwitchD3D9Relay::create_texture_from_file(const PcTextureFileRequest& q){
    if(d_.requires_native_renderer()&&q.archive){sync();return created(d_.create_texture_from_file(q));}
    auto t=std::make_unique<PcDdsTexture>();std::string error;
    if(!SwitchD3D9Device::prepare_texture_file(q,*t,error)){sync();d_.errors.push_back(error);return 0;}
    if(!next_handle_){sync();next_handle_=d_.next_handle();}
    const std::uint32_t h=next_handle_++;
    if(known_.size()<h)known_.resize(h);
    auto& k=known_[h-1];k=Known{};k.known=true;k.texture=true;k.width=t->width;k.height=t->height;k.levels=t->levels;
    enqueue([this,h,raw=t.release()]{
        const std::unique_ptr<PcDdsTexture> own(raw);
        if(d_.create_texture_prepared(*own,true)!=h)throw std::runtime_error("render thread: texture handle out of order");});
    return h;
}
std::array<std::uint32_t,2> SwitchD3D9Relay::retain_reflection_images(const DkImage& cube,const DkImage& depth,
        std::uint32_t edge,std::shared_ptr<const void> lease){
    sync();
    const auto aliases=d_.retain_reflection_images(cube,depth,edge,std::move(lease));
    created(aliases[0]);created(aliases[1]);
    return aliases;
}
std::uint32_t SwitchD3D9Relay::create_cube_texture(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t e,std::uint32_t f){sync();return created(d_.create_cube_texture(a,b,c,e,f));}
std::uint32_t SwitchD3D9Relay::create_texture(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t e,std::uint32_t f,std::uint32_t g){sync();return created(d_.create_texture(a,b,c,e,f,g));}
std::uint32_t SwitchD3D9Relay::create_depth_stencil_surface(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t e,std::uint32_t f,std::uint32_t g){
    sync();return created(d_.create_depth_stencil_surface(a,b,c,e,f,g));}
// After a creation on the drained device: the next handle, and what the lookups below answer.
std::uint32_t SwitchD3D9Relay::created(std::uint32_t h){
    next_handle_=d_.next_handle();
    if(!h)return h;
    if(known_.size()<h)known_.resize(h);
    auto& k=known_[h-1];k=Known{};
    if(std::uint8_t* cpu=d_.lock(h,0,0,0)){k.buffer=true;k.cpu=cpu;k.size=d_.buffer_size(h);d_.unlock(h);}
    if(const auto n=d_.get_declaration(h,nullptr)){k.elements.resize(n);d_.get_declaration(h,k.elements.data());}
    std::uint32_t w=0,hh=0;
    if(d_.texture_level_size(h,0,w,hh)){k.texture=true;k.width=w;k.height=hh;while(k.levels<16u&&d_.texture_level_size(h,k.levels,w,hh))++k.levels;}
    k.known=true;
    return h;
}
std::uint32_t SwitchD3D9Relay::get_cube_map_surface(std::uint32_t c,std::uint32_t f,std::uint32_t l){return surface(c,f,l,true);}
std::uint32_t SwitchD3D9Relay::get_surface_level(std::uint32_t t,std::uint32_t l){return surface(t,0,l,false);}
// Surface metadata is weakly cached; every returned reference holds its parent image.
std::uint32_t SwitchD3D9Relay::surface(std::uint32_t t,std::uint32_t f,std::uint32_t l,bool cube){
    const std::uint64_t key=(std::uint64_t(t)<<16)|(std::uint64_t(f)<<8)|l;
    if(const auto it=surfaces_.find(key);it!=surfaces_.end()){add_ref(it->second);return it->second;}
    sync();
    const auto s=cube?d_.get_cube_map_surface(t,f,l):d_.get_surface_level(t,l);
    created(s);
    if(s)surfaces_[key]=s;
    return s;
}
std::uint8_t* SwitchD3D9Relay::lock_rect(std::uint32_t s,std::uint32_t& pitch){sync();return d_.lock_rect(s,pitch);}
void SwitchD3D9Relay::unlock_rect(std::uint32_t s){sync();d_.unlock_rect(s);}
// Without a wait (2026-11-21: the scenery filter creates ~4 100 queries when a race starts, one
// render-thread drain each: a 3.5 s freeze on the loading screen).
std::uint32_t SwitchD3D9Relay::create_occlusion_query(){
    ++stats_.q_created;
    if(queries_created_>=SwitchD3D9Device::MaxQueries)return 0;
    const auto handle=SwitchD3D9Device::QueryBase+queries_created_;
    scene_query_created(handle);
    try{words(OpCreateQuery,0u);++queries_created_;return handle;}
    catch(...){native_pass_query_scope_known_=false;throw;}
}
// Lookups of data the worker never changes (set when the object was created), answered from the
// relay's copy: the device's object list may be growing on the worker (texture files).
void SwitchD3D9Relay::native_buffer_opened(Known& record)noexcept{
    if(record.native_open_locks==std::numeric_limits<std::uint32_t>::max()||
       native_pass_open_buffer_locks_==std::numeric_limits<std::size_t>::max()){native_pass_buffer_scope_known_=false;return;}
    ++record.native_open_locks;++native_pass_open_buffer_locks_;
}
void SwitchD3D9Relay::native_buffer_closed(Known& record)noexcept{
    if(!record.native_open_locks)return;
    if(!native_pass_open_buffer_locks_){native_pass_buffer_scope_known_=false;return;}
    --record.native_open_locks;--native_pass_open_buffer_locks_;
    if(!native_pass_open_buffer_locks_&&native_pass_buffer_scope_known_)d_.native_pass_source_writes_closed();
}
std::uint8_t* SwitchD3D9Relay::lock(std::uint32_t h,std::uint32_t off,std::uint32_t size,std::uint32_t flags){
    if(!known(h)){sync();return d_.lock(h,off,size,flags);}
    auto& k=known_[h-1];
    if(!k.buffer||off>k.size||size>k.size-off)return nullptr;
    if(k.pending&&done_.load(std::memory_order_acquire)>=k.at){k.pending=false;k.staging.clear();k.staging.shrink_to_fit();}
    if(!k.pending){
        if(!k.index_buffer){
            if(!k.cpu)return nullptr;
            // Only tracked native buffers require the additional Relay join.
            // The unregistered sprite/ordinary VB path keeps its existing map.
            if(d_.native_pass_buffer_will_change(h))sync();
            native_buffer_opened(k);return k.cpu+off;
        }
        // A worker may still be reading the original IB for a native proof.
        // Revoke that proof only after earlier consumers finish, before the
        // caller receives writable storage. The caller retains its resource.
        sync();auto* cpu=d_.lock(h,off,size,flags);
        if(cpu){if(k.direct_index_locks!=std::numeric_limits<std::uint32_t>::max())++k.direct_index_locks;
            native_buffer_opened(k);}
        return cpu;
    }
    // Not made yet (or a staged write still queued): the staging copy; Unlock sends the range.
    if(k.staging.size()!=k.size)k.staging.assign(k.size,0);
    // Staging is owned CPU memory, so earlier accepted callbacks may remain
    // queued; the actual upload stays ordered AFTER them on the Relay worker.
    d_.native_pass_buffer_will_change(h);
    if(!k.locked)native_buffer_opened(k);
    k.locked=true;k.lock_off=off;k.lock_size=size?size:k.size-off;
    return k.staging.data()+off;}
platform::PcBufferReadView SwitchD3D9Relay::buffer_read_view(std::uint32_t h){
    if(!known(h)){sync();return d_.buffer_read_view(h);}
    auto& k=known_[h-1];
    if(!k.buffer||k.locked||k.native_open_locks)return {};
    if(k.pending){
        sync();
        if(done_.load(std::memory_order_acquire)<k.at)return {};
        k.pending=false;k.staging.clear();
    }
    if(!k.cpu||!k.size)return {};
    return {k.cpu,k.size};
}
void SwitchD3D9Relay::unlock(std::uint32_t h){
    if(!known(h))return;
    auto& k=known_[h-1];
    try{
    if(k.index_buffer&&k.direct_index_locks){
        if(k.direct_index_locks!=std::numeric_limits<std::uint32_t>::max())--k.direct_index_locks;
        // In packet order, the write closes before any subsequent draw can
        // retain a new immutable proof. No extra vertex-buffer drain is added.
        enqueue([this,h]{d_.unlock(h);});native_buffer_closed(k);return;
    }
    if(!k.locked){
        // A direct VB write (including nested calls) never owns staging. A
        // registration created while it was open must be revoked before ready.
        if(k.native_open_locks){d_.native_pass_buffer_will_change(h);native_buffer_closed(k);}
        return;
    }
    k.locked=false;
    d_.native_pass_buffer_will_change(h);
    Known* rec=&k;const std::uint32_t off=k.lock_off;
    std::vector<std::uint8_t> bytes(k.staging.begin()+off,k.staging.begin()+off+k.lock_size);
    enqueue([this,h,rec,off,bytes=std::move(bytes)]{
        if(rec->index_buffer){
            auto* cpu=d_.lock(h,off,std::uint32_t(bytes.size()),0);
            if(!cpu)throw std::runtime_error("render thread: index upload Lock failed");
            std::memcpy(cpu,bytes.data(),bytes.size());d_.unlock(h);
        }else if(rec->cpu){d_.native_pass_buffer_will_change(h);std::memcpy(rec->cpu+off,bytes.data(),bytes.size());}});
    k.at=write_;native_buffer_closed(k);
    }catch(...){native_pass_buffer_scope_known_=false;throw;}
}

std::uint32_t SwitchD3D9Relay::buffer_size(std::uint32_t h){
    const auto* k=known(h);
    if(!k){sync();return d_.buffer_size(h);}
    return k->buffer?k->size:0u;}
std::uint32_t SwitchD3D9Relay::get_declaration(std::uint32_t h,PcVertexElement* out){
    const auto* k=known(h);
    if(!k){sync();return d_.get_declaration(h,out);}
    if(out)std::copy(k->elements.begin(),k->elements.end(),out);
    return std::uint32_t(k->elements.size());}
bool SwitchD3D9Relay::texture_level_size(std::uint32_t t,std::uint32_t l,std::uint32_t& w,std::uint32_t& h){
    const auto* k=known(t);w=h=0;
    if(!k){sync();return d_.texture_level_size(t,l,w,h);}
    if(!k->texture||!k->width||l>=std::max(1u,k->levels))return false;
    w=std::max(1u,k->width>>l);h=std::max(1u,k->height>>l);return true;}

// ---- sprite ----
void SwitchD3D9Relay::Sprite::set_transform(const float m[16]){
    auto* p=r_.reserve(OpSpriteTransform,64);std::memcpy(p,m,64);r_.publish();}
void SwitchD3D9Relay::Sprite::begin(std::uint32_t flags){
    r_.words(OpSpriteBegin,flags);
    r_.shadow_only_=true;states_.begin(r_,flags);r_.shadow_only_=false;}
void SwitchD3D9Relay::Sprite::draw(std::uint32_t texture,const std::int32_t* rect,const float* center,const float* position,std::uint32_t colour){
    const platform::gameplay_diag::DrawScope diagnostic_draw(2u);if(!diagnostic_draw)return;
    if constexpr(platform::gameplay_diag::Built)if(platform::gameplay_diag::track_resources.load()&&platform::gameplay_diag::race_mode(platform::gameplay_diag::mode.load())&&texture)++platform::gameplay_diag::resource_bindings()[texture];

    auto* p=r_.reserve(OpSpriteDraw,56);                 // flags, rect at 16, centre at 32, position at 44
    const std::uint32_t h[4]{texture,colour,(rect?1u:0u)|(center?2u:0u)|(position?4u:0u),0u};std::memcpy(p,h,16);
    if(rect)std::memcpy(p+16,rect,16);
    if(center)std::memcpy(p+32,center,12);
    if(position)std::memcpy(p+44,position,12);
    r_.publish();}
void SwitchD3D9Relay::Sprite::end(){
    r_.reserve(OpSpriteEnd,0);r_.publish(true);
    r_.shadow_only_=true;states_.end(r_);r_.shadow_only_=false;}

// ---- native course submission (platform/pc_native_submission.hpp) ----
namespace nca=platform::native_course_api;
nca::Refusal SwitchD3D9Relay::NativeCourseTransport::register_owner(std::shared_ptr<const platform::PcNativeCourseBank> bank,
    const std::vector<nca::MaterialProgram>& programs,nca::Registration& registration){
    registration=nca::Registration{};
    if(!bank)return nca::Refusal::UnsupportedResources;
    // The programs by (object, material); zero shaders denote fixed function: refused in this slice.
    SwitchD3D9Device::NativeCourseOwner owner;
    std::vector<std::vector<std::uint32_t>> program_of(bank->objects.size());
    for(std::size_t o=0;o<bank->objects.size();++o)program_of[o].assign(bank->objects[o].materials.size(),~0u);
    for(const auto& p:programs){
        if(p.object>=program_of.size()||p.material>=program_of[p.object].size())continue;
        if(!p.vertex_shader||!p.pixel_shader||!p.declaration)continue;
        SwitchD3D9Device::NativeCourseProgram q;
        q.vertex_shader=p.vertex_shader;q.pixel_shader=p.pixel_shader;q.declaration=p.declaration;
        q.render_mask=p.render_mask;q.render=p.render;q.textures=p.textures;
        for(unsigned t=0;t<3u;++t)q.samplers[t]=p.samplers[t];
        // Identical descriptors (aliases of one effective binding) share one program index, so the
        // device does not repeat their setters between draws (interned once, at registration).
        std::uint32_t index=0;
        for(;index<owner.programs.size();++index){const auto& e=owner.programs[index];
            if(e.vertex_shader==q.vertex_shader&&e.pixel_shader==q.pixel_shader&&e.declaration==q.declaration&&e.render_mask==q.render_mask&&
               e.render==q.render&&e.textures==q.textures&&e.samplers==q.samplers)break;}
        if(index==owner.programs.size())owner.programs.push_back(q);
        program_of[p.object][p.material]=index;
    }
    OwnerState state;
    registration.mesh_status.resize(bank->objects.size());state.admitted.resize(bank->objects.size());
    owner.meshes.resize(bank->objects.size());
    for(std::size_t o=0;o<bank->objects.size();++o){
        const auto& object=bank->objects[o];
        registration.mesh_status[o].assign(object.meshes.size(),{nca::Refusal::UnsupportedResources,nca::Refusal::UnsupportedResources});
        state.admitted[o].assign(object.meshes.size(),{false,false});owner.meshes[o].resize(object.meshes.size());
        for(std::size_t m=0;m<object.meshes.size();++m)for(unsigned pass=0;pass<2u;++pass){
            const auto& mesh=object.meshes[m];
            if(!mesh.valid||mesh.draws[pass].empty())continue;
            auto status=nca::Refusal::None;std::vector<SwitchD3D9Device::NativeCourseDraw> draws;
            for(const auto& d:mesh.draws[pass]){
                bool buffers=d.frames>=1u&&d.frames<=4u&&d.index_buffer&&d.stride;
                for(std::uint32_t f=0;buffers&&f<d.frames;++f)buffers=d.vertex_buffers[f]!=0u;
                if(!buffers){status=nca::Refusal::UnsupportedResources;break;}
                if(d.material>=program_of[o].size()||program_of[o][d.material]==~0u){status=nca::Refusal::UnsupportedProgram;break;}
                SwitchD3D9Device::NativeCourseDraw r;r.vertex_buffers=d.vertex_buffers;r.frames=d.frames;r.index_buffer=d.index_buffer;r.stride=d.stride;
                r.program=program_of[o][d.material];r.base_vertex=d.geometry.draw.base_vertex;r.vertices=d.geometry.vertices;
                r.start=d.geometry.range.start;r.count=d.geometry.range.count;draws.push_back(r);
            }
            registration.mesh_status[o][m][pass]=status;
            if(status!=nca::Refusal::None)continue;
            state.admitted[o][m][pass]=true;
            if(state.active.size()<=o)state.active.resize(bank->objects.size());
            if(state.active[o].size()<object.meshes.size())state.active[o].resize(object.meshes.size());
            auto& active=state.active[o][m][pass];
            for(const auto& d:draws){const auto& p=owner.programs[d.program];
                active.push_back(std::uint8_t((p.textures[0]?1u:0u)|(p.textures[1]?2u:0u)|(p.textures[2]?4u:0u)));}
            owner.meshes[o][m][pass]=std::move(draws);
        }
    }
    // The handles the registered draws use stay referenced until retirement.
    for(const auto& object:owner.meshes)for(const auto& mesh:object)for(const auto& pass:mesh)for(const auto& d:pass){
        for(std::uint32_t f=0;f<d.frames;++f)owner.held.push_back(d.vertex_buffers[f]);
        owner.held.push_back(d.index_buffer);}
    for(const auto& p:owner.programs){
        owner.held.push_back(p.vertex_shader);owner.held.push_back(p.pixel_shader);owner.held.push_back(p.declaration);
        for(const auto t:p.textures)if(t)owner.held.push_back(t);
    }
    std::sort(owner.held.begin(),owner.held.end());owner.held.erase(std::unique(owner.held.begin(),owner.held.end()),owner.held.end());
    std::uint32_t slot=0;while(slot<owners_.size()&&owners_[slot].live)++slot;
    if(slot>=4096u){registration.mesh_status.clear();return nca::Refusal::Capacity;}
    const auto generation=next_generation_++;
    r_.drain();
    if(!r_.d_.native_course_register(slot,generation,std::move(owner))){registration.mesh_status.clear();return nca::Refusal::UnsupportedResources;}
    state.generation=generation;state.live=true;
    if(owners_.size()<=slot)owners_.resize(slot+1u);
    owners_[slot]=std::move(state);
    registration.owner={reinterpret_cast<std::uintptr_t>(this),slot,generation};
    return nca::Refusal::None;
}
nca::Refusal SwitchD3D9Relay::NativeCourseTransport::reserve(nca::Owner owner,const nca::Context& context,
    std::uint32_t maximum_instances,nca::Ticket& ticket)noexcept{
    if(owner.device_namespace!=reinterpret_cast<std::uintptr_t>(this)||owner.slot>=owners_.size()||!owners_[owner.slot].live||
       owners_[owner.slot].generation!=owner.generation)return nca::Refusal::StaleOwner;
    // The opaque and alpha passes to the back buffer (pass 1 keeps the submitted order).
    if(context.pass>1u||context.render_target!=SwitchD3D9Device::BackBuffer||context.depth_target!=SwitchD3D9Device::DepthBuffer)
        return nca::Refusal::UnsupportedPass;
    if(!maximum_instances||maximum_instances>65536u)return nca::Refusal::Capacity;
    pending_=true;ticket_={owner.slot,owner.generation};pending_pass_=context.pass;pending_limit_=maximum_instances;pending_render_=context.render;
    ticket=ticket_;return nca::Refusal::None;
}
bool SwitchD3D9Relay::NativeCourseTransport::commit(nca::Ticket ticket,const nca::Instance* instances,std::uint32_t count)noexcept{
    if(!pending_||ticket.slot!=ticket_.slot||ticket.generation!=ticket_.generation||count>pending_limit_||(count&&!instances))return false;
    runtime::ProfileScope prof(runtime::profile_key(runtime::ProfileRenderer,0,runtime::ProfNativeCommit));   // (timed: copy + enqueue)
    try{
        const auto& state=owners_[ticket.slot];
        // A pooled batch the render thread has finished with keeps its capacity: no per-instance
        // allocation once the pool has warmed up.
        PooledBatch* pooled=nullptr;
        for(auto& p:pool_)if(!p->busy.load(std::memory_order_acquire)){pooled=p.get();break;}
        if(!pooled){pool_.push_back(std::make_unique<PooledBatch>());pooled=pool_.back().get();}
        auto& b=pooled->batch;b.clear();
        auto copy=[&b](const nca::Constants* c,std::uint32_t n,SwitchD3D9Device::NativeCourseRange& range){
            range.begin=std::uint32_t(b.constants.size());
            for(std::uint32_t k=0;k<n;++k){
                if(!c[k].values||c[k].count>256u)return false;
                b.constants.push_back({c[k].stage==nca::Stage::Vertex?0u:1u,c[k].first,c[k].count,std::uint32_t(b.values.size())});
                b.values.insert(b.values.end(),c[k].values,c[k].values+c[k].count*4u);
            }
            range.end=std::uint32_t(b.constants.size());
            return true;
        };
        b.slot=ticket.slot;b.generation=ticket.generation;b.pass=pending_pass_;
        b.context_render=pending_render_;b.context_mask.fill(~0u);
        for(std::uint32_t i=0;i<count;++i){
            const auto& in=instances[i];
            if(in.object>=state.admitted.size()||in.mesh>=state.admitted[in.object].size()||!state.admitted[in.object][in.mesh][pending_pass_])return false;
            SwitchD3D9Device::NativeCourseInstance out;out.object=in.object;out.mesh=in.mesh;out.animation_frame=in.animation_frame;
            if(!copy(in.constants,in.constant_ranges,out.constants))return false;
            if(in.draw_inputs&&!in.draws)return false;
            const auto& active=state.active[in.object][in.mesh][pending_pass_];
            out.draws.begin=std::uint32_t(b.inputs.size());
            for(std::uint32_t k=0;k<in.draw_inputs;++k){
                const auto& d=in.draws[k];
                // Ascending draw order: the device walks them with one cursor.
                if(k&&d.draw<=in.draws[k-1].draw)return false;
                SwitchD3D9Device::NativeCourseDrawInputs x;x.draw=d.draw;
                if(!copy(d.constants,d.constant_ranges,x.constants))return false;
                if(d.render_overrides>nca::MaximumRenderOverrides||(d.render_overrides&&!d.render))return false;
                x.render.begin=std::uint32_t(b.render.size());
                for(std::uint32_t q=0;q<d.render_overrides;++q){if(d.render[q].state>=256u)return false;b.render.emplace_back(d.render[q].state,d.render[q].value);}
                x.render.end=std::uint32_t(b.render.size());
                if(d.sampler_overrides>nca::MaximumSamplerOverrides||(d.sampler_overrides&&!d.samplers))return false;
                x.samplers.begin=std::uint32_t(b.samplers.size());
                for(std::uint32_t q=0;q<d.sampler_overrides;++q){
                    const auto& o=d.samplers[q];
                    // Active stages only: an inactive stage's word is history, not a context value to guess.
                    if(o.stage>=3u||o.state>=14u||d.draw>=active.size()||!((active[d.draw]>>o.stage)&1u))return false;
                    b.samplers.push_back({o.stage,o.state,o.value});
                }
                x.samplers.end=std::uint32_t(b.samplers.size());
                b.inputs.push_back(x);
            }
            out.draws.end=std::uint32_t(b.inputs.size());
            b.instances.push_back(out);
        }
        pending_=false;
        // In packet order with the ordinary draws around it.
        r_.flush_uniforms();r_.flush_batch();
        auto* device=&r_.d_;
        pooled->busy.store(true,std::memory_order_relaxed);
        try{r_.enqueue([device,pooled]{device->native_course_execute(pooled->batch);pooled->busy.store(false,std::memory_order_release);});}
        catch(...){pooled->busy.store(false,std::memory_order_relaxed);throw;}
        return true;
    }catch(...){return false;}   // nothing queued: the caller draws the ordinary way
}
void SwitchD3D9Relay::NativeCourseTransport::retire(nca::Owner owner){
    if(owner.device_namespace!=reinterpret_cast<std::uintptr_t>(this)||owner.slot>=owners_.size()||owners_[owner.slot].generation!=owner.generation)return;
    if(pending_&&ticket_.slot==owner.slot)pending_=false;
    r_.drain();r_.d_.native_course_retire(owner.slot);
    owners_[owner.slot]=OwnerState{};
}
}
#endif
