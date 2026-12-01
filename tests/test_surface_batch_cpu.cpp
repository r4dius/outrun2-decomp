// Exercise the real queue/material/world state machine with owned coast data.
#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/pc_surface_batch_family.hpp"
#include "platform/pc_surface_batch_runtime.hpp"
#include "platform/draw_workload_census.hpp"
#include "platform/retail_asset_store.hpp"
#include "platform/structural_cpu_trials.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/arcade_models.hpp"
#include "system/exe_image.hpp"
#include "render/d3d9_relay.hpp"
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <fstream>
using namespace outrun;
namespace {
unsigned checks;
void check(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
using namespace platform;
using namespace platform::pmt_records;
const std::array<float,16> Identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
struct Device:PcSoftD3D9Device {
    Device():PcSoftD3D9Device(64,64){count_only=true;}
    unsigned draws{};
    unsigned surface_attempts{},fail_on_draw{};
    unsigned geometry_io{};
    std::uint32_t create_vertex_buffer(std::uint32_t n,std::uint32_t a,std::uint32_t b,std::uint32_t c)override{
        ++geometry_io;return PcSoftD3D9Device::create_vertex_buffer(n,a,b,c);}
    std::uint32_t create_index_buffer(std::uint32_t n,std::uint32_t a,std::uint32_t b,std::uint32_t c)override{
        ++geometry_io;return PcSoftD3D9Device::create_index_buffer(n,a,b,c);}
    std::uint32_t create_vertex_shader(const std::uint32_t* words)override{++geometry_io;return PcSoftD3D9Device::create_vertex_shader(words);}
    std::uint32_t create_vertex_declaration(const PcVertexElement* elements)override{++geometry_io;return PcSoftD3D9Device::create_vertex_declaration(elements);}
    std::uint8_t* lock(std::uint32_t h,std::uint32_t o,std::uint32_t n,std::uint32_t flags)override{++geometry_io;return PcSoftD3D9Device::lock(h,o,n,flags);}
    std::vector<std::uint32_t> alpha_handles;
    DiagnosticTextureAlpha diagnostic_texture_alpha(std::uint32_t handle)override{
        // Transport probe only: the generic software backend supplies no
        // resident-upload certificate. Retain unknown and echo the exact ID.
        alpha_handles.push_back(handle);DiagnosticTextureAlpha result;result.handle=handle;return result;
    }
    std::uint32_t draw_indexed_primitive(std::uint32_t type,std::int32_t base,std::uint32_t min,std::uint32_t vertices,std::uint32_t start,std::uint32_t count)override{
        ++draws;if(fail_on_draw&&draws==fail_on_draw)throw std::bad_alloc();
        return PcSoftD3D9Device::draw_indexed_primitive(type,base,min,vertices,start,count);
    }
    bool try_draw_surface_batch(const PcSurfaceBatch&)override{++surface_attempts;return false;}
};
}
int main(int argc,char** argv){try{
    check(argc==2&&platform::exe_image_loaded(),"Owned game root and EXE are required");
    enhancements::set_tweak(enhancements::Tweak::ArcadeModels,false);
    enhancements::set_tweak(enhancements::Tweak::XboxLighting,true);
    enhancements::set_tweak(enhancements::Tweak::SkyGlow,true);
    RetailAssetStore store;std::string error;check(retail_asset_store_open(store,argv[1],&error),"Owned asset root failed");
    std::vector<std::uint8_t> bytes;
    check(retail_asset_read_relative_inflated(store,"Stage/BEAC/cs_CS_BEAC_pmt.sz",bytes,128u<<20,&error),"Owned coast archive failed");
    Device device;PcSceneRenderer scene(device);check(scene.load_bank(219,std::move(bytes),error),"Owned coast load failed");
    auto& context=scene.flush_context();auto& g=scene.globals();auto& bank=*scene.bank_resources(219);
    const std::uint32_t object_offset=0x144;const auto object=pmt<PmtObject>(bank.system,object_offset);
    std::uint32_t selected_node=0,selected_mesh=0,draws_per_entry=0;
    for(unsigned n=0;n<pmt_node_count(bank.system.data(),bank.system.size(),object);++n){
        const auto offset=object.nodes+n*sizeof(PmtNode);const auto node=pmt<PmtNode>(bank.system,std::uint32_t(offset));if(node.flags!=0x2a||node.mesh[0]<0)continue;
        const auto mesh_offset=object.meshes+std::uint32_t(node.mesh[0])*sizeof(PmtMesh);const auto mesh=pmt<PmtMesh>(bank.system,std::uint32_t(mesh_offset));
        if(mesh.primitives!=1)continue;const auto primitive=pmt<PmtPrimitive>(bank.system,object.primitives+mesh.first_primitive*sizeof(PmtPrimitive));
        if(primitive.group!=1||primitive.draws[1]<=0)continue;
        selected_node=std::uint32_t(offset);selected_mesh=std::uint32_t(mesh_offset);draws_per_entry=std::uint32_t(primitive.draws[1]);break;
    }
    check(selected_node&&selected_mesh&&draws_per_entry,"Owned animated strip family missing");
    PcRenderQueue queue;queue.count=queue.capacity=3;queue.matrix_count=queue.matrix_capacity=3;queue.entries.resize(3);queue.matrices.resize(3);
    std::vector<std::uint32_t> order{0,1,2};
    for(unsigned n=0;n<3;++n){DrawEntry e{};e.matrix=n;e.palette_count=1;e.id_high=219u<<16;e.resource=219;e.object=object_offset;e.node=selected_node;e.mesh=selected_mesh;
        std::memcpy(queue.entries[n].data(),&e,sizeof e);auto world=Identity;if(n==1)world[12]=2.5f;std::memcpy(queue.matrices[n].data(),world.data(),64);
    }
    // The source has at least two strips/node; retain the exact original
    // ranges but repeat enough entries to amortize two CPU anchors.
    if(draws_per_entry==1){queue.entries.push_back(queue.entries.back());queue.entries[3][1]=2;queue.count=queue.capacity=4;order.push_back(3);}
    g.pass(0).enabled=0;g.pass(1)={1,1,0,8,0,7};g.w(0x740c9c)=1;
    render_set_matrix_410f90(context,Identity,1);render_set_matrix_410f90(context,Identity,0);render_set_matrix_410f90(context,Identity,6);
    auto& transform=g.transform();transform.light_enabled[0]=1;transform.light[0].type=3;
    transform.light[0].direction[0]=render_state::bits(.2f);transform.light[0].direction[1]=render_state::bits(-.4f);transform.light[0].direction[2]=render_state::bits(.8f);
    // Reproduce a derived range overwritten by a preceding long palette:
    // slot6 already equals the first/final world, but inverse/WVP are stale.
    std::memset(transform.inverse_world,0,64);std::memset(transform.world_view_projection,0,64);
    const float stale[]{9,8,7,0};device.set_vertex_shader_constant_f(37,stale,1);
    const auto animation=pmt_u32(bank.system,selected_node+0x18);g.animation().table[animation]={0,1,0};g.animation_values={1.25f};
    g_surface_batches=true;g_surface_batches_cpu_fast=true;g_surface_batches_validate=true;g_surface_batches_native=false;
    check(bank.index_sources.size()>5&&bank.index_sources[5].size()>1&&bank.index_sources[5][1].compact.size()==6,
          "Owned coast compact preparation did not retain its six ranges");
    for(const auto& compact:bank.index_sources[5][1].compact)check(compact.size()==127,"Owned exact compact range differs from prototype");
    check(context.shader_cache,"Real loader shader metadata is unavailable");
    auto fallback=[&](PcShaderCache metadata){
        auto resource=bank;for(auto& object:resource.index_sources)for(auto& source:object)source.compact.clear();
        const auto before_io=device.geometry_io;
        pmt_prepare_object(resource,5);check(resource.index_sources[5][1].compact.empty(),"Public no-cache preparation guessed a consumer");
        PcPmtLoadCursor cursor;cursor.object_95b230=5;cursor.offset_95b234=0x18;cursor.object_phase=3;
        cursor.object_group=pmt_u32(resource.system,object.info+0x24u);
        (void)pmt_objects_step_sliced(resource,cursor,device,metadata,{});
        check(resource.index_sources[5][1].compact.empty(),"Unknown/corrupt created shader metadata prepared a compact stream");
        for(const auto& primitive:resource.prepared_objects[5].primitives)for(const auto& draw:primitive.draws[1])
            check(draw.compact_range==~0u,"Unknown consumer retained an enabled compact link");
        check(device.geometry_io==before_io,"Preparation created or read device geometry/shaders");
    };
    auto missing=*context.shader_cache;missing.programs.clear();fallback(std::move(missing));
    auto wrong_program=*context.shader_cache;for(auto& p:wrong_program.programs)p.second.version=0;fallback(std::move(wrong_program));
    auto wrong_declaration=*context.shader_cache;for(auto& declaration:wrong_declaration.declarations)if(!declaration.empty())++declaration[0].offset;fallback(std::move(wrong_declaration));
    auto invalid_count=*context.shader_cache;invalid_count.count=257;fallback(std::move(invalid_count));
    g_surface_index_compact=true;
    const auto before=g_surface_batches_checks;const auto saved=g_surface_batches_cpu_draws_saved;
    render_queue_flush_405890(context,queue,order);
    check(g_surface_batches_checks>before&&g_surface_batches_cpu_draws_saved>saved,"Real CPU fast path and full raw-state oracle did not execute");
    check(device.draws==queue.count*draws_per_entry,"Compact reference replay lost or duplicated an original strip");
    g_surface_index_compact=false;
    device.draws=0;render_queue_flush_405890(context,queue,order);
    check(g_surface_batches_checks>before+1u,"Original index contract did not remain valid after compact replay");
    check(device.draws==queue.count*draws_per_entry,"CPU packet fallback lost or duplicated a strip");
    auto expected_inverse=Identity;check(driving::render_math::matrix_inverse(expected_inverse,Identity),"Reference inverse failed");
    check(!std::memcmp(transform.inverse_world,expected_inverse.data(),64),"Repeated final world retained stale inherited inverse");
    auto& retained=*g.surface_batch_scratch;const auto token=retained.source_draws.front().indices;const auto source=retained.source_index;
    const auto& first=retained.source_draws.front();const PcSurfaceRange token_range{std::int32_t(first.draw.base_vertex),source.vertices-first.draw.base_vertex,first.range.start,first.range.count};
    check(!token.valid_for(source,token_range),"Completed serial run retained a live proof token");
    const auto proofs=g_surface_batches_checks,omitted=g_surface_batches_cpu_draws_saved;
    // The created VS still matches, but PS1.1 is unsupported only after the
    // first original material anchor. Continue the exact original sequence.
    g.w(0x740c9c)=0;g_surface_batches_validate=false;device.draws=0;
    render_queue_flush_405890(context,queue,order);
    check(device.draws==queue.count*draws_per_entry&&g_surface_batches_checks==proofs&&g_surface_batches_cpu_draws_saved==omitted,
        "Unsupported late pixel program lost or duplicated the original sequence");
    check(!token.valid_for(source,token_range),"Unsupported continuation revived a previous proof token");
    g.w(0x740c9c)=1;g_surface_batches_validate=true;
    const auto metadata=bank.index_sources[5][1];bank.index_sources[5][1].data=nullptr;device.draws=0;
    render_queue_flush_405890(context,queue,order);
    check(device.draws==queue.count*draws_per_entry&&g_surface_batches_checks==proofs&&g_surface_batches_cpu_draws_saved==omitted,
        "Missing immutable upload source did not retain ordinary draws");bank.index_sources[5][1]=metadata;
    std::vector<std::uint32_t> tags;
    const auto materials=pmt_u32(bank.system,object.info+0x2c);
    for(unsigned n=0;n<materials;++n){const auto offset=object.materials+n*sizeof(PmtMaterial)+0x50u;tags.push_back(pmt_u32(bank.system,std::uint32_t(offset)));
        const auto hidden=enhancements::PcHiddenFoliageTag;std::memcpy(bank.system.data()+offset,&hidden,4);}
    device.draws=0;render_queue_flush_405890(context,queue,order);
    check(device.draws==0&&g_surface_batches_checks==proofs&&g_surface_batches_cpu_draws_saved==omitted,"Hidden foliage produced a CPU batch or GPU draw");
    check(device.alpha_handles.empty(),"Ordinary frames queried diagnostic texture metadata");
    for(unsigned n=0;n<materials;++n)std::memcpy(bank.system.data()+object.materials+n*sizeof(PmtMaterial)+0x50u,&tags[n],4);
    {
        // A one-draw subset of the real owned strip isolates short prefixes.
        // Keep both the source and loader-prepared primitive coherent.
        const auto mesh=pmt<PmtMesh>(bank.system,selected_mesh);const auto primitive_id=mesh.first_primitive;
        const auto primitive_at=object.primitives+primitive_id*sizeof(PmtPrimitive);
        const auto original_primitive=pmt<PmtPrimitive>(bank.system,primitive_at);
        auto& prepared=bank.prepared_objects[5].primitives.at(primitive_id);const auto original_prepared=prepared;
        auto one=original_primitive;one.draws[1]=1;std::memcpy(bank.system.data()+primitive_at,&one,sizeof one);
        prepared.primitive=one;prepared.draws[1].resize(1);
        g.materialize_pixel_block();std::vector<std::vector<std::uint32_t>> initial;
        for(const auto& range:g.ranges)initial.push_back(range.words);
        const auto initial_stack=g.stack_410dd0;
        Device initial_device;static_cast<PcD3D9StateDevice&>(initial_device)=static_cast<const PcD3D9StateDevice&>(device);
        auto reset=[&](PcD3D9StateDevice& recording){
            g.materialize_pixel_block();for(unsigned i=0;i<initial.size();++i)g.ranges[i].words=initial[i];g.stack_410dd0=initial_stack;
            static_cast<PcD3D9StateDevice&>(device)=initial_device;recording=initial_device;
            device.draws=device.surface_attempts=device.fail_on_draw=0;device.hash_draws=true;
            device.draw_hash=0xcbf29ce484222325ull;device.draws_hashed=0;
        };
        auto make_queue=[&](unsigned count,bool varying,bool separator){
            PcRenderQueue q;q.count=q.capacity=q.matrix_count=q.matrix_capacity=count;q.entries.resize(count);q.matrices.resize(count);
            for(unsigned i=0;i<count;++i){DrawEntry e{};e.matrix=i;e.palette_count=1;e.id_high=219u<<16;e.resource=219;e.object=object_offset;e.node=selected_node;e.mesh=selected_mesh;
                if(separator&&i==2u)e.flags=1;
                std::memcpy(q.entries[i].data(),&e,sizeof e);auto world=Identity;if(varying)world[12]=float(i)*1.75f;std::memcpy(q.matrices[i].data(),world.data(),64);}
            return q;
        };
        auto cpu_words=[&]{g.materialize_pixel_block();std::vector<std::vector<std::uint32_t>> result;for(const auto& range:g.ranges)result.push_back(range.words);return result;};
        unsigned active_draws=1;
        auto compare=[&](bool queued,unsigned count,unsigned minimum,bool varying,bool separator,bool expect_packet){
            const auto execute=[&](PcD3D9StateDevice& recording,render::D3D9Relay* relay,bool optimized){
                reset(recording);auto q=make_queue(count,varying,separator);std::vector<std::uint32_t> sequence(count);for(unsigned i=0;i<count;++i)sequence[i]=i;
                auto local=PcFlushContext{recording,g,context.bank,context.colour_alt,context.queue_tag,context.matrices,context.goal_trace,
                    context.material_programs_safe,context.surface_buffers_safe,context.shader_cache};
                g_surface_batches=optimized;g_surface_batches_cpu_fast=optimized;g_surface_batches_validate=false;g_surface_batches_native=true;g_surface_min_records=minimum;
                const auto submitted=g_surface_batches_reference_runs.load();
                if(optimized)g.surface_batch_scratch->anchor.material.render[0]^=0x5a170001u;
                const auto snapshot=g.surface_batch_scratch->anchor;
                render_queue_flush_405890(local,q,sequence);if(relay)relay->drain();
                if(optimized){
                    check((device.surface_attempts>0)==expect_packet,"CPU-fast emitted a packet for an unamortized or rejected prefix");
                    check((g_surface_batches_reference_runs.load()>submitted)==expect_packet,"Short-prefix fallback paid reference-packet replay");
                    check(!std::memcmp(&snapshot,&g.surface_batch_scratch->anchor,sizeof snapshot),"Trusted/direct CPU path copied an unused device anchor");
                }
                check(device.draws==count*active_draws&&device.draws_hashed==count*active_draws,"Original ordered strip count changed");
                return std::make_pair(device.draw_hash,cpu_words());
            };
            if(queued){render::D3D9Relay relay(device);const auto reference=execute(relay,&relay,false),actual=execute(relay,&relay,true);
                check(reference==actual,"Queued short/trusted runs changed full ordered device hash or emulated CPU words");}
            else{const auto reference=execute(device,nullptr,false),actual=execute(device,nullptr,true);
                check(reference==actual,"Direct short/trusted runs changed full ordered device hash or emulated CPU words");}
        };
        for(bool optional_gate:{false,true}){
        g_surface_disabled_dispatch_fast=optional_gate;
        for(bool queued:{false,true}){
            for(unsigned count:{1u,2u,3u})compare(queued,count,4,true,false,false);
            compare(queued,7,4,false,true,true); // Two direct records, an incompatible entry, then one trusted run.
            for(unsigned minimum:{4u,8u,16u}){
                compare(queued,minimum-1u,minimum,true,false,false);
                compare(queued,minimum,minimum,false,false,true);
            }
        }
        }
        g_surface_disabled_dispatch_fast=true;
        check(draws_per_entry==2,"Owned two-strip short-run fixture changed");
        std::memcpy(bank.system.data()+primitive_at,&original_primitive,sizeof original_primitive);prepared=original_prepared;active_draws=2;
        compare(false,1,4,false,false,false);compare(true,1,4,false,false,false);
        std::memcpy(bank.system.data()+primitive_at,&one,sizeof one);prepared.primitive=one;prepared.draws[1].resize(1);active_draws=1;
        {
            namespace diagnostic=platform::gameplay_diag;
            const auto prior_mask=diagnostic::applied.load();
            auto run_diagnostic=[&](std::uint64_t mask,bool native,bool oracle){
                reset(device);auto q=make_queue(4,false,false);const std::vector<std::uint32_t> sequence{0,1,2,3};
                diagnostic::applied=mask;g_surface_batches=g_surface_batches_cpu_fast=true;g_surface_batches_native=native;
                g_surface_batches_validate=oracle;g_surface_min_records=4;
                const auto proofs=g_surface_batches_checks,replays=g_surface_batches_reference_runs.load();
                render_queue_flush_405890(context,q,sequence);
                return std::array<std::uint64_t,4>{device.draws,device.surface_attempts,g_surface_batches_checks-proofs,
                    g_surface_batches_reference_runs.load()-replays};
            };
            const auto refused=run_diagnostic(diagnostic::bit(diagnostic::Feature::Hud),true,true);
            check(refused==std::array<std::uint64_t,4>{4,0,0,0},"Known native diagnostic rejection still built a CPU packet/oracle");
            const auto explicit_reference=run_diagnostic(diagnostic::bit(diagnostic::Feature::Hud),false,true);
            check(explicit_reference==std::array<std::uint64_t,4>{4,0,1,1},"Explicit native-Off original packet/raw-state oracle was suppressed");
            const auto frozen=run_diagnostic(diagnostic::bit(diagnostic::Feature::Simulation),true,false);
            check(frozen==std::array<std::uint64_t,4>{4,1,0,1},"Simulation-only isolation suppressed an otherwise eligible CPU packet");
            diagnostic::applied=prior_mask;
        }
        // Once an original/reference prefix has emitted, bad_alloc must not
        // be mistaken for optional preparation failure and replayed again.
        for(unsigned count:{3u,4u}){
            reset(device);auto q=make_queue(count,false,false);std::vector<std::uint32_t> sequence(count);for(unsigned i=0;i<count;++i)sequence[i]=i;
            g_surface_batches=g_surface_batches_cpu_fast=true;g_surface_batches_validate=false;g_surface_batches_native=false;g_surface_min_records=4;
            device.fail_on_draw=2;bool propagated=false;
            try{render_queue_flush_405890(context,q,sequence);}catch(const std::bad_alloc&){propagated=true;}
            check(propagated&&device.draws==2&&device.draws_hashed==1,"Allocation failure after an original draw retried or dropped the prefix");
            check(!g.surface_batch_scratch->plan.size(),"Failed original replay retained a resubmittable packet");
        }
        device.fail_on_draw=0;device.hash_draws=false;reset(device);device.hash_draws=false;
        std::memcpy(bank.system.data()+primitive_at,&original_primitive,sizeof original_primitive);prepared=original_prepared;
        g_surface_min_records=4;g_surface_batches=g_surface_batches_cpu_fast=g_surface_batches_validate=true;g_surface_batches_native=false;
    }
    {
        namespace census=platform::draw_census;const char* path="surface-coastal-state-fixture.json";
        check(census::request(path),"Coastal diagnostic request failed");census::current->surface_proof=true;census::current->surface_all=false;
        {census::FrameScope frame(1,16,true);render_queue_flush_405890(context,queue,order);
            check(!census::current->surface_states.empty()&&census::current->surface_dropped==0,"Existing coastal diagnostic coverage changed");}
        check(device.alpha_handles.empty(),"Existing coastal-only trace queried all-state texture metadata");
        check(std::remove(path)==0,"Coastal fixture cleanup failed");
    }
    {
        // The all-state diagnostic must include static depth writers, clamp
        // their one real VB slot, and retain explicit unknown shader metadata.
        const auto static_object=pmt<PmtObject>(bank.system,0x18);DrawEntry item{};bool found=false;
        for(unsigned n=0;n<pmt_node_count(bank.system.data(),bank.system.size(),static_object);++n){
            const auto at=static_object.nodes+n*sizeof(PmtNode);const auto node=pmt<PmtNode>(bank.system,std::uint32_t(at));
            if(!(node.flags&1u)||node.mesh[0]<0)continue;
            const auto mesh_at=static_object.meshes+std::uint32_t(node.mesh[0])*sizeof(PmtMesh);const auto mesh=pmt<PmtMesh>(bank.system,std::uint32_t(mesh_at));
            if(mesh.primitives!=1)continue;const auto primitive=pmt<PmtPrimitive>(bank.system,static_object.primitives+mesh.first_primitive*sizeof(PmtPrimitive));
            const auto group=pmt<PmtGroup>(bank.system,static_object.groups+primitive.group*sizeof(PmtGroup));
            if(primitive.draws[0]<=0||group.frames!=1||group.unknown28!=0)continue;
            item.palette_count=1;item.id_high=219u<<16;item.resource=219;item.object=0x18;item.node=std::uint32_t(at);item.mesh=std::uint32_t(mesh_at);found=true;break;
        }
        check(found,"Owned static diagnostic fixture missing");PcRenderQueue static_queue;
        static_queue.count=static_queue.capacity=static_queue.matrix_count=static_queue.matrix_capacity=1;
        static_queue.entries.resize(1);static_queue.matrices.resize(1);std::memcpy(static_queue.entries[0].data(),&item,sizeof item);
        std::memcpy(static_queue.matrices[0].data(),Identity.data(),64);std::vector<std::uint32_t> static_order{0};
        g.pass(0)={1,0,1,128,1,15};g.pass(1).enabled=0;
        namespace census=platform::draw_census;const char* path="surface-all-state-fixture.json";
        check(census::request(path),"All-state diagnostic request failed");census::current->surface_proof=true;census::current->surface_all=true;
        {census::FrameScope frame(1,16,true);render_queue_flush_405890(context,static_queue,static_order);
            const auto known=census::current->surface_states.size();check(known>0,"All-state diagnostic omitted a static depth writer");
            for(const auto& state:census::current->surface_states){
                check(state.vertex_buffers[0]&&!state.vertex_buffers[1]&&!state.vertex_buffers[2]&&!state.vertex_buffers[3],"Static proof read unused adjacent VB slots");
                check(state.stream_buffers[0]==state.vertex_buffers[0]&&state.stream_strides[0]==32u,"All-state diagnostic lost actual bound streams");
                for(unsigned slot=0;slot<state.textures.size();++slot)if(state.textures[slot])
                    check(!state.texture_alpha[slot].known&&state.texture_alpha[slot].handle==state.textures[slot],"Physical diagnostic texture binding was redirected or guessed");
            }
            auto unknown=context;unknown.shader_cache=nullptr;render_queue_flush_405890(unknown,static_queue,static_order);
            check(census::current->surface_states.size()==known*2u&&census::current->surface_dropped==0,"Unknown metadata silently dropped an all-state row");
            for(std::size_t n=known;n<census::current->surface_states.size();++n)check(census::current->surface_states[n].vertex_tokens.empty(),"Missing created-program metadata was guessed");
        }
        std::ifstream input(path);const std::string output((std::istreambuf_iterator<char>(input)),std::istreambuf_iterator<char>());input.close();
        check(output.find("\"selection\":\"all-main-target-pmt-draws\"")!=std::string::npos&&output.find("\"limit\":8192")!=std::string::npos&&
              output.find("\"stream_offsets\":")!=std::string::npos&&output.find("\"texture_alpha\":[")!=std::string::npos,"All-state coverage/binding limit metadata missing");
        check(std::remove(path)==0,"All-state fixture cleanup failed");
    }
    g_surface_batches=g_surface_batches_cpu_fast=g_surface_batches_validate=false;
    std::printf("Surface CPU: %u checks, real raw-state oracles=%llu, omitted handlers=%llu\n",checks,
        static_cast<unsigned long long>(g_surface_batches_checks-before),static_cast<unsigned long long>(g_surface_batches_cpu_draws_saved-saved));return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Surface CPU: %s\n",e.what());return 1;}}
