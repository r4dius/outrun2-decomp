#include "platform/gameplay_diagnostics.hpp"
#include "platform/soft_particle_context.hpp"
#include "platform/performance_trials.hpp"
// D3D9Relay: see d3d9_relay.hpp (the Vita / Switch relay with standard threads).
#include "enhancements/hud_widescreen.hpp"
#include "system/dev_hooks.hpp"
#include "system/port_fault.hpp"
#include "system/perf.hpp"
#include "render/d3d9_relay.hpp"
#include "render/typed_policy.hpp"
#include "render/native_scene_transport.hpp"
#include "render/d3d9_compact_packets.hpp"
#include "render/d3d9_state_packet.hpp"
#include "platform/vehicle_model_draw.hpp"
#include "platform/pc_render_cpu_cache.hpp"
#include "platform/structural_cpu_trials.hpp"
#include "platform/pc_surface_batch_reference.hpp"
#include "platform/pc_prepared_recipe_replay.hpp"
#include "enhancements/fsr_motion.hpp"   // the draw identities (FSR / DLSS motion vectors)
#include <algorithm>
#include <chrono>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
namespace outrun::render {
using namespace outrun::platform;
namespace {
constexpr std::size_t Header=16;                          // op, size; the payload stays 16-byte aligned
constexpr std::size_t align16(std::size_t n){return (n+15u)&~std::size_t(15);}
constexpr std::uint32_t UsageWriteOnly=0x8u;                // D3DUSAGE_WRITEONLY: a buffer the game never reads back
struct Reader {
    const std::uint8_t* p;
    std::uint32_t u(){std::uint32_t v;std::memcpy(&v,p,4);p+=4;return v;}
    std::int32_t i(){return std::int32_t(u());}
    float f(){float v;std::memcpy(&v,p,4);p+=4;return v;}
};
std::uint64_t now_ns(){return std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());}
}
D3D9Relay::D3D9Relay(PcD3D9Device& device):d_(&device),ring_(RingSize){
    if(OR2_ENV_ON("OR2_SURFACE_BATCHES"))g_surface_batches=true;
    if(OR2_ENV_ON("OR2_SURFACE_BATCHES_CPU_FAST"))g_surface_batches_cpu_fast=true;
    if(OR2_ENV_ON("OR2_SURFACE_BATCHES_VALIDATE"))g_surface_batches_validate=true;
    if(OR2_ENV_ON("OR2_SURFACE_BATCHES_REFERENCE"))g_surface_batches_native.store(false,std::memory_order_relaxed);
    if(OR2_ENV_ON("OR2_SURFACE_INDEX_COMPACT"))g_surface_index_compact=true;
    if(OR2_ENV_ON("OR2_SURFACE_INDEX_CACHE"))g_surface_index_cache.store(true,std::memory_order_relaxed);
    if(OR2_ENV_ON("OR2_RELAY_UNIFORMS")){g_relay_defer_constants=true;std::printf("[render CPU] uniform-batching=on\n");}
    if(OR2_ENV_ON("OR2_RELAY_COALESCE")){g_relay_compact_packets=true;g_relay_coalesce_states=true;std::printf("[render CPU] coalesced-states=on\n");}
    if(OR2_ENV_ON("OR2_PREPARED_DISPATCH")){g_render_prepared_fast=true;std::printf("[render CPU] prepared-dispatch=on\n");}
    if(OR2_ENV_ON("OR2_NODE_MATRIX_REUSE")){g_node_matrix_reuse=true;std::printf("[render CPU] node-matrices=reuse\n");}
    if(OR2_ENV_ON("OR2_ORDERED_MATERIAL_PROGRAMS")){g_ordered_material_programs=true;std::printf("[render CPU] ordered-materials=on\n");}
    if(OR2_ENV_ON("OR2_ORDERED_MATERIAL_VALIDATE")){g_ordered_material_validate=true;std::printf("[render CPU] ordered-material-validation=on\n");}
    if(OR2_ENV_ON("OR2_OBJECT_CONSTANTS_LAZY")){g_object_constants_lazy=true;std::printf("[render CPU] object-constants=lazy\n");}
    if(OR2_ENV_ON("OR2_NODE_CULL_GROUPS")){g_node_cull_groups=true;std::printf("[render CPU] node-cull-groups=on\n");}
    if(OR2_ENV_ON("OR2_OPAQUE_ORDER")){g_render_opaque_sort=true;std::printf("[render CPU] opaque-order=requested\n");}
    if(OR2_ENV_ON("OR2_MAP_REVISION_FAST")){g_race_mapping_revision_fast=true;std::printf("[render CPU] mapping-revision=fast\n");}
    if(OR2_ENV_ON("OR2_RELAY_COMPACT")){g_relay_compact_packets=true;std::printf("[render CPU] compact-packets=on\n");}
    if(OR2_ENV_ON("OR2_PIXEL_SHAPE_FAST")){g_render_cpu_shape_fast=true;std::printf("[render CPU] pixel-shapes=fast\n");}
    if(OR2_ENV_ON("OR2_MATERIAL_COLOUR_REUSE")){g_render_cpu_colour_fast=true;std::printf("[render CPU] material-colours=reuse\n");}
    if(OR2_ENV_ON("OR2_PIXEL_PROGRAM_KEY")){g_render_cpu_program_fast=true;std::printf("[render CPU] pixel-program-key=code\n");}
    if(OR2_ENV_ON("OR2_MATERIAL_LAYER_REUSE")){g_render_cpu_layers_fast=true;std::printf("[render CPU] material-layers=reuse\n");}
    if(OR2_ENV_ON("OR2_MATRIX_PACKET_FAST")){g_vehicle_matrix_copy_fast=true;std::printf("[render CPU] matrix-packets=fast\n");}
    if(OR2_ENV_ON("OR2_RELAY_CONTEXT_FAST")){g_relay_context_fast=true;std::printf("[render CPU] state-context=fast\n");}
    d_->shader_prefetch_later=true;   // R98: make_shader_resident in the frame's margin
    thread_=std::thread([this]{worker_loop();});
}
D3D9Relay::~D3D9Relay(){
    if(scene_relay_)scene_relay_->scene.detach();
    try{retire_prepared_owners();}catch(...){OR2_PORT_FAULT();}
    if(platform::g_node_cull_groups)std::printf("[node cull groups] tested=%llu rejected=%llu nodes-saved=%llu headers-read=%llu\n",
        (unsigned long long)platform::g_node_cull_groups_tested,(unsigned long long)platform::g_node_cull_groups_rejected,
        (unsigned long long)platform::g_node_cull_groups_nodes_saved,(unsigned long long)platform::g_node_cull_groups_nodes_read);
    if(platform::g_object_constants_lazy)std::printf("[object constants] requested=%llu computed=%llu\n",
        (unsigned long long)platform::g_object_constants_requested,(unsigned long long)platform::g_object_constants_computed);
    try{drain();}catch(...){OR2_PORT_FAULT();}
    try{flush_shaders();}catch(...){OR2_PORT_FAULT();}
    d_->shader_prefetch_later=false;
    {std::lock_guard<std::mutex> g(wake_mutex_);quit_.store(true,std::memory_order_seq_cst);}
    wake_.notify_one();
    if(thread_.joinable())thread_.join();
    {std::lock_guard<std::mutex> g(decode_mutex_);decode_quit_=true;}
    decode_wake_.notify_one();
    if(decode_thread_.joinable())decode_thread_.join();
    if(g_ordered_material_programs)std::printf("[ordered materials] totals replays=%llu checks=%llu runs=%llu rejected=%llu\n",
        (unsigned long long)g_ordered_material_replays,(unsigned long long)g_ordered_material_checks,
        (unsigned long long)g_ordered_material_runs,(unsigned long long)g_ordered_material_rejections);
}
void D3D9Relay::decode_loop(){
    for(;;){
        std::shared_ptr<platform::PcDecodedTextureFile> f;
        {std::unique_lock<std::mutex> g(decode_mutex_);decode_wake_.wait(g,[&]{return decode_quit_||!decode_jobs_.empty();});
         if(decode_jobs_.empty())return;f=std::move(decode_jobs_.front());decode_jobs_.pop_front();}
        {std::unique_lock<std::mutex> g(f->lock);if(f->state!=0)continue;f->state=1;}   // else the render thread took it
        try{platform::pc_decode_texture_file(*f);}catch(...){OR2_PORT_FAULT();f->ok=false;f->error="texture decode failed";}
        {std::lock_guard<std::mutex> g(f->lock);f->state=2;}
        f->done.notify_all();
    }
}
void D3D9Relay::worker_loop(){
    if(on_thread_start)on_thread_start();
    std::uint64_t done=done_.load(std::memory_order_relaxed);
    for(;;){
        std::uint64_t pub=published_.load(std::memory_order_acquire);
        if(pub==done){
            // Yields for 50 us at most (the next packets of a frame being recorded), then asleep:
            // the gaps between frames no longer spin a core.
            const auto idle=now_ns();
            const auto policy=g_relay_idle_policy.load(std::memory_order_relaxed);
            for(unsigned spin=0;pub==done&&!quit_.load(std::memory_order_relaxed);++spin){
                if(policy==2u||(policy==1u&&now_ns()-idle>=20000u)||
                   (policy==0u&&spin>=64u&&now_ns()-idle>=50000u))break;
                std::this_thread::yield();pub=published_.load(std::memory_order_acquire);}
            if(pub==done){
                // Asleep: publish() wakes it when it sees sleeping_ (an extra wake only makes one more pass).
                std::unique_lock<std::mutex> g(wake_mutex_);
                sleeping_.store(true,std::memory_order_seq_cst);
                wake_.wait(g,[&]{pub=published_.load(std::memory_order_seq_cst);return pub!=done||quit_.load(std::memory_order_seq_cst);});
                sleeping_.store(false,std::memory_order_seq_cst);
                if(pub==done){
#ifdef _WIN32
                    // Development: OR2_RELAY_CYCLES=1 prints the render thread's CPU cycles (its own work,
                    // whatever else the machine runs) for A/B comparisons on a busy PC.
                    if(std::getenv("OR2_RELAY_CYCLES")){ULONG64 c=0;QueryThreadCycleTime(GetCurrentThread(),&c);
                        std::fprintf(stdout,"[relay] render thread cycles=%llu packets=%llu\n",(unsigned long long)c,(unsigned long long)replayed_);}
#endif
                    return;                                   // quit
                }
            }
        }
        while(done<pub){
            const auto remaining=std::min<std::uint64_t>(pub-done,RingSize-done%RingSize);
            const std::uint8_t* p=ring_.data()+done%RingSize;
            if(remaining<Header){
                OR2_PORT_FAULT();if(!failed_.load()){failure_="render thread: truncated packet header";failed_.store(true,std::memory_order_release);}
                done=pub;done_.store(done,std::memory_order_release);break;
            }
            std::uint32_t size;std::memcpy(&size,p+4,4);
            if(size<Header||size%16u||size>remaining){
                OR2_PORT_FAULT();if(!failed_.load()){failure_="render thread: invalid packet/ring bounds";failed_.store(true,std::memory_order_release);}
                done=pub;done_.store(done,std::memory_order_release);break;
            }
            ++replayed_;
            try{execute(p);}
            catch(const std::exception& e){OR2_PORT_FAULT();if(!failed_.load()){failure_=e.what();failed_.store(true,std::memory_order_release);}}
            catch(...){OR2_PORT_FAULT();if(!failed_.load()){failure_="render thread: unknown failure";failed_.store(true,std::memory_order_release);}}
            done+=size;
            done_.store(done,std::memory_order_release);
        }
        // Caught up: wake a drain() asleep on it (the fence orders done_ before draining_, as its
        // draining_ store before its done_ load).
        std::atomic_thread_fence(std::memory_order_seq_cst);
        if(draining_.load(std::memory_order_relaxed)){std::lock_guard<std::mutex> g(wake_mutex_);drained_.notify_one();}
    }
}
void D3D9Relay::wait_space(std::uint64_t needed){
    if(write_+needed-done_.load(std::memory_order_acquire)<=RingSize)return;
    publish(true);
    const auto t0=now_ns();
    {OR2_PERF_WAIT("relay ring wait");
     while(write_+needed-done_.load(std::memory_order_acquire)>RingSize)std::this_thread::yield();}
    ++stats_.waits;stats_.wait_ns+=now_ns()-t0;
}
std::uint8_t* D3D9Relay::reserve(Op op,std::size_t payload){flush_uniforms();flush_batch();return reserve_ring(op,payload);}
void D3D9Relay::flush_uniforms(){
    stats_.uniforms_elided+=pending_vs_.flush([&](unsigned start,unsigned count){
        auto* p=batched(OpVsConst,16u+std::size_t(count)*16u);const std::uint32_t h[]{start,count};
        std::memcpy(p,h,8);std::memcpy(p+16,vs_constants[start].data(),std::size_t(count)*16u);
    });
    stats_.uniforms_elided+=pending_ps_.flush([&](unsigned start,unsigned count){
        auto* p=batched(OpPsConst,16u+std::size_t(count)*16u);const std::uint32_t h[]{start,count};
        std::memcpy(p,h,8);std::memcpy(p+16,ps_constants[start].data(),std::size_t(count)*16u);
    });
}
void D3D9Relay::finish_state_record(){
    if(batch_compact_&&g_relay_coalesce_states)if(const auto bytes=state_coalescer_.finish<Op>(batch_)){
        --stats_.packets;stats_.bytes-=bytes;++stats_.state_elided;
    }
}
std::uint8_t* D3D9Relay::batched(Op op,std::size_t payload){
    finish_state_record();
    const bool compact=g_relay_compact_packets;
    if(!batch_.empty()&&batch_compact_!=compact)flush_batch();
    batch_compact_=compact;
    const std::size_t size=compact?d3d9_compact_size(op,payload):align16(Header+payload);
    if(batch_.size()+size>(64u<<10))flush_batch();
    std::uint8_t* p=batch_.append(size,g_relay_batch_reuse);
    if(compact){
        if(g_relay_coalesce_states)state_coalescer_.remember(op,batch_.size()-size,size);
        const bool context=!d3d9_plain_state(op);
        ++stats_.packets;stats_.bytes+=size;last_recorded_op_=op;
        return d3d9_compact_header(p,op,payload,context?enhancements::ui_layer_context():0u,context?std::uint32_t(platform::g_pc_soft_particles):0u);
    }
    const bool context=!g_relay_context_fast||!d3d9_plain_state(op);
    const std::uint32_t head[4]{op,std::uint32_t(size),context?enhancements::ui_layer_context():0u,context?std::uint32_t(platform::g_pc_soft_particles):0u};std::memcpy(p,head,sizeof head);
    ++stats_.packets;stats_.bytes+=size;
    last_recorded_op_=op;return p+Header;
}
void D3D9Relay::flush_batch(){
    finish_state_record();
    if(batch_.empty())return;
    if(batch_compact_){
        const auto size=std::uint32_t(batch_.size());auto* p=reserve_ring(OpCompactBatch,4u+size);
        std::memcpy(p,&size,4);std::memcpy(p+4,batch_.data(),size);batch_.clear();state_coalescer_.reset();return;
    }
    auto* p=reserve_ring(OpBatch,batch_.size());std::memcpy(p,batch_.data(),batch_.size());batch_.clear();state_coalescer_.reset();
}
std::uint8_t* D3D9Relay::reserve_ring(Op op,std::size_t payload){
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
    const bool context=op!=OpCompactBatch&&(!g_relay_context_fast||(!d3d9_plain_state(op)&&op!=OpBatch));
    const std::uint32_t head[4]{op,std::uint32_t(size),context?enhancements::ui_layer_context():0u,context?std::uint32_t(platform::g_pc_soft_particles):0u};std::memcpy(p,head,sizeof head);
    write_+=size;
    if(op==OpCompactBatch)stats_.bytes+=size-(payload-4u);
    else if(op!=OpBatch){++stats_.packets;stats_.bytes+=size;}else stats_.bytes+=Header;   // a batch's packets are counted by batched()
    last_recorded_op_=op;return p+Header;
}
void D3D9Relay::publish(bool force){
    if(write_==last_published_||(!force&&write_-last_published_<(g_relay_grouped_publish?1024u:8192u)))return;
    last_published_=write_;
    ++stats_.publications;
    published_.store(write_,std::memory_order_seq_cst);
    if(sleeping_.load(std::memory_order_seq_cst)){++stats_.wakeups;std::lock_guard<std::mutex> g(wake_mutex_);wake_.notify_one();}
}
void D3D9Relay::drain(){
    flush_uniforms();
    last_recorded_op_=~0u;
    flush_batch();publish(true);
    if(done_.load(std::memory_order_acquire)!=write_){
        const auto t0=now_ns();
        // A short spin for a nearly done replay, then asleep until the render thread catches up: the
        // wait is mostly the previous frame's present (vertical sync, the limiter), a whole core spun.
        {OR2_PERF_WAIT("relay drain wait");
        for(unsigned spin=0;done_.load(std::memory_order_acquire)!=write_;++spin){
            if(spin<64)continue;
            if(now_ns()-t0<20000u){std::this_thread::yield();continue;}
            OR2_PERF_WAIT("relay drain sleep");
            std::unique_lock<std::mutex> g(wake_mutex_);
            draining_.store(true,std::memory_order_seq_cst);
            drained_.wait(g,[&]{return done_.load(std::memory_order_seq_cst)==write_;});
            draining_.store(false,std::memory_order_relaxed);
            break;
        }}
        ++stats_.waits;stats_.wait_ns+=now_ns()-t0;
    }
    pending_.clear();
    rethrow_replay_failure();
}
void D3D9Relay::rethrow_replay_failure(){
    if(!failed_.load(std::memory_order_acquire))return;failed_.store(false);
    if(prepared_draw_error_){auto error=prepared_draw_error_;prepared_draw_error_=nullptr;
        try{std::rethrow_exception(error);}catch(const std::exception& e){throw std::runtime_error(e.what());}catch(...){throw std::runtime_error("render thread: unknown failure");}}
    throw std::runtime_error(failure_);
}
std::uint32_t D3D9Relay::create_later(const char* why,std::function<std::uint32_t(PcD3D9Device&)> make){
    const std::uint32_t h=d_->reserve_handle();
    if(!h){sync(why);return make(*d_);}
    // A failed creation leaves h without an object (the device's error list says why), as the 0 the
    // call returns in place: binding it binds nothing.
    enqueue([this,h,make=std::move(make)]{
        auto& d=*d_;d.create_next_as(h);
        std::uint32_t got=0;
        try{got=make(d);}catch(...){d.create_next_as(0);throw;}
        d.create_next_as(0);
        if(got&&got!=h)throw std::runtime_error("render thread: a created object took another handle");});
    pending_[h]=write_;
    return h;
}
void D3D9Relay::created(std::uint32_t h,const char* why){
    const auto it=pending_.find(h);
    if(it==pending_.end())return;
    const std::uint64_t at=it->second;pending_.erase(it);
    if(done_.load(std::memory_order_acquire)>=at)return;
    flush_batch();publish(true);
    const auto t0=now_ns();
    for(unsigned spin=0;done_.load(std::memory_order_acquire)<at;++spin)if(spin>64)std::this_thread::yield();
    const auto ns=now_ns()-t0;
    ++stats_.waits;stats_.wait_ns+=ns;++stats_.syncs;
    if(sync_log())sync_logged(why,ns);
    rethrow_replay_failure();
}
void D3D9Relay::sync(const char* why){
    ++stats_.syncs;
    if(!sync_log())return drain();
    const auto t0=now_ns();drain();sync_logged(why,now_ns()-t0);
}
// Development: OR2_RELAY_SYNC_LOG=1 prints, at each frame start (frame_begun), the syncs since the
// previous one: their count, the game thread's total wait and the calls that made them.
bool D3D9Relay::sync_log(){return OR2_ENV_ON("OR2_RELAY_SYNC_LOG");}   // false in a release build (dev_hooks.hpp)
void D3D9Relay::sync_logged(const char* why,std::uint64_t ns){
    sync_ns_+=ns;
    for(auto& [name,n]:sync_whys_)if(name==why){++n;return;}
    sync_whys_.push_back({why,1u});
}
void D3D9Relay::adopt_state(const D3D9Relay& o){
    scene_query_namespace_changed();
    retire_prepared_owners();
    static_cast<PcD3D9StateDevice&>(*this)=static_cast<const PcD3D9StateDevice&>(o);
    dip_memo_.reset();
    colour_target_=o.colour_target_;depth_target_=o.depth_target_;
    mirrors_.clear();lock_counts_.clear();direct_locks_.clear();   // the other relay wrote buffers since
}
void D3D9Relay::frame_begun(){
    last_recorded_op_=~0u;
    ++frames_;
    if(!sync_whys_.empty()){
        std::fprintf(stdout,"[relay-sync] frame %llu wait %.2f ms:",(unsigned long long)frames_,double(sync_ns_)/1e6);
        for(const auto& [name,n]:sync_whys_)std::fprintf(stdout," %s x%u",name,n);
        std::fprintf(stdout,"\n");sync_whys_.clear();sync_ns_=0;}
    if constexpr(!typed::native_renderer_required){
        std::uint32_t v[6];d_->get_viewport(v);PcD3D9Device::set_viewport(v);   // the real device's (only the relay's copy)
    }
    colour_target_=PcSoftD3D9Device::BackBuffer;depth_target_=PcSoftD3D9Device::DepthBuffer;
    // After the real device's calls above (the render thread is idle until the next packet)
    frame_seen_.store(frames_,std::memory_order_relaxed);
    enqueue([this]{scene_begun();});
}
// The margin: the pipelined present's return + the measured period - the scene's measured time - a reserve.
std::uint64_t D3D9Relay::resident_budget_ns(){
    const auto now=now_ns();
    if(presented_ns_&&period_ns_>=8000000u&&now-presented_ns_<2u*period_ns_){
        if(scene_open_)return 0;   // the scene's packets: its present comes next
        const auto keep=rest_ns_+ResidentReserveNs,allowed=deadline_ns_>keep?deadline_ns_-keep:0u;
        return allowed>resident_ns_?allowed-resident_ns_:0;
    }
    return resident_ns_<ResidentBudgetNs?ResidentBudgetNs-resident_ns_:0;   // no pipelined present
}
void D3D9Relay::set_device(PcD3D9Device& device){
    scene_query_namespace_changed();
    retire_prepared_owners();
    drain();resident_later_.clear();
    if(scene_relay_)scene_relay_->scene.device_changed();
    flush_shaders();d_->shader_prefetch_later=false;
    // Buffer lookup bytes and upload metadata belong to the old device.
    // Queued writes have drained; subsequent reads must query the new owner.
    mirrors_.clear();lock_counts_.clear();fresh_buffers_.clear();keep_copy_.clear();
    d_=&device;d_->shader_prefetch_later=true;
}
void D3D9Relay::flush_shaders(){
    for(const auto h:shaders_later_)(void)d_->make_shader_resident(h);
    shaders_later_.clear();
}
void D3D9Relay::make_resident(){
    const auto frame=frame_seen_.load(std::memory_order_relaxed);
    if(frame!=resident_frame_){resident_frame_=frame;resident_ns_=0;resident_made_=0;}
    // Development: OR2_SPREAD_TEXTURES=M, at most M textures per frame instead of the margin (the
    // lockstep runs then spread them over frames by count)
    const unsigned spread=OR2_ENV_COUNT("OR2_SPREAD_TEXTURES");
    while(!resident_later_.empty()){
        const auto h=resident_later_.front();
        if(!d_->texture_resident_ready(h)){++frame_skipped_;break;}   // R98: its resource still made ahead (in order)
        const auto bytes=double(d_->texture_file_bytes(h));
        if(spread?resident_made_>=spread:ns_fixed_+ns_per_byte_*bytes>double(resident_budget_ns())){++frame_skipped_;break;}
        resident_later_.pop_front();
        const auto t0=now_ns();const bool made=d_->make_texture_resident(h);const auto ns=now_ns()-t0;
        resident_ns_+=ns;++resident_made_;
        if(!made)continue;
        // the cost measured: a fixed part (small textures) and one per byte (slow averages)
        if(bytes>65536.0)ns_per_byte_=ns_per_byte_*0.9+0.1*double(ns)/bytes;else ns_fixed_=ns_fixed_*0.9+0.1*double(ns);
        frame_made_ns_+=ns;frame_made_max_ns_=std::max(frame_made_max_ns_,ns);++frame_made_;
    }
    // R98: the created shaders' backend work, the same margin (its cost a slow average)
    while(!shaders_later_.empty()&&resident_later_.empty()){
        if(spread?resident_made_>=spread:ns_shader_>double(resident_budget_ns())){++frame_skipped_;break;}
        const auto h=shaders_later_.front();shaders_later_.pop_front();
        const auto t0=now_ns();const bool made=d_->make_shader_resident(h);const auto ns=now_ns()-t0;
        resident_ns_+=ns;++resident_made_;
        if(!made)continue;
        ns_shader_=ns_shader_*0.9+0.1*double(ns);
        frame_made_ns_+=ns;frame_made_max_ns_=std::max(frame_made_max_ns_,ns);++frame_made_;
    }
}
void D3D9Relay::scene_begun(){
    const auto now=now_ns();scene_begun_ns_=now;scene_open_=true;
    // the margin left once the game has made this frame's objects (the banks installed ahead follow it)
    if(presented_ns_&&period_ns_>=8000000u&&now-presented_ns_<2u*period_ns_)
        platform::render_frame_spare_ns().store(std::int64_t(deadline_ns_)-std::int64_t(rest_ns_+ResidentReserveNs+resident_ns_),std::memory_order_relaxed);
    else platform::render_frame_spare_ns().store(platform::RenderSpareUnknown,std::memory_order_relaxed);
    early_ns_=resident_ns_;   // made ahead in this frame's path before its scene
}
void D3D9Relay::enqueue_present(std::function<void()> fn){
    enqueue([this,fn=std::move(fn)]{
        const auto begin=now_ns();
        if(scene_open_){const auto s=begin-scene_begun_ns_;scene_ns_=scene_ns_?(scene_ns_*7u+s)/8u:s;}
        scene_open_=false;
        fn();
        const auto end=now_ns();
        if(presented_ns_){
            const auto p=end-presented_ns_,start=begin-presented_ns_;
            if(p>=100000000u){period_ns_=0;rest_ns_=0;}   // a pause (a load, a window move): measured again
            else{
                if(period_ns_>=8000000u&&p*4u>period_ns_*5u)++missed_;   // a refresh missed (OR2_RELAY_FRAME_TRACE)
                period_ns_=period_ns_?(period_ns_*15u+p)/16u:p;
                const auto rest=start>early_ns_?start-early_ns_:0u;rest_ns_=rest_ns_?(rest_ns_*7u+rest)/8u:rest;   // the path without the textures made ahead
            }
        }
        early_ns_=0;
        // Development: OR2_RELAY_FRAME_TRACE, per presented frame: the period, the scene, the textures made ahead
        if(OR2_ENV_ON("OR2_RELAY_FRAME_TRACE"))
            std::fprintf(stderr,"[relay-frame] frame %llu period %.2f scene %.2f deadline %.2f rest %.2f missed %u made %u in %.2f ms (largest %.2f) skipped %u left %zu spare %.2f\n",
                (unsigned long long)frame_seen_.load(std::memory_order_relaxed),double(period_ns_)/1e6,double(scene_ns_)/1e6,double(deadline_ns_)/1e6,double(rest_ns_)/1e6,missed_,frame_made_,double(frame_made_ns_)/1e6,
                double(frame_made_max_ns_)/1e6,frame_skipped_,resident_later_.size(),double(platform::render_frame_spare_ns().load(std::memory_order_relaxed))/1e6);
        if(OR2_ENV_ON("OR2_RELAY_FRAME_TRACE")&&frame_made_&&resident_later_.empty()&&shaders_later_.empty())
            std::fprintf(stderr,"[relay-frame] frame %llu resident queue empty\n",(unsigned long long)frame_seen_.load(std::memory_order_relaxed));
        frame_made_=frame_skipped_=0;frame_made_ns_=frame_made_max_ns_=0;
        presented_ns_=end;resident_ns_=0;resident_made_=0;   // the next frame's margin
        platform::render_frame_presented_ns().store(end,std::memory_order_relaxed);
        make_resident();   // the margin starts: the render thread waits for the game's next packets
    });
}
void D3D9Relay::scene_report(){
    // Diag builds: at every diagnostic drain (the gameplay report drains after taking its request flag).
    if constexpr(platform::gameplay_diag::Built)native_scene_report_devices(stdout);
}
platform::native_course_api::Transport* D3D9Relay::native_course_transport(){
    if(!scene_relay_)scene_relay_=new NativeSceneRelayTransport<D3D9Relay>(*this);
    return scene_relay_;
}
void D3D9Relay::enqueue(std::function<void()> fn){
    auto* heap=new std::function<void()>(std::move(fn));
    auto* p=reserve(OpCall,sizeof heap);std::memcpy(p,&heap,sizeof heap);publish(true);
}
void D3D9Relay::enqueue_raw(void (*fn)(void*),void* argument){
    auto* p=reserve(OpRawCall,sizeof fn+sizeof argument);std::memcpy(p,&fn,sizeof fn);std::memcpy(p+sizeof fn,&argument,sizeof argument);publish(true);
}

// ---- replay (render thread) ----
void D3D9Relay::execute(const std::uint8_t* packet){
    std::uint32_t op;std::memcpy(&op,packet,4);
    if(op==OpPad)return;   // padding has no draw context
    if(op==OpCompactBatch){
        std::uint32_t size,bytes;std::memcpy(&size,packet+4,4);std::memcpy(&bytes,packet+Header,4);
        if(size<Header+4u||bytes>size-Header-4u)throw std::runtime_error("Invalid compact batch bounds");
        d3d9_replay_compact<Op>(*d_,packet+Header+4,bytes,[this](const std::uint8_t* draw){execute(draw);});return;
    }
    if(g_relay_context_fast){
        if(op==OpBatch){std::uint32_t size;std::memcpy(&size,packet+4,4);
            for(const std::uint8_t* q=packet+Header;q<packet+size;){std::uint32_t n;std::memcpy(&n,q+4,4);execute(q);q+=n;}
            return;
        }
        if(d3d9_replay_plain_state(*d_,Op(op),packet+Header))return;
    }
    const platform::gameplay_diag::ReplayScope diagnostic_replay;
    std::uint32_t ui;std::memcpy(&ui,packet+8,4);
    const enhancements::UiLayerFlushScope layer((ui&1u)!=0,(ui&2u)!=0);   // restore even when replay throws
    std::uint32_t soft;std::memcpy(&soft,packet+12,4);
    const platform::SoftParticleScope particles(soft!=0);
    Reader r{packet+Header};
    auto& d=*d_;
    switch(op){
    case OpPad:break;
    case OpPreparedRecipe:{
        std::uint32_t size;std::memcpy(&size,packet+4,4);
        if(size!=align16(Header+sizeof(PcPreparedRecipeToken))){pc_prepared_recipe_note_failed_packet();throw std::runtime_error("Invalid prepared recipe packet size");}
        PcPreparedRecipeToken token;std::memcpy(&token,packet+Header,sizeof token);
        const auto* frame=prepared_pool_.get(token);
        if(!frame){pc_prepared_recipe_note_failed_packet();throw std::runtime_error("Invalid prepared recipe token");}
        const enhancements::FsrReplayIdentity temporal_off(0);
        const auto result=pc_replay_prepared_recipe(d,*frame,[&](std::exception_ptr error)noexcept{
            if(!failed_.load()){prepared_draw_error_=error;failed_.store(true,std::memory_order_release);}
        });
        prepared_pool_.completed(token,result.draws,result.failed_draws);break;}
    case OpSurfaceBatch:{
        std::uint32_t size;std::memcpy(&size,packet+4,4);PcSurfaceBatch batch;
        if(size<Header||size>RingSize/2u||!pc_surface_batch_detail::read_inline_validated_transport(packet+Header,size-Header,batch))
            throw std::runtime_error("Invalid inline surface batch");
        if(!g_surface_batches_native.load(std::memory_order_relaxed)||!d.try_draw_surface_batch(batch))
            if(!pc_draw_surface_batch_reference(d,batch))throw std::runtime_error("Invalid surface batch reference replay");
        break;}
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
    case OpDip:{const auto t=r.u();const auto b=r.i();const auto mi=r.u(),v=r.u(),s=r.u(),c=r.u();
        const std::uint64_t id=r.u();const enhancements::FsrReplayIdentity identity(id|std::uint64_t(r.u())<<32);
        d.draw_indexed_primitive(t,b,mi,v,s,c);break;}
    case OpDpUp:{const auto t=r.u(),c=r.u(),st=r.u();r.p+=4;d.draw_primitive_up(t,c,r.p,st);break;}
    case OpDipUp:{
        const auto t=r.u(),mv=r.u(),v=r.u(),c=r.u(),fmt=r.u(),st=r.u(),ib=r.u();r.p+=4;
        const std::uint8_t* idx=r.p;const std::uint8_t* vtx=r.p+align16(ib);
        d.draw_indexed_primitive_up(t,mv,v,c,idx,fmt,vtx,st);break;}
    case OpStretch:{
        const auto src=r.u(),dst=r.u(),filter=r.u(),flags=r.u();
        std::int32_t a[4],b[4];for(auto& x:a)x=r.i();for(auto& x:b)x=r.i();
        d.stretch_rect(src,(flags&1u)?a:nullptr,dst,(flags&2u)?b:nullptr,filter);break;}
    case OpQueryIssue:{
        const auto q=r.u(),flags=r.u();d.query_issue(q,flags);
        if(flags&2u){const double density=d.occlusion_sample_density();std::lock_guard<std::mutex> g(query_mutex_);density_=density;density_known_=true;}
        break;}
    case OpQueryPoll:{
        const auto q=r.u(),issue=r.u();std::uint32_t samples=0;const auto status=d.query_get_data(q,samples);
        std::lock_guard<std::mutex> g(query_mutex_);query_answers_[q]={issue,status,samples};break;}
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
    case OpAddRef:d.add_ref(r.u());break;
    case OpRelease:d.release(r.u());break;
    case OpBufferWrite:{
        const auto h=r.u(),off=r.u(),n=r.u();
        if(n)if(auto* dst=d.lock(h,off,n,0))std::memcpy(dst,packet+Header+16,n);
        d.unlock(h);break;}
    default:throw std::runtime_error("render thread: unknown packet");
    }
}

// ---- recording (game thread) ----
PcPreparedRecipeSupport D3D9Relay::prepared_recipe_support()const noexcept {
    const auto backend=d_->prepared_recipe_support();
    if(!(backend.flags&PcPreparedRecipeStateSettersNoThrow)||!d_->state_mirror()||!prepared_pool_.namespace_cookie())return {};
    return {PcPreparedRecipeStateSettersNoThrow|PcPreparedRecipeOwnedTransport,const_cast<D3D9Relay*>(this),prepared_pool_.namespace_cookie()};
}
void D3D9Relay::prepared_add_ref(void* target,std::uint32_t handle){
    auto& relay=*static_cast<D3D9Relay*>(target);auto* out=relay.reserve_ring(OpAddRef,4);std::memcpy(out,&handle,4);
}
void D3D9Relay::prepared_release(void* target,std::uint32_t handle)noexcept {
    auto& relay=*static_cast<D3D9Relay*>(target);
    try{auto* out=relay.reserve_ring(OpRelease,4);std::memcpy(out,&handle,4);}
    catch(...){if(!relay.prepared_reference_error_)relay.prepared_reference_error_=std::current_exception();}
}
bool D3D9Relay::register_owner(const std::shared_ptr<PcPreparedRecipeOwner>& owner,const std::uint32_t* handles,std::size_t count){
    if(!prepared_recipe_support().transport)return false;
    try{batch_.reserve_storage(64u<<10);}catch(const std::bad_alloc&){return false;}
    flush_uniforms();flush_batch();
    const bool registered=prepared_pool_.register_owner(owner,this,prepared_add_ref,prepared_release,handles,count);
    publish(true);if(prepared_reference_error_){auto error=prepared_reference_error_;prepared_reference_error_=nullptr;std::rethrow_exception(error);}return registered;
}
bool D3D9Relay::reserve_prepared(const std::shared_ptr<const PcPreparedRecipeOwner>& owner,std::uint32_t count,PcPreparedRecipeToken& token){
    if(!prepared_recipe_support().transport||!prepared_pool_.reserve(owner,count,token))return false;
    try{batch_.reserve_storage(64u<<10);}catch(const std::bad_alloc&){prepared_pool_.cancel(token);return false;}
    flush_uniforms();flush_batch();return true;
}
bool D3D9Relay::commit_prepared(PcPreparedRecipeToken token,const PcPreparedRecipeFrameView& view){
    if(!prepared_pool_.stage(token,view)){prepared_pool_.cancel(token);return false;}
    try{auto* out=reserve(OpPreparedRecipe,sizeof token);std::memcpy(out,&token,sizeof token);}
    catch(...){prepared_pool_.cancel(token);throw;}
    prepared_pool_.publish(token);
    publish(!g_relay_grouped_publish);return true;
}
void D3D9Relay::cancel_prepared(PcPreparedRecipeToken token)noexcept {prepared_pool_.cancel(token);}
void D3D9Relay::retire_prepared_owners(){
    if(!prepared_pool_.has_leases()){prepared_pool_.invalidate_namespace();return;}
    std::exception_ptr failure;try{drain();}catch(...){failure=std::current_exception();}
    batch_.reserve_storage(64u<<10);flush_uniforms();flush_batch();prepared_pool_.retire_leases();
    if(prepared_reference_error_){if(!failure)failure=prepared_reference_error_;prepared_reference_error_=nullptr;}
    try{drain();}catch(...){if(!failure)failure=std::current_exception();}
    prepared_pool_.invalidate_namespace();if(failure)std::rethrow_exception(failure);
}
// The typed draws read producer state and submit final parameters to the backend. Only the
// compatibility renderer needs a second copy of fixed-function and shader constant state.
void D3D9Relay::set_render_state(std::uint32_t s,std::uint32_t v){
    if(!shadow_only_&&s<render.size()&&render[s]==v)return;   // redundant: no packet
    PcD3D9StateDevice::set_render_state(s,v);if(!typed::native_renderer_required&&!shadow_only_)batch_words(OpRenderState,s,v);}
void D3D9Relay::set_texture(std::uint32_t s,std::uint32_t t){
    t=pc_texture_redirect(t);   // Port: TEXTURES changed in a race (pc_d3d9.hpp)
    if(!shadow_only_&&s<textures.size()&&textures[s]==t)return;
    PcD3D9StateDevice::set_texture(s,t);if(!shadow_only_)batch_words(OpTexture,s,t);}
void D3D9Relay::set_texture_stage_state(std::uint32_t s,std::uint32_t t,std::uint32_t v){
    if(!shadow_only_&&s<stage.size()&&t<stage[0].size()&&stage[s][t]==v)return;
    PcD3D9StateDevice::set_texture_stage_state(s,t,v);if(!typed::native_renderer_required&&!shadow_only_)batch_words(OpStageState,s,t,v);}
void D3D9Relay::set_sampler_state(std::uint32_t s,std::uint32_t t,std::uint32_t v){
    if(!shadow_only_&&s<sampler.size()&&t<sampler[0].size()&&sampler[s][t]==v)return;
    PcD3D9StateDevice::set_sampler_state(s,t,v);if(!typed::native_renderer_required&&!shadow_only_)batch_words(OpSamplerState,s,t,v);}
void D3D9Relay::set_vertex_declaration(std::uint32_t v){if(declaration==v)return;PcD3D9StateDevice::set_vertex_declaration(v);batch_words(OpDeclaration,v);}
void D3D9Relay::set_vertex_shader(std::uint32_t v){if(vertex_shader==v)return;PcD3D9StateDevice::set_vertex_shader(v);batch_words(OpVertexShader,v);}
void D3D9Relay::set_pixel_shader(std::uint32_t v){if(pixel_shader==v)return;PcD3D9StateDevice::set_pixel_shader(v);batch_words(OpPixelShader,v);}
void D3D9Relay::set_stream_source(std::uint32_t s,std::uint32_t b,std::uint32_t o,std::uint32_t st){
    if(s<streams.size()){const auto& current=streams[s];if(current.buffer==b&&current.offset==o&&current.stride==st)return;}
    PcD3D9StateDevice::set_stream_source(s,b,o,st);batch_words(OpStream,s,b,o,st);}
void D3D9Relay::set_indices(std::uint32_t b){if(indices==b)return;PcD3D9StateDevice::set_indices(b);batch_words(OpIndices,b);}
void D3D9Relay::set_fvf(std::uint32_t v){if(fvf_==v)return;PcD3D9StateDevice::set_fvf(v);batch_words(OpFvf,v);}
void D3D9Relay::set_transform(std::uint32_t state,const float m[16]){
    // The shadow already represents every queued setter, including draws not yet replayed.
    // Bitwise equality preserves signed zero and NaN payloads in the D3D state.
    const auto* current=state==0x100u?&transform_world:state==2u?&transform_view:state==3u?&transform_proj:nullptr;
    if(current&&std::memcmp(current->data(),m,64)==0)return;
    PcD3D9StateDevice::set_transform(state,m);
    if constexpr(typed::native_renderer_required)return;
    auto* p=batched(OpTransform,16+64);std::memcpy(p,&state,4);std::memcpy(p+16,m,64);}
void D3D9Relay::set_light(std::uint32_t i,const std::uint32_t* l){
    if(i<lights.size()&&std::memcmp(lights[i].data(),l,26*4)==0)return;
    PcD3D9StateDevice::set_light(i,l);
    if constexpr(typed::native_renderer_required)return;
    auto* p=batched(OpLight,16+26*4);std::memcpy(p,&i,4);std::memcpy(p+16,l,26*4);}
void D3D9Relay::light_enable(std::uint32_t i,std::uint32_t on){
    if(i<light_on.size()&&light_on[i]==on)return;
    PcD3D9StateDevice::light_enable(i,on);
    if constexpr(!typed::native_renderer_required)batch_words(OpLightEnable,i,on);}
void D3D9Relay::set_material(const float m[17]){
    if(std::memcmp(material.data(),m,17*4)==0)return;
    PcD3D9StateDevice::set_material(m);
    if constexpr(typed::native_renderer_required)return;
    auto* p=batched(OpMaterial,17*4);std::memcpy(p,m,17*4);}
// Constants equal (bit for bit) to the shadow's are not sent again, as the redundant states above:
// the device already holds them. Per draw the game sets its matrices and colours again, mostly to the
// same values (the six reflection cube faces, PS5 profiling 2026-10-21).
namespace {bool send_all_constants(){static const bool all=std::getenv("OR2_RELAY_ALL_CONSTANTS")!=nullptr;return all;}}   // A/B: every constant sent
void D3D9Relay::set_vertex_shader_constant_f(std::uint32_t start,const float* data,std::uint32_t n){
    if(!shadow_only_&&!send_all_constants()&&n&&start+n<=vs_constants.size()&&std::memcmp(vs_constants[start].data(),data,std::size_t(n)*16)==0)return;
    PcD3D9StateDevice::set_vertex_shader_constant_f(start,data,n);
    if constexpr(typed::native_renderer_required)return;
    static_assert(std::tuple_size_v<decltype(vs_constants)> == 256);
    if(g_relay_defer_constants&&n&&start<vs_constants.size()&&n<=vs_constants.size()-start){pending_vs_.mark(start,n);return;}
    auto* p=batched(OpVsConst,16+std::size_t(n)*16);const std::uint32_t h[2]{start,n};std::memcpy(p,h,8);
    if(n)std::memcpy(p+16,data,std::size_t(n)*16);}
void D3D9Relay::set_pixel_shader_constant_f(std::uint32_t start,const float* data,std::uint32_t n){
    if(!shadow_only_&&!send_all_constants()&&n&&start+n<=ps_constants.size()&&std::memcmp(ps_constants[start].data(),data,std::size_t(n)*16)==0)return;
    PcD3D9StateDevice::set_pixel_shader_constant_f(start,data,n);
    if constexpr(typed::native_renderer_required)return;
    static_assert(std::tuple_size_v<decltype(ps_constants)> == 8);
    if(g_relay_defer_constants&&n&&start<ps_constants.size()&&n<=ps_constants.size()-start){pending_ps_.mark(start,n);return;}
    auto* p=batched(OpPsConst,16+std::size_t(n)*16);const std::uint32_t h[2]{start,n};std::memcpy(p,h,8);
    if(n)std::memcpy(p+16,data,std::size_t(n)*16);}
void D3D9Relay::set_viewport(const std::uint32_t v[6]){
    PcD3D9Device::set_viewport(v);
    auto* p=reserve(OpViewport,24);std::memcpy(p,v,24);publish();}
void D3D9Relay::set_render_target(std::uint32_t index,std::uint32_t surface){
    if(index==0u&&surface)colour_target_=surface;
    words(OpRenderTarget,index,surface);}
void D3D9Relay::set_depth_stencil_surface(std::uint32_t surface){depth_target_=surface;words(OpDepthSurface,surface);}
void D3D9Relay::clear(std::uint32_t flags,std::uint32_t colour,float z,std::uint32_t stencil){
    std::uint32_t zu;std::memcpy(&zu,&z,4);
    const std::array<std::uint32_t,4> key{flags,colour,zu,stencil};
    if(g_relay_coalesce_clear&&last_recorded_op_==OpClear&&last_clear_==key){++stats_.clear_elided;return;}
    words(OpClear,flags,colour,zu,stencil);last_clear_=key;publish(true);}
std::uint32_t D3D9Relay::draw_indexed_primitive(std::uint32_t type,std::int32_t base,std::uint32_t min_index,std::uint32_t vertices,
                                                std::uint32_t start,std::uint32_t count){
    const outrun::platform::gameplay_diag::DrawScope diagnostic_draw(count);if(!diagnostic_draw){return 0u;}
    diagnostic_draw_bindings();

    const std::uint64_t id=enhancements::fsr_draw_identity();   // recorded here, on the game thread
    flush_uniforms();
    batch_words(OpDip,type,std::uint32_t(base),min_index,vertices,start,count,std::uint32_t(id),std::uint32_t(id>>32));   // with its state changes
    flush_batch();publish(!g_relay_grouped_publish);
    return 0u;                                            // the game does not read the HRESULT
}
bool D3D9Relay::try_draw_surface_batch(const PcSurfaceBatch& batch){
    const auto bytes=pc_surface_batch_inline_size(batch.record_count,batch.index_count);
    if(!bytes||bytes>RingSize/2u-Header||!pc_surface_batch_valid(batch))return false;
    // Detailed binding attribution needs the per-record original states. The
    // ordinary reference path records those calls with its existing tracker.
    if constexpr(gameplay_diag::Built)if(gameplay_diag::track_resources.load(std::memory_order_relaxed))return false;
    bool allowed=true;
    for(unsigned draw=0;draw<batch.record_count;++draw){
        const gameplay_diag::DrawScope scope(batch.ranges[draw].primitives);allowed=bool(scope)&&allowed;
    }
    if(!allowed)return true; // Accepted responsibility: the isolation guard suppressed this run.
    auto* destination=reserve(OpSurfaceBatch,bytes);
    pc_surface_batch_detail::write_validated(destination,bytes,batch);
    publish(!g_relay_grouped_publish);return true;
}
namespace {
std::uint32_t up_vertices(std::uint32_t type,std::uint32_t count){
    return type==1?count:type==2?count*2u:type==3?count+1u:type==4?count*3u:(type==5||type==6)?count+2u:0u;}
}
void D3D9Relay::draw_primitive_up(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride){
    const outrun::platform::gameplay_diag::DrawScope diagnostic_draw(count);if(!diagnostic_draw){return;}
    diagnostic_draw_bindings();

    if(!data||!count)return;
    const std::size_t bytes=std::size_t(up_vertices(type,count))*stride;
    auto* p=reserve(OpDpUp,16+bytes);const std::uint32_t h[3]{type,count,stride};std::memcpy(p,h,12);
    if(bytes)std::memcpy(p+16,data,bytes);
    publish(!g_relay_grouped_publish);
}
void D3D9Relay::draw_indexed_primitive_up(std::uint32_t type,std::uint32_t min_vertex,std::uint32_t vertices,std::uint32_t count,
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
    std::memcpy(p+32,indices,ibytes);std::memcpy(p+32+align16(ibytes),data,vbytes);publish(!g_relay_grouped_publish);
}
void D3D9Relay::stretch_rect(std::uint32_t src,const std::int32_t* src_rect,std::uint32_t dst,const std::int32_t* dst_rect,std::uint32_t filter){
    auto* p=reserve(OpStretch,48);
    const std::uint32_t h[4]{src,dst,filter,(src_rect?1u:0u)|(dst_rect?2u:0u)};std::memcpy(p,h,16);
    if(src_rect)std::memcpy(p+16,src_rect,16);
    if(dst_rect)std::memcpy(p+32,dst_rect,16);
    publish(true);
}
void D3D9Relay::scene_query_created(std::uint32_t handle)noexcept{
    if(!handle)return;
    if(handle<platform::PcSoftD3D9Device::QueryBase){native_pass_query_scope_known_=false;return;}
    try{native_pass_query_scopes_.emplace(handle,false);}
    catch(...){native_pass_query_scope_known_=false;} // Ordinary query creation is unchanged.
}
void D3D9Relay::scene_query_issued(std::uint32_t handle,std::uint32_t flags)noexcept{
    const auto found=native_pass_query_scopes_.find(handle);
    if(!flags||(flags&~3u)||found==native_pass_query_scopes_.end()){
        native_pass_query_scope_known_=false;return;
    }
    auto& active=found->second;
    if((flags&2u)&&!active){active=true;++native_pass_active_queries_;}
    if((flags&1u)&&active){active=false;--native_pass_active_queries_;}
}
void D3D9Relay::scene_query_namespace_changed()noexcept{
    native_pass_query_scopes_.clear();native_pass_active_queries_=0u;
    // A D3D state copy/device change does not certify its logical query state.
    native_pass_query_scope_known_=false;
}
void D3D9Relay::query_issue(std::uint32_t q,std::uint32_t flags){
    // ALL calls, including before first native discovery, update the producer
    // ledger before the query packet can become visible to the render thread.
    scene_query_issued(q,flags);
    try{++query_issues_[q];words(OpQueryIssue,q,flags);publish(true);}
    catch(...){native_pass_query_scope_known_=false;throw;}
}
// GetData: the render thread's answer for the latest issue, else S_FALSE and a poll packet
// (one per issue in flight), as a query the GPU has not finished.
std::uint32_t D3D9Relay::query_get_data(std::uint32_t q,std::uint32_t& samples){
    samples=0;
    // Lockstep captures use the device's answer after draining. CPU profiles
    // retain fixed game ticks but opt into the same asynchronous query policy
    // as the backend, without charging this deliberate reference fence to sun work.
    bool synchronous_reference=platform::dev_hooks().fixed_clock;
#if defined(OR2_DEV_HOST_HOOKS)
    static const bool async_profile=std::getenv("OR2_HOST_ASYNC_QUERIES")!=nullptr;
    if(async_profile)synchronous_reference=false;
#endif
    if(synchronous_reference){sync("query_get_data");return d_->query_get_data(q,samples);}
    const auto it=query_issues_.find(q);
    if(it==query_issues_.end()){sync("query_get_data");return d_->query_get_data(q,samples);}   // never issued here: the device's answer
    const auto issue=it->second;
    {std::lock_guard<std::mutex> g(query_mutex_);
     if(const auto a=query_answers_.find(q);a!=query_answers_.end()&&a->second.issue==issue&&a->second.status!=1u){samples=a->second.samples;return a->second.status;}}
    auto& polled=query_polled_[q];
    if(polled.issue!=issue||done_.load(std::memory_order_acquire)>=polled.at){   // no poll of this issue still waiting in the ring
        words(OpQueryPoll,q,issue);publish(true);polled={issue,write_};}
    return 1u;
}
double D3D9Relay::occlusion_sample_density(){
    {std::lock_guard<std::mutex> g(query_mutex_);if(density_known_)return density_;}
    sync("occlusion_sample_density");return d_->occlusion_sample_density();
}

// Calls that create or change device objects: replay everything first.
// Creations: on the render thread in packet order (create_later), the call's data copied.
namespace {
std::shared_ptr<const std::vector<std::uint32_t>> shader_tokens(const std::uint32_t* t){   // up to the END token 0000FFFF
    auto v=std::make_shared<std::vector<std::uint32_t>>();
    if(t)for(std::size_t k=0;;++k){v->push_back(t[k]);if(t[k]==0x0000ffffu)break;}
    return v;
}
}
std::uint32_t D3D9Relay::create_vertex_buffer(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t e){
    if constexpr(typed::native_renderer_required)return 0u;
    const auto h=create_later("create_vertex_buffer",[a,b,c,e](PcD3D9Device& d){return d.create_vertex_buffer(a,b,c,e);});
    forget_buffer(h);if(h&&pending_.count(h)){fresh_buffers_[h]=a;if(!(b&UsageWriteOnly))keep_copy_.insert(h);}return h;}
std::uint32_t D3D9Relay::create_index_buffer(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t e){
    if constexpr(typed::native_renderer_required)return 0u;
    const auto h=create_later("create_index_buffer",[a,b,c,e](PcD3D9Device& d){return d.create_index_buffer(a,b,c,e);});
    forget_buffer(h);if(h&&pending_.count(h)){fresh_buffers_[h]=a;if(!(b&UsageWriteOnly))keep_copy_.insert(h);}return h;}
std::uint32_t D3D9Relay::create_vertex_declaration(const PcVertexElement* e){
    if constexpr(typed::native_renderer_required)return 0u;
    auto list=std::make_shared<std::vector<PcVertexElement>>();
    if(e)for(;;++e){list->push_back(*e);if(e->stream==PcDeclEndStream)break;}
    return create_later("create_vertex_declaration",[list](PcD3D9Device& d){return d.create_vertex_declaration(list->empty()?nullptr:list->data());});}
std::uint32_t D3D9Relay::create_vertex_shader(const std::uint32_t* t){
    if constexpr(typed::native_renderer_required)return 0u;
    const auto tokens=shader_tokens(t);
    return create_later("create_vertex_shader",[this,tokens](PcD3D9Device& d){
        const auto h=d.create_vertex_shader(tokens->empty()?nullptr:tokens->data());
        if(h){shaders_later_.push_back(h);make_resident();}   // R98: its backend work in the frame's margin
        return h;});}
std::uint32_t D3D9Relay::create_pixel_shader(const std::uint32_t* t){
    if constexpr(typed::native_renderer_required)return 0u;
    const auto tokens=shader_tokens(t);
    return create_later("create_pixel_shader",[this,tokens](PcD3D9Device& d){
        const auto h=d.create_pixel_shader(tokens->empty()?nullptr:tokens->data());
        if(h){shaders_later_.push_back(h);make_resident();}   // R98: its backend work in the frame's margin
        return h;});}
std::uint32_t D3D9Relay::create_texture_from_file(const PcTextureFileRequest& q){
    if(typed::native_renderer_required&&q.archive)
        return create_later("retain native texture source",[q](PcD3D9Device& d){return d.create_texture_from_file(q);});
    const auto bytes=std::make_shared<const std::vector<std::uint8_t>>(q.data,q.data?q.data+q.size:q.data);   // the caller may free its file
    // R98: parsed and decoded on the relay's worker from now on (the render thread's creation takes it)
    auto decoded=std::make_shared<platform::PcDecodedTextureFile>();
    decoded->trace=platform::load_trace_context();decoded->request=q;decoded->request.data=bytes->empty()?q.data:bytes->data();decoded->request.decoded=nullptr;decoded->bytes=bytes;
    {std::lock_guard<std::mutex> g(decode_mutex_);
     if(!decode_thread_.joinable())decode_thread_=std::thread([this]{decode_loop();});
     decode_jobs_.push_back(decoded);}
    decode_wake_.notify_one();
    return create_later("create_texture_from_file",[this,q,bytes,decoded](PcD3D9Device& d){
        platform::LoadTraceScope attribution(decoded->trace);platform::LoadOperationTrace timing("texture backend creation");
        PcTextureFileRequest copy=q;copy.data=bytes->empty()?q.data:bytes->data();copy.decoded=decoded;
        const auto h=d.create_texture_from_file(copy);
        if(h){resident_later_.push_back(h);make_resident();}   // its GPU image now if the frame's margin allows
        return h;});}
std::uint32_t D3D9Relay::create_texture_from_owned_file(platform::PcTextureFileRequest q,std::shared_ptr<const std::vector<std::uint8_t>> file){
    // the caller's file kept, not copied; R100: parsed / decoded on the relay's worker (or ahead: q.decoded) and made
    // resident as the others
    auto decoded=q.decoded;
    if(!decoded){
        decoded=std::make_shared<platform::PcDecodedTextureFile>();
        decoded->trace=platform::load_trace_context();decoded->request=q;decoded->request.data=file->data();decoded->request.size=std::uint32_t(file->size());decoded->request.decoded=nullptr;decoded->bytes=file;
        {std::lock_guard<std::mutex> g(decode_mutex_);
         if(!decode_thread_.joinable())decode_thread_=std::thread([this]{decode_loop();});
         decode_jobs_.push_back(decoded);}
        decode_wake_.notify_one();
    }
    return create_later("create_texture_from_file",[this,q,file,decoded](PcD3D9Device& d){
        platform::LoadTraceScope attribution(decoded->trace);platform::LoadOperationTrace timing("texture backend creation");
        PcTextureFileRequest copy=q;copy.data=file->data();copy.size=std::uint32_t(file->size());copy.decoded=decoded;
        const auto h=d.create_texture_from_file(copy);
        if(h){resident_later_.push_back(h);make_resident();}
        return h;});}
std::uint32_t D3D9Relay::create_cube_texture(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t e,std::uint32_t f){
    return create_later("create_cube_texture",[a,b,c,e,f](PcD3D9Device& d){return d.create_cube_texture(a,b,c,e,f);});}
std::uint32_t D3D9Relay::create_texture(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t e,std::uint32_t f,std::uint32_t g){
    return create_later("create_texture",[a,b,c,e,f,g](PcD3D9Device& d){return d.create_texture(a,b,c,e,f,g);});}
std::uint32_t D3D9Relay::create_depth_stencil_surface(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t e,std::uint32_t f,std::uint32_t g){
    return create_later("create_depth_stencil_surface",[a,b,c,e,f,g](PcD3D9Device& d){return d.create_depth_stencil_surface(a,b,c,e,f,g);});}
std::uint32_t D3D9Relay::get_cube_map_surface(std::uint32_t c,std::uint32_t f,std::uint32_t l){return surface(c,f,l,true);}
std::uint32_t D3D9Relay::get_surface_level(std::uint32_t t,std::uint32_t l){return surface(t,0,l,false);}
// The first lookup waits and creates the surface; the relay then keeps one reference, so
// the handle stays the device's surface and later lookups only add the game's reference
// in packet order. Releasing the texture releases the relay's references.
std::uint32_t D3D9Relay::surface(std::uint32_t t,std::uint32_t f,std::uint32_t l,bool cube){
    const std::uint64_t key=(std::uint64_t(t)<<16)|(std::uint64_t(f)<<8)|l;
    if(const auto it=surfaces_.find(key);it!=surfaces_.end()){words(OpAddRef,it->second);return it->second;}
    sync("surface");
    const auto s=cube?d_->get_cube_map_surface(t,f,l):d_->get_surface_level(t,l);
    if(s){d_->add_ref(s);surfaces_[key]=s;held_by_texture_[t].push_back(s);}
    return s;
}
std::uint8_t* D3D9Relay::lock_rect(std::uint32_t s,std::uint32_t& pitch){sync("lock_rect");return d_->lock_rect(s,pitch);}
void D3D9Relay::unlock_rect(std::uint32_t s){sync("unlock_rect");d_->unlock_rect(s);}
std::uint32_t D3D9Relay::create_occlusion_query(){   // on the render thread in packet order, as the objects above
    const std::uint32_t h=d_->reserve_query();
    if(!h){sync("create_occlusion_query");const auto created=d_->create_occlusion_query();
        scene_query_created(created);return created;}
    enqueue([this,h]{
        auto& d=*d_;d.create_next_as(h);const auto got=d.create_occlusion_query();d.create_next_as(0);
        if(got!=h)throw std::runtime_error("render thread: a created query took another handle");});
    scene_query_created(h);return h;
}
void D3D9Relay::add_ref(std::uint32_t h){if(h)words(OpAddRef,h);}
void D3D9Relay::release(std::uint32_t h){
    if(!h)return;
    fresh_buffers_.erase(h);keep_copy_.erase(h);
    // These are caches, not resource references. Even a partial Release may
    // discard them safely; a surviving owner can rebuild from current bytes.
    mirrors_.erase(h);lock_counts_.erase(h);
    words(OpRelease,h);
    if(const auto it=held_by_texture_.find(h);it!=held_by_texture_.end()){
        // Only the texture's last reference matters to the game; the relay's surfaces
        // hold the texture, so they go now (each releases the texture after it).
        for(const auto s:it->second)words(OpRelease,s);
        for(auto k=surfaces_.begin();k!=surfaces_.end();)k=(k->first>>16)==h?surfaces_.erase(k):std::next(k);
        held_by_texture_.erase(it);
    }
}
// Lock / Unlock: the device drops its GPU copy at Unlock, and the draws before it read the
// old bytes. A buffer's first lock (static geometry: once) runs on the device after a wait;
// from its second lock the relay keeps a copy and the written range follows the draws. A new
// buffer the game may read back (keep_copy_) keeps its first lock's copy: no wait at all.
std::uint8_t* D3D9Relay::lock(std::uint32_t h,std::uint32_t off,std::uint32_t size,std::uint32_t flags){
    auto it=mirrors_.find(h);
    if(const auto f=fresh_buffers_.find(h);f!=fresh_buffers_.end()&&it==mirrors_.end()){
        // Never locked, created here: its bytes are zeros on the device too (written by no packet yet).
        const std::uint32_t total=f->second;fresh_buffers_.erase(f);
        if(off>total||size>total-off){created(h,"lock");return d_->lock(h,off,size,flags);}   // the device's answer
        const std::uint32_t n=size?size:total-off;
        if(n<=RingSize/4u){
            ++lock_counts_[h];   // its next lock: the path of a second lock (the copy the relay keeps)
            auto& s=staged_[h];s.bytes.assign(total,0);s.off=off;s.size=n;return s.bytes.data()+off;}
        created(h,"lock");   // too large for a packet: the first lock on the device
    }
    if(it==mirrors_.end()){
        if(++lock_counts_[h]<2u){sync("lock");direct_locks_.insert(h);return d_->lock(h,off,size,flags);}
        sync("lock");
        const auto total=d_->buffer_size(h);
        const auto view=d_->buffer_read_view(h);
        bool mapped=false;
        const auto* base=view.data&&view.size>=total?view.data:nullptr;
        if(!base&&total){base=d_->lock(h,0,total,0x10u);mapped=base!=nullptr;}
        if(!base){direct_locks_.insert(h);return d_->lock(h,off,size,flags);}
        try{it=mirrors_.emplace(h,Mirror{std::vector<std::uint8_t>(base,base+total)}).first;}
        catch(...){if(mapped)try{d_->unlock(h);}catch(...){OR2_PORT_FAULT();}throw;}
        if(mapped)d_->unlock(h);
    }
    auto& m=it->second;
    const auto total=std::uint32_t(m.bytes.size());
    if(off>total||size>total-off)return nullptr;          // the device's answer
    m.off=off;m.size=size?size:total-off;
    if(m.size>RingSize/4u){sync("lock");direct_locks_.insert(h);return d_->lock(h,off,size,flags);}   // too large for a packet
    return m.bytes.data()+off;
}
void D3D9Relay::unlock(std::uint32_t h){
    if(const auto s=staged_.find(h);s!=staged_.end()){   // a fresh buffer's first lock: its range to the device
        const auto& m=s->second;
        if(scene_relay_)scene_relay_->scene.source_buffer_will_change(h);
        auto* p=reserve(OpBufferWrite,16+std::size_t(m.size));
        const std::uint32_t head[4]{h,m.off,m.size,0u};std::memcpy(p,head,16);
        std::memcpy(p+16,m.bytes.data()+m.off,m.size);
        if(keep_copy_.erase(h))mirrors_[h].bytes=std::move(s->second.bytes);   // readable: the device's bytes, kept
        staged_.erase(s);publish();return;
    }
    if(direct_locks_.erase(h)){
        sync("unlock");
        d_->unlock(h);
        if(const auto it=mirrors_.find(h);it!=mirrors_.end()){   // keep the copy equal to the device's bytes
            auto& m=it->second;
            const auto view=d_->buffer_read_view(h);
            if(view.data&&m.off<=view.size&&m.size<=view.size-m.off)std::memcpy(m.bytes.data()+m.off,view.data+m.off,m.size);
            else if(const auto* b=d_->lock(h,m.off,m.size,0x10u)){
                std::memcpy(m.bytes.data()+m.off,b,m.size);d_->unlock(h);
            }
        }
        return;
    }
    const auto it=mirrors_.find(h);
    if(it==mirrors_.end()){
        if(scene_relay_)scene_relay_->scene.source_buffer_will_change(h);
        words(OpBufferWrite,h,0u,0u);return;
    }   // an unlock without lock: the device drops its copy
    const auto& m=it->second;
    if(scene_relay_)scene_relay_->scene.source_buffer_will_change(h);
    auto* p=reserve(OpBufferWrite,16+std::size_t(m.size));
    const std::uint32_t head[4]{h,m.off,m.size,0u};std::memcpy(p,head,16);
    std::memcpy(p+16,m.bytes.data()+m.off,m.size);
    publish();
}
platform::PcBufferReadView D3D9Relay::buffer_read_view(std::uint32_t h){
    if(staged_.count(h)||direct_locks_.count(h))return {};
    if(const auto it=mirrors_.find(h);it!=mirrors_.end()){
        const auto& bytes=it->second.bytes;
        if(bytes.empty()||bytes.size()>std::numeric_limits<std::uint32_t>::max())return {};
        return {bytes.data(),std::uint32_t(bytes.size())};
    }
    created(h,"buffer_read_view");sync("buffer_read_view");
    return d_->buffer_read_view(h);
}
// Lookups of data the render thread never changes (set when the object was created).
std::uint32_t D3D9Relay::buffer_size(std::uint32_t h){
    if(const auto f=fresh_buffers_.find(h);f!=fresh_buffers_.end())return f->second;
    created(h,"buffer_size");return d_->buffer_size(h);}
std::uint32_t D3D9Relay::get_declaration(std::uint32_t h,PcVertexElement* out){created(h,"get_declaration");return d_->get_declaration(h,out);}
bool D3D9Relay::texture_level_size(std::uint32_t t,std::uint32_t l,std::uint32_t& w,std::uint32_t& h){created(t,"texture_level_size");return d_->texture_level_size(t,l,w,h);}

// ---- sprite ----
void D3D9Relay::Sprite::set_transform(const float m[16]){
    auto* p=r_.reserve(OpSpriteTransform,64);std::memcpy(p,m,64);r_.publish();}
void D3D9Relay::Sprite::begin(std::uint32_t flags){
    r_.words(OpSpriteBegin,flags);
    r_.shadow_only_=true;states_.begin(r_,flags);r_.shadow_only_=false;}
void D3D9Relay::Sprite::draw(std::uint32_t texture,const std::int32_t* rect,const float* center,const float* position,std::uint32_t colour){
    const platform::gameplay_diag::DrawScope diagnostic_draw(2u);if(!diagnostic_draw)return;
    if constexpr(platform::gameplay_diag::Built)if(platform::gameplay_diag::track_resources.load()&&platform::gameplay_diag::race_mode(platform::gameplay_diag::mode.load())&&texture)++platform::gameplay_diag::resource_bindings()[texture];

    auto* p=r_.reserve(OpSpriteDraw,56);                 // flags, rect at 16, centre at 32, position at 44
    const std::uint32_t h[4]{texture,colour,(rect?1u:0u)|(center?2u:0u)|(position?4u:0u),0u};std::memcpy(p,h,16);
    if(rect)std::memcpy(p+16,rect,16);
    if(center)std::memcpy(p+32,center,12);
    if(position)std::memcpy(p+44,position,12);
    r_.publish();}
void D3D9Relay::Sprite::end(){
    r_.reserve(OpSpriteEnd,0);r_.publish(true);
    r_.shadow_only_=true;states_.end(r_);r_.shadow_only_=false;}
}
