#pragma once
// Typed 2D layer (development switch OR2_TYPED_HUD=1 while it is qualified): the draws of one 2D layer flush (42D710:
// HUD, text, popups, the masked sprites, ID3DXSprite images) become ONE typed pass on the back buffer placed as the 2D
// layer (PassDesc::ui_layer / ui_full_frame), in their original order. The
// required-native flush supplies scene state to the shared effect recorder.
// Textures: the 2D banks' device textures through the backend's texture import (render/typed_backend.hpp, the
// transitional lookup of textures an existing loader made: the same image, no second decode), cached per device
// handle; invalidate() drops the cache where the 2D banks are made or released (a handle can be reused afterwards).
// Photo and movie images use the native sampled texture registry directly.
// ID3DXSprite: TypedSprite queues as D3DX9 does and draws each sprite at End as the backends' own sprites do
// (stage 0 MODULATE, cull none, SRCALPHA / INVSRCALPHA with D3DXSPRITE_ALPHABLEND), through the recorder.
#include "platform/pc_scene_services.hpp"
#include "platform/pc_typed_particles.hpp"
#include "platform/pc_render_raster.hpp"
#include "render/typed_policy.hpp"
#include <array>
#include "enhancements/hud_widescreen.hpp"
#include <atomic>
#include <mutex>
#include <unordered_map>

namespace outrun::platform::typed_2d {
namespace t=render::typed;
inline bool requested(){static const bool on=render::typed::family_requested("OR2_TYPED_HUD");return on;}
inline bool active(){return requested()&&t::backend().frame.load(std::memory_order_acquire)&&
    (t::native_renderer_required||t::backend().texture_import.retain);}
inline typed_particles::Recorder& recorder(){static typed_particles::Recorder r{true};return r;}

// Device texture -> typed import, per backend.
class Textures {
public:
    t::TextureHandle find(std::uint32_t device_texture){
        if(t::NativeTextureTokens::contains(device_texture)){
            const auto texture=t::backend().texture_tokens.find(device_texture);
            return texture?texture->handle:t::TextureHandle{};
        }
        std::lock_guard<std::mutex> g(mutex_);
        auto& b=t::backend();auto* resources=b.resources.load(std::memory_order_acquire);
        if(resources!=owner_){cache_.clear();owner_=resources;}
        if(const auto i=cache_.find(device_texture);i!=cache_.end())return i->second;
        t::TextureHandle h;
        if(b.texture_import.retain)h=b.texture_import.retain(b.texture_import.owner,device_texture).handle;
        if(!h.valid()&&++failures_<=8u)std::fprintf(stderr,"[typed 2d] texture %u: no typed import\n",device_texture);
        cache_[device_texture]=h;
        return h;
    }
    std::uint64_t revision()const noexcept{return revision_.load(std::memory_order_acquire);}
    void forget(std::uint32_t device_texture){
        std::lock_guard<std::mutex> g(mutex_);
        const auto it=cache_.find(device_texture);
        if(it==cache_.end())return;
        if(it->second.valid()&&owner_==t::backend().resources.load(std::memory_order_acquire))owner_->release(it->second);
        cache_.erase(it);
        revision_.fetch_add(1u,std::memory_order_release);
    }
    void invalidate(){
        std::lock_guard<std::mutex> g(mutex_);
        release_all();
        revision_.fetch_add(1u,std::memory_order_release);
    }
private:
    void release_all(){
        if(owner_&&owner_==t::backend().resources.load(std::memory_order_acquire))
            for(const auto& [k,h]:cache_)if(h.valid())owner_->release(h);
        cache_.clear();
    }
    std::mutex mutex_;t::Resources* owner_{};std::unordered_map<std::uint32_t,t::TextureHandle> cache_;unsigned failures_{};
    std::atomic<std::uint64_t> revision_{};
};
inline Textures& textures(){static Textures t;return t;}
inline std::shared_ptr<const typed_particles::TextureLookup> lookup(){
    static const auto l=std::make_shared<const typed_particles::TextureLookup>([](std::uint32_t h){return textures().find(h);});
    return l;
}
// A 2D draw: the typed recorder when active (the state calls already made), else the device.
inline void draw_up(PcSceneServices& d,std::uint32_t type,std::uint32_t count,const void* data,std::uint32_t stride){
    if(active())recorder().draw(d,lookup(),0u,false,type,count,static_cast<const std::uint8_t*>(data),stride);
    else if constexpr(!t::native_renderer_required)d.draw_primitive_up(type,count,data,stride);
}
// The layer flush's pass (one per 42D710 layer range), placed as the 2D layer.
inline void finish(PcRenderGlobals& g,PcSceneServices& d){
    if(active())recorder().finish(g,d,true,enhancements::ui_layer_full_frame());
}

// Authored sprite batch through the recorder.
#if OR2_NATIVE_SCENE_SERVICES
class TypedSprite final {
#else
class TypedSprite final:public PcD3DXSprite {
#endif
public:
    explicit TypedSprite(PcSceneServices& d):d_(d){}
    void set_transform(const float m[16]){for(unsigned k=0;k<16;++k)m_[k]=m[k];}
    void begin(std::uint32_t flags){
        flags_=flags;
        StateAccess state{d_};
        states_.begin(state,flags);
    }
    void draw(std::uint32_t texture,const std::int32_t* rect,const float* center,const float* position,std::uint32_t colour){
        batch_.add(m_,texture,rect,center,position,colour);}
    void end(){
        batch_.flush([&](const PcSpriteDrawBatch::Item& i){draw_now(i);});
        StateAccess state{d_};
        states_.end(state);
    }
private:
    struct StateAccess {
        PcSceneServices& device;
        std::uint32_t get_render_state(std::uint32_t key){return pc_get_render_state(device,key);}
        void set_render_state(std::uint32_t key,std::uint32_t value){pc_set_render_state(device,key,value);}
        std::uint32_t get_texture_stage_state(std::uint32_t slot,std::uint32_t key){return pc_get_texture_stage_state(device,slot,key);}
        void set_texture_stage_state(std::uint32_t slot,std::uint32_t key,std::uint32_t value){pc_set_texture_stage_state(device,slot,key,value);}
    };
    void draw_now(const PcSpriteDrawBatch::Item& i){
        std::uint32_t tw=0,th=0;
        if(i.texture&&!pc_texture_logical_size(d_,i.texture,0,tw,th))return;
        float l=0,tp=0,r=float(tw),b=float(th);
        if(i.has_rect){l=float(i.rect[0]);tp=float(i.rect[1]);r=float(i.rect[2]);b=float(i.rect[3]);}
        const float w=r-l,h=b-tp;
        const float cx=i.has_center?i.center[0]:0.f,cy=i.has_center?i.center[1]:0.f,cz=i.has_center?i.center[2]:0.f;
        const float px=i.has_position?i.position[0]:0.f,py=i.has_position?i.position[1]:0.f,pz=i.has_position?i.position[2]:0.f;
        const float* M=i.transform;
        struct V { float x,y,z,rhw;std::uint32_t c;float u,v; } q[4];
        static_assert(sizeof(V)==28,"FVF 0x144 vertex");
        const float cu[4]{0,w,0,w},cv[4]{0,0,h,h};
        for(unsigned k=0;k<4;++k){
            const float x=cu[k]-cx+px,y=cv[k]-cy+py,z=pz-cz;
            q[k].x=x*M[0]+y*M[4]+z*M[8]+M[12];q[k].y=x*M[1]+y*M[5]+z*M[9]+M[13];q[k].z=x*M[2]+y*M[6]+z*M[10]+M[14];
            q[k].rhw=1.f;q[k].c=i.colour;
            q[k].u=tw?(l+cu[k])/float(tw):0.f;q[k].v=th?(tp+cv[k])/float(th):0.f;
        }
        if constexpr(t::native_renderer_required){
            if(active())recorder().draw_sprite(d_,lookup().get(),i.texture,flags_,reinterpret_cast<const std::uint8_t*>(q),sizeof(V));
            return;
        }
        // The backends' sprite states for this draw (switch_d3d9 Sprite::draw_now), put back after it.
        struct Saved { int stage;std::uint32_t type,value; };
        std::array<Saved,13> saved;
        std::size_t saved_count=0;
        auto rs=[&](std::uint32_t s,std::uint32_t v){saved.at(saved_count++)={-1,s,d_.get_render_state(s)};d_.set_render_state(s,v);};
        auto tss=[&](std::uint32_t st,std::uint32_t ty,std::uint32_t v){saved.at(saved_count++)={int(st),ty,d_.get_texture_stage_state(st,ty)};d_.set_texture_stage_state(st,ty,v);};
        if(!(flags_&2u)){rs(22,1);if(flags_&0x10u){rs(27,1);rs(19,5);rs(20,6);}}
        tss(0,1,4);tss(0,2,2);tss(0,3,0);tss(0,4,4);tss(0,5,2);tss(0,6,0);tss(0,11,0);tss(0,28,1);tss(1,1,1);tss(1,4,1);
        const auto pipe=d_.pipeline_bindings();const auto old_texture=d_.get_texture(0);
        d_.set_texture(0,i.texture);d_.set_pixel_shader(0);d_.set_vertex_shader(0);d_.set_fvf(0x144u);
        draw_up(d_,5,2,q,sizeof(V));
        d_.set_texture(0,old_texture);if(old_texture)d_.release(old_texture);
        d_.set_pixel_shader(pipe.pixel_shader);d_.set_vertex_shader(pipe.vertex_shader);
        if(pipe.declaration)d_.set_vertex_declaration(pipe.declaration);else d_.set_fvf(pipe.fvf);
        while(saved_count){
            const auto& old=saved[--saved_count];
            if(old.stage<0)d_.set_render_state(old.type,old.value);else d_.set_texture_stage_state(std::uint32_t(old.stage),old.type,old.value);
        }
    }
    PcSceneServices& d_;std::uint32_t flags_{};
    PcSpriteDrawStates states_{};PcSpriteDrawBatch batch_{};
    float m_[16]{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
};
}
