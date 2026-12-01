#include "platform/pc_flat_node_preparation.hpp"
#include "platform/pc_render_cpu_cache.hpp"
#include "platform/structural_cpu_trials.hpp"
#include "platform/gameplay_diagnostics.hpp"
#include "platform/draw_workload_census.hpp"
#include "platform/render_worker.hpp"
#include "driving/pc_x87.hpp"
#include "system/perf.hpp"
#include "system/runtime_attribution.hpp"
#include <algorithm>
#include <cfenv>
#include <cmath>
#include <cstring>
#include <limits>
#if defined(__x86_64__) || defined(_M_X64)
#include <xmmintrin.h>
#endif
namespace outrun::platform {
namespace {
using namespace pmt_records;
PcFlatNodeStats stats;
PcFlatNodeMathKey math_key(){
    std::uint64_t hardware=0;
#if defined(__aarch64__)
    __asm__ volatile("mrs %0, fpcr":"=r"(hardware));
#elif defined(__x86_64__) || defined(_M_X64)
    hardware=_mm_getcsr()&0xe040u; // Rounding, FTZ, DAZ; ignore exception flags.
#endif
    return {unsigned(driving::pc_d3dx_cpu_profile()),unsigned(driving::x87_precision()),std::fegetround(),hardware};
}
std::array<u32,5> object_key(const PmtObject& o){return {o.unknown00,o.nodes,o.matrices,o.meshes,o.info};}
bool source_matches(const PcFlatNodeObject& owner,const PcModelBank& bank,const PmtObject& object){
    ++stats.source_checks;
    if(&bank!=owner.identity||bank.resource!=owner.resource||bank.system.data()!=owner.system||bank.system.size()!=owner.system_size||
       bank.object_count!=owner.objects||object_key(object)!=object_key(owner.object)||bank.node_bounds!=owner.bounds_identity)return false;
    std::array<u32,3> info{};std::memcpy(info.data(),bank.system.sub(object.info,12).data(),12);if(info!=owner.info)return false;
    const auto bytes=owner.nodes.size()*sizeof(PmtNode);bank.system.check(object.nodes,bytes);bank.system.check(owner.matrix_at,owner.matrix_bytes.size());
    stats.source_bytes+=bytes+owner.matrix_bytes.size()+sizeof info;
    if(std::memcmp(bank.system.data()+object.nodes,owner.nodes.data(),bytes)||std::memcmp(bank.system.data()+owner.matrix_at,owner.matrix_bytes.data(),owner.matrix_bytes.size()))return false;
    if(bank.node_bounds){
        if(bank.node_bounds->size()!=owner.bounds_count)return false;
        if(owner.index<owner.bounds_count){const auto& live=(*bank.node_bounds)[owner.index];if(live.size()!=owner.bounds.size())return false;
            stats.source_bytes+=owner.bounds.size()*sizeof(float);if(!owner.bounds.empty()&&std::memcmp(live.data(),owner.bounds.data(),owner.bounds.size()*sizeof(float)))return false;}
    }
    return true;
}
unsigned candidate_nodes(const PcModelBank& bank,u32 index){
    const auto object=pmt<PmtObject>(bank.system,0x18u+index*sizeof(PmtObject));
    const auto count=pmt_node_count(bank.system.data(),bank.system.size(),object);
    if(!count||count>PcFlatNodeBank::MaxNodes||!object.info)return 0;
    bank.system.check(object.nodes,count*sizeof(PmtNode));unsigned selected=0;
    for(unsigned n=0;n<count;++n){const auto node=pmt<PmtNode>(bank.system,object.nodes+n*sizeof(PmtNode));
        if(node.child>=0||node.sibling!=(n+1<count?std::int32_t(n+1):-1))return 0;
        if(node.flags==0x2au&&node.matrix>=0&&node.mesh[0]>=0)++selected;
    }
    return selected;
}
std::unique_ptr<PcFlatNodeObject> prepare_object(const PcModelBank& bank,u32 index){
    auto owner=std::make_unique<PcFlatNodeObject>();owner->identity=&bank;owner->system=bank.system.data();owner->system_size=bank.system.size();owner->resource=bank.resource;owner->index=index;owner->objects=bank.object_count;
    owner->object=pmt<PmtObject>(bank.system,0x18u+index*sizeof(PmtObject));owner->math=math_key();if(owner->math.rounding!=FE_TONEAREST)return {};
    const auto& object=owner->object;const auto count=pmt_node_count(bank.system.data(),bank.system.size(),object);if(!count||count>PcFlatNodeBank::MaxNodes||!object.info)return {};
    std::memcpy(owner->info.data(),bank.system.sub(object.info,12).data(),12);
    owner->nodes.resize(count);owner->prepared.resize(count);std::memcpy(owner->nodes.data(),bank.system.sub(object.nodes,count*sizeof(PmtNode)).data(),count*sizeof(PmtNode));
    unsigned first_matrix=~0u,last_matrix=0,selected=0;
    for(unsigned n=0;n<count;++n){const auto& node=owner->nodes[n];
        if(node.child>=0||node.sibling!=(n+1<count?std::int32_t(n+1):-1))return {};
        if(!std::isfinite(node.radius)||node.radius<0)return {};for(float v:node.centre)if(!std::isfinite(v))return {};
        if(node.matrix>=0){first_matrix=std::min(first_matrix,unsigned(node.matrix));last_matrix=std::max(last_matrix,unsigned(node.matrix));}
    }
    if(first_matrix==~0u||last_matrix-first_matrix>=PcFlatNodeBank::MaxMatrices)return {};
    const std::uint64_t begin=std::uint64_t(object.matrices)+std::uint64_t(first_matrix)*64,size=(std::uint64_t(last_matrix)-first_matrix+1)*64;
    if(begin>std::numeric_limits<u32>::max())return {};owner->matrix_at=u32(begin);const auto matrices=bank.system.sub(std::size_t(begin),std::size_t(size));
    owner->matrix_bytes.assign(matrices.data(),matrices.data()+matrices.size());
    for(std::size_t at=0;at<matrices.size();at+=4)if(!std::isfinite(matrices.f32(at)))return {};
    owner->bounds_identity=bank.node_bounds;owner->bounds_count=bank.node_bounds?bank.node_bounds->size():0;
    if(index<owner->bounds_count)owner->bounds=(*bank.node_bounds)[index];for(float bound:owner->bounds)if(!std::isfinite(bound)||bound<0)return {};
    const driving::PcMatrix16 identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    for(unsigned n=0;n<count;++n){const auto& node=owner->nodes[n];if(node.flags!=0x2au||node.matrix<0||node.mesh[0]<0)continue;
        auto& target=owner->prepared[n];driving::PcMatrix16 local{};std::memcpy(local.data(),bank.system.sub(object.matrices+unsigned(node.matrix)*64,64).data(),64);
        target.world=driving::pc_d3dx_matrix_multiply(local,identity);
        const driving::Bytes world(target.world.data(),64);target.world_centre=driving::pc_transform_point(world,{node.centre[0],node.centre[1],node.centre[2]});
        driving::PcMatrixStack stack{world,0,0,1};const auto u=driving::pc_matrix_vector(stack,{.577350259f,.577350259f,.577350259f});
        using X=driving::X87Render;target.size_radius=float(driving::x87_sqrt((X(u.z)*u.z+X(u.y)*u.y)+X(u.x)*u.x)*node.radius);
        target.scale=pc_view_radius_scale(target.world.data());float bound=node.radius;if(n<owner->bounds.size())bound=std::max(bound,owner->bounds[n]);target.view_radius=bound*target.scale*1.0001f;
        if(!std::isfinite(target.world_centre.x)||!std::isfinite(target.world_centre.y)||!std::isfinite(target.world_centre.z)||!std::isfinite(target.size_radius)||!std::isfinite(target.scale)||!std::isfinite(target.view_radius))return {};
        target.valid=true;++selected;
    }
    if(!selected||!source_matches(*owner,bank,owner->object))return {};return owner;
}
bool overlaps(const void* a,std::size_t as,const void* b,std::size_t bs){
    if(!as||!bs)return false;const auto x=reinterpret_cast<std::uintptr_t>(a),y=reinterpret_cast<std::uintptr_t>(b);
    if(x>~std::uintptr_t(0)-as||y>~std::uintptr_t(0)-bs)return true;return x<y+bs&&y<x+as;
}
}
std::unique_ptr<PcFlatNodeBank> pc_prepare_flat_node_bank(const PcModelBank& bank)noexcept{
    ++stats.preparations;
    try{
        if(!bank.object_count||bank.object_count>PcFlatNodeBank::MaxObjects||math_key().rounding!=FE_TONEAREST)return {};
        struct Candidate {unsigned count{},index{};};std::array<Candidate,PcFlatNodeBank::MaxObjects> candidates{};unsigned count=0;
        for(unsigned i=0;i<bank.object_count;++i)try{if(const auto n=candidate_nodes(bank,i))candidates[count++]={n,i};}catch(const std::out_of_range&){}
        if(!count)return {};
        // Spend the bounded owner budget on the largest qualified flat objects.
        std::sort(candidates.begin(),candidates.begin()+count,[](const Candidate& a,const Candidate& b){return a.count>b.count||(a.count==b.count&&a.index<b.index);});
        auto result=std::make_unique<PcFlatNodeBank>();result->objects.resize(bank.object_count);unsigned made=0;
        for(unsigned i=0;i<count&&made<PcFlatNodeBank::MaxPreparedObjects;++i){auto object=prepare_object(bank,candidates[i].index);if(object){result->objects[candidates[i].index]=std::move(object);++made;}}
        if(!made)return {};++stats.prepared_banks;stats.prepared_objects+=made;return result;
    }catch(...){++stats.preparation_failures;return {};}
}
const PcFlatNodeObject* pc_flat_node_current(PcRenderContext& c,const PcModelBank& bank,u32 object,const PmtObject& record,u32 flags)noexcept{
    if(object<0x18u||(object-0x18u)%sizeof(PmtObject))return nullptr;
    const auto index=(object-0x18u)/sizeof(PmtObject);
    if(!bank.flat_nodes||index>=bank.flat_nodes->objects.size())return nullptr;
    const auto* owner=bank.flat_nodes->objects[index].get();if(!owner||!owner->source_valid)return nullptr;
    try{
        auto& s=c.matrices;
        if(!c.flat_nodes_serial||flags||!g_render_cpu_fast||g_node_matrix_reuse||g_node_cull_groups||render_worker_running()||pc_perf_enabled()||cpu_attribution::active()||runtime_attribution_enabled()||draw_census::active()||
           !gameplay_diag::surface_batch_diagnostics_allowed()||gameplay_diag::wireframe_all()||!(math_key()==owner->math)||
           s.depth<0||s.capacity<3||s.depth>s.capacity-3||s.current_offset<0||c.flag_depth_8999a0<0||c.flag_depth_8999a0>=64){++stats.context_fallbacks;return nullptr;}
        static constexpr driving::PcMatrix16 identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};if(std::memcmp(s.current().data(),identity.data(),64)){++stats.context_fallbacks;return nullptr;}
        s.storage.check(std::size_t(s.current_offset),192);
        for(float v:c.view.frustum_95bf40)if(!std::isfinite(v)){++stats.context_fallbacks;return nullptr;}
        driving::PcMatrix16 view{};std::memcpy(view.data(),c.view.view_95d860.data(),64);for(float v:view)if(!std::isfinite(v)){++stats.context_fallbacks;return nullptr;}
        for(const auto& plane:c.view.planes_95bf58)for(float v:plane)if(!std::isfinite(v)){++stats.context_fallbacks;return nullptr;}
        if(overlaps(bank.system.data(),bank.system.size(),s.storage.data(),s.storage.size())){++stats.context_fallbacks;return nullptr;}
        for(const auto* q:{&c.opaque,&c.alpha})if(overlaps(bank.system.data(),bank.system.size(),q->entries.data(),q->entries.size()*sizeof(q->entries[0]))||overlaps(bank.system.data(),bank.system.size(),q->matrices.data(),q->matrices.size()*64)){++stats.context_fallbacks;return nullptr;}
        if(!source_matches(*owner,bank,record)){owner->source_valid=false;++stats.source_fallbacks;return nullptr;}
        ++stats.accepted_objects;return owner;
    }catch(...){owner->source_valid=false;++stats.source_fallbacks;return nullptr;}
}
PcFlatNodeWalk::PcFlatNodeWalk(PcRenderContext& c):context(c){
#if defined(__aarch64__)
    memo=&context.view_scale_cache;
#endif
}
PcFlatNodeWalk::~PcFlatNodeWalk(){
    if(pending_scale&&memo){memo->get(pending_scale->data());if(scales)--scales;}
    stats.walked_nodes+=walked;stats.prepared_nodes+=worlds;stats.world_products_saved+=worlds;stats.world_centres_saved+=centres;
    stats.size_radii_saved+=radii;stats.view_scale_lookups_saved+=scales;
}
PcFlatNodeStats pc_flat_node_stats()noexcept{return stats;}
void pc_flat_node_report(std::FILE* file,bool enabled){
    if(!file)return;const auto s=pc_flat_node_stats();
    std::fprintf(file,"[flat nodes] enabled=%u preparations=%llu banks=%llu objects=%llu preparation_failures=%llu source_checks=%llu source_bytes=%llu accepted_objects=%llu walked_nodes=%llu prepared_nodes=%llu world_products_saved=%llu world_centres_saved=%llu size_radii_saved=%llu view_scale_lookups_saved=%llu context_fallbacks=%llu source_fallbacks=%llu\n",
        unsigned(enabled),(unsigned long long)s.preparations,(unsigned long long)s.prepared_banks,(unsigned long long)s.prepared_objects,(unsigned long long)s.preparation_failures,
        (unsigned long long)s.source_checks,(unsigned long long)s.source_bytes,(unsigned long long)s.accepted_objects,(unsigned long long)s.walked_nodes,(unsigned long long)s.prepared_nodes,
        (unsigned long long)s.world_products_saved,(unsigned long long)s.world_centres_saved,(unsigned long long)s.size_radii_saved,(unsigned long long)s.view_scale_lookups_saved,
        (unsigned long long)s.context_fallbacks,(unsigned long long)s.source_fallbacks);
}
}
