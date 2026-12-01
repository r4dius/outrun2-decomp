#include "platform/pc_flat_node_preparation.hpp"
#include "platform/pc_render_cpu_cache.hpp"
#include "platform/structural_cpu_trials.hpp"
#include "driving/pc_x87.hpp"
#include "system/perf.hpp"
#include "system/runtime_attribution.hpp"
#include <cstdio>
#include <cstring>
#include <cfenv>
#include <limits>
#include <stdexcept>
using namespace outrun;using namespace platform;using namespace platform::pmt_records;
namespace {
unsigned checks;
void check(bool v,const char* message){++checks;if(!v)throw std::runtime_error(message);}
struct Fixture {
    std::array<unsigned char,4096> source{};std::array<unsigned char,256> arena{};
    std::vector<std::vector<float>> bounds{{2.f,3.f}};
    PcModelBank bank{17,{source.data(),source.size()},1,&bounds};
    PmtObject object{};PcRenderQueue opaque,alpha;PcRenderView view{};
    driving::PcMatrixStack stack{{arena.data(),arena.size()},0,0,4};
    PcRenderContext context{opaque,alpha,view,stack,{}};
    std::unique_ptr<PcFlatNodeBank> owner;
    Fixture(){
        object.info=0x70;object.nodes=0x100;object.matrices=0x200;object.meshes=0x400;
        std::memcpy(source.data()+0x18,&object,sizeof object);
        bank.system.put32(object.info,object.nodes-object.info);bank.system.put32(object.info+4,object.nodes+2*sizeof(PmtNode)-object.info);bank.system.put32(object.info+8,object.meshes-object.info);
        PmtNode node{};node.flags=0x2a;node.centre[2]=-10;node.radius=1;node.child=-1;node.sibling=1;node.matrix=0;node.mesh[0]=0;
        std::memcpy(source.data()+object.nodes,&node,sizeof node);node.sibling=-1;node.matrix=1;std::memcpy(source.data()+object.nodes+sizeof node,&node,sizeof node);
        driving::pc_matrix_identity(stack);std::memcpy(source.data()+object.matrices,arena.data(),64);std::memcpy(source.data()+object.matrices+64,arena.data(),64);bank.system.putf(object.matrices+64+0x30,5.f);
        std::memcpy(view.view_95d860.data(),arena.data(),64);view.frustum_95bf40={-1,1,-1,1,1,1000};
        context.flat_nodes_serial=true;
    }
    void prepare(){owner=pc_prepare_flat_node_bank(bank);bank.flat_nodes=owner.get();check(owner&&owner->objects[0],"Synthetic bounded flat source admitted");}
    const PcFlatNodeObject* current(){return pc_flat_node_current(context,bank,0x18,pmt<PmtObject>(bank.system,0x18),0);}
};
}
int main(){try{
    driving::pc_d3dx_select_cpu_profile(driving::PcD3dxCpuProfile::ReferenceSse);g_render_cpu_fast=true;g_node_matrix_reuse=false;g_node_cull_groups=false;runtime_attribution_set(false);pc_perf_enabled().store(false);
    Fixture f;f.prepare();check(f.current()!=nullptr,"Current qualified source accepted");
    driving::PcMatrix16 local{},parent{};std::memcpy(local.data(),f.source.data()+f.object.matrices+64,64);std::memcpy(parent.data(),f.stack.current().data(),64);
    auto reference_world=driving::pc_d3dx_matrix_multiply(local,parent);
    const auto reference_centre=driving::pc_transform_point({reference_world.data(),64},{0.f,0.f,-10.f});
    const auto& prepared_centre=f.owner->objects[0]->prepared[1].world_centre;
    const std::array<float,3> expected{reference_centre.x,reference_centre.y,reference_centre.z},actual{prepared_centre.x,prepared_centre.y,prepared_centre.z};
    check(!std::memcmp(expected.data(),actual.data(),sizeof expected),"All original-profile world-centre bits prepared, including reciprocal rounding");
    const auto stats=pc_flat_node_stats();f.context.flat_nodes_serial=false;check(!f.current(),"Unknown serial source capability refused");f.context.flat_nodes_serial=true;
    check(pc_flat_node_stats().source_checks==stats.source_checks,"Context refusal does not scan source");
    f.stack.current().putf(0x30,1.f);check(!f.current(),"Nonidentity root refused");driving::pc_matrix_identity(f.stack);
    for(int capacity:{0,1,2}){f.stack.capacity=capacity;check(!f.current(),"Insufficient scratch/push room refused");}f.stack.capacity=4;
    f.stack.depth=std::numeric_limits<int>::max();check(!f.current(),"Huge depth refuses without signed overflow");f.stack.depth=0;
    for(auto at:{0x18u,f.object.info+4u,f.object.nodes+4u,f.object.nodes+16u,f.object.nodes+20u,f.object.nodes+24u,f.object.nodes+28u,f.object.nodes+32u,f.object.nodes+36u,f.object.nodes+40u,f.object.matrices+48u}){
        const auto old=f.bank.system.u32(at);f.bank.system.put32(at,old^1u);check(!f.current(),"Every consumed source family mutation refuses");
        const auto rejected=pc_flat_node_stats().source_checks;f.bank.system.put32(at,old);
        check(!f.current()&&pc_flat_node_stats().source_checks==rejected,"Revoked source remains original without repeated full scans");f.prepare();check(f.current()!=nullptr,"Fresh current-bank preparation recovers");
    }
    const auto old_bound=f.bounds[0][0];f.bounds[0][0]+=1;check(!f.current(),"Changed loaded view bound refuses");f.bounds[0][0]=old_bound;f.prepare();
    // Irrelevant colour/material contents are deliberately outside this read set.
    f.bank.system.put32(0x900,0x12345678);check(f.current()!=nullptr,"Unconsumed source bytes do not invalidate");
    {auto replacement=f.bank;check(!pc_flat_node_current(f.context,replacement,0x18,f.object,0),"Fresh bank identity cannot use an old owner's source");}f.prepare();
    {const auto old=f.bank.object_count;f.bank.object_count=PcFlatNodeBank::MaxObjects+1;check(!pc_prepare_flat_node_bank(f.bank),"Object budget is bounded before source walk");f.bank.object_count=old;}
    {const auto at=f.object.nodes+32u;const auto old=f.bank.system.u32(at);f.bank.system.put32(at,0);check(!pc_prepare_flat_node_bank(f.bank),"Child hierarchy is not admitted");f.bank.system.put32(at,old);}
    {const auto at=f.object.nodes+4u;const auto old=f.bank.system.u32(at);f.bank.system.put32(at,0x7fc00000u);check(!pc_prepare_flat_node_bank(f.bank),"Nonfinite centre cannot be prepared");f.bank.system.put32(at,old);}
    {const auto at=f.object.matrices;const auto old=f.bank.system.u32(at);f.bank.system.put32(at,0x7f800000u);check(!pc_prepare_flat_node_bank(f.bank),"Nonfinite world cannot be prepared");f.bank.system.put32(at,old);}
    {const auto old=std::fegetround();std::fesetround(FE_UPWARD);check(!f.current()&&!pc_prepare_flat_node_bank(f.bank),"Changed hardware rounding stays ordinary");std::fesetround(old);}
    // Exercise the actual memo-tail destructor for every mixture of cached and
    // ordinary inputs, every prefix, and a successor with different orientation.
    std::array<driving::PcMatrix16,5> matrices{};
    for(unsigned n=0;n<matrices.size();++n){matrices[n]={1,0,0,0,0,1,0,0,0,0,1,0,float(n),0,0,1};matrices[n][0]=float(n+1);}
    for(unsigned mask=0;mask<32;++mask)for(unsigned prefix=0;prefix<=matrices.size();++prefix){
        alignas(PcViewScaleCache) unsigned char ref_bytes[sizeof(PcViewScaleCache)]{},candidate_bytes[sizeof(PcViewScaleCache)]{};
        auto& reference=*new(ref_bytes)PcViewScaleCache;auto& candidate=*new(candidate_bytes)PcViewScaleCache;
        reference.get(matrices[4].data());candidate.get(matrices[4].data());
        {PcFlatNodeWalk scope(f.context);scope.memo=&candidate;
            for(unsigned n=0;n<prefix;++n){const auto value=reference.get(matrices[n].data());
                if(mask&(1u<<n)){scope.pending_scale=&matrices[n];++scope.scales;check(value==pc_view_radius_scale(matrices[n].data()),"Cached scale has original value");}
                else{scope.pending_scale=nullptr;check(candidate.get(matrices[n].data())==value,"Ordinary scale event retained");}
            }
        }
        check(!std::memcmp(ref_bytes,candidate_bytes,sizeof ref_bytes),"Full memo state exact at normal or exceptional prefix exit");
        check(reference.get(matrices[0].data())==candidate.get(matrices[0].data()),"Successor memo call unchanged");
    }
    std::unique_ptr<PcFlatNodeBank> surviving;
    {Fixture gone;gone.prepare();surviving=std::move(gone.owner);gone.bank.flat_nodes=nullptr;}
    surviving.reset();check(true,"CPU owner destruction needs no live bank or device");
    std::printf("Flat node preparation: %u checks\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Flat node preparation: %s\n",e.what());return 1;}}
