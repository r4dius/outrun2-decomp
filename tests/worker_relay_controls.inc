// Actual async405890 -> actual D3D9Relay scheduler -> common typed Endpoint.
// TEST ONLY. Extra preflight drains serialize the software oracle's raw handle
// pins; this does not qualify production resource concurrency or performance.
namespace worker_relay_control {
namespace n=native_pass_api;
namespace a=native_course_api;
using Relay=outrun::render::D3D9Relay;
#include "worker_relay_reference_image.inc"
struct Trace {
    struct Event {unsigned code{};std::thread::id thread;};
    std::mutex mutex;std::condition_variable changed;
    std::array<Event,64> events{};unsigned count{};
    bool gate_entered{},open{},main_attempted{},native_published{},expired{},need_native{};
    std::thread::id traversal,renderer,downstream_gate;
    void add(unsigned code)noexcept{std::lock_guard<std::mutex> lock(mutex);
        if(count==events.size())std::terminate();events[count++]={code,std::this_thread::get_id()};changed.notify_all();}
    static void block(void* value){auto& self=*static_cast<Trace*>(value);
        std::unique_lock<std::mutex> lock(self.mutex);self.downstream_gate=std::this_thread::get_id();self.gate_entered=true;self.changed.notify_all();
        self.changed.wait(lock,[&]{return self.open;});}
    // This marks the caller BEFORE the operation, not actual callee entry.
    // The resulting event order does not prove deterministic blocking.
    void attempt(){std::lock_guard<std::mutex> lock(mutex);main_attempted=true;changed.notify_all();}
    void published(){std::lock_guard<std::mutex> lock(mutex);native_published=true;changed.notify_all();}
    void release()noexcept{std::lock_guard<std::mutex> lock(mutex);open=true;changed.notify_all();}
    void supervise(){std::unique_lock<std::mutex> lock(mutex);
        // Bounded failure escape, NOT a timing assertion. Order uses events.
        if(!changed.wait_for(lock,std::chrono::seconds(10),[&]{return gate_entered&&main_attempted&&(!need_native||native_published);}))expired=true;
        open=true;changed.notify_all();}
    unsigned first(unsigned code)const{for(unsigned k=0;k<count;++k)if(events[k].code==code)return k;return ~0u;}
};
class Backend:public PcPassReferenceBackend<PassQueueDevice> {
    using Base=PcPassReferenceBackend<PassQueueDevice>;
    RawCompatibilityImage compatibility_;
public:
    n::Scheduler scheduler;Trace* trace{};bool delay{},delayed{},fail_after_first_geometry{},fail_before_backend_emit{};
    unsigned submitted{},fixture_pin_drains{},geometry_callbacks{};
    std::array<char,192> drain_error{};
    static constexpr const char* Failure="controlled async native renderer failure after geometry";
    static constexpr const char* BeforeEmitFailure="wrapper-injected async native failure before backend emit";
    Backend(PassQueueDevice& device,PcFlushContext& context):Base(device,context),compatibility_(device){}
    void restore_compatibility()noexcept{compatibility_.restore();}
    bool compatibility_active()const noexcept{return compatibility_.active();}
    unsigned compatibility_captures()const noexcept{return compatibility_.captures;}
    unsigned compatibility_restores()const noexcept{return compatibility_.restores;}
    bool install_scheduler(n::Scheduler value)noexcept{
        if(!value.valid()||!value.can_prepare)return false;
        if(scheduler.valid())return scheduler.ctx==value.ctx&&scheduler.submit==value.submit&&
            scheduler.drain==value.drain&&scheduler.can_prepare==value.can_prepare;
        scheduler=value;return true;
    }
    a::Refusal retain_pass(const PcNativePassJournal& journal,
            const std::vector<std::shared_ptr<const PcNativePassOwnerRecord>>& records,
            std::shared_ptr<const ResourceScope> prior,Lease& lease,
            std::shared_ptr<const ResourceScope>& resources,
            std::shared_ptr<const std::vector<PcPassPublishedProgram>>& catalog){
        // Existing direct reference pins call raw software AddRef/Release.
        // Serialize them explicitly; never pretend install_scheduler alone
        // made that fixture backend safe for concurrent Device access.
        drain();++fixture_pin_drains;
        return Base::retain_pass(journal,records,std::move(prior),lease,resources,catalog);
    }
    bool submit(void(*execute)(void*),void* payload)noexcept{
        if(!scheduler.valid())return false;
        if(!render_worker_thread())std::terminate();
        if(delay&&!delayed){delayed=true;if(!scheduler.submit(scheduler.ctx,&Trace::block,trace))return false;}
        const bool accepted=scheduler.submit(scheduler.ctx,execute,payload);
        if(accepted){++submitted;if(trace)trace->published();}return accepted;
    }
    void drain(){try{if(scheduler.valid())scheduler.drain(scheduler.ctx);else Base::drain();}
        catch(const std::exception& error){std::snprintf(drain_error.data(),drain_error.size(),"%s",error.what());throw;}}
    void enter(Lease& lease,const n::Begin& begin)noexcept{
        if(trace){trace->renderer=std::this_thread::get_id();trace->add(20u);}
        // Capture the image at THIS renderer command position. Reading the
        // producer Relay mirror here would race traversal and see future work.
        compatibility_.capture();Base::enter(lease,begin);
    }
    void emit(Lease& lease,const PcNativePassDrawView& draw){
        try{
            Base::emit(lease,draw);
            if(draw.emit_geometry){++geometry_callbacks;if(trace&&geometry_callbacks==1u)trace->add(21u);
                if(fail_after_first_geometry)throw std::runtime_error(Failure);}
        }catch(...){compatibility_.restore();throw;}
    }
    void leave(Lease& lease)noexcept{
        Base::leave(lease);compatibility_.restore();if(trace)trace->add(22u);
    }
};
// TEST ONLY outer callback isolation. Call the actual common implementation;
// on any exception restore on THIS renderer before propagating the same error.
// This does not add an error handler or a fallback to production code.
class Endpoint:public PcNativePassEndpoint<Backend> {
    using Base=PcNativePassEndpoint<Backend>;
    Backend& backend_;
public:
    explicit Endpoint(Backend& backend):Base(backend),backend_(backend){}
    void enter(Prepared& plan,const n::Begin& begin){
        try{Base::enter(plan,begin);}catch(...){backend_.restore_compatibility();throw;}
    }
    void emit(Prepared& plan,const PcNativePassJournal& journal,unsigned index){
        try{
            if(backend_.fail_before_backend_emit){
                if(backend_.trace)backend_.trace->add(23u);
                // A wrapper-injected boundary failure, not an observed or
                // simulated throw from the common material evaluator body.
                throw std::runtime_error(Backend::BeforeEmitFailure);
            }
            Base::emit(plan,journal,index);
        }catch(...){backend_.restore_compatibility();throw;}
    }
    void leave(Prepared& plan){
        try{Base::leave(plan);}catch(...){backend_.restore_compatibility();throw;}
    }
};
struct Stack {
    using Endpoint=worker_relay_control::Endpoint;
    using Coordinator=outrun::render::NativePassTransport<Endpoint>;
    Backend backend;Endpoint endpoint;Coordinator transport;
    struct Discovery:a::Transport {
        Coordinator& transport;explicit Discovery(Coordinator& value):transport(value){}
        n::PassTransport* native_pass_transport()noexcept override{return &transport;}
        a::Refusal register_owner(std::shared_ptr<const PcNativeCourseBank>,const std::vector<a::MaterialProgram>&,a::Registration&)override{return a::Refusal::UnsupportedProgram;}
        a::Refusal reserve(a::Owner,const a::Context&,unsigned,a::Ticket&)noexcept override{return a::Refusal::UnsupportedPass;}
        bool commit(a::Ticket,const a::Instance*,unsigned)noexcept override{return false;}
        void cancel(a::Ticket)noexcept override{}
        void retire(a::Owner)override{}
    } discovery;
    Stack(PassQueueDevice& device,PcFlushContext& context):backend(device,context),endpoint(backend),transport(endpoint),discovery(transport){}
};
struct FrameProbeStop {};
void setup(PcSceneRenderer& scene,RenderWorkerDevice& wrapped,Relay& relay,const QueueInput& input){
    auto& context=scene.flush_context();auto& globals=scene.globals();context.queue_tag=input.tag;
    driving::PcMatrix16 view,projection;std::memcpy(view.data(),input.camera.data(),64u);std::memcpy(projection.data(),input.camera.data()+16u,64u);
    render_set_matrix_410f90(context,view,0u);render_set_matrix_410f90(context,projection,1u);
    std::memcpy(&globals.pass(0u),input.passes.data(),24u);std::memcpy(&globals.pass(1u),input.passes.data()+6u,24u);
    wrapped.set_render_state(d3d9::RS_ZENABLE,input.states[0u]);wrapped.set_render_state(d3d9::RS_ZFUNC,input.states[2u]);
    wrapped.set_render_state(d3d9::RS_CULLMODE,input.states[7u]);render_worker_fence();relay.drain();
}
void frame_authorization(PcSceneRenderer& scene,Relay& relay,driving::PcEventControlState& events){
    auto& context=scene.flush_context();auto& globals=scene.globals();
    const auto saved=context.native_pass_traversal_frame;const auto old_callback=scene.layer_callback;
    const bool safe=context.material_programs_safe;
    struct Restore {PcSceneRenderer& scene;PcFlushContext& context;PcNativePassTraversalFrame frame;
        std::function<unsigned(unsigned)> callback;bool safe;
        ~Restore(){scene.layer_callback=std::move(callback);context.material_programs_safe=safe;context.native_pass_traversal_frame=frame;}
    } restore{scene,context,saved,old_callback,safe};
    context.native_pass_traversal_frame={};
    for(unsigned trial=0;trial<5u;++trial){bool observed=false;
        const bool photo=trial==3u;const unsigned mode=trial==1u?18u:trial==2u?13u:16u;
        context.material_programs_safe=trial==4u?false:safe;
        scene.layer_callback=[&](unsigned)->unsigned{
            observed=true;const bool permitted=context.native_pass_traversal_frame.authorizes(&globals);
            check(permitted==(pc_native_pass_traversal_enabled()&&trial<2u),"Actual run_frame authorization domain changed");
            if(permitted){const auto& options=context.native_pass_traversal_frame.options;
                const auto expected=pc_native_pass_capture_traversal_options();
                check(options.glow==expected.glow&&options.xbox_lighting==expected.xbox_lighting&&
                    options.course_geometry_fixes==expected.course_geometry_fixes&&options.anisotropy==expected.anisotropy&&
                    options.legacy_arcade_bytes==expected.legacy_arcade_bytes,"Actual frame copied wrong native options");}
            // Structural observation after REAL issuance/preparation, before
            // starting the display graph. Never substitute this for rendering.
            throw FrameProbeStop{};
        };
        try{if(photo)scene.render_photo_pass(events,mode);else scene.render_frame(events,mode);}
        catch(const FrameProbeStop&){}
        render_worker_fence();relay.drain();
        check(observed,"Actual run_frame did not reach the structural authorization probe");
        check(!context.native_pass_traversal_frame.serial,"Frame exception leaked main authorization");
        std::printf("ASYNC_FRAME_AUTH trial=%u mode=%u photo=%u provider_safe=%u real_run_frame=1 graph_started=0 enabled=%u\n",
            trial,mode,unsigned(photo),unsigned(context.material_programs_safe),unsigned(pc_native_pass_traversal_enabled()));
    }
}

// Diagnostic only: compare both raw software state and the producer mirror
// after the EXISTING traversal fence + downstream drain. Do not introduce a
// drain here: that could hide the ordering defect this control is diagnosing.
void terminal_cpu_diagnostic(const Cpu& expected,const Cpu& actual){
    unsigned count=0u;
    const auto word=[&](const char* kind,std::size_t slot,std::size_t key,unsigned e,unsigned a){
        if(e==a)return;++count;
        std::fprintf(stderr,"RELAY_CPU_DIFF kind=%s slot=%zu key=%zu expected=%08x actual=%08x\n",kind,slot,key,e,a);
    };
    check(expected.words.size()==actual.words.size(),"Diagnostic CPU range count changed");
    for(std::size_t r=0;r<expected.words.size();++r){
        check(expected.words[r].size()==actual.words[r].size(),"Diagnostic CPU range length changed");
        for(std::size_t w=0;w<expected.words[r].size();++w)word("range",r,w,expected.words[r][w],actual.words[r][w]);
    }
    for(unsigned k=0;k<4u;++k)word("stack",0,k,render_state::bits(expected.stack[k]),render_state::bits(actual.stack[k]));
    word("cube",0,0,unsigned(expected.cube),unsigned(actual.cube));word("combiner",0,0,unsigned(expected.combiner),unsigned(actual.combiner));
    for(unsigned k=0;k<6u;++k){word("saved_cube_sampler",0,k,expected.saved[k],actual.saved[k]);word("auxiliary",0,k,expected.auxiliary[k],actual.auxiliary[k]);}
    std::fprintf(stderr,"RELAY_CPU_DIFF_TOTAL raw_words=%u semantic_check_separate=1\n",count);
    pass_queue_pixel_state_diagnostic(expected,"relay_expected");pass_queue_pixel_state_diagnostic(actual,"relay_actual");
}
void typed_terminal_diagnostic(Stack& stack){
    Stack::Endpoint::Prepared probe;n::Terminal t;stack.endpoint.terminal(probe,t);
    const auto& m=t.material;const auto& h=t.history;const auto& w=t.handover;
    std::fprintf(stderr,"RELAY_TYPED_TERMINAL mode=%u logical_ps=%u bound_ps=%u program_namespace=%llu program_slot=%u program_generation=%u program_index=%u source_stage_mask=%08x transform_mask=%08x bump_mask=%08x restore_light=%u valid=%u\n",
        m.pixel_mode,m.logical_shader,m.bound_shader,(unsigned long long)m.prepared_program.owner.device_namespace,m.prepared_program.owner.slot,
        m.prepared_program.owner.generation,m.prepared_program.index,m.source_stage_write_mask,m.transform_write_mask,m.bump_write_mask,unsigned(m.restore_light_range),unsigned(m.valid));
    std::fprintf(stderr,"RELAY_TYPED_HISTORY flags=%08x colour_index=%u colour_object=%u colour_source=%llu diffuse_alpha=%08x saved_texture3=%u saved_address3=%u saved_fog=%u combiner_style=%u specular_request=%u specular_variant=%u exposure=%u pixel_dirty=%u applied=%u alpha_mode4=%u\n",
        h.material_flags,h.colour_index,h.colour_object,(unsigned long long)h.colour_source_key,h.diffuse_alpha_override,h.saved_texture3,h.saved_address3,h.saved_fog_enable,
        h.combiner_style,h.specular_request,h.specular_variant,h.exposure,h.pixel_dirty,h.applied_pixel_mode,t.pass_alpha_mode4);
    std::fprintf(stderr,"RELAY_TYPED_WRITES colour=%u ambient=%u light=%u half_light=%u reflection=%u pixel_colour=%08x alpha=%u colour_write=%08x alpha_ref=%08x texture_matrix=%08x bump=%08x rebuilt=%u\n",
        unsigned(w.colour_written),unsigned(w.ambient_written),unsigned(w.light_written),unsigned(w.half_light),unsigned(w.reflection_written),w.pixel_colour_mask,
        unsigned(w.alpha_written),w.colour_write,w.alpha_reference,w.source.texture_matrix_mask,w.source.bump_mask,unsigned(w.block.rebuilt));
    std::fprintf(stderr,"RELAY_TYPED_GEOMETRY vs=%u declaration=%u indices=%u vb0=%u stride0=%u vb1=%u stride1=%u\n",
        t.geometry.vertex_shader,t.geometry.declaration,t.geometry.indices,t.geometry.streams[0],t.geometry.strides[0],t.geometry.streams[1],t.geometry.strides[1]);
    for(unsigned k=0;k<4u;++k)std::fprintf(stderr,"RELAY_TYPED_TEXTURE stage=%u handle=%u key=%08x layer_flags=%08x\n",k,h.texture_handles[k],h.texture_keys[k],h.layer_flags[k]);
}

void run(const char* root,const char* queue_path,const char* arcade,bool converted,unsigned mode,PcPassClosureLimits limits){
    check(!render_worker_running(),"Relay fixture inherited traversal ownership");
    g_native_scene_submission=false;
    // Scene retains events_ after run_frame; keep its real owner alive until
    // after Scene teardown, including every structural-probe exception.
    auto frame_events=std::make_unique<driving::PcEventControlState>();
    PassQueueDevice device;
    auto relay=std::make_unique<Relay>(device);RenderWorkerDevice wrapped(*relay);
    auto scene=std::make_unique<PcSceneRenderer>(wrapped);
    auto stack=std::make_unique<Stack>(device,scene->flush_context());device.transport=&stack->discovery;
    struct Cleanup {PassQueueDevice& device;std::unique_ptr<PcSceneRenderer>& scene;std::unique_ptr<Stack>& stack;
        std::unique_ptr<Relay>& relay;
        ~Cleanup(){try{if(render_worker_running())render_worker_stop();if(stack)stack->transport.detach();
            if(scene){scene->globals().native_pass_scratch.reset();scene.reset();}device.transport=nullptr;relay.reset();}
            catch(...){std::terminate();}}
    } cleanup{device,scene,stack,relay};
    auto& context=scene->flush_context();auto& globals=scene->globals();device.globals=&globals;
    relay->enqueue([]{driving::pc_d3dx_select_cpu_profile(driving::PcD3dxCpuProfile::ReferenceSse);});relay->drain();
    std::vector<QueueInput> inputs_owned;
    g_native_scene_submission=false;
    if(converted)pass_queue_add_converted(*scene,inputs_owned,root,arcade);
    else{pass_queue_load_corpus(*scene,root);inputs_owned=inputs(queue_path,0u);}
    check(!inputs_owned.empty(),"Relay async corpus empty");
    const auto input=*std::max_element(inputs_owned.begin(),inputs_owned.end(),[](const auto& x,const auto& y){return x.queue.count<y.queue.count;});
    context.colour_alt=[](unsigned,unsigned,unsigned,unsigned& out){out=PcSceneNone;return false;};
    globals.w(0x740c9cu)=1u;auto& transform=globals.transform();transform.light_enabled[0]=1u;transform.light[0].type=3u;
    transform.light[0].direction[0]=render_state::bits(-.5416927f);transform.light[0].direction[1]=render_state::bits(-.6427743f);
    transform.light[0].direction[2]=render_state::bits(.5416736f);
    globals.animation_values={.125f,1.375f,2.625f,3.875f};for(unsigned k=0;k<4u;++k)globals.animation().table[16u+2u*k]={0u,1u,k};
    relay->drain();
    render_worker_start();
    render_worker_submit([]{driving::pc_d3dx_select_cpu_profile(driving::PcD3dxCpuProfile::ReferenceSse);});
    render_worker_fence();
    // Match the retained V1 corpus's original-source program warmup, but through
    // the actual async/Relay route. No native acceptance is inherited from it.
    g_native_scene_submission=false;
    for(const auto& warm_input:inputs_owned){setup(*scene,wrapped,*relay,warm_input);auto warm=warm_input.queue;
        render_queue_flush_405890_async(context,warm,warm_input.order);render_worker_fence();relay->drain();}
    g_native_scene_submission=true;
    if(mode==0u)frame_authorization(*scene,*relay,*frame_events);
    setup(*scene,wrapped,*relay,input);
    g_native_scene_submission=false;auto warm=input.queue;
    render_queue_flush_405890_async(context,warm,input.order);render_worker_fence();relay->drain();
    g_native_scene_submission=true;
    const bool enabled=pc_native_pass_traversal_enabled();
    context.native_pass_traversal_frame={&globals,context.shader_cache,77u,context.material_programs_safe,context.surface_buffers_safe,
        pc_native_pass_capture_traversal_options()};
    if(enabled){
        globals.native_pass_scratch=std::make_shared<PcNativePassProducer>();globals.native_pass_scratch->closure_limits(limits);
        scene->prepare_native_pass_resources();
        check(globals.native_pass_scratch&&globals.native_pass_scratch->closure_report().status==PcPassClosureStatus::Complete,
            "Actual Relay async fixture has no complete cold source catalog");
        check(stack->backend.scheduler.ctx==relay.get(),"Traversal bridge installed another scheduler/coordinator");
    }
    const auto authorization=context.native_pass_traversal_frame;
    const auto saved_cpu=cpu(globals);PcSurfaceDeviceSnapshot saved_device;saved_device.capture(*relay);
    g_native_scene_submission=false;context.native_pass_traversal_frame={};
    device.recording=true;device.cpu_per_draw=false;device.draws.clear();
    auto reference=input.queue;render_queue_flush_405890_async(context,reference,input.order);
    render_worker_fence();relay->drain();device.recording=false;
    const auto expected_cpu=cpu(globals);PcSurfaceDeviceSnapshot expected_device;expected_device.capture(device);
    PcSurfaceDeviceSnapshot expected_mirror;expected_mirror.capture(*relay);
    auto expected=std::move(device.draws);check(!expected.empty(),"Actual Relay original source queue emitted no geometry");
    const auto original_draw_count=expected.size();
    if(!converted&&mode==0u)compatibility_image_controls(device,expected.front());
    pass_queue_restore_cpu(globals,saved_cpu);saved_device.apply(*relay);relay->drain();
    context.native_pass_traversal_frame=authorization;g_native_scene_submission=true;
    Trace trace;trace.need_native=enabled;stack->backend.trace=&trace;stack->backend.delay=enabled;
    stack->backend.fail_after_first_geometry=enabled&&mode==3u;
    stack->backend.fail_before_backend_emit=enabled&&mode==5u;
    if(!enabled)relay->enqueue_raw(&Trace::block,&trace); // Original callback ordering control.
    const auto main_thread=std::this_thread::get_id();
    render_worker_submit([&]{trace.traversal=std::this_thread::get_id();trace.add(10u);});
    device.draws.clear();device.recording=true;
    auto actual=input.queue;render_queue_flush_405890_async(context,actual,input.order);
    render_worker_submit([&]{check(pc_native_pass_traversal_options_current==nullptr,
        "Actual async exit/failure leaked captured native options into the next command");trace.add(40u);});
    actual.entries.clear();actual.matrices.clear();context.native_pass_traversal_frame={};
    std::thread supervisor([&]{trace.supervise();});
    struct Join {Trace& trace;std::thread& thread;~Join(){trace.release();if(thread.joinable())thread.join();}} join{trace,supervisor};
    trace.attempt();bool error=false;
    try{
        if(mode==1u){
            const auto& entry=source_entry(input.queue.entries.front());
            const unsigned object=(entry.object-0x18u)/sizeof(pmt_records::PmtObject);
            (void)scene->object_mesh_flags_406730((entry.resource<<16u)|object,~0u,0u);
            trace.add(50u); // Assert observed return order; no callee-entry probe.
        }else if(mode==2u){scene.reset();trace.add(60u);}
        else if(mode==4u){
            if(enabled){pc_native_pass_traversal_source_fence();
                check(bool(globals.native_pass_scratch),"Pending mutation lost its shared Producer");
                globals.native_pass_scratch->preparation_pending();}
            else render_worker_fence(); // The optional helper is deliberately Off.
            trace.add(55u);
        }
        else render_worker_fence();
    }catch(const std::exception&){error=true;}
    if(supervisor.joinable())supervisor.join();
    // Always settle both owners before reading recorder/counters.
    try{render_worker_fence();relay->drain();}catch(const std::exception&){error=true;}
    device.recording=false;
    check(!trace.expired,"Delayed async callback missed publication/order or watchdog escaped");
    check(trace.first(10u)!=~0u&&trace.first(40u)!=~0u,"Actual async traversal command did not complete");
    check(trace.downstream_gate!=main_thread&&trace.downstream_gate!=trace.traversal&&trace.downstream_gate!=std::thread::id{},
        "Delay marker did not execute on a distinct actual device Relay renderer thread");
    if(enabled){
        check(stack->backend.submitted&&trace.native_published,"Delay control had no accepted native job");
        check(trace.renderer!=main_thread&&trace.renderer!=trace.traversal&&trace.renderer!=std::thread::id{},
            "Native callback bypassed the distinct actual Relay renderer thread");
        if(mode==5u)check(trace.first(20u)<trace.first(23u)&&trace.first(23u)<trace.first(40u)&&trace.first(21u)==~0u,
            "Wrapper-injected pre-emit failure did not preserve actual callback order");
        else check(trace.first(20u)<trace.first(21u)&&trace.first(21u)<trace.first(40u),"Native/traversal callback order changed");
    }else check(!stack->backend.submitted,"FlagOff unexpectedly accepted native work");
    if(enabled&&(mode==3u||mode==5u)){
        const unsigned expected_draws=mode==5u?0u:1u;
        check(error&&device.draws.size()==expected_draws&&stack->backend.stats.gpu_draws==expected_draws&&stack->backend.stats.enters==1u,
            "Post-acceptance renderer failure replayed or executed unexpected geometry");
        check(stack->backend.stats.leaves==0u,"Failed renderer callback published a normal leave");
        const auto retained=stack->transport.execution_error();check(bool(retained),"Coordinator lost accepted original failure");
        const auto failure=mode==5u?Backend::BeforeEmitFailure:Backend::Failure;
        bool exact=false;try{std::rethrow_exception(retained);}catch(const std::exception& value){exact=std::strcmp(value.what(),failure)==0;}
        check(exact&&std::strcmp(stack->backend.drain_error.data(),failure)==0,"Relay/traversal failure lost original callback text");
        expected.resize(expected_draws);pass_queue_same_gpu_draws(device,expected,device.draws);
        check(!stack->backend.compatibility_active()&&stack->backend.compatibility_captures()==1u&&stack->backend.compatibility_restores()==1u,
            "Accepted callback failure did not restore compatibility before teardown");
        stack->transport.detach();globals.native_pass_scratch.reset();
    }else{
        check(!error,"Delayed actual Relay async queue failed");pass_queue_same_gpu_draws(device,expected,device.draws);
        if(scene){const auto actual_cpu=cpu(globals);(void)same_cpu_semantics(device,globals,actual_cpu,expected_cpu);
            PcSurfaceDeviceSnapshot actual_device;actual_device.capture(device);
            PcSurfaceDeviceSnapshot actual_mirror;actual_mirror.capture(*relay);
            if(!same(actual_device,expected_device)){
                std::fprintf(stderr,"RELAY_TERMINAL_DIAGNOSTIC corpus=%s mode=%u enabled=%u lifecycle=after_existing_traversal_fence_and_relay_drain extra_drains=0\n",converted?"converted":"captured-PC",mode,unsigned(enabled));
                pass_queue_gpu_state_diff(expected_device,actual_device,~std::size_t{0},"relay_raw_terminal",~0u);
                pass_queue_gpu_state_diff(expected_mirror,actual_mirror,~std::size_t{0},"relay_mirror_terminal",~0u);
                pass_queue_gpu_state_diff(expected_mirror,expected_device,~std::size_t{0},"relay_original_mirror_to_raw",~0u);
                pass_queue_gpu_state_diff(actual_mirror,actual_device,~std::size_t{0},"relay_native_mirror_to_raw",~0u);
                terminal_cpu_diagnostic(expected_cpu,actual_cpu);if(enabled)typed_terminal_diagnostic(*stack);
            }
            if(expected_device.material.shader!=actual_device.material.shader&&
               pass_queue_same_pixel_identity(device,expected_device.material.shader,actual_device.material.shader,"relay_async_cleanup_ps",~std::size_t{0}))
                actual_device.material.shader=expected_device.material.shader;
            check(same(actual_device,expected_device),"Actual Relay async terminal state changed");}
    }
    // This is an ADDITIONAL strict invariant, not a replacement for the source
    // per-DIP, CPU or terminal comparisons above. All real work is already drained.
    PcSurfaceDeviceSnapshot final_raw,final_mirror;final_raw.capture(device);final_mirror.capture(*relay);
    if(!same(final_mirror,final_raw))pass_queue_gpu_state_diff(final_mirror,final_raw,~std::size_t{0},"relay_final_mirror_to_raw",~0u);
    check(same(final_mirror,final_raw),"Actual Relay completed raw compatibility image differs from its producer mirror");
    check(!stack->backend.compatibility_active()&&stack->backend.compatibility_captures()==stack->backend.compatibility_restores()&&
        stack->backend.compatibility_captures()==stack->backend.stats.enters,"Software native callback compatibility image was not restored exactly once");
    if(mode==1u)check(trace.first(40u)<trace.first(50u),"Actual source hook returned before pending traversal finished");
    if(mode==2u)check(trace.first(40u)<trace.first(60u),"Scene teardown returned before pending traversal finished");
    if(mode==4u)check(trace.first(40u)<trace.first(55u),"Source fence/pending bool write preceded pending traversal completion");
    stack->backend.trace=nullptr;
    render_worker_stop();
    std::printf("ASYNC_ACTUAL_RELAY corpus=%s mode=%u enabled=%u accepted_jobs=%u original_draws=%zu actual_draws=%zu distinct_renderer=1 source_queue_actual=1 fixture_pin_drains=%u post_accept_failure=%u wrapper_injected_before_emit=%u mutation_marker_before_call=1 deterministic_blocking_proof=0 physical_gpu=0 timing=0\n",
        converted?"converted":"captured-PC",mode,unsigned(enabled),stack->backend.submitted,original_draw_count,device.draws.size(),
        stack->backend.fixture_pin_drains,unsigned(enabled&&(mode==3u||mode==5u)),unsigned(enabled&&mode==5u));
}
}
