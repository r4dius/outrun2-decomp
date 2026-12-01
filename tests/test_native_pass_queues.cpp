#include "support/native_pass_queue_fixture.hpp"
#include "support/native_pass_reference_backend.hpp"
#include "render/d3d9_compact_packets.hpp"
#include "render/native_pass_uniforms.hpp"
#include "platform/render_worker_device.hpp"
#include "platform/render_worker_queue.hpp"
#include "render/d3d9_relay.hpp"
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

namespace {
// Oracle-only closed-journal derivative: never mutate an accepted journal or
// add a fixture hook to the producer/common engine. All non-seed fields survive.
class CarrySeedOracleEndpoint:public PcNativePassEndpoint<PcPassReferenceBackend<PassQueueDevice>> {
    using Base=PcNativePassEndpoint<PcPassReferenceBackend<PassQueueDevice>>;
    using A=native_pass_detail::Access;
    using R=native_course_api::Refusal;
    PcNativePassBuilder builder_;
    outrun::render::NativePassUniforms expected_uniforms_,poison_uniforms_;
    static native_pass_api::Begin poison(native_pass_api::Begin begin){
        begin.material_seed={};begin.material_seed.pixel_mode=0xdead0011u;
        begin.material_seed.logical_shader=0xdead0012u;begin.material_seed.bound_shader=0xdead0013u;
        begin.material_seed.valid=false;begin.material_seed.exposure_known=true;begin.material_seed.exposure_program=true;
        for(auto& t:begin.material_seed.texture_transform){t.source_slot.fill(73.f);t.type=0xdead0014u;t.mode=0xdead0015u;t.eye=0xdead0016u;}
        for(auto& s:begin.material_seed.source_stage){s.colour_count=4u;s.alpha_count=4u;
            for(auto& op:s.instruction)op={0xdead0021u,0xdead0022u,0xdead0023u,0xdead0024u};}
        for(auto& b:begin.material_seed.bump)b={0xdead0031u,0xdead0032u,0xdead0033u,0xdead0034u};
        begin.colours.packed.fill(0xdead0041u);for(auto& c:begin.colours.value)c.fill(91.f);
        begin.colours.pc_byte_scale=37.f;begin.colours.legacy_arcade_bytes=true;
        begin.geometry_seed.streams.fill(0xdead0051u);begin.geometry_seed.strides.fill(0xdead0052u);
        begin.geometry_seed.indices=0xdead0053u;begin.geometry_seed.vertex_shader=0xdead0054u;begin.geometry_seed.declaration=0xdead0055u;
        begin.raster.incoming.diffuse_alpha_override=0xdead0061u;
        return begin;
    }
public:
    using Base::Base;
    struct Prepared:Base::Prepared {std::shared_ptr<const PcNativePassJournal> poisoned;};
    bool poison_carry{};
    bool inspect_traversal_seed{},expected_traversal_restore{};
    std::uint64_t traversal_seed_policy_checks{};
    std::uint64_t poison_preflights{},poison_entries{},uniform_prologues{};
    R preflight(const PcNativePassJournal& journal,const Prediction* prior,Prepared& plan){
        if(inspect_traversal_seed&&A::begin(journal).seed_mode==native_pass_api::SeedMode::Seed){
            check(render_worker_thread(),"Captured seed probe did not execute on traversal");
            const auto& begin=A::begin(journal);
            check(begin.material_seed.restore_light_range==expected_traversal_restore&&
                begin.pixel_context.xbox_lighting==expected_traversal_restore,
                "Captured pixel policy and initial restore-light seed disagree");
            ++traversal_seed_policy_checks;
        }
        if(!poison_carry||A::begin(journal).seed_mode!=native_pass_api::SeedMode::Carry)
            return Base::preflight(journal,prior,plan);
        const auto begin=poison(A::begin(journal));
        if(!builder_.reset(begin,*A::endpoint(journal)))return R::OutOfMemory;
        std::uint32_t matrices=0u,rows=0u,overrides=0u,bindings=0u,palettes=0u;
        for(const auto& item:A::items(journal)){
            if(item.palette!=native_pass_api::None){matrices+=A::palettes(journal)[item.palette].matrices.count;++palettes;}
            rows+=item.colour_rows.count;overrides+=item.instance.override_count;bindings+=item.texture_bindings.count;
        }
        auto reason=builder_.reserve({std::uint32_t(A::owners(journal).size()),journal.size(),matrices,palettes,rows,overrides,bindings});
        if(reason!=R::None)return reason;
        for(std::uint32_t k=0;k<A::owners(journal).size();++k){std::uint32_t index=native_pass_api::None;
            reason=builder_.owner(A::owners(journal)[k],index);if(reason!=R::None)return reason;
            check(index==k,"Poison derivative changed an owner index");}
        for(auto item:A::items(journal)){
            const auto span=item.texture_bindings;
            reason=builder_.texture_bindings(span.count?A::bindings(journal).data()+span.first:nullptr,span.count,item.texture_bindings);
            if(reason!=R::None)return reason;
            native_pass_api::Span palette{};
            if(item.palette!=native_pass_api::None)palette=A::palettes(journal)[item.palette].matrices;
            reason=builder_.append(item,palette.count?A::matrices(journal).data()+palette.first:nullptr,palette.count,
                item.colour_rows.count?A::colours(journal).data()+item.colour_rows.first:nullptr,item.colour_rows.count);
            if(reason!=R::None)return reason;
        }
        reason=builder_.seal();if(reason!=R::None)return reason;
        plan.poisoned=builder_.journal();++poison_preflights;
        return Base::preflight(*plan.poisoned,prior,plan);
    }
    void enter(Prepared& plan,const native_pass_api::Begin& original)noexcept{
        const auto& begin=plan.poisoned?A::begin(*plan.poisoned):original;
        if(original.seed_mode==native_pass_api::SeedMode::Seed){expected_uniforms_.seed(original);poison_uniforms_.seed(begin);}
        else{
            expected_uniforms_.prologue(original);poison_uniforms_.prologue(begin);
            const auto expected=expected_uniforms_.ranges(96u),actual=poison_uniforms_.ranges(96u);
            for(unsigned k=0;k<expected.size();++k)check(expected[k].size==actual[k].size&&
                !std::memcmp(expected[k].data,actual[k].data,expected[k].size),"Carry poison changed actual Vulkan uniform prologue");
            if(plan.poisoned){
                // Positive liveness controls: foreign bump and luminance remain
                // genuine Carry inputs to the actual Vulkan packer.
                for(bool luminance:{false,true}){auto changed_begin=original;auto changed=expected_uniforms_;
                    if(luminance)changed_begin.foreign_pixel.luminance_stage0_to3[3u].offset^=0x00800000u;
                    else changed_begin.foreign_pixel.bump_stage3_to7[4u].m00^=0x00800000u;
                    changed.prologue(changed_begin);const auto ranges=changed.ranges(96u);bool differs=false;
                    for(unsigned k=0;k<expected.size();++k)differs=differs||std::memcmp(expected[k].data,ranges[k].data,expected[k].size)!=0;
                    check(differs,"Foreign Carry pixel input stopped affecting the actual Vulkan packer");
                }
            }
            ++uniform_prologues;
        }
        if(plan.poisoned)++poison_entries;
        Base::enter(plan,begin);
    }
    void release(Prepared& plan)noexcept{Base::release(plan);plan.poisoned.reset();}
};
struct CarrySeedOracleStack {
    using Backend=PcPassReferenceBackend<PassQueueDevice>;
    using Endpoint=CarrySeedOracleEndpoint;
    using Coordinator=outrun::render::NativePassTransport<Endpoint>;
    Backend backend;Endpoint endpoint;Coordinator transport;
    struct Discovery:native_course_api::Transport {
        Coordinator& pass;explicit Discovery(Coordinator& value):pass(value){}
        native_pass_api::PassTransport* native_pass_transport()noexcept override{return &pass;}
        using R=native_course_api::Refusal;
        R register_owner(std::shared_ptr<const PcNativeCourseBank>,const std::vector<native_course_api::MaterialProgram>&,native_course_api::Registration&)override{return R::UnsupportedProgram;}
        R reserve(native_course_api::Owner,const native_course_api::Context&,unsigned,native_course_api::Ticket&)noexcept override{return R::UnsupportedPass;}
        bool commit(native_course_api::Ticket,const native_course_api::Instance*,unsigned)noexcept override{return false;}
        void cancel(native_course_api::Ticket)noexcept override{}
        void retire(native_course_api::Owner)override{}
    } discovery;
    CarrySeedOracleStack(PassQueueDevice& device,PcFlushContext& context):backend(device,context),endpoint(backend),transport(endpoint),discovery(transport){}
};
using Stack=CarrySeedOracleStack;
const pmt_records::DrawEntry& source_entry(const std::array<unsigned,15>& words){return *reinterpret_cast<const pmt_records::DrawEntry*>(words.data());}
pmt_records::DrawEntry& source_entry(std::array<unsigned,15>& words){return *reinterpret_cast<pmt_records::DrawEntry*>(words.data());}
struct Cleanup {
    PcSceneRenderer& scene;PassQueueDevice& device;Stack& stack;
    ~Cleanup(){device.recording=false;scene.globals().native_pass_scratch.reset();stack.transport.detach();device.transport=nullptr;}
};
unsigned same_cpu_semantics(PassQueueDevice& device,PcRenderGlobals& globals,Cpu actual,const Cpu& expected){
    // Locate precisely ShaderState.pixel_shader through the real overlay, not
    // by matching an arbitrary integer value elsewhere in the CPU snapshot.
    const auto* shader_word=&globals.shader().pixel_shader;bool identified=false;unsigned expected_logical{},actual_logical{};
    for(std::size_t r=0;r<globals.ranges.size();++r){const auto& words=globals.ranges[r].words;
        const auto address=reinterpret_cast<std::uintptr_t>(shader_word),first=reinterpret_cast<std::uintptr_t>(words.data());
        if(address<first||address-first>=words.size()*sizeof(unsigned))continue;
        const auto word=(address-first)/sizeof(unsigned);check((address-first)%sizeof(unsigned)==0u,"Logical shader field is unaligned");
        identified=true;
        expected_logical=expected.words.at(r).at(word);actual_logical=actual.words.at(r).at(word);
        if(actual.words.at(r).at(word)!=expected.words.at(r).at(word)&&
            pass_queue_same_pixel_identity(device,expected.words[r][word],actual.words[r][word],"cpu_logical_ps",~std::size_t{0}))
            actual.words[r][word]=expected.words[r][word];
        break;
    }
    check(identified,"Logical shader field is outside named CPU overlay");
    const auto exposure=[](const Cpu& value){
        render_state::PixelPipeline pipeline;std::memcpy(&pipeline,value.words.at(3u).data(),sizeof pipeline);bool derived=false;
        for(unsigned k=0;k<(pipeline.block.slots&15u)&&k<9u;++k)
            derived=derived||enhancements::sky_glow_exposure_op(pipeline.block.alpha_op[k],pipeline.block.alpha_arg[k]);
        if(value.auxiliary[5u])check(bool(value.auxiliary[4u])==derived,"Known exposure cache contradicts actual linked block");
        return value.auxiliary[5u]?bool(value.auxiliary[4u]):derived;
    };
    check(exposure(actual)==exposure(expected),"Final exposure program meaning changed");
    // Only the implementation cache's known/value representation may differ;
    // its derived meaning is independently checked above.
    actual.auxiliary[4u]=expected.auxiliary[4u];actual.auxiliary[5u]=expected.auxiliary[5u];
    render_state::PixelPipeline a_pixel,e_pixel;
    std::memcpy(&a_pixel,actual.words.at(3u).data(),sizeof a_pixel);std::memcpy(&e_pixel,expected.words.at(3u).data(),sizeof e_pixel);
    unsigned inactive_colour_stages=0u;
    for(unsigned s=0;s<3u;++s){const auto& a=a_pixel.stage[s];const auto& e=e_pixel.stage[s];
        if(a.colour_count!=e.colour_count||a.alpha_count!=e.alpha_count||a.colour_count>9u||a.alpha_count>9u||
           a_pixel.colour_mode[s]!=e_pixel.colour_mode[s]||a_pixel.alpha_mode[s]!=e_pixel.alpha_mode[s]||a_pixel.texture[s].bound!=e_pixel.texture[s].bound)continue;
        for(unsigned k=e.colour_count;k<9u;++k){
            const auto entry_offset=offsetof(render_state::PixelPipeline,stage)+s*sizeof(render_state::CombinerStage)+
                offsetof(render_state::CombinerStage,entry)+k*sizeof(render_state::CombinerEntry);
            for(const auto field:std::array<std::pair<const char*,std::size_t>,2>{{{"colour_op",offsetof(render_state::CombinerEntry,colour_op)},
                    {"colour_arg",offsetof(render_state::CombinerEntry,colour_arg)}}}){
                const auto word=(entry_offset+field.second)/sizeof(unsigned);
                if(actual.words[3u][word]==expected.words[3u][word])continue;
                std::printf("CPU_INACTIVE_COLOUR stage=%u entry=%u field=%s colour_count=%u alpha_count=%u colour_mode=%u alpha_mode=%u bound=%u expected=%08x actual=%08x\n",
                    s,k,field.first,e.colour_count,e.alpha_count,e_pixel.colour_mode[s],e_pixel.alpha_mode[s],e_pixel.texture[s].bound,
                    expected.words[3u][word],actual.words[3u][word]);
                actual.words[3u][word]=expected.words[3u][word];inactive_colour_stages|=1u<<s;
            }
        }
    }
    if(!same(actual,expected)){
        pass_queue_pixel_state_diagnostic(expected,"expected");pass_queue_pixel_state_diagnostic(actual,"actual");
        const auto logical_tokens=[&](unsigned handle,const char* label){const auto tokens=device.pixel_tokens(handle);
            const auto digest=tokens.empty()?0u:pc_adler32_43a6f0(reinterpret_cast<const std::uint8_t*>(tokens.data()),tokens.size()*sizeof(unsigned));
            std::fprintf(stderr,"CPU_LOGICAL_PROGRAM label=%s raw_handle=%u live=%u token_words=%zu adler32=%08x\n",label,handle,
                unsigned(device.pass_live_handle(handle)),tokens.size(),digest);};
        logical_tokens(expected_logical,"expected");logical_tokens(actual_logical,"actual");
        for(std::size_t r=0;r<actual.words.size();++r)for(std::size_t w=0;w<actual.words[r].size();++w)
            if(actual.words[r][w]!=expected.words[r][w]){
                std::fprintf(stderr,"CPU_DIFF range=%zu word=%zu expected=%08x actual=%08x\n",r,w,expected.words[r][w],actual.words[r][w]);
                check(false,"Final source CPU words changed");}
        check(false,"Final source CPU auxiliary state changed");
    }
    return inactive_colour_stages;
}

struct ColourActivationObservation {bool valid{};Cpu expected,actual;PcSurfaceDeviceSnapshot expected_device,actual_device;};
void colour_activation_control(PcFlushContext& context,PassQueueDevice& device,const ColourActivationObservation& observation,const char* corpus){
    if(!observation.valid){std::printf("CPU_COLOUR_ACTIVATION corpus=%s observed=0\n",corpus);return;}
    auto& globals=context.g;const auto saved_cpu=cpu(globals);PcSurfaceDeviceSnapshot saved_device;saved_device.capture(device);
    struct Restore {PcRenderGlobals& globals;PassQueueDevice& device;const Cpu& cpu;const PcSurfaceDeviceSnapshot& image;
        ~Restore(){pass_queue_restore_cpu(globals,cpu);image.apply(device);}} restore{globals,device,saved_cpu,saved_device};
    struct Result {render_state::PixelPipeline pixel;std::vector<unsigned> tokens;std::array<unsigned,4> output{};};
    const auto leg=[&](const Cpu& source,const PcSurfaceDeviceSnapshot& image,bool explicit_colour){
        pass_queue_restore_cpu(globals,source);image.apply(device);PcRenderStageOps ops{context};
        if(explicit_colour)ops.colour_40b710(1u,0x090c0000u,0xc0u);else ops.mode_40b800(1u,4u);
        auto& pixel=globals.pixel_for_render();check(pixel.stage[1u].colour_count==1u&&pixel.dirty==1u,"Actual source setter did not activate and dirty stage1");
        check(pixel.stage[1u].entry[0u].colour_op==0x090c0000u&&pixel.stage[1u].entry[0u].colour_arg==0xc0u,"Actual source setter exposed an old inactive colour");
        pc_pixel_program_build_block(pixel,globals.shader().skip_final());Result result;result.pixel=pixel;
        result.tokens=pc_pixel_program_tokens(pixel,globals.pixel_variant);check(!result.tokens.empty(),"Activation source linker returned no code");
        PcShaderProgram program;check(pc_shader_split(result.tokens.data(),program),"Activation source code is not recognized");
        std::array<pc_shader::V4,8> constants;std::memcpy(constants.data(),image.material.constants.data(),sizeof constants);
        pc_shader::PsSampling sampling;
        sampling.sample=[](int stage,const pc_shader::V4& value){return pc_shader::v4(.25f+float(stage)*.0625f,value.x*.5f+.25f,value.y*.25f+.5f,.75f);};
        sampling.bump=[](int){return std::array<float,4>{1.f,0.f,0.f,1.f};};sampling.luminance=[](int){return std::array<float,2>{1.f,0.f};};
        pc_shader::V4 output;
        if(program.version==0xffff0104u){pc_shader::Ps14State state;state.PC=constants.data();state.io=&sampling;
            for(unsigned k=0;k<6u;++k){state.R[k]=pc_shader::v4(.125f*float(k+1u));state.T[k]=pc_shader::v4(.25f,.5f,.75f,1.f);}
            state.VC[0]=pc_shader::v4(.25f,.5f,.75f,.875f);state.VC[1]=pc_shader::v4(.125f,.25f,.375f,.5f);
            pc_shader_run_ps14(program,state);output=state.R[0u];
        }else{check(program.version>=0xffff0101u&&program.version<=0xffff0103u,"Activation source shader version unsupported");
            pc_shader::Ps11State state;state.PC=constants.data();state.io=&sampling;
            for(unsigned k=0;k<4u;++k)state.T[k]=state.TC[k]=pc_shader::v4(.25f,.5f,.75f,1.f);
            state.R[0]=pc_shader::v4(.125f);state.R[1]=pc_shader::v4(.25f);
            state.VC[0]=pc_shader::v4(.25f,.5f,.75f,.875f);state.VC[1]=pc_shader::v4(.125f,.25f,.375f,.5f);
            pc_shader_run_ps11(program,state);output=state.R[0u];
        }
        std::memcpy(result.output.data(),&output,sizeof output);return result;
    };
    for(bool explicit_colour:{false,true}){const auto expected=leg(observation.expected,observation.expected_device,explicit_colour);
        const auto actual=leg(observation.actual,observation.actual_device,explicit_colour);
        check(expected.pixel.stage[1u].colour_count==actual.pixel.stage[1u].colour_count&&expected.pixel.alpha_mode[1u]==actual.pixel.alpha_mode[1u]&&
            expected.pixel.colour_mode[1u]==actual.pixel.colour_mode[1u]&&expected.pixel.dirty==actual.pixel.dirty,"Activation source cache/mode state changed");
        check(!std::memcmp(&expected.pixel.block,&actual.pixel.block,sizeof expected.pixel.block),"Activation built block changed");
        check(expected.tokens==actual.tokens&&expected.output==actual.output,"Activation full source code/output changed");
        std::printf("CPU_COLOUR_ACTIVATION corpus=%s observed=1 method=%s actual_setter=1 active_count=1 block_equal=1 full_code_equal=1 pixel_output_equal=1 words=%zu\n",
            corpus,explicit_colour?"colour_40b710":"mode_40b800",expected.tokens.size());
    }
}
void closure_report(PcNativePassProducer& work,const char* corpus,unsigned tag){
    const auto& report=work.closure_report();
    std::printf("PASS_CLOSURE corpus=%s tag=%u status=%s states=%llu programs=%llu stage_programs=%llu transitions=%llu material_steps=%llu units=%llu refused_units=%llu failed_state=%llu failed_unit=%llu failed_material=%u\n",
        corpus,tag,pc_pass_closure_status_name(report.status),(unsigned long long)report.states,(unsigned long long)report.programs,
        (unsigned long long)report.stage_programs,(unsigned long long)report.transitions,(unsigned long long)report.material_steps,
        (unsigned long long)report.units,(unsigned long long)report.refused_units,(unsigned long long)report.failure_state,
        (unsigned long long)report.failure_unit,report.failure_material);
    for(const auto& refusal:work.closure_unit_refusals())
        std::printf("PASS_CLOSURE_REFUSED resource=%u object=%u mesh=%u pass=%u material=%u reason=%u\n",
            refusal.resource,refusal.object,refusal.mesh,refusal.pass,refusal.material,unsigned(refusal.reason));
}
enum class Trial {Normal,PrepareRefusal,CommitRefusal,AlphaRefusal,SourceColour,Alternative,Empty,ZeroAlpha,CarrySeedPoison};
std::uint32_t runtime_role_owner_control(PcSceneRenderer& scene,PassQueueDevice& device,Stack& stack){
    auto& context=scene.flush_context();auto& globals=scene.globals();auto& work=*globals.native_pass_scratch;
    const auto saved=globals.w(0x8a89f4u);
    const auto texture=device.create_texture(1u,1u,1u,0u,21u,0u);
    check(texture&&device.pass_live_handle(texture),"Runtime-role source handle was not created");
    globals.w(0x8a89f4u)=texture;
    check(work.prepare_runtime_texture_roles(context,stack.transport),"Cold named runtime-role publication failed");
    const auto publications=work.counts.runtime_role_publications,preparations=work.counts.runtime_role_preparations;
    const auto registrations=stack.backend.stats.registered;
    check(work.prepare_runtime_texture_roles(context,stack.transport)&&work.counts.runtime_role_publications==publications&&
        work.counts.runtime_role_preparations==preparations&&stack.backend.stats.registered==registrations,
        "Unchanged runtime roles republished instead of reusing their exact key");
    device.release(texture); // Only the role publication now owns this logical handle.
    check(device.pass_live_handle(texture),"Role publication did not retain the caller's released logical handle");
    globals.w(0x8a89f4u)=saved;
    check(work.prepare_runtime_texture_roles(context,stack.transport),"Runtime-role replacement publication failed");
    check(!device.pass_live_handle(texture),"Unused replaced runtime-role owner retained a logical handle");
    // This explicit synthetic role remains through the paired source queues,
    // so the actual Builder extra-owner path cannot silently remain untested.
    // Both source paths receive the same global; no asset/table bytes change.
    const auto cube=device.create_cube_texture(1u,1u,0u,21u,0u);
    check(cube&&device.pass_live_handle(cube),"Synthetic retained runtime role was not created");
    globals.w(0x8a89f4u)=cube;
    check(work.prepare_runtime_texture_roles(context,stack.transport),"Retained synthetic role publication failed");
    device.release(cube);check(device.pass_live_handle(cube),"Retained synthetic role lost its logical owner");
    std::printf("RUNTIME_ROLE_CONTROL actual_producer=1 zero_geometry_owner=1 exact_key_reused=1 caller_release_survived=1 replaced_unused_handle_released=1 synthetic_named_role_for_paired_queues=1 physical_gpu_proof=0\n");
    return saved;
}
void pair(PcSceneRenderer& scene,PassQueueDevice& device,Stack& stack,QueueInput input,
        const char* corpus,unsigned round,Trial trial,ColourActivationObservation* activation=nullptr){
    auto& context=scene.flush_context();auto& globals=scene.globals();
    if(trial==Trial::ZeroAlpha){bool found=false;
        for(unsigned k=0;k<input.queue.count&&!found;++k){auto candidate=source_entry(input.queue.entries[k]);auto* bank=context.bank(candidate.resource);if(!bank)continue;
            const auto flags=pmt_u32(bank->system,candidate.node);if(!(flags&1u)||(flags&2u)||candidate.flags||candidate.morph_target||candidate.palette_count!=1u)continue;
            candidate.pass=0u;const auto selected=pc_pass_select_source(*bank,candidate,flags);if(!selected.mesh)continue;
            bool emitted=false;for(const auto& draw:selected.mesh->draws[0u]){const auto& material=selected.object->materials[draw.material];
                emitted=emitted||(material.declaration_known&&draw.stride==material.declaration_bytes&&
                    !(draw.stride==36u&&material.material_program.material.unknown44[3]==enhancements::PcHiddenFoliageTag));}
            if(!emitted)continue;const auto words=input.queue.entries[k];input.queue.entries.assign(1u,words);input.queue.count=1u;input.order.assign(1u,0u);found=true;
        }
        check(found,"No actual opaque-only source record for zero-alpha trial");
        render_state::PassRecord opaque{1u,0u,1u,0x80u,1u,15u},alpha{1u,1u,0u,17u,0u,3u};
        std::memcpy(input.passes.data(),&opaque,sizeof opaque);std::memcpy(input.passes.data()+6u,&alpha,sizeof alpha);
    }
    pass_queue_setup(scene,device,input);context.persistent_course_allowed=true;
    g_native_scene_submission=true;scene.prepare_native_pass_resources();
    auto& work=*globals.native_pass_scratch;closure_report(work,corpus,input.tag);
    check(work.closure_report().status==PcPassClosureStatus::Complete,"Explicit load closure is incomplete; no complete-pass qualification");
    auto saved_provider=context.colour_alt;
    if(trial==Trial::Alternative){
        const auto target=source_entry(input.queue.entries.at(0u)).resource;
        context.colour_alt=[target](unsigned,unsigned,unsigned,unsigned& out){out=target<<16u;return true;};
        for(auto& words:input.queue.entries)source_entry(words).colour_list=1u;
    }
    PcPmtResources* changed_bank=nullptr;unsigned changed_offset{},old_word{};
    if(trial==Trial::SourceColour){
        for(const auto& words:input.queue.entries){const auto& e=source_entry(words);auto* bank=context.bank(e.resource);if(!bank||!bank->native_pass_source)continue;
            auto candidate=e;candidate.pass=0u;auto selected=pc_pass_select_source(*bank,candidate,pmt_u32(bank->system,e.node));
            if(!selected.mesh||selected.mesh->draws[0u].empty())continue;
            const auto material=selected.mesh->draws[0u].front().material;const auto colour=selected.object->materials[material].material_program.material.colour_index;
            changed_bank=bank;changed_offset=selected.object->header.colours+colour*0x48u+0xcu;old_word=pmt_u32(bank->system,changed_offset);
            bank->view().put32(changed_offset,render_state::bits(.375f));input.queue.undo.push_back({e.resource,changed_offset,old_word});break;
        }
        check(changed_bank,"No owned source-colour occurrence for override trial");
    }
    if(trial==Trial::Empty)input.queue.count=0u;
    const auto before_cpu=cpu(globals);PcSurfaceDeviceSnapshot before_device;before_device.capture(device);
    auto reference=input.queue;device.draws.clear();device.recording=true;device.cpu_per_draw=false;g_native_scene_submission=false;
    render_queue_flush_405890(context,reference,input.order);
    device.recording=false;auto expected=std::move(device.draws);const auto expected_cpu=cpu(globals);
    PcSurfaceDeviceSnapshot expected_device;expected_device.capture(device);
    pass_queue_restore_cpu(globals,before_cpu);before_device.apply(device);
    // The inner 405890 leaves reverse undo to its outer owner. Pin the
    // effective source input explicitly so both paths consume identical bytes.
    if(changed_bank){changed_bank->view().put32(changed_offset,render_state::bits(.375f));
        check(pmt_u32(changed_bank->system,changed_offset)==render_state::bits(.375f),"Paired effective source-colour input changed");}
    stack.backend.force_prepare_refusal=trial==Trial::PrepareRefusal;stack.backend.force_commit_refusal=trial==Trial::CommitRefusal;
    stack.backend.refuse_pass=trial==Trial::AlphaRefusal?1u:~0u;
    stack.endpoint.poison_carry=trial==Trial::CarrySeedPoison;
    const auto prior_poison_preflights=stack.endpoint.poison_preflights,prior_poison_entries=stack.endpoint.poison_entries;
    const auto prior_uniform_prologues=stack.endpoint.uniform_prologues;
    const auto prior=work.counts;const auto prior_backend=stack.backend.stats;
    const auto prior_boundary=stack.transport.boundary_counts();
    std::array<std::uint64_t,2> source_items{};
    for(unsigned position=0;position<input.queue.count;++position){
        const auto& entry=source_entry(input.queue.entries.at(input.order.at(position)));
        const auto* bank=scene.bank_resources(entry.resource);check(bank,"Owned source bank missing from item census");
        const auto flags=pmt_u32(bank->system,entry.node);
        for(unsigned pass=0;pass<2u;++pass)if(flags&(1u<<pass))++source_items[pass];
    }
    auto actual=input.queue;device.draws.clear();device.recording=true;device.cpu_per_draw=false;g_native_scene_submission=true;
    render_queue_flush_405890(context,actual,input.order);
    device.recording=false;stack.backend.force_prepare_refusal=stack.backend.force_commit_refusal=false;stack.backend.refuse_pass=~0u;
    stack.endpoint.poison_carry=false;
    const auto actual_cpu=cpu(globals);PcSurfaceDeviceSnapshot actual_device;actual_device.capture(device);
    const auto opaque=work.counts.accepted_passes[0u]-prior.accepted_passes[0u];
    const auto alpha=work.counts.accepted_passes[1u]-prior.accepted_passes[1u];
    const auto handbacks=work.counts.terminal_handbacks-prior.terminal_handbacks;
    const auto entered=stack.backend.stats.enters-prior_backend.enters,left=stack.backend.stats.leaves-prior_backend.leaves;
    const auto native_draws=stack.backend.stats.gpu_draws-prior_backend.gpu_draws;
    const auto empty_gathers=work.counts.empty_gather_refusals-prior.empty_gather_refusals;
    const auto boundary=stack.transport.boundary_counts();
    std::printf("PASS_PAIR corpus=%s round=%u tag=%u trial=%u original_gpu_draws=%zu opaque=%llu alpha=%llu accepted_items0=%llu accepted_items1=%llu source_steps=%llu native_gpu_draws=%llu skips=%llu entries=%llu exits=%llu handbacks=%llu drains=%llu registration_drains=%llu catalog_drains=%llu finish_drains=%llu retire_calls=%llu retire_drains=%llu retire_inside_finish=%llu retire_with_accepted=%llu retire_with_pending=%llu detach_drains=%llu\n",
        corpus,round,input.tag,unsigned(trial),expected.size(),(unsigned long long)opaque,(unsigned long long)alpha,
        (unsigned long long)(work.counts.accepted_items[0u]-prior.accepted_items[0u]),(unsigned long long)(work.counts.accepted_items[1u]-prior.accepted_items[1u]),
        (unsigned long long)(stack.backend.stats.source_steps-prior_backend.source_steps),(unsigned long long)native_draws,
        (unsigned long long)(stack.backend.stats.skips-prior_backend.skips),(unsigned long long)entered,(unsigned long long)left,
        (unsigned long long)handbacks,(unsigned long long)(stack.backend.stats.drains-prior_backend.drains),
        (unsigned long long)(boundary.registration_drains-prior_boundary.registration_drains),
        (unsigned long long)(boundary.catalog_drains-prior_boundary.catalog_drains),
        (unsigned long long)(boundary.finish_drains-prior_boundary.finish_drains),
        (unsigned long long)(boundary.retire_calls-prior_boundary.retire_calls),
        (unsigned long long)(boundary.retire_drains-prior_boundary.retire_drains),
        (unsigned long long)(boundary.retire_inside_finish-prior_boundary.retire_inside_finish),
        (unsigned long long)(boundary.retire_with_accepted_work-prior_boundary.retire_with_accepted_work),
        (unsigned long long)(boundary.retire_with_pending-prior_boundary.retire_with_pending),
        (unsigned long long)(boundary.detach_drains-prior_boundary.detach_drains));
    std::fflush(stdout);
    std::printf("PASS_EMPTY_GATHER corpus=%s round=%u tag=%u trial=%u source_items0=%llu source_items1=%llu early_refusals=%llu original_queue_state_compared=1\n",
        corpus,round,input.tag,unsigned(trial),(unsigned long long)source_items[0u],(unsigned long long)source_items[1u],(unsigned long long)empty_gathers);
    const auto sealed_items=work.counts.sealed_direct_items-prior.sealed_direct_items;
    const auto committed_items=work.counts.items-prior.items;
    check(sealed_items>=committed_items,"Committed source items bypassed direct Builder construction");
    std::printf("PASS_PRODUCER_LAYERS corpus=%s round=%u tag=%u trial=%u sealed_direct_items=%llu committed_direct_items=%llu preparation_flag_primitives=%llu pending_records=0 commit_primitive_walks=0 retained_source_item_bytes=%zu journal_item_bytes=%zu\n",
        corpus,round,input.tag,unsigned(trial),(unsigned long long)sealed_items,(unsigned long long)committed_items,
        (unsigned long long)(work.counts.sealed_flag_primitives-prior.sealed_flag_primitives),sizeof(PcNativePassSourceItem),sizeof(native_pass_api::Item));
    if((opaque||alpha)&&actual_cpu.words.at(3u)!=expected_cpu.words.at(3u)){
        // Oracle-only read of the engine's completed cumulative state. The
        // current terminal reader ignores Prepared and does not drain/execute.
        Stack::Endpoint::Prepared probe;native_pass_api::Terminal terminal;stack.endpoint.terminal(probe,terminal);
        const auto& stage=terminal.material.source_stage[1u];const auto& first=stage.instruction[0u];
        std::fprintf(stderr,"CPU_TERMINAL_STAGE stage=1 colours=%u alphas=%u c0=%08x ca0=%08x a0=%08x aa0=%08x stage_write_mask=%08x\n",
            stage.colour_count,stage.alpha_count,first.colour_op,first.colour_arg,first.alpha_op,first.alpha_arg,terminal.material.source_stage_write_mask);
    }
    pass_queue_same_gpu_draws(device,expected,device.draws);
    const auto inactive_colours=same_cpu_semantics(device,globals,actual_cpu,expected_cpu);
    if(activation&&!activation->valid&&(inactive_colours&2u)){
        render_state::PixelPipeline pixel;std::memcpy(&pixel,expected_cpu.words[3u].data(),sizeof pixel);
        if(pixel.mode==0u&&pixel.stage[1u].colour_count==0u&&pixel.colour_mode[1u]==3u){
            activation->valid=true;activation->expected=expected_cpu;activation->actual=actual_cpu;
            activation->expected_device=expected_device;activation->actual_device=actual_device;
        }
    }
    if(expected_device.material.shader!=actual_device.material.shader&&
        pass_queue_same_pixel_identity(device,expected_device.material.shader,actual_device.material.shader,"queue_cleanup_bound_ps",~std::size_t{0}))
        actual_device.material.shader=expected_device.material.shader;
    if(!same(actual_device,expected_device))pass_queue_gpu_state_diff(expected_device,actual_device,~std::size_t{0},"queue_cleanup");
    check(same(actual_device,expected_device),"Final GPU-facing queue cleanup changed");
    check(actual.entries==reference.entries&&actual.matrices==reference.matrices&&actual.count==reference.count,"Original queue state/order changed");
    if(trial==Trial::PrepareRefusal||trial==Trial::CommitRefusal||trial==Trial::Empty)
        check(!opaque&&!alpha&&!native_draws&&!entered&&!handbacks,"Refused/empty request emitted a native prefix");
    else{
        const auto wanted_opaque=input.queue.count&&input.passes[0u]&&source_items[0u]?1u:0u;
        const auto wanted_alpha=trial!=Trial::AlphaRefusal&&input.queue.count&&input.passes[6u]&&source_items[1u]?1u:0u;
        check(opaque==wanted_opaque&&alpha==wanted_alpha,"Whole original pass was not completely accepted");
        check(entered==opaque+alpha&&left==entered,"Native entry/exit occurred at an owner/item boundary");
        check(handbacks==(entered?1u:0u),"Opaque-to-alpha introduced an extra terminal handback");
        if(trial!=Trial::AlphaRefusal)check(native_draws==expected.size(),"Complete native pass did not emit all original GPU draws");
        if(trial==Trial::ZeroAlpha){
            check(opaque==1u&&!alpha&&empty_gathers==1u,"Empty alpha gather did not refuse to the complete original alpha path");
            check(work.counts.accepted_items[1u]==prior.accepted_items[1u],"Opaque-only source emitted alpha instances");
            check(expected.size()>0u&&actual_device.material.render[d3d9::RS_COLORWRITEENABLE]==3u&&actual_device.material.render[d3d9::RS_ALPHAREF]==17u,
                "Zero-alpha pass prologue did not win final colour-write/reference");
        }
        if(trial==Trial::CarrySeedPoison){
            check(opaque==1u&&alpha==1u&&stack.endpoint.poison_preflights-prior_poison_preflights==1u&&
                stack.endpoint.poison_entries-prior_poison_entries==1u&&stack.endpoint.uniform_prologues-prior_uniform_prologues==1u,
                "Actual complete opaque-to-alpha Carry poison path was not exercised");
            std::printf("PASS_CARRY_SEED_POISON corpus=%s preflights=1 entries=1 actual_common_engine=1 immutable_derivative=1 per_dip_final_state_equal=1 actual_vulkan_prologue_equal=1 foreign_bump_live=1 foreign_luminance_live=1 physical_gpu_proof=0\n",corpus);
        }
    }
    if(changed_bank)changed_bank->view().put32(changed_offset,old_word);
    context.colour_alt=std::move(saved_provider);
}
#include "worker_async_controls.inc"
#include "worker_relay_controls.inc"

void run_corpus(const char* root,const char* queue,const char* arcade,bool converted,PcPassClosureLimits limits){
    PassQueueDevice device;PcSceneRenderer scene(device);auto& context=scene.flush_context();auto& globals=scene.globals();device.globals=&globals;
    Stack stack(device,context);device.transport=&stack.discovery;Cleanup cleanup{scene,device,stack};
    std::vector<QueueInput> queues;
    if(converted)pass_queue_add_converted(scene,queues,root,arcade);
    else{pass_queue_load_corpus(scene,root);queues=inputs(queue,0u);}
    pass_queue_entry_census(queues);
    context.colour_alt=[](unsigned,unsigned,unsigned,unsigned& out){out=PcSceneNone;return false;};
    globals.w(0x740c9cu)=1u;auto& transform=globals.transform();transform.light_enabled[0]=1u;transform.light[0].type=3u;
    transform.light[0].direction[0]=render_state::bits(-.5416927f);transform.light[0].direction[1]=render_state::bits(-.6427743f);transform.light[0].direction[2]=render_state::bits(.5416736f);
    globals.animation_values={.125f,1.375f,2.625f,3.875f};for(unsigned k=0;k<4u;++k)globals.animation().table[16u+2u*k]={0u,1u,k};
    for(auto& input:queues){pass_queue_setup(scene,device,input);auto warm=input.queue;g_native_scene_submission=false;render_queue_flush_405890(context,warm,input.order);}
    globals.native_pass_scratch=std::make_shared<PcNativePassProducer>();globals.native_pass_scratch->closure_limits(limits);
    const auto saved_runtime_cube=runtime_role_owner_control(scene,device,stack);
    ColourActivationObservation activation;
    for(unsigned round=0;round<3u;++round)for(const auto& input:queues)pair(scene,device,stack,input,converted?"converted":"captured-PC",round,Trial::Normal,&activation);
    check(!queues.empty(),"Actual source corpus empty");
    const auto stress=std::max_element(queues.begin(),queues.end(),[](const auto& a,const auto& b){return a.queue.count<b.queue.count;});
    for(auto trial:{Trial::PrepareRefusal,Trial::CommitRefusal,Trial::AlphaRefusal,Trial::SourceColour,Trial::Alternative,Trial::Empty,Trial::ZeroAlpha,Trial::CarrySeedPoison})
        pair(scene,device,stack,*stress,converted?"converted":"captured-PC",3u,trial);
    colour_activation_control(context,device,activation,converted?"converted":"captured-PC");
    worker_async_controls(scene,device,stack,*stress,converted?"converted":"captured-PC");
    const auto& count=globals.native_pass_scratch->counts;
    check(count.runtime_role_accepted_pin_passes==count.accepted_passes[0u]+count.accepted_passes[1u]&&count.runtime_role_accepted_pin_passes,
        "Runtime-role publication was not pinned exactly once per accepted complete pass");
    std::printf("PASS_PREPARATION corpus=%s batches=%llu banks=%llu failures=%llu elapsed_ns=%llu role_preparations=%llu role_publications=%llu role_failures=%llu role_elapsed_ns=%llu role_accepted_pin_passes=%llu\n",converted?"converted":"captured-PC",
        (unsigned long long)count.preparation_batches,(unsigned long long)count.preparation_banks,
        (unsigned long long)count.preparation_failures,(unsigned long long)count.preparation_nanoseconds,
        (unsigned long long)count.runtime_role_preparations,(unsigned long long)count.runtime_role_publications,
        (unsigned long long)count.runtime_role_failures,(unsigned long long)count.runtime_role_nanoseconds,
        (unsigned long long)count.runtime_role_accepted_pin_passes);
    globals.w(0x8a89f4u)=saved_runtime_cube;
}
}
int main(int argc,char** argv){try{
    check((argc==4||argc==7)&&exe_image_loaded(),"Usage: test_pass_queues <owned-PC-root> <captured-queue> <owned-arcade-root> [states programs transitions]; OR2_EXE required");
    driving::pc_d3dx_select_cpu_profile(driving::PcD3dxCpuProfile::ReferenceSse);
    g_native_course_preparation=g_native_course_submission=g_native_course_materials=g_native_scene_submission=false;
    g_surface_batches=g_static_material_control=g_prepared_original_recipes=g_object_constants_lazy=false;
    g_ordered_material_programs=g_ordered_material_validate=false;g_render_cpu_fast=g_render_prepared_fast=g_render_cpu_shape_fast=true;
    g_render_cpu_layers_fast=false;g_race_mapping_revision_fast=true;outrun::render::g_relay_compact_packets=true;
    runtime_attribution_set(false);pc_perf_enabled().store(false);
    enhancements::set_tweak(enhancements::Tweak::ArcadeModels,false);enhancements::set_tweak(enhancements::Tweak::XboxLighting,true);
    enhancements::set_tweak(enhancements::Tweak::SkyGlow,true);enhancements::set_tweak_anisotropy(0u);
    PcPassClosureLimits limits{8192u,4096u,8000000u};
    if(argc==7)limits={std::strtoull(argv[4],nullptr,10),std::strtoull(argv[5],nullptr,10),std::strtoull(argv[6],nullptr,10)};
    std::printf("PASS_LIMITS states=%llu programs=%llu transitions=%llu host_oracle_only=1 controlled_provider_no_alternates=1\n",
        (unsigned long long)limits.states,(unsigned long long)limits.programs,(unsigned long long)limits.transitions);
    run_corpus(argv[1],argv[2],argv[3],false,limits);g_native_scene_submission=false;
    run_corpus(argv[1],argv[2],argv[3],true,limits);
    for(bool converted:{false,true})for(unsigned mode=0u;mode<6u;++mode)
        worker_relay_control::run(argv[1],argv[2],argv[3],converted,mode,limits);
    std::printf("PASS whole-pass paired source queue oracle checks=%llu\n",(unsigned long long)checks);return 0;
}catch(const std::exception& error){std::fprintf(stderr,"FAIL whole-pass paired source queue oracle: %s\n",error.what());return 1;}}
