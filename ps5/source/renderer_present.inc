// Included inside outrun::ps5_runtime after RendererImpl and the UI helpers.
namespace {
// The picture's place in the composed frame (enhancements::frame_layout): 4:3
// centred, 16:9 full; 21:9 / 32:9 letterboxed in the 16:9 frame (the TV output),
// or at their width on an output that wide. The diagnostic payload's SDL display
// has no video rows (no backend): its frame stays 1280x720.
enhancements::FrameLayout frame_shape(RendererImpl& r){
    const auto l=enhancements::frame_layout(r.video_width,r.video_height,g_widescreen,enhancements::output_aspect(),FramebufferWidth,FramebufferHeight);
#ifdef OR2_PS5_VULKAN
    if(l.frame_width!=g_frame_width){g_frame_width=l.frame_width;r.display->set_frame(g_frame_width,FramebufferHeight);}
#endif
    return l;
}
// The frame's end on the device: its GPU time, then (when `rasterize`) the composition of the
// 3D picture and the game's layers and the present; on the render thread when pipelined
// (layers false: a race frame has none, and the game thread may change them meanwhile).
bool finish_frame(RendererImpl& r,bool rasterize,std::chrono::steady_clock::time_point begin,bool layers=true);
bool present_frame(RendererImpl& r){
    try{
        const auto begin=std::chrono::steady_clock::now();
#ifdef OR2_PS5_RELAY
        if(r.relay){r.pipelined=false;r.relay->drain();}   // the calls the game made since the last frame, the last frame's present
#endif
        bool rasterize=true;
#ifdef OR2_PS5_HOST_TEST
        if(const char* n=std::getenv("OR2_PS5_RENDER_EVERY")){
            const auto every=std::max(1ul,std::strtoul(n,nullptr,10));rasterize=r.stats.frames%every==0u;
        }
        if(const char* first=std::getenv("OR2_PS5_RENDER_BEGIN")){
            // Within the range, still every OR2_PS5_RENDER_EVERY-th frame.
            rasterize&=r.stats.frames>=std::strtoul(first,nullptr,10);
            if(const char* last=std::getenv("OR2_PS5_RENDER_END"))rasterize&=r.stats.frames<=std::strtoul(last,nullptr,10);
        }
        // Exercise GPU state during a complete accelerated route, then capture
        // a short consecutive window of the natural goal presentation.
        if(const char* goal=std::getenv("OR2_PS5_RENDER_GOAL_WINDOW")){
            static unsigned goal_frame{},goal_visit{};static bool was_goal{};
            const bool active=!enhancements::hud_race_scene()&&enhancements::hud_full_width()&&enhancements::hud_fill_scale()==1.f;
            if(active&&!was_goal){++goal_visit;std::fprintf(stdout,"[host-goal-render] visit=%u render-frame=%llu\n",goal_visit,(unsigned long long)r.stats.frames);}
            was_goal=active;
            if(!active)goal_frame=0;
            else{
                const char* separator=std::strchr(goal,':');
                const unsigned first=unsigned(std::strtoul(goal,nullptr,10)),last=separator?unsigned(std::strtoul(separator+1,nullptr,10)):first;
                const char* requested=std::getenv("OR2_PS5_RENDER_GOAL_VISIT");
                rasterize|=(!requested||goal_visit==std::strtoul(requested,nullptr,10))&&goal_frame>=first&&goal_frame<=last;
                ++goal_frame;
            }
        }
#endif
        // Count-only is a host integration acceleration only. The real PS5
        // binary always executes the pixel shaders and presents every frame.
        r.device->count_only=!rasterize;
#ifdef OR2_PS5_VULKAN
        if(r.video_pending){r.video_pending=false;r.device->resize_back_buffer(r.video_width,r.video_height);}
        r.device->set_ui_rect(g_widescreen,enhancements::hud_full_width());r.device->set_fxaa(r.video_fxaa);r.device->set_msaa(r.video_msaa);
#ifdef OR2_VK_TEST_HOOKS
        // Offline software-renderer replays use the captured game's interval;
        // shader compilation/readback time must not trigger camera cuts.
        if(const char* interval=std::getenv("OR2_HOST_FSR_FRAME_MS"))
            r.device->fsr_test_previous_frame_time(std::strtof(interval,nullptr));
#endif
        r.device->begin_frame();
#endif
        if(!r.start_loading_visible&&r.scene){
#ifdef OR2_PS5_RELAY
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
            }else
#endif
            {
                platform::typed_clear::frame_start(*r.device,rasterize);
                r.scene();
            }
            if(!r.device->errors.empty())throw std::runtime_error(r.device->errors.back());
        }
        return finish_frame(r,rasterize,begin);
    }catch(const std::exception& e){r.last_error=e.what();std::fprintf(stderr,"PS5 renderer: %s\n",e.what());return false;}
}
bool finish_frame(RendererImpl& r,bool rasterize,std::chrono::steady_clock::time_point begin,bool layers){
    try{
#ifdef OR2_PS5_VULKAN
        r.device->end_frame();
#ifdef OR2_VK_TEST_HOOKS
        if(const char* directory=std::getenv("OR2_HOST_FSR_CAPTURE")){
            const char* first=std::getenv("OR2_HOST_FSR_CAPTURE_FRAME");
            const auto begin=first?std::strtoul(first,nullptr,10):0;
            static unsigned captured=0;
            if(rasterize&&r.stats.frames>=begin&&captured<3&&r.device->generated_texture()){
                r.device->fsr_test_capture(directory,unsigned(r.stats.frames));++captured;
            }
        }
#endif
        if(rasterize){std::lock_guard<std::mutex> g(r.stats_mutex);r.stats.last_gpu_ns=r.device->gpu_nanoseconds();}
#endif
        r.device->count_only=false;
        const auto recorded=std::chrono::steady_clock::now();
        {std::lock_guard<std::mutex> g(r.stats_mutex);r.stats.last_record_ns=std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(recorded-begin).count());}
        if(!rasterize)return true;
        auto& display=*r.display;
#ifdef OR2_FSR_FRAMEGEN
        const bool generate=r.device->frame_generation_enabled();
        if(generate){
            const bool race=enhancements::hud_race_scene()&&!r.start_loading_visible;
            render::vulkan::Context::pace_frames(race?120u:60u);
            if(race){
                display.clear();const auto layout=frame_shape(r);const auto midpoint=r.device->generated_texture();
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
#ifdef OR2_PS5_VULKAN
            display.pc_frame(pc.back_texture(),layout.x,layout.y,layout.width,layout.height);
#else
            display.rgba(r.device.get(),pc.rgba().data(),pc.width(),pc.height(),layout.x,layout.y,layout.width,layout.height);
#endif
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
        const auto swap_end=std::chrono::steady_clock::now();
        std::uint64_t present_ns;
        {std::lock_guard<std::mutex> g(r.stats_mutex);++r.stats.presentations;
#ifdef OR2_PS5_VULKAN
         // Native end_frame defers submission until scene + compositor are ready.
         r.stats.last_gpu_ns=r.device->gpu_nanoseconds();
#endif
         present_ns=r.stats.last_present_ns=std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(swap_end-swap_begin).count());}
        (void)present_ns;
        // The render thread's load: relay packets / bytes per frame, every 120 frames (host and console).
#ifdef OR2_PS5_RELAY
        if(r.relay){static unsigned relay_frames=0;static std::uint64_t relay_draws=0;
            if(++relay_frames==120){relay_frames=0;const auto s=r.relay->take_stats();
                const std::uint64_t draws=r.device?r.device->submitted_draws:0u;
                // wait: the game thread blocked on the render thread (counted in [ps5-loop]'s game CPU).
                std::fprintf(stdout,"[ps5-relay] packets=%.1f bytes=%.0f waits=%.2f wait=%.3fms draws=%.1f per frame\n",double(s.packets)/120,double(s.bytes)/120,
                    double(s.waits)/120,double(s.wait_ns)/120e6,double(draws-relay_draws)/120);relay_draws=draws;}}
#endif
#if defined(OR2_PS5_VULKAN) && defined(OR2_PS5_PAYLOAD)
        // One bounded report per 120 frames; never emit/flush logs per draw.
        struct Timings {std::uint64_t record{},compose{},swap{},frames{},draws{};};
        static Timings timings;
        timings.record+=std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(recorded-begin).count());
        timings.compose+=std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(swap_begin-recorded).count());
        timings.swap+=present_ns;
        const auto draws=r.device->submitted_draws;
        if(++timings.frames==120){
            std::fprintf(stdout,"[ps5-frame] record=%.3fms compose=%.3fms swap=%.3fms draws=%.1f resolution=%ux%u\n",
                timings.record/120e6,timings.compose/120e6,timings.swap/120e6,
                double(draws-timings.draws)/120,r.device->presentation_width(),r.device->presentation_height());
#ifdef OR2_PS5_VULKAN
            static std::uint64_t vertex_ns=0,command_ns=0,native_draws=0,timed_frames=0;
            const auto vertices=r.device->vertex_prepare_ns,commands=r.device->command_record_ns;
            const auto native=r.device->native_vertex_draws;
            const auto samples=r.device->timed_frames-timed_frames;
            const double divisor=double(std::max<std::uint64_t>(1,samples))*1e6;
            if(samples)std::fprintf(stdout,"[ps5-vk-cpu] vertices+clip=%.3fms commands=%.3fms GPU-vertex-draws=%.1f sample-frames=%llu\n",(vertices-vertex_ns)/divisor,(commands-command_ns)/divisor,double(native-native_draws)/120,(unsigned long long)samples);
            timed_frames=r.device->timed_frames;
            if(!samples)std::fprintf(stdout,"[ps5-vk-cpu] draw-profiling=off GPU-vertex-draws=%.1f\n",double(native-native_draws)/120);
            native_draws=native;
            vertex_ns=vertices;command_ns=commands;
            static std::uint64_t state_commands=0,state_saved=0,index_hits=0,index_scans=0,sets=0,sets_reused=0;
            static std::uint64_t history_allocations=0,history_reuses=0;
            const auto& vk=r.display->context();
            std::fprintf(stdout,"[ps5-vk-cache] states=%.1f skipped=%.1f index-hits=%.1f scanned=%.1f descriptors=%.1f reused=%.1f history-new=%.1f history-reused=%.1f\n",
                double(vk.state_commands-state_commands)/120,double(vk.state_commands_saved-state_saved)/120,
                double(r.device->index_range_hits-index_hits)/120,double(r.device->index_scan_count-index_scans)/120,
                double(vk.descriptor_sets_allocated-sets)/120,double(vk.descriptor_sets_reused-sets_reused)/120,
                double(r.device->fsr_history_allocations-history_allocations)/120,double(r.device->fsr_history_reuses-history_reuses)/120);
            state_commands=vk.state_commands;state_saved=vk.state_commands_saved;
            index_hits=r.device->index_range_hits;index_scans=r.device->index_scan_count;
            sets=vk.descriptor_sets_allocated;sets_reused=vk.descriptor_sets_reused;
            history_allocations=r.device->fsr_history_allocations;history_reuses=r.device->fsr_history_reuses;
            static render::vulkan::Context::RecordingStats recording_previous{};
            const auto recording=vk.recording_stats();
            std::fprintf(stdout,"[ps5-vk-workers] count=%u draws=%.1f batches=%.1f wait=%.3fms tail=%.1f worker-draws=%.1f,%.1f,%.1f,%.1f\n",
                recording.workers,double(recording.draws-recording_previous.draws)/120,
                double(recording.batches-recording_previous.batches)/120,double(recording.wait_ns-recording_previous.wait_ns)/120e6,
                double(recording.caller_draws-recording_previous.caller_draws)/120,
                double(recording.worker_draws[0]-recording_previous.worker_draws[0])/120,double(recording.worker_draws[1]-recording_previous.worker_draws[1])/120,
                double(recording.worker_draws[2]-recording_previous.worker_draws[2])/120,double(recording.worker_draws[3]-recording_previous.worker_draws[3])/120);
            // Existing per-batch timers, sampled here once per report. These
            // are recording wall times (including scheduling), not core usage.
            std::fprintf(stdout,"[ps5-vk-worker-time] caller=%.3fms worker=%.3f,%.3f,%.3f,%.3fms\n",
                double(recording.caller_ns-recording_previous.caller_ns)/120e6,
                double(recording.worker_ns[0]-recording_previous.worker_ns[0])/120e6,double(recording.worker_ns[1]-recording_previous.worker_ns[1])/120e6,
                double(recording.worker_ns[2]-recording_previous.worker_ns[2])/120e6,double(recording.worker_ns[3]-recording_previous.worker_ns[3])/120e6);
            recording_previous=recording;
            {
                using Profile=render::vulkan::CpuPreparationProfile;
                static Profile::Counters previous{};
                const auto now=r.device->cpu_preparation_profile.counters;
                const auto samples=now.samples-previous.samples;
                if(samples){
                    std::array<double,Profile::Count> ms{};
                    const double scale=double(now.draws-previous.draws)/double(samples)/120e6;
                    for(unsigned i=0;i<Profile::Count;++i)ms[i]=double(now.ns[i]-previous.ns[i])*scale;
                    std::fprintf(stdout,"[ps5-vk-prep] estimated-ms/frame samples=%llu timer-ns=%llu prepare=%.3f scene=%.3f uniforms=%.3f textures=%.3f geometry=%.3f history=%.3f descriptors=%.3f pass=%.3f pipeline=%.3f record=%.3f\n",
                        (unsigned long long)samples,(unsigned long long)r.device->cpu_preparation_profile.timer_baseline_ns,ms[0],ms[1],ms[2],ms[3],ms[4],ms[5],ms[6],ms[7],ms[8],ms[9]);
                }
                previous=now;
            }
            r.device->log_fsr_timing();
            // Common profiling emits a 300-frame window; avoid duplicating
            // the cumulative report (including frozen reports while paused).
#endif
            timings={0,0,0,0,draws};
        }
#endif
        const auto us=std::uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-begin).count());
        ++r.raster_frames;r.raster_us+=us;r.raster_peak_us=std::max(r.raster_peak_us,us);
        return true;
    }catch(const std::exception& e){r.last_error=e.what();std::fprintf(stderr,"PS5 renderer: %s\n",e.what());return false;}
}
}
platform::PcD3D9Device* ps5_renderer_pc_device(Ps5Renderer& renderer){
    auto* r=static_cast<RendererImpl*>(renderer.impl);if(!r)return nullptr;
#ifdef OR2_PS5_RELAY
    if(r->relay)return r->relay.get();
#endif
    return r->device.get();
}
bool ps5_renderer_set_pc_scene(Ps5Renderer& renderer,std::function<void()> scene){
    auto* r=static_cast<RendererImpl*>(renderer.impl);if(!r)return false;r->scene=std::move(scene);return true;
}
std::string ps5_renderer_pc_error(const Ps5Renderer& renderer){
    const auto* r=static_cast<const RendererImpl*>(renderer.impl);return r?r->last_error:"PS5 renderer not initialized";
}
