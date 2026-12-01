#pragma once
// A short transition between resident asset profiles. Capture the completed
// scene before its UI, then replace the banks on the following frame. Only
// the new scene is rendered during the fade; the old scene is a GPU image.
#include "platform/pc_scene_services.hpp"
#include "render/typed_backend.hpp"
#include "render/typed_policy.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstring>
#include <utility>

namespace outrun::platform {
class PcAppearanceTransition {
public:
    using Clock=std::chrono::steady_clock;
    static constexpr auto Duration=std::chrono::milliseconds(120);
    // Called only once the requested textures/model files are ready. A ready
    // capture is consumed by changed(), not by each bank in the same swap.
    bool prepare(){if(!seen_||staged_)return true;requested_=true;return false;}
    void changed(){
        active_=staged_&&(render::typed::native_renderer_required?native_.captured:source_!=0);
        started_=false;staged_=false;
    }
    bool work_pending()const{return requested_||active_;}
    void begin_mode(std::uint32_t mode){
        if(seen_&&mode!=mode_){active_=requested_=staged_=false;seen_=false;}
        mode_=mode;
    }
    void release(PcSceneServices& d){
        if constexpr(render::typed::native_renderer_required)native_.release();
        else {if(source_)d.release(source_);if(mixed_)d.release(mixed_);}
        source_=mixed_=width_=height_=0;active_=requested_=staged_=seen_=false;
    }
    // After the backend has resolved MSAA/upscaling, before the UI flush.
    // No copies, draws, allocations or state queries when idle.
    void scene_complete(PcSceneServices& d,std::uint32_t width,std::uint32_t height,Clock::time_point now){
        seen_=true;staged_=false;
        if(!work_pending())return;
        if constexpr(render::typed::native_renderer_required){
            scene_complete_native(width,height,now);
            return;
        }
        if(!width||!height){active_=false;staged_=requested_;requested_=false;return;}
        if(width!=width_||height!=height_){
            if(source_)d.release(source_);if(mixed_)d.release(mixed_);
            source_=mixed_=0;width_=width;height_=height;active_=false;
        }
        if(requested_&&!source_){
            source_=d.create_texture(width,height,1,1,21,0);
            mixed_=d.create_texture(width,height,1,1,21,0);
            if(!source_||!mixed_){
                if(source_)d.release(source_);if(mixed_)d.release(mixed_);
                source_=mixed_=0;requested_=false;staged_=true;return;
            }
        }
        if(active_){
            const auto alpha=blend_alpha(now);
            if(alpha)blend(d,alpha);else active_=false;
        }
        if(requested_){
            // On a reversal this is the current composite, never the original
            // source image. Menus and HUD have not been drawn yet.
            const auto back=d.get_back_buffer(),surface=d.get_surface_level(source_,0);
            if(back&&surface)d.stretch_rect(back,nullptr,surface,nullptr,0);
            else{active_=false;if(source_)d.release(source_);source_=0;}
            if(surface)d.release(surface);if(back)d.release(back);
            requested_=false;staged_=true;
        }
    }
private:
    std::uint32_t blend_alpha(Clock::time_point now){
        if(!started_){start_=now;started_=true;}
        const auto elapsed=std::chrono::duration<double>(now-start_).count();
        const auto remaining=1.0-std::clamp(elapsed/std::chrono::duration<double>(Duration).count(),0.0,1.0);
        return std::uint32_t(remaining*255.0+.5);
    }
    struct NativeFade {
        render::typed::Resources* owner{};
        render::typed::TargetHandle source,mixed;
        render::typed::TextureHandle sampled_source;
        render::typed::MaterialHandle material;
        unsigned width{},height{};
        bool captured{};

        void release(){
            if(owner&&owner==render::typed::backend().resources.load(std::memory_order_acquire)){
                if(sampled_source.valid())owner->release(sampled_source);
                if(source.valid())owner->release(source);
                if(mixed.valid())owner->release(mixed);
                if(material.valid())owner->release(material);
            }
            *this={};
        }
        bool prepare(render::typed::Resources& resources,unsigned w,unsigned h){
            namespace t=render::typed;
            owner=&resources;width=w;height=h;
            t::TargetDesc target;target.width=w;target.height=h;target.has_depth=false;
            source=resources.create_target(target);
            mixed=resources.create_target(target);
            if(source.valid())sampled_source=resources.target_texture(source);
            if(!sampled_source.valid()||!mixed.valid())return false;

            t::MaterialDesc desc;
            desc.program=t::ProgramKind::Particles;
            desc.model_function.vertex={t::AuthoredVertexFamily::Fixed,8u}; // Screen cascade.
            auto& pixel=desc.model_function.pixel;
            pixel.fixed_function=pixel.count=pixel.texture_mask=1u;
            // MODULATE(texture, diffuse) RGB, SELECTARG1(diffuse) alpha.
            pixel.instructions[0]={4u,0x01000002u,2u,0u};
            auto& layout=desc.layout;layout.count=3;
            layout.elements[0]={t::VertexSemantic::ScreenPosition,t::VertexComponent::Float,0,0,4,0};
            layout.elements[1]={t::VertexSemantic::Colour,t::VertexComponent::ColourBgra8,0,0,4,16};
            layout.elements[2]={t::VertexSemantic::TexCoord,t::VertexComponent::Float,0,0,2,20};
            layout.strides[0]=sizeof(render::NativeSpriteVertex);
            desc.raster.cull=t::Cull::None;
            desc.raster.depth_test=desc.raster.depth_write=false;
            desc.raster.blend=true;
            desc.raster.source_blend=t::BlendFactor::SourceAlpha;
            desc.raster.destination_blend=t::BlendFactor::InverseSourceAlpha;
            auto& sampler=desc.samplers[0];sampler.u=sampler.v=t::Address::ClampEdge;
            sampler.minimum=sampler.magnification=t::Filter::Point;sampler.mip=t::MipFilter::None;
            material=resources.create_material(desc);
            return material.valid();
        }
        static bool copy(render::typed::Frame& frame,render::typed::TargetHandle from,render::typed::TargetHandle to){
            render::typed::ResolveDesc request;
            request.source.target=from;request.destination.target=to;request.filter=render::typed::Filter::Point;
            request.physical_back_buffer=true;
            return bool(frame.resolve(request));
        }
        bool blend(render::typed::Frame& frame,render::typed::TargetHandle back,std::uint32_t alpha){
            namespace t=render::typed;
            if(!copy(frame,back,mixed))return false;
            auto quad=std::make_shared<t::SpriteSubmission>();
            quad->family=t::Family::Glow;quad->vertices.resize(4);
            for(unsigned k=0;k<4;++k){
                const auto u=float(k&1u),v=float(k>>1u);
                auto& vertex=quad->vertices[k];
                vertex.position={u*float(width)-.5f,v*float(height)-.5f,0.f,1.f};
                vertex.colour=(alpha<<24)|0xffffffu;
                vertex.uv[0]={u,v};
            }
            t::SpriteDraw draw;draw.material=material;draw.bindings.textures[0]=sampled_source;draw.vertex_count=4;
            quad->draws.push_back(draw);
            t::PassDesc pass;pass.colour.target=mixed;pass.viewport={0u,0u,width,height};
            if(!frame.begin_pass(pass,{}))return false;
            const bool submitted=bool(frame.submit_sprites(std::move(quad)));
            const bool ended=bool(frame.end_pass());
            return submitted&&ended&&copy(frame,mixed,back);
        }
    };
    void scene_complete_native(unsigned width,unsigned height,Clock::time_point now){
        auto& backend=render::typed::backend();
        auto* resources=backend.resources.load(std::memory_order_acquire);
        auto* frame=backend.frame.load(std::memory_order_acquire);
        if(native_.owner!=resources||native_.width!=width||native_.height!=height){native_.release();active_=false;}
        if(!resources||!frame||!width||!height){
            native_.captured=active_=false;staged_=std::exchange(requested_,false);
            return;
        }
        if(requested_&&!native_.source.valid()&&!native_.prepare(*resources,width,height)){
            native_.release();staged_=true;requested_=false;return;
        }
        const auto back=resources->back_buffer();
        if(active_){
            const auto alpha=blend_alpha(now);
            active_=alpha&&native_.blend(*frame,back,alpha);
        }
        if(requested_){
            // A reversal captures the already blended scene before the HUD.
            native_.captured=NativeFade::copy(*frame,back,native_.source);
            requested_=false;staged_=true;
        }
    }
    void blend(PcSceneServices& d,std::uint32_t alpha){
        const auto back=d.get_back_buffer(),surface=d.get_surface_level(mixed_,0);
        if(!back||!surface){if(back)d.release(back);if(surface)d.release(surface);active_=false;return;}
        // Blend into an ordinary render target so the backend's 4:3 UI
        // placement cannot clip/stretch the scene in widescreen. These two
        // copies exist only for the 120 ms transition, never in steady play.
        d.stretch_rect(back,nullptr,surface,nullptr,0);
        const auto target=d.get_render_target(0),depth=d.get_depth_stencil_surface();
        std::uint32_t viewport[6];d.get_viewport(viewport);
        const auto bindings=d.pipeline_bindings();const auto texture=d.get_texture(0);
        constexpr std::pair<unsigned,unsigned> rs[]{{7,0},{14,0},{15,0},{22,1},{27,1},{19,5},{20,6},{171,1},{206,0},{28,0},{52,0},{174,0},{168,15},{8,3},{137,0},{29,0},{194,0}};
        constexpr std::pair<unsigned,unsigned> tss[]{{1,4},{2,2},{3,0},{4,2},{5,0},{11,0},{24,0}};
        constexpr std::pair<unsigned,unsigned> ss[]{{1,3},{2,3},{5,1},{6,1},{7,0},{11,0}};
        std::array<unsigned,std::size(rs)> old_rs{};std::array<unsigned,std::size(tss)> old_tss{};
        std::array<unsigned,std::size(ss)> old_ss{};
        for(unsigned i=0;i<std::size(rs);++i){old_rs[i]=d.get_render_state(rs[i].first);d.set_render_state(rs[i].first,rs[i].second);}
        for(unsigned i=0;i<std::size(tss);++i){old_tss[i]=d.get_texture_stage_state(0,tss[i].first);d.set_texture_stage_state(0,tss[i].first,tss[i].second);}
        for(unsigned i=0;i<std::size(ss);++i){old_ss[i]=d.get_sampler_state(0,ss[i].first);d.set_sampler_state(0,ss[i].first,ss[i].second);}
        const auto colour1=d.get_texture_stage_state(1,1),alpha1=d.get_texture_stage_state(1,4);
        d.set_texture_stage_state(1,1,1);d.set_texture_stage_state(1,4,1);
        d.set_depth_stencil_surface(0);d.set_render_target(0,surface);
        const std::uint32_t full[6]{0,0,width_,height_,0,0x3f800000u};d.set_viewport(full);
        d.set_vertex_shader(0);d.set_pixel_shader(0);d.set_fvf(0x144);d.set_texture(0,source_);
        struct V{float x,y,z,rhw;std::uint32_t colour;float u,v;};
        const auto colour=(alpha<<24)|0xffffffu;
        const V quad[]{{-.5f,-.5f,0,1,colour,0,0},{float(width_)-.5f,-.5f,0,1,colour,1,0},
                       {-.5f,float(height_)-.5f,0,1,colour,0,1},{float(width_)-.5f,float(height_)-.5f,0,1,colour,1,1}};
        d.draw_primitive_up(5,2,quad,sizeof(V));
        d.set_texture(0,texture);if(texture)d.release(texture);
        d.set_vertex_shader(bindings.vertex_shader);d.set_pixel_shader(bindings.pixel_shader);
        if(bindings.declaration)d.set_vertex_declaration(bindings.declaration);else d.set_fvf(bindings.fvf);
        for(unsigned i=0;i<std::size(rs);++i)d.set_render_state(rs[i].first,old_rs[i]);
        for(unsigned i=0;i<std::size(tss);++i)d.set_texture_stage_state(0,tss[i].first,old_tss[i]);
        for(unsigned i=0;i<std::size(ss);++i)d.set_sampler_state(0,ss[i].first,old_ss[i]);
        d.set_texture_stage_state(1,1,colour1);d.set_texture_stage_state(1,4,alpha1);
        d.set_render_target(0,target);d.set_depth_stencil_surface(depth);d.set_viewport(viewport);
        d.stretch_rect(surface,nullptr,back,nullptr,0);
        if(target)d.release(target);if(depth)d.release(depth);d.release(surface);d.release(back);
    }
    std::uint32_t source_{},mixed_{},width_{},height_{},mode_{};
    bool seen_{},requested_{},staged_{},active_{},started_{};
    Clock::time_point start_{};
    NativeFade native_;
};
}
