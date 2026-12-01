#include "platform/pc_flat_node_preparation.hpp"
#include "platform/pc_render_cpu_cache.hpp"
#include "platform/structural_cpu_trials.hpp"
#include "platform/gameplay_diagnostics.hpp"
#include "platform/render_worker.hpp"
#include "driving/pc_x87.hpp"
#include "system/perf.hpp"
#include "system/runtime_attribution.hpp"
#include <cfenv>
#if defined(__x86_64__) || defined(_M_X64)
#include <xmmintrin.h>
#endif
#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/retail_asset_store.hpp"
#include "platform/pc_pmt_loader.hpp"
#include "enhancements/tweaks.hpp"
#include "system/exe_image.hpp"
#include "support/prepared_recipe_camera.hpp"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <stdexcept>
#include <tuple>
#include "platform/pc_identity_world_visibility.hpp"
#include "enhancements/fsr_motion.hpp"
#include <new>
#if defined(_MSC_VER)
#include <malloc.h>
#endif
namespace allocation_proof {
inline thread_local bool forbidden{};inline unsigned rejected{};
void check(){if(forbidden){++rejected;throw std::bad_alloc();}}
}
void* operator new(std::size_t n){allocation_proof::check();if(auto p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete(void* p)noexcept{std::free(p);}void operator delete[](void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}void operator delete[](void* p,std::size_t)noexcept{std::free(p);}
void* operator new(std::size_t n,std::align_val_t a){allocation_proof::check();void* p=nullptr;
#if defined(_MSC_VER)
    p=_aligned_malloc(n?n:1,std::size_t(a));
#else
    if(posix_memalign(&p,std::size_t(a),n?n:1))p=nullptr;
#endif
    if(p)return p;throw std::bad_alloc();}
void* operator new[](std::size_t n,std::align_val_t a){return ::operator new(n,a);}
void operator delete(void* p,std::align_val_t)noexcept{
#if defined(_MSC_VER)
    _aligned_free(p);
#else
    std::free(p);
#endif
}void operator delete[](void* p,std::align_val_t)noexcept{
#if defined(_MSC_VER)
    _aligned_free(p);
#else
    std::free(p);
#endif
}
void operator delete(void* p,std::size_t,std::align_val_t)noexcept{
#if defined(_MSC_VER)
    _aligned_free(p);
#else
    std::free(p);
#endif
}void operator delete[](void* p,std::size_t,std::align_val_t)noexcept{
#if defined(_MSC_VER)
    _aligned_free(p);
#else
    std::free(p);
#endif
}
using namespace outrun;using namespace platform;using namespace platform::pmt_records;

unsigned checks{},cases{};
void check(bool v,const char* s){++checks;if(!v)throw std::runtime_error(s);}
struct Scenario {
    unsigned object{},camera{},lod{},capacity{1024},matrix_capacity{1024},stack_capacity{8};
    int stack_depth{},flag_depth{},flag{},opaque{},sections{},route{};unsigned alias{},root_variant{};bool force{},root_change{},immediate{},no_callback{},fast{true},noalloc{},serial{true};
};
struct Result {
    PcRenderQueue opaque,alpha;std::array<unsigned char,1024> arena{};std::array<unsigned,64> flags{};
    int depth{},offset{},flag_depth{},threshold{};unsigned immediate{},callbacks{};std::string error;PcFlatNodeStats counters;PcIdentityWorldStats identity;unsigned walked{};int fp_exceptions{};
};
Result run(PcModelBank& bank,const Scenario& sc,bool enabled){
    g_flat_node_preparation=false;g_identity_world_centres=enabled;const auto identity_before=pc_identity_world_stats();const auto before=pc_flat_node_stats();unsigned old_nodes,old_queued;render_queue_stats_take(old_nodes,old_queued);g_render_cpu_fast=sc.fast;
    enhancements::set_tweak(enhancements::Tweak::DisableStageCulling,sc.force);enhancements::set_tweak_lod_bias(sc.lod);
    Result r;for(unsigned i=0;i<r.arena.size();++i)r.arena[i]=static_cast<unsigned char>(i*13u+7u);
    driving::PcMatrixStack stack{{r.arena.data(),r.arena.size()},sc.stack_depth*64,sc.stack_depth,int(sc.stack_capacity)};
    driving::pc_matrix_identity(stack);if(sc.root_variant)stack.current().put32(4,sc.root_variant);if(sc.root_change)stack.current().putf(0x30,3.25f);
    PcRenderView view{};std::memcpy(view.view_95d860.data(),CapturedView.data(),64);
    driving::Bytes vm(view.view_95d860.data(),64);if(sc.camera){vm.putf(0x30,vm.f32(0x30)+float(int(sc.camera)-1)*333.f);vm.putf(0x38,vm.f32(0x38)+float(sc.camera)*-1200.f);}
    view.frustum_95bf40={-1.12f,1.12f,-.629f,.629f,1.f,sc.camera==4?800.f:60000.f};
    view.planes_95bf58={{{.6656f,0,.7463f,0},{-.6656f,0,.7463f,0},{0,.8465f,.5323f,0},{0,-.8465f,.5323f,0}}};
    if(sc.camera==3){vm.putf(0x30,100000.f);vm.putf(0x38,100000.f);}
    auto init=[&](PcRenderQueue& q){q.capacity=sc.capacity;q.matrix_capacity=sc.matrix_capacity;
        q.entries.resize(1024);q.matrices.resize(1024);for(auto& e:q.entries)e.fill(0xa5a5a5a5u);for(auto& m:q.matrices)m.fill(0x6b);
        q.undo.push_back({219,4,0x12345678});q.sort_order={7,2,5};q.sort_keys={1.25f,-2.5f};q.dispatch_revision=77;};
    init(r.opaque);init(r.alpha);
    if(sc.alias){
        if(sc.alias==1)stack.storage={r.alpha.matrices.data(),r.alpha.matrices.size()*sizeof(r.alpha.matrices[0])};
        else stack.storage={r.alpha.entries.data(),r.alpha.entries.size()*sizeof(r.alpha.entries[0])};
        driving::pc_matrix_identity(stack);
    }
    PcRenderContext context{r.opaque,r.alpha,view,stack,[&](unsigned resource){return resource==bank.resource?&bank:nullptr;}};
    context.flat_nodes_serial=sc.serial;
    context.lod_threshold_8999b8=sc.camera==5?1:10;context.flag_depth_8999a0=sc.flag_depth;context.immediate_8999b0=sc.immediate?3u:0u;
    for(unsigned n=0;n<context.flag_stack_899560.size();++n)context.flag_stack_899560[n]=n*7u+123u;
    if(sc.alias==3){stack.storage={context.flag_stack_899560.data(),sizeof context.flag_stack_899560};driving::pc_matrix_identity(stack);}
    if(!sc.no_callback)context.flush_4052c0=[&]{++r.callbacks;check(stack.depth==sc.stack_depth,"Callback stack restored before flush");};
    std::array<std::uint16_t,8> sections{0,17,248,310,4,0xffff,0,0};
    if(sc.sections==2)sections={310,248,17,0,310,0xffff,0,0};
    if(sc.sections==3)sections={0,17,0xffff,0,0,0,0,0};
    const auto section_bytes=sc.sections==3?4u:12u;
    std::feclearexcept(FE_ALL_EXCEPT);allocation_proof::forbidden=sc.noalloc;
    try{
        const auto id=(bank.resource<<16)|sc.object;
        if(sc.route==1)render_object_morph_405450(context,id,id,sc.opaque,0x123456u,32);
        else if(sc.route==2){const driving::PcMatrix16 identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};render_object_palette_405580(context,id,sc.opaque,0x123456u,32,reinterpret_cast<const unsigned char*>(identity.data()),1);}
        else render_object_405360(context,id,sc.opaque,sc.sections?driving::Bytes(sections.data(),section_bytes):driving::Bytes(nullptr,0),0x123456u,32,sc.flag);
    }
    catch(const std::exception& e){allocation_proof::forbidden=false;r.error=e.what();}
    allocation_proof::forbidden=false;r.fp_exceptions=std::fetestexcept(FE_ALL_EXCEPT);
    r.depth=stack.depth;r.offset=int(stack.current_offset);r.flags=context.flag_stack_899560;r.flag_depth=context.flag_depth_8999a0;r.threshold=context.lod_threshold_8999b8;r.immediate=context.immediate_8999b0;r.counters=pc_flat_node_stats();r.identity=pc_identity_world_stats();
    r.identity.object_checks-=identity_before.object_checks;r.identity.objects-=identity_before.objects;
    r.identity.centres_tested-=identity_before.centres_tested;r.identity.centres_saved-=identity_before.centres_saved;r.identity.centre_fallbacks-=identity_before.centre_fallbacks;unsigned ignored;render_queue_stats_take(r.walked,ignored);
    r.counters.preparations-=before.preparations;r.counters.source_checks-=before.source_checks;r.counters.source_bytes-=before.source_bytes;
    r.counters.accepted_objects-=before.accepted_objects;r.counters.walked_nodes-=before.walked_nodes;r.counters.prepared_nodes-=before.prepared_nodes;
    r.counters.world_products_saved-=before.world_products_saved;r.counters.world_centres_saved-=before.world_centres_saved;
    r.counters.size_radii_saved-=before.size_radii_saved;r.counters.view_scale_lookups_saved-=before.view_scale_lookups_saved;
    return r;
}
void equal_queue(const PcRenderQueue& a,const PcRenderQueue& b){
    check(a.count==b.count&&a.capacity==b.capacity&&a.matrix_count==b.matrix_count&&a.matrix_capacity==b.matrix_capacity,"Queue counts/capacities exact");
    check(a.entries==b.entries&&a.matrices==b.matrices,"Full queue entries/world matrix pool exact");
    check(a.undo.size()==b.undo.size()&&std::memcmp(a.undo.data(),b.undo.data(),a.undo.size()*sizeof(a.undo[0]))==0,"Undo state exact");
    check(a.sort_order==b.sort_order&&a.sort_keys==b.sort_keys&&a.dispatch_revision==b.dispatch_revision,"Sort and dispatch scratch preserved");
}
std::pair<Result,Result> pair(PcModelBank& bank,const Scenario& sc){
    auto original=run(bank,sc,false),prepared=run(bank,sc,true);++cases;
    try{
        check(original.error==prepared.error,"Original error string/prefix preserved");check(original.fp_exceptions==prepared.fp_exceptions,"All hardware FP exception flags equal");equal_queue(original.opaque,prepared.opaque);equal_queue(original.alpha,prepared.alpha);
        check(original.arena==prepared.arena,"Complete matrix arena and view scratch exact");
        check(original.flags==prepared.flags&&original.flag_depth==prepared.flag_depth&&original.depth==prepared.depth&&original.offset==prepared.offset&&original.threshold==prepared.threshold,"Stack/flags/threshold exact");
        check(original.immediate==prepared.immediate&&original.callbacks==prepared.callbacks,"Immediate callback ordering exact");
        check(original.identity.object_checks==0&&original.identity.centres_tested==0,"Off does no selector or per-node identity work");check(original.walked==prepared.walked,"All original node tests remain");
        check(original.counters.preparations==0&&prepared.counters.preparations==0,"No preparation inside object traversal");
    }catch(...){std::fprintf(stderr,"Case %u cam%u force%d lod%u cap%u mcap%u stack%u/%d flags%d/%d section%d immediate%d fast%d: %s/%s\n",cases,sc.camera,sc.force,sc.lod,sc.capacity,sc.matrix_capacity,sc.stack_capacity,sc.stack_depth,sc.flag_depth,sc.flag,sc.sections,sc.immediate,sc.fast,original.error.c_str(),prepared.error.c_str());throw;}
    return {std::move(original),std::move(prepared)};
}

namespace outrun::platform::identity_trial {
bool centre(const pmt_records::PmtNode&,driving::CourseProbe&) noexcept;
}
int main(int argc,char** argv){try {
    check(argc==2&&exe_image_autoload(),"Owned root and executable required");
    runtime_attribution_set(false);pc_perf_enabled().store(false);g_node_matrix_reuse=false;g_node_cull_groups=false;g_flat_node_preparation=false;
    enhancements::set_tweak(enhancements::Tweak::ArcadeModels,false);
    RetailAssetStore store;std::string error;check(retail_asset_store_open(store,argv[1],&error),"Owned root missing");std::vector<unsigned char> bytes;
    check(retail_asset_read_relative_inflated(store,"Stage/BEAC/cs_CS_BEAC_pmt.sz",bytes,128u<<20,&error),"Owned bank missing");
    PcSoftD3D9Device device(64,64);device.count_only=true;PcSceneRenderer scene(device);check(scene.load_bank(219,std::move(bytes),error),"Real loader failed");
    auto* resources=scene.bank_resources(219);check(resources,"Loaded bank absent");PcModelBank bank{219,resources->view(),resources->object_count_0c,&resources->node_bounds};
    std::vector<unsigned char> source(bank.system.data(),bank.system.data()+bank.system.size());
    for(auto profile:{driving::PcD3dxCpuProfile::ReferenceSse,driving::PcD3dxCpuProfile::GenericX87}) {
        driving::pc_d3dx_select_cpu_profile(profile);g_render_cpu_fast=true;
        for(unsigned object=0;object<6;++object)for(unsigned camera=0;camera<6;++camera)for(bool force:{false,true})for(unsigned capacity:{0u,17u,1024u}) {
            Scenario sc;sc.object=object;sc.camera=camera;sc.force=force;sc.capacity=capacity;sc.noalloc=true;
            auto result=pair(bank,sc);
            check(!std::memcmp(source.data(),bank.system.data(),source.size()),"Original source untouched");
            if(camera==0&&capacity==1024)std::printf("coverage profile=%u object=%u force=%u walked=%u queued=%u/%u objectChecks=%llu admitted=%llu tested=%llu saved=%llu fallback=%llu\n",unsigned(profile),object,force,result.first.walked,result.first.opaque.count,result.first.alpha.count,result.second.identity.object_checks,result.second.identity.objects,result.second.identity.centres_tested,result.second.identity.centres_saved,result.second.identity.centre_fallbacks);
            if(profile==driving::PcD3dxCpuProfile::GenericX87)check(!result.second.identity.centres_saved,"Unknown profile keeps original centre transform");
        }
        for(unsigned object:{0u,3u,5u}) {
            for(int sections:{1,2,3})for(bool force:{false,true}) {Scenario sc;sc.object=object;sc.sections=sections;sc.force=force;pair(bank,sc);}
            for(int opaque:{0,1})for(bool no_callback:{false,true}) {Scenario sc;sc.object=object;sc.immediate=true;sc.no_callback=no_callback;sc.opaque=opaque;pair(bank,sc);}
            for(unsigned mcap:{0u,1u,7u}) {Scenario sc;sc.object=object;sc.matrix_capacity=mcap;pair(bank,sc);}
            for(int route:{1,2})for(bool force:{false,true}) {Scenario sc;sc.object=object;sc.route=route;sc.force=force;auto p=pair(bank,sc);check(!p.second.identity.centres_saved,"Morph and palette roots stay original");}
            for(int depth:{0,1,4}) {Scenario sc;sc.object=object;sc.stack_depth=depth;pair(bank,sc);}
            for(unsigned capacity:{1u,2u,3u}) {Scenario sc;sc.object=object;sc.stack_capacity=capacity;pair(bank,sc);}
            for(int depth:{-1,64}) {Scenario sc;sc.object=object;sc.flag_depth=depth;pair(bank,sc);}
            {Scenario sc;sc.object=object;sc.root_change=true;auto p=pair(bank,sc);check(!p.second.identity.centres_saved,"Nonidentity parent original");}
            {Scenario sc;sc.object=object;sc.fast=false;auto p=pair(bank,sc);check(!p.second.identity.centres_saved,"Slow scratch path original");}
        }
    }
    driving::pc_d3dx_select_cpu_profile(driving::PcD3dxCpuProfile::ReferenceSse);
    for(unsigned alias:{1u,2u,3u}){Scenario sc;sc.alias=alias;auto p=pair(bank,sc);check(!p.second.identity.centres_saved,"Aliased queue/context/matrix owner original");}
    {
        // Construct a valid exact-identity64B parent ending in the first byte
        // of the stack's own control object. The stored pointer's low byte
        // is already0x3f, so writing identity does not corrupt its metadata.
        alignas(256) std::array<unsigned char,2048> storage{};
        auto* overlapping=::new (storage.data()+512) driving::PcMatrixStack{{storage.data()+63,storage.size()-63},386,0,8};
        driving::pc_matrix_identity(*overlapping);
        check(overlapping->current().data()==storage.data()+449,"Actual parent/control byte overlap constructed");
        PcRenderQueue opaque,alpha;render_queues_reset_405160(opaque,alpha);PcRenderView view{};
        PcRenderContext context{opaque,alpha,view,*overlapping,[&](unsigned){return &bank;}};
        identity_world_detail::Walk admission;check(!admission.admit(context),"Exact identity with stack-control alias refuses before traversal");
        overlapping->~PcMatrixStack();
    }
    {enhancements::fsr_begin_capture(true);auto p=pair(bank,{});check(!p.second.identity.objects,"Active temporal metadata keeps original path");enhancements::fsr_begin_capture(false);}
    {
        struct Holder {std::array<unsigned char,64> padding{};PcRenderQueue queue;};
        Holder owned;PcRenderQueue opaque;render_queues_reset_405160(opaque,owned.queue);
        owned.queue.count=63;owned.queue.capacity=100;
        auto* parent=reinterpret_cast<unsigned char*>(&owned.queue)-63;
        driving::PcMatrixStack stack{{parent,63+sizeof owned.queue},0,0,2};driving::pc_matrix_identity(stack);
        check(owned.queue.count==63&&stack.current().f32(60)==1.f,"Valid queue.count63 occupies identity parent's last byte");
        owned.queue.count=64;check(stack.current().f32(60)==4.f,"Actual enqueue-count write would change parent W1 to4");owned.queue.count=63;
        PcRenderView view{};PcRenderContext context{opaque,owned.queue,view,stack,[&](unsigned){return &bank;}};
        identity_world_detail::Walk admission;check(!admission.admit(context),"Exact identity parent overlapping a queue control owner refuses before traversal");
    }
    for(unsigned word:{0x80000000u,0x00000001u,0x3f000000u,0x7f800000u,0x7fc12345u}){Scenario sc;sc.root_variant=word;auto p=pair(bank,sc);check(!p.second.identity.centres_saved,"Non-exact identity world bits original");}
    for(auto profile:{driving::X87Precision::Double53,driving::X87Precision::Extended64}){auto previous=driving::x87_precision();driving::x87_precision()=profile;auto p=pair(bank,{});check(!p.second.identity.centres_saved,"Other precision original");driving::x87_precision()=previous;}
    {auto old=std::fegetround();for(auto rounding:{FE_UPWARD,FE_DOWNWARD,FE_TOWARDZERO}){std::fesetround(rounding);auto p=pair(bank,{});check(!p.second.identity.centres_saved,"Non-nearest rounding original");}std::fesetround(old);}
    auto object=pmt<PmtObject>(bank.system,0x18);const auto centre_at=object.nodes+4;
    for(unsigned relative:{0u,28u,32u,44u}){const auto at=object.nodes+relative;const auto old=bank.system.u32(at);
        for(unsigned word:{old^2u,0xffffffffu,0x7fffffffu}){bank.system.put32(at,word);pair(bank,{});}bank.system.put32(at,old);}
    for(unsigned word:{0u,0x80000000u,1u,0x007fffffu,0x00800000u,0x00ffffffu,0x01000000u,0x3f800000u,0x7f7fffffu,0x7f800000u,0xff800000u,0x7fc12345u,0xff812345u}) {
        auto old=bank.system.u32(centre_at);bank.system.put32(centre_at,word);pair(bank,{});bank.system.put32(centre_at,old);
    }
    // Prove the narrow algebra independently of the queued traversal. Values
    // are generated as raw binary32 bits and compared with the real profile.
    driving::PcMatrix16 identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    {PmtNode node{};node.centre[0]=1.f;node.centre[1]=-1.f;node.centre[2]=0.f;driving::CourseProbe actual;
        check(identity_world_detail::centre(node,actual),"Unit reference input admitted");
        unsigned word;std::memcpy(&word,&actual.x,4);check(word==0x3f7fffffu&&actual.x!=node.centre[0],"Mathematical identity negative control retains reference reciprocal");}
    std::uint32_t seed=0xc001cafeu;unsigned admitted=0,declined=0;
    for(unsigned n=0;n<200000;++n){PmtNode node{};for(float& f:node.centre){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;std::memcpy(&f,&seed,4);}driving::CourseProbe actual;
        if(identity_world_detail::centre(node,actual)){++admitted;auto expected=driving::pc_transform_point({identity.data(),64},{node.centre[0],node.centre[1],node.centre[2]});check(!std::memcmp(&actual,&expected,sizeof actual),"Raw-bit identity profile algebra exact");}
        else ++declined;
    }
    check(admitted>180000&&declined>1000,"Adversarial domain has positive and negative coverage");
    check(allocation_proof::rejected==0,"No per-node/per-object C++ allocations");
    std::printf("Identity visibility: %u checks, %u complete queue comparisons, %u raw-bit points admitted/%u declined, unexpected allocations=%u\n",checks,cases,admitted,declined,allocation_proof::rejected);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
