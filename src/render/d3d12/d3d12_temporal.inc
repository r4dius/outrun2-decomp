// Included in d3d12_d3d9.cpp (outrun::render): temporal upscaling of the
// Direct3D 12 device, the Vulkan device's FSR path (vulkan/vk_fsr.inc) on
// Direct3D 12. The 3D scene is drawn with jitter at the render size into
// colour, motion, depth and reactivity targets (the *_fsr HLSL variants of
// tools/generate_hlsl_shaders.py); finish_temporal() has the upscaler
// (d3d12_upscaler.hpp) reconstruct it at the output size into the back
// buffer, where the 2D layer follows at full resolution.
struct D3D12D3D9Device::TemporalRecord {
    std::vector<float> constants;   // C[0..255]
    std::array<std::shared_ptr<Image>,4> streams;std::array<std::uint32_t,4> offsets{},strides{};
    std::string signature;const Image* index{};std::uint32_t start{},count{};std::int32_t base{};
    unsigned uses{};
};
struct D3D12D3D9Device::Temporal {
    bool active{};
    enhancements::FsrVersion configured{enhancements::FsrVersion::Off};
    std::unique_ptr<d3d12::Upscaler> upscaler;
    enhancements::FsrTemporal history;enhancements::FsrPreparedFrame frame;enhancements::FsrSettings settings;
    enhancements::Resolution render{},output{};
    std::unique_ptr<Image> colour,depth,motion,linear_depth,reactive,resolved;
    std::unique_ptr<View> rtv[4],dsv;
    std::uint64_t sequence{};std::chrono::steady_clock::time_point last{};
    std::unordered_map<std::uint64_t,TemporalRecord> previous,current;
};
bool D3D12D3D9Device::temporal_live()const{return temporal_&&temporal_->active&&!layer_2d_&&!scene_finished_;}
bool D3D12D3D9Device::fsr_available()const{return !fsr_failed_&&upscaler_available(enhancements::FsrVersion::Fsr31);}
bool D3D12D3D9Device::fsr4_available()const{return !fsr4_failed_&&upscaler_available(enhancements::FsrVersion::Fsr4Int8);}
bool D3D12D3D9Device::dlss_available()const{return !dlss_failed_&&upscaler_available(enhancements::FsrVersion::Dlss);}
bool D3D12D3D9Device::version_available(enhancements::FsrVersion v)const{
    using enhancements::FsrVersion;
    return v==FsrVersion::Fsr31?fsr_available():v==FsrVersion::Fsr4Int8?fsr4_available():v==FsrVersion::Dlss&&dlss_available();
}
bool D3D12D3D9Device::set_fsr(const enhancements::FsrSettings& settings){
    using enhancements::FsrVersion;
    if(settings.version!=FsrVersion::Off&&
       !version_available(settings.version))return false;
    fsr_requested_=settings;fsr_requested_.frame_generation=false;return true;
}
void D3D12D3D9Device::set_fsr_camera(float near_z,float far_z,float fov,bool cut){
    if(!std::isfinite(near_z)||!std::isfinite(far_z)||!std::isfinite(fov)||near_z<=0||far_z<=near_z||fov<=0||fov>=3.14159f)return;
    fsr_camera_={near_z,far_z,fov};
    if(temporal_live()){auto& i=temporal_->frame.info;i.camera_near=near_z;i.camera_far=far_z;i.vertical_fov=fov;temporal_->frame.reset|=cut;return;}
    fsr_cut_|=cut;
}
std::array<float,4> D3D12D3D9Device::temporal_meta(bool prior)const{
    const auto& T=*temporal_;
    const bool opaque_blend=render[RS_SRCBLEND]==2&&render[RS_DESTBLEND]==1&&render[RS_BLENDOP]==1;
    return {float(T.render.width),float(T.render.height),prior?1.f:0.f,render[RS_ALPHABLENDENABLE]&&!opaque_blend?1.f:0.f};
}
std::array<float,8> D3D12D3D9Device::temporal_vertex(bool prior)const{
    // The jitter in render pixels (y down) as a clip offset (D3D clip y up).
    const auto& T=*temporal_;const auto m=temporal_meta(prior);
    return {2.f*T.frame.jitter.x/float(T.render.width),-2.f*T.frame.jitter.y/float(T.render.height),0,0,m[0],m[1],m[2],m[3]};
}
const D3D12D3D9Device::TemporalRecord* D3D12D3D9Device::temporal_previous(const Image* index,const std::string& signature,std::uint32_t start,std::uint32_t count,std::int32_t base){
    auto& T=*temporal_;const auto identity=enhancements::fsr_draw_identity();
    if(!identity||T.frame.reset)return nullptr;
    const auto it=T.previous.find(identity);
    if(it==T.previous.end()||it->second.uses!=1)return nullptr;   // drawn more than once: no single previous position
    const auto& p=it->second;
    return p.index==index&&p.signature==signature&&p.start==start&&p.count==count&&p.base==base?&p:nullptr;
}
void D3D12D3D9Device::temporal_record(const Image* index,const std::string& signature,std::uint32_t start,std::uint32_t count,std::int32_t base,
                                      const std::array<std::shared_ptr<Image>,4>& streams,const std::array<std::uint32_t,4>& offsets,const std::array<std::uint32_t,4>& strides){
    auto& T=*temporal_;const auto identity=enhancements::fsr_draw_identity();if(!identity)return;
    auto& r=T.current[identity];++r.uses;
    r.constants.assign(reinterpret_cast<const float*>(vs_constants.data()),reinterpret_cast<const float*>(vs_constants.data())+256*4);
    r.streams=streams;r.offsets=offsets;r.strides=strides;r.signature.assign(signature);r.index=index;r.start=start;r.count=count;r.base=base;
}
void D3D12D3D9Device::begin_temporal(){
    using namespace enhancements;
    auto& g=Graphics::get();
    if(fsr_requested_.version==FsrVersion::Off){
        if(temporal_){g.flush_wait();temporal_->active=false;temporal_spare_=std::move(temporal_);}
        fsr_begin_capture(false);return;
    }
    if(!version_available(fsr_requested_.version))
        throw std::runtime_error("Selected upscaler is unsupported on this Direct3D 12 device");
    if((temporal_&&temporal_->configured!=fsr_requested_.version)||
       (!temporal_&&temporal_spare_&&temporal_spare_->configured==fsr_requested_.version)){
        g.flush_wait();
        if(temporal_spare_&&temporal_spare_->configured==fsr_requested_.version){
            temporal_.swap(temporal_spare_);temporal_->history.invalidate();temporal_->previous.clear();temporal_->current.clear();
            temporal_->last={};fsr_cut_=true;
            std::fprintf(stdout,"[fsr] Direct3D 12 reusing %s context\n",fsr_version_key(fsr_requested_.version));
        }else temporal_spare_=std::move(temporal_);
    }
    const Resolution display{back_w_,back_h_},output=fsr_processing_resolution(display,fsr_requested_),render=fsr_render_resolution(output,fsr_requested_.quality,fsr_requested_.version);
    if(!temporal_)temporal_=std::make_unique<Temporal>();
    auto& T=*temporal_;std::string error;
    if(!T.colour||!(T.render==render)||!(T.output==output)){
        const bool configure_context=!T.upscaler||!(T.output==output);
        g.flush_wait();
        if(!vertex_temporal_){vertex_temporal_=compile(hlsl::ffp_fsr,"vs_main","vs_5_0");ffp_temporal_=compile(hlsl::ffp_fsr,"ps_main","ps_5_0");}
        constexpr auto rt=D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
        const DXGI_FORMAT formats[4]{ColourFormat,DXGI_FORMAT_R32G32_FLOAT,DXGI_FORMAT_R32_FLOAT,DXGI_FORMAT_R8_UNORM};
        std::unique_ptr<Image>* images[4]{&T.colour,&T.motion,&T.linear_depth,&T.reactive};
        for(unsigned k=0;k<4;++k){D3D12_CLEAR_VALUE c{};c.Format=formats[k];
            *images[k]=g.texture(texture_desc(render.width,render.height,1,1,formats[k],1,rt),D3D12_RESOURCE_STATE_RENDER_TARGET,&c);
            T.rtv[k]=colour_rtv(**images[k],nullptr);}
        D3D12_CLEAR_VALUE dc{};dc.Format=DepthFormat;dc.DepthStencil={1.f,0};
        T.depth=g.texture(texture_desc(render.width,render.height,1,1,DepthFormat,1,D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL|D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE),
                          D3D12_RESOURCE_STATE_DEPTH_WRITE,&dc,false);
        T.dsv=depth_dsv(*T.depth);
        T.resolved=g.texture(texture_desc(output.width,output.height,1,1,ColourFormat,1,rt|D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS),D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
        // The maximum render size is the output: changing quality keeps the upscaler.
        bool configured=false;
        if(!T.upscaler)T.upscaler=make_upscaler(fsr_requested_.version,error);
        if(T.upscaler)configured=!configure_context||T.upscaler->configure(output,output,error);
        if(!configured){
            std::fprintf(stderr,"[fsr] Direct3D 12 activation failed: %s; continuing without upscaling\n",error.c_str());
            g.flush_wait();temporal_.reset();
            if(fsr_requested_.version==FsrVersion::Fsr4Int8)fsr4_failed_=true;else if(fsr_requested_.version==FsrVersion::Dlss)dlss_failed_=true;else fsr_failed_=true;
            fsr_requested_.version=FsrVersion::Off;fsr_begin_capture(false);return;
        }
        T.configured=fsr_requested_.version;T.render=render;T.output=output;
        T.history.invalidate();T.previous.clear();T.current.clear();
        std::fprintf(stdout,"[fsr] Direct3D 12 %s: render %ux%u, output %ux%u\n",fsr_version_key(T.configured),render.width,render.height,output.width,output.height);
    }
    T.active=true;T.settings=fsr_requested_;
    // The selected upscaler built now (launch, or the SETTINGS change in a menu), not at a race frame.
    if(std::string e;T.upscaler&&!T.upscaler->prepare(fsr_requested_,e))std::fprintf(stderr,"[fsr] Direct3D 12: upscaler not prepared: %s\n",e.c_str());
    for(auto& entry:T.current)entry.second.uses=0;
    const auto now=std::chrono::steady_clock::now();
    const auto delta=T.last.time_since_epoch().count()?std::chrono::duration<float,std::milli>(now-T.last).count():1000.f/60.f;
    T.last=now;
    FsrFrameInfo info;info.sequence=T.sequence++;info.render=render;info.output=output;info.motion_vectors_valid=true;
    info.camera_near=fsr_camera_[0];info.camera_far=fsr_camera_[1];info.vertical_fov=fsr_camera_[2];
    info.delta_ms=std::max(0.01f,std::min(delta,250.f));info.camera_cut=fsr_cut_||delta>250.f;fsr_cut_=false;
    if(!T.history.prepare(info,T.frame,error))throw std::runtime_error(error);
    fsr_begin_capture(true);
    // A new scene image: black colour, far depth, no motion or reactivity.
    auto* l=g.list();
    for(auto* image:{T.colour.get(),T.motion.get(),T.linear_depth.get(),T.reactive.get()})g.transition(*image,~0u,D3D12_RESOURCE_STATE_RENDER_TARGET);
    g.transition(*T.depth,~0u,D3D12_RESOURCE_STATE_DEPTH_WRITE);
    const float black[4]{0,0,0,1},zero[4]{},far_depth[4]{1,0,0,0};
    l->ClearRenderTargetView(T.rtv[0]->handle(),black,0,nullptr);l->ClearRenderTargetView(T.rtv[1]->handle(),zero,0,nullptr);
    l->ClearRenderTargetView(T.rtv[2]->handle(),far_depth,0,nullptr);l->ClearRenderTargetView(T.rtv[3]->handle(),zero,0,nullptr);
    l->ClearDepthStencilView(T.dsv->handle(),D3D12_CLEAR_FLAG_DEPTH|D3D12_CLEAR_FLAG_STENCIL,1.f,0,0,nullptr);
}
bool D3D12D3D9Device::finish_temporal(){
    if(!temporal_||!temporal_->active)return false;
    auto& T=*temporal_;auto& g=Graphics::get();
    constexpr auto read=D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE|D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
    for(auto* image:{T.colour.get(),T.motion.get(),T.linear_depth.get(),T.reactive.get()})g.transition(*image,~0u,read);
    g.transition(*T.resolved,~0u,D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    const UpscalerInputs inputs{T.colour.get(),T.linear_depth.get(),T.motion.get(),T.reactive.get(),T.resolved.get()};
    std::string error;
    const bool dispatched=T.upscaler->dispatch(T.frame,T.settings,inputs,error);
    g.restore_state();
    if(!dispatched){T.history.invalidate();throw std::runtime_error(error);}
    if(!T.history.commit(T.frame))throw std::runtime_error("upscaler history commit failed");
    for(auto it=T.current.begin();it!=T.current.end();)it=it->second.uses?std::next(it):T.current.erase(it);
    T.previous.swap(T.current);enhancements::fsr_begin_capture(false);
    // The reconstructed scene into the back buffer, whose depth/stencil is cleared for the 2D layer.
    auto* l=g.list();
    if(T.output.width==back_w_&&T.output.height==back_h_){
        g.transition(*T.resolved,~0u,D3D12_RESOURCE_STATE_COPY_SOURCE);g.transition(*back_colour_,~0u,D3D12_RESOURCE_STATE_COPY_DEST);
        l->CopyResource(back_colour_->resource.Get(),T.resolved->resource.Get());
    }else fullscreen(blit_vertex_,blit_pixel_,"blit",*T.resolved,back_rtv_->handle(),*back_colour_,0,back_w_,back_h_,true);
    g.transition(*back_depth_,~0u,D3D12_RESOURCE_STATE_DEPTH_WRITE);
    l->ClearDepthStencilView(back_dsv_->handle(),D3D12_CLEAR_FLAG_DEPTH|D3D12_CLEAR_FLAG_STENCIL,1.f,0,0,nullptr);
    ++temporal_frames;return true;
}
