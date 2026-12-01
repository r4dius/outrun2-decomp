// TEST ONLY. The software native oracle temporarily uses compatibility arrays
// to capture exact DIPs. A production native backend changes hardware bindings
// without changing those arrays. Isolate the oracle at the actual renderer
// callback boundary, not by masking final fields or changing Relay setters.
class RawCompatibilityImage {
    PassQueueDevice& device_;
    PcSurfaceDeviceSnapshot before_;
    static constexpr std::size_t Capacity=
        std::tuple_size<decltype(before_.material.textures)>::value+
        std::tuple_size<decltype(before_.streams)>::value+4u;
    std::array<unsigned,Capacity> pins_{};
    unsigned count_{},dirty_lo_{},dirty_hi_{};
    bool active_{};
    void pin(unsigned handle)noexcept{
        if(!handle)return;
        if(count_==pins_.size()||!device_.pass_live_handle(handle))std::terminate();
        // Per-binding pins intentionally retain duplicate slots separately.
        device_.add_ref(handle);pins_[count_++]=handle;
    }
public:
    unsigned captures{},restores{};
    explicit RawCompatibilityImage(PassQueueDevice& device):device_(device){}
    RawCompatibilityImage(const RawCompatibilityImage&)=delete;
    RawCompatibilityImage& operator=(const RawCompatibilityImage&)=delete;
    ~RawCompatibilityImage(){restore();}
    bool active()const noexcept{return active_;}
    void capture()noexcept{
        if(active_||count_)std::terminate();
        before_.capture(device_);dirty_lo_=device_.vs_dirty_lo;dirty_hi_=device_.vs_dirty_hi;
        for(auto handle:before_.material.textures)pin(handle);
        pin(before_.vertex_shader);pin(before_.material.shader);pin(before_.declaration);pin(before_.indices);
        for(const auto& stream:before_.streams)pin(stream.buffer);
        active_=true;++captures;
    }
    void restore()noexcept{
        if(!active_)return;
        // Apply the COMPLETE captured image using real resource setters. Pins
        // keep even the last old binding's resource alive until it is rebound.
        before_.apply(device_);
        device_.vs_dirty_lo=dirty_lo_;device_.vs_dirty_hi=dirty_hi_;
        active_=false;++restores;
        while(count_)device_.release(pins_[--count_]);
    }
};

void compatibility_image_controls(PassQueueDevice& device,const Draw& source){
    // Called only after BOTH real queues have drained. No Relay or source CPU
    // state is changed. The outer guard returns the raw image byte-exactly.
    RawCompatibilityImage outer(device);outer.capture();
    const auto objects=device.live_objects();
    for(bool exceptional:{false,true}){
        const PcVertexElement declaration[]{{0u,0u,2u,0u,0u,0u},{0xffu,0u,17u,0u,0u,0u}};
        check(!source.vertex_program.empty()&&!source.pixel_program.empty(),"Isolation control lacks owned shader tokens");
        const std::array<unsigned,6> handles{{device.create_texture(1u,1u,1u,0u,21u,0u),
            device.create_vertex_buffer(256u,0u,0u,0u),device.create_index_buffer(16u,0u,0x65u,0u),
            device.create_vertex_declaration(declaration),device.create_vertex_shader(source.vertex_program.data()),
            device.create_pixel_shader(source.pixel_program.data())}};
        for(auto h:handles)check(h&&device.pass_live_handle(h),"Isolation control failed to create owned resource");
        for(unsigned s=0;s<device.textures.size();++s)device.set_texture(s,handles[0]);
        for(unsigned s=0;s<device.streams.size();++s)device.set_stream_source(s,handles[1],s*4u,20u+s*4u);
        device.set_indices(handles[2]);device.set_vertex_declaration(handles[3]);device.set_vertex_shader(handles[4]);device.set_pixel_shader(handles[5]);
        // Creation references are relinquished: only old device bindings own
        // these resources before capture. This detects omitted old-state pins.
        for(auto h:handles)device.release(h);
        for(unsigned k=0;k<device.render.size();++k)device.render[k]=0x12340000u+k;
        for(unsigned s=0;s<device.sampler.size();++s)for(unsigned k=0;k<device.sampler[s].size();++k)device.sampler[s][k]=0x23450000u+s*256u+k;
        for(unsigned s=0;s<device.stage.size();++s)for(unsigned k=0;k<device.stage[s].size();++k)device.stage[s][k]=0x34560000u+s*256u+k;
        for(unsigned r=0;r<device.vs_constants.size();++r)for(unsigned k=0;k<4u;++k)device.vs_constants[r][k]=render_state::f32(0x45670000u+r*4u+k);
        for(unsigned r=0;r<device.ps_constants.size();++r)for(unsigned k=0;k<4u;++k)device.ps_constants[r][k]=render_state::f32(0x56780000u+r*4u+k);
        device.vs_constants[0][0]=render_state::f32(0x80000000u);device.ps_constants[0][0]=render_state::f32(0x7fc01234u);
        device.vs_dirty_lo=11u;device.vs_dirty_hi=17u;
        PcSurfaceDeviceSnapshot expected;expected.capture(device);
        bool caught=false;
        try{
            RawCompatibilityImage guard(device);guard.capture();
            for(unsigned s=0;s<device.textures.size();++s)device.set_texture(s,0u);
            for(unsigned s=0;s<device.streams.size();++s)device.set_stream_source(s,0u,0u,0u);
            device.set_indices(0u);device.set_vertex_declaration(0u);device.set_vertex_shader(0u);device.set_pixel_shader(0u);
            for(auto h:handles)check(device.pass_live_handle(h),"Captured old last-reference resource died before restore");
            check(device.pass_handle_refs(handles[0])==device.textures.size()&&device.pass_handle_refs(handles[1])==device.streams.size(),
                "Duplicate binding pins did not retain exact ownership");
            device.render.fill(0u);for(auto& s:device.sampler)s.fill(0u);for(auto& s:device.stage)s.fill(0u);
            for(auto& r:device.vs_constants)r.fill(0.f);for(auto& r:device.ps_constants)r.fill(0.f);
            device.vs_dirty_lo=0u;device.vs_dirty_hi=256u;
            if(exceptional)throw std::runtime_error("controlled compatibility isolation unwind");
            guard.restore();check(!guard.active()&&guard.captures==1u&&guard.restores==1u,"Normal compatibility guard did not finish exactly once");
        }catch(const std::runtime_error& error){
            if(std::strcmp(error.what(),"controlled compatibility isolation unwind"))throw;caught=true;
        }
        check(caught==exceptional,"Compatibility exception control did not execute its intended path");
        PcSurfaceDeviceSnapshot actual;actual.capture(device);
        check(same(expected,actual)&&device.vs_dirty_lo==11u&&device.vs_dirty_hi==17u,"Complete prior compatibility image was not restored");
        const std::array<unsigned,6> refs{{unsigned(device.textures.size()),unsigned(device.streams.size()),1u,1u,1u,1u}};
        for(unsigned k=0;k<handles.size();++k)check(device.pass_handle_refs(handles[k])==refs[k],"Compatibility guard leaked or consumed an old binding reference");
        for(unsigned s=0;s<device.textures.size();++s)device.set_texture(s,0u);
        for(unsigned s=0;s<device.streams.size();++s)device.set_stream_source(s,0u,0u,0u);
        device.set_indices(0u);device.set_vertex_declaration(0u);device.set_vertex_shader(0u);device.set_pixel_shader(0u);
        for(auto h:handles)check(!device.pass_live_handle(h),"Compatibility isolation retained an unbound resource");
        check(device.live_objects()==objects,"Compatibility isolation changed live object ownership");
    }
    outer.restore();
    std::printf("ASYNC_REFERENCE_IMAGE controls=2 complete_snapshot=1 duplicate_pins=1 last_reference=1 exception_unwind=1 signed_zero_nan=1 comparators_unchanged=1\n");
}
