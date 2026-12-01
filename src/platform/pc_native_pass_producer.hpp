#pragma once
#include "platform/pc_native_pass_traversal.hpp"
#include "platform/pc_native_pass_diagnostics.hpp"
// PRIVATE whole-pass collection. This file is not a canonical renderer change.
#include "platform/pc_native_scene_runtime.hpp"
#include "platform/pc_native_scene_inputs.hpp"
#include "platform/pc_native_pass.hpp"
#include "platform/pc_pass_material_publication.hpp"
#include "platform/pc_pass_material_terminal.hpp"
#include "platform/pc_pass_material_prologue.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/sky_glow.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>
#include <unordered_map>

namespace outrun::platform {
inline PcNativePassTraversalOptions pc_native_pass_capture_traversal_options(){
    return {enhancements::glow_exposure_on(),enhancements::tweak_on(enhancements::Tweak::XboxLighting),
        enhancements::tweak_on(enhancements::Tweak::CourseGeometryFixes),
        OR2_ENV_ON("OR2_ARCADE_LEGACY_COMBINER_BYTE255"),enhancements::tweak_anisotropy()};
}
inline native_pass_api::UniformSeed pc_native_pass_capture_uniform_seed(const PcD3D9StateDevice& mirror)noexcept{
    native_pass_api::UniformSeed uniforms;
    uniforms.light_scale=mirror.vs_constants[16u];
    uniforms.material_diffuse=mirror.vs_constants[18u];
    uniforms.material_ambient=mirror.vs_constants[19u];
    uniforms.material_emissive=mirror.vs_constants[20u];
    for(unsigned k=0;k<5u;++k){
        uniforms.material_specular[k]=mirror.vs_constants[32u+k];
        uniforms.light_colours[k]=mirror.vs_constants[21u+k];
    }
    for(unsigned k=0;k<4u;++k)
        std::memcpy(uniforms.texture_matrices[k].data(),mirror.vs_constants[68u+k*4u].data(),64u);
    return uniforms;
}
// Selection deliberately has no old mode-zero, palette or instance-flag gate.
// The complete transaction endpoint is responsible for family admission.
inline PcNativeCourseSelection pc_pass_select_source(const PcPmtResources& bank,
        const pmt_records::DrawEntry& entry,std::uint32_t flags)noexcept{
    using namespace pmt_records;
    const auto* plan=bank.native_pass_source.get();
    if(!plan||plan->identity!=&bank||plan->revision!=bank.native_pass_source_revision||
       plan->resource!=entry.resource||entry.pass>1u||entry.object<0x18u||
       (entry.object-0x18u)%sizeof(PmtObject))return {};
    const auto oi=(entry.object-0x18u)/sizeof(PmtObject);
    if(oi>=plan->objects.size())return {};
    const auto& object=plan->objects[oi];
    if(entry.node<object.header.nodes||(entry.node-object.header.nodes)%sizeof(PmtNode))return {};
    const auto ni=(entry.node-object.header.nodes)/sizeof(PmtNode);
    if(ni>=object.nodes.size())return {};
    const auto& node=object.nodes[ni];
    if(!node.valid||node.flags!=flags||!(flags&(1u<<entry.pass)))return {};
    for(const auto mi:node.meshes)if(mi!=~0u&&mi<object.meshes.size()){
        const auto& mesh=object.meshes[mi];
        if(mesh.offset==entry.mesh&&mesh.valid)return {&object,&mesh,std::uint32_t(oi),mi,std::uint32_t(ni)};
    }
    return {};
}

struct PcNativePassSourceItem {
    pmt_records::DrawEntry entry{};
    PcPmtResources* bank{};
    PcNativeCourseSelection selected;
    std::uint32_t position{},queue_index{},flags{};
};
struct PcNativePassSourceColour {
    std::uint32_t resource{},object{},colour_index{};
    std::array<std::uint32_t,18> words{};
};

class PcNativePassSource {
public:
    std::vector<PcNativePassSourceItem> items;
    std::vector<PcNativePassSourceColour> colours;

    // All queue reads use the original position sequence. Inactive entries
    // still perform original bank/node dispatch. No entry.pass or global
    // material/transform state is changed during speculative collection.
    template<class Dispatch>
    bool collect(PcRenderQueue& queue,const std::vector<std::uint32_t>& order,
            const std::vector<std::uint32_t>& opaque_trial,unsigned pass,Dispatch&& dispatch)noexcept{
        items.clear();colours.clear();
        try{
            if(pass>1u||std::int32_t(queue.count)<=0||order.size()<queue.count)return false;
            if(pass==0u&&!opaque_trial.empty()&&opaque_trial.size()!=queue.count)return false;
            items.reserve(queue.count);
            for(std::uint32_t step=0;step<queue.count;++step){
                const auto position=pass?step:(opaque_trial.empty()?queue.count-1u-step:opaque_trial.at(step));
                const auto index=order.at(position);
                const auto& raw=queue.entries.at(index);
                pmt_records::DrawEntry entry;std::memcpy(&entry,raw.data(),sizeof entry);
                // A local descriptor also prevents a dispatch callback from
                // changing source queue pass words before atomic acceptance.
                const auto state=dispatch(position,entry);
                if(!(state.flags&(1u<<pass)))continue;
                entry.pass=pass;
                if(!state.bank)return false;
                const auto selected=pc_pass_select_source(*state.bank,entry,state.flags);
                if(!selected.mesh)return false;
                items.push_back({entry,state.bank,selected,position,index,state.flags});
            }
            return true;
        }catch(...){
            // Discovery cannot change original exception ordering: a refusal
            // runs the complete original pass, including its eventual throw.
            items.clear();colours.clear();return false;
        }
    }

    // q.undo contains old words, never the effective colour payload. Recognize
    // only the actual 4056D0 scalar (+0C) override, then read the complete live
    // row after all serial/deferred overrides have been applied. Duplicate undo
    // entries collapse onto the same effective row without inventing a new key.
    template<class Bank>
    bool capture_colours(const std::vector<PcRenderQueue::Undo>& undo,Bank&& bank_of)noexcept{
        colours.clear();
        try{
            for(const auto& change:undo){
                if(change.resource&PcRenderQueue::DeferredOverride)return false;
                auto* bank=bank_of(change.resource);
                if(!bank||!bank->native_pass_source||bank->native_pass_source->identity!=bank||
                   bank->native_pass_source->revision!=bank->native_pass_source_revision)return false;
                bool recognized=false;
                for(std::uint32_t oi=0;oi<bank->native_pass_source->objects.size();++oi){
                    const auto& object=bank->native_pass_source->objects[oi];
                    const auto count=pmt_records::pmt_u32(bank->system,object.header.info+0x30u);
                    const std::uint64_t base=object.header.colours;
                    if(change.offset<base+0x0cu)continue;
                    const auto distance=std::uint64_t(change.offset)-base-0x0cu;
                    if(distance%0x48u||distance/0x48u>=count)continue;
                    const auto index=std::uint32_t(distance/0x48u);
                    const std::uint64_t start=base+std::uint64_t(index)*0x48u;
                    {
                        recognized=true;
                        const auto offset=std::uint32_t(0x18u+oi*sizeof(pmt_records::PmtObject));
                        const bool used=std::any_of(items.begin(),items.end(),[&](const auto& item){
                            if(item.entry.resource!=change.resource||item.entry.object!=offset)return false;
                            return std::any_of(item.selected.mesh->draws[item.entry.pass].begin(),
                                item.selected.mesh->draws[item.entry.pass].end(),[&](const auto& draw){
                                    return draw.material<object.materials.size()&&
                                        object.materials[draw.material].material_program.material.colour_index==index;
                                });
                        });
                        if(!used)continue;
                        if(start>bank->system.size()||bank->system.size()-std::size_t(start)<0x48u)return false;
                        if(std::any_of(colours.begin(),colours.end(),[&](const auto& row){
                            return row.resource==change.resource&&row.object==offset&&row.colour_index==index;
                        }))continue;
                        PcNativePassSourceColour row;row.resource=change.resource;row.object=offset;row.colour_index=index;
                        std::memcpy(row.words.data(),bank->system.data()+std::size_t(start),0x48u);
                        colours.push_back(row);
                    }
                }
                if(!recognized)return false;
            }
            return true;
        }catch(...){colours.clear();return false;}
    }

    // Called only after commit acceptance, which cannot request CPU replay.
    void publish_pass_words(PcRenderQueue& queue)const noexcept{
        for(const auto& item:items)queue.entries[item.queue_index][8]=item.entry.pass;
    }
};

// Renderer-owned producer state. Publication families persist across queues;
// accepted immutable journals are pooled by Builder and retained by transport.
class PcNativePassProducer {
    using M=native_course_api::SceneMatrix;
    struct Owner {
        const PcPmtResources* bank{};
        std::shared_ptr<PcPassMaterialPublication> publication;
    };
    PcPassMaterialPublisher publisher_;
    // A separate, zero-geometry publication for these exact source-owned
    // runtime roles. It is not a snapshot/pin of all resident GPU images.
    std::shared_ptr<PcNativeScenePublication> runtime_role_owner_;
    std::array<std::uint32_t,4> runtime_role_key_{};
    native_pass_api::PassTransport* runtime_role_endpoint_{};
    std::uint64_t runtime_role_epoch_{},runtime_role_serial_{};
    bool runtime_role_key_valid_{},runtime_role_ready_{},prepared_runtime_role_pin_{};
    PcNativePassBuilder builder_;
    std::vector<Owner> owners_;
    std::unordered_map<const PcPmtResources*,std::uint32_t> owner_of_;
    // Reused single-item scratch only. Builder owns every accepted payload;
    // none of these vectors stores a completed pass or an asynchronous borrow.
    std::vector<native_course_api::SceneMaterialOverride> item_overrides_;
    std::vector<native_pass_api::ColourRow> item_rows_;
    std::vector<native_pass_api::TextureBinding> item_bindings_;
    native_pass_api::Begin begin_;
    native_pass_api::PassTransport* transport_{};
    native_pass_api::Ticket prepared_ticket_{},accepted_ticket_{};
    std::uint64_t scope_{};
    M carried_world_{},prepared_world_{};
    std::array<M,3> carried_additional_{},prepared_additional_{};
    unsigned carried_additional_valid_{},prepared_additional_valid_{};
    native_course_api::SceneAnimation carried_animation_{},prepared_animation_{};
    std::uint32_t prepared_matrix_{},accepted_matrix_{},prepared_items_{};
    enum GeometryWrite:unsigned {Stream0Write,Stream1Write,ProgramWrite,AnimationWrite};
    std::array<bool,4> prepared_geometry_writes_{};
    bool prepared_{},active_{},prepared_world_changed_{},accepted_world_changed_{};
    // A source matrix-pool key belongs to ONE lexical queue. Cumulative dirty
    // world floats may outlive that pool while several queues are deferred.
    bool prepared_matrix_valid_{},accepted_matrix_valid_{};
    bool queue_boundary_pending_{},prepared_queue_boundary_{};
    bool preparation_pending_{true},preparation_key_valid_{};
    std::array<std::uint64_t,2> prepared_policy_key_{};
    const native_pass_api::PassTransport* prepared_endpoint_{};
    std::uint64_t prepared_endpoint_epoch_{};
    // Explicit INITIAL HOST CANDIDATE bounds selected by the coordinator.
    // Exhaustion is an incomplete load epoch, never an acceptance certificate.
    PcPassClosureLimits closure_limits_{8192u,4096u,8000000u};
    static std::uint64_t next_scope()noexcept{
        static std::uint64_t serial=0;static bool exhausted=false;
        if(exhausted)return 0;if(!++serial){exhausted=true;return 0;}return serial;
    }
    std::uint32_t owner(PcFlushContext& c,PcPmtResources& bank,std::uint32_t resource,
            const PcSceneCompilePolicy& policy,unsigned pass){
        const auto found=owner_of_.find(&bank);if(found!=owner_of_.end())return found->second;
        auto publication=publisher_.publish_texture(c,bank,resource,policy,pass,*transport_);
        if(!publication)return native_pass_api::None;
        if(owners_.size()>=native_pass_api::None)return native_pass_api::None;
        const auto index=std::uint32_t(owners_.size());
        owners_.push_back({&bank,std::move(publication)});owner_of_.emplace(&bank,index);
        native_pass_api::OwnerIndex actual=native_pass_api::None;
        if(builder_.owner({owners_.back().publication->owner,transport_},actual)!=native_course_api::Refusal::None||actual!=index)
            return native_pass_api::None;
        return index;
    }
    static PcSceneCompilePolicy policy(PcRenderGlobals& g){
        const auto& pixel=g.pixel_for_native_inputs();PcSceneCompilePolicy out;
        out.pixel.tail={pixel.stage[3],pixel.stage[4]};out.pixel.stage3_bound=pixel.texture[3].bound;
        out.pixel.pixel14=g.pixel_shader_14();out.pixel.glow=(pc_native_pass_traversal_options_current?pc_native_pass_traversal_options_current->glow:enhancements::glow_exposure_on());
        out.pixel.xbox_lighting=(pc_native_pass_traversal_options_current?pc_native_pass_traversal_options_current->xbox_lighting:enhancements::tweak_on(enhancements::Tweak::XboxLighting));
        out.pixel.arcade_light_range=enhancements::arcade_light_range();
        out.course_geometry_fixes=(pc_native_pass_traversal_options_current?pc_native_pass_traversal_options_current->course_geometry_fixes:enhancements::tweak_on(enhancements::Tweak::CourseGeometryFixes));
        for(unsigned k=0;k<out.fixed_pixel_shaders.size();++k)out.fixed_pixel_shaders[k]=pixel.fixed_shader[k];
        return out;
    }
    bool seed(PcFlushContext& c,unsigned pass,bool restore,std::uint32_t alpha_override){
        using namespace d3d9;const auto* mirror=c.device.state_mirror();if(!mirror)return false;
        if(!active_){scope_=next_scope();if(!scope_)return false;}
        begin_={};begin_.inputs=pc_scene_inputs(c.g,*mirror,scope_,(pc_native_pass_traversal_options_current?pc_native_pass_traversal_options_current->anisotropy:enhancements::tweak_anisotropy()));
        begin_.raster=pc_scene_pass(c,pass,scope_,active_?native_course_api::SceneHistoryMode::Continue:native_course_api::SceneHistoryMode::Seed);
        begin_.seed_mode=active_?native_pass_api::SeedMode::Carry:native_pass_api::SeedMode::Seed;
        if(queue_boundary_pending_)begin_.raster.history_mode=native_course_api::SceneHistoryMode::BeginQueue;
        if(!active_){
            // These are retained source values, not a fresh material-row decode.
            // Carry owns the values already written by accepted native work.
            begin_.uniform_seed=pc_native_pass_capture_uniform_seed(*mirror);
        }
        begin_.terminal_use=native_pass_api::TerminalUse::LegacyConsumer;
        const auto read_bump=[&](unsigned s){const auto& a=mirror->stage[s];return PcPassBumpMatrix{
            a[TSS_BUMPENVMAT00],a[TSS_BUMPENVMAT01],a[TSS_BUMPENVMAT10],a[TSS_BUMPENVMAT11]};};
        for(unsigned s=3;s<8u;++s)begin_.foreign_pixel.bump_stage3_to7[s-3u]=read_bump(s);
        for(unsigned s=0;s<4u;++s)begin_.foreign_pixel.luminance_stage0_to3[s]={
            mirror->stage[s][TSS_BUMPENVLSCALE],mirror->stage[s][TSS_BUMPENVLOFFSET]};
        if(!active_){
            // Carry uses the accepted endpoint's material/colour/geometry state.
            // Only foreign pixel inputs and the current pass prologue are new.
            for(unsigned k=0;k<2u;++k){begin_.geometry_seed.streams[k]=mirror->streams[k].buffer;begin_.geometry_seed.strides[k]=mirror->streams[k].stride;}
            begin_.geometry_seed.indices=mirror->indices;
            begin_.geometry_seed.vertex_shader=mirror->vertex_shader;begin_.geometry_seed.declaration=mirror->declaration;
            begin_.raster.incoming.diffuse_alpha_override=alpha_override;
            std::array<PcPassBumpMatrix,3> bump{};
            for(unsigned s=0;s<3u;++s)bump[s]=read_bump(s);
            // Fresh Flush's local initializer uses EFFECTIVE XboxLighting,
            // not the requested preference or retained combiner style. Only
            // an authorized native Seed substitutes the enqueued value.
            // Carry retains evaluated state; refused/serial Flush stays live.
            const bool traversal_seed=render_worker_thread()&&c.native_pass_traversal_active&&
                c.native_pass_traversal_frame.authorizes(&c.g);
            const bool initial_restore=traversal_seed?c.native_pass_traversal_frame.options.xbox_lighting:restore;
            if(!pc_pass_capture_material_state(begin_.material_seed,c.g.pixel_for_native_inputs(),c.g.transform(),initial_restore,
                    c.g.shader().pixel_shader,mirror->pixel_shader,bump))return false;
            begin_.material_seed.exposure_known=c.g.pixel_program_exposure_known;
            begin_.material_seed.exposure_program=c.g.pixel_program_exposure;
            begin_.colours.packed=begin_.inputs.packed_stage_colours;begin_.colours.value=mirror->ps_constants;
            begin_.colours.pc_byte_scale=render_state::f32(pc_shader_data_u32(0x6280bcu));
            begin_.colours.legacy_arcade_bytes=(pc_native_pass_traversal_options_current?pc_native_pass_traversal_options_current->legacy_arcade_bytes:OR2_ENV_ON("OR2_ARCADE_LEGACY_COMBINER_BYTE255"));
        }
        if(!active_){carried_world_=begin_.raster.incoming.world;carried_animation_=begin_.raster.incoming.animation;
            accepted_world_changed_=false;accepted_matrix_valid_=false;}
        return true;
    }
public:
    struct GeometryTail {
        bool stream0_written{},stream1_written{},program_written{},animation_written{};
    } geometry;
    PcNativePassSource source;
    struct Counts {
        std::uint64_t pass_attempts{},pass_refusals{},pass_commits{},items{},terminal_handbacks{};
        std::uint64_t empty_gather_refusals{};
        std::uint64_t sealed_direct_items{},sealed_flag_primitives{};
        std::uint64_t preparation_batches{},preparation_banks{},preparation_failures{},preparation_nanoseconds{};
        std::uint64_t runtime_role_preparations{},runtime_role_publications{},runtime_role_failures{},
            runtime_role_nanoseconds{},runtime_role_accepted_pin_passes{};
        std::array<std::uint64_t,2> accepted_passes{},accepted_items{};
    } counts;
    bool active()const noexcept{return active_;}
    bool queue_boundary_pending()const noexcept{return queue_boundary_pending_;}
    void begin_queue_boundary()noexcept{
        queue_boundary_pending_=true;carried_additional_valid_=0u;accepted_matrix_valid_=false;
    }
    void cancel_queue_boundary()noexcept{queue_boundary_pending_=false;}
    std::uint32_t last_world_matrix()const noexcept{return accepted_matrix_;}
    bool last_world_matrix_valid()const noexcept{return accepted_matrix_valid_;}
    bool world_changed()const noexcept{return accepted_world_changed_;}
    const native_course_api::SceneInputs& inputs()const noexcept{return begin_.inputs;}
    std::array<std::uint64_t,2> preparation_key(PcRenderGlobals& globals)const{
        const auto compiled=policy(globals);std::array<std::uint64_t,2> keys{};
        for(unsigned pass=0;pass<2u;++pass){auto selected=compiled;const auto& p=globals.pass(pass);
            auto& tail=selected.pixel.tail[1];tail.alpha_count=1u;
            tail.entry[0].alpha_op=p.alpha_test&&p.alpha_ref>=0x80u?0x10101230u:0x1c301010u;
            tail.entry[0].alpha_arg=p.alpha_test&&p.alpha_ref>=0x80u?0x4c00u:0xc0u;
            keys[pass]=pc_scene_compile_policy_key(selected,pass);
        }
        return keys;
    }
    void preparation_pending()noexcept{preparation_pending_=true;}
    void closure_limits(PcPassClosureLimits limits)noexcept{closure_limits_=limits;preparation_pending_=true;}
    const auto& closure_report()const noexcept{return publisher_.closure_report();}
    const auto& closure_unit_refusals()const noexcept{return publisher_.closure_unit_refusals();}
    void prune_sources(const std::vector<PcPmtResources*>& live,native_pass_api::PassTransport& endpoint){publisher_.prune(live,endpoint);}
    bool prepare_closure(PcFlushContext& context,native_pass_api::PassTransport& endpoint){
        const auto* mirror=context.device.state_mirror();if(!mirror)return false;
        PcPassClosureSeed seed;seed.history=pc_scene_history_seed(context.g,*mirror);
        std::array<PcPassBumpMatrix,3> bump{};
        for(unsigned s=0;s<3u;++s){const auto& b=mirror->stage[s];bump[s]={b[d3d9::TSS_BUMPENVMAT00],b[d3d9::TSS_BUMPENVMAT01],b[d3d9::TSS_BUMPENVMAT10],b[d3d9::TSS_BUMPENVMAT11]};}
        if(!pc_pass_capture_material_state(seed.material,context.g.pixel_for_native_inputs(),context.g.transform(),
            (pc_native_pass_traversal_options_current?pc_native_pass_traversal_options_current->xbox_lighting:enhancements::tweak_on(enhancements::Tweak::XboxLighting)),context.g.shader().pixel_shader,mirror->pixel_shader,bump))return false;
        // Exact 408AF0 program predicates at a new queue. Numeric payloads are
        // deliberately not keys in the finite source-program graph.
        seed.history.filter_dirty_mask=7u;seed.history.pixel_dirty=1u;
        for(unsigned s=0;s<4u;++s){seed.history.texture_keys[s]=PcSceneUnknown;seed.history.layer_flags[s]|=0x3e00000u;}
        seed.history.colour_index=PcSceneNone;seed.history.colour_object=0u;seed.history.colour_source_key=~std::uint64_t{0};
        return publisher_.prepare_program_closure(context,endpoint,std::vector<PcPassClosureSeed>{seed},closure_limits_);
    }
    enum class PreparationDecision {Ready,Rebuild,DeferredWrite};
    PreparationDecision preparation_decision(PcRenderGlobals& globals,const native_pass_api::PassTransport& endpoint)const{
        if(preparation_pending_||!preparation_key_valid_||prepared_endpoint_!=&endpoint||
           prepared_policy_key_!=preparation_key(globals))return PreparationDecision::Rebuild;
        // A tracked buffer write invalidates old publications, not their source
        // material policy. Never compile every bank again on each dynamic write.
        // Existing strict epoch checks keep native work refused until explicit
        // source preparation (or a new policy/endpoint) refreshes the owners.
        return prepared_endpoint_epoch_!=endpoint.publication_epoch()?PreparationDecision::DeferredWrite:PreparationDecision::Ready;
    }
    bool needs_preparation(PcRenderGlobals& globals,const native_pass_api::PassTransport& endpoint)const{
        return preparation_decision(globals,endpoint)==PreparationDecision::Rebuild;
    }
    void preparation_complete(PcRenderGlobals& globals,const native_pass_api::PassTransport& endpoint,std::uint64_t nanoseconds)noexcept{
        prepared_policy_key_=preparation_key(globals);preparation_key_valid_=true;preparation_pending_=false;
        prepared_endpoint_=&endpoint;prepared_endpoint_epoch_=endpoint.publication_epoch();
        ++counts.preparation_batches;counts.preparation_nanoseconds+=nanoseconds;
    }
    // Cold pre-display stage only. The actual Begin/binding payload is still
    // captured later at the original source reader. A handle first appearing
    // after this stage must obtain another existing pin or fail preflight.
    bool prepare_runtime_texture_roles(PcFlushContext& context,native_pass_api::PassTransport& endpoint)noexcept{
        using namespace native_course_api;
        if(active_||prepared_)return false;
        const auto epoch=endpoint.publication_epoch();const auto* mirror=context.device.state_mirror();
        if(!epoch||!mirror)return false;
        std::array<std::uint32_t,4> key;
        try{key={context.g.material().normal_cube,context.g.w(0x8a89f4u),mirror->textures[3u],context.g.material().saved_texture3};}
        catch(...){return false;}
        if(runtime_role_key_valid_&&runtime_role_endpoint_==&endpoint&&runtime_role_epoch_==epoch&&runtime_role_key_==key)
            return runtime_role_ready_;
        runtime_role_key_valid_=true;runtime_role_ready_=false;runtime_role_endpoint_=&endpoint;runtime_role_epoch_=epoch;runtime_role_key_=key;
        const auto start=std::chrono::steady_clock::now();++counts.runtime_role_preparations;
        std::size_t unique_handles=0u;bool published=false;
        const auto result=[&](bool okay)noexcept{
            const auto elapsed=std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-start).count());
            counts.runtime_role_nanoseconds+=elapsed;if(!okay)++counts.runtime_role_failures;
            std::printf("[native pass roles] epoch=%llu normal=%u car_cube=%u incoming3=%u saved3=%u unique=%zu published=%u ready=%u preparations=%llu failures=%llu elapsed_ns=%llu\n",
                (unsigned long long)epoch,key[0],key[1],key[2],key[3],unique_handles,unsigned(published),unsigned(okay),
                (unsigned long long)counts.runtime_role_preparations,(unsigned long long)counts.runtime_role_failures,(unsigned long long)elapsed);
            return okay;
        };
        try{
            // It is explicitly not a loaded PcPmtResources bank. The shared
            // source lease itself supplies exact immutable owner identity.
            auto source=std::make_shared<PcNativeCourseBank>();source->resource=native_pass_api::None;
            if(runtime_role_serial_==std::numeric_limits<std::uint64_t>::max())return result(false);
            source->revision=++runtime_role_serial_;
            auto owner=std::shared_ptr<PcNativeScenePublication>(new PcNativeScenePublication,
                [transport=&endpoint](PcNativeScenePublication* value){
                    if(value->registration.owner.device_namespace)transport->retire_pass_owner(value->registration.owner);
                    delete value;
                });
            owner->source=std::move(source);owner->textures.reserve(key.size());
            for(const auto handle:key)if(handle&&std::none_of(owner->textures.begin(),owner->textures.end(),
                    [&](const SceneTexture& texture){return texture.handle==handle;}))owner->textures.push_back({handle,0u});
            unique_handles=owner->textures.size();
            if(!unique_handles){runtime_role_owner_.reset();runtime_role_ready_=true;return result(true);}
            const std::vector<SceneMaterial> materials;const std::vector<PcPassProgramDescriptor> descriptors;
            std::vector<PcPassProgramRef> prepared;
            if(endpoint.register_pass_owner(owner->source,owner->textures,materials,descriptors,owner->registration,prepared)!=Refusal::None||
               !owner->registration.owner.device_namespace||owner->registration.owner.slot==native_pass_api::None||
               !owner->registration.owner.generation||!prepared.empty()||!owner->registration.mesh_status.empty()||endpoint.publication_epoch()!=epoch)
                return result(false);
            // Prepare the replacement first. Old journals/Carry retain the old
            // publication independently after the cache releases its one pin.
            runtime_role_owner_=std::move(owner);runtime_role_ready_=true;published=true;++counts.runtime_role_publications;
            return result(true);
        }catch(...){return result(false);}
    }
    // Load/post-load/settings preparation; never reached from prepare/commit.
    bool prepare_bank(PcFlushContext& context,PcPmtResources& bank,std::uint32_t resource,
            native_pass_api::PassTransport& transport){
        if(active_||prepared_)return false;
        if(!pc_prepare_native_pass_source(resource,bank))return false;
        auto compiled=policy(context.g);bool complete=true;
        for(unsigned pass=0;pass<2u;++pass){
            const auto& source=context.g.pass(pass);auto selected=compiled;
            // 404600 -> 40AE80 changes only final-stage alpha instructions.
            auto& tail=selected.pixel.tail[1];tail.alpha_count=1u;
            tail.entry[0].alpha_op=source.alpha_test&&source.alpha_ref>=0x80u?0x10101230u:0x1c301010u;
            tail.entry[0].alpha_arg=source.alpha_test&&source.alpha_ref>=0x80u?0x4c00u:0xc0u;
            if(!publisher_.prepare_texture(context,bank,resource,selected,pass,transport))complete=false;
        }
        return complete;
    }

    template<class Dispatch>
    bool prepare(PcFlushContext& c,PcRenderQueue& queue,const std::vector<std::uint32_t>& order,
            const std::vector<std::uint32_t>& opaque_trial,unsigned pass,bool restore,std::uint32_t alpha_override,
            native_pass_api::PassTransport& transport,unsigned original_palette_valid,bool prologue_dirty_delta,Dispatch&& dispatch)noexcept{
        using namespace native_pass_api;using R=native_course_api::Refusal;
        ++counts.pass_attempts;native_pass_diagnostics::note(native_pass_diagnostics::Event::PassAttempt);prepared_=false;prepared_runtime_role_pin_=false;prepared_ticket_={};transport_=&transport;
        prepared_queue_boundary_=queue_boundary_pending_;
        using Decision=native_pass_diagnostics::Event;
        const auto refuse=[&](Decision reason,std::uint32_t detail=0u){++counts.pass_refusals;native_pass_diagnostics::note(reason,detail);return false;};
        const bool traversal=render_worker_thread()&&c.native_pass_traversal_active&&
            c.native_pass_traversal_frame.authorizes(&c.g);
        const auto capabilities=transport.pass_capabilities();
        if((capabilities&RequiredCapabilities)!=RequiredCapabilities)return refuse(Decision::Capabilities,capabilities);
        if(!c.material_programs_safe&&!traversal)return refuse(Decision::Provider);
        if(!c.surface_buffers_safe&&!traversal)return refuse(Decision::Geometry);
        if(queue_boundary_pending_&&(!active_||!(transport.pass_capabilities()&QueueBoundaryCarry)))return refuse(Decision::QueueCarry);
        try{
            const auto& catalog=publisher_.catalog();
            if(!catalog)return refuse(Decision::CatalogMissing);
            if(!catalog->programs)return refuse(Decision::CatalogPrograms);
            if(catalog->backend_epoch!=transport.publication_epoch())return refuse(Decision::CatalogEpoch);
            if(!source.collect(queue,order,opaque_trial,pass,dispatch))return refuse(Decision::Collect);
            // No accepted item exists. Preserve the complete original pass,
            // including its prologue/cleanup and inactive-entry pass words.
            // In particular, do not capture overrides, seed or create a job.
            if(source.items.empty()){++counts.empty_gather_refusals;return refuse(Decision::Empty);}
            if(!source.capture_colours(queue.undo,c.bank))return refuse(Decision::Colours);
            if(!seed(c,pass,restore,alpha_override))return refuse(Decision::Seed);
            owners_.clear();owner_of_.clear();item_overrides_.clear();item_rows_.clear();item_bindings_.clear();
            // Each mesh's published material list is the sorted unique list of
            // this pass's source draws. Thus M_i<=D_i, with at most three
            // alternative owners/overrides and seven live bindings per draw.
            // Invalid palettes are still refused at their original item below;
            // clamping here is a capacity bound, never payload acceptance.
            const std::uint64_t item_count=source.items.size(),row_count=source.colours.size();
            std::uint64_t draw_count=0u,matrix_count=0u,palette_count=0u,max_draws=0u;
            if(item_count>native_pass_api::None-2u||row_count>native_pass_api::None)return refuse(Decision::Capacity);
            for(const auto& input:source.items){
                const std::uint64_t n=input.selected.mesh->draws[pass].size();
                if(n>native_pass_api::None-draw_count)return refuse(Decision::Capacity);
                draw_count+=n;max_draws=std::max(max_draws,n);
                if(input.entry.palette_count>1u){matrix_count+=std::min(input.entry.palette_count,4u);++palette_count;}
            }
            const std::uint64_t owner_bound=item_count+3u*draw_count+2u;
            if(owner_bound>native_pass_api::None||matrix_count>native_pass_api::None||
               7u*draw_count>native_pass_api::None)return refuse(Decision::Capacity);
            const Limits limits{std::uint32_t(owner_bound),std::uint32_t(item_count),std::uint32_t(matrix_count),
                std::uint32_t(palette_count),std::uint32_t(row_count),std::uint32_t(3u*draw_count),std::uint32_t(7u*draw_count)};
            owners_.reserve(limits.owners);owner_of_.reserve(limits.owners);
            item_overrides_.reserve(std::size_t(3u*max_draws));item_bindings_.reserve(std::size_t(7u*max_draws));
            item_rows_.reserve(std::size_t(row_count));
            const auto compile_policy=policy(c.g);const auto caps=transport.pass_capabilities();
            begin_.pixel_context=compile_policy.pixel;begin_.pass_alpha_mode4=c.g.pixel_for_native_inputs().alpha_mode[4];
            begin_.pass_pixel_dirty_delta=prologue_dirty_delta;
            auto world=carried_world_;auto animation=carried_animation_;
            if(!active_){
                geometry={};carried_additional_valid_=std::min(original_palette_valid,3u);
                for(unsigned k=0;k<3u;++k){carried_additional_[k]=render_state::load(c.g.transform().slot[7u+k]);
                    begin_.palette_seed.source[k]=carried_additional_[k];
                    std::memcpy(begin_.palette_seed.object_relative[k].data(),c.device.state_mirror()->vs_constants[84u+k*4u].data(),64u);}
            }
            auto additional=carried_additional_;auto additional_valid=carried_additional_valid_;
            prepared_world_changed_=false;prepared_matrix_=accepted_matrix_;prepared_geometry_writes_={};
            prepared_matrix_valid_=accepted_matrix_valid_;
            std::uint64_t flag_primitives=0u;
            std::uint32_t rows_owner=native_pass_api::None,rows_object=native_pass_api::None;
            if(!builder_.reset(begin_,transport))return refuse(Decision::BuilderReset);
            if(const auto reason=builder_.reserve(limits);reason!=R::None)return refuse(Decision::BuilderReserve,std::uint32_t(reason));
            for(const auto& input:source.items){
                const auto& e=input.entry;
                // Explicit unfinished cohorts: never accept a lossy payload.
                if(e.morph_target||e.flags||(input.flags&0x200u)||e.palette_count>4u)return refuse(Decision::Payload);
                if(e.palette_count>1u&&!(caps&PaletteSpans))return refuse(Decision::Palette);
                const auto oi=owner(c,*input.bank,e.resource,compile_policy,pass);if(oi==native_pass_api::None)return refuse(Decision::Owner);
                const auto* publication=owners_[oi].publication->owner.get();
                Item item;item.owner=oi;
                item.instance.object=input.selected.object_index;item.instance.mesh=input.selected.mesh_index;
                item.instance.texture_key_prefix=e.id_high;item.instance.flags=e.flags?native_course_api::SceneMirrored:0u;
                if(e.matrix>=queue.matrices.size())return refuse(Decision::WorldMatrix);
                std::memcpy(item.instance.world.data(),queue.matrices[e.matrix].data(),64u);
                if(!std::memcmp(world.data(),item.instance.world.data(),64u))item.instance.flags|=native_course_api::SceneKeepWorld;
                else{world=item.instance.world;prepared_world_changed_=true;prepared_matrix_=e.matrix;
                    prepared_matrix_valid_=true;additional_valid=0u;}
                if(input.flags&0x20u){
                    const auto selector=input.selected.object->nodes[input.selected.node_index].animation_index;
                    if(selector<0x400u){prepared_geometry_writes_[AnimationWrite]=true;
                        const auto& source_animation=c.g.animation();const auto& sample=source_animation.table[selector];
                        float value=render_state::f32(pc_shader_data_u32(0x619a34u));
                        if(std::int32_t(sample.count)>0){const auto at=std::uint64_t(sample.unknown)+std::uint32_t(sample.base+source_animation.clock)%sample.count;
                            if(at>=c.g.animation_values.size())return refuse(Decision::Animation);value=c.g.animation_values[std::size_t(at)];}
                        animation=pc_scene_animation_sample(value);
                    }
                }
                item.instance.animation=animation;
                // Only the fully copied prefix is read or passed to Builder.
                std::array<M,4> palette;const auto matrices=e.palette_count>1u?e.palette_count:0u;
                for(std::uint32_t k=0;k<matrices;++k){
                    if(std::uint64_t(e.matrix)+k>=queue.matrices.size())return refuse(Decision::PaletteMatrix);
                    std::memcpy(palette[k].data(),queue.matrices[e.matrix+k].data(),64u);}
                for(std::uint32_t k=1;k<e.palette_count;++k){const auto& matrix=palette[k];
                    if(additional_valid>=k&&!std::memcmp(additional[k-1u].data(),matrix.data(),64u))continue;
                    additional_valid=std::max(additional_valid,unsigned(k));additional[k-1u]=matrix;
                    item.additional_matrix_write_mask|=1u<<(k-1u);
                }
                // Reuse only the current item's source rows across consecutive
                // meshes of the same owner/object; Builder interns owned rows.
                if(!source.colours.empty()&&(rows_owner!=oi||rows_object!=item.instance.object)){
                    item_rows_.clear();
                    for(const auto& colour:source.colours)if(colour.resource==e.resource&&colour.object==e.object){
                        if(!(caps&SourceColourRows))return refuse(Decision::ColourCapability);
                        item_rows_.push_back({oi,item.instance.object,colour.colour_index,colour.words});}
                    rows_owner=oi;rows_object=item.instance.object;
                }
                item_overrides_.clear();item_bindings_.clear();
                const auto binding=[&](std::uint32_t owner_index,std::uint32_t slot)->bool{
                    const auto& cached=owners_[owner_index];const auto& p=*cached.publication->owner;
                    if(slot>=p.textures.size())return false;
                    for(const auto& previous:item_bindings_){
                        if(previous.owner==owner_index&&previous.slot==slot)return true;}
                    const auto* bank=cached.bank;
                    const auto table=pmt_records::pmt_u32(bank->system,bank->texture_table_24);
                    const auto at=std::uint64_t(table)+std::uint64_t(slot)*4u;
                    if(at+4u>bank->system.size())return false;
                    const auto handle=pc_texture_redirect(pmt_records::pmt_u32(bank->system,std::uint32_t(at)));
                    if(!(caps&TextureBindings))return false;
                    if(item_bindings_.size()>=native_pass_api::None)return false;
                    item_bindings_.push_back({owner_index,slot,handle});return true;
                };
                for(const auto material:publication->mesh_materials[input.selected.object_index][input.selected.mesh_index]){
                    const auto slot=publication->material_of[input.selected.object_index][material];
                    if(slot==PcSceneNone||slot>=publication->materials.size())return refuse(Decision::Material);
                    const auto& m=publication->materials[slot];
                    for(const auto& layer:m.layers)if(layer.texture_slot!=PcSceneNone&&!binding(oi,layer.texture_slot))return refuse(Decision::TextureBinding);
                    if(((m.source_flags>>19)&15u)==5u&&!binding(oi,m.environment_texture_slot))return refuse(Decision::TextureBinding);
                }
                if(e.colour_list&&c.colour_alt){
                    if(input.selected.object_index>=publication->mesh_materials.size()||
                       input.selected.mesh_index>=publication->mesh_materials[input.selected.object_index].size())return refuse(Decision::AlternateMesh);
                    for(const auto material:publication->mesh_materials[input.selected.object_index][input.selected.mesh_index]){
                        const auto slot=publication->material_of[input.selected.object_index][material];
                        if(slot==PcSceneNone||slot>=publication->materials.size())return refuse(Decision::Material);
                        const auto& m=publication->materials[slot];
                        for(unsigned stage=0;stage<3u;++stage){const auto texture=m.layers[stage].texture_slot;if(texture==PcSceneNone)continue;
                            std::uint32_t alternate=PcSceneNone;
                            if(!c.colour_alt(e.colour_list,texture|e.id_high,e.colour,alternate)||alternate==PcSceneNone)continue;
                            auto* bank=c.bank(alternate>>16);if(!bank)return refuse(Decision::AlternateBank);
                            const auto target=owner(c,*bank,alternate>>16,compile_policy,pass);if(target==native_pass_api::None)return refuse(Decision::AlternateOwner);
                            const auto& p=*owners_[target].publication->owner;const auto at=alternate&0xffffu;
                            if(at<p.textures.size()&&!binding(target,at))return refuse(Decision::TextureBinding);
                            if(item_overrides_.size()>=native_pass_api::None)return refuse(Decision::OverrideCapacity);
                            item_overrides_.push_back({material,stage,alternate,{p.registration.owner,at<p.textures.size()?at:PcSceneNone}});
                        }
                    }
                }
                // Ordinary reflection remains material.environment_texture_slot
                // in its captured live bank table; no saved_texture3 substitute.
                item.reflection_cube_texture=0u;
                item.instance.overrides=item_overrides_.empty()?nullptr:item_overrides_.data();
                item.instance.override_count=std::uint32_t(item_overrides_.size());
                if(builder_.texture_bindings(item_bindings_.empty()?nullptr:item_bindings_.data(),
                        std::uint32_t(item_bindings_.size()),item.texture_bindings)!=R::None)return refuse(Decision::BuilderBindings);
                if(builder_.append(item,matrices?palette.data():nullptr,matrices,
                        item_rows_.empty()?nullptr:item_rows_.data(),std::uint32_t(item_rows_.size()))!=R::None)return refuse(Decision::BuilderAppend);
                // Only source write-occurrence flags are needed at handback.
                // Values come from the endpoint's actual cumulative terminal.
                for(const auto& primitive:input.selected.mesh->primitives){
                    prepared_geometry_writes_[Stream0Write]=true; // Includes zero-DIP primitives.
                    if(primitive.frames>1u)prepared_geometry_writes_[Stream1Write]=true;
                    if(primitive.draw_count[pass])prepared_geometry_writes_[ProgramWrite]=true;
                }
                if(input.selected.mesh->primitives.size()>std::numeric_limits<std::uint64_t>::max()-flag_primitives)return refuse(Decision::Capacity);
                flag_primitives+=input.selected.mesh->primitives.size();
            }
            const bool has_catalog=!catalog->programs->empty();
            const bool has_runtime_roles=runtime_role_ready_&&runtime_role_owner_&&runtime_role_endpoint_==&transport&&runtime_role_epoch_==transport.publication_epoch();
            if(has_catalog){OwnerIndex actual=native_pass_api::None;if(builder_.owner(catalog->pin,actual)!=R::None)return refuse(Decision::CatalogOwner);}
            if(has_runtime_roles){OwnerIndex actual=native_pass_api::None;
                if(builder_.owner({runtime_role_owner_,&transport},actual)!=R::None)return refuse(Decision::RuntimeRoleOwner);
                prepared_runtime_role_pin_=true;
            }
            if(const auto reason=builder_.seal();reason!=R::None)return refuse(Decision::BuilderSeal,std::uint32_t(reason));
            counts.sealed_direct_items+=item_count;counts.sealed_flag_primitives+=flag_primitives;
            if(const auto reason=transport.prepare_pass(builder_.journal(),prepared_ticket_);reason!=R::None)return refuse(Decision::BackendPrepare,std::uint32_t(reason));
            prepared_additional_=additional;prepared_additional_valid_=additional_valid;
            prepared_world_=world;prepared_animation_=animation;prepared_items_=std::uint32_t(item_count);
            prepared_=true;native_pass_diagnostics::note(Decision::PassPrepared);return true;
        }catch(...){return refuse(Decision::Exception);}
    }
    bool commit(PcRenderQueue& queue)noexcept{
        if(!prepared_||!transport_)return false;prepared_=false;
        if(!transport_->commit_pass(prepared_ticket_)){transport_->cancel_pass(prepared_ticket_);++counts.pass_refusals;native_pass_diagnostics::note(native_pass_diagnostics::Event::CommitRejected);return false;}
        accepted_ticket_=prepared_ticket_;active_=true;source.publish_pass_words(queue);
        if(prepared_queue_boundary_)queue_boundary_pending_=false;
        accepted_world_changed_=accepted_world_changed_||prepared_world_changed_;accepted_matrix_=prepared_matrix_;
        accepted_matrix_valid_=prepared_matrix_valid_;
        carried_world_=prepared_world_;carried_animation_=prepared_animation_;
        carried_additional_=prepared_additional_;carried_additional_valid_=prepared_additional_valid_;
        geometry.stream0_written=geometry.stream0_written||prepared_geometry_writes_[Stream0Write];
        geometry.stream1_written=geometry.stream1_written||prepared_geometry_writes_[Stream1Write];
        geometry.program_written=geometry.program_written||prepared_geometry_writes_[ProgramWrite];
        geometry.animation_written=geometry.animation_written||prepared_geometry_writes_[AnimationWrite];
        ++counts.pass_commits;native_pass_diagnostics::note(native_pass_diagnostics::Event::PassCommitted);counts.items+=prepared_items_;
        if(prepared_runtime_role_pin_)++counts.runtime_role_accepted_pin_passes;
        ++counts.accepted_passes[begin_.raster.pass];counts.accepted_items[begin_.raster.pass]+=prepared_items_;return true;
    }
    bool finish(native_pass_api::Terminal& terminal)noexcept{
        if(!active_||!transport_)return false;
        // A post-acceptance failure cannot request original replay.
        if(!transport_->finish_pass(accepted_ticket_,terminal))return false;
        active_=false;++counts.terminal_handbacks;return true;
    }
};
}
