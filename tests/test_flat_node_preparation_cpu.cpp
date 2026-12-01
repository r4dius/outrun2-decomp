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
    unsigned camera{},lod{},capacity{1024},matrix_capacity{1024},stack_capacity{8};
    int stack_depth{},flag_depth{},flag{},opaque{},sections{},route{};bool force{},root_change{},immediate{},no_callback{},fast{true},noalloc{},serial{true};
};
struct Result {
    PcRenderQueue opaque,alpha;std::array<unsigned char,1024> arena{};std::array<unsigned,64> flags{};
    int depth{},offset{},flag_depth{},threshold{};unsigned immediate{},callbacks{};std::string error;PcFlatNodeStats counters;
};
Result run(PcModelBank& bank,const Scenario& sc,bool enabled){
    g_flat_node_preparation=enabled;const auto before=pc_flat_node_stats();g_render_cpu_fast=sc.fast;
    enhancements::set_tweak(enhancements::Tweak::DisableStageCulling,sc.force);enhancements::set_tweak_lod_bias(sc.lod);
    Result r;for(unsigned i=0;i<r.arena.size();++i)r.arena[i]=static_cast<unsigned char>(i*13u+7u);
    driving::PcMatrixStack stack{{r.arena.data(),r.arena.size()},sc.stack_depth*64,sc.stack_depth,int(sc.stack_capacity)};
    driving::pc_matrix_identity(stack);if(sc.root_change)stack.current().putf(0x30,3.25f);
    PcRenderView view{};std::memcpy(view.view_95d860.data(),CapturedView.data(),64);
    driving::Bytes vm(view.view_95d860.data(),64);vm.putf(0x30,vm.f32(0x30)+float(int(sc.camera)-1)*333.f);vm.putf(0x38,vm.f32(0x38)+float(sc.camera)*-1200.f);
    view.frustum_95bf40={-1.12f,1.12f,-.629f,.629f,1.f,sc.camera==4?800.f:60000.f};
    view.planes_95bf58={{{.6656f,0,.7463f,0},{-.6656f,0,.7463f,0},{0,.8465f,.5323f,0},{0,-.8465f,.5323f,0}}};
    if(sc.camera==3){vm.putf(0x30,100000.f);vm.putf(0x38,100000.f);}
    auto init=[&](PcRenderQueue& q){q.capacity=sc.capacity;q.matrix_capacity=sc.matrix_capacity;
        q.entries.resize(1024);q.matrices.resize(1024);for(auto& e:q.entries)e.fill(0xa5a5a5a5u);for(auto& m:q.matrices)m.fill(0x6b);
        q.undo.push_back({219,4,0x12345678});q.sort_order={7,2,5};q.sort_keys={1.25f,-2.5f};q.dispatch_revision=77;};
    init(r.opaque);init(r.alpha);
    PcRenderContext context{r.opaque,r.alpha,view,stack,[&](unsigned resource){return resource==bank.resource?&bank:nullptr;}};
    context.flat_nodes_serial=sc.serial;
    context.lod_threshold_8999b8=sc.camera==5?1:10;context.flag_depth_8999a0=sc.flag_depth;context.immediate_8999b0=sc.immediate?3u:0u;
    for(unsigned n=0;n<context.flag_stack_899560.size();++n)context.flag_stack_899560[n]=n*7u+123u;
    if(!sc.no_callback)context.flush_4052c0=[&]{++r.callbacks;check(stack.depth==sc.stack_depth,"Callback stack restored before flush");};
    std::array<std::uint16_t,8> sections{0,17,248,310,4,0xffff,0,0};
    if(sc.sections==2)sections={310,248,17,0,310,0xffff,0,0};
    if(sc.sections==3)sections={0,17,0xffff,0,0,0,0,0};
    const auto section_bytes=sc.sections==3?4u:12u;
    allocation_proof::forbidden=sc.noalloc;
    try{
        const auto id=(bank.resource<<16)|5u;
        if(sc.route==1)render_object_morph_405450(context,id,id,sc.opaque,0x123456u,32);
        else if(sc.route==2){const driving::PcMatrix16 identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};render_object_palette_405580(context,id,sc.opaque,0x123456u,32,reinterpret_cast<const unsigned char*>(identity.data()),1);}
        else render_object_405360(context,id,sc.opaque,sc.sections?driving::Bytes(sections.data(),section_bytes):driving::Bytes(nullptr,0),0x123456u,32,sc.flag);
    }
    catch(const std::exception& e){allocation_proof::forbidden=false;r.error=e.what();}
    allocation_proof::forbidden=false;
    r.depth=stack.depth;r.offset=int(stack.current_offset);r.flags=context.flag_stack_899560;r.flag_depth=context.flag_depth_8999a0;r.threshold=context.lod_threshold_8999b8;r.immediate=context.immediate_8999b0;r.counters=pc_flat_node_stats();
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
        check(original.error==prepared.error,"Original error string/prefix preserved");equal_queue(original.opaque,prepared.opaque);equal_queue(original.alpha,prepared.alpha);
        check(original.arena==prepared.arena,"Complete matrix arena and view scratch exact");
        check(original.flags==prepared.flags&&original.flag_depth==prepared.flag_depth&&original.depth==prepared.depth&&original.offset==prepared.offset&&original.threshold==prepared.threshold,"Stack/flags/threshold exact");
        check(original.immediate==prepared.immediate&&original.callbacks==prepared.callbacks,"Immediate callback ordering exact");
        check(original.counters.accepted_objects==0&&original.counters.source_checks==0,"Off never enters owner/source helper");
        check(original.counters.preparations==0&&prepared.counters.preparations==0,"No preparation inside object traversal");
    }catch(...){std::fprintf(stderr,"Case %u cam%u force%d lod%u cap%u mcap%u stack%u/%d flags%d/%d section%d immediate%d fast%d: %s/%s\n",cases,sc.camera,sc.force,sc.lod,sc.capacity,sc.matrix_capacity,sc.stack_capacity,sc.stack_depth,sc.flag_depth,sc.flag,sc.sections,sc.immediate,sc.fast,original.error.c_str(),prepared.error.c_str());throw;}
    return {std::move(original),std::move(prepared)};
}
int main(int argc,char** argv){try{
    check(argc==2&&exe_image_autoload(),"Owned game root and executable image required");
    runtime_attribution_set(false);pc_perf_enabled().store(false);g_node_matrix_reuse=false;g_node_cull_groups=false;
    enhancements::set_tweak(enhancements::Tweak::ArcadeModels,false);
    RetailAssetStore store;std::string error;check(retail_asset_store_open(store,argv[1],&error),"Owned root missing");std::vector<unsigned char> bytes;
    check(retail_asset_read_relative_inflated(store,"Stage/BEAC/cs_CS_BEAC_pmt.sz",bytes,128u<<20,&error),"Owned coastal bank missing");
    PcSoftD3D9Device device(64,64);device.count_only=true;PcSceneRenderer scene(device);check(scene.load_bank(219,std::move(bytes),error),"Actual coherent bank loader failed");
    auto* resources=scene.bank_resources(219);check(resources,"Loaded bank absent");PcModelBank bank{219,resources->view(),resources->object_count_0c,&resources->node_bounds};
    for(auto profile:{driving::PcD3dxCpuProfile::ReferenceSse,driving::PcD3dxCpuProfile::GenericX87}){
        driving::pc_d3dx_select_cpu_profile(profile);g_render_cpu_fast=true;std::unique_ptr<PcFlatNodeBank> owned;
        auto reprepare=[&]{owned=pc_prepare_flat_node_bank(bank);bank.flat_nodes=owned.get();check(owned&&owned->objects.size()>5&&owned->objects[5],"Actual flat source admission failed");};
        reprepare();const auto* owner=owned->objects[5].get();unsigned selected=0;for(const auto& p:owner->prepared)selected+=p.valid;
        check(owner->nodes.size()==311&&selected==249,"Actual311 node/249 static coastal family preserved");
        for(unsigned camera=0;camera<6;++camera)for(bool force:{false,true})for(unsigned lod:{0u,1u,3u})for(unsigned capacity:{0u,17u,1024u}){
            Scenario sc;sc.camera=camera;sc.force=force;sc.lod=lod;sc.capacity=capacity;sc.noalloc=true;
            auto results=pair(bank,sc);check(results.second.counters.accepted_objects==1,"Qualified full object uses owner");
            check(results.second.counters.world_products_saved==249&&results.second.counters.prepared_nodes==249,"249 world products removed with direct indexed copy");
            check(results.second.counters.world_centres_saved==249,"249 first world-centre transforms removed");
            if(camera==0&&lod==0&&capacity==1024)std::printf("profile=%u force=%u queued=%u/%u saved_worlds=%llu centres=%llu size_radii=%llu view_scale_lookups=%llu source=%llu\n",unsigned(profile),force,results.first.opaque.count,results.first.alpha.count,results.second.counters.world_products_saved,results.second.counters.world_centres_saved,results.second.counters.size_radii_saved,results.second.counters.view_scale_lookups_saved,results.second.counters.source_bytes);
        }
        for(int sections:{1,2,3})for(bool force:{false,true}){Scenario sc;sc.sections=sections;sc.force=force;pair(bank,sc);}
        for(int opaque:{0,1})for(bool no_callback:{false,true}){Scenario sc;sc.immediate=true;sc.no_callback=no_callback;sc.opaque=opaque;pair(bank,sc);}
        for(unsigned mcap:{0u,1u,7u}){Scenario sc;sc.matrix_capacity=mcap;pair(bank,sc);}
        for(int route:{1,2})for(bool force:{false,true}){Scenario sc;sc.route=route;sc.force=force;auto p=pair(bank,sc);check(p.second.counters.accepted_objects==0,"Morph/palette wrappers keep original walker");}
        for(int depth:{0,1,4}){Scenario sc;sc.stack_depth=depth;pair(bank,sc);}
        for(unsigned capacity:{1u,2u,3u}){Scenario sc;sc.stack_capacity=capacity;auto p=pair(bank,sc);check(p.second.counters.accepted_objects==(capacity>=3u),"Three slots suffice; smaller/overflowing stacks reference fallback");}
        for(int depth:{-1,64}){Scenario sc;sc.flag_depth=depth;auto p=pair(bank,sc);check(p.second.counters.accepted_objects==0,"Invalid flag stack reference fallback");}
        for(int flag:{1,2,3,4}){Scenario sc;sc.flag=flag;auto p=pair(bank,sc);check(p.second.counters.accepted_objects==0,"Descriptor override reference fallback");}
        {Scenario sc;sc.root_change=true;auto p=pair(bank,sc);check(!p.second.counters.accepted_objects,"Nonidentity parent reference fallback");}
        {Scenario sc;sc.fast=false;auto p=pair(bank,sc);check(!p.second.counters.accepted_objects,"Reference slow scratch path fallback");}
        {Scenario sc;sc.serial=false;auto p=pair(bank,sc);check(!p.second.counters.accepted_objects,"Missing serial-source capability fallback");}
        {g_node_matrix_reuse=true;auto p=pair(bank,{});check(!p.second.counters.accepted_objects,"Generic matrix-cache trial stays original");g_node_matrix_reuse=false;}
        {g_node_cull_groups=true;auto p=pair(bank,{});check(!p.second.counters.accepted_objects,"Group-culling trial stays original");g_node_cull_groups=false;}
        {runtime_attribution_set(true);auto p=pair(bank,{});check(!p.second.counters.accepted_objects,"Runtime observer stays original");runtime_attribution_set(false);}
        {pc_perf_enabled().store(true);auto p=pair(bank,{});check(!p.second.counters.accepted_objects,"Perf observer stays original");pc_perf_enabled().store(false);}
        {const auto other=profile==driving::PcD3dxCpuProfile::ReferenceSse?driving::PcD3dxCpuProfile::GenericX87:driving::PcD3dxCpuProfile::ReferenceSse;driving::pc_d3dx_select_cpu_profile(other);auto p=pair(bank,{});check(!p.second.counters.accepted_objects,"Changed arithmetic profile fallback");driving::pc_d3dx_select_cpu_profile(profile);}
        // Each current mutable dependency is read afresh before using owned typed records.
        const auto object=owner->object;const auto matrix_at=owner->matrix_at;
        for(auto at:{object.nodes+4u,object.nodes+20u,object.nodes+44u,matrix_at+48u,object.info+8u}){
            const auto old=bank.system.u32(at);bank.system.put32(at,old^1u);auto p=pair(bank,{});check(!p.second.counters.accepted_objects,"Mutated source dependency fallback");bank.system.put32(at,old);reprepare();
        }
        {auto& bound=resources->node_bounds[5][0];auto old=bound;bound+=1.f;auto p=pair(bank,{});check(!p.second.counters.accepted_objects,"Current loaded view bound fallback");bound=old;reprepare();}
        {auto replacement=bank;auto p=pair(replacement,{});check(!p.second.counters.accepted_objects,"Replacement bank identity fallback");reprepare();}
        {const auto rounding=std::fegetround();std::fesetround(FE_UPWARD);auto p=pair(bank,{});check(!p.second.counters.accepted_objects,"Changed hardware rounding fallback");std::fesetround(rounding);}
#if defined(__x86_64__) || defined(_M_X64)
        {const auto control=_mm_getcsr();_mm_setcsr(control^0x8000u);auto p=pair(bank,{});check(!p.second.counters.accepted_objects,"Changed FTZ control fallback");_mm_setcsr(control);}
        {const auto control=_mm_getcsr();_mm_setcsr(control^0x40u);auto p=pair(bank,{});check(!p.second.counters.accepted_objects,"Changed DAZ control fallback");_mm_setcsr(control);}
#endif
        {const auto at=object.nodes+32u;const auto old=bank.system.u32(at);bank.system.put32(at,0u);auto rejected=pc_prepare_flat_node_bank(bank);check(!rejected||!rejected->objects[5],"Nonflat child hierarchy refused");bank.system.put32(at,old);}
        reprepare();check(pair(bank,{}).second.counters.accepted_objects==1,"Restored source admitted by a fresh owner");
        bank.flat_nodes=nullptr;owned.reset();
    }
    check(allocation_proof::rejected==0,"Steady original and prepared walker make no C++ allocations");
    std::printf("Flat node shared CPU: %u checks, %u complete actual-source comparisons, unexpected allocations=%u\n",checks,cases,allocation_proof::rejected);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
