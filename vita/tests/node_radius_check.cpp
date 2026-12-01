// Compare the actual Vita walk against its previous uncached source, including
// all queued words, matrices and PC stack scratch bytes. Count real matrix-vector
// calls through the linker wrapper; no production instrumentation is needed.
#include "platform/pc_render_queue.hpp"
#include "platform/pc_pmt_records.hpp"
#include <array>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
using namespace outrun;
using namespace platform;
using namespace platform::pmt_records;
namespace outrun::platform {
void reference_render_object_405360(PcRenderContext&,std::uint32_t,std::int32_t,driving::Bytes,std::uint32_t,std::int32_t,std::int32_t);
}
static unsigned vector_calls,checks;
extern "C" driving::CourseProbe __real__ZN6outrun7driving16pc_matrix_vectorERKNS0_13PcMatrixStackERKNS0_11CourseProbeE(const driving::PcMatrixStack&,const driving::CourseProbe&);
extern "C" driving::CourseProbe __wrap__ZN6outrun7driving16pc_matrix_vectorERKNS0_13PcMatrixStackERKNS0_11CourseProbeE(const driving::PcMatrixStack& s,const driving::CourseProbe& p){
    ++vector_calls;
    return __real__ZN6outrun7driving16pc_matrix_vectorERKNS0_13PcMatrixStackERKNS0_11CourseProbeE(s,p);
}
static void check(bool yes,const char* what){++checks;if(!yes){std::fprintf(stderr,"node radius: %s\n",what);std::exit(1);}}
struct Fixture {
    std::vector<std::uint8_t> data;
    std::vector<std::uint16_t> list;
    PmtObject object{};
    int capacity=64,depth=0;
    Fixture(unsigned n,unsigned mode):data(0x100+n*(sizeof(PmtNode)+64)){
        object.nodes=0x100;object.matrices=object.nodes+n*sizeof(PmtNode);object.meshes=0x80;
        std::memcpy(data.data()+0x18,&object,sizeof object);
        for(unsigned k=0;k<n;++k){
            PmtNode node{};node.flags=(k%3==0?0x11u:1u);node.radius=2+(k%7);
            node.centre[0]=float(int(k%37)-18);node.centre[1]=float(int(k%13)-6);node.centre[2]=-50-float(k%300);
            node.lod_bias=-2;node.child=-1;node.sibling=k+1==n?-1:int(k+1);node.matrix=-1;
            for(int l=0;l<4;++l)node.mesh[l]=k%17==0?-1:l;
            if(mode==1||mode==2||mode==3){
                node.matrix=int(k);
                std::array<float,16> m{1,0,0,0,0,1,0,0,0,0,1,0,float(k%5),0,-float(k%11),1};
                if(mode==2){const float scale=(k%8<4)?1.f:2.5f;m[0]=scale;m[5]=0.75f*scale;m[10]=1.25f*scale;}
                if(mode==3){m[0]=(k%9==0)?-0.f:1.f;m[4]=0.1f*float(k%4);m[10]=0.25f+float(k%8);}
                std::memcpy(data.data()+object.matrices+k*64,m.data(),64);
            }
            if(mode==4){ // three nested nodes, with parent siblings after the child
                if(k==0){node.child=1;node.sibling=3;node.flags|=0x40;}
                else if(k==1){node.child=2;node.sibling=-1;}
                else if(k==2)node.sibling=-1;
            }
            if(mode==5){list.push_back(std::uint16_t(n-1-k));}
            if(mode==6){node.radius=k%4==0?std::numeric_limits<float>::quiet_NaN():float(k%4);node.centre[2]=k%3==0?0.f:node.centre[2];}
            std::memcpy(data.data()+object.nodes+k*sizeof node,&node,sizeof node);
        }
        if(mode==5)list.push_back(0xffff);
    }
};
struct Result {
    PcRenderQueue opaque,alpha;
    std::array<std::uint8_t,64*64> arena{};
    std::array<std::uint32_t,64> flags{};
    std::ptrdiff_t offset{};int depth{},flag_depth{},lod{};unsigned calls{};
    std::string error;
};
Result run(const Fixture& f,bool reference){
    Result r;auto data=f.data;
    driving::PcMatrixStack matrix{{r.arena.data(),r.arena.size()},64*f.depth,f.depth,f.capacity};driving::pc_matrix_identity(matrix);
    matrix.current().putf(0x30,2);matrix.current().putf(0x34,-3);
    PcRenderView view{};
    const float v[]{1,0,0,0,0,1,0,0,0,0,1,0,-10,5,0,1};std::memcpy(view.view_95d860.data(),v,64);
    view.frustum_95bf40={-1,1,-1,1,1,200};
    view.planes_95bf58={{{1,0,1,0},{-1,0,1,0},{0,1,1,0},{0,-1,1,0}}};
    render_queues_reset_405160(r.opaque,r.alpha);
    PcModelBank bank{1,{data.data(),data.size()},1};
    PcRenderContext ctx{r.opaque,r.alpha,view,matrix,[&](unsigned id){return id==1?&bank:nullptr;}};
    ctx.lod_threshold_8999b8=10;
    driving::Bytes list{const_cast<std::uint16_t*>(f.list.data()),f.list.size()*2};
    vector_calls=0;
    try{(reference?reference_render_object_405360:render_object_405360)(ctx,0x10000,0,list,0,-1,0);}
    catch(const std::exception& e){r.error=e.what();}
    r.calls=vector_calls;r.offset=matrix.current_offset;r.depth=matrix.depth;
    r.flags=ctx.flag_stack_899560;r.flag_depth=ctx.flag_depth_8999a0;r.lod=ctx.lod_threshold_8999b8;
    if(r.error.empty())check(data==f.data,"node-list sibling restoration");
    return r;
}
void compare(const Fixture& f,unsigned expected=0){
    auto before=run(f,true),after=run(f,false);
    check(before.error==after.error,"same existing stack overflow exception");
    check(before.alpha.count==after.alpha.count,"same visibility and mesh count");
    check(before.alpha.entries==after.alpha.entries,"bit-identical queued entries, LOD and depth");
    check(before.alpha.matrix_count==after.alpha.matrix_count&&before.alpha.matrices==after.alpha.matrices,"bit-identical world matrices");
    check(before.arena==after.arena&&before.depth==after.depth&&before.offset==after.offset,"identical stack and scratch writes");
    check(before.flags==after.flags&&before.flag_depth==after.flag_depth&&before.lod==after.lod,"identical recursion and LOD state");
    check(after.calls<=before.calls,"no extra basis calculations");
    if(expected){check(after.calls==expected,"expected basis calculation count");std::printf("node radius: %u -> %u vector/sqrt calculations\n",before.calls,after.calls);}
}
int main(){
    compare(Fixture(512,0),1);
    compare(Fixture(512,1),1); // translations are irrelevant to radius
    compare(Fixture(512,2),128);
    compare(Fixture(512,3));
    compare(Fixture(40,4),1);
    compare(Fixture(512,5),1);
    compare(Fixture(512,6),1);
    for(unsigned mode=0;mode<7;++mode)for(unsigned n:{1u,2u,8u,37u,129u}){
        if(mode==4&&n<4)continue;
        Fixture f(n,mode);compare(f);
        f.capacity=2;compare(f);
        f.depth=1;compare(f);
    }
    std::printf("node radius: %u checks passed against previous Vita walk\n",checks);
}
