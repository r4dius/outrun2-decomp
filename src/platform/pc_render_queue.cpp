#include "platform/pc_flat_node_preparation.hpp"
#include "platform/gameplay_diagnostics.hpp"
#include "enhancements/fsr_motion.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/draw_distance.hpp"
#include "platform/pc_render_queue.hpp"
#include "platform/pc_render_cpu_cache.hpp"
#include "platform/structural_cpu_trials.hpp"
#include "platform/pc_node_cull_group.hpp"
#include "driving/pc_x87.hpp"
#include "system/perf.hpp"
#if OR2_GAMEPLAY_DIAGNOSTICS
#include "system/cpu_attribution.hpp"
#include <optional>
#endif
#include "platform/pc_pmt_records.hpp"
#include "platform/render_worker.hpp"
#include "system/dev_hooks.hpp"
#include "system/fault_log.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
#include "platform/pc_identity_world_visibility.hpp"
#include "platform/pc_scenery_occlusion.hpp"
#include "platform/pc_d3d9.hpp"
#include <array>
#include <unordered_map>
#if OR2_GAMEPLAY_DIAGNOSTICS
#include <cfenv>
#if defined(__x86_64__) || defined(_M_X64)
#include <xmmintrin.h>
#endif
#endif
namespace outrun::platform {

#if OR2_GAMEPLAY_DIAGNOSTICS
struct PcConnectorCullGroups {
    struct Group {
        PcNodeCullBox centres;
        float radius{};
        std::int32_t next{-1};
        unsigned count{};
    };
    std::array<std::vector<Group>,4> objects;
};
#endif

namespace {
using driving::Bytes;
using driving::CourseProbe;
using driving::PcMatrixStack;
using namespace pmt_records;
// x87 register value: every arithmetic step rounds to the precision control
// (24-bit after the Direct3D device is created without FPU_PRESERVE).
// The renderer's arithmetic: X87Render (driving/pc_x87.hpp; X87 unless OR2_X87_CHEAP_RENDER, the Vita).
using X=driving::X87Render;
constexpr u32 Invalid=0xffffffffu;
#if OR2_GAMEPLAY_DIAGNOSTICS
struct ObjectCpuContext {
    std::optional<cpu_attribution::ContextScope> scope;
    explicit ObjectCpuContext(u32 handle){
        if(!cpu_attribution::active())return;
        auto context=cpu_attribution::current_context();
        context.bank=handle==Invalid?cpu_attribution::Unknown:handle>>16;
        context.object=handle==Invalid?cpu_attribution::Unknown:handle&0xffffu;
        context.node=context.mesh=context.material=context.pass=cpu_attribution::Unknown;
        scope.emplace(context);
    }
};
struct NodeCpuContext {
    std::optional<cpu_attribution::ContextScope> scope;
    explicit NodeCpuContext(std::int32_t index){
        if(!cpu_attribution::active())return;
        auto context=cpu_attribution::current_context();
        context.node=index<0?cpu_attribution::Unknown:u32(index);
        context.mesh=context.material=context.pass=cpu_attribution::Unknown;
        scope.emplace(context);
    }
};
#endif
// Port (DRAW DISTANCE High / Max, disable_stage_culling): the far plane and the size cutoff stay off,
// but a node outside the view (behind the eye or past one of the four side planes, tested with the
// node's true bounds: view_radius) is still dropped, so the scenery on screen is that of no culling.
// Development A/B: OR2_STAGE_CULL=off draws every node as before (no view test).
bool stage_view_cull(){
    if constexpr(ReleaseBuild)return true;
    static const bool on=[]{const char* e=std::getenv("OR2_STAGE_CULL");return !(e&&std::strcmp(e,"off")==0);}();
    return on;
}
// The view test of node_visible: r, the radius it tests (in), then the test the node failed (0: none;
// 1 behind the eye, 2..5 the side planes 1, 0, 2, 3).
struct ViewCull {
    float r{};
    int failed{};
#if OR2_GAMEPLAY_DIAGNOSTICS
    const CourseProbe* world_centre{};
#endif
};
bool selectable_node_mesh(const PmtNode& node){
    return node.mesh[0]>=0||((node.flags&0x10u)&&(node.mesh[1]>=0||node.mesh[2]>=0||node.mesh[3]>=0));
}
// The view test's radius of a node: its farthest vertex (PcPmtResources::node_bounds) or its own
// radius, whichever is larger, times the largest scale of the current matrix (the longest row when
// the rows are orthogonal, else the Frobenius norm, which bounds every direction).
float scale_view_radius(PcRenderContext& c,float bound){
    const auto m=c.matrices.current();
#if defined(__aarch64__)
    const float scale=c.view_scale_cache.get(m.data());
#else
    // The cache does not beat native x86 arithmetic in the kernel comparison.
    std::array<float,16> matrix;std::memcpy(matrix.data(),m.data(),sizeof matrix);
    const float scale=pc_view_radius_scale(matrix.data());
#endif
    return bound*scale*1.0001f;   // and float rounding
}
float geometry_radius(const PcModelBank& bank,u32 object,std::int32_t index,float fallback){
    const u32 i=(object-0x18u)/0x3cu;
    if(!bank.node_bounds||i>=bank.node_bounds->size())return fallback;
    const auto& bounds=(*bank.node_bounds)[i];
    return u32(index)<bounds.size()?bounds[std::size_t(index)]:fallback;
}
float view_radius(PcRenderContext& c,const PcModelBank& bank,u32 object,std::int32_t index,const PmtNode& node){
    return scale_view_radius(c,std::max(node.radius,geometry_radius(bank,object,index,node.radius)));
}
// Development counters for render_queue_stats_take (frame log): nodes walked, entries queued.
std::atomic<u32> g_stat_nodes{0},g_stat_queued{0};
// Debug all-resident views can exceed the normal visibility queue. Grow only
// in that mode and retain the allocation, restoring normal logical limits when
// returning to ordinary rendering. Snapshots already submitted to the worker
// finish before storage can move. Exhaustion stays visible in the full counter.
void diagnostic_queue_space(PcRenderQueue& q,std::uint32_t entries,std::uint32_t matrices){
    if constexpr(!gameplay_diag::Built)return;
    if(!gameplay_diag::wireframe_all()){
        if(q.diagnostic_base_capacity){q.capacity=q.diagnostic_base_capacity;q.matrix_capacity=q.diagnostic_base_matrix_capacity;
            q.diagnostic_base_capacity=q.diagnostic_base_matrix_capacity=0;}
        return;
    }
    if(!q.diagnostic_base_capacity){q.diagnostic_base_capacity=q.capacity;q.diagnostic_base_matrix_capacity=q.matrix_capacity;}
    constexpr std::uint32_t Maximum=262144;
    const auto required=std::max(entries,matrices);
    auto capacity=std::max(q.capacity,q.matrix_capacity);
    if(required<=capacity||required>Maximum)return;
    capacity=std::max(1u,capacity);
    while(capacity<required)capacity=std::min(Maximum,capacity*2u);
    render_worker_fence();
    q.entries.resize(capacity);q.matrices.resize(capacity);q.sort_order.reserve(capacity);q.sort_keys.reserve(capacity);
    q.capacity=q.matrix_capacity=capacity;
}
// The 0x48-byte draw descriptor 405360 builds on its stack: the queue entry
// words, then the walk's own state.
struct Descriptor : DrawEntry {
    u32 alpha_queue;     // +3C 0 opaque queue, 1 alpha queue
    u32 matrix_dirty;    // +40 the current matrix is not in the pool yet (404A80)
    u32 unknown44;
};
static_assert(sizeof(Descriptor)==0x48);
#if OR2_GAMEPLAY_DIAGNOSTICS
struct ConnectorPreparedNode {
    CourseProbe world_centre{};
    float radius{};
    bool ready{};
};
struct ConnectorPreparedObject {
    const std::uint8_t* bank_identity{};
    u32 node_offset{},matrix_offset{};
    int depth{},capacity{};
    unsigned profile{},precision{};
    std::uint64_t fp_control{};
    std::array<std::uint8_t,64> placement{};
    std::vector<std::uint8_t> nodes,matrices;
    std::vector<float> bounds;
    std::vector<ConnectorPreparedNode> prepared;
};
std::uint64_t connector_fp_control(){
#if defined(__aarch64__)
    std::uint64_t value;
    __asm__ volatile("mrs %0, fpcr":"=r"(value));
    return value;
#elif defined(__x86_64__) || defined(_M_X64)
    return _mm_getcsr()&0xe040u;
#else
    return 0;
#endif
}
ConnectorPreparedObject* prepare_connector_object(PcRenderContext& c,const PcModelBank& bank,
        const PmtObject& obj,const Descriptor& d,Bytes node_list){
    if(!c.connector_geometry_bounds||!OR2_ENV_ON("OR2_COURSE_CONNECTOR_PREPARED_BOUNDS")||
       !g_render_cpu_fast||g_flat_node_preparation||g_identity_world_centres||node_list.size()||
       d.flags||!bank.node_bounds||std::fegetround()!=FE_TONEAREST)return nullptr;
    const auto index=d.id&0xffffu;
    if(index>=4u||index>=bank.node_bounds->size())return nullptr;
    OR2_PERF_ZONE("connector bounds cache validation");
    try{
        // Only connector banks reach this scope. Keep the copied source and
        // results bounded, and verify live geometry once per object request.
        static thread_local std::array<ConnectorPreparedObject,8> slots;
        auto& slot=slots[(bank.resource==71u?4u:0u)+index];
        const auto& bounds=(*bank.node_bounds)[index];
        const auto count=pmt_node_count(bank.system.data(),bank.system.size(),obj);
        if(!count||count>256u||bounds.size()!=count)return nullptr;
        const auto nodes=bank.system.sub(obj.nodes,count*sizeof(PmtNode));
        const auto placement=c.matrices.current();
        placement.check(0,64);
        const auto profile=unsigned(driving::pc_d3dx_cpu_profile()),precision=unsigned(driving::x87_precision());
        const auto fp_control=connector_fp_control();
        if(slot.bank_identity==bank.system.data()&&slot.node_offset==obj.nodes&&slot.matrix_offset==obj.matrices&&
           slot.depth==c.matrices.depth&&slot.capacity==c.matrices.capacity&&slot.profile==profile&&
           slot.precision==precision&&slot.fp_control==fp_control&&slot.nodes.size()==nodes.size()&&
           slot.bounds.size()==bounds.size()&&!std::memcmp(slot.placement.data(),placement.data(),64u)&&
           !std::memcmp(slot.nodes.data(),nodes.data(),nodes.size())&&
           !std::memcmp(slot.bounds.data(),bounds.data(),bounds.size()*sizeof(float))){
            const auto matrices=bank.system.sub(obj.matrices,slot.matrices.size());
            if(slot.matrices.empty()||!std::memcmp(slot.matrices.data(),matrices.data(),matrices.size()))return &slot;
        }
        int last_matrix=-1;
        std::array<bool,256> incoming{};
        for(unsigned n=0;n<count;++n){
            const auto node=pmt<PmtNode>(nodes,n*sizeof(PmtNode));
            // A node shared by multiple parents can have different world matrices.
            for(const auto link:{node.child,node.sibling})if(link>=0){
                if(link==0||u32(link)>=count||incoming[std::size_t(link)])return nullptr;
                incoming[std::size_t(link)]=true;
            }
            last_matrix=std::max(last_matrix,node.matrix);
        }
        if(last_matrix>=256)return nullptr;
        const auto matrices=bank.system.sub(obj.matrices,std::size_t(last_matrix+1)*64u);
        ConnectorPreparedObject ready;
        ready.nodes.assign(nodes.data(),nodes.data()+nodes.size());
        if(matrices.size())ready.matrices.assign(matrices.data(),matrices.data()+matrices.size());
        ready.bounds=bounds;
        ready.prepared.resize(count);
        ready.bank_identity=bank.system.data();
        ready.node_offset=obj.nodes;
        ready.matrix_offset=obj.matrices;
        ready.depth=c.matrices.depth;
        ready.capacity=c.matrices.capacity;
        ready.profile=profile;
        ready.precision=precision;
        ready.fp_control=fp_control;
        std::memcpy(ready.placement.data(),placement.data(),64u);
        slot=std::move(ready);
        return &slot;
    }catch(const std::exception&){
        return nullptr;
    }
}
float connector_view_radius(PcRenderContext& c,const PcModelBank& bank,const Descriptor& d,
                            std::int32_t index,const PmtNode& node,bool force){
    // This is a C2C main-pass diagnostic driven only by the connector scope.
    // Retain the authored thresholds and check a geometry bound against the frustum.
    if(!c.connector_geometry_bounds||force||
       node.radius!=std::numeric_limits<float>::max()||!(node.flags&3u)||node.mesh[0]<0||
       (node.flags&0x830u)||d.palette_count!=1u||d.morph_target||d.flags)return 0.f;
    OR2_PERF_ZONE("connector sphere scaling");
    const auto radius=geometry_radius(bank,d.object,index,0.f);
    if(!std::isfinite(radius)||radius<=0.f)return 0.f;
    const auto scaled=scale_view_radius(c,radius);
    return std::isfinite(scaled)&&scaled>0.f?scaled:0.f;
}
#endif
// A new descriptor of object `id` (405360 / 405450 / 405580 headers).
Descriptor descriptor(u32 id,u32 resource,u32 object,std::int32_t opaque,u32 colour,std::int32_t colour_byte){
    Descriptor d{};
    d.palette_count=1;d.id_high=id&0xffff0000u;d.resource=resource;d.object=object;
    d.colour_list=colour_byte>0?colour:0u;d.colour=u32(colour_byte);
    d.id=id;d.alpha_queue=opaque!=0?0u:1u;d.matrix_dirty=1;
    return d;
}
// Object record offset of index in a bank (object table at system +0x18).
u32 object_offset(u32 index){return 0x18u+index*0x3cu;}
// 409FD0 inline form: depth++, and when it fits new = m * current.
void push_multiply(PcMatrixStack& s,Bytes m){
    const bool fits=s.depth+1<s.capacity;driving::pc_matrix_push(s);
    if(fits){std::array<std::uint8_t,64> copy;m.check(0,64);std::memcpy(copy.data(),m.data(),64);
        driving::pc_matrix_multiply_current(s,Bytes(copy.data(),64));}
}
// 40A580: rotation R about the unit axis by (sin, cos), current = R * current.
void rotate_axis_40a580(PcMatrixStack& s,const CourseProbe& a,float sn,float cs){
    const X k=X(1.f)-cs;                          // fld 1; fsub cos (stays in ST)
    const float x=a.x,y=a.y,z=a.z;
    const float xy=float((X(y)*x)*k);
    const float yz=float((X(z)*y)*k);
    const float xz=float((X(z)*x)*k);
    const float xs=float(X(sn)*x);
    const float ys=float(X(y)*sn);
    const float zs=float(X(z)*sn);
    const X xx=X(x)*x,yy=X(y)*y;                  // kept in x87 registers
    const float zz=float(X(z)*z);                 // stored
    std::array<float,16> r{};
    r[0]=float((X(1.f)-xx)*cs+xx);
    r[1]=float(X(zs)+xy);r[2]=float(X(xz)-ys);
    r[4]=float(X(xy)-zs);r[5]=float((X(1.f)-yy)*cs+yy);r[6]=float(X(xs)+yz);
    r[8]=float(X(ys)+xz);r[9]=float(X(yz)-xs);r[10]=float((X(1.f)-zz)*cs+zz);
    r[15]=1.f;
    driving::pc_matrix_multiply_current(s,Bytes(r.data(),64));
}
// Node flag 0x800: the node matrix pushed, then turned about y so its z
// axis faces the camera (eye-to-target direction projected on xz).
void face_camera(PcRenderContext& c,Bytes m){
    auto& s=c.matrices;
    const auto a=driving::pc_transform_point(s.current(),{0.f,0.f,1.f});
    const auto o=driving::pc_transform_point(s.current(),{0.f,0.f,0.f});
    CourseProbe dir{float(X(a.x)-o.x),0.f,float(X(a.z)-o.z)};
    CourseProbe to{float(X(c.view.eye[0])-c.view.target[0]),0.f,float(X(c.view.eye[2])-c.view.target[2])};
    const X len=driving::x87_sqrt(X(to.z)*to.z+X(to.x)*to.x);
    if(len>X(0.0001)){ // 6282A8 (double 1e-4)
        const X inv=X(1.f)/len;
        to.x=float(X(to.x)*inv);to.y=float(X(0.f)*inv);to.z=float(X(to.z)*inv);
    }
    push_multiply(s,m);
    CourseProbe axis{float(X(to.z)*dir.y-X(dir.z)*to.y),
                     float(X(dir.z)*to.x-X(to.z)*dir.x),
                     float(X(dir.x)*to.y-X(to.x)*dir.y)};
    const float dot=float((X(to.z)*dir.z+X(to.x)*dir.x)+X(to.y)*dir.y);
    const X sq=(X(axis.z)*axis.z+X(axis.y)*axis.y)+X(axis.x)*axis.x;
    if(!(driving::x87_abs(sq)<X(1.1920928955078125e-7f)||std::isnan(sq.v))){
        const X root=driving::x87_sqrt(sq);const float sn=float(root);
        if(root>X(0.0001)){
            const X inv=X(1.f)/sn;
            axis.x=float(X(axis.x)*inv);axis.y=float(X(axis.y)*inv);axis.z=float(X(axis.z)*inv);
        }
        rotate_axis_40a580(s,axis,sn,dot);
    }else if(dot<0.f){
        rotate_axis_40a580(s,{0.f,1.f,0.f},0.f,-1.f);
    }
}
// 404A80: matrix pool slot of the next entry: the current matrix is
// appended when it changed since the last entry (a palette's first entry
// reuses the slots 405580 appended).
u32 matrix_slot_404a80(PcRenderQueue& q,Descriptor& d,PcMatrixStack& s){
    if(d.matrix_dirty==0)return q.matrix_count-d.palette_count;
    d.matrix_dirty=0;
    if(std::int32_t(q.matrix_count)>=std::int32_t(q.matrix_capacity))q.matrix_count=q.matrix_capacity-1u;
    u32 slot;
    if(d.palette_count==1){slot=q.matrix_count;++q.matrix_count;}
    else{slot=q.matrix_count-d.palette_count;d.palette_count=1;}
    if(slot>=q.matrices.size())throw std::out_of_range("404A80 matrix pool slot");
    const auto m=s.current();m.check(0,64);std::memcpy(q.matrices[slot].data(),m.data(),64);
    return slot;
}
// 404B00: view-space centre, frustum test (near, the four planes, far) and
// LOD from the projected size (exponent of the screen radius against the
// threshold; nodes with flag 0x10 pick mesh e - bias - 1 in 0..3).
Bytes node_view_scratch(PcRenderContext& c){
    const auto& s=c.matrices;
    if(s.current_offset>std::numeric_limits<std::ptrdiff_t>::max()-64)
        throw std::out_of_range("matrix pointer offset overflow");
    auto scratch=s.storage.sub(std::size_t(s.current_offset+64),64);
    std::memcpy(scratch.data(),c.view.view_95d860.data(),64);
    return scratch;
}
template<bool Identity=false> CourseProbe node_view_centre(PcRenderContext& c,const PmtNode& node,
        identity_world_detail::Walk* identity_world=nullptr,const CourseProbe* world_centre=nullptr){
    auto& s=c.matrices;
    CourseProbe v;
    if(world_centre)v=*world_centre;
    else if constexpr(Identity){if(!identity_world||!identity_world->transform(node,v))v=driving::pc_transform_point(s.current(),{node.centre[0],node.centre[1],node.centre[2]});}
    else v=driving::pc_transform_point(s.current(),{node.centre[0],node.centre[1],node.centre[2]});
    if(g_render_cpu_fast&&s.depth>=0&&s.capacity>0&&s.depth<s.capacity-1){
        // Keep the reference's scratch-slot contents, but avoid copying the
        // current matrix there only to overwrite it with the view matrix.
        auto scratch=node_view_scratch(c);
        return driving::pc_transform_point(scratch,v);
    }
    {   // push, load the view slot, transform, pop
        const bool fits=s.depth+1<s.capacity;driving::pc_matrix_push(s);
        if(fits){const auto cur=s.current();cur.check(0,64);std::memcpy(cur.data(),c.view.view_95d860.data(),64);}
        v=driving::pc_transform_point(s.current(),v);
        driving::pc_matrix_pop(s);
    }
    return v;
}
// 404B00 on a parsed node: the centre above, then the frustum test and the LOD.
// outside_view: set when the node fails the near or a side plane test (not the far plane or the size).
template<bool Identity=false> bool node_visible(PcRenderContext& c,const PmtNode& node,CourseProbe& v,std::int32_t& lod_out,ViewCull* outside_view=nullptr,identity_world_detail::Walk* identity_world=nullptr){
    OR2_PERF_ZONE("404B00 node visible");
    auto& s=c.matrices;
#if OR2_GAMEPLAY_DIAGNOSTICS
    v=node_view_centre<Identity>(c,node,identity_world,outside_view?outside_view->world_centre:nullptr);
#else
    v=node_view_centre<Identity>(c,node,identity_world);
#endif
    if(gameplay_diag::wireframe_all()){lod_out=0;return true;}
    // Extended scenery ignores the far/size cutoffs. Nodes without model
    // LODs therefore need only their conservative view test, not the original
    // radius transform, square root and projected-size arithmetic as well.
    static const bool reference=DevSwitches&&std::getenv("OR2_STAGE_CULL_REFERENCE")!=nullptr;
    const bool visibility_only=outside_view&&!(node.flags&0x10u)&&!reference;
    float r=0.f;
    if(!visibility_only){
        const auto u=driving::pc_matrix_vector(s,{0.577350259f,0.577350259f,0.577350259f});
        r=float(driving::x87_sqrt((X(u.z)*u.z+X(u.y)*u.y)+X(u.x)*u.x)*node.radius);
    }
    std::int32_t lod=0;bool visible=false;
    const float rv=outside_view?outside_view->r:r;   // the view test's radius (view_radius)
    const auto& f=c.view.frustum_95bf40;const auto& p=c.view.planes_95bf58;
    const X near_limit=-X(f[4]);
    auto greater=[](X a,X b){return a>b;}; // FCOMP/TEST 41/JE: strictly greater, ordered
    int failed;
    // the view test: behind the eye (any near plane a pass projects with: the sun pass's own is nearer)
    if(failed=1,greater(X(v.z)-rv,outside_view?X(0.f):near_limit))goto outside;
    if(failed=2,greater(X(p[1][2])*v.z+X(p[1][0])*v.x,rv))goto outside;
    if(failed=3,greater(X(p[0][2])*v.z+X(p[0][0])*v.x,rv))goto outside;
    if(failed=4,greater(X(p[2][1])*v.y+X(p[2][2])*v.z,rv))goto outside;
    if(failed=5,greater(X(p[3][1])*v.y+X(p[3][2])*v.z,rv))goto outside;
    if(visibility_only){visible=true;goto done;}
    if((X(r)+v.z)<-X(f[5])){
#if OR2_GAMEPLAY_DIAGNOSTICS
        if(c.node_selection_trace&&selectable_node_mesh(node))++c.node_selection_trace->far_plane;
#endif
        goto done;
    }
    {
        std::int32_t e=-126;
        if(!(v.z==0.f)){
            e=127;
            const float w=float((((X(-1.f)/f[3])/v.z)*f[4])*r);
            std::uint32_t bits;std::memcpy(&bits,&w,4);
            e-=std::int32_t((bits>>23)&0xffu);
            e+=std::int32_t(enhancements::tweak_lod_bias());   // Port: lod_bias (DRAW DISTANCE Low / Lowest; 0: the PC)
            // Port: SMALL OBJECTS (small_object_range) keeps small nodes 2 / 4 times farther: only the size
            // cutoff moves, the LOD choice below keeps e (0: the PC).
            if(e-std::int32_t(enhancements::small_object_range())>=c.lod_threshold_8999b8){
#if OR2_GAMEPLAY_DIAGNOSTICS
                if(c.node_selection_trace&&selectable_node_mesh(node))++c.node_selection_trace->size;
#endif
                goto done;
            }
        }
        if(node.flags&0x10u){lod=e-node.lod_bias-1;if(lod>3)lod=3;else if(lod<0)lod=0;}
        visible=true;
    }
    goto done;
outside:
    gameplay_diag::work_add(gameplay_diag::counters.outside);
#if OR2_GAMEPLAY_DIAGNOSTICS
    if(c.node_selection_trace&&selectable_node_mesh(node))++c.node_selection_trace->frustum;
#endif
    if(outside_view)outside_view->failed=failed;
done:
    lod_out=lod;return visible;
}
struct RejectedNodeGroup {u32 count{};std::int32_t next{-1};bool rejected{};};
bool node_group_candidate(const PmtNode& node){
    return node.matrix<0&&node.child<0&&!(node.flags&0x850u)&&node.mesh[0]>=0;
}
bool rejected_group_pool_safe(const PcRenderQueue& queue,const Descriptor& descriptor){
    if(queue.count>=queue.capacity||!descriptor.matrix_dirty)return true;
    if(!queue.matrix_capacity)return false;
    const auto count=queue.matrix_count>=queue.matrix_capacity?queue.matrix_capacity-1u:queue.matrix_count;
    if(descriptor.palette_count!=1u&&count<descriptor.palette_count)return false;
    const auto slot=descriptor.palette_count==1u?count:count-descriptor.palette_count;
    return slot<queue.matrices.size();
}
// Test live matrix-free leaves in their original submission order. There is no
// cached source or opacity assumption: all covered nodes would fail an
// original view plane test. Unsupported nodes keep the individual traversal.
template<class NextIndex> RejectedNodeGroup rejected_node_group(PcRenderContext& c,const PcModelBank& bank,u32 object_record,const PmtObject& object,std::int32_t first,const PmtNode& first_node,NextIndex next_index){
    PcNodeCullBox box;box.lower.fill(std::numeric_limits<double>::infinity());box.upper.fill(-std::numeric_limits<double>::infinity());
    RejectedNodeGroup group;float radius=0.f;std::int32_t index=first;
    const auto object_index=(object_record-0x18u)/0x3cu;
    const std::vector<float>* prepared_bounds=bank.node_bounds&&object_index<bank.node_bounds->size()?&(*bank.node_bounds)[object_index]:nullptr;
    for(unsigned i=0;i<16&&index>=0;++i){
        const std::uint64_t at=std::uint64_t(object.nodes)+std::uint64_t(u32(index))*sizeof(PmtNode);
        if(at+sizeof(PmtNode)>bank.system.size())break;
        ++g_node_cull_groups_nodes_read;
        const auto node=i?pmt<PmtNode>(bank.system,u32(at)):first_node;
        if(!node_group_candidate(node))break;
        float bound=node.radius;
        if(prepared_bounds&&u32(index)<prepared_bounds->size())bound=std::max(bound,(*prepared_bounds)[u32(index)]);
        if(!std::isfinite(bound)||bound<0.f)break;
        bool finite=true;
        for(unsigned k=0;k<3;++k){
            const double value=node.centre[k];finite=finite&&std::isfinite(value)&&std::fabs(value)<=1e12;
            box.lower[k]=std::min(box.lower[k],value);box.upper[k]=std::max(box.upper[k],value);
        }
        if(!finite)return {};
        radius=std::max(radius,bound);++group.count;group.next=next_index(i,index,node);index=group.next;
    }
    if(group.count<4)return group;
    ++g_node_cull_groups_tested;
    std::array<float,16> world,view;const auto current=c.matrices.current();current.check(0,64);
    std::memcpy(world.data(),current.data(),64);std::memcpy(view.data(),c.view.view_95d860.data(),64);
    if(!pc_node_cull_affine(box,world.data())||!pc_node_cull_affine(box,view.data()))return group;
    radius=radius*pc_view_radius_scale(world.data())*1.0001f;
    if(!pc_node_cull_outside(box,radius,c.view.planes_95bf58))return group;
    ++g_node_cull_groups_rejected;g_node_cull_groups_nodes_saved+=group.count;
    group.rejected=true;return group;
}
void apply_rejected_group(PcRenderContext& c,Descriptor& descriptor,u32 count){
    c.flag_stack_899560[std::size_t(c.flag_depth_8999a0)]=u32(c.lod_threshold_8999b8);
    node_view_scratch(c);
    auto& queue=descriptor.alpha_queue?c.alpha:c.opaque;
    if(queue.count<queue.capacity){
        descriptor.matrix=matrix_slot_404a80(queue,descriptor,c.matrices);
        // A palette's dirty first slot becomes a single matrix; the next
        // rejected leaf selects its last pool slot.
        descriptor.matrix=matrix_slot_404a80(queue,descriptor,c.matrices);
    }
    if constexpr(!ReleaseBuild)g_stat_nodes.fetch_add(count,std::memory_order_relaxed);
    gameplay_diag::work_add(gameplay_diag::counters.nodes,count);
    gameplay_diag::work_add(gameplay_diag::counters.outside,count);
}
#if OR2_GAMEPLAY_DIAGNOSTICS
bool connector_leaf_bound(const PmtNode& node,float radius){
    return node.matrix<0&&node.child<0&&node.mesh[0]>=0&&(node.flags&3u)&&!(node.flags&0x830u)&&
        node.radius==std::numeric_limits<float>::max()&&std::isfinite(radius)&&radius>0.f&&
        std::all_of(std::begin(node.centre),std::end(node.centre),
                    [](float value){return std::isfinite(value)&&std::fabs(value)<=1e12f;});
}
const std::vector<PcConnectorCullGroups::Group>* connector_groups_for(PcRenderContext& c,const PcModelBank& bank,
        const Descriptor& d,Bytes node_list){
    const auto index=d.id&0xffffu;
    if(!c.connector_geometry_bounds||!bank.connector_groups||index>=bank.connector_groups->objects.size()||
       !g_render_cpu_fast||g_flat_node_preparation||g_identity_world_centres||d.flags||node_list.size()||
       gameplay_diag::wireframe_all()||enhancements::tweak_on(enhancements::Tweak::DisableStageCulling)||
       !stage_view_cull()||std::fegetround()!=FE_TONEAREST)return nullptr;
    const auto& groups=bank.connector_groups->objects[index];
    return groups.empty()?nullptr:&groups;
}
bool connector_group_outside(PcRenderContext& c,const PcConnectorCullGroups::Group& group){
    OR2_PERF_ZONE("connector group test");
    auto box=group.centres;
    std::array<float,16> world,view;
    const auto current=c.matrices.current();
    current.check(0,64);
    std::memcpy(world.data(),current.data(),64);
    std::memcpy(view.data(),c.view.view_95d860.data(),64);
    if(!pc_node_cull_affine(box,world.data())||!pc_node_cull_affine(box,view.data()))return false;
    return pc_node_cull_outside(box,scale_view_radius(c,group.radius),c.view.planes_95bf58)!=0;
}
void verify_connector_group(PcRenderContext& c,const PcModelBank& bank,const PmtObject& obj,const Descriptor& d,
                            std::int32_t index,unsigned count){
    if(!OR2_ENV_ON("OR2_COURSE_CONNECTOR_GROUP_ORACLE"))return;
    // The oracle is only intended for correctness runs. It replays the exact
    // individual view tests and checks the live group chain.
    struct RestoreSelection {
        PcRenderContext& context;
        PcNodeSelectionTrace* previous;
        ~RestoreSelection(){context.node_selection_trace=previous;}
    } restore{c,c.node_selection_trace};
    c.node_selection_trace=nullptr;
    for(unsigned n=0;n<count;++n){
        const auto node=pmt<PmtNode>(bank.system,obj.nodes+u32(index)*sizeof(PmtNode));
        ViewCull bound;
        bound.r=connector_view_radius(c,bank,d,index,node,false);
        CourseProbe centre;
        std::int32_t lod{};
        if(bound.r<=0.f||node_visible(c,node,centre,lod,&bound)||!bound.failed)
            throw std::runtime_error("Connector group rejected a visible node");
        index=node.sibling;
    }
}
#endif
bool node_groups_enabled(PcRenderContext& c,const Descriptor& descriptor){
    return g_node_cull_groups&&g_render_cpu_fast&&!gameplay_diag::wireframe_all()&&
        enhancements::tweak_on(enhancements::Tweak::DisableStageCulling)&&stage_view_cull()&&
        c.matrices.depth>=0&&c.matrices.depth+1<c.matrices.capacity&&
        c.flag_depth_8999a0>=0&&c.flag_depth_8999a0<64&&
        rejected_group_pool_safe(descriptor.alpha_queue?c.alpha:c.opaque,descriptor);
}
// 404D10: the node tree from `first` (siblings in order, children first):
// each node's matrix pushed (flag 0x800: facing the camera), LOD threshold
// 7 under flag 0x40 (restored on the way back), and each visible node's
// mesh of its LOD queued with its depth and matrix.
template<bool Identity=false> void walk_404d10(PcRenderContext& c,const PcModelBank& bank,const PmtObject& obj,Descriptor& d,
        std::int32_t first,bool single_root=false,unsigned matrix_environment=~0u,identity_world_detail::Walk* identity_world=nullptr
#if OR2_GAMEPLAY_DIAGNOSTICS
        ,ConnectorPreparedObject* prepared_connector=nullptr,
        const std::vector<PcConnectorCullGroups::Group>* connector_groups=nullptr
#endif
        ){
    if(g_node_matrix_reuse&&matrix_environment==~0u)matrix_environment=PcNodeMatrixCache::environment();
    const Bytes sys=bank.system;
    u32 saved=u32(c.lod_threshold_8999b8); // [8999B8]
    std::int32_t index=first;
    u32 coarse_probe_wait=0;
    for(;;){
#if OR2_GAMEPLAY_DIAGNOSTICS
        if(connector_groups&&u32(index)<connector_groups->size()){
            const auto& group=(*connector_groups)[u32(index)];
            if(group.count&&c.flag_depth_8999a0>=0&&c.flag_depth_8999a0<64&&
               c.matrices.depth>=0&&c.matrices.depth+1<c.matrices.capacity&&
               rejected_group_pool_safe(d.alpha_queue?c.alpha:c.opaque,d)){
                ++g_node_cull_groups_tested;
                if(connector_group_outside(c,group)){
                    OR2_PERF_ZONE("connector group reject");
                    verify_connector_group(c,bank,obj,d,index,group.count);
                    ++g_node_cull_groups_rejected;
                    g_node_cull_groups_nodes_saved+=group.count;
                    if(c.node_selection_trace){
                        c.node_selection_trace->drawable+=group.count;
                        c.node_selection_trace->frustum+=group.count;
                    }
                    apply_rejected_group(c,d,group.count);
                    if(group.next<0)return;
                    index=group.next;
                    continue;
                }
            }
        }
#endif
        const u32 node_at=obj.nodes+u32(index)*0x38u;
        const auto node=pmt<PmtNode>(sys,node_at);
#if OR2_GAMEPLAY_DIAGNOSTICS
        const NodeCpuContext node_cpu_context(index);
        OR2_PERF_ZONE("404D10 node");
#endif
        if(c.flag_depth_8999a0<0||c.flag_depth_8999a0>=64)
            throw std::out_of_range("899560 node stack (bank "+std::to_string(d.resource)+" object "+std::to_string(d.object)+" node "+std::to_string(index)+
                                    ", depth "+std::to_string(c.flag_depth_8999a0)+")");
        if(!single_root&&node_groups_enabled(c,d)){
            RejectedNodeGroup rejected;
            if(coarse_probe_wait)--coarse_probe_wait;
            else if(node_group_candidate(node)){
                rejected=rejected_node_group(c,bank,d.object,obj,index,node,[](unsigned,std::int32_t,const PmtNode& node){return node.sibling;});
                if(rejected.count)coarse_probe_wait=rejected.count-1u;
            }
            if(rejected.rejected){
#if OR2_GAMEPLAY_DIAGNOSTICS
                if(c.node_selection_trace)c.node_selection_trace->coarse+=rejected.count;
#endif
                coarse_probe_wait=0;
                apply_rejected_group(c,d,rejected.count);
                if(rejected.next<0)return;
                index=rejected.next;continue;
            }
        }
        c.flag_stack_899560[std::size_t(c.flag_depth_8999a0)]=saved;
        ++c.flag_depth_8999a0;
        bool pushed=false;
        if(node.flags&0x40u)c.lod_threshold_8999b8=7;
        if(node.matrix>=0){
            const Bytes m=sys.sub(obj.matrices+u32(node.matrix)*0x40u,0x40);
            if(node.flags&0x800u)face_camera(c,m);
            else if(g_node_matrix_reuse){
                auto& stack=c.matrices;const bool fits=stack.depth+1<stack.capacity;
                driving::pc_matrix_push(stack);
                if(fits){
                    m.check(0,64);const auto current=stack.current();
                    driving::PcMatrix16 local{},parent{};
                    std::memcpy(local.data(),m.data(),64);std::memcpy(parent.data(),current.data(),64);
                    const auto& result=c.node_matrix_cache.multiply((node_at>>3)^(bank.resource*40503u),local,parent,matrix_environment);
                    std::memcpy(current.data(),result.data(),64);
                }
            }else push_multiply(c.matrices,m);
            d.matrix_dirty=1;pushed=true;
        }
        CourseProbe centre{};std::int32_t lod=0;
        float occlusion_radius=-1.f;   // scenery_occlusion: the view test's radius (view test only)
        // With forced visibility (disable_stage_culling), a node outside the
        // view is dropped (stage_view_cull); any other node is drawn, with its
        // exact view depth for alpha sorting, mesh 0 unless 404B00 gives a LOD.
        // Without the view test (OR2_STAGE_CULL=off): no radius/frustum for a
        // node without size-based LOD; 404B00 for LOD nodes and overflowing stacks.
        gameplay_diag::work_add(gameplay_diag::counters.nodes);
        const bool force=gameplay_diag::wireframe_all()||enhancements::tweak_on(enhancements::Tweak::DisableStageCulling);
        bool seen;
        if constexpr(!ReleaseBuild)g_stat_nodes.fetch_add(1,std::memory_order_relaxed);
        const bool stack_room=c.matrices.depth>=0&&c.matrices.depth+1<c.matrices.capacity;
        float connector_radius=0.f;
#if OR2_GAMEPLAY_DIAGNOSTICS
        const CourseProbe* world_centre=nullptr;
        if(stack_room){
            if(prepared_connector&&!force){
                auto& prepared=prepared_connector->prepared[std::size_t(index)];
                if(!prepared.ready){
                    prepared.radius=connector_view_radius(c,bank,d,index,node,force);
                    if(prepared.radius>0.f)prepared.world_centre=driving::pc_transform_point(
                        c.matrices.current(),{node.centre[0],node.centre[1],node.centre[2]});
                    prepared.ready=true;
                }
                connector_radius=prepared.radius;
                world_centre=&prepared.world_centre;
            }else connector_radius=connector_view_radius(c,bank,d,index,node,force);
        }
#endif
        const bool view_test=(force||connector_radius>0.f)&&!gameplay_diag::wireframe_all()&&stage_view_cull()&&stack_room;
        const bool selectable_mesh=selectable_node_mesh(node);
#if OR2_GAMEPLAY_DIAGNOSTICS
        auto* selection=c.node_selection_trace;
        if(selection&&selectable_mesh)++selection->drawable;
#endif
        if(g_render_cpu_fast&&!selectable_mesh&&stack_room){
            // A hierarchy-only node cannot submit a draw at any selectable
            // LOD. Its centre, radius and frustum/size result have no consumer.
            // Retain the original scratch write and hierarchy/matrix effects.
            if(view_test||!(force&&!(node.flags&0x10u)))node_view_scratch(c);
            goto children;
        }
        if(view_test){
            ViewCull cull;cull.r=connector_radius>0.f?connector_radius:view_radius(c,bank,d.object,index,node);
#if OR2_GAMEPLAY_DIAGNOSTICS
            if(connector_radius>0.f)cull.world_centre=world_centre;
#endif
            seen=node_visible<Identity>(c,node,centre,lod,&cull,pushed?nullptr:identity_world);
            if(force)occlusion_radius=cull.r;
            if(cull.failed){
                // Not drawn, but the matrix pool as if it were (404A80): a palette's first slots are
                // overwritten by the first entry with a new matrix, which must stay the same node.
                auto& q=d.alpha_queue?c.alpha:c.opaque;
                if(node.mesh[lod]>=0&&q.count<q.capacity)d.matrix=matrix_slot_404a80(q,d,c.matrices);
                goto children;
            }
        }else if(force&&!(node.flags&0x10u)&&c.matrices.depth>=0&&c.matrices.depth+1<c.matrices.capacity){
            if(node.mesh[0]>=0)centre=node_view_centre<Identity>(c,node,pushed?nullptr:identity_world);
            seen=true;
        }else seen=node_visible<Identity>(c,node,centre,lod,nullptr,pushed?nullptr:identity_world);
#if OR2_GAMEPLAY_DIAGNOSTICS
        if(selection&&selectable_mesh&&(seen||force)&&node.mesh[lod]<0)++selection->empty_lod;
#endif
        if((seen||force)&&node.mesh[lod]>=0&&occlusion_radius>=0.f&&
           (scenery_occlusion::tiny(centre.z,occlusion_radius,(c.view.frustum_95bf40[3]-c.view.frustum_95bf40[2])*0.5f/c.view.frustum_95bf40[4],d.alpha_queue!=0u)||
            scenery_occlusion::skip(d.resource,node_at,&centre.x,occlusion_radius))){
            // Port: hidden extended scenery (pc_scenery_occlusion.hpp), not drawn: the matrix pool as
            // for a node outside the view.
            auto& q=d.alpha_queue?c.alpha:c.opaque;
            if(q.count<q.capacity)d.matrix=matrix_slot_404a80(q,d,c.matrices);
#if OR2_GAMEPLAY_DIAGNOSTICS
            if(selection&&selectable_mesh)++selection->occluded;
#endif
            goto children;
        }
        if((seen||force)&&node.mesh[lod]>=0){
            std::memcpy(&d.depth,&centre.z,4);
            d.mesh=obj.meshes+u32(node.mesh[lod])*8u;
            d.node=node_at;
            auto& q=d.alpha_queue?c.alpha:c.opaque;
            diagnostic_queue_space(q,q.count+1u,q.matrix_count+d.palette_count);
            if(gameplay_diag::wireframe_all()&&q.matrix_count+d.palette_count>q.matrix_capacity){gameplay_diag::work_add(gameplay_diag::counters.queue_full);goto children;}
            if(q.count<q.capacity){
#if OR2_GAMEPLAY_DIAGNOSTICS
                if(selection)++selection->queued[std::size_t(lod)];
#endif
                gameplay_diag::work_add(gameplay_diag::counters.queued);
                const auto slot=q.count;++q.count;
                if constexpr(!ReleaseBuild)g_stat_queued.fetch_add(1,std::memory_order_relaxed);
                d.matrix=matrix_slot_404a80(q,d,c.matrices);
                std::memcpy(q.entries[slot].data(),static_cast<const DrawEntry*>(&d),sizeof(DrawEntry));
                enhancements::fsr_queue_entry(q.entries[slot].data(),q.matrices[d.matrix].data(),d.resource,d.object,d.node,d.mesh);
                scenery_occlusion::queued(d.resource,node_at);
            }else gameplay_diag::work_add(gameplay_diag::counters.queue_full);
        }
    children:
        if(node.child>=0&&node.child!=first)walk_404d10<Identity>(c,bank,obj,d,node.child,false,matrix_environment,pushed?nullptr:identity_world
#if OR2_GAMEPLAY_DIAGNOSTICS
            ,node.flags&0x800u?nullptr:prepared_connector,connector_groups
#endif
        );
        const std::int32_t sibling=single_root?-1:node.sibling;
        if(pushed){driving::pc_matrix_pop(c.matrices);d.matrix_dirty=1;}
        --c.flag_depth_8999a0;
        if(c.flag_depth_8999a0<0||c.flag_depth_8999a0>=64)throw std::out_of_range("899560 node stack");
        saved=c.flag_stack_899560[std::size_t(c.flag_depth_8999a0)];
        c.lod_threshold_8999b8=std::int32_t(saved);
        if(sibling<0)return;
        index=sibling;
    }
}

// The prepared path is deliberately separate: a disabled trial must not pay
// its selector frames or per-node tests. Keep visibility and queue effects in
// step with the ordinary walker; the focused full-state oracle covers both.
CourseProbe flat_node_view_centre(PcRenderContext& c,const PmtNode& node,const PcFlatPreparedNode* prepared,PcFlatNodeWalk& state){
    if(!prepared)return node_view_centre(c,node);
    ++state.centres;return driving::pc_transform_point(node_view_scratch(c),prepared->world_centre);
}
float flat_view_radius(PcRenderContext& c,const PcModelBank& bank,u32 object,std::int32_t index,const PmtNode& node,const PcFlatPreparedNode* prepared,PcFlatNodeWalk& state){
    if(!prepared){state.pending_scale=nullptr;return view_radius(c,bank,object,index,node);}
    state.pending_scale=&prepared->world;++state.scales;return prepared->view_radius;
}
bool flat_node_visible(PcRenderContext& c,const PmtNode& node,CourseProbe& v,std::int32_t& lod_out,ViewCull* outside_view,const PcFlatPreparedNode* prepared,PcFlatNodeWalk& state){
    auto& s=c.matrices;
    v=flat_node_view_centre(c,node,prepared,state);
    if(gameplay_diag::wireframe_all()){lod_out=0;return true;}
    // Extended scenery ignores the far/size cutoffs. Nodes without model
    // LODs therefore need only their conservative view test, not the original
    // radius transform, square root and projected-size arithmetic as well.
    static const bool reference=DevSwitches&&std::getenv("OR2_STAGE_CULL_REFERENCE")!=nullptr;
    const bool visibility_only=outside_view&&!(node.flags&0x10u)&&!reference;
    float r=0.f;
    if(!visibility_only){
        if(prepared){r=prepared->size_radius;++state.radii;}
        else{
        const auto u=driving::pc_matrix_vector(s,{0.577350259f,0.577350259f,0.577350259f});
        r=float(driving::x87_sqrt((X(u.z)*u.z+X(u.y)*u.y)+X(u.x)*u.x)*node.radius);
        }
    }
    std::int32_t lod=0;bool visible=false;
    const float rv=outside_view?outside_view->r:r;   // the view test's radius (view_radius)
    const auto& f=c.view.frustum_95bf40;const auto& p=c.view.planes_95bf58;
    const X near_limit=-X(f[4]);
    auto greater=[](X a,X b){return a>b;}; // FCOMP/TEST 41/JE: strictly greater, ordered
    int failed;
    // the view test: behind the eye (any near plane a pass projects with: the sun pass's own is nearer)
    if(failed=1,greater(X(v.z)-rv,outside_view?X(0.f):near_limit))goto outside;
    if(failed=2,greater(X(p[1][2])*v.z+X(p[1][0])*v.x,rv))goto outside;
    if(failed=3,greater(X(p[0][2])*v.z+X(p[0][0])*v.x,rv))goto outside;
    if(failed=4,greater(X(p[2][1])*v.y+X(p[2][2])*v.z,rv))goto outside;
    if(failed=5,greater(X(p[3][1])*v.y+X(p[3][2])*v.z,rv))goto outside;
    if(visibility_only){visible=true;goto done;}
    if((X(r)+v.z)<-X(f[5])){
#if OR2_GAMEPLAY_DIAGNOSTICS
        if(c.node_selection_trace&&selectable_node_mesh(node))++c.node_selection_trace->far_plane;
#endif
        goto done;
    }
    {
        std::int32_t e=-126;
        if(!(v.z==0.f)){
            e=127;
            const float w=float((((X(-1.f)/f[3])/v.z)*f[4])*r);
            std::uint32_t bits;std::memcpy(&bits,&w,4);
            e-=std::int32_t((bits>>23)&0xffu);
            e+=std::int32_t(enhancements::tweak_lod_bias());   // Port: lod_bias (DRAW DISTANCE Low / Lowest; 0: the PC)
            // Port: SMALL OBJECTS (small_object_range) keeps small nodes 2 / 4 times farther: only the size
            // cutoff moves, the LOD choice below keeps e (0: the PC).
            if(e-std::int32_t(enhancements::small_object_range())>=c.lod_threshold_8999b8){
#if OR2_GAMEPLAY_DIAGNOSTICS
                if(c.node_selection_trace&&selectable_node_mesh(node))++c.node_selection_trace->size;
#endif
                goto done;
            }
        }
        if(node.flags&0x10u){lod=e-node.lod_bias-1;if(lod>3)lod=3;else if(lod<0)lod=0;}
        visible=true;
    }
    goto done;
outside:
    gameplay_diag::work_add(gameplay_diag::counters.outside);
#if OR2_GAMEPLAY_DIAGNOSTICS
    if(c.node_selection_trace&&selectable_node_mesh(node))++c.node_selection_trace->frustum;
#endif
    if(outside_view)outside_view->failed=failed;
done:
    lod_out=lod;return visible;
}
void flat_walk_404d10(PcRenderContext& c,const PcModelBank& bank,const PmtObject& obj,Descriptor& d,std::int32_t first,const PcFlatNodeObject& owner,PcFlatNodeWalk& state,bool single_root=false,unsigned matrix_environment=~0u){
    if(g_node_matrix_reuse&&matrix_environment==~0u)matrix_environment=PcNodeMatrixCache::environment();
    const Bytes sys=bank.system;
    u32 saved=u32(c.lod_threshold_8999b8); // [8999B8]
    std::int32_t index=first;
    u32 coarse_probe_wait=0;
    for(;;){
        const u32 node_at=obj.nodes+u32(index)*0x38u;
        const auto node=owner.nodes[std::size_t(index)];++state.walked;
        const auto* prepared=owner.prepared[std::size_t(index)].valid?&owner.prepared[std::size_t(index)]:nullptr;
        if(c.flag_depth_8999a0<0||c.flag_depth_8999a0>=64)
            throw std::out_of_range("899560 node stack (bank "+std::to_string(d.resource)+" object "+std::to_string(d.object)+" node "+std::to_string(index)+
                                    ", depth "+std::to_string(c.flag_depth_8999a0)+")");
        if(!single_root&&node_groups_enabled(c,d)){
            RejectedNodeGroup rejected;
            if(coarse_probe_wait)--coarse_probe_wait;
            else if(node_group_candidate(node)){
                rejected=rejected_node_group(c,bank,d.object,obj,index,node,[](unsigned,std::int32_t,const PmtNode& node){return node.sibling;});
                if(rejected.count)coarse_probe_wait=rejected.count-1u;
            }
            if(rejected.rejected){
#if OR2_GAMEPLAY_DIAGNOSTICS
                if(c.node_selection_trace)c.node_selection_trace->coarse+=rejected.count;
#endif
                coarse_probe_wait=0;
                apply_rejected_group(c,d,rejected.count);
                if(rejected.next<0)return;
                index=rejected.next;continue;
            }
        }
        c.flag_stack_899560[std::size_t(c.flag_depth_8999a0)]=saved;
        ++c.flag_depth_8999a0;
        bool pushed=false;
        if(node.flags&0x40u)c.lod_threshold_8999b8=7;
        if(node.matrix>=0){
            const Bytes m=sys.sub(obj.matrices+u32(node.matrix)*0x40u,0x40);
            if(prepared){
                auto& stack=c.matrices;auto next=stack.storage.sub(std::size_t(stack.current_offset+64),64);
                stack.current_offset+=64;++stack.depth;std::memcpy(next.data(),prepared->world.data(),64);++state.worlds;
            }
            else if(node.flags&0x800u)face_camera(c,m);
            else if(g_node_matrix_reuse){
                auto& stack=c.matrices;const bool fits=stack.depth+1<stack.capacity;
                driving::pc_matrix_push(stack);
                if(fits){
                    m.check(0,64);const auto current=stack.current();
                    driving::PcMatrix16 local{},parent{};
                    std::memcpy(local.data(),m.data(),64);std::memcpy(parent.data(),current.data(),64);
                    const auto& result=c.node_matrix_cache.multiply((node_at>>3)^(bank.resource*40503u),local,parent,matrix_environment);
                    std::memcpy(current.data(),result.data(),64);
                }
            }else push_multiply(c.matrices,m);
            d.matrix_dirty=1;pushed=true;
        }
        CourseProbe centre{};std::int32_t lod=0;
        float occlusion_radius=-1.f;   // scenery_occlusion: the view test's radius (view test only)
        // With forced visibility (disable_stage_culling), a node outside the
        // view is dropped (stage_view_cull); any other node is drawn, with its
        // exact view depth for alpha sorting, mesh 0 unless 404B00 gives a LOD.
        // Without the view test (OR2_STAGE_CULL=off): no radius/frustum for a
        // node without size-based LOD; 404B00 for LOD nodes and overflowing stacks.
        gameplay_diag::work_add(gameplay_diag::counters.nodes);
        const bool force=gameplay_diag::wireframe_all()||enhancements::tweak_on(enhancements::Tweak::DisableStageCulling);
        bool seen;
        if constexpr(!ReleaseBuild)g_stat_nodes.fetch_add(1,std::memory_order_relaxed);
        const bool stack_room=c.matrices.depth>=0&&c.matrices.depth+1<c.matrices.capacity;
        float connector_radius=0.f;
#if OR2_GAMEPLAY_DIAGNOSTICS
        if(stack_room)connector_radius=connector_view_radius(c,bank,d,index,node,force);
#endif
        const bool view_test=(force||connector_radius>0.f)&&!gameplay_diag::wireframe_all()&&stage_view_cull()&&stack_room;
        const bool selectable_mesh=selectable_node_mesh(node);
#if OR2_GAMEPLAY_DIAGNOSTICS
        auto* selection=c.node_selection_trace;
        if(selection&&selectable_mesh)++selection->drawable;
#endif
        if(g_render_cpu_fast&&!selectable_mesh&&stack_room){
            // A hierarchy-only node cannot submit a draw at any selectable
            // LOD. Its centre, radius and frustum/size result have no consumer.
            // Retain the original scratch write and hierarchy/matrix effects.
            if(view_test||!(force&&!(node.flags&0x10u)))node_view_scratch(c);
            goto children;
        }
        if(view_test){
            ViewCull cull;cull.r=connector_radius>0.f?connector_radius:flat_view_radius(c,bank,d.object,index,node,prepared,state);
            seen=flat_node_visible(c,node,centre,lod,&cull,prepared,state);
            if(force)occlusion_radius=cull.r;
            if(cull.failed){
                // Not drawn, but the matrix pool as if it were (404A80): a palette's first slots are
                // overwritten by the first entry with a new matrix, which must stay the same node.
                auto& q=d.alpha_queue?c.alpha:c.opaque;
                if(node.mesh[lod]>=0&&q.count<q.capacity)d.matrix=matrix_slot_404a80(q,d,c.matrices);
                goto children;
            }
        }else if(force&&!(node.flags&0x10u)&&c.matrices.depth>=0&&c.matrices.depth+1<c.matrices.capacity){
            if(node.mesh[0]>=0)centre=flat_node_view_centre(c,node,prepared,state);
            seen=true;
        }else seen=flat_node_visible(c,node,centre,lod,nullptr,prepared,state);
#if OR2_GAMEPLAY_DIAGNOSTICS
        if(selection&&selectable_mesh&&(seen||force)&&node.mesh[lod]<0)++selection->empty_lod;
#endif
        if((seen||force)&&node.mesh[lod]>=0&&occlusion_radius>=0.f&&
           (scenery_occlusion::tiny(centre.z,occlusion_radius,(c.view.frustum_95bf40[3]-c.view.frustum_95bf40[2])*0.5f/c.view.frustum_95bf40[4],d.alpha_queue!=0u)||
            scenery_occlusion::skip(d.resource,node_at,&centre.x,occlusion_radius))){
            // Port: hidden extended scenery (pc_scenery_occlusion.hpp), not drawn: the matrix pool as
            // for a node outside the view.
            auto& q=d.alpha_queue?c.alpha:c.opaque;
            if(q.count<q.capacity)d.matrix=matrix_slot_404a80(q,d,c.matrices);
#if OR2_GAMEPLAY_DIAGNOSTICS
            if(selection&&selectable_mesh)++selection->occluded;
#endif
            goto children;
        }
        if((seen||force)&&node.mesh[lod]>=0){
            std::memcpy(&d.depth,&centre.z,4);
            d.mesh=obj.meshes+u32(node.mesh[lod])*8u;
            d.node=node_at;
            auto& q=d.alpha_queue?c.alpha:c.opaque;
            diagnostic_queue_space(q,q.count+1u,q.matrix_count+d.palette_count);
            if(gameplay_diag::wireframe_all()&&q.matrix_count+d.palette_count>q.matrix_capacity){gameplay_diag::work_add(gameplay_diag::counters.queue_full);goto children;}
            if(q.count<q.capacity){
#if OR2_GAMEPLAY_DIAGNOSTICS
                if(selection)++selection->queued[std::size_t(lod)];
#endif
                gameplay_diag::work_add(gameplay_diag::counters.queued);
                const auto slot=q.count;++q.count;
                if constexpr(!ReleaseBuild)g_stat_queued.fetch_add(1,std::memory_order_relaxed);
                d.matrix=matrix_slot_404a80(q,d,c.matrices);
                std::memcpy(q.entries[slot].data(),static_cast<const DrawEntry*>(&d),sizeof(DrawEntry));
                enhancements::fsr_queue_entry(q.entries[slot].data(),q.matrices[d.matrix].data(),d.resource,d.object,d.node,d.mesh);
                scenery_occlusion::queued(d.resource,node_at);
            }else gameplay_diag::work_add(gameplay_diag::counters.queue_full);
        }
    children:
        if(node.child>=0&&node.child!=first)walk_404d10(c,bank,obj,d,node.child,false,matrix_environment);
        const std::int32_t sibling=single_root?-1:node.sibling;
        if(pushed){driving::pc_matrix_pop(c.matrices);d.matrix_dirty=1;}
        --c.flag_depth_8999a0;
        if(c.flag_depth_8999a0<0||c.flag_depth_8999a0>=64)throw std::out_of_range("899560 node stack");
        saved=c.flag_stack_899560[std::size_t(c.flag_depth_8999a0)];
        c.lod_threshold_8999b8=std::int32_t(saved);
        if(sibling<0)return;
        index=sibling;
    }
}

#if defined(_MSC_VER)
__declspec(noinline)
#else
__attribute__((noinline))
#endif
bool prepared_flat_object(PcRenderContext& c,const PcModelBank& bank,const PmtObject& object,Descriptor& descriptor,Bytes node_list){
    const auto* owner=pc_flat_node_current(c,bank,descriptor.object,object,descriptor.flags);
    if(!owner)return false;
    PcFlatNodeWalk state(c);
    if(node_list.size()==0){flat_walk_404d10(c,bank,object,descriptor,0,*owner,state);return true;}
    const auto node_limit=pmt_node_count(bank.system.data(),bank.system.size(),object);bool invalid=false;
    for(std::size_t k=0;;k+=2){
        const auto n=node_list.i16(k);if(std::uint16_t(n)==0xffffu)break;
        if(n<0||u32(n)>=node_limit){invalid=true;continue;}
        scenery_occlusion::root(n);
        flat_walk_404d10(c,bank,object,descriptor,n,*owner,state,true);
    }
    if(invalid)fault_log("course model %x:%u: section list refers outside its %u nodes",descriptor.id_high>>16,descriptor.id&0xffffu,node_limit);
    return true;
}
// The walk of a whole object; in immediate mode (8999B0) the opaque queue
// is flushed at once (4052C0).
void walk_descriptor(PcRenderContext& c,const PcModelBank& bank,const PmtObject& obj,Descriptor& d){
    if(c.immediate_8999b0==0u){walk_404d10(c,bank,obj,d,0);return;}
    c.immediate_8999b0=0;
    walk_404d10(c,bank,obj,d,0);
    if(!c.flush_4052c0)throw std::runtime_error("immediate mode without a 4052C0 owner");
    c.flush_4052c0();
}
const PcModelBank& bank_of(PcRenderContext& c,u32 id,const char* what){
    const auto* bank=c.bank(id>>16);
    if(!bank)throw std::runtime_error(std::string(what)+" object bank not loaded (token "+std::to_string(id)+", bank "+std::to_string(id>>16)+")");
    return *bank;
}
}
#if OR2_GAMEPLAY_DIAGNOSTICS
std::shared_ptr<const PcConnectorCullGroups> pc_prepare_connector_cull_groups(const PcModelBank& bank){
    OR2_PERF_ZONE("connector group preparation");
    if(!bank.node_bounds||bank.object_count>4u||bank.node_bounds->size()!=bank.object_count)return {};
    const unsigned limit=OR2_ENV_ON("OR2_COURSE_CONNECTOR_GROUPS_SMALL")?4u:12u;
    auto result=std::make_shared<PcConnectorCullGroups>();
    try{
        for(u32 object_index=0;object_index<bank.object_count;++object_index){
            const auto obj=pmt<PmtObject>(bank.system,object_offset(object_index));
            const auto count=pmt_node_count(bank.system.data(),bank.system.size(),obj);
            const auto& bounds=(*bank.node_bounds)[object_index];
            if(!count||count>256u||bounds.size()!=count)continue;
            const auto records=bank.system.sub(obj.nodes,count*sizeof(PmtNode));
            std::vector<PmtNode> nodes(count);
            std::memcpy(nodes.data(),records.data(),records.size());
            auto& table=result->objects[object_index];
            table.resize(count);
            std::array<bool,256> visited{};
            bool valid=true;
            auto walk=[&](auto&& self,std::int32_t index,unsigned depth)->void{
                unsigned group_first{};
                PcConnectorCullGroups::Group group;
                const auto finish_group=[&]{
                    if(group.count>=4u)table[group_first]=group;
                    group={};
                };
                while(index>=0&&valid){
                    const auto at=u32(index);
                    if(at>=count||depth>=64u||visited[at]){valid=false;break;}
                    visited[at]=true;
                    const auto& node=nodes[at];
                    if(connector_leaf_bound(node,bounds[at])){
                        if(!group.count){
                            group_first=at;
                            for(unsigned k=0;k<3u;++k)group.centres.lower[k]=group.centres.upper[k]=node.centre[k];
                        }
                        for(unsigned k=0;k<3u;++k){
                            group.centres.lower[k]=std::min(group.centres.lower[k],double(node.centre[k]));
                            group.centres.upper[k]=std::max(group.centres.upper[k],double(node.centre[k]));
                        }
                        group.radius=std::max(group.radius,bounds[at]);
                        group.next=node.sibling;
                        if(++group.count==limit)finish_group();
                    }else{
                        finish_group();
                        if(node.child>=0)self(self,node.child,depth+1u);
                    }
                    index=node.sibling;
                }
                finish_group();
            };
            walk(walk,0,0u);
            if(!valid)table.clear();
        }
    }catch(const std::exception&){
        return {};
    }
    return result;
}
#endif
void render_queues_reset_405160(PcRenderQueue& o,PcRenderQueue& a){
    o=PcRenderQueue{};a=PcRenderQueue{};
    // Port: disable_stage_culling, draw_distance and scenery_behind_fix draw more nodes: room for them (0x100 / 0x600 on the PC).
    const bool all=enhancements::tweak_on(enhancements::Tweak::DisableStageCulling)||enhancements::tweak_draw_distance()!=0u||
                   enhancements::scenery_behind_sections()!=0u;
    const std::uint32_t oc=all?0x800u:0x100u,ac=all?0x1800u:0x600u;
    o.capacity=oc;o.matrix_capacity=oc;o.entries.resize(oc);o.matrices.resize(oc);
    a.capacity=ac;a.matrix_capacity=ac;a.entries.resize(ac);a.matrices.resize(ac);
    o.sort_order.reserve(oc);
    a.sort_order.reserve(ac);a.sort_keys.reserve(ac);
}
void render_queue_stats_take(std::uint32_t& nodes,std::uint32_t& queued){
    nodes=g_stat_nodes.exchange(0,std::memory_order_relaxed);queued=g_stat_queued.exchange(0,std::memory_order_relaxed);
}
bool render_node_visible_404b00(PcRenderContext& c,Bytes node,CourseProbe& v,std::int32_t& lod_out){
    return node_visible(c,pmt<PmtNode>(node,0),v,lod_out);
}
void render_rotate_axis_40a580(PcMatrixStack& s,const CourseProbe& a,float sn,float cs){rotate_axis_40a580(s,a,sn,cs);}
// 405360: object `id` queued (opaque or alpha) with its colour list; a node
// list (u16, 0xFFFF-terminated) walks only those nodes, each with its
// root sibling link ignored for the walk (4050F0).
void render_object_405360(PcRenderContext& c,std::uint32_t id,std::int32_t opaque,Bytes node_list,
    std::uint32_t colour,std::int32_t colour_byte,std::int32_t flag){
    if(id==Invalid)return;
#if OR2_GAMEPLAY_DIAGNOSTICS
    const ObjectCpuContext object_cpu_context(id);
#endif
    OR2_PERF_ZONE("405360 object");
    const auto& bank=bank_of(c,id,"405360");
    const auto index=id&0xffffu;
    if(index>=bank.object_count)return;
    const auto object=object_offset(index);
    const auto obj=pmt<PmtObject>(bank.system,object);
    auto d=descriptor(id,id>>16,object,opaque,colour,colour_byte);
    switch(flag){
    case ObjectFlagNearGlass:d.flags=DrawFlagNearGlass;break;
    case ObjectFlagNearPart:d.flags=DrawFlagNearPart;break;
    case ObjectFlagCubeSky:d.flags=DrawFlagCubeSky;break;
    case ObjectFlagCubeSkyFade:d.flags=DrawFlagCubeSkyFade;break;
    default:d.flags=flag!=0?1u:0u;break;
    }
    auto build=[&]{
        OR2_PERF_ZONE("4050F0 walk");
#if OR2_GAMEPLAY_DIAGNOSTICS
        if(const auto* groups=connector_groups_for(c,bank,d,node_list)){
            walk_404d10(c,bank,obj,d,0,false,~0u,nullptr,nullptr,groups);
            return;
        }
        if(auto* prepared=prepare_connector_object(c,bank,obj,d,node_list)){
            walk_404d10(c,bank,obj,d,0,false,~0u,nullptr,prepared);
            return;
        }
#endif
        if(g_flat_node_preparation&&bank.flat_nodes&&prepared_flat_object(c,bank,obj,d,node_list))return;
        if(g_identity_world_centres){
            identity_world_detail::Walk identity_world;
            if(identity_world.admit(c)){

        if(gameplay_diag::wireframe_all()||node_list.size()==0){walk_404d10<true>(c,bank,obj,d,0,false,~0u,&identity_world);return;}
        // A list beside a bank it does not belong to must never write into the
        // object's matrices or shader records when it cuts a sibling link.
        const auto node_limit=pmt_node_count(bank.system.data(),bank.system.size(),obj);
        bool invalid=false;
        u32 coarse_probe_wait=0;
        for(std::size_t k=0;;k+=2){
            const auto n=node_list.i16(k);if(std::uint16_t(n)==0xffffu)break;
            if(n<0||u32(n)>=node_limit){invalid=true;continue;}
            if(node_groups_enabled(c,d)){
                if(coarse_probe_wait)--coarse_probe_wait;
                else{
                    const auto node=pmt<PmtNode>(bank.system,obj.nodes+u32(n)*sizeof(PmtNode));
                    if(node_group_candidate(node)){
                        const auto rejected=rejected_node_group(c,bank,d.object,obj,n,node,[&](unsigned i,std::int32_t,const PmtNode&){
                            const auto at=k+(i+1u)*2u;
                            if(at>node_list.size()||node_list.size()-at<2u)return -1;
                            const auto next=node_list.i16(at);
                            return next<0||u32(next)>=node_limit?-1:std::int32_t(next);
                        });
                        if(rejected.count)coarse_probe_wait=rejected.count-1u;
                        if(rejected.rejected){
                            coarse_probe_wait=0;apply_rejected_group(c,d,rejected.count);k+=(rejected.count-1u)*2u;continue;
                        }
                    }
                }
            }
            scenery_occlusion::root(n);
            walk_404d10<true>(c,bank,obj,d,n,true,~0u,&identity_world);
        }
        if(invalid)fault_log("course model %x:%u: section list refers outside its %u nodes",id>>16,index,node_limit);
                return;
            }
        }

        if(gameplay_diag::wireframe_all()||node_list.size()==0){walk_404d10(c,bank,obj,d,0);return;}
        // A list beside a bank it does not belong to must never write into the
        // object's matrices or shader records when it cuts a sibling link.
        const auto node_limit=pmt_node_count(bank.system.data(),bank.system.size(),obj);
        bool invalid=false;
        u32 coarse_probe_wait=0;
        for(std::size_t k=0;;k+=2){
            const auto n=node_list.i16(k);if(std::uint16_t(n)==0xffffu)break;
            if(n<0||u32(n)>=node_limit){invalid=true;continue;}
            if(node_groups_enabled(c,d)){
                if(coarse_probe_wait)--coarse_probe_wait;
                else{
                    const auto node=pmt<PmtNode>(bank.system,obj.nodes+u32(n)*sizeof(PmtNode));
                    if(node_group_candidate(node)){
                        const auto rejected=rejected_node_group(c,bank,d.object,obj,n,node,[&](unsigned i,std::int32_t,const PmtNode&){
                            const auto at=k+(i+1u)*2u;
                            if(at>node_list.size()||node_list.size()-at<2u)return -1;
                            const auto next=node_list.i16(at);
                            return next<0||u32(next)>=node_limit?-1:std::int32_t(next);
                        });
                        if(rejected.count)coarse_probe_wait=rejected.count-1u;
                        if(rejected.rejected){
                            coarse_probe_wait=0;apply_rejected_group(c,d,rejected.count);k+=(rejected.count-1u)*2u;continue;
                        }
                    }
                }
            }
            scenery_occlusion::root(n);
            walk_404d10(c,bank,obj,d,n,true);
        }
        if(invalid)fault_log("course model %x:%u: section list refers outside its %u nodes",id>>16,index,node_limit);
    };
    if(c.immediate_8999b0==0u){build();return;}
    c.immediate_8999b0=0;
    build();
    if(!c.flush_4052c0)throw std::runtime_error("405360 immediate mode without a 4052C0 owner");
    c.flush_4052c0();
}
// 405450: object a drawn with object b of the same bank as its morph
// target (stream 1) at the weight 95AECC.
void render_object_morph_405450(PcRenderContext& c,std::uint32_t a,std::uint32_t b,std::int32_t opaque,
    std::uint32_t colour,std::int32_t colour_byte){
    if(a==Invalid)return;
#if OR2_GAMEPLAY_DIAGNOSTICS
    const ObjectCpuContext object_cpu_context(a);
    OR2_PERF_ZONE("405450 morph object");
#endif
    const auto& bank_a=bank_of(c,a,"405450");
    if((a&0xffffu)>=bank_a.object_count)return;
    if(b==Invalid)return;
    const auto& bank_b=bank_of(c,b,"405450 morph");
    if((b&0xffffu)>=bank_b.object_count)return;
    if((a>>16)!=(b>>16))throw std::runtime_error("405450 morph target in another bank (descriptor +10 is b's bank)");
    const auto object=object_offset(a&0xffffu);
    auto d=descriptor(a,b>>16,object,opaque,colour,colour_byte);
    d.morph_target=object_offset(b&0xffffu);d.morph_weight=c.morph_weight_95aecc;
    walk_descriptor(c,bank_a,pmt<PmtObject>(bank_a.system,object),d);
}
// 405580: the object with a palette of `count` matrices appended to the
// queue's pool (nothing when it does not fit), walked under palette[0].
void render_object_palette_405580(PcRenderContext& c,std::uint32_t id,std::int32_t opaque,std::uint32_t colour,
    std::int32_t colour_byte,const std::uint8_t* palette,std::uint32_t count){
    if(id==Invalid)return;
#if OR2_GAMEPLAY_DIAGNOSTICS
    const ObjectCpuContext object_cpu_context(id);
    OR2_PERF_ZONE("405580 palette object");
#endif
    const auto& bank=bank_of(c,id,"405580");
    if((id&0xffffu)>=bank.object_count)return;
    const auto object=object_offset(id&0xffffu);
    auto d=descriptor(id,id>>16,object,opaque,colour,colour_byte);
    d.palette_count=count;d.matrix_dirty=0;
    auto& q=opaque!=0?c.opaque:c.alpha;
    diagnostic_queue_space(q,q.count+1u,q.matrix_count+count);
    if(std::int32_t(q.matrix_count+count)>std::int32_t(q.matrix_capacity))return;
    for(std::uint32_t k=0;k<count;++k){
        if(q.matrix_count+k>=q.matrices.size())throw std::out_of_range("405580 matrix pool");
        std::memcpy(q.matrices[q.matrix_count+k].data(),palette+k*64u,64);
    }
    q.matrix_count+=count;
    auto& s=c.matrices;
    ++s.depth;
    if(s.depth<s.capacity){s.current_offset+=64;auto cur=s.current();cur.check(0,64);std::memcpy(cur.data(),palette,64);}
    walk_descriptor(c,bank,pmt<PmtObject>(bank.system,object),d);
    --s.depth;
    if(s.depth>=0)s.current_offset-=64;
}
// 4056D0: every colour record's +0C set to value (the old values kept in
// the opaque queue's undo list for 4052C0; nothing when the list would
// reach 0x80), then 405360 into the opaque queue.
void render_object_override_4056d0(PcRenderContext& c,std::uint32_t id,std::uint32_t value,
    std::uint32_t colour,std::int32_t colour_byte,std::int32_t flag){
#if OR2_GAMEPLAY_DIAGNOSTICS
    const ObjectCpuContext object_cpu_context(id);
    OR2_PERF_ZONE("4056D0 object override");
#endif
    // with the worker running, the overrides are applied by the async flush on the
    // worker (render_queue_flush_405890_async), which keeps the old values for its undo: no wait.
    const bool deferred=render_worker_running()&&!render_worker_thread();
    if(!deferred)render_worker_fence();   // Port: the worker's flushes read the colour records
    if(id==Invalid)return;
    const auto& bank=bank_of(c,id,"4056D0");
    const auto index=id&0xffffu;
    if(index>=bank.object_count)return;
    const auto obj=pmt<PmtObject>(bank.system,object_offset(index));
    const auto n=bank.system.u32(obj.info+0x30);
    if(std::int32_t(std::uint32_t(c.opaque.undo.size())+n)>=0x80)return;
    {
#if OR2_GAMEPLAY_DIAGNOSTICS
        OR2_PERF_ZONE("4056D0 write colours");
#endif
        for(std::uint32_t k=0;k<n;++k){
            const auto a=obj.colours+k*0x48u+0xcu;
            if(deferred){c.opaque.undo.push_back({(id>>16)|PcRenderQueue::DeferredOverride,a,value});continue;}   // applied by the worker's flush
            c.opaque.undo.push_back({id>>16,a,bank.system.u32(a)});
            bank.system.put32(a,value);
        }
    }
    render_object_405360(c,id,1,Bytes(nullptr,0),colour,colour_byte,flag);
}
#include "platform/pc_scenery_occlusion.inc"
}
