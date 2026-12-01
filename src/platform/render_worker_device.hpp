#pragma once
// Port (render_worker.hpp): the scene device in front of the render worker. While the worker is
// busy, a main-thread state change or draw is queued behind its commands (the device, the
// relay, has one producer and keeps the PC's call order); a call that returns device state
// (getters, creates, Lock) first waits for the worker. The worker's own calls pass straight through.
#include "platform/pc_d3d9.hpp"
#include "platform/render_worker.hpp"
#include "platform/pc_native_pass_traversal.hpp"
#include "platform/render_worker_ui.hpp"
#include <algorithm>
#include <array>
#include <unordered_map>
#include <vector>

namespace outrun::platform {
class RenderWorkerDevice final:public PcD3D9Device {
public:
    explicit RenderWorkerDevice(PcD3D9Device& inner):d(inner){}
    template<class F> static void queue_ui(F&& f){
        render_worker_submit_ui(std::forward<F>(f));
    }
    PcD3D9Device& inner(){return d;}
    bool retains_bound_texture_tokens()const noexcept override{return d.retains_bound_texture_tokens();}
    float diagnostic_side()const override{return d.diagnostic_side();}
    const PcD3D9StateDevice* state_mirror()const override{
        // A main-thread mirror cannot describe writes still owned by the
        // traversal worker. Serial execution and worker-side calls are safe.
        if(render_worker_running()&&!render_worker_thread()&&!pc_native_pass_traversal_cold_owned())return nullptr;
        return d.state_mirror();
    }
    native_course_api::Transport* native_course_transport()override{
        // This is a producer handoff, never a new scheduler to traversal.
        if(!pc_native_pass_traversal_enabled()||
           (!render_worker_thread()&&!pc_native_pass_traversal_cold_owned()))return nullptr;
        return d.native_course_transport();
    }
    PcPreparedRecipeSupport prepared_recipe_support()const noexcept override{
        auto support=d.prepared_recipe_support();
        // Keep the current target available for ordered lifetime retirement
        // after a worker fence, while declining all new prepared work.
        if(render_worker_running())support.flags=0;
        return support;
    }
    void diagnostic_drain()override{render_worker_fence();d.diagnostic_drain();}
    DiagnosticTextureAlpha diagnostic_texture_alpha(std::uint32_t handle)override{
        // The capture must not inspect resources owned by a live traversal.
        if(render_worker_running()&&!render_worker_thread())return {};
        return d.diagnostic_texture_alpha(handle);
    }
#if OR2_GAMEPLAY_DIAGNOSTICS
    DiagnosticResources diagnostic_resources()override{render_worker_fence();return d.diagnostic_resources();}
#endif

    bool two_sided_stencil_supported()const override{return d.two_sided_stencil_supported();}
#define F render_worker_fence_from(OR2_RENDER_WORKER_CALLER())   // (the wait attributed to the caller: OR2_RENDER_WORKER_SITES)
// R: the worker is busy and this is the main thread: the call is queued behind its commands (arguments copied).
#define R (render_worker_pending()&&!render_worker_thread())
#define Q(...) queue_ui(__VA_ARGS__)
    PcD3D9PipelineBindings pipeline_bindings()const override{F;return d.pipeline_bindings();}
    std::uint32_t create_vertex_buffer(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t e)override{F;return d.create_vertex_buffer(a,b,c,e);}
    std::uint32_t create_index_buffer(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t e)override{F;return d.create_index_buffer(a,b,c,e);}
    std::uint8_t* lock(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t e)override{F;return d.lock(a,b,c,e);}
    void unlock(std::uint32_t a)override{F;d.unlock(a);}
    std::uint32_t buffer_size(std::uint32_t a)override{F;return d.buffer_size(a);}
    PcBufferReadView buffer_read_view(std::uint32_t a)override{F;return d.buffer_read_view(a);}
    std::size_t debug_stencil_nonzero()const override{F;return d.debug_stencil_nonzero();}
    std::array<int,4> debug_stencil_box()const override{F;return d.debug_stencil_box();}
    std::uint64_t debug_colour_sum()const override{F;return d.debug_colour_sum();}
    std::size_t debug_shaded()const override{F;return d.debug_shaded();}
    std::uint32_t create_vertex_declaration(const PcVertexElement* e)override{F;return d.create_vertex_declaration(e);}
    std::uint32_t create_vertex_shader(const std::uint32_t* t)override{F;return d.create_vertex_shader(t);}
    void set_vertex_shader_constant_f(std::uint32_t s,const float* v,std::uint32_t n)override{if(R){std::vector<float> c(v,v+n*4);Q([=,c=std::move(c)]{d.set_vertex_shader_constant_f(s,c.data(),n);});return;}d.set_vertex_shader_constant_f(s,v,n);}
    std::uint32_t create_texture_from_file(const PcTextureFileRequest& r)override{F;return d.create_texture_from_file(r);}
    std::uint32_t create_texture_from_owned_file(PcTextureFileRequest q,std::shared_ptr<const std::vector<std::uint8_t>> file)override{F;return d.create_texture_from_owned_file(q,std::move(file));}   // (R100: kept, not copied)
    bool make_texture_resident(std::uint32_t t)override{F;return d.make_texture_resident(t);}
    bool make_shader_resident(std::uint32_t s)override{F;return d.make_shader_resident(s);}   // R100 (tools/check_device_wrappers.py)
    bool texture_resident_ready(std::uint32_t t)override{F;return d.texture_resident_ready(t);}
    std::size_t texture_file_bytes(std::uint32_t t)const override{F;return d.texture_file_bytes(t);}
    void add_ref(std::uint32_t o)override{if(R){Q([=]{d.add_ref(o);});return;}d.add_ref(o);}
    void release(std::uint32_t o)override{forget(o);if(R){Q([=]{d.release(o);});return;}d.release(o);}
    void release_bound_texture_token(std::uint32_t texture)override{
        if(R){Q([=]{d.release_bound_texture_token(texture);});return;}
        d.release_bound_texture_token(texture);
    }
    std::uint32_t get_render_state(std::uint32_t s)override{F;return d.get_render_state(s);}
    void set_render_state(std::uint32_t s,std::uint32_t v)override{if(R){Q([=]{d.set_render_state(s,v);});return;}d.set_render_state(s,v);}
    std::uint32_t get_texture(std::uint32_t s)override{F;return d.get_texture(s);}
    void set_texture(std::uint32_t s,std::uint32_t t)override{if(R){Q([=]{d.set_texture(s,t);});return;}d.set_texture(s,t);}
    std::uint32_t get_texture_stage_state(std::uint32_t s,std::uint32_t t)override{F;return d.get_texture_stage_state(s,t);}
    void set_texture_stage_state(std::uint32_t s,std::uint32_t t,std::uint32_t v)override{if(R){Q([=]{d.set_texture_stage_state(s,t,v);});return;}d.set_texture_stage_state(s,t,v);}
    std::uint32_t get_sampler_state(std::uint32_t s,std::uint32_t t)override{F;return d.get_sampler_state(s,t);}
    void set_sampler_state(std::uint32_t s,std::uint32_t t,std::uint32_t v)override{if(R){Q([=]{d.set_sampler_state(s,t,v);});return;}d.set_sampler_state(s,t,v);}
    std::uint32_t draw_indexed_primitive(std::uint32_t t,std::int32_t b,std::uint32_t m,std::uint32_t v,std::uint32_t s,std::uint32_t p)override{
        if(R){Q([=]{(void)d.draw_indexed_primitive(t,b,m,v,s,p);});return 0;}return d.draw_indexed_primitive(t,b,m,v,s,p);}
    bool try_draw_surface_batch(const PcSurfaceBatch& batch)override{
        // Decline before consuming borrowed spans when a different producer
        // owns the worker. The caller replays normal copied draw commands.
        if(R)return false;
        return d.try_draw_surface_batch(batch);
    }
    void set_vertex_declaration(std::uint32_t v)override{if(R){Q([=]{d.set_vertex_declaration(v);});return;}d.set_vertex_declaration(v);}
    void set_vertex_shader(std::uint32_t v)override{if(R){Q([=]{d.set_vertex_shader(v);});return;}d.set_vertex_shader(v);}
    void set_stream_source(std::uint32_t s,std::uint32_t b,std::uint32_t o,std::uint32_t t)override{if(R){Q([=]{d.set_stream_source(s,b,o,t);});return;}d.set_stream_source(s,b,o,t);}
    void set_indices(std::uint32_t b)override{if(R){Q([=]{d.set_indices(b);});return;}d.set_indices(b);}
    std::uint32_t create_pixel_shader(const std::uint32_t* t)override{F;return d.create_pixel_shader(t);}
    void set_pixel_shader(std::uint32_t s)override{if(R){Q([=]{d.set_pixel_shader(s);});return;}d.set_pixel_shader(s);}
    void set_pixel_shader_constant_f(std::uint32_t s,const float* v,std::uint32_t n)override{if(R){std::vector<float> c(v,v+n*4);Q([=,c=std::move(c)]{d.set_pixel_shader_constant_f(s,c.data(),n);});return;}d.set_pixel_shader_constant_f(s,v,n);}
    std::uint32_t get_declaration(std::uint32_t v,PcVertexElement* o)override{F;return d.get_declaration(v,o);}
    void set_light(std::uint32_t i,const std::uint32_t* l)override{if(R){std::array<std::uint32_t,26> c;std::copy(l,l+26,c.begin());Q([=]{d.set_light(i,c.data());});return;}d.set_light(i,l);}
    void light_enable(std::uint32_t i,std::uint32_t e)override{if(R){Q([=]{d.light_enable(i,e);});return;}d.light_enable(i,e);}
    void set_material(const float m[17])override{if(R){std::array<float,17> c;std::copy(m,m+17,c.begin());Q([=]{d.set_material(c.data());});return;}d.set_material(m);}
    void draw_indexed_primitive_up(std::uint32_t t,std::uint32_t mv,std::uint32_t v,std::uint32_t c,const void* i,std::uint32_t f,const void* data,std::uint32_t s)override{
        if(R){
            const std::size_t isz=f==0x66u?4u:2u,n=vertex_count(t,c);
            std::vector<std::uint8_t> iv(static_cast<const std::uint8_t*>(i),static_cast<const std::uint8_t*>(i)+n*isz);
            std::vector<std::uint8_t> vv(static_cast<const std::uint8_t*>(data),static_cast<const std::uint8_t*>(data)+std::size_t(mv+v)*s);
            Q([=,iv=std::move(iv),vv=std::move(vv)]{d.draw_indexed_primitive_up(t,mv,v,c,iv.data(),f,vv.data(),s);});return;}
        d.draw_indexed_primitive_up(t,mv,v,c,i,f,data,s);}
    std::uint32_t get_render_target(std::uint32_t i)override{F;return d.get_render_target(i);}
    void set_render_target(std::uint32_t i,std::uint32_t s)override{if(R){Q([=]{d.set_render_target(i,s);});return;}d.set_render_target(i,s);}
    std::uint32_t get_depth_stencil_surface()override{F;return d.get_depth_stencil_surface();}
    std::uint32_t get_back_buffer()override{F;return d.get_back_buffer();}
    void stretch_rect(std::uint32_t s,const std::int32_t* sr,std::uint32_t t,const std::int32_t* tr,std::uint32_t f)override{
        if(R){std::array<std::int32_t,4> a{},b{};if(sr)std::copy(sr,sr+4,a.begin());if(tr)std::copy(tr,tr+4,b.begin());
            const bool ha=sr!=nullptr,hb=tr!=nullptr;Q([=]{d.stretch_rect(s,ha?a.data():nullptr,t,hb?b.data():nullptr,f);});return;}
        d.stretch_rect(s,sr,t,tr,f);}
    bool stretch_twice_supported()override{return d.stretch_twice_supported();}   // a constant of the device
    void stretch_rect_twice(std::uint32_t s,std::uint32_t mw,std::uint32_t mh,std::uint32_t t)override{
        if(R){Q([=]{d.stretch_rect_twice(s,mw,mh,t);});return;}d.stretch_rect_twice(s,mw,mh,t);}
    void set_depth_stencil_surface(std::uint32_t s)override{if(R){Q([=]{d.set_depth_stencil_surface(s);});return;}d.set_depth_stencil_surface(s);}
    void clear(std::uint32_t f,std::uint32_t c,float z,std::uint32_t s)override{if(R){Q([=]{d.clear(f,c,z,s);});return;}d.clear(f,c,z,s);}
    void get_viewport(std::uint32_t o[6])override{F;d.get_viewport(o);}
    void set_viewport(const std::uint32_t v[6])override{if(R){std::array<std::uint32_t,6> c;std::copy(v,v+6,c.begin());Q([=]{d.set_viewport(c.data());});return;}d.set_viewport(v);}
    void draw_primitive_up(std::uint32_t t,std::uint32_t c,const void* data,std::uint32_t s)override{
        if(R){std::vector<std::uint8_t> vv(static_cast<const std::uint8_t*>(data),static_cast<const std::uint8_t*>(data)+vertex_count(t,c)*s);
            Q([=,vv=std::move(vv)]{d.draw_primitive_up(t,c,vv.data(),s);});return;}
        d.draw_primitive_up(t,c,data,s);}
    void set_fvf(std::uint32_t f)override{if(R){Q([=]{d.set_fvf(f);});return;}d.set_fvf(f);}
    void set_transform(std::uint32_t s,const float m[16])override{if(R){std::array<float,16> c;std::copy(m,m+16,c.begin());Q([=]{d.set_transform(s,c.data());});return;}d.set_transform(s,m);}
    // Texture level sizes never change while the handle lives: cached (2D sprites ask per draw).
    bool texture_level_size(std::uint32_t t,std::uint32_t l,std::uint32_t& w,std::uint32_t& h)override{
        if(!render_worker_thread()){const auto it=sizes_.find(key(t,l));if(it!=sizes_.end()){w=it->second.first;h=it->second.second;return true;}}
        F;const bool ok=d.texture_level_size(t,l,w,h);
        if(ok&&!render_worker_thread())sizes_[key(t,l)]={w,h};
        return ok;}
    // The inner sprite is the relay's member object: looked up once (it used to drain the worker each frame).
    PcD3DXSprite* sprite()override{if(!sprite_.s){F;sprite_.s=d.sprite();}return sprite_.s?&sprite_:nullptr;}
    std::uint32_t create_cube_texture(std::uint32_t e,std::uint32_t l,std::uint32_t u,std::uint32_t f,std::uint32_t p)override{F;return d.create_cube_texture(e,l,u,f,p);}
    std::uint32_t create_texture(std::uint32_t w,std::uint32_t h,std::uint32_t l,std::uint32_t u,std::uint32_t f,std::uint32_t p)override{F;return d.create_texture(w,h,l,u,f,p);}
    std::uint32_t create_depth_stencil_surface(std::uint32_t w,std::uint32_t h,std::uint32_t f,std::uint32_t m,std::uint32_t q,std::uint32_t x)override{
        F;return d.create_depth_stencil_surface(w,h,f,m,q,x);}
    std::uint32_t get_cube_map_surface(std::uint32_t c,std::uint32_t f,std::uint32_t l)override{F;return d.get_cube_map_surface(c,f,l);}
    std::uint32_t get_surface_level(std::uint32_t t,std::uint32_t l)override{F;return d.get_surface_level(t,l);}
    std::uint8_t* lock_rect(std::uint32_t s,std::uint32_t& p)override{F;return d.lock_rect(s,p);}
    void unlock_rect(std::uint32_t s)override{F;d.unlock_rect(s);}
    double occlusion_sample_density()override{F;return d.occlusion_sample_density();}
    std::uint32_t create_occlusion_query()override{F;return d.create_occlusion_query();}
    void query_issue(std::uint32_t q,std::uint32_t f)override{if(R){Q([=]{d.query_issue(q,f);});return;}d.query_issue(q,f);}
    // GetData while the worker still has commands: S_FALSE ("not ready yet", a valid D3D9 answer the
    // game polls again) instead of waiting for the worker (the sun's occlusion query each frame).
    std::uint32_t query_get_data(std::uint32_t q,std::uint32_t& s)override{if(R&&query_no_wait){s=0;return 1;}F;return d.query_get_data(q,s);}
    // On the Vita by default; host lockstep checks leave it off (the answer depends on timing).
#if defined(OR2_VITA)
    bool query_no_wait=true;
#else
    bool query_no_wait=false;
#endif
#undef F
#undef R
#undef Q
private:
    std::unordered_map<std::uint64_t,std::pair<std::uint32_t,std::uint32_t>> sizes_;   // main thread only
    static std::uint64_t key(std::uint32_t t,std::uint32_t l){return (std::uint64_t(t)<<8)|l;}
    void forget(std::uint32_t t){if(render_worker_thread()||sizes_.empty())return;for(std::uint32_t l=0;l<16;++l)sizes_.erase(key(t,l));}
    // The device's ID3DXSprite: while the worker is busy, each call is queued behind its commands
    // (arguments copied), as the device setters are. Begin / End save and restore the
    // device states on the worker, in order.
    struct Sprite final:PcD3DXSprite {
        PcD3DXSprite* s{};
        // Queued again, with the game thread's UI layer flag (queue_ui).
        static bool queue(){return render_worker_pending()&&!render_worker_thread();}
        void set_transform(const float m[16])override{
            if(queue()){std::array<float,16> c;std::copy(m,m+16,c.begin());auto* t=s;queue_ui([t,c]{t->set_transform(c.data());});return;}
            s->set_transform(m);}
        void begin(std::uint32_t f)override{if(queue()){auto* t=s;queue_ui([t,f]{t->begin(f);});return;}s->begin(f);}
        void draw(std::uint32_t t,const std::int32_t* r,const float* c,const float* p,std::uint32_t k)override{
            if(queue()){
                struct A{std::int32_t r[4];float c[3],p[3];bool hr,hc,hp;} a{};
                a.hr=r!=nullptr;a.hc=c!=nullptr;a.hp=p!=nullptr;
                if(r)std::copy(r,r+4,a.r);if(c)std::copy(c,c+3,a.c);if(p)std::copy(p,p+3,a.p);
                auto* sp=s;queue_ui([sp,t,k,a]{sp->draw(t,a.hr?a.r:nullptr,a.hc?a.c:nullptr,a.hp?a.p:nullptr,k);});return;}
            s->draw(t,r,c,p,k);}
        void end()override{if(queue()){auto* t=s;queue_ui([t]{t->end();});return;}s->end();}
    } sprite_;
    // Vertices (or indices) a D3DPRIMITIVETYPE needs for `count` primitives.
    static std::size_t vertex_count(std::uint32_t type,std::uint32_t count){
        switch(type){case 1:return count;case 2:return count*2u;case 3:return count+1u;case 4:return count*3u;case 5:case 6:return count+2u;default:return 0;}}
    PcD3D9Device& d;
};
}
