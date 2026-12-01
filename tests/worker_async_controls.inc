// Included in the PINNED actual V1 queue oracle, after its comparison helpers.
// This executes real render_queue_flush_405890_async and RenderWorkerDevice.
// The reference endpoint is a host typed-state oracle, not a physical GPU proof.
void worker_delayed_option_controls(PcSceneRenderer& scene,PassQueueDevice& device,Stack& stack,
        PcFlushContext& context,const QueueInput& input,const Cpu& before_cpu,
        const PcSurfaceDeviceSnapshot& before_device,const char* corpus){
    render_worker_fence();
    const bool requested=enhancements::xbox_lighting_requested(),models=enhancements::rendering_arcade_models();
    struct RestoreLighting {PcSceneRenderer& scene;bool requested,models;
        ~RestoreLighting(){try{render_worker_fence();enhancements::set_tweak(enhancements::Tweak::XboxLighting,requested);
            enhancements::set_arcade_models_rendering_override(&scene,models);}catch(...){std::terminate();}}
    } restore{scene,requested,models};
    // Requested Xbox lighting is not the source initializer when cabinet
    // models are active. Check the ACTUAL effective getter used by capture.
    enhancements::set_tweak(enhancements::Tweak::XboxLighting,true);
    enhancements::set_arcade_models_rendering_override(&scene,1);
    check(enhancements::xbox_lighting_requested()&&!enhancements::tweak_on(enhancements::Tweak::XboxLighting)&&
        !pc_native_pass_capture_traversal_options().xbox_lighting,"Frame captured requested instead of effective lighting policy");
    enhancements::set_arcade_models_rendering_override(&scene,0);
    const bool enabled=pc_native_pass_traversal_enabled();auto& globals=context.g;
    auto& work=*globals.native_pass_scratch;
    struct Gate {std::mutex mutex;std::condition_variable changed;bool entered{},open{};
        void release()noexcept{std::lock_guard<std::mutex> lock(mutex);open=true;changed.notify_all();}};
    for(bool captured:{true,false})for(bool refusal:{false,true}){
        // Native acceptance consumes the enqueued policy. Original/refused
        // execution deliberately retains its old live-constructor behavior.
        const bool expected_policy=enabled&&!refusal?captured:!captured;
        enhancements::set_tweak(enhancements::Tweak::XboxLighting,expected_policy);
        pass_queue_restore_cpu(globals,before_cpu);before_device.apply(device);
        context.native_pass_traversal_frame={};g_native_scene_submission=false;
        device.draws.clear();device.recording=true;device.cpu_per_draw=false;
        auto original=input.queue;render_queue_flush_405890_async(context,original,input.order,context.matrices);
        render_worker_fence();device.recording=false;
        auto expected=std::move(device.draws);const auto expected_cpu=cpu(globals);
        PcSurfaceDeviceSnapshot expected_device;expected_device.capture(device);
        enhancements::set_tweak(enhancements::Tweak::XboxLighting,captured);
        check(enhancements::tweak_on(enhancements::Tweak::XboxLighting)==captured,"PC fixture did not establish effective capture policy");
        pass_queue_restore_cpu(globals,before_cpu);before_device.apply(device);
        const PcNativePassTraversalFrame frame{&globals,scene.flush_context().shader_cache,91u,
            scene.flush_context().material_programs_safe,scene.flush_context().surface_buffers_safe,
            pc_native_pass_capture_traversal_options()};
        scene.flush_context().native_pass_traversal_frame=frame;g_native_scene_submission=true;
        if(enabled){work.preparation_pending();scene.prepare_native_pass_resources();
            check(work.closure_report().status==PcPassClosureStatus::Complete,"Delayed-option source catalog is incomplete");}
        context.native_pass_traversal_frame=frame;stack.backend.force_prepare_refusal=refusal;
        stack.endpoint.inspect_traversal_seed=enabled;stack.endpoint.expected_traversal_restore=captured;
        const auto checks_before=stack.endpoint.traversal_seed_policy_checks;
        const auto accepted_before=work.counts.accepted_passes;
        Gate gate;struct Open {Gate& gate;~Open(){gate.release();}} open{gate};
        render_worker_submit([&]{std::unique_lock<std::mutex> lock(gate.mutex);gate.entered=true;gate.changed.notify_all();
            gate.changed.wait(lock,[&]{return gate.open;});});
        {std::unique_lock<std::mutex> lock(gate.mutex);
            check(gate.changed.wait_for(lock,std::chrono::seconds(10),[&]{return gate.entered;}),"Option control did not block before async Flush");}
        device.draws.clear();device.recording=true;
        auto candidate=input.queue;render_queue_flush_405890_async(context,candidate,input.order,context.matrices);
        // No worker/native reader can race this mutation: traversal is held
        // BEFORE Flush construction and the inline reference Backend is idle.
        enhancements::set_tweak(enhancements::Tweak::XboxLighting,!captured);
        check(enhancements::tweak_on(enhancements::Tweak::XboxLighting)!=frame.options.xbox_lighting,
            "Delayed-option negative premise did not differ from the capture");
        context.native_pass_traversal_frame={};gate.release();render_worker_fence();
        device.recording=false;stack.backend.force_prepare_refusal=false;stack.endpoint.inspect_traversal_seed=false;
        const auto accepted=(work.counts.accepted_passes[0u]-accepted_before[0u])+(work.counts.accepted_passes[1u]-accepted_before[1u]);
        if(enabled)check(stack.endpoint.traversal_seed_policy_checks>checks_before,"Actual Producer seed was not inspected before material transitions");
        if(enabled&&!refusal)check(accepted>0u,"Captured-policy option case had zero native acceptance");
        else check(!accepted,"Refused/Off policy case accepted native output");
        pass_queue_same_gpu_draws(device,expected,device.draws);(void)same_cpu_semantics(device,globals,cpu(globals),expected_cpu);
        PcSurfaceDeviceSnapshot actual;actual.capture(device);
        if(expected_device.material.shader!=actual.material.shader&&
           pass_queue_same_pixel_identity(device,expected_device.material.shader,actual.material.shader,"delayed_option_cleanup_ps",~std::size_t{0}))
            actual.material.shader=expected_device.material.shader;
        check(same(actual,expected_device),"Captured/live option terminal behavior mixed");
        std::printf("ASYNC_CAPTURED_LIGHT_POLICY corpus=%s captured=%u live=%u enabled=%u refused=%u accepted=%llu seed_checks=%llu before_first_material=1 queued_then_mutated=1 physical_gpu=0 timing=0\n",
            corpus,unsigned(captured),unsigned(!captured),unsigned(enabled),unsigned(refusal),(unsigned long long)accepted,
            (unsigned long long)(stack.endpoint.traversal_seed_policy_checks-checks_before));
    }
    context.native_pass_traversal_frame={};scene.flush_context().native_pass_traversal_frame={};
    stack.endpoint.inspect_traversal_seed=false;stack.backend.force_prepare_refusal=false;
}

void worker_async_controls(PcSceneRenderer& scene,PassQueueDevice& device,Stack& stack,
        QueueInput input,const char* corpus){
    check(RenderWorkerAvailable,"Async qualification requires the real traversal worker");
    check(!render_worker_running(),"Async fixture inherited an unrelated worker");
    auto& source=scene.flush_context();auto& globals=scene.globals();
    pass_queue_setup(scene,device,input);
    const auto saved_cpu=cpu(globals);PcSurfaceDeviceSnapshot saved_device;saved_device.capture(device);
    const auto saved_frame=source.native_pass_traversal_frame;
    RenderWorkerDevice wrapped(device);
    PcFlushContext context{wrapped,globals,source.bank,source.colour_alt,source.queue_tag,source.matrices,source.goal_trace};
    context.material_programs_safe=source.material_programs_safe;
    context.surface_buffers_safe=source.surface_buffers_safe;context.shader_cache=source.shader_cache;
    struct Stop {
        PcFlushContext& source;PcNativePassTraversalFrame frame;
        ~Stop(){try{if(render_worker_running())render_worker_stop();}catch(...){std::terminate();}
            source.native_pass_traversal_frame=frame;}
    } stop{source,saved_frame};
    render_worker_start();
    render_worker_submit([]{check(render_worker_thread(),"Traversal identity missing inside actual command");
        driving::pc_d3dx_select_cpu_profile(driving::PcD3dxCpuProfile::ReferenceSse);
        unsigned inline_calls=0u;render_worker_submit([&]{++inline_calls;});
        check(inline_calls==1u,"Nested traversal submit did not run inline");});
    render_worker_fence();
    check(wrapped.state_mirror()==nullptr&&wrapped.native_course_transport()==nullptr,
        "Ordinary main caller acquired worker-owned mirror/transport");
    const bool enabled=pc_native_pass_traversal_enabled();
    if(enabled){PcNativePassTraversalColdScope cold(true);
        check(wrapped.state_mirror()==device.state_mirror()&&wrapped.native_course_transport()==device.transport,
            "Explicit drained cold owner could not discover the existing endpoint");}
    check(wrapped.native_course_transport()==nullptr,"Cold ownership leaked outside lexical scope");

    // The fixture grants the same named source contract as its controlled Scene.
    // Actual run_frame issuance is separately source-audited and needs full-frame
    // integration coverage; this is NOT a fake replacement for async405890.
    const auto frame=[&]{return PcNativePassTraversalFrame{&globals,source.shader_cache,1u,
        source.material_programs_safe,source.surface_buffers_safe,pc_native_pass_capture_traversal_options()};};
    if(enabled){source.native_pass_traversal_frame=frame();g_native_scene_submission=true;
        scene.prepare_native_pass_resources();
        check(globals.native_pass_scratch&&globals.native_pass_scratch->closure_report().status==PcPassClosureStatus::Complete,
            "Worker fixture has no complete cold catalog");}
    check(bool(globals.native_pass_scratch),"Serial corpus did not retain the producer");
    auto& work=*globals.native_pass_scratch;

    // Source-colour offset is found from the ACTUAL selected owned material.
    PcPmtResources* colour_bank=nullptr;unsigned colour_resource=0u,colour_offset=0u,old_colour=0u;
    for(const auto& words:input.queue.entries){const auto& entry=source_entry(words);auto* bank=source.bank(entry.resource);
        if(!bank)continue;auto selected_entry=entry;selected_entry.pass=0u;
        const auto selected=pc_pass_select_source(*bank,selected_entry,pmt_u32(bank->system,entry.node));
        if(!selected.mesh||selected.mesh->draws[0u].empty())continue;
        const auto material=selected.mesh->draws[0u].front().material;
        const auto index=selected.object->materials[material].material_program.material.colour_index;
        colour_bank=bank;colour_resource=entry.resource;colour_offset=selected.object->header.colours+index*0x48u+0xcu;
        old_colour=pmt_u32(bank->system,colour_offset);break;
    }
    check(colour_bank,"Actual async corpus lacks a source-colour control");

    for(unsigned trial=0;trial<5u;++trial){
        // 0 ordinary; 1 preflight refusal; 2 missing frame authority;
        // 3 deferred cleanup override; 4 already-applied retained raw override.
        const bool deferred=trial==3u,retained=trial==4u;
        PcRenderQueue queue=input.queue;queue.undo.clear();
        if(deferred)queue.undo.push_back({colour_resource|PcRenderQueue::DeferredOverride,colour_offset,render_state::bits(.375f)});
        if(retained)queue.undo.push_back({colour_resource,colour_offset,old_colour});
        const auto run=[&](bool native){
            render_worker_fence();pass_queue_restore_cpu(globals,saved_cpu);saved_device.apply(device);
            colour_bank->view().put32(colour_offset,retained?render_state::bits(.375f):old_colour);
            device.draws.clear();device.recording=true;device.cpu_per_draw=false;
            g_native_scene_submission=native;context.native_pass_traversal_frame=(native&&trial!=2u)?frame():PcNativePassTraversalFrame{};
            stack.backend.force_prepare_refusal=native&&trial==1u;
            auto supplied=queue;
            auto undo=deferred?queue.undo:std::vector<PcRenderQueue::Undo>{};
            render_queue_flush_405890_async(context,supplied,input.order,context.matrices,std::move(undo));
            // Destroy all borrowed queue/frame state before the command joins.
            supplied.entries.clear();supplied.matrices.clear();supplied.undo.clear();context.native_pass_traversal_frame={};
            render_worker_fence();device.recording=false;stack.backend.force_prepare_refusal=false;
            check(pmt_u32(colour_bank->system,colour_offset)==(retained?render_state::bits(.375f):old_colour),
                "Async override cleanup changed retained/raw ownership");
        };
        run(false);auto expected=std::move(device.draws);const auto expected_cpu=cpu(globals);
        PcSurfaceDeviceSnapshot expected_device;expected_device.capture(device);
        const auto before=work.counts.accepted_passes;run(true);
        const auto accepted=(work.counts.accepted_passes[0u]-before[0u])+(work.counts.accepted_passes[1u]-before[1u]);
        const auto actual_cpu=cpu(globals);PcSurfaceDeviceSnapshot actual_device;actual_device.capture(device);
        pass_queue_same_gpu_draws(device,expected,device.draws);(void)same_cpu_semantics(device,globals,actual_cpu,expected_cpu);
        if(expected_device.material.shader!=actual_device.material.shader&&
           pass_queue_same_pixel_identity(device,expected_device.material.shader,actual_device.material.shader,"async_cleanup_ps",~std::size_t{0}))
            actual_device.material.shader=expected_device.material.shader;
        check(same(actual_device,expected_device),"Actual async final GPU state changed");
        if(!enabled||trial==1u||trial==2u)check(!accepted,"Unqualified async source was accepted");
        else check(accepted&&expected.size(),"Actual async positive had no native acceptance/output");
        check(!work.active(),"Native work escaped actual async Flush lifetime");
        std::printf("ASYNC_NATIVE_QUEUE corpus=%s tag=%u trial=%u worker=1 enabled=%u accepted=%llu draws=%zu frame_capture=1 original_async_reference=1 physical_gpu=0 timing=0\n",
            corpus,input.tag,trial,unsigned(enabled),(unsigned long long)accepted,expected.size());
    }
    render_worker_fence();colour_bank->view().put32(colour_offset,old_colour);
    worker_delayed_option_controls(scene,device,stack,context,input,saved_cpu,saved_device,corpus);
    render_worker_fence();colour_bank->view().put32(colour_offset,old_colour);
    pass_queue_restore_cpu(globals,saved_cpu);saved_device.apply(device);device.recording=false;
    render_worker_stop();
}
