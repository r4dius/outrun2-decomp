// Included inside outrun::linux_runtime after RendererImpl and the UI helpers.
namespace {
// The picture's place in the composed frame (enhancements::frame_layout): 4:3
// centred, 16:9 full; 21:9 / 32:9 at their own width on an ultrawide output,
// else letterboxed in the 1280x720 frame (black bars top and bottom).
enhancements::FrameLayout frame_shape(RendererImpl& r){
    const auto l=enhancements::frame_layout(r.video_width,r.video_height,g_widescreen,enhancements::output_aspect(),FramebufferWidth,FramebufferHeight);
    if(l.frame_width!=g_frame_width){g_frame_width=l.frame_width;r.display->set_frame(g_frame_width,FramebufferHeight);}
    return l;
}
// The frame's end on the device: its GPU time, then (when `rasterize`) the composition of the
// 3D picture and the game's layers and the present; on the render thread when pipelined
// (layers false: a race frame has none, and the game thread may change them meanwhile).
bool finish_frame(RendererImpl& r,bool rasterize,std::chrono::steady_clock::time_point begin,bool layers=true);
bool present_frame(RendererImpl& r){
    try{
        const auto begin=std::chrono::steady_clock::now();
        if(r.relay){r.pipelined=false;r.relay->drain();}   // the calls the game made since the last frame, the last frame's present
        bool rasterize=true;
        if(const char* n=std::getenv("OR2_LINUX_RENDER_EVERY")){
            const auto every=std::max(1ul,std::strtoul(n,nullptr,10));rasterize=r.stats.frames%every==0u;
        }
        if(const char* first=std::getenv("OR2_LINUX_RENDER_BEGIN")){
            rasterize=r.stats.frames>=std::strtoul(first,nullptr,10);
            if(const char* last=std::getenv("OR2_LINUX_RENDER_END"))rasterize&=r.stats.frames<=std::strtoul(last,nullptr,10);
        }
        // Count-only is a development acceleration only. The real Linux
        // binary always executes the pixel shaders and presents every frame.
        r.device->count_only=!rasterize;
        if(r.video_pending){r.video_pending=false;r.device->resize_back_buffer(r.video_width,r.video_height);}
        r.device->set_ui_rect(g_widescreen,enhancements::hud_full_width());r.device->set_fxaa(r.video_fxaa);r.device->set_msaa(r.video_msaa);
        r.device->begin_frame();
        if(!r.start_loading_visible&&r.scene){
            if(r.relay){
                // The scene recorded on the game thread, replayed on the device by the render thread.
                r.relay->frame_begun();
                platform::typed_clear::frame_start(*r.relay,rasterize);
                r.in_scene=true;
                try{r.scene();}catch(...){r.in_scene=false;r.relay->drain();throw;}
                r.in_scene=false;
                // A race frame (no loading picture, movie or menu layer): the render thread
                // ends and presents it after the scene, and the game goes on to the next frame.
                const bool pipeline=r.pipeline_present&&rasterize&&!r.movie_visible&&!r.frontend_visible
#ifdef OR2_FSR_FRAMEGEN
                    &&!r.device->frame_generation_enabled()
#endif
                    ;
                if(pipeline){
                    r.relay->enqueue_present([&r,begin]{
                        if(!r.device->errors.empty())throw std::runtime_error(r.device->errors.back());
                        if(!finish_frame(r,true,begin,false))throw std::runtime_error(r.last_error);});
                    r.pipelined=true;return true;
                }
                r.relay->drain();
            }else{
                platform::typed_clear::frame_start(*r.device,rasterize);
                r.scene();
            }
            if(!r.device->errors.empty())throw std::runtime_error(r.device->errors.back());
        }
        return finish_frame(r,rasterize,begin);
    }catch(const std::exception& e){r.last_error=e.what();std::fprintf(stderr,"Linux renderer: %s\n",e.what());return false;}
}
bool finish_frame(RendererImpl& r,bool rasterize,std::chrono::steady_clock::time_point begin,bool layers){
    try{
        r.device->end_frame();
        if(rasterize){std::lock_guard<std::mutex> g(r.stats_mutex);r.stats.last_gpu_ns=r.device->gpu_nanoseconds();}
        r.device->count_only=false;
        const auto recorded=std::chrono::steady_clock::now();
        {std::lock_guard<std::mutex> g(r.stats_mutex);r.stats.last_record_ns=std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(recorded-begin).count());}
        if(!rasterize)return true;
        // Development (host comparisons): OR2_LINUX_SHOT_DIR + OR2_LINUX_SHOT_EVERY (frames) write the scene image
        // (the device's back buffer after end_frame, before composition) as PNG; each one waits for the GPU.
        if(static const char* shot_dir=std::getenv("OR2_LINUX_SHOT_DIR");shot_dir){
            static const unsigned every=[]{const char* v=std::getenv("OR2_LINUX_SHOT_EVERY");return v?std::max(1u,unsigned(std::strtoul(v,nullptr,10))):60u;}();
            if(r.stats.frames%every==0u){
                const auto image=r.device->back_texture();const auto pixels=r.display->context().readback(image);
                char name[64];std::snprintf(name,sizeof name,"/frame_%06u.png",unsigned(r.stats.frames));
                platform::write_capture_png(std::string(shot_dir)+name,image->width,image->height,pixels.data(),pixels.size(),std::size_t(image->width)*4u);
            }
        }
        auto& display=*r.display;
#ifdef OR2_FSR_FRAMEGEN
        const bool generate=r.device->frame_generation_enabled();
        if(generate){
            // 60 rendered frames, factor-1 generated ones before each (FSR: 1, DLSS: 1 .. 3).
            const bool race=enhancements::hud_race_scene()&&!r.start_loading_visible;
            const unsigned factor=r.device->frame_generation_factor();
            // Only when the rate changes (each call logs and resets the swapchain's pacing).
            if(const unsigned rate=race?60u*factor:60u;rate!=r.generation_pace){r.generation_pace=rate;render::vulkan::Context::pace_frames(rate);}
            if(race)for(unsigned k=0;k+1<factor;++k){
                display.clear();const auto layout=frame_shape(r);const auto midpoint=r.device->generated_texture(k);
                // A reset repeats the real image instead of presenting stale history.
                display.pc_frame(midpoint?midpoint:r.device->back_texture(),layout.x,layout.y,layout.width,layout.height);
                if(!display.present(r.last_error))return false;
                std::lock_guard<std::mutex> g(r.stats_mutex);++r.stats.presentations;if(midpoint)++r.stats.generated_frames;
            }
        }
#endif
        display.clear();
        if(layers&&r.start_loading_visible){
            const auto index=r.loading_scene_index+r.loading_scene_offset;
            if(index>=r.frontend.scenes.size())throw std::runtime_error("loading scene index outside bank");
            const auto token=r.frontend.scenes[index].token;
            std::vector<platform::GameUiDraw> draws;
            if(!platform::game_ui_scene_frame_draws(r.loading_animation,token&0xffffu,r.loading_frame,draws,&r.last_error))return false;
            // The loading pack's textures follow the frontend's in the shared bank (append_start_loading).
            constexpr auto base=platform::FrontendPreviewSourceTextureCount;
            for(auto& d:draws){const auto slot=frontend_texture_slot(r.frontend,d.texture+base);
                if(slot>=r.frontend.textures.size())throw std::runtime_error("loading texture outside bank");
                const auto& texture=r.frontend.textures[slot];
                display.quad(make_animated_frontend_quad(r.frontend,d,base),display.texels(&texture,texture.format,texture.width,texture.height,texture.bytes),texture.width,texture.height);}
            r.stats.loading_animation_frame=r.loading_frame++;++r.stats.loading_animation_updates;
        }else{
            const auto& pc=*r.device;
            const auto layout=frame_shape(r);
            display.pc_frame(pc.back_texture(),layout.x,layout.y,layout.width,layout.height);
            // The title movie stays 4:3 in a wide frame.
            const auto mw=FramebufferHeight*4u/3u,mx=(g_frame_width-mw)/2u;
            if(layers&&r.movie_visible&&!r.movie_rgba.empty())display.rgba(&r.movie_rgba,r.movie_rgba.data(),r.movie_width,r.movie_height,int(mx),0,int(mw),int(FramebufferHeight));
            if(layers&&r.frontend_visible){
                if(r.frontend_sprites)paint_frontend(r,display,r.stats.frames);
                else for(const auto& d:r.frontend_frame_draws){const auto slot=frontend_texture_slot(r.frontend,d.texture);
                    if(slot>=r.frontend.textures.size())throw std::runtime_error("frontend texture outside bank");
                    const auto& t=r.frontend.textures[slot];display.quad(make_animated_frontend_quad(r.frontend,d,0u),display.texels(&t,t.format,t.width,t.height,t.bytes),t.width,t.height);}
                if(r.frontend_overlay_token){std::vector<platform::GameUiDraw> draws;
                    if(!platform::game_ui_scene_frame_draws(r.frontend_animation,r.frontend_overlay_token&0xffffu,r.frontend_overlay_frame,draws,&r.last_error))return false;
                    for(const auto& d:draws){const auto slot=frontend_texture_slot(r.frontend,d.texture);if(slot>=r.frontend.textures.size())return false;
                        const auto& t=r.frontend.textures[slot];display.quad(make_animated_frontend_quad(r.frontend,d,0u),display.texels(&t,t.format,t.width,t.height,t.bytes),t.width,t.height);}}
            }
        }
        const auto swap_begin=std::chrono::steady_clock::now();
        if(!display.present(r.last_error))return false;
        // Native end_frame defers submission until scene + compositor are ready.
        const auto gpu_ns=r.device->gpu_nanoseconds();
        const auto swap_end=std::chrono::steady_clock::now();
        {std::lock_guard<std::mutex> g(r.stats_mutex);++r.stats.presentations;r.stats.last_gpu_ns=gpu_ns;
         r.stats.last_present_ns=std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(swap_end-swap_begin).count());}
        const auto us=std::uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-begin).count());
        ++r.raster_frames;r.raster_us+=us;r.raster_peak_us=std::max(r.raster_peak_us,us);
        return true;
    }catch(const std::exception& e){r.last_error=e.what();std::fprintf(stderr,"Linux renderer: %s\n",e.what());return false;}
}
}
platform::PcD3D9Device* linux_renderer_pc_device(LinuxRenderer& renderer){
    auto* r=static_cast<RendererImpl*>(renderer.impl);if(!r)return nullptr;
    return r->relay?static_cast<platform::PcD3D9Device*>(r->relay.get()):r->device.get();
}
render::VulkanD3D9Device* linux_renderer_api_device(LinuxRenderer& renderer){
    auto* r=static_cast<RendererImpl*>(renderer.impl);renderer_settle(r);return r?r->device.get():nullptr;
}
bool linux_renderer_set_pc_scene(LinuxRenderer& renderer,std::function<void()> scene){
    auto* r=static_cast<RendererImpl*>(renderer.impl);if(!r)return false;r->scene=std::move(scene);return true;
}
std::string linux_renderer_pc_error(const LinuxRenderer& renderer){
    const auto* r=static_cast<const RendererImpl*>(renderer.impl);return r?r->last_error:"Linux renderer not initialized";
}
