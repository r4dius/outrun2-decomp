// Exercise attribution through the production queue and flush with owned PMT data.
#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/pc_pmt_records.hpp"
#include "platform/pc_render_cpu_cache.hpp"
#include "platform/retail_asset_store.hpp"
#include "platform/structural_cpu_trials.hpp"
#include "platform/render_worker_device.hpp"
#include "enhancements/tweaks.hpp"
#include "system/cpu_attribution.hpp"
#include "system/exe_image.hpp"
#include "system/perf.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <chrono>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>
using namespace outrun;
namespace {
using namespace platform;
using namespace platform::pmt_records;
namespace ca=platform::cpu_attribution;
unsigned checks;
void check(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
const std::array<float,16> Identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
using Bytes=std::vector<std::uint8_t>;
template<class T> void append(Bytes& result,const T& value){
    static_assert(std::is_trivially_copyable<T>::value,"Snapshot fields must contain values only");
    const auto* p=reinterpret_cast<const std::uint8_t*>(&value);result.insert(result.end(),p,p+sizeof value);
}
template<class T> void append_vector(Bytes& result,const std::vector<T>& values){
    const auto count=values.size();append(result,count);
    for(const auto& value:values)append(result,value);
}
Bytes device_words(const PcD3D9StateDevice& device){
    Bytes result;
    append(result,device.render);append(result,device.sampler);append(result,device.stage);
    append(result,device.textures);append(result,device.streams);append(result,device.indices);
    append(result,device.declaration);append(result,device.vertex_shader);append(result,device.pixel_shader);
    append(result,device.fvf_);append(result,device.vs_constants);append(result,device.ps_constants);
    append(result,device.vs_dirty_lo);append(result,device.vs_dirty_hi);
    append(result,device.transform_world);append(result,device.transform_view);append(result,device.transform_proj);
    append(result,device.lights);append(result,device.light_on);append(result,device.material);
    return result;
}
struct Device:PcSoftD3D9Device {
    Device():PcSoftD3D9Device(32,24){count_only=true;}
    Bytes draws;
    std::vector<ca::Context> draw_contexts,matrix_contexts;
    std::function<void(unsigned)> after_draw;
    unsigned draw_count{};
    std::uint32_t draw_indexed_primitive(std::uint32_t type,std::int32_t base,std::uint32_t minimum,
        std::uint32_t vertices,std::uint32_t start,std::uint32_t count)override{
        append(draws,type);append(draws,base);append(draws,minimum);append(draws,vertices);append(draws,start);append(draws,count);
        const auto state=device_words(*this);append_vector(draws,state);
        if(ca::active())draw_contexts.push_back(ca::current_context());
        const auto result=PcSoftD3D9Device::draw_indexed_primitive(type,base,minimum,vertices,start,count);
        if(after_draw)after_draw(++draw_count);
        return result;
    }
    void set_vertex_shader_constant_f(std::uint32_t start,const float* values,std::uint32_t count)override{
        if(ca::active()&&start==64u&&count==4u)matrix_contexts.push_back(ca::current_context());
        PcSoftD3D9Device::set_vertex_shader_constant_f(start,values,count);
    }
};
struct Outcome {
    Bytes cpu,device,draws;
    bool operator==(const Outcome& other)const{return cpu==other.cpu&&device==other.device&&draws==other.draws;}
};
struct Fixture {
    Device device,initial_device;
    PcSceneRenderer scene{device};
    PcPmtResources* bank{};
    PmtObject object{};
    std::uint32_t node{},mesh{},animation{},node_flags{};
    std::vector<std::uint32_t> materials;
    Bytes initial_bank,initial_stack;
    std::vector<std::vector<std::uint32_t>> initial_globals;
    std::array<float,4> initial_float_stack{};
    std::ptrdiff_t initial_offset{};std::int32_t initial_depth{};
    Fixture(std::vector<std::uint8_t> source){
        std::string error;check(scene.load_bank(219,std::move(source),error),"Owned coastal bank must load");
        bank=scene.bank_resources(219);check(bank!=nullptr,"Owned bank must remain resident");
        check(pmt_u32(bank->system,bank->object_table_20)==24u,"Actual loaded object table must begin at24");
        object=pmt<PmtObject>(bank->system,324);
        for(unsigned n=0;n<pmt_node_count(bank->system.data(),bank->system.size(),object);++n){
            const auto offset=object.nodes+n*sizeof(PmtNode);const auto candidate=pmt<PmtNode>(bank->system,std::uint32_t(offset));
            if(candidate.flags!=0x2au||candidate.mesh[0]<0)continue;
            const auto selected=object.meshes+std::uint32_t(candidate.mesh[0])*sizeof(PmtMesh);
            const auto record=pmt<PmtMesh>(bank->system,std::uint32_t(selected));if(record.primitives!=1)continue;
            const auto primitive=pmt<PmtPrimitive>(bank->system,object.primitives+record.first_primitive*sizeof(PmtPrimitive));
            if(primitive.group!=1||primitive.draws[1]<2)continue;
            node=std::uint32_t(offset);mesh=std::uint32_t(selected);node_flags=candidate.flags;animation=candidate.animation;
            for(int k=0;k<primitive.draws[1];++k)
                materials.push_back(pmt<PmtDraw>(bank->system,object.draws+(primitive.first_draw[1]+std::uint32_t(k))*sizeof(PmtDraw)).material);
            break;
        }
        check(node&&mesh&&!materials.empty(),"Actual four-frame/two-material coast node must exist");
        auto& g=scene.globals();auto& context=scene.flush_context();
        render_set_matrix_410f90(context,Identity,1);render_set_matrix_410f90(context,Identity,0);render_set_matrix_410f90(context,Identity,6);
        auto& transform=g.transform();transform.light_enabled[0]=1;transform.light[0].type=3;
        transform.light[0].direction[0]=render_state::bits(.2f);transform.light[0].direction[1]=render_state::bits(-.4f);
        transform.light[0].direction[2]=render_state::bits(.8f);
        g.animation().table[animation]={0,1,0};g.animation_values={1.25f};g.w(0x740c9c)=1;
        // Warm shader/material creation before taking the common initial state.
        prepare_passes();auto warm=queue();render_queue_flush_405890(context,warm,{0,1,2});
        g.materialize_pixel_block();for(const auto& range:g.ranges)initial_globals.push_back(range.words);
        initial_float_stack=g.stack_410dd0;initial_bank=bank->system;
        const auto& matrices=scene.matrices();initial_stack.assign(matrices.storage.data(),matrices.storage.data()+matrices.storage.size());
        initial_offset=matrices.current_offset;initial_depth=matrices.depth;
        static_cast<PcD3D9StateDevice&>(initial_device)=static_cast<const PcD3D9StateDevice&>(device);
    }
    void prepare_passes(){scene.globals().pass(0)={1,0,0,0,1,15};scene.globals().pass(1)={1,1,0,8,0,7};}
    void reset(){
        ca::set_enabled(false);check(ca::reset(),"Inactive fixture must reset attribution");pc_perf_enabled()=true;
        auto& g=scene.globals();g.materialize_pixel_block();
        for(unsigned i=0;i<initial_globals.size();++i)g.ranges[i].words=initial_globals[i];g.stack_410dd0=initial_float_stack;
        bank->system=initial_bank;static_cast<PcD3D9StateDevice&>(device)=initial_device;
        device.draws.clear();device.draw_contexts.clear();device.matrix_contexts.clear();device.errors.clear();
        device.after_draw={};device.draw_count=0;
        auto& stack=scene.matrices();std::memcpy(stack.storage.data(),initial_stack.data(),initial_stack.size());
        stack.current_offset=initial_offset;stack.depth=initial_depth;
        auto& construction=scene.queue_context();render_queues_reset_405160(construction.opaque,construction.alpha);
        construction.immediate_8999b0=0;construction.flag_depth_8999a0=0;construction.flag_stack_899560.fill(0);
        construction.lod_threshold_8999b8=8;prepare_passes();
    }
    PcRenderQueue queue(std::uint32_t object_offset=324){
        PcRenderQueue result;result.count=result.capacity=result.matrix_count=result.matrix_capacity=3;
        result.entries.resize(3);result.matrices.resize(3);
        for(unsigned i=0;i<3;++i){DrawEntry entry{};entry.resource=219;entry.id_high=219u<<16;entry.id=(219u<<16)|5u;
            entry.object=object_offset;entry.node=node;entry.mesh=mesh;entry.palette_count=1;entry.matrix=i;
            std::memcpy(result.entries[i].data(),&entry,sizeof entry);auto world=Identity;world[12]=float(i)*1.75f;
            std::memcpy(result.matrices[i].data(),world.data(),64);}
        return result;
    }
    Outcome snapshot(){
        auto& g=scene.globals();g.materialize_pixel_block();Outcome result;
        for(const auto& range:g.ranges){append(result.cpu,range.base);append_vector(result.cpu,range.words);}
        append(result.cpu,g.stack_410dd0);append_vector(result.cpu,bank->system);
        const auto& stack=scene.matrices();append(result.cpu,stack.current_offset);append(result.cpu,stack.depth);
        result.cpu.insert(result.cpu.end(),stack.storage.data(),stack.storage.data()+stack.storage.size());
        const auto& construction=scene.queue_context();append(result.cpu,construction.flag_stack_899560);
        append(result.cpu,construction.flag_depth_8999a0);append(result.cpu,construction.lod_threshold_8999b8);
        for(const auto* q:{&construction.opaque,&construction.alpha}){
            append(result.cpu,q->count);append(result.cpu,q->matrix_count);append_vector(result.cpu,q->undo);
            for(unsigned i=0;i<q->count;++i)append(result.cpu,q->entries[i]);
            for(unsigned i=0;i<q->matrix_count;++i)append(result.cpu,q->matrices[i]);
        }
        result.device=device_words(device);result.draws=device.draws;return result;
    }
    template<class F> Outcome run(bool enabled,F&& body){
        reset();ca::set_enabled(enabled);
        {ca::Window window;ca::Context context;context.caller=0x405830;context.layer=5;context.phase=0;
         const ca::ContextScope outer(context);static PcPerfZone root("Actual renderer hook fixture");const PcPerfScope timed(root);
         body();check(ca::current_context().bank==ca::Unknown,"Production scopes must restore their caller asset context");}
        const auto result=snapshot();const auto summary=ca::summary();
        if(enabled)check(summary.completed_samples==1&&summary.root_calls==1&&!summary.incomplete_samples&&
            !summary.table_overflow_scopes&&!summary.stack_overflow_scopes&&!summary.unbalanced_scopes&&!summary.clock_order_errors,
            "Actual renderer attribution must have a complete balanced bounded sample");
        else check(summary.scope_calls==0&&summary.entries==0,"Capture Off must record no attribution scopes");
        return result;
    }
};
bool bucket(const char* name,std::uint32_t object,std::uint32_t material,std::uint32_t pass){
    bool found=false;ca::visit([&](const ca::Bucket& value){if(std::strcmp(value.name,name)==0&&value.calls&&
        value.context.bank==219&&value.context.object==object&&value.context.material==material&&value.context.pass==pass){
        check(value.context.caller==0x405830&&value.context.layer==5&&value.context.phase==0,"Asset hooks must preserve caller/layer/phase");found=true;}});
    return found;
}
void flush_cases(Fixture& fixture){
    for(const bool ordered:{false,true}){
        g_ordered_material_programs=ordered;
        auto body=[&]{auto q=fixture.queue();render_queue_flush_405890(fixture.scene.flush_context(),q,{0,1,2});};
        const auto off=fixture.run(false,body);const auto replays=g_ordered_material_replays;
        const auto on=fixture.run(true,body);
        check(off==on,"Capture On/Off must preserve every CPU word, final device state and ordered DIP state");
        check(!fixture.device.draw_contexts.empty(),"Actual owned geometry must reach device draws");
        for(std::size_t n=0;n<fixture.device.draw_contexts.size();++n){const auto& context=fixture.device.draw_contexts[n];
            check(context.bank==219&&context.object==5&&context.pass==1&&context.material==fixture.materials[n%fixture.materials.size()],
                "Actual device draw must carry normalized object5, explicit pass and authored material index");}
        for(const auto material:fixture.materials)
            check(bucket("408C80 material dispatch",5,material,1),"Canonical material dispatch must tag ordered and legacy paths");
        if(ordered)check(g_ordered_material_replays>replays,"Ordered material transition must execute in its tagged case");
        check(bucket("405890 matrices",5,ca::Unknown,1),"Matrix timing must receive normalized entry identity before material setup");
        check(bucket("405890 alpha entry",5,ca::Unknown,1),"Actual raw object324 must normalize to table index5");
    }
    g_ordered_material_programs=false;
    const auto body=[&]{const std::uint32_t both=3;std::memcpy(fixture.bank->system.data()+fixture.node,&both,4);
        auto q=fixture.queue();render_queue_flush_405890(fixture.scene.flush_context(),q,{0,1,2});};
    const auto off=fixture.run(false,body);const auto on=fixture.run(true,body);
    check(off==on,"Both-pass fixture must preserve CPU/device/draw outputs with attribution enabled");
    for(unsigned pass:{0u,1u}){
        check(bucket("405890 matrices",5,ca::Unknown,pass),"Both pass identities must be installed before matrix scope");
        check(std::any_of(fixture.device.matrix_contexts.begin(),fixture.device.matrix_contexts.end(),[&](const ca::Context& value){
            return value.bank==219&&value.object==5&&value.pass==pass&&value.material==ca::Unknown;}),
            "Actual world-constant update must receive the current pass before material work");
    }
}
void invalid_offsets(Fixture& fixture){
    const auto table=pmt_u32(fixture.bank->system,fixture.bank->object_table_20);
    const auto count=pmt_u32(fixture.bank->system,fixture.bank->object_count_0c);
    for(const auto offset:{table-1u,325u,std::uint32_t(table+count*sizeof(PmtObject)),ca::Unknown}){
        auto body=[&]{const std::uint32_t no_pass=0;std::memcpy(fixture.bank->system.data()+fixture.node,&no_pass,4);
            auto q=fixture.queue(offset);render_queue_flush_405890(fixture.scene.flush_context(),q,{0,1,2});};
        const auto off=fixture.run(false,body);const auto on=fixture.run(true,body);
        check(off==on&&on.draws.empty(),"Ignored malformed object offsets must retain original no-draw behavior");
        check(bucket("405890 opaque entry",ca::Unknown,ca::Unknown,0)&&bucket("405890 alpha entry",ca::Unknown,ca::Unknown,1),
            "Underflow, misalignment and out-of-count object offsets must remain Unknown in actual hooks");
    }
}
void construction_cases(Fixture& fixture){
    enhancements::set_tweak(enhancements::Tweak::DisableStageCulling,true);
    auto& view=fixture.scene.render_view();view.frustum_95bf40={-1,1,-1,1,1,100000};
    view.planes_95bf58={{{1,0,1,0},{-1,0,1,0},{0,1,1,0},{0,-1,1,0}}};
    auto body=[&]{auto& context=fixture.scene.queue_context();constexpr std::uint32_t handle=(219u<<16)|5u;
        const driving::Bytes none(nullptr,0);
        render_object_405360(context,handle,0,none,0,-1,0);
        render_object_morph_405450(context,handle,handle,0,0,-1);
        render_object_palette_405580(context,handle,0,0,-1,reinterpret_cast<const std::uint8_t*>(Identity.data()),1);
        render_object_override_4056d0(context,handle,0x3f000000,0,-1);
        check(context.alpha.count+context.opaque.count>0,"Owned construction roots must actually queue geometry");
    };
    const auto off=fixture.run(false,body);const auto on=fixture.run(true,body);
    check(off==on,"All construction roots must preserve complete queue/matrix/bank outputs with attribution enabled");
    for(const char* name:{"405360 object","405450 morph object","405580 palette object","4056D0 object override","404D10 node"})
        check(bucket(name,5,ca::Unknown,ca::Unknown),"Each actual construction root and node walk must use handle object index5");
}
void animation_cases(Fixture& fixture){
    namespace gd=platform::gameplay_diag;
    gd::work_counters=true;g_ordered_material_programs=false;
    const auto totals=[](){return std::array<std::uint64_t,3>{g_animation_blend_samples.load(),
        g_animation_blend_computations.load(),g_animation_blend_hits.load()};};
    const auto execute=[&](bool fast,const std::vector<float>& values,bool morph,bool corrupt){
        g_render_animation_fast=fast;const auto before=totals();bool failed=false;
        const auto result=fixture.run(false,[&]{
            auto& g=fixture.scene.globals();g.animation_values=values;g.animation().clock=0;
            auto q=fixture.queue();q.entries.clear();q.count=q.capacity=0;
            for(unsigned i=0;i<4;++i){auto node=pmt<PmtNode>(fixture.bank->system,fixture.node);
                node.animation=0x300u+i;const auto offset=fixture.object.nodes+i*sizeof(PmtNode);
                std::memcpy(fixture.bank->system.data()+offset,&node,sizeof node);
                g.animation().table[0x300u+i]={0,1,i%std::uint32_t(values.size())};
            }
            const unsigned order[]{0,1,2,3,0,1,2,3,0};
            for(unsigned i=0;i<9;++i){
                auto original=fixture.queue();auto words=original.entries[i%3u];
                auto& entry=*reinterpret_cast<DrawEntry*>(words.data());
                entry.node=fixture.object.nodes+order[i]*sizeof(PmtNode);
                if(morph&&i==4){auto changed=words;auto& morph_entry=*reinterpret_cast<DrawEntry*>(changed.data());
                    morph_entry.morph_target=324;morph_entry.morph_weight=render_state::bits(.375f);q.entries.push_back(changed);}
                q.entries.push_back(words);
            }
            q.count=q.capacity=std::uint32_t(q.entries.size());
            std::vector<std::uint32_t> sequence;for(unsigned i=0;i<q.count;++i)sequence.push_back(i);
            if(corrupt)fixture.device.after_draw=[&](unsigned count){if(count==fixture.materials.size()){
                for(unsigned i=0;i<4;++i)g.animation().table[0x300u+i].unknown=std::uint32_t(values.size()+100u);}};
            try{render_queue_flush_405890(fixture.scene.flush_context(),q,sequence);}
            catch(const std::runtime_error& error){failed=true;check(corrupt&&std::strstr(error.what(),"40ECC0: animation value outside")!=nullptr,
                    "Animation lookup failure must retain its original error");}
        });
        const auto after=totals();std::array<std::uint64_t,3> counts{};
        for(unsigned i=0;i<counts.size();++i)counts[i]=after[i]-before[i];
        check(failed==corrupt,"Animation corruption must fail in both arithmetic paths");
        return std::make_pair(result,counts);
    };
    const auto reference=execute(false,{.25f,1.125f,2.5f,3.75f},true,false);
    const auto reused=execute(true,{.25f,1.125f,2.5f,3.75f},true,false);
    check(reference.first==reused.first,"Repeated animation reuse and interleaved morph must preserve every CPU/device/DIP byte");
    check(reference.second==std::array<std::uint64_t,3>{9,9,0}&&reused.second==std::array<std::uint64_t,3>{9,4,5},
          "Actual ordinary flush must omit five repeated computations while restoring C7 after morph");
    for(const float value:{std::numeric_limits<float>::infinity(),-std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()}){
        const auto before=execute(false,{value},false,false);const auto after=execute(true,{value},false,false);
        check(before==after&&after.second==std::array<std::uint64_t,3>{9,9,0},"Nonfinite animation samples must execute the original arithmetic every time");
    }
    const auto bad_reference=execute(false,{.25f},false,true);const auto bad_reused=execute(true,{.25f},false,true);
    check(bad_reference==bad_reused&&bad_reused.second==std::array<std::uint64_t,3>{1,1,0},
          "A cached animation must not conceal a subsequently invalid source lookup");
    gd::work_counters=false;g_render_animation_fast=true;
}
void colour_alternative_cases(Fixture& fixture){
    namespace gd=platform::gameplay_diag;
    gd::work_counters=true;g_ordered_material_programs=false;
    const auto totals=[](){return std::array<std::uint64_t,5>{g_colour_alt_queries.load(),g_colour_alt_callbacks.load(),
        g_colour_alt_hits.load(),g_colour_alt_bank_resolutions.load(),g_colour_alt_bank_omitted.load()};};
    struct Result {Outcome state;std::array<std::uint64_t,5> work;unsigned callbacks{},banks{};bool failed{};};
    // 0 miss, 1 alternate, 2 None, 3 mutable, 4 null provider, 5 invalid
    // texture index, 6 class-override key aliases an unvalidated alternate.
    // Distinct lists/indices exercise all exact key fields.
    auto execute=[&](bool fast,bool safe,unsigned mode,bool varied,bool twice,bool bank_failure){
        g_render_colour_alt_fast=fast;const auto before=totals();unsigned callbacks=0,banks=0;bool failed=false;
        const auto result=fixture.run(false,[&]{
            auto& context=fixture.scene.flush_context();const auto original_bank=context.bank;const auto original_alt=context.colour_alt;
            const bool original_safe=context.material_programs_safe;
            struct Restore {PcFlushContext& c;decltype(original_bank) bank;decltype(original_alt) alt;bool safe;
                ~Restore(){c.bank=bank;c.colour_alt=alt;c.material_programs_safe=safe;}} restore{context,original_bank,original_alt,original_safe};
            context.material_programs_safe=safe;
            context.bank=[&](std::uint32_t id)->PcPmtResources*{
                if(id!=218u)return original_bank(id);
                ++banks;if(bank_failure&&banks==(safe?1u:2u))throw std::runtime_error("fixture alternate bank failure");
                return fixture.bank;
            };
            unsigned provider=0;
            auto install=[&]{
                context.colour_alt=[&,provider](std::uint32_t list,std::uint32_t key,std::uint32_t index,std::uint32_t& alt){
                    ++callbacks;
                    if(mode==0){alt=0x12345678;return false;}
                    if(mode==2){alt=~0u;return true;}
                    if(mode==6){
                        if((key&0xffffu)==148u)return false;
                        alt=(218u<<16)|148u;
                        check(fixture.scene.globals().material().texture_key[0]==alt,
                            "Class override must prebind the alternate key before its first provider validation");
                        return true;
                    }
                    const auto texture=mode==5?0xffffu:146u+provider+(mode==3?(callbacks&1u):varied?((list+key+index)%3u):0u);
                    alt=(218u<<16)|texture;return true;
                };
                if(mode==4)context.colour_alt=nullptr;
            };
            auto q=fixture.queue();const auto original=q.entries;q.entries.clear();
            std::vector<std::uint32_t> order;
            for(unsigned i=0;i<9;++i){auto words=original[i%3];auto& entry=*reinterpret_cast<DrawEntry*>(words.data());
                entry.colour_list=0x1000u+(varied?i%2u:0u);entry.colour=varied?i%3u:32u;
                if(mode==6)entry.id_high=218u<<16;
                q.entries.push_back(words);order.push_back(i);}
            q.count=q.capacity=std::uint32_t(q.entries.size());install();
            try{render_queue_flush_405890(context,q,order);
                if(twice){++provider;install();render_queue_flush_405890(context,q,order);}}
            catch(const std::runtime_error& error){failed=true;check(bank_failure&&std::strstr(error.what(),"fixture alternate bank failure"),
                    "Alternate bank errors must preserve the original provider failure");}
        });
        auto after=totals();for(unsigned i=0;i<after.size();++i)after[i]-=before[i];
        check(failed==bank_failure,"Alternate bank failure must execute in both paths");
        return Result{result,after,callbacks,banks,failed};
    };
    for(unsigned mode:{0u,1u,2u,4u,5u}){
        const auto reference=execute(false,true,mode,false,false,false),fast=execute(true,true,mode,false,false,false);
        check(reference.state==fast.state,"Immutable alternate answers must preserve every CPU/device/ordered DIP byte");
        if(mode==4)check(!fast.callbacks&&fast.work==std::array<std::uint64_t,5>{},"Null provider must not create cached queries");
        else{
            check(reference.callbacks==18&&fast.callbacks==2&&fast.work[0]==18&&fast.work[1]==2&&fast.work[2]==16,
                "Miss, None and alternate answers must omit sixteen actual repeated provider calls");
            if(mode==1||mode==5)check(reference.banks==18&&fast.banks==1&&fast.work[3]==1&&fast.work[4]==17,
                "Already-bound alternate handles must omit seventeen actual bank resolutions");
        }
    }
    const auto varied_reference=execute(false,true,1,true,false,false),varied_fast=execute(true,true,1,true,false,false);
    check(varied_reference.state==varied_fast.state&&varied_fast.callbacks==18,
        "Index/list key changes and bounded-table eviction must never reuse another colour answer");
    const auto changed_reference=execute(false,true,1,false,true,false),changed_fast=execute(true,true,1,false,true,false);
    check(changed_reference.state==changed_fast.state&&changed_fast.callbacks==4&&changed_fast.banks==2,
        "A new flush and replacement provider must start with fresh colour answers and handles");
    const auto mutable_reference=execute(false,false,3,false,false,false),mutable_fast=execute(true,false,3,false,false,false);
    check(mutable_reference.state==mutable_fast.state&&mutable_reference.callbacks==mutable_fast.callbacks&&
          mutable_reference.banks==mutable_fast.banks&&mutable_reference.work==mutable_fast.work,
          "Uncertified mutating providers must retain the complete original invocation sequence");
    for(bool safe:{false,true}){
        const auto before=execute(false,safe,1,false,false,true),after=execute(true,safe,1,false,false,true);
        check(before.state==after.state&&before.banks==after.banks&&before.callbacks==after.callbacks,
            "Missing/failing alternate banks must retain their original error and partial draw state");
    }
    const auto alias_reference=execute(false,true,6,false,false,true),alias_fast=execute(true,true,6,false,false,true);
    check(alias_reference.state==alias_fast.state&&alias_reference.banks==1&&alias_fast.banks==1&&
          alias_reference.callbacks==alias_fast.callbacks,
        "An already-bound class key must not conceal a new Flush provider's first failing alternate bank validation");
    gd::work_counters=false;g_render_colour_alt_fast=true;
}
void worker_colour_snapshot_cases(Fixture& fixture){
    namespace gd=platform::gameplay_diag;
    check(!render_worker_running(),"Worker colour fixture requires an idle traversal");
    struct Result {Outcome state;std::array<std::uint64_t,5> work;unsigned banks{};bool failed{};};
    const auto totals=[](){return std::array<std::uint64_t,5>{g_colour_alt_queries.load(),g_colour_alt_callbacks.load(),
        g_colour_alt_hits.load(),g_colour_alt_bank_resolutions.load(),g_colour_alt_bank_omitted.load()};};
    const auto execute=[&](bool fast,bool safe,unsigned mode,bool varied){
        g_render_colour_alt_fast=fast;gd::work_counters=true;const auto before=totals();unsigned banks=0;bool failed=false;
        const auto result=fixture.run(false,[&]{
            auto& source=fixture.scene.flush_context();
            RenderWorkerDevice wrapped(fixture.device);
            PcFlushContext context{wrapped,source.g,[&](std::uint32_t id)->PcPmtResources*{
                if(id==218u){++banks;return mode==4u?nullptr:fixture.bank;}return source.bank(id);},
                [mode,varied](std::uint32_t list,std::uint32_t key,std::uint32_t index,std::uint32_t& alt){
                    if(mode==0u){alt=0x12345678u;return false;}
                    if(mode==2u){alt=~0u;return true;}
                    alt=(218u<<16)|(146u+(varied?(list+key+index)%3u:0u));return true;},source.queue_tag,source.matrices};
            context.material_programs_safe=safe;
            if(mode==3u)context.colour_alt=nullptr;
            auto queue=fixture.queue();const auto entries=queue.entries;queue.entries.clear();
            std::vector<std::uint32_t> order;
            for(unsigned i=0;i<9u;++i){auto words=entries[i%3u];auto& entry=*reinterpret_cast<DrawEntry*>(words.data());
                entry.colour_list=0x1000u+(varied?i%2u:0u);entry.colour=varied?i%3u:32u;
                queue.entries.push_back(words);order.push_back(i);}
            queue.count=queue.capacity=unsigned(queue.entries.size());
            struct Gate {std::mutex mutex;std::condition_variable changed;bool entered{},open{};} gate;
            struct Stop {Gate& gate;~Stop(){
                {std::lock_guard<std::mutex> lock(gate.mutex);gate.open=true;gate.changed.notify_all();}
                try{render_worker_stop();}catch(...){std::terminate();}}} stop{gate};
            render_worker_start();
            render_worker_submit([&]{
                driving::pc_d3dx_select_cpu_profile(driving::PcD3dxCpuProfile::ReferenceSse);
                std::unique_lock<std::mutex> lock(gate.mutex);gate.entered=true;gate.changed.notify_all();
                gate.changed.wait(lock,[&]{return gate.open;});});
            {std::unique_lock<std::mutex> lock(gate.mutex);gate.changed.wait(lock,[&]{return gate.entered;});}
            render_queue_flush_405890_async(context,queue,order,context.matrices,{});
            // The queued Flush must consume its captured contract and queue,
            // even when the producer changes both before execution starts.
            context.material_programs_safe=!safe;queue.entries.clear();queue.matrices.clear();
            {std::lock_guard<std::mutex> lock(gate.mutex);gate.open=true;gate.changed.notify_all();}
            try{render_worker_fence();}catch(const std::runtime_error& error){
                failed=true;check(mode==4u&&std::strstr(error.what(),"colour texture bank not loaded"),
                    "Worker colour fixture changed the original missing-bank failure");}
            render_worker_stop();
            check(!context.colour_provider_snapshot_safe,"Worker authority leaked into its producer context");
        });
        auto work=totals();for(unsigned n=0;n<work.size();++n)work[n]-=before[n];
        check(failed==(mode==4u),"Worker colour fixture did not exercise the expected failure");
        return Result{result,work,banks,failed};
    };
    for(bool safe:{false,true})for(unsigned mode:{0u,1u,2u,3u,4u})for(bool varied:{false,true}){
        const auto reference=execute(false,safe,mode,varied),fast=execute(true,safe,mode,varied);
        check(reference.state==fast.state,"Actual async colour reuse changed CPU, device or ordered draw bytes");
        if(mode==4u)check(reference.failed&&fast.failed&&reference.banks==1u&&fast.banks==1u,
            "Missing worker alternate bank must still fail on its first validation");
        else if(!safe)check(reference.work==fast.work&&reference.banks==fast.banks,
            "Uncertified worker provider must retain its invocation sequence");
        else if(mode==3u)check(fast.work==std::array<std::uint64_t,5>{},"Null async colour provider performed lookups");
        else if(!varied){check(reference.work[1]==18u&&fast.work[1]==2u&&fast.work[2]==16u,
            "Captured worker colour answers must remove sixteen repeated lookups");
            if(mode==1u)check(reference.banks==18u&&fast.banks==1u&&fast.work[4]==17u,
                "Captured worker alternate key must remove seventeen repeated bank resolutions");}
    }
    gd::work_counters=false;g_render_colour_alt_fast=true;
}
void worker_pixel_order_cases(Fixture& fixture){
    namespace gd=platform::gameplay_diag;
    check(!render_worker_running(),"Pixel ordering fixture requires an idle worker");
    fixture.reset();g_render_cpu_shape_fast=true;gd::work_counters=true;
    auto& context=fixture.scene.flush_context();auto& globals=context.g;auto queue=fixture.queue();
    render_queue_flush_405890(context,queue,{0,1,2});render_queue_flush_405890(context,queue,{0,1,2});
    unsigned slot=0u;while(slot<128u&&!globals.pixel_shapes.entry(slot).valid)++slot;
    check(slot<128u,"Pixel ordering fixture requires a real owned combiner shape");
    const auto source=globals.pixel();const auto skip=globals.shader().skip_final();
    for(unsigned kind=0,attempts=0;kind<3u;++attempts){
        check(attempts<24u,"Pixel ordering fixture could not observe a blocked accessor");
        globals.materialize_pixel_block();
        auto& stale=globals.pixel_for_render().block;std::memset(&stale,0xa5,sizeof stale);
        auto expected=stale;PcPixelShapeCache::materialize(expected,globals.pixel_shapes.entry(slot),
            PcPixelShapeCache::constants(source,skip));
        globals.pixel_program_exposure_known=false;
        struct Gate {std::mutex mutex;std::condition_variable changed;bool entered{},open{};} gate;
        std::atomic<bool> completed{false};
        struct Stop {Gate& gate;std::thread release;
            ~Stop(){
                {std::lock_guard<std::mutex> lock(gate.mutex);gate.open=true;gate.changed.notify_all();}
                if(release.joinable())release.join();
                try{render_worker_stop();}catch(...){std::terminate();}}
        } stop{gate,{}};
        render_worker_start();
        render_worker_submit([&]{
            {std::unique_lock<std::mutex> lock(gate.mutex);gate.entered=true;gate.changed.notify_all();
                gate.changed.wait(lock,[&]{return gate.open;});}
            globals.defer_pixel_block(slot,source,skip);globals.pixel_program_exposure_known=true;
            completed.store(true,std::memory_order_release);
        });
        {std::unique_lock<std::mutex> lock(gate.mutex);gate.changed.wait(lock,[&]{return gate.entered;});}
        std::uint32_t waits=0,commands=0;double wait_ms=0;render_worker_take_stats(waits,wait_ms,commands);
        const auto copies=platform::g_pixel_view_materializations.load();
        // The delay only creates overlap. Observed join statistics and the
        // completed flag verify it; elapsed time is never a performance result.
        stop.release=std::thread([&]{std::this_thread::sleep_for(std::chrono::milliseconds(15));
            std::lock_guard<std::mutex> lock(gate.mutex);gate.open=true;gate.changed.notify_all();});
        if(kind==0u)(void)globals.pixel();
        else if(kind==1u)(void)globals.pixel_for_render();
        else globals.materialize_pixel_block();
        const bool joined=completed.load(std::memory_order_acquire);
        const auto made=platform::g_pixel_view_materializations.load()-copies;
        render_worker_take_stats(waits,wait_ms,commands);
        stop.release.join();render_worker_fence();render_worker_stop();
        if(joined&&!waits){globals.materialize_pixel_block();continue;} // No overlap observed: retry, do not infer order.
        check(joined&&waits>0u,"Public pixel accessor returned before its queued writer completed");
        check(made==(kind==1u?0u:1u),"Public pixel accessor missed the deferred block published during its join");
        if(kind<2u)check(!globals.pixel_program_exposure_known,"Pixel accessor cleared exposure before its queued writer");
        if(kind==1u)globals.materialize_pixel_block();
        check(!std::memcmp(&globals.pixel_for_native_inputs().block,&expected,sizeof expected),
            "Public pixel accessor returned stale combiner bytes after joining the worker");
        std::printf("WORKER_PIXEL_ACCESS kind=%u joined=1 observed_waits=%u materializations=%llu output_equal=1\n",
            kind,waits,(unsigned long long)made);
        ++kind;
    }
    gd::work_counters=false;g_render_cpu_shape_fast=false;
}
void disabled_surface_dispatch_cases(Fixture& fixture){
    g_surface_batches=g_surface_batches_cpu_fast=g_surface_batches_validate=false;
    g_ordered_material_programs=false;
    for(const std::uint32_t flags:{0x2au,0x22au,3u}){
        auto execute=[&](bool fast){g_surface_disabled_dispatch_fast=fast;
            return fixture.run(false,[&]{
                std::memcpy(fixture.bank->system.data()+fixture.node,&flags,4);
                const auto scratch=fixture.scene.globals().surface_batch_scratch;
                auto q=fixture.queue();render_queue_flush_405890(fixture.scene.flush_context(),q,{0,1,2});
                check(fixture.scene.globals().surface_batch_scratch==scratch,
                    "Surface-Off ordinary and per-primitive paths must not allocate optional collection scratch");
            });
        };
        const auto reference=execute(false),fast=execute(true);
        check(reference==fast&&!fast.draws.empty(),
            "Skipping disabled dispatch must preserve every actual ordinary/per-primitive/both-pass CPU, device and ordered DIP byte");
    }
    g_surface_disabled_dispatch_fast=true;
}
void pixel_view_cases(Fixture& owner){
    const std::vector<std::uint8_t> source(owner.bank->source,owner.bank->source+owner.bank->source_bytes);
    const bool environment_reference=DevSwitches&&std::getenv("OR2_PIXEL_VIEW_REFERENCE")!=nullptr;
    const bool previous_counters=gameplay_diag::work_counters.load(std::memory_order_relaxed);
    const bool previous_shapes=g_render_cpu_shape_fast,previous_view=g_render_pixel_view_fast;
    for(bool shapes:{false,true})for(unsigned kind=0;kind<19;++kind){
        struct Result {Outcome state;std::uint64_t copies{};bool failed{},reused{};};
        auto execute=[&](bool fast){
            g_render_pixel_view_fast=fast;g_render_cpu_shape_fast=shapes;g_ordered_material_programs=false;
            gameplay_diag::work_counters=true;Fixture fixture(source);
            auto& g=fixture.scene.globals();auto& c=fixture.scene.flush_context();
            std::uint64_t before=0;bool failed=false,reused=false;
            auto state=fixture.run(false,[&]{
                auto queue=fixture.queue();
                if(shapes)render_queue_flush_405890(c,queue,{0,1,2});
                const auto hits=g.pixel_shapes.stats.hits;render_queue_flush_405890(c,queue,{0,1,2});
                reused=g.pixel_shapes.stats.hits>hits;
                before=g_pixel_view_materializations.load(std::memory_order_relaxed);
                if(kind==0)render_set_matrix_410f90(c,Identity,6);
                else if(kind==1)render_lights_reset_410740(c);
                else if(kind==2){PcRenderQueue empty;render_queue_flush_405890(c,empty,{});}
                else if(kind==3){volatile auto value=g.pixel().block.slots;(void)value;}
                else if(kind==4){volatile auto value=g.w(0x89bc28);(void)value;}
                else if(kind==5){const auto* words=g.span(0x89bc20,0x20);check(words,"Crossing pixel span must resolve");volatile auto value=words[2];(void)value;}
                else if(kind==6)g_render_cpu_shape_fast=false;
                else if(kind==7){auto& entry=*reinterpret_cast<DrawEntry*>(queue.entries[1].data());entry.morph_target=324;entry.morph_weight=render_state::bits(.375f);}
                else if(kind==8){PcRenderStageOps stages{c};stages.bound(0,0);}
                else if(kind==9){g.materialize_pixel_block();g.pixel_shapes=PcPixelShapeCache{};}
                else if(kind==10){
                    auto copied=std::make_unique<PcRenderGlobals>(g);auto survivor=std::make_unique<PcRenderGlobals>(*copied);copied.reset();
                    PcFlushContext local{fixture.device,*survivor,c.bank,c.colour_alt,c.queue_tag,c.matrices};
                    render_set_matrix_410f90(local,Identity,6);
                    const auto copy=survivor->pixel().block,original=g.pixel().block;
                    check(!std::memcmp(&copy,&original,sizeof copy),"A copied pending pixel shape must remain owned after its source copy is destroyed");
                }
                else if(kind==11){Device replacement;replacement.adopt(fixture.device);fixture.device.adopt(replacement);render_set_matrix_410f90(c,Identity,6);}
                else if(kind==12){
                    PcRenderGlobals expected(g);const auto captured=expected.pixel().block;
                    for(auto& stage:g.pixel_for_render().stage){stage.entry[0].constant_a^=0x12345678u;stage.entry[0].constant_b^=0x87654321u;}
                    render_set_matrix_410f90(c,Identity,6);
                    check(!std::memcmp(&g.pixel().block,&captured,sizeof captured),"Deferred pixel constants must remain the original owned snapshot after stage updates");
                }
                else if(kind==13||kind==14){
                    if(shapes){unsigned slot=0;while(slot<128&&!g.pixel_shapes.entry(slot).valid)++slot;
                        check(slot<128,"Unknown-provider control must use an actual created shape");
                        auto& pipeline=g.pixel_for_render();pipeline.stage[0].entry[0].constant_a^=0x12345678u;
                        g.defer_pixel_block(slot,pipeline,g.shader().skip_final());}
                    PcRenderGlobals expected(g);const auto block=expected.pixel().block;
                    const auto saved=c.bank;const bool safe=c.material_programs_safe;unsigned calls=0;
                    c.material_programs_safe=false;
                    c.bank=[&](std::uint32_t id)->PcPmtResources*{
                        ++calls;const auto& raw=*reinterpret_cast<const render_state::PixelPipeline*>(g.ranges[3].words.data());
                        check(!std::memcmp(&raw.block,&block,sizeof block),"Unknown providers must observe the eager raw block before their first callback");
                        if(kind==14)throw std::runtime_error("Pixel provider error");return saved(id);
                    };
                    try{render_queue_flush_405890(c,queue,{0,1,2});}
                    catch(const std::runtime_error& error){c.bank=saved;c.material_programs_safe=safe;
                        if(kind!=14||std::strcmp(error.what(),"Pixel provider error"))throw;failed=true;}
                    c.bank=saved;c.material_programs_safe=safe;check(calls>0,"The unknown provider must actually be called");
                }
                else if(kind==15)g_ordered_material_programs=true;
                else if(kind==16)render_environment_matrix_4089a0(c,1,Identity);
                else if(kind==17){std::array<std::uint32_t,0x94/4> light{};light[0]=1;light[1]=3;
                    light[0x60/4]=render_state::bits(1.f);render_light_add_4107a0(c,driving::Bytes(light.data(),sizeof light));}
                else render_pixel_state_init_40ac60(c);
                if(kind<3||kind==6||kind==7||kind==9||kind==11||kind==15||kind==16||kind==17)
                    render_queue_flush_405890(c,queue,{0,1,2});
            });
            // The raw snapshot above completes the consumer chain. Include
            // auxiliary exposure/variant state as well as all raw CPU bytes.
            append(state.cpu,g.pixel_program_exposure_known);append(state.cpu,g.pixel_program_exposure);
            append(state.cpu,g.pixel_variant);append(state.cpu,g.arcade_combiner_constants);append(state.cpu,g.arcade_cube_sampler_active);
            return Result{std::move(state),g_pixel_view_materializations.load(std::memory_order_relaxed)-before,failed,reused};
        };
        const auto reference=execute(false),fast=execute(true);
        check(reference.state==fast.state&&reference.failed==fast.failed,"Pixel-view On/Off must preserve every CPU/device/ordered DIP and exposure metadata byte");
        check(reference.failed==(kind==14),"Unknown-provider failure behavior must be retained");
        if(shapes)check(reference.reused&&fast.reused,"Pixel-view omission controls require real owned-draw shape hits");
        if(shapes&&(kind<3||kind==16||kind==17))
            check(reference.copies==2&&fast.copies==(environment_reference?2u:1u),"Complete draw-helper-next-draw-snapshot chains must omit one real reconstruction, or retain both in environment-reference mode");
    }
    auto& g=owner.scene.globals();auto& c=owner.scene.flush_context();auto queue=owner.queue();
    g_render_cpu_shape_fast=true;render_queue_flush_405890(c,queue,{0,1,2});render_queue_flush_405890(c,queue,{0,1,2});
    unsigned slot=0;while(slot<128&&!g.pixel_shapes.entry(slot).valid)++slot;
    check(slot<128,"Copy-counter control must use an actual created shape");
    auto& pipeline=g.pixel_for_render();g.materialize_pixel_block();
    gameplay_diag::work_counters=false;const auto start=g_pixel_view_materializations.load(std::memory_order_relaxed);
    g.defer_pixel_block(slot,pipeline,g.shader().skip_final());g.materialize_pixel_block();
    check(g_pixel_view_materializations.load(std::memory_order_relaxed)==start,"Work-counter Off must add no pixel-copy observation");
    gameplay_diag::work_counters=true;g.defer_pixel_block(slot,pipeline,g.shader().skip_final());g.materialize_pixel_block();
    check(g_pixel_view_materializations.load(std::memory_order_relaxed)==start+1,"Work-counter On must count one completed pending-block reconstruction");
    g.materialize_pixel_block();(void)g.pixel_for_render();
    check(g_pixel_view_materializations.load(std::memory_order_relaxed)==start+1,"No-pending materialization and typed views must not add copy observations");
    gameplay_diag::work_counters=previous_counters;g_render_cpu_shape_fast=previous_shapes;g_render_pixel_view_fast=previous_view;
    g_ordered_material_programs=false;
}
}
int main(int argc,char** argv){try{
    check(ca::Available&&argc==2&&exe_image_loaded(),"Diagnostic build, owned asset root and owned EXE are required");
#ifdef _WIN32
    _putenv_s("OR2_STAGE_CULL","off");
#else
    setenv("OR2_STAGE_CULL","off",1);
#endif
    enhancements::set_tweak(enhancements::Tweak::ArcadeModels,false);
    enhancements::set_tweak(enhancements::Tweak::ArcadeTextures,false);
    enhancements::set_tweak(enhancements::Tweak::XboxLighting,true);
    enhancements::set_tweak(enhancements::Tweak::SkyGlow,true);
    g_surface_batches=false;g_surface_batches_cpu_fast=false;g_surface_index_compact=false;
    g_ordered_material_validate=false;g_node_matrix_reuse=false;g_node_cull_groups=false;g_object_constants_lazy=false;
    g_render_cpu_fast=true;g_render_prepared_fast=true;
    RetailAssetStore store;std::string error;check(retail_asset_store_open(store,argv[1],&error),"Owned root must resolve");
    std::vector<std::uint8_t> source;
    check(retail_asset_read_relative_inflated(store,"Stage/BEAC/cs_CS_BEAC_pmt.sz",source,128u<<20,&error),"Owned coastal PMT must inflate");
    Fixture fixture(std::move(source));flush_cases(fixture);invalid_offsets(fixture);construction_cases(fixture);animation_cases(fixture);colour_alternative_cases(fixture);disabled_surface_dispatch_cases(fixture);pixel_view_cases(fixture);
    worker_colour_snapshot_cases(fixture);
    worker_pixel_order_cases(fixture);
    ca::set_enabled(false);pc_perf_enabled()=false;
    std::printf("CPU attribution actual renderer: %u checks passed\n",checks);return 0;
}catch(const std::exception& error){std::fprintf(stderr,"CPU attribution actual renderer: %s\n",error.what());return 1;}}
