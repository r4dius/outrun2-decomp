// VitaD3D9Relay: see vita_d3d9_relay.hpp.
#include "enhancements/hud_widescreen.hpp"
#include "vita_d3d9_relay.hpp"
#include "vita_sampler.hpp"
#include "system/perf.hpp"
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <algorithm>
#include <memory>
#include <cstring>
#include <stdexcept>
namespace outrun::vita_runtime {
using namespace outrun::platform;
namespace {
constexpr std::size_t Header=16;
constexpr std::uint32_t UsageWriteOnly=0x8u;              // D3DUSAGE_WRITEONLY: a buffer the game never reads back                          // op, size; the payload stays 16-byte aligned
constexpr std::size_t align16(std::size_t n){return (n+15u)&~std::size_t(15);}
struct Reader {
    const std::uint8_t* p;
    std::uint32_t u(){std::uint32_t v;std::memcpy(&v,p,4);p+=4;return v;}
    std::int32_t i(){return std::int32_t(u());}
    float f(){float v;std::memcpy(&v,p,4);p+=4;return v;}
};
}
namespace {std::uint64_t now_us(){return sceKernelGetProcessTimeWide();}}
VitaD3D9Relay::VitaD3D9Relay(VitaD3D9Device& device):d_(device),ring_(RingSize){
    wake_=sceKernelCreateSema("or2 render wake",0,0,1<<30,nullptr);
    caught_=sceKernelCreateSema("or2 render caught up",0,0,1<<30,nullptr);   // R18w (wait_done)
}
VitaD3D9Relay::~VitaD3D9Relay(){
    if(started_){
        try{drain();}catch(...){}
        quit_.store(true,std::memory_order_seq_cst);
        sceKernelSignalSema(wake_,1);
        sceKernelWaitThreadEnd(thread_,nullptr,nullptr);sceKernelDeleteThread(thread_);
    }
    if(wake_>=0)sceKernelDeleteSema(wake_);
    if(caught_>=0)sceKernelDeleteSema(caught_);
}
bool VitaD3D9Relay::start(std::string& error){
    // Core 2 (core 0: the game, core 1: the audio mixer; the SceAudioOut feeder there is light),
    // the main thread's priority.
    if(wake_<0||caught_<0){error="cannot create the render thread semaphores";return false;}
    thread_=sceKernelCreateThread("or2 render",&VitaD3D9Relay::worker_entry,0x10000100,0x40000,0,SCE_KERNEL_CPU_MASK_USER_2,nullptr);
    if(thread_<0){error="cannot create the render thread";return false;}
    VitaD3D9Relay* self=this;
    if(sceKernelStartThread(thread_,sizeof self,&self)<0){sceKernelDeleteThread(thread_);thread_=-1;error="cannot start the render thread";return false;}
    started_=true;return true;
}
int VitaD3D9Relay::worker_entry(SceSize,void* argp){
    VitaD3D9Relay* self;std::memcpy(&self,argp,sizeof self);
    sampler_register_render_thread();
    self->worker_loop();
    return sceKernelExitDeleteThread(0);
}
void VitaD3D9Relay::worker_loop(){
    std::uint64_t done=done_.load(std::memory_order_relaxed);
    for(;;){
        std::uint64_t pub=published_.load(std::memory_order_acquire);
        if(pub==done){
            for(unsigned spin=0;spin<20000u&&pub==done&&!quit_.load(std::memory_order_relaxed);++spin)
                pub=published_.load(std::memory_order_acquire);
            if(pub==done){
                // Asleep on the semaphore: publish() signals it when it sees sleeping_ (an extra
                // signal only makes one more pass through this loop).
                sleeping_.store(true,std::memory_order_seq_cst);
                while((pub=published_.load(std::memory_order_seq_cst))==done&&!quit_.load(std::memory_order_seq_cst))
                    sceKernelWaitSema(wake_,1,nullptr);
                sleeping_.store(false,std::memory_order_seq_cst);
                if(pub==done)return;                          // quit
            }
        }
        while(done<pub){
            const std::uint8_t* p=ring_.data()+done%RingSize;
            std::uint32_t size;std::memcpy(&size,p+4,4);
            try{execute(p);}
            catch(const std::exception& e){if(!failed_.load()){failure_=e.what();failed_.store(true,std::memory_order_release);}}
            catch(...){if(!failed_.load()){failure_="render thread: unknown failure";failed_.store(true,std::memory_order_release);}}
            done+=size;
            done_.store(done,std::memory_order_seq_cst);
            // R18w: the game thread waits for this byte (wait_done; seq_cst with its waiting_ store).
            if(waiting_.load(std::memory_order_seq_cst)&&done>=need_.load(std::memory_order_relaxed)){
                waiting_.store(false,std::memory_order_relaxed);sceKernelSignalSema(caught_,1);}
        }
    }
}
std::uint8_t* VitaD3D9Relay::reserve(Op op,std::size_t payload){
    const std::size_t size=align16(Header+payload);
    if(size>RingSize/2u)throw std::runtime_error("render thread: packet larger than the ring");
    std::size_t at=std::size_t(write_%RingSize);
    if(at+size>RingSize){                                // the packet does not fit before the end: pad to it
        const std::uint32_t pad[2]{OpPad,std::uint32_t(RingSize-at)};
        publish(true);
        wait_done(write_+pad[1]-RingSize);
        std::memcpy(ring_.data()+at,pad,8);write_+=pad[1];publish(true);at=0;
    }
    if(write_+size-done_.load(std::memory_order_acquire)>RingSize){   // the worker is a ring behind
        publish(true);
        const std::uint64_t t0=now_us();
        wait_done(write_+size-RingSize);
        ++stats_.waits;stats_.wait_ticks+=now_us()-t0;
    }
    std::uint8_t* p=ring_.data()+at;
    // Use the existing header padding: no extra packet, allocation or wait.
    const std::uint32_t head[4]{op,std::uint32_t(size),std::uint32_t(enhancements::ui_layer_flush()),0};std::memcpy(p,head,sizeof head);
    write_+=size;++stats_.packets;stats_.bytes+=size;
    return p+Header;
}
void VitaD3D9Relay::publish(bool force){
    if(write_==last_published_||(!force&&write_-last_published_<8192u))return;
    last_published_=write_;
    published_.store(write_,std::memory_order_seq_cst);
    if(sleeping_.load(std::memory_order_seq_cst))sceKernelSignalSema(wake_,1);
}
void VitaD3D9Relay::drain(){
    OR2_PERF_ZONE("vita wait: render thread (drain)");
    publish(true);
    if(done_.load(std::memory_order_acquire)!=write_){
        const std::uint64_t t0=now_us();
        wait_done(write_);
        ++stats_.waits;stats_.wait_ticks+=now_us()-t0;
    }
    pending_.clear();
    if(failed_.load(std::memory_order_acquire)){
        failed_.store(false);throw std::runtime_error(failure_);}
}
// R18w: until the worker has replayed `need` bytes: a short spin (most waits end there), then
// asleep on caught_, which the worker signals once done_ reaches need_. A signal left over from a
// wait that ended in its last check only makes one more pass through the loop.
void VitaD3D9Relay::wait_done(std::uint64_t need){
    for(unsigned spin=0;done_.load(std::memory_order_acquire)<need;){
        if(spin<2000u){++spin;continue;}
        if(!started_)throw std::runtime_error("render thread: wait without the thread");
        need_.store(need,std::memory_order_relaxed);
        waiting_.store(true,std::memory_order_seq_cst);
        if(done_.load(std::memory_order_seq_cst)>=need){waiting_.store(false,std::memory_order_relaxed);break;}
        sceKernelWaitSema(caught_,1,nullptr);
    }
}
// R18x: a creation on the worker in packet order, with the handle reserved now (no drain).
std::uint32_t VitaD3D9Relay::create_later(std::function<std::uint32_t(PcD3D9Device&)> make){
    const std::uint32_t h=d_.reserve_handle();
    if(!h){sync();return make(d_);}
    // A failed creation leaves h without an object (the device's error list says why), as the 0 the
    // call returns in place: binding it binds nothing.
    enqueue([this,h,make=std::move(make)]{
        auto& dev=d_;dev.create_next_as(h);
        std::uint32_t got=0;
        try{got=make(dev);}catch(...){dev.create_next_as(0);throw;}
        dev.create_next_as(0);
        if(got&&got!=h)throw std::runtime_error("render thread: a created object took another handle");});
    pending_[h]=write_;
    return h;
}
void VitaD3D9Relay::created(std::uint32_t h){
    const auto it=pending_.find(h);
    if(it==pending_.end())return;
    const std::uint64_t at=it->second;pending_.erase(it);
    if(done_.load(std::memory_order_acquire)>=at)return;
    publish(true);
    const std::uint64_t t0=now_us();
    wait_done(at);
    ++stats_.waits;stats_.wait_ticks+=now_us()-t0;++stats_.syncs;
    if(failed_.load(std::memory_order_acquire)){failed_.store(false);throw std::runtime_error(failure_);}
}
void VitaD3D9Relay::sync(){++stats_.syncs;drain();}
void VitaD3D9Relay::frame_begun(std::uint32_t pc_w,std::uint32_t pc_h){
    const std::uint32_t full[6]{0,0,pc_w?pc_w:640u,pc_h?pc_h:480u,0,0x3f800000u};
    PcD3D9Device::set_viewport(full);                   // begin_frame's viewport (the relay's copy)
    colour_target_=PcSoftD3D9Device::BackBuffer;depth_target_=PcSoftD3D9Device::DepthBuffer;
    frame_active_=true;
}
void VitaD3D9Relay::enqueue(std::function<void()> fn){
    auto* heap=new std::function<void()>(std::move(fn));
    auto* p=reserve(OpCall,sizeof heap);std::memcpy(p,&heap,sizeof heap);publish(true);
}

// ---- replay (core 1) ----
void VitaD3D9Relay::execute(const std::uint8_t* packet){
    std::uint32_t op;std::memcpy(&op,packet,4);
    if(op==OpPad)return;   // padding has no draw context
    std::uint32_t ui;std::memcpy(&ui,packet+8,4);
    const enhancements::UiLayerFlushScope layer(ui!=0);   // restore even when replay throws
    Reader r{packet+Header};
    auto& d=d_;
    switch(op){
    case OpPad:break;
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
        d.stretch_rect(src,(flags&1u)?a:nullptr,dst,(flags&2u)?b:nullptr,filter);break;}
    case OpQueryIssue:{
        const auto q=r.u(),flags=r.u();d.query_issue(q,flags);
        if(flags&2u){const double density=d.occlusion_sample_density();QueryGuard g(query_lock_);density_=density;density_known_=true;}
        break;}
    case OpQueryPoll:{
        const auto q=r.u(),issue=r.u();std::uint32_t samples=0;const auto status=d.query_get_data(q,samples);
        QueryGuard g(query_lock_);query_answers_[q]={issue,status,samples};break;}
    case OpBufferWrite:{
        const auto h=r.u(),off=r.u(),n=r.u(),flags=r.u();
        if(n)if(auto* dst=d.lock(h,off,n,flags))std::memcpy(dst,packet+Header+16,n);
        d.unlock(h);break;}
    case OpSpriteTransform:d.sprite()->set_transform(reinterpret_cast<const float*>(r.p));break;
    case OpSpriteBegin:d.sprite()->begin(r.u());break;
    case OpSpriteDraw:{
        const auto tex=r.u(),colour=r.u(),flags=r.u();r.u();
        std::int32_t rect[4];for(auto& x:rect)x=r.i();
        float c[3],p[3];for(auto& x:c)x=r.f();for(auto& x:p)x=r.f();
        d.sprite()->draw(tex,(flags&1u)?rect:nullptr,(flags&2u)?c:nullptr,(flags&4u)?p:nullptr,colour);break;}
    case OpSpriteEnd:d.sprite()->end();break;
    case OpCall:{std::function<void()>* fn;std::memcpy(&fn,r.p,sizeof fn);
        struct Free{std::function<void()>* f;~Free(){delete f;}} free{fn};(*fn)();break;}
    case OpAddRef:d.add_ref(r.u());break;
    case OpRelease:d.release(r.u());break;
    default:throw std::runtime_error("render thread: unknown packet");
    }
}

// ---- recording (core 0) ----
void VitaD3D9Relay::set_render_state(std::uint32_t s,std::uint32_t v){
    if(!shadow_only_&&s<render.size()&&render[s]==v)return;   // redundant: no packet
    PcD3D9StateDevice::set_render_state(s,v);if(!shadow_only_)words(OpRenderState,s,v);}
void VitaD3D9Relay::set_texture(std::uint32_t s,std::uint32_t t){
    if(!shadow_only_&&s<textures.size()&&textures[s]==t)return;
    PcD3D9StateDevice::set_texture(s,t);if(!shadow_only_)words(OpTexture,s,t);}
void VitaD3D9Relay::set_texture_stage_state(std::uint32_t s,std::uint32_t t,std::uint32_t v){
    if(!shadow_only_&&s<stage.size()&&t<stage[0].size()&&stage[s][t]==v)return;
    PcD3D9StateDevice::set_texture_stage_state(s,t,v);if(!shadow_only_)words(OpStageState,s,t,v);}
void VitaD3D9Relay::set_sampler_state(std::uint32_t s,std::uint32_t t,std::uint32_t v){
    if(!shadow_only_&&s<sampler.size()&&t<sampler[0].size()&&sampler[s][t]==v)return;
    PcD3D9StateDevice::set_sampler_state(s,t,v);if(!shadow_only_)words(OpSamplerState,s,t,v);}
void VitaD3D9Relay::set_vertex_declaration(std::uint32_t v){if(declaration==v)return;PcD3D9StateDevice::set_vertex_declaration(v);words(OpDeclaration,v);}
void VitaD3D9Relay::set_vertex_shader(std::uint32_t v){if(vertex_shader==v)return;PcD3D9StateDevice::set_vertex_shader(v);words(OpVertexShader,v);}
void VitaD3D9Relay::set_pixel_shader(std::uint32_t v){if(pixel_shader==v)return;PcD3D9StateDevice::set_pixel_shader(v);words(OpPixelShader,v);}
void VitaD3D9Relay::set_stream_source(std::uint32_t s,std::uint32_t b,std::uint32_t o,std::uint32_t st){
    PcD3D9StateDevice::set_stream_source(s,b,o,st);words(OpStream,s,b,o,st);}
void VitaD3D9Relay::set_indices(std::uint32_t b){if(indices==b)return;PcD3D9StateDevice::set_indices(b);words(OpIndices,b);}
void VitaD3D9Relay::set_fvf(std::uint32_t v){if(fvf_==v)return;PcD3D9StateDevice::set_fvf(v);words(OpFvf,v);}
void VitaD3D9Relay::set_transform(std::uint32_t state,const float m[16]){
    PcD3D9StateDevice::set_transform(state,m);
    auto* p=reserve(OpTransform,16+64);std::memcpy(p,&state,4);std::memcpy(p+16,m,64);publish();}
void VitaD3D9Relay::set_light(std::uint32_t i,const std::uint32_t* l){
    PcD3D9StateDevice::set_light(i,l);
    auto* p=reserve(OpLight,16+26*4);std::memcpy(p,&i,4);std::memcpy(p+16,l,26*4);publish();}
void VitaD3D9Relay::light_enable(std::uint32_t i,std::uint32_t on){PcD3D9StateDevice::light_enable(i,on);words(OpLightEnable,i,on);}
void VitaD3D9Relay::set_material(const float m[17]){
    PcD3D9StateDevice::set_material(m);
    auto* p=reserve(OpMaterial,17*4);std::memcpy(p,m,17*4);publish();}
void VitaD3D9Relay::set_vertex_shader_constant_f(std::uint32_t start,const float* data,std::uint32_t n){
    PcD3D9StateDevice::set_vertex_shader_constant_f(start,data,n);
    auto* p=reserve(OpVsConst,16+std::size_t(n)*16);const std::uint32_t h[2]{start,n};std::memcpy(p,h,8);
    if(n)std::memcpy(p+16,data,std::size_t(n)*16);
    publish();}
void VitaD3D9Relay::set_pixel_shader_constant_f(std::uint32_t start,const float* data,std::uint32_t n){
    PcD3D9StateDevice::set_pixel_shader_constant_f(start,data,n);
    auto* p=reserve(OpPsConst,16+std::size_t(n)*16);const std::uint32_t h[2]{start,n};std::memcpy(p,h,8);
    if(n)std::memcpy(p+16,data,std::size_t(n)*16);
    publish();}
void VitaD3D9Relay::set_viewport(const std::uint32_t v[6]){
    PcD3D9Device::set_viewport(v);
    auto* p=reserve(OpViewport,24);std::memcpy(p,v,24);publish();}
void VitaD3D9Relay::set_render_target(std::uint32_t index,std::uint32_t surface){
    if(index==0u&&surface)colour_target_=surface;
    words(OpRenderTarget,index,surface);}
void VitaD3D9Relay::set_depth_stencil_surface(std::uint32_t surface){depth_target_=surface;words(OpDepthSurface,surface);}
void VitaD3D9Relay::clear(std::uint32_t flags,std::uint32_t colour,float z,std::uint32_t stencil){
    std::uint32_t zu;std::memcpy(&zu,&z,4);words(OpClear,flags,colour,zu,stencil);publish(true);}
std::uint32_t VitaD3D9Relay::draw_indexed_primitive(std::uint32_t type,std::int32_t base,std::uint32_t min_index,std::uint32_t vertices,
                                                      std::uint32_t start,std::uint32_t count){
    words(OpDip,type,std::uint32_t(base),min_index,vertices,start,count);publish(true);
    return 0u;                                            // the game does not read the HRESULT
}
namespace {
std::uint32_t up_vertices(std::uint32_t type,std::uint32_t count){
    return type==1?count:type==2?count*2u:type==3?count+1u:type==4?count*3u:(type==5||type==6)?count+2u:0u;}
}
void VitaD3D9Relay::draw_primitive_up(std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride){
    if(!data||!count)return;
    const std::size_t bytes=std::size_t(up_vertices(type,count))*stride;
    auto* p=reserve(OpDpUp,16+bytes);const std::uint32_t h[3]{type,count,stride};std::memcpy(p,h,12);
    if(bytes)std::memcpy(p+16,data,bytes);
    publish(true);
}
void VitaD3D9Relay::draw_indexed_primitive_up(std::uint32_t type,std::uint32_t min_vertex,std::uint32_t vertices,std::uint32_t count,
                                                const void* indices,std::uint32_t index_format,const void* data,std::uint32_t stride){
    if(!count||!indices||!data)return;
    const std::size_t total=type==4?std::size_t(count)*3:(type==5||type==6)?std::size_t(count)+2:0;
    if(!total){PcD3D9StateDevice::draw_indexed_primitive_up(type,min_vertex,vertices,count,indices,index_format,data,stride);return;}   // its error
    const std::size_t isize=index_format==0x66u?4u:2u,ibytes=total*isize;
    std::uint32_t top=0;
    for(std::size_t i=0;i<total;++i)top=std::max(top,index_format==0x66u?static_cast<const std::uint32_t*>(indices)[i]:std::uint32_t(static_cast<const std::uint16_t*>(indices)[i]));
    const std::size_t vbytes=(std::size_t(top)+1u)*stride;
    auto* p=reserve(OpDipUp,32+align16(ibytes)+vbytes);
    const std::uint32_t h[7]{type,min_vertex,vertices,count,index_format,stride,std::uint32_t(ibytes)};std::memcpy(p,h,28);
    std::memcpy(p+32,indices,ibytes);std::memcpy(p+32+align16(ibytes),data,vbytes);publish(true);
}
void VitaD3D9Relay::stretch_rect(std::uint32_t src,const std::int32_t* src_rect,std::uint32_t dst,const std::int32_t* dst_rect,std::uint32_t filter){
    auto* p=reserve(OpStretch,48);
    const std::uint32_t h[4]{src,dst,filter,(src_rect?1u:0u)|(dst_rect?2u:0u)};std::memcpy(p,h,16);
    if(src_rect)std::memcpy(p+16,src_rect,16);
    if(dst_rect)std::memcpy(p+32,dst_rect,16);
    publish(true);
}
void VitaD3D9Relay::query_issue(std::uint32_t q,std::uint32_t flags){++query_issues_[q];words(OpQueryIssue,q,flags);publish(true);}
// GetData: the worker's answer for the latest issue, else S_FALSE and a poll packet (one per
// issue in flight), as a query the GPU has not finished.
std::uint32_t VitaD3D9Relay::query_get_data(std::uint32_t q,std::uint32_t& samples){
    samples=0;
    const auto it=query_issues_.find(q);
    if(it==query_issues_.end()){sync();return d_.query_get_data(q,samples);}   // never issued here: the device's answer
    const auto issue=it->second;
    {QueryGuard g(query_lock_);
     if(const auto a=query_answers_.find(q);a!=query_answers_.end()&&a->second.issue==issue&&a->second.status!=1u){samples=a->second.samples;return a->second.status;}}
    auto& polled=query_polled_[q];
    if(polled.issue!=issue||done_.load(std::memory_order_acquire)>=polled.at){   // no poll of this issue still waiting in the ring
        words(OpQueryPoll,q,issue);publish(true);polled={issue,write_};}
    return 1u;
}
double VitaD3D9Relay::occlusion_sample_density(){
    {QueryGuard g(query_lock_);if(density_known_)return density_;}
    sync();return d_.occlusion_sample_density();
}

// Calls that create device objects: on the worker in packet order (R18x create_later), the call's
// data copied; the others that change device objects replay everything first.
namespace {
std::shared_ptr<const std::vector<std::uint32_t>> shader_tokens(const std::uint32_t* t){   // up to the END token 0000FFFF
    auto v=std::make_shared<std::vector<std::uint32_t>>();
    if(t)for(std::size_t k=0;;++k){v->push_back(t[k]);if(t[k]==0x0000ffffu)break;}
    return v;
}
}
std::uint32_t VitaD3D9Relay::create_vertex_buffer(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t e){
    const auto h=create_later([a,b,c,e](PcD3D9Device& dev){return dev.create_vertex_buffer(a,b,c,e);});
    forget_buffer(h);if(h&&pending_.count(h)){fresh_buffers_[h]=a;if(!(b&UsageWriteOnly))keep_copy_.insert(h);}return h;}
std::uint32_t VitaD3D9Relay::create_index_buffer(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t e){
    const auto h=create_later([a,b,c,e](PcD3D9Device& dev){return dev.create_index_buffer(a,b,c,e);});
    forget_buffer(h);if(h&&pending_.count(h)){fresh_buffers_[h]=a;if(!(b&UsageWriteOnly))keep_copy_.insert(h);}return h;}
std::uint32_t VitaD3D9Relay::create_vertex_declaration(const PcVertexElement* e){
    auto list=std::make_shared<std::vector<PcVertexElement>>();
    if(e)for(;;++e){list->push_back(*e);if(e->stream==PcDeclEndStream)break;}
    return create_later([list](PcD3D9Device& dev){return dev.create_vertex_declaration(list->empty()?nullptr:list->data());});}
std::uint32_t VitaD3D9Relay::create_vertex_shader(const std::uint32_t* t){
    const auto tokens=shader_tokens(t);
    return create_later([tokens](PcD3D9Device& dev){return dev.create_vertex_shader(tokens->empty()?nullptr:tokens->data());});}
std::uint32_t VitaD3D9Relay::create_pixel_shader(const std::uint32_t* t){
    const auto tokens=shader_tokens(t);
    return create_later([tokens](PcD3D9Device& dev){return dev.create_pixel_shader(tokens->empty()?nullptr:tokens->data());});}
std::uint32_t VitaD3D9Relay::create_texture_from_file(const PcTextureFileRequest& q){
    const auto bytes=std::make_shared<const std::vector<std::uint8_t>>(q.data,q.data?q.data+q.size:q.data);   // the caller may free its file
    return create_later([q,bytes](PcD3D9Device& dev){
        PcTextureFileRequest copy=q;copy.data=bytes->empty()?q.data:bytes->data();return dev.create_texture_from_file(copy);});}
// R100 (common relay): the caller's file kept instead of copied (an HD pack picture is up to 64 MiB).
std::uint32_t VitaD3D9Relay::create_texture_from_owned_file(PcTextureFileRequest q,std::shared_ptr<const std::vector<std::uint8_t>> file){
    return create_later([q,file](PcD3D9Device& dev){
        PcTextureFileRequest copy=q;copy.data=file->data();copy.size=std::uint32_t(file->size());return dev.create_texture_from_file(copy);});}
std::uint32_t VitaD3D9Relay::create_cube_texture(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t e,std::uint32_t f){
    return create_later([a,b,c,e,f](PcD3D9Device& dev){return dev.create_cube_texture(a,b,c,e,f);});}
std::uint32_t VitaD3D9Relay::create_texture(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t e,std::uint32_t f,std::uint32_t g){
    return create_later([a,b,c,e,f,g](PcD3D9Device& dev){return dev.create_texture(a,b,c,e,f,g);});}
std::uint32_t VitaD3D9Relay::create_depth_stencil_surface(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t e,std::uint32_t f,std::uint32_t g){
    return create_later([a,b,c,e,f,g](PcD3D9Device& dev){return dev.create_depth_stencil_surface(a,b,c,e,f,g);});}
std::uint32_t VitaD3D9Relay::get_cube_map_surface(std::uint32_t c,std::uint32_t f,std::uint32_t l){return surface(c,f,l,true);}
std::uint32_t VitaD3D9Relay::get_surface_level(std::uint32_t t,std::uint32_t l){return surface(t,0,l,false);}
// The first lookup waits and creates the surface; the relay then keeps one reference, so the
// handle stays the device's surface and later lookups only add the game's reference in packet
// order. Releasing the texture releases the relay's references.
std::uint32_t VitaD3D9Relay::surface(std::uint32_t t,std::uint32_t f,std::uint32_t l,bool cube){
    const std::uint64_t key=(std::uint64_t(t)<<16)|(std::uint64_t(f)<<8)|l;
    if(const auto it=surfaces_.find(key);it!=surfaces_.end()){words(OpAddRef,it->second);return it->second;}
    sync();
    const auto s=cube?d_.get_cube_map_surface(t,f,l):d_.get_surface_level(t,l);
    if(s){d_.add_ref(s);surfaces_[key]=s;held_by_texture_[t].push_back(s);}
    return s;
}
std::uint8_t* VitaD3D9Relay::lock_rect(std::uint32_t s,std::uint32_t& pitch){sync();return d_.lock_rect(s,pitch);}
void VitaD3D9Relay::unlock_rect(std::uint32_t s){sync();d_.unlock_rect(s);}
std::uint32_t VitaD3D9Relay::create_occlusion_query(){   // R18x: on the worker in packet order, the handle reserved now
    const std::uint32_t h=d_.reserve_query();
    if(!h){sync();return d_.create_occlusion_query();}
    enqueue([this,h]{
        auto& dev=d_;dev.create_next_as(h);const auto got=dev.create_occlusion_query();dev.create_next_as(0);
        if(got!=h)throw std::runtime_error("render thread: a created query took another handle");});
    return h;
}
void VitaD3D9Relay::add_ref(std::uint32_t h){if(h)words(OpAddRef,h);}
void VitaD3D9Relay::release(std::uint32_t h){
    if(!h)return;
    fresh_buffers_.erase(h);keep_copy_.erase(h);
    words(OpRelease,h);
    if(const auto it=held_by_texture_.find(h);it!=held_by_texture_.end()){
        // Only the texture's last reference matters to the game; the relay's surfaces hold the
        // texture, so they go now (each releases the texture after it).
        for(const auto s:it->second)words(OpRelease,s);
        for(auto k=surfaces_.begin();k!=surfaces_.end();)k=(k->first>>16)==h?surfaces_.erase(k):std::next(k);
        held_by_texture_.erase(it);
    }
}
// Lock / Unlock: the sceGxm device records the locked range (and its DISCARD / NOOVERWRITE flags)
// for its GPU copy, made when a replayed draw reads the buffer. A buffer's first lock (static
// geometry: once) runs on the device after a wait; from its second lock the relay keeps a copy
// and the written range follows the draws as a packet, with the lock's flags.
std::uint8_t* VitaD3D9Relay::lock(std::uint32_t h,std::uint32_t off,std::uint32_t size,std::uint32_t flags){
    auto it=mirrors_.find(h);
    if(const auto f=fresh_buffers_.find(h);f!=fresh_buffers_.end()&&it==mirrors_.end()){   // R18x
        // Never locked, created here: its bytes are zeros on the device too (written by no packet yet).
        const std::uint32_t total=f->second;fresh_buffers_.erase(f);
        if(off>total||size>total-off){created(h);return d_.lock(h,off,size,flags);}   // the device's answer
        const std::uint32_t n=size?size:total-off;
        if(n<=RingSize/4u){
            ++lock_counts_[h];   // its next lock: the path of a second lock (the copy the relay keeps)
            auto& s=staged_[h];s.bytes.assign(total,0);s.off=off;s.size=n;s.flags=flags;return s.bytes.data()+off;}
        created(h);   // too large for a packet: the first lock on the device
    }
    if(it==mirrors_.end()){
        if(++lock_counts_[h]<2u){sync();direct_locks_.insert(h);return d_.lock(h,off,size,flags);}
        sync();
        const auto total=d_.buffer_size(h);
        const auto* base=total?d_.lock(h,0,total,0):nullptr;
        if(base)d_.unlock(h);
        if(!base){direct_locks_.insert(h);return d_.lock(h,off,size,flags);}
        it=mirrors_.emplace(h,Mirror{std::vector<std::uint8_t>(base,base+total)}).first;
    }
    auto& m=it->second;
    const auto total=std::uint32_t(m.bytes.size());
    if(off>total||size>total-off)return nullptr;          // the device's answer
    m.off=off;m.size=size?size:total-off;m.flags=flags;
    if(m.size>RingSize/4u){sync();direct_locks_.insert(h);return d_.lock(h,off,size,flags);}   // too large for a packet
    return m.bytes.data()+off;
}
void VitaD3D9Relay::unlock(std::uint32_t h){
    if(const auto s=staged_.find(h);s!=staged_.end()){   // R18x: a fresh buffer's first lock: its range to the device
        const auto& m=s->second;
        auto* p=reserve(OpBufferWrite,16+std::size_t(m.size));
        const std::uint32_t head[4]{h,m.off,m.size,m.flags};std::memcpy(p,head,16);
        std::memcpy(p+16,m.bytes.data()+m.off,m.size);
        if(keep_copy_.erase(h))mirrors_[h].bytes=std::move(s->second.bytes);   // readable: the device's bytes, kept
        staged_.erase(s);publish();return;
    }
    if(direct_locks_.erase(h)){
        sync();
        if(const auto it=mirrors_.find(h);it!=mirrors_.end()){   // keep the copy equal to the device's bytes
            auto& m=it->second;
            if(const auto* b=d_.lock(h,m.off,m.size,0))std::memcpy(m.bytes.data()+m.off,b,m.size);
        }
        d_.unlock(h);return;
    }
    const auto it=mirrors_.find(h);
    if(it==mirrors_.end()){words(OpBufferWrite,h,0u,0u,0u);return;}   // an unlock without lock: the device drops its copy
    const auto& m=it->second;
    auto* p=reserve(OpBufferWrite,16+std::size_t(m.size));
    const std::uint32_t head[4]{h,m.off,m.size,m.flags};std::memcpy(p,head,16);
    std::memcpy(p+16,m.bytes.data()+m.off,m.size);
    publish();
}
// Lookups of data the worker never changes (set when the object was created).
std::uint32_t VitaD3D9Relay::buffer_size(std::uint32_t h){
    if(const auto f=fresh_buffers_.find(h);f!=fresh_buffers_.end())return f->second;
    created(h);return d_.buffer_size(h);}
std::uint32_t VitaD3D9Relay::get_declaration(std::uint32_t h,PcVertexElement* out){created(h);return d_.get_declaration(h,out);}
bool VitaD3D9Relay::texture_level_size(std::uint32_t t,std::uint32_t l,std::uint32_t& w,std::uint32_t& h){created(t);return d_.texture_level_size(t,l,w,h);}

// ---- sprite ----
void VitaD3D9Relay::Sprite::set_transform(const float m[16]){
    auto* p=r_.reserve(OpSpriteTransform,64);std::memcpy(p,m,64);r_.publish();}
void VitaD3D9Relay::Sprite::begin(std::uint32_t flags){
    r_.words(OpSpriteBegin,flags);
    r_.shadow_only_=true;states_.begin(r_,flags);r_.shadow_only_=false;}
void VitaD3D9Relay::Sprite::draw(std::uint32_t texture,const std::int32_t* rect,const float* center,const float* position,std::uint32_t colour){
    auto* p=r_.reserve(OpSpriteDraw,56);                 // flags, rect at 16, centre at 32, position at 44
    const std::uint32_t h[4]{texture,colour,(rect?1u:0u)|(center?2u:0u)|(position?4u:0u),0u};std::memcpy(p,h,16);
    if(rect)std::memcpy(p+16,rect,16);
    if(center)std::memcpy(p+32,center,12);
    if(position)std::memcpy(p+44,position,12);
    r_.publish();}
void VitaD3D9Relay::Sprite::end(){
    r_.reserve(OpSpriteEnd,0);r_.publish(true);
    r_.shadow_only_=true;states_.end(r_);r_.shadow_only_=false;}
}
