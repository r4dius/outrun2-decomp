// Included inside outrun::vita_runtime after RendererImpl and the UI helpers.
namespace {
// The PC picture 4:3 in the middle of the 1280x720 logical frame (the screen
// shows it at 725x544 with bars left and right), or 16:9 across it (Hor+).
bool present_frame(RendererImpl& r){
    OR2_PERF_ZONE("vita present_frame");
    try{
        const auto begin=std::chrono::steady_clock::now();
        render_worker_fence();          // vita/opt: the render worker's commands first (they feed the relay)
        render_worker_follow_option();  // GRAPHICS > RENDER CORE, live
        if(r.relay)r.relay->drain();   // the last frame's tail and present, and the calls the game made since
        // R18k: outside a race, the listed GXM programs still to build (the device is idle here).
        if(graphics_backend()==GraphicsBackend::gxm&&!(r.metrics_race&&!r.start_loading_visible&&!r.frontend_visible&&!r.movie_visible)){
            OR2_PERF_ZONE("vita gxm program prewarm");
            (void)static_cast<GxmD3D9Device*>(r.device.get())->prewarm_programs(r.start_loading_visible?40000u:6000u);
        }
#if OR2_VITA_OPT
        if((g_vita_debug||g_vita_timing_log)&&r.stats.frames%60u==0){
            static auto start=std::chrono::steady_clock::now();static platform::psp::Statistics previous{};static bool sampling=false;
            const auto now=std::chrono::steady_clock::now();const auto s=platform::psp::statistics();const auto images=s.images-previous.images;
            if(images&&sampling){const auto seconds=std::chrono::duration<double>(now-start).count();char line[200];
                std::snprintf(line,sizeof line,"PSP native: fps=%.2f ticks/image=%.3f batches/image=%.2f nodes/image=%.2f",images/std::max(seconds,0.000001),double(s.ticks-previous.ticks)/images,double(s.batches-previous.batches)/images,double(s.nodes-previous.nodes)/images);vita_trace(line);}
            start=now;previous=s;sampling=true;
        }
#endif
        if(r.stats.frames<=10u||((g_vita_debug||g_vita_timing_log)&&r.stats.frames%60u==0u)){unsigned ram_kb=0,vram_kb=0;graphics_memory_free(ram_kb,vram_kb);char t[220];std::snprintf(t,sizeof t,"frame %u loading=%u scene=%u draws=%llu native=%llu triangles=%llu programs=%llu ram=%uK vram=%uK",r.stats.frames,unsigned(r.start_loading_visible),unsigned(bool(r.scene)),(unsigned long long)r.device->submitted_draws,(unsigned long long)r.device->native_draws,(unsigned long long)r.device->triangles_drawn,(unsigned long long)r.device->compiled_programs,ram_kb,vram_kb);vita_trace(t);
            if(g_vita_debug){const auto* n=r.device->native_rejects;char q[200];std::snprintf(q,sizeof q,"native rejects %llu %llu %llu %llu %llu %llu %llu %llu | dip %llu noib %llu range %llu countonly %llu",(unsigned long long)n[0],(unsigned long long)n[1],(unsigned long long)n[2],(unsigned long long)n[3],(unsigned long long)n[4],(unsigned long long)n[5],(unsigned long long)n[6],(unsigned long long)n[7],(unsigned long long)n[8],(unsigned long long)n[9],(unsigned long long)n[10],(unsigned long long)n[11]);vita_trace(q);}
            static std::size_t errors_seen=0;if(r.device->errors.size()!=errors_seen){errors_seen=r.device->errors.size();vita_trace(("device errors "+std::to_string(errors_seen)+", last: "+r.device->errors.back()).c_str());}}
        if(r.video_pending){
            r.video_pending=false;r.device->resize_back_buffer(r.video_width,r.video_height);
            if(!r.display->set_fxaa(r.video_fxaa)&&r.video_fxaa){
                r.video_fxaa=false;vita_trace("FXAA unavailable; setting reverted to off");
                if(auto* backend=enhancements::video_backend()){
                    auto settings=backend->current();settings.antialiasing=enhancements::Antialiasing::Off;backend->apply(settings);
                }
            }
        }
        r.device->set_ui_rect(g_widescreen,enhancements::hud_full_width());
        r.device->begin_frame();
        // The composition and the present after the PC scene. In a race (no loading screen, movie or
        // frontend layer: the state they read is the main thread's) they run on the render thread
        // behind the scene's packets, and the main thread goes on with the next frame's game logic;
        // the drain at the start of the next present_frame waits for them.
        const bool metrics_race=r.metrics_race&&!r.start_loading_visible&&!r.frontend_visible&&!r.movie_visible,metrics_fxaa=r.video_fxaa;
        const unsigned metrics_width=r.video_width,metrics_height=r.video_height,metrics_rate=display_frame_rate(),metrics_key=metrics_config_key(metrics_fxaa);
        auto tail=[&r,begin,metrics_race,metrics_key,metrics_width,metrics_height,metrics_rate](bool on_render_thread)->bool{
            r.device->end_frame();
            const auto recorded=std::chrono::steady_clock::now();
            r.stats.last_record_ns=std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(recorded-begin).count());
            auto& display=*r.display;
            display.clear();
            // On the render thread only the PC frame (the main thread may already change the flags below).
            if(!on_render_thread&&r.start_loading_visible){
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
                const int w=int(FramebufferHeight*4u/3u),x=(int(g_frame_width)-w)/2;   // 4:3 (the title movie stays 4:3)
                const int pw=g_widescreen?int(g_frame_width):w,px=(int(g_frame_width)-pw)/2;
                display.pc_frame(r.device->back_texture(),px,0,pw,int(FramebufferHeight));
                if(!on_render_thread&&r.movie_visible&&!r.movie_rgba.empty())display.rgba(&r.movie_rgba,r.movie_rgba.data(),r.movie_width,r.movie_height,x,0,w,int(FramebufferHeight));
                if(!on_render_thread&&r.frontend_visible){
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
            if(on_render_thread){if(!display.present(r.last_error))return false;}   // the frame profile is the main thread's
            else{ProfileScope prof(profile_key(ProfileRenderer,0,ProfPresent));   // swap: GPU completion and vsync wait
             if(!display.present(r.last_error))return false;}
            ++r.stats.presentations;
#if OR2_VITA_OPT
            platform::psp::note_image();
#endif
            const auto swap_end=std::chrono::steady_clock::now();
            r.stats.last_present_ns=std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(swap_end-swap_begin).count());
            const auto us=std::uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(swap_end-begin).count());
            ++r.raster_frames;r.raster_us+=us;r.raster_peak_us=std::max(r.raster_peak_us,us);
            unsigned slot=0;
            if(!r.metrics_path.empty()){
                while(slot<r.metrics_used&&r.metrics_key[slot]!=metrics_key)++slot;
                if(slot==r.metrics_used&&slot<MetricsSlots){r.metrics_key[slot]=metrics_key;r.metrics[slot]=FrameMetrics{};++r.metrics_used;}
                for(unsigned i=0;i<r.metrics_used;++i)if(i!=slot)r.metrics[i].interrupt();
            }
            if(!r.metrics_path.empty()&&slot<MetricsSlots){
                auto& capture=r.metrics[slot];
                capture.context(metrics_width,metrics_height,metrics_rate);
                if(!metrics_race)capture.interrupt();
                else if(!capture.done){
                    const auto now=std::chrono::duration_cast<std::chrono::microseconds>(swap_end.time_since_epoch()).count();
                    const auto gpu=graphics_backend()==GraphicsBackend::gxm?gxm::diagnostic_counters():gxm::DiagnosticCounters{};
                    capture.sample_work({r.device->submitted_draws,r.device->native_draws,r.device->triangles_drawn,r.device->compiled_programs,
                        gpu.queue_wait_us,gpu.retire_us,gpu.notification_wait_us,gpu.finish_wait_us,gpu.notification_waits,gpu.scenes,
                        std::uint64_t(platform::psp::statistics().ticks),platform::vita_audio_lock_stats().wait_us.load(),platform::vita_audio_lock_stats().waits.load(),
                        metrics_thread_run_us(0),metrics_thread_run_us(1),metrics_thread_run_us(2),metrics_thread_run_us(3),
                        std::uint64_t(platform::g_vita_memory_accesses),std::uint64_t(platform::g_vita_memory_misses)},capture.last&&std::uint64_t(now)>capture.last);
                    if(capture.sample(std::uint64_t(now),r.stats.last_record_ns/1000u,r.stats.last_present_ns/1000u)){
                        write_frame_metrics(r,slot);capture.interrupt();
                    }
                }
            }
            return true;
        };
        const bool pipelined=r.relay&&r.scene&&!r.start_loading_visible&&!r.movie_visible&&!r.frontend_visible;
        if(!r.start_loading_visible&&r.scene){
            r.device->clear(3u,0xff000000u,1.0f,0u);
            if(r.relay){r.relay->frame_begun(640u,480u);r.in_scene=true;
                try{r.scene();}catch(...){r.in_scene=false;render_worker_fence();r.relay->drain();throw;}
                r.in_scene=false;
                if(pipelined){
                    {static bool traced=false;if(!traced){traced=true;vita_trace("present pipelined on the render thread");}}
                    // vita/opt: queued behind the render worker's commands; the main thread goes on at once.
                    render_worker_submit([&r,tail]{r.relay->enqueue([&r,tail]{
                        if(!r.device->errors.empty())throw std::runtime_error(r.device->errors.back());
                        if(!tail(true))throw std::runtime_error(r.last_error);});});
                    return true;
                }
                render_worker_fence();r.relay->drain();}   // the tail the render thread still replays
            else r.scene();
            if(!r.device->errors.empty())throw std::runtime_error(r.device->errors.back());
        }
        return tail(false);
    }catch(const std::exception& e){r.last_error=e.what();std::fprintf(stderr,"Vita renderer: %s\n",e.what());return false;}
}
}
platform::PcD3D9Device* vita_renderer_pc_device(VitaRenderer& renderer){
    auto* r=static_cast<RendererImpl*>(renderer.impl);if(!r)return nullptr;
    if(r->relay)return r->relay.get();
    return r->device.get();
}
bool vita_renderer_set_pc_scene(VitaRenderer& renderer,std::function<void()> scene){
    auto* r=static_cast<RendererImpl*>(renderer.impl);if(!r)return false;r->scene=std::move(scene);return true;
}
std::string vita_renderer_pc_error(const VitaRenderer& renderer){
    const auto* r=static_cast<const RendererImpl*>(renderer.impl);return r?r->last_error:"Vita renderer not initialized";
}
