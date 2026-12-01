// Included inside outrun::render, before the device method definitions.
bool VulkanD3D9Device::frame_generation_available()const{
#ifdef OR2_FSR_FRAMEGEN
    return !generation_failed_&&context_.fsr_supported();
#else
    return false;
#endif
}
unsigned VulkanD3D9Device::dlss_generation_max()const{
#if defined(OR2_FSR_FRAMEGEN) && defined(OR2_DLSS_VULKAN)
    if(dlss_generation_failed_||!dlss_available())return 0;
    return enhancements::DlssFrameGenerationVulkan::max_factor(
        enhancements::FsrVulkanDevice{const_cast<Context&>(context_).device(),const_cast<Context&>(context_).physical(),vkGetDeviceProcAddr,
                                      const_cast<Context&>(context_).instance(),get_instance_proc_addr});
#else
    return 0;
#endif
}
bool VulkanD3D9Device::frame_generation_enabled()const{
#ifdef OR2_FSR_FRAMEGEN
    if(!fsr_requested_.frame_generation||fsr_requested_.version==enhancements::FsrVersion::Off)return false;
    // DLSS: its own frame generation (2x .. 4x); the FSR upscalers: FSR 3.1's.
    if(fsr_requested_.version==enhancements::FsrVersion::Dlss)return dlss_generation_max()>=fsr_requested_.frame_generation_factor;
    return frame_generation_available();
#else
    return false;
#endif
}
struct VulkanD3D9Device::FsrState {
    bool active{};
#ifdef OR2_VK_FSR
    explicit FsrState(Context& c):upscaler({c.device(),c.physical(),vkGetDeviceProcAddr,c.instance(),get_instance_proc_addr,c.compute_pipeline_cache()}){}
    enhancements::Fsr31Vulkan upscaler;
#ifdef OR2_FSR4_VULKAN
    std::unique_ptr<enhancements::Fsr4Vulkan> upscaler4;
#endif
#ifdef OR2_DLSS_VULKAN
    std::unique_ptr<enhancements::DlssVulkan> dlss;
#endif
#ifdef OR2_FSR_FRAMEGEN
    std::unique_ptr<enhancements::FrameGenerationVulkan> generator;
    Texture midpoint,generated,generated_depth,previous_reactive;
    bool generated_ready{},generation_history{};
    // DLSS Frame Generation: generated[0] is `generated`; frames 2 and 3 (multi frame) are `more`.
    // `interpolated` holds each at the output size before it is scaled to the back buffer.
    unsigned generated_count{};
    std::array<Texture,2> more,more_depth;
    std::array<Texture,3> interpolated;
#ifdef OR2_DLSS_VULKAN
    std::unique_ptr<enhancements::DlssFrameGenerationVulkan> dlssg;
#endif
    struct UiDraw {vulkan::DrawBindings bindings;bool indexed{};unsigned count{},start{};std::int32_t base{};};
    std::vector<UiDraw> ui_draws;
#endif
    enhancements::FsrVersion configured_version{enhancements::FsrVersion::Off};
    enhancements::FsrTemporal temporal;
    enhancements::FsrPreparedFrame frame;
    enhancements::FsrSettings settings;
    Texture colour,depth,motion,linear_depth,reactive,resolved;
    std::uint64_t sequence{};
    std::chrono::steady_clock::time_point last{};
    struct Record {
        std::array<std::array<float,4>,vulkan::NativeVertexConstantCount> constants;
        std::array<std::shared_ptr<Buffer>,4> streams;
        std::array<VkDeviceSize,4> offsets;
        std::array<std::array<std::uint32_t,3>,16> attributes;
        std::array<std::uint32_t,5> strides;
        std::array<std::int32_t,33> vertex_blobs;
        std::shared_ptr<Buffer> index_buffer;std::uint32_t index{},start{},count{};std::int32_t base{};
        unsigned uses{};
    };
    std::unordered_map<std::uint64_t,Record> previous,current;
#endif
};
vulkan::Texture VulkanD3D9Device::generated_texture(unsigned index)const{
#ifdef OR2_FSR_FRAMEGEN
    if(fsr_&&fsr_->generated_ready&&index<fsr_->generated_count)return index?fsr_->more[index-1]:fsr_->generated;
#endif
    (void)index;return {};
}
unsigned VulkanD3D9Device::generated_count()const{
#ifdef OR2_FSR_FRAMEGEN
    if(fsr_&&fsr_->generated_ready)return fsr_->generated_count;
#endif
    return 0;
}
#ifdef OR2_VK_TEST_HOOKS
void VulkanD3D9Device::fsr_test_previous_frame_now(){fsr_test_previous_frame_time(0.f);}
void VulkanD3D9Device::fsr_test_previous_frame_time(float delta_ms){
#ifdef OR2_VK_FSR
    if(fsr_)fsr_->last=std::chrono::steady_clock::now()-
        std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<float,std::milli>(delta_ms));
#endif
}
void VulkanD3D9Device::fsr_test_capture(const char* directory,unsigned serial){
#ifdef OR2_VK_FSR
    if(!fsr_||!fsr_->active)return;
    auto& f=*fsr_;
    auto dump=[&](const Texture& texture,const char* name){
        if(!texture)return;
        const auto bytes=context_.readback(texture);
        const auto path=std::string(directory)+"/frame-"+std::to_string(serial)+"-"+name+".bin";
        auto* file=std::fopen(path.c_str(),"wb");if(!file)throw std::runtime_error("FSR capture file unavailable");
        std::fwrite(bytes.data(),1,bytes.size(),file);std::fclose(file);
    };
    dump(f.colour,"colour");dump(f.resolved,"resolved");dump(f.motion,"motion");dump(f.linear_depth,"depth");dump(f.reactive,"reactive");
#ifdef OR2_FSR_FRAMEGEN
    if(f.generated_ready)dump(f.generated,"generated");
#ifdef OR2_FSR_DEBUG_RESOURCES
    if(f.generator)for(const auto& item:f.generator->debug_images()){
        auto borrowed=std::make_shared<Image>();borrowed->device=context_.device();borrowed->owned=false;
        borrowed->image=item.image.image;borrowed->format=item.image.format;
        borrowed->width=item.image.size.width;borrowed->height=item.image.size.height;borrowed->layout=item.layout;
        dump(borrowed,item.name);context_.transition(borrowed,item.layout);context_.finish();
    }
#endif
#endif
    const auto path=std::string(directory)+"/frame-"+std::to_string(serial)+"-info.txt";
    if(auto* file=std::fopen(path.c_str(),"wb")){
        const auto& info=f.frame.info;
        std::fprintf(file,"render=%ux%u output=%ux%u near=%g far=%g fov=%g jitter=%g,%g reset=%u\n",
            info.render.width,info.render.height,info.output.width,info.output.height,info.camera_near,info.camera_far,
            info.vertical_fov,f.frame.jitter.x,f.frame.jitter.y,unsigned(f.frame.reset));
        for(const auto& pair:f.previous){
            const auto old=f.current.find(pair.first);const auto& record=pair.second;
            std::fprintf(file,"draw=%llx uses=%u prior=%u VS=%d,%d,%d start=%u count=%u base=%d\n",
                (unsigned long long)pair.first,record.uses,old==f.current.end()?0:old->second.uses,
                record.vertex_blobs[0],record.vertex_blobs[1],record.vertex_blobs[2],record.start,record.count,record.base);
            for(const auto* r:{&record,old==f.current.end()?&record:&old->second}){
                for(unsigned i=64;i<68;++i)for(float value:r->constants[i])std::fprintf(file,"%.9g ",value);
                std::fputc('\n',file);
            }
        }
        std::fclose(file);
    }
#endif
}
vulkan::Texture VulkanD3D9Device::fsr_test_motion()const{
#ifdef OR2_VK_FSR
    return fsr_->motion;
#else
    return {};
#endif
}
vulkan::Texture VulkanD3D9Device::fsr_test_depth()const{
#ifdef OR2_VK_FSR
    return fsr_->linear_depth;
#else
    return {};
#endif
}
vulkan::Texture VulkanD3D9Device::fsr_test_reactive()const{
#ifdef OR2_VK_FSR
    return fsr_->reactive;
#else
    return {};
#endif
}
#endif
bool VulkanD3D9Device::fsr_available()const{
#ifdef OR2_VK_FSR
    return !fsr_failed_&&context_.fsr_supported();
#else
    return false;
#endif
}
bool VulkanD3D9Device::fsr4_available()const{
#if defined(OR2_VK_FSR) && defined(OR2_FSR4_VULKAN)
    return !fsr4_failed_&&context_.fsr4_supported();
#else
    return false;
#endif
}
bool VulkanD3D9Device::dlss_available()const{
#if defined(OR2_VK_FSR) && defined(OR2_DLSS_VULKAN)
    // NVIDIA DLSS: NGX's extensions on the device and super sampling reported by NGX.
    return !dlss_failed_&&context_.dlss_extensions()&&enhancements::DlssVulkan::available(
        enhancements::FsrVulkanDevice{const_cast<Context&>(context_).device(),const_cast<Context&>(context_).physical(),vkGetDeviceProcAddr,
                                      const_cast<Context&>(context_).instance(),get_instance_proc_addr});
#else
    return false;
#endif
}
void VulkanD3D9Device::log_fsr_timing()const{
#ifdef OR2_VK_FSR
    if(!fsr_||!fsr_->active)return;
    const auto& f=*fsr_;const auto& info=f.frame.info;
    std::fprintf(stdout,"[ps5-fsr-gpu] version=%s upscaler=%.3fms generation=%.3fms render=%ux%u processing=%ux%u output=%ux%u FG=%u\n",
        f.settings.version==enhancements::FsrVersion::Fsr4Int8?"4-int8":"3.1",
        double(context_.effect_nanoseconds(0))/1e6,frame_generation_enabled()?double(context_.effect_nanoseconds(1))/1e6:0.,
        info.render.width,info.render.height,info.output.width,info.output.height,back_->width,back_->height,unsigned(frame_generation_enabled()));
#ifdef OR2_FSR4_VULKAN
    if(f.settings.version==enhancements::FsrVersion::Fsr4Int8){
        std::fprintf(stdout,"[fsr4-passes] neural-subgroup=%u ms=",context_.neural_subgroup_size());
        for(unsigned i=0;i<15;++i)std::fprintf(stdout,"%s%.3f",i?",":"",double(context_.effect_nanoseconds(2+i))/1e6);
        std::fputc('\n',stdout);
    }
#endif
#endif
}
bool VulkanD3D9Device::set_fsr(const enhancements::FsrSettings& settings){
    if(settings.version!=enhancements::FsrVersion::Off&&
       !((settings.version==enhancements::FsrVersion::Fsr31&&fsr_available())||
         (settings.version==enhancements::FsrVersion::Fsr4Int8&&fsr4_available())||
         (settings.version==enhancements::FsrVersion::Dlss&&dlss_available())))return false;
    fsr_requested_=settings;return true;
}
void VulkanD3D9Device::set_fsr_camera(float near_z,float far_z,float fov,bool cut){
    if(!std::isfinite(near_z)||!std::isfinite(far_z)||!std::isfinite(fov)||near_z<=0||far_z<=near_z||fov<=0||fov>=3.14159f)return;
    fsr_camera_={near_z,far_z,fov};
#ifdef OR2_VK_FSR
    if(fsr_&&fsr_->active&&!scene_finished_){fsr_->frame.info.camera_near=near_z;fsr_->frame.info.camera_far=far_z;fsr_->frame.info.vertical_fov=fov;fsr_->frame.reset|=cut;return;}
#endif
    fsr_cut_|=cut;
}
void VulkanD3D9Device::begin_fsr(){
#ifdef OR2_VK_FSR
    using namespace enhancements;
    if(fsr_requested_.version==FsrVersion::Off){
        if(fsr_){context_.finish();
#ifdef _WIN32
            fsr_->active=false;fsr_spare_=std::move(fsr_);
#else
            fsr_.reset();
#endif
        }
        fsr_begin_capture(false);return;
    }
    if(!(fsr_requested_.version==FsrVersion::Fsr31?fsr_available():fsr_requested_.version==FsrVersion::Dlss?dlss_available():fsr4_available()))
        throw std::runtime_error("Selected FSR version is unsupported on this Vulkan device");
#ifdef _WIN32
    if((fsr_&&fsr_->configured_version!=fsr_requested_.version)||
       (!fsr_&&fsr_spare_&&fsr_spare_->configured_version==fsr_requested_.version)){
        context_.finish();
        if(fsr_spare_&&fsr_spare_->configured_version==fsr_requested_.version){
            fsr_.swap(fsr_spare_);fsr_->temporal.invalidate();fsr_->previous.clear();fsr_->current.clear();fsr_->last={};fsr_cut_=true;
            std::fprintf(stdout,"[fsr] Vulkan reusing %s context\n",fsr_version_key(fsr_requested_.version));
        }else fsr_spare_=std::move(fsr_);
    }
#else
    if(fsr_&&fsr_->configured_version!=fsr_requested_.version){context_.finish();fsr_.reset();}
#endif
    const Resolution display{back_->width,back_->height},output=fsr_processing_resolution(display,fsr_requested_),
        render=fsr_render_resolution(output,fsr_requested_.quality,fsr_requested_.version);
    if(!fsr_)fsr_=std::make_unique<FsrState>(context_);
    auto& f=*fsr_;std::string error;
#ifdef OR2_FSR_FRAMEGEN
    f.generated_ready=false;f.generated_count=0;f.ui_draws.clear();
#endif
    // Keep the existing one-channel depth bandwidth when generation is off.
    const auto depth_format=frame_generation_enabled()?VK_FORMAT_R32G32_SFLOAT:VK_FORMAT_R32_SFLOAT;
    if(!f.linear_depth||f.linear_depth->format!=depth_format||!f.colour||f.colour->width!=render.width||f.colour->height!=render.height||!f.resolved||f.resolved->width!=output.width||f.resolved->height!=output.height||!back_->storage){
        context_.finish();
        if(!back_->storage)back_=context_.image(display.width,display.height,1,1,VK_FORMAT_R8G8B8A8_UNORM,1,true);
        f.resolved=output==display?back_:context_.image(output.width,output.height,1,1,VK_FORMAT_R8G8B8A8_UNORM,1,true);
        f.colour=context_.image(render.width,render.height);
        f.depth=context_.image(render.width,render.height,1,1,context_.depth_format());
        f.motion=context_.image(render.width,render.height,1,1,VK_FORMAT_R32G32_SFLOAT);
        f.linear_depth=context_.image(render.width,render.height,1,1,depth_format);
        f.reactive=context_.image(render.width,render.height,1,1,VK_FORMAT_R8_UNORM);
        // Maximum render size remains the output size: changing quality does
        // not rebuild the SDK's compute pipelines.
        bool configured=false;
#ifdef OR2_DLSS_VULKAN
        if(fsr_requested_.version==FsrVersion::Dlss){
            if(!f.dlss)f.dlss=std::make_unique<DlssVulkan>(FsrVulkanDevice{context_.device(),context_.physical(),vkGetDeviceProcAddr,context_.instance(),get_instance_proc_addr});
            configured=f.dlss->configure(render,output,fsr_requested_.quality,error);
        }else
#endif
#ifdef OR2_FSR4_VULKAN
        if(fsr_requested_.version==FsrVersion::Fsr4Int8){
            if(!f.upscaler4)f.upscaler4=std::make_unique<Fsr4Vulkan>(FsrVulkanDevice{context_.device(),context_.physical(),vkGetDeviceProcAddr,context_.instance(),get_instance_proc_addr,context_.compute_pipeline_cache(),context_.neural_subgroup_size()});
            configured=f.upscaler4->configure(output,output,error);
        }else
#endif
        configured=f.upscaler.configure(output,output,error);
#ifdef OR2_VK_TEST_HOOKS
        if(fsr_test_fail_){configured=false;error="Injected FSR activation failure";}
#endif
        if(!configured){
            std::fprintf(stderr,"[fsr] Activation failed: %s; continuing without FSR\n",error.c_str());
            // No FSR draws have been recorded yet. Retire any upload work
            // before releasing its context and fall back for this frame.
            context_.finish();fsr_.reset();
            if(fsr_requested_.version==FsrVersion::Fsr4Int8)fsr4_failed_=true;else if(fsr_requested_.version==FsrVersion::Dlss)dlss_failed_=true;else fsr_failed_=true;
            fsr_requested_.version=FsrVersion::Off;fsr_begin_capture(false);return;
        }
        f.configured_version=fsr_requested_.version;
        f.temporal.invalidate();f.previous.clear();f.current.clear();
#ifdef OR2_FSR_FRAMEGEN
        f.generator.reset();f.midpoint.reset();f.generated.reset();f.generated_depth.reset();f.previous_reactive.reset();f.generation_history=false;
        for(auto& t:f.more)t.reset();for(auto& t:f.more_depth)t.reset();for(auto& t:f.interpolated)t.reset();
#ifdef OR2_DLSS_VULKAN
        f.dlssg.reset();
#endif
#endif
    }
    f.active=true;f.settings=fsr_requested_;
    // Reuse both history maps across frames. Clearing/moving the current map
    // used to free and allocate every large per-draw record on every frame.
    // Zero uses marks old entries for pruning after this frame is complete.
    for(auto& entry:f.current)entry.second.uses=0;
    const auto now=std::chrono::steady_clock::now();
    const auto delta=f.last.time_since_epoch().count()?std::chrono::duration<float,std::milli>(now-f.last).count():1000.f/60.f;
    f.last=now;
    FsrFrameInfo info;info.sequence=f.sequence++;info.render=render;info.output=output;info.motion_vectors_valid=true;
    info.camera_near=fsr_camera_[0];info.camera_far=fsr_camera_[1];info.vertical_fov=fsr_camera_[2];
    info.delta_ms=std::max(0.01f,std::min(delta,250.f));info.camera_cut=fsr_cut_||delta>250.f;fsr_cut_=false;
    if(!f.temporal.prepare(info,f.frame,error))throw std::runtime_error(error);
    prepare_upscaler();
    fsr_begin_capture(true);
    context_.clear({f.colour,f.depth,0,0,f.motion,f.linear_depth,f.reactive},7,0xff000000u,1.f,0);
#endif
}
// Builds, at the frame the option takes effect (launch, or the SETTINGS change in a menu), what
// the selected upscaler would otherwise build at its first race frame: the NGX features of DLSS
// and DLSS Frame Generation, and FSR 3.1's frame generation with its images. FSR 3.1 / FSR 4
// INT8 build theirs at configure (begin_fsr). Nothing compiles in a race.
void VulkanD3D9Device::prepare_upscaler(){
#ifdef OR2_VK_FSR
    if(!fsr_)return;
    auto& f=*fsr_;std::string error;
#ifdef OR2_DLSS_VULKAN
    if(f.settings.version==enhancements::FsrVersion::Dlss&&f.dlss&&!f.dlss->prepare(context_.commands(),f.settings.quality,error))
        std::fprintf(stderr,"[dlss] Vulkan: feature not prepared: %s\n",error.c_str());
#endif
#ifdef OR2_FSR_FRAMEGEN
    if(!frame_generation_enabled())return;
    try{
#ifdef OR2_DLSS_VULKAN
        if(f.settings.version==enhancements::FsrVersion::Dlss){
            if(!f.dlssg){
                context_.finish();
                f.dlssg=std::make_unique<enhancements::DlssFrameGenerationVulkan>(enhancements::FsrVulkanDevice{context_.device(),context_.physical(),vkGetDeviceProcAddr,context_.instance(),get_instance_proc_addr});
                if(!f.dlssg->configure(f.frame.info.render,f.frame.info.output,VK_FORMAT_R8G8B8A8_UNORM,error))throw std::runtime_error(error);
            }
            if(!f.dlssg->prepare(context_.commands(),error))throw std::runtime_error(error);
            return;
        }
#endif
        if(!f.generator){
            context_.finish();
            f.generator=std::make_unique<enhancements::FrameGenerationVulkan>(enhancements::FsrVulkanDevice{context_.device(),context_.physical(),vkGetDeviceProcAddr,context_.instance(),get_instance_proc_addr,context_.compute_pipeline_cache()});
            if(!f.generator->configure(f.frame.info.render,f.frame.info.output,error))throw std::runtime_error(error);
            f.midpoint=context_.image(f.resolved->width,f.resolved->height,1,1,VK_FORMAT_R8G8B8A8_UNORM,1,true);
            f.generated=context_.image(back_->width,back_->height,1,1,VK_FORMAT_R8G8B8A8_UNORM,1,true);
            f.generated_depth=context_.image(back_->width,back_->height,1,1,context_.depth_format());
            f.previous_reactive=context_.image(f.reactive->width,f.reactive->height,1,1,VK_FORMAT_R8_UNORM);
        }
    }catch(const std::exception& e){OR2_PORT_FAULT();
        // finish_fsr meets the same failure at its dispatch and turns frame generation off there.
        std::fprintf(stderr,"[frame-generation] Not prepared: %s\n",e.what());
    }
#endif
#endif
}
bool VulkanD3D9Device::finish_fsr(){
#ifdef OR2_VK_FSR
    if(!fsr_||!fsr_->active)return false;
    auto& f=*fsr_;context_.end_pass();
    for(const auto& image:{f.colour,f.motion,f.linear_depth,f.reactive})context_.transition(image,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    context_.transition(f.resolved,VK_IMAGE_LAYOUT_GENERAL);
    auto image=[](const Texture& t){return enhancements::FsrVulkanImage{t->image,t->format,{t->width,t->height}};};
    enhancements::FsrVulkanInputs inputs{image(f.colour),image(f.linear_depth),image(f.motion),image(f.resolved),image(f.reactive),{}};
    std::string error;
    bool dispatched=false;context_.begin_effect_timing(0);
#ifdef OR2_DLSS_VULKAN
    if(f.settings.version==enhancements::FsrVersion::Dlss)dispatched=f.dlss->dispatch(context_.commands(),f.frame,f.settings,inputs,error);
    else
#endif
#ifdef OR2_FSR4_VULKAN
    if(f.settings.version==enhancements::FsrVersion::Fsr4Int8){
        enhancements::Fsr4PassTiming timing;
        if(f.frame.info.sequence%120==0){timing.pool=context_.effect_timing_queries(2,15);timing.first_query=6;}
        dispatched=f.upscaler4->dispatch(context_.commands(),f.frame,f.settings,inputs,error,timing);
    }
    else
#endif
    dispatched=f.upscaler.dispatch(context_.commands(),f.frame,f.settings,inputs,error);
    context_.end_effect_timing(0);
    if(!dispatched){
        f.temporal.invalidate();throw std::runtime_error(error);
    }
    if(!f.temporal.commit(f.frame))throw std::runtime_error("FSR history commit failed");
    for(auto it=f.current.begin();it!=f.current.end();)
        if(!it->second.uses)it=f.current.erase(it);else ++it;
    f.previous.swap(f.current);enhancements::fsr_begin_capture(false);
#ifdef OR2_FSR_FRAMEGEN
    const bool generate=frame_generation_enabled()&&enhancements::hud_race_scene();
#ifdef OR2_DLSS_VULKAN
    if(generate&&f.settings.version==enhancements::FsrVersion::Dlss){try{
        // DLSS Frame Generation: factor-1 frames between the previous rendered frame and this one,
        // from the HUD-less scene; each gets the HUD replayed at end_frame, as FSR's midpoint.
        const unsigned factor=std::clamp(unsigned(f.settings.frame_generation_factor),2u,4u);
        if(!f.dlssg){
            context_.finish();
            f.dlssg=std::make_unique<enhancements::DlssFrameGenerationVulkan>(enhancements::FsrVulkanDevice{context_.device(),context_.physical(),vkGetDeviceProcAddr,context_.instance(),get_instance_proc_addr});
            if(!f.dlssg->configure(f.frame.info.render,f.frame.info.output,VK_FORMAT_R8G8B8A8_UNORM,error))throw std::runtime_error(error);
        }
        for(unsigned k=0;k+1<factor;++k){
            if(!f.interpolated[k]){context_.finish();f.interpolated[k]=context_.image(f.resolved->width,f.resolved->height,1,1,VK_FORMAT_R8G8B8A8_UNORM,1,true);}
            Texture& target=k?f.more[k-1]:f.generated;Texture& depth=k?f.more_depth[k-1]:f.generated_depth;
            if(!target){context_.finish();target=context_.image(back_->width,back_->height,1,1,VK_FORMAT_R8G8B8A8_UNORM,1,true);depth=context_.image(back_->width,back_->height,1,1,context_.depth_format());}
        }
        context_.transition(f.resolved,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        enhancements::DlssGenerationCamera camera;
        std::copy(transform_view.begin(),transform_view.end(),camera.view.begin());
        camera.near_z=f.frame.info.camera_near;camera.far_z=f.frame.info.camera_far;camera.vertical_fov=f.frame.info.vertical_fov;
        camera.aspect=float(f.frame.info.output.width)/float(std::max(1u,f.frame.info.output.height));
        context_.begin_effect_timing(1);
        for(unsigned k=0;k+1<factor;++k){
            context_.transition(f.interpolated[k],VK_IMAGE_LAYOUT_GENERAL);
            if(!f.dlssg->dispatch(context_.commands(),f.frame,camera,image(f.resolved),image(f.linear_depth),image(f.motion),image(f.interpolated[k]),factor,k+1,error))
                throw std::runtime_error(error);
        }
        f.dlssg->next_frame(camera);
        // The first frame after a reset has no previous one to interpolate from: the rendered frame alone.
        f.generated_ready=f.generation_history&&!f.frame.reset;f.generation_history=true;
        if(f.generated_ready){
            for(unsigned k=0;k+1<factor;++k){
                Texture& target=k?f.more[k-1]:f.generated;Texture& depth=k?f.more_depth[k-1]:f.generated_depth;
                context_.scale(f.interpolated[k],target);context_.clear({target,depth},6,0,1.f,0);
            }
            f.generated_count=factor-1;
            static unsigned reported=0;
            if(reported++==0)std::fprintf(stdout,"[dlss-frame-generation] %ux: %u frame(s) generated per rendered frame\n",factor,factor-1);
        }
        context_.end_effect_timing(1);
    }catch(const std::exception& e){OR2_PORT_FAULT();
        std::fprintf(stderr,"[dlss-frame-generation] Disabled after failure: %s\n",e.what());
        context_.finish();f.dlssg.reset();f.generated_ready=false;f.generated_count=0;f.generation_history=false;
        dlss_generation_failed_=true;fsr_requested_.frame_generation=false;
    }}else
#endif
    if(generate){try{
        if(!f.generator){
            context_.finish();
            f.generator=std::make_unique<enhancements::FrameGenerationVulkan>(enhancements::FsrVulkanDevice{context_.device(),context_.physical(),vkGetDeviceProcAddr,context_.instance(),get_instance_proc_addr,context_.compute_pipeline_cache()});
            if(!f.generator->configure(f.frame.info.render,f.frame.info.output,error))throw std::runtime_error(error);
            f.midpoint=context_.image(f.resolved->width,f.resolved->height,1,1,VK_FORMAT_R8G8B8A8_UNORM,1,true);
            f.generated=context_.image(back_->width,back_->height,1,1,VK_FORMAT_R8G8B8A8_UNORM,1,true);
            f.generated_depth=context_.image(back_->width,back_->height,1,1,context_.depth_format());
            f.previous_reactive=context_.image(f.reactive->width,f.reactive->height,1,1,VK_FORMAT_R8_UNORM);
        }
        context_.transition(f.resolved,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);context_.transition(f.midpoint,VK_IMAGE_LAYOUT_GENERAL);
        auto frame=f.frame;frame.reset|=!f.generation_history;
        enhancements::FrameGenerationCamera camera;
        for(unsigned i=0;i<3;++i){camera.right[i]=transform_view[i*4];camera.up[i]=transform_view[i*4+1];camera.forward[i]=transform_view[i*4+2];
            camera.position[i]=-(transform_view[12]*camera.right[i]+transform_view[13]*camera.up[i]+transform_view[14]*camera.forward[i]);}
        enhancements::FsrVulkanInputs input{image(f.resolved),image(f.linear_depth),image(f.motion),image(f.midpoint),{}, {}};
        context_.begin_effect_timing(1);
        if(!f.generator->dispatch(context_.commands(),frame,input,camera,f.generated_ready,error))throw std::runtime_error(error);
        f.generation_history=true;
        if(f.generated_ready){
            // Interpolation has no particle/reactivity input in the AMD API.
            // Reject only those pixels, including their previous-frame area,
            // before composing the HUD. Never change either real scene image.
            std::array<Texture,12> textures{};textures[0]=f.resolved;textures[1]=f.reactive;textures[2]=f.previous_reactive;
            std::array<VkSampler,12> samplers{};std::array<std::uint32_t,14> sample{};
            sample[1]=sample[2]=sample[3]=3;sample[5]=sample[6]=2;
            samplers[0]=samplers[1]=samplers[2]=context_.sampler(sample,1);
            const auto descriptor=context_.descriptors({},textures,samplers);context_.target({f.midpoint,{}});
            PipelineState state{};state.layout=2;state.shader=3;state.format=f.midpoint->format;
            state.render[RS_CULLMODE]=CULL_NONE;state.render[RS_COLORWRITEENABLE]=15;
            state.render[RS_ALPHABLENDENABLE]=1;state.render[RS_SRCBLEND]=5;state.render[RS_DESTBLEND]=6;state.render[RS_BLENDOP]=1;
            state.render[RS_SEPARATEALPHABLENDENABLE]=1;state.render[RS_SRCBLENDALPHA]=1;state.render[RS_DESTBLENDALPHA]=2;state.render[RS_BLENDOPALPHA]=1;
            DrawBindings bindings{};bindings.pipeline=context_.pipeline(state);bindings.descriptors=descriptor;bindings.uniforms=Context::uniform_offsets({});
            bindings.viewport={0,0,float(f.midpoint->width),float(f.midpoint->height),0,1};bindings.scissor={{0,0},{f.midpoint->width,f.midpoint->height}};
            vkCmdDraw(context_.bind_draw(bindings),3,1,0,0);
            context_.scale(f.midpoint,f.generated);context_.clear({f.generated,f.generated_depth},6,0,1.f,0);
            f.generated_count=1;
        }
        // Ordered GPU copy; no CPU readback or extra queue wait. A reset does
        // not use the old mask, and initializes it before the next midpoint.
        context_.copy(f.reactive,f.previous_reactive);context_.end_effect_timing(1);
    }catch(const std::exception& e){OR2_PORT_FAULT();
        std::fprintf(stderr,"[frame-generation] Disabled after failure: %s\n",e.what());
        context_.finish();f.generator.reset();f.generated_ready=false;f.generation_history=false;
        generation_failed_=true;fsr_requested_.frame_generation=false;
    }}else f.generation_history=false;
#endif
    if(f.resolved!=back_)context_.scale(f.resolved,back_);
    context_.clear({back_,back_depth_},6,0,1.f,0);
    return true;
#else
    return false;
#endif
}
