// Included inside outrun::xbox_runtime after RendererImpl and the UI helpers.
namespace {
// The picture's place in the composed frame (enhancements::frame_layout): 4:3
// centred, 16:9 full; 21:9 / 32:9 letterboxed in the 16:9 frame (the TV output),
// or at their width on an output that wide.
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
#ifdef OR2_XBOX_HOST_TEST
        if(const char* n=std::getenv("OR2_XBOX_RENDER_EVERY")){
            const auto every=std::max(1ul,std::strtoul(n,nullptr,10));rasterize=r.stats.frames%every==0u;
        }
        if(const char* first=std::getenv("OR2_XBOX_RENDER_BEGIN")){
            rasterize=r.stats.frames>=std::strtoul(first,nullptr,10);
            if(const char* last=std::getenv("OR2_XBOX_RENDER_END"))rasterize&=r.stats.frames<=std::strtoul(last,nullptr,10);
        }
#endif
        // Count-only is a host integration acceleration only. The real Xbox
        // binary always executes the pixel shaders and presents every frame.
        r.device->count_only=!rasterize;
        if(r.video_pending){r.video_pending=false;r.device->resize_back_buffer(r.video_width,r.video_height);}
        r.device->set_ui_rect(g_widescreen,enhancements::hud_full_width());r.device->set_fxaa(r.video_fxaa);r.device->set_msaa(r.video_msaa);
        r.device->begin_frame();
        if(!r.start_loading_visible&&r.scene){
            if(r.relay){
                // The scene recorded on the game thread, replayed on the device by the render thread.
                r.relay->frame_begun();r.relay->clear(3u,0xff000000u,1.0f,0u);r.in_scene=true;
                try{r.scene();}catch(...){r.in_scene=false;r.relay->drain();throw;}
                r.in_scene=false;
                // A race frame (no loading picture, movie or menu layer): the render thread
                // ends and presents it after the scene, and the game goes on to the next frame.
                if(r.pipeline_present&&rasterize&&!r.movie_visible&&!r.frontend_visible){
                    r.relay->enqueue_present([&r,begin]{
                        if(!r.device->errors.empty())throw std::runtime_error(r.device->errors.back());
                        if(!finish_frame(r,true,begin,false))throw std::runtime_error(r.last_error);});
                    r.pipelined=true;return true;
                }
                r.relay->drain();
            }else{
                r.device->clear(3u,0xff000000u,1.0f,0u);
                r.scene();
            }
            if(!r.device->errors.empty())throw std::runtime_error(r.device->errors.back());
        }
        return finish_frame(r,rasterize,begin);
    }catch(const std::exception& e){r.last_error=e.what();std::fprintf(stderr,"Xbox renderer: %s\n",e.what());return false;}
}
bool finish_frame(RendererImpl& r,bool rasterize,std::chrono::steady_clock::time_point begin,bool layers){
    try{
        r.device->end_frame();
        if(rasterize){std::lock_guard<std::mutex> g(r.stats_mutex);r.stats.last_gpu_ns=r.device->gpu_nanoseconds();}
        r.device->count_only=false;
        if(!rasterize)return true;
        auto& display=*r.display;display.clear();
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
        if(!display.present(r.last_error))return false;
        const auto us=std::uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-begin).count());
        ++r.raster_frames;r.raster_us+=us;r.raster_peak_us=std::max(r.raster_peak_us,us);
        return true;
    }catch(const std::exception& e){r.last_error=e.what();std::fprintf(stderr,"Xbox renderer: %s\n",e.what());return false;}
}
}
platform::PcD3D9Device* xbox_renderer_pc_device(XboxRenderer& renderer){
    auto* r=static_cast<RendererImpl*>(renderer.impl);if(!r)return nullptr;
    return r->relay?static_cast<platform::PcD3D9Device*>(r->relay.get()):r->device.get();
}
bool xbox_renderer_set_pc_scene(XboxRenderer& renderer,std::function<void()> scene){
    auto* r=static_cast<RendererImpl*>(renderer.impl);if(!r)return false;r->scene=std::move(scene);return true;
}
std::string xbox_renderer_pc_error(const XboxRenderer& renderer){
    const auto* r=static_cast<const RendererImpl*>(renderer.impl);return r?r->last_error:"Xbox renderer not initialized";
}
