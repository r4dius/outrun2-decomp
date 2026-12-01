// The enhanced visibility path must submit the same mesh, sort depth and
// world matrix as 404B00, including nodes which retain size-based LODs; with
// disable_stage_culling, nodes outside the view are still dropped.
#include "platform/pc_render_queue.hpp"
#include "platform/pc_render_cpu_cache.hpp"
#include "platform/pc_pmt_records.hpp"
#include "platform/structural_cpu_trials.hpp"
#include "enhancements/tweaks.hpp"
#include "driving/pc_x87.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
using namespace outrun;
namespace {
unsigned checks;
void check(bool yes,const char* what){++checks;if(!yes){std::fprintf(stderr,"render visibility: %s\n",what);std::exit(1);}}
using namespace platform::pmt_records;
void run(bool force,unsigned flags,int mesh,float x,float y,float z,float radius,float scale,int capacity,int depth=0){
    std::array<std::uint8_t,0x180> data{};
    PmtObject ob{};ob.nodes=0x80;ob.meshes=0xc0;
    std::memcpy(data.data()+0x18,&ob,sizeof ob);
    PmtNode node{};node.flags=flags;node.centre[0]=x;node.centre[1]=y;node.centre[2]=z;node.radius=radius;
    node.matrix=node.child=node.sibling=-1;node.lod_bias=-3;
    for(unsigned k=0;k<4;++k)node.mesh[k]=mesh<0?-1:mesh+int(k);
    std::memcpy(data.data()+ob.nodes,&node,sizeof node);
    platform::PcModelBank bank{1,{data.data(),data.size()},1};
    std::array<std::uint8_t,256> arena{};
    driving::PcMatrixStack matrix{{arena.data(),arena.size()},depth?64:0,depth,capacity};driving::pc_matrix_identity(matrix);
    matrix.current().putf(0,scale);matrix.current().putf(0x30,2);matrix.current().putf(0x34,-3);
    platform::PcRenderView view{};
    const float eye[]{1,0,0,0,0,1,0,0,0,0,1,0,-10,5,0,1};std::memcpy(view.view_95d860.data(),eye,64);
    view.frustum_95bf40={-1,1,-1,1,1,200};
    view.planes_95bf58={{{1,0,1,0},{-1,0,1,0},{0,1,1,0},{0,-1,1,0}}};
    platform::PcRenderQueue opaque,alpha;platform::render_queues_reset_405160(opaque,alpha);
    platform::PcRenderContext ctx{opaque,alpha,view,matrix,[&](unsigned id){return id==1?&bank:nullptr;}};
    ctx.lod_threshold_8999b8=10;
    // Independent original path: 404B00 still exposes full visibility/LOD.
    auto expected_arena=arena;auto expected_matrix=matrix;expected_matrix.storage={expected_arena.data(),expected_arena.size()};
    auto original=ctx;
    driving::CourseProbe centre{};std::int32_t lod=0;
    platform::g_render_cpu_fast=false;
    const bool visible=platform::render_node_visible_404b00(original,{data.data()+ob.nodes,sizeof node},centre,lod);
    platform::g_render_cpu_fast=true;
    const auto reference_matrix=matrix;const auto reference_arena=arena;
    // Re-establish the input after the reference's scratch view write.
    arena=expected_arena;matrix=expected_matrix;matrix.storage={arena.data(),arena.size()};
    enhancements::set_tweak(enhancements::Tweak::DisableStageCulling,force);
    platform::render_object_405360(ctx,0x10000,0,{nullptr,0},0,-1,0);
    // With forced visibility and room on the stack, the view test (the node's radius times the largest
    // row of the matrix, rows orthogonal here) drops a node behind the eye or past a side plane.
    bool outside=false;
    if(force&&depth+1<capacity){
        const double rv=double(radius*std::max(std::fabs(scale),1.f)*1.0001f),x=centre.x,y=centre.y,z=centre.z;
        outside=z-rv>0.0||z-x>rv||z+x>rv||y+z>rv||z-y>rv;
    }
    const bool submitted=(visible||force)&&!outside&&node.mesh[lod]>=0;
    check(alpha.count==unsigned(submitted),"same visibility/empty mesh result");
    if(submitted){
        check(alpha.entries[0][7]==ob.meshes+unsigned(node.mesh[lod])*8,"same LOD mesh");
        std::uint32_t depth;std::memcpy(&depth,&centre.z,4);
        check(alpha.entries[0][0]==depth,"bit-identical alpha sort depth");
        check(alpha.entries[0][2]==1,"one world matrix");
        check(std::memcmp(alpha.matrices[alpha.entries[0][1]].data(),reference_arena.data()+reference_matrix.current_offset,64)==0,"world matrix unchanged");
    }
    check(matrix.depth==reference_matrix.depth&&matrix.current_offset==reference_matrix.current_offset,"same PC stack result, including overflow");
    check(arena==reference_arena,"same complete matrix arena, including the view scratch slot");
}
void section_list_stops_before_matrices(bool arcade){
    std::array<std::uint8_t,0x280> data{};
    PmtObject object{};object.info=0x60;object.nodes=0x100;object.meshes=0x1a8;
    std::memcpy(data.data()+0x18,&object,sizeof object);
    platform::PcModelBank bank{0x15,{data.data(),data.size()},1};
    const u32 base=arcade?0u:object.info;
    bank.system.put32(object.info,object.nodes-base);
    bank.system.put32(object.info+4,object.nodes+sizeof(PmtNode)-base);
    bank.system.put32(object.info+8,object.meshes-base);
    PmtNode node{};node.centre[2]=-20.f;node.radius=4.f;
    node.matrix=node.child=node.sibling=-1;node.mesh[0]=0;
    std::memcpy(data.data()+object.nodes,&node,sizeof node);
    // Model the matrix payload being readable and node-shaped. Only node 0
    // is authored; the other section index must never submit a mesh.
    std::memcpy(data.data()+object.nodes+sizeof node,&node,sizeof node);
    std::array<std::uint8_t,256> arena{};
    driving::PcMatrixStack matrix{{arena.data(),arena.size()},0,0,4};driving::pc_matrix_identity(matrix);
    platform::PcRenderView view{};std::memcpy(view.view_95d860.data(),arena.data(),64);
    view.frustum_95bf40={-1,1,-1,1,1,200};
    platform::PcRenderQueue opaque,alpha;platform::render_queues_reset_405160(opaque,alpha);
    platform::PcRenderContext ctx{opaque,alpha,view,matrix,[&](unsigned id){return id==0x15?&bank:nullptr;}};
    enhancements::set_tweak(enhancements::Tweak::DisableStageCulling,true);
    std::uint16_t nodes[]{0,1,0xffff};
    const auto original=data;
    platform::render_object_405360(ctx,0x150000,0,{nodes,sizeof nodes},0,-1,0);
    check(alpha.count==1&&alpha.entries[0][6]==object.nodes,"section draws only authored nodes");
    check(data==original,"section walk does not modify the model bank");
}
void node_matrix_roundtrip(){
    std::array<std::uint8_t,1024> data{},arena{};
    PmtObject object{};object.nodes=0x100;object.meshes=0x180;object.matrices=0x200;
    std::memcpy(data.data()+0x18,&object,sizeof object);
    PmtNode node{};node.flags=3;node.radius=4;node.matrix=0;node.child=1;node.sibling=-1;node.mesh[0]=0;
    std::memcpy(data.data()+object.nodes,&node,sizeof node);
    node.matrix=1;node.child=-1;std::memcpy(data.data()+object.nodes+sizeof node,&node,sizeof node);
    driving::PcMatrix16 local{1.1f,.01f,0,0,0,1,0,0,0,0,1,0,2,3,-50,1};
    std::memcpy(data.data()+object.matrices,local.data(),64);local[12]=-4;local[14]=3;
    std::memcpy(data.data()+object.matrices+64,local.data(),64);
    platform::PcModelBank bank{1,{data.data(),data.size()},1};
    driving::PcMatrixStack stack{{arena.data(),arena.size()},0,0,8};driving::pc_matrix_identity(stack);
    const auto initial=arena;platform::PcRenderView view{};std::memcpy(view.view_95d860.data(),initial.data(),64);
    view.frustum_95bf40={-1,1,-1,1,1,200};view.planes_95bf58={{{1,0,1,0},{-1,0,1,0},{0,1,1,0},{0,-1,1,0}}};
    platform::PcRenderQueue opaque,alpha;platform::render_queues_reset_405160(opaque,alpha);
    platform::PcRenderContext context{opaque,alpha,view,stack,[&](unsigned id){return id==1?&bank:nullptr;}};
    const bool saved=platform::g_node_matrix_reuse;enhancements::set_tweak(enhancements::Tweak::DisableStageCulling,true);
    for(unsigned mutation=0;mutation<3;++mutation){
        if(mutation==1)bank.system.putf(object.matrices+12*4,13.f);
        std::vector<std::array<std::uint32_t,15>> entries;
        std::vector<std::array<std::uint8_t,64>> matrices;decltype(arena) reference{};
        for(unsigned pass=0;pass<3;++pass){
            platform::g_node_matrix_reuse=pass!=0;arena=initial;
            if(mutation==2)stack.current().putf(0x30,7.f);
            platform::render_queues_reset_405160(opaque,alpha);
            platform::render_object_405360(context,0x10000,0,{nullptr,0},0,-1,0);
            check(alpha.count==2,"node hierarchy queues both meshes");
            if(pass==0){entries=alpha.entries;matrices=alpha.matrices;reference=arena;}
            else check(entries==alpha.entries&&matrices==alpha.matrices&&reference==arena,
                       "node reuse preserves queue, full matrix arena and scratch after mutable inputs");
            check(stack.depth==0&&stack.current_offset==0,"node reuse restores the matrix stack");
        }
    }
    check(context.node_matrix_cache.hits>0,"node hierarchy uses repeated matrix products");
    platform::g_node_matrix_reuse=saved;
}
void meshless_hierarchy_roundtrip(){
    std::array<std::uint8_t,1024> data{},initial{};
    PmtObject object{};object.nodes=0x100;object.meshes=0x200;object.matrices=0x300;
    std::memcpy(data.data()+0x18,&object,sizeof object);
    PmtNode parent{};parent.flags=0x50;parent.matrix=0;parent.child=1;parent.sibling=-1;
    for(auto& mesh:parent.mesh)mesh=-1;
    std::memcpy(data.data()+object.nodes,&parent,sizeof parent);
    PmtNode child{};child.flags=3;child.matrix=1;child.child=child.sibling=-1;child.radius=4;
    for(auto& mesh:child.mesh)mesh=0;
    std::memcpy(data.data()+object.nodes+sizeof parent,&child,sizeof child);
    const driving::PcMatrix16 a{1,0,0,0,0,1,0,0,0,0,1,0,2,3,-40,1},b{1,0,0,0,0,1,0,0,0,0,1,0,-4,2,3,1};
    std::memcpy(data.data()+object.matrices,a.data(),64);std::memcpy(data.data()+object.matrices+64,b.data(),64);
    platform::PcModelBank bank{1,{data.data(),data.size()},1};
    driving::PcMatrixStack initial_stack{{initial.data(),initial.size()},0,0,8};driving::pc_matrix_identity(initial_stack);
    platform::PcRenderView view{};std::memcpy(view.view_95d860.data(),initial.data(),64);
    view.frustum_95bf40={-1,1,-1,1,1,200};view.planes_95bf58={{{1,0,1,0},{-1,0,1,0},{0,1,1,0},{0,-1,1,0}}};
    for(bool force:{false,true}){
        std::vector<std::array<std::uint32_t,15>> expected_entries;
        std::vector<std::array<std::uint8_t,64>> expected_matrices;
        auto expected_arena=initial;std::array<u32,64> expected_flags{};
        for(bool fast:{false,true}){
            auto arena=initial;auto stack=initial_stack;stack.storage={arena.data(),arena.size()};
            platform::PcRenderQueue opaque,alpha;platform::render_queues_reset_405160(opaque,alpha);
            platform::PcRenderContext context{opaque,alpha,view,stack,[&](unsigned id){return id==1?&bank:nullptr;}};
            context.lod_threshold_8999b8=12;platform::g_render_cpu_fast=fast;
            enhancements::set_tweak(enhancements::Tweak::DisableStageCulling,force);
            platform::render_object_405360(context,0x10000,0,{nullptr,0},0,-1,0);
            if(!fast){expected_entries=alpha.entries;expected_matrices=alpha.matrices;expected_arena=arena;expected_flags=context.flag_stack_899560;}
            else check(alpha.entries==expected_entries&&alpha.matrices==expected_matrices&&arena==expected_arena&&context.flag_stack_899560==expected_flags,
                       "meshless parent skips only unused visibility arithmetic");
            check(alpha.count==1&&context.flag_depth_8999a0==0&&context.lod_threshold_8999b8==12&&stack.depth==0&&stack.current_offset==0,
                  "meshless hierarchy retains child, LOD threshold and stack side effects");
        }
    }
    platform::g_render_cpu_fast=true;
}
void coarse_groups_roundtrip(){
    std::array<std::uint8_t,0x1000> data{},initial{};
    PmtObject object{};object.nodes=0x100;object.meshes=0x700;object.matrices=0x800;
    std::memcpy(data.data()+0x18,&object,sizeof object);
    constexpr unsigned Nodes=19;
    for(unsigned index=0;index<Nodes;++index){
        PmtNode node{};node.flags=3;node.matrix=node.child=-1;node.sibling=index+1<Nodes?int(index+1):-1;node.radius=3;
        node.centre[0]=index>0&&index<17?1000.f:0.f;node.centre[2]=-40;
        for(auto& mesh:node.mesh)mesh=0;
        if(index==0){node.matrix=0;for(auto& mesh:node.mesh)mesh=-1;}
        std::memcpy(data.data()+object.nodes+index*sizeof node,&node,sizeof node);
    }
    const driving::PcMatrix16 identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};std::memcpy(data.data()+object.matrices,identity.data(),64);
    driving::PcMatrixStack initial_stack{{initial.data(),initial.size()},0,0,8};driving::pc_matrix_identity(initial_stack);
    const auto source=data;
    for(unsigned mutation=0;mutation<8;++mutation)for(unsigned capacity:{0u,1u,2u,64u})for(unsigned palette_count:{1u,3u}){
        data=source;std::vector<std::vector<float>> prepared_bounds(1,std::vector<float>(Nodes,0.f));
        auto node_at=[&](unsigned index){return object.nodes+index*sizeof(PmtNode);};
        driving::Bytes bytes(data.data(),data.size());
        platform::PcRenderView view{};std::memcpy(view.view_95d860.data(),identity.data(),64);
        view.frustum_95bf40={-1,1,-1,1,1,200};view.planes_95bf58={{{1,0,1,0},{-1,0,1,0},{0,1,1,0},{0,-1,1,0}}};
        if(mutation==1)bytes.putf(node_at(7)+4,0.f);
        if(mutation==2)bytes.puti(node_at(7)+0x1c,0);
        if(mutation==3)bytes.put32(node_at(7),0x13u);
        if(mutation==4){const float projective=.001f;std::memcpy(view.view_95d860.data()+12,&projective,4);}
        if(mutation==5)bytes.puti(node_at(7)+0x20,18);
        if(mutation==6)prepared_bounds[0][7]=2000.f;
        if(mutation==7)bytes.put32(node_at(7),0x43u);
        platform::PcModelBank bank{1,{data.data(),data.size()},1,&prepared_bounds};
        std::vector<std::array<std::uint32_t,15>> expected_entries;
        std::vector<std::array<std::uint8_t,64>> expected_matrices;
        auto expected_arena=initial;std::array<u32,64> expected_flags{};
        unsigned expected_count=0,expected_matrix_count=0,expected_nodes=0,expected_queued=0;
        for(bool groups:{false,true}){
            auto arena=initial;auto stack=initial_stack;stack.storage={arena.data(),arena.size()};
            platform::PcRenderQueue opaque,alpha;platform::render_queues_reset_405160(opaque,alpha);
            alpha.capacity=capacity;alpha.matrix_capacity=std::max(capacity,palette_count+1u);
            platform::PcRenderContext context{opaque,alpha,view,stack,[&](unsigned id){return id==1?&bank:nullptr;}};
            context.lod_threshold_8999b8=12;platform::g_render_cpu_fast=true;platform::g_node_cull_groups=groups;
            platform::g_node_cull_groups_tested=platform::g_node_cull_groups_rejected=platform::g_node_cull_groups_nodes_saved=platform::g_node_cull_groups_nodes_read=0;
            enhancements::set_tweak(enhancements::Tweak::DisableStageCulling,true);
            unsigned discarded_nodes,discarded_queued;platform::render_queue_stats_take(discarded_nodes,discarded_queued);
            if(palette_count==1)platform::render_object_405360(context,0x10000,0,{nullptr,0},0,-1,0);
            else{
                std::array<float,48> palette{};for(unsigned i=0;i<3;++i){std::copy(identity.begin(),identity.end(),palette.begin()+i*16);palette[i*16+12]=float(i*2);}
                platform::render_object_palette_405580(context,0x10000,0,0,-1,reinterpret_cast<const std::uint8_t*>(palette.data()),3);
            }
            unsigned nodes,queued;platform::render_queue_stats_take(nodes,queued);
            if(!groups){expected_entries=alpha.entries;expected_matrices=alpha.matrices;expected_arena=arena;expected_flags=context.flag_stack_899560;
                expected_count=alpha.count;expected_matrix_count=alpha.matrix_count;expected_nodes=nodes;expected_queued=queued;}
            else{
                check(alpha.entries==expected_entries&&alpha.matrices==expected_matrices&&arena==expected_arena&&context.flag_stack_899560==expected_flags,
                      "coarse rejection preserves full queue, pool, arena and flag stack after mutable source changes");
                check(alpha.count==expected_count&&alpha.matrix_count==expected_matrix_count&&nodes==expected_nodes&&queued==expected_queued,
                      "coarse rejection preserves capacity, palette and visibility counters");
                if(!mutation)check(platform::g_node_cull_groups_nodes_saved>=16,"coarse path does not eliminate the known rejected cluster");
                if(mutation==4)check(platform::g_node_cull_groups_nodes_saved==0,"projective view did not fall back");
                if(mutation==1||mutation==4)check(platform::g_node_cull_groups_tested<=2&&platform::g_node_cull_groups_nodes_read<=Nodes+2,
                    "visible/unsupported spans repeat overlapping group probes");
            }
            check(context.flag_depth_8999a0==0&&context.lod_threshold_8999b8==12&&stack.depth==0&&stack.current_offset==0,
                  "coarse rejection restores hierarchy and matrix state");
        }
    }
    platform::g_node_cull_groups=false;
}
void coarse_selected_roots_roundtrip(){
    std::array<std::uint8_t,0x1000> data{},initial{};
    PmtObject object{};object.info=0x80;object.nodes=0x100;object.meshes=0x700;object.matrices=0x800;
    std::memcpy(data.data()+0x18,&object,sizeof object);driving::Bytes bytes(data.data(),data.size());
    constexpr unsigned Nodes=19;
    bytes.put32(object.info,object.nodes);bytes.put32(object.info+4,object.nodes+Nodes*sizeof(PmtNode));bytes.put32(object.info+8,object.meshes);
    for(unsigned index=0;index<Nodes;++index){
        PmtNode node{};node.flags=3;node.matrix=node.child=-1;node.sibling=index+1<Nodes?int(index+1):-1;node.radius=3;
        node.centre[0]=index>0&&index<17?1000.f:0.f;node.centre[2]=-40;
        for(auto& mesh:node.mesh)mesh=0;
        if(index==0){node.matrix=0;for(auto& mesh:node.mesh)mesh=-1;}
        std::memcpy(data.data()+object.nodes+index*sizeof node,&node,sizeof node);
    }
    const driving::PcMatrix16 identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};std::memcpy(data.data()+object.matrices,identity.data(),64);
    driving::PcMatrixStack initial_stack{{initial.data(),initial.size()},0,0,8};driving::pc_matrix_identity(initial_stack);const auto source=data;
    for(unsigned mutation=0;mutation<10;++mutation)for(unsigned capacity:{0u,1u,2u,64u})for(bool duplicate:{false,true}){
        data=source;std::vector<std::vector<float>> prepared_bounds(1,std::vector<float>(Nodes,0.f));
        std::vector<std::uint16_t> selected{0,16,1,15,2,14,3,13,4,12,5,11,6,10,7,9,8,17,18,0xffff};
        if(duplicate)selected.insert(selected.begin()+3,1);
        auto node_at=[&](unsigned index){return object.nodes+index*sizeof(PmtNode);};
        platform::PcRenderView view{};std::memcpy(view.view_95d860.data(),identity.data(),64);
        view.frustum_95bf40={-1,1,-1,1,1,200};view.planes_95bf58={{{1,0,1,0},{-1,0,1,0},{0,1,1,0},{0,-1,1,0}}};
        if(mutation==1)bytes.putf(node_at(7)+4,0.f);
        if(mutation==2)bytes.puti(node_at(7)+0x1c,0);
        if(mutation==3)bytes.puti(node_at(7)+0x20,18);
        if(mutation==4)prepared_bounds[0][7]=2000.f;
        if(mutation==5){const float projective=.001f;std::memcpy(view.view_95d860.data()+12,&projective,4);}
        if(mutation==6)bytes.put32(node_at(7),0x43u);
        if(mutation==7)selected.insert(selected.begin()+8,0xfffeu);
        if(mutation==8)for(unsigned i=1;i<17;++i)bytes.puti(node_at(i)+0x24,-1);
        if(mutation==9)for(unsigned i=1;i<Nodes;++i)bytes.puti(node_at(i)+0x1c,0);
        platform::PcModelBank bank{1,{data.data(),data.size()},1,&prepared_bounds};const auto original_data=data;
        std::vector<std::array<std::uint32_t,15>> expected_entries;std::vector<std::array<std::uint8_t,64>> expected_matrices;
        auto expected_arena=initial;std::array<u32,64> expected_flags{};unsigned expected_count=0,expected_matrix_count=0,expected_nodes=0,expected_queued=0;
        for(bool groups:{false,true}){
            auto arena=initial;auto stack=initial_stack;stack.storage={arena.data(),arena.size()};
            platform::PcRenderQueue opaque,alpha;platform::render_queues_reset_405160(opaque,alpha);alpha.capacity=capacity;alpha.matrix_capacity=std::max(capacity,2u);
            platform::PcRenderContext context{opaque,alpha,view,stack,[&](unsigned id){return id==1?&bank:nullptr;}};
            context.lod_threshold_8999b8=12;platform::g_render_cpu_fast=true;platform::g_node_cull_groups=groups;
            platform::g_node_cull_groups_tested=platform::g_node_cull_groups_rejected=platform::g_node_cull_groups_nodes_saved=platform::g_node_cull_groups_nodes_read=0;
            enhancements::set_tweak(enhancements::Tweak::DisableStageCulling,true);
            unsigned discarded_nodes,discarded_queued;platform::render_queue_stats_take(discarded_nodes,discarded_queued);
            platform::render_object_405360(context,0x10000,0,{selected.data(),selected.size()*2u},0,-1,0);
            unsigned nodes,queued;platform::render_queue_stats_take(nodes,queued);
            if(!groups){expected_entries=alpha.entries;expected_matrices=alpha.matrices;expected_arena=arena;expected_flags=context.flag_stack_899560;
                expected_count=alpha.count;expected_matrix_count=alpha.matrix_count;expected_nodes=nodes;expected_queued=queued;}
            else{
                check(alpha.entries==expected_entries&&alpha.matrices==expected_matrices&&arena==expected_arena&&context.flag_stack_899560==expected_flags,
                      "selected-root group preserves complete ordered queue, pool, scratch and flag stack");
                check(alpha.count==expected_count&&alpha.matrix_count==expected_matrix_count&&nodes==expected_nodes&&queued==expected_queued&&data==original_data,
                      "selected-root group preserves capacities, duplicate roots, child traversal, source and counters");
                if(!mutation)check(platform::g_node_cull_groups_nodes_saved>=16,"selected-root cluster performs no real rejection");
                if(mutation==9)check(platform::g_node_cull_groups_nodes_read==0,"unsupported selected roots are needlessly gathered");
            }
            check(context.flag_depth_8999a0==0&&context.lod_threshold_8999b8==12&&stack.depth==0&&stack.current_offset==0,
                  "selected-root group restores matrix/hierarchy state");
        }
    }
    platform::g_node_cull_groups=false;
}
}
int main(){
#if !OR2_ENHANCEMENTS
    std::puts("render visibility: enhancements disabled");return 0;
#endif
    const bool saved=enhancements::tweak_on(enhancements::Tweak::DisableStageCulling);
    const auto precision=driving::x87_precision();
    for(auto p:{driving::X87Precision::Single24,driving::X87Precision::Double53,driving::X87Precision::Extended64}){
        driving::x87_precision()=p;
        for(bool force:{false,true})for(unsigned flags:{1u,3u,0x11u,0x53u})for(int mesh:{-1,0})
        for(float z:{-500.f,-50.f,-1.f,0.f,50.f})for(float scale:{1.f,2.5f})
            run(force,flags,mesh,15,-2,z,3,scale,4);
        for(float weird:{-0.f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()}){
            run(true,3,0,weird,0,-20,2,1,4);run(true,3,0,2,0,-20,weird,1,4);
        }
        run(true,3,0,2,1,-20,3,1,4,3);
        run(true,0x13,0,2,1,-20,3,1,4,3);
        run(true,3,-1,2,1,-20,3,1,4,3);
    }
    section_list_stops_before_matrices(false);section_list_stops_before_matrices(true);
    node_matrix_roundtrip();
    meshless_hierarchy_roundtrip();
    coarse_groups_roundtrip();
    coarse_selected_roots_roundtrip();
    driving::x87_precision()=precision;enhancements::set_tweak(enhancements::Tweak::DisableStageCulling,saved);
    std::printf("render visibility: %u checks passed\n",checks);
}
