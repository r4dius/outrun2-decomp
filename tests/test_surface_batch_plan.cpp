// Ordered packet compatibility, original strip parity and failure atomicity.
#include "platform/pc_surface_batch_plan.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
namespace {int allocation_failure=-1;}
void* operator new(std::size_t size){
    if(allocation_failure>=0&&allocation_failure--==0)throw std::bad_alloc();
    if(auto* result=std::malloc(size?size:1))return result;throw std::bad_alloc();
}
void operator delete(void* value)noexcept{std::free(value);}
void operator delete(void* value,std::size_t)noexcept{std::free(value);}
using namespace outrun::platform;
namespace {
unsigned checks;
void check(bool value,const char* message){++checks;if(!value){std::fprintf(stderr,"surface planner: %s\n",message);std::exit(1);}}
using Word=std::uint32_t;
struct Fixture {
    std::array<Word,256> render{};
    std::array<std::array<Word,14>,16> sampler{};
    std::array<std::array<Word,33>,8> stage{};
    std::array<Word,16> textures{};
    std::array<std::array<Word,4>,8> ps{};
    std::array<std::array<Word,4>,256> vs{};
    std::vector<Word> vertex{0xfffe0101u,1,0x800f0000u,0xa0e40007u,2,0x800f0000u,0x80e40000u,0xa0e40025u,
        20,0xc00f0000u,0x90e40000u,0xa0e40040u,2,0xd00f0000u,0x80e40000u,0xa0e40014u,0xffff};
    std::vector<Word> pixel{0xffff0101u,1,0x800f0000u,0x90e40000u,0xffff};
    std::vector<Word> declaration{0,0x01020000u,0xff,0x00110000u};
    std::vector<std::uint16_t> indices;
    Fixture(){
        render[8]=3;render[9]=2;render[195]=0xb3000000u;textures[0]=100;
        sampler[0][1]=1;sampler[0][2]=1;sampler[0][8]=0xffffffffu;
        for(unsigned reg=0;reg<256;++reg)for(unsigned k=0;k<4;++k)vs[reg][k]=0x3f000000u+reg*4u+k;
        for(unsigned range=0;range<6;++range)for(unsigned i=0;i<163;++i)indices.push_back(std::uint16_t((i+range*3)%63));
        for(unsigned range=0;range<6;++range){indices[range*163+7]=indices[range*163+6];indices[range*163+8]=indices[range*163+6];}
    }
    PcSurfaceDrawView draw(unsigned number=0){
        const auto range=number%6;PcSurfaceDrawView result;
        result.context=73;result.state={&render,&sampler,&stage,&textures,ps.data(),vs.data()};
        result.vertex_tokens={vertex.data(),vertex.size()};result.pixel_tokens={pixel.data(),pixel.size()};result.declaration_words={declaration.data(),declaration.size()};
        result.vertex_buffers={10,11,12,13};result.vertex_bytes=378*36;result.index_buffer=14;result.vertex_shader=15;result.pixel_shader=16;result.declaration=17;
        result.vertex_signature=103;result.pixel_signature=1;result.original_indices=reinterpret_cast<const std::uint8_t*>(indices.data());result.original_index_bytes=indices.size()*2u;
        result.range={int(range*63),378u-range*63u,range*163,161};result.frame0=number%4;result.frame1=(number+1)%4;result.transport_supported=true;return result;
    }
    void material(unsigned slot){textures[0]=100+slot;sampler[0][2]=slot?3u:1u;}
};
struct Snapshot {
    PcSurfaceBatch packet;
    std::vector<PcSurfaceRecord> records;
    std::vector<PcSurfaceRange> ranges;
    std::vector<Word> indices;
    explicit Snapshot(const PcSurfaceBatchPlan& plan):packet(plan.packet()),records(packet.records,packet.records+packet.record_count),
        ranges(packet.ranges,packet.ranges+packet.record_count),indices(packet.encoded_indices,packet.encoded_indices+packet.index_count){}
    void unchanged(const PcSurfaceBatchPlan& plan)const{
        const auto p=plan.packet();
        check(p.record_count==packet.record_count&&p.index_count==packet.index_count&&p.textures==packet.textures&&p.samplers==packet.samplers&&
            !std::memcmp(p.records,records.data(),records.size()*sizeof(PcSurfaceRecord))&&
            !std::memcmp(p.ranges,ranges.data(),ranges.size()*sizeof(PcSurfaceRange))&&
            !std::memcmp(p.encoded_indices,indices.data(),indices.size()*sizeof(Word)),"Rejected append modified the accepted packet");
    }
};
void constant_reads(){
    const Word unlit[]{0xfffe0101,1,0xc00f0000,0x90e40000,0xffff},eye[]{0xfffe0101,1,0xc00f0000,0xa0e40011,0xffff};
    const Word relative[]{0xfffe0101,1,0xc00f0000,0xa0e42000,0xffff},matrix[]{0xfffe0101,20,0xc00f0000,0x90e40000,0xa0e40023,0xffff};
    const Word comment[]{0xfffe0101,0x0001fffe,0xa0e40011,1,0xc00f0000,0x90e40000,0xffff};
    check(pc_object_constant_usage(unlit,std::size(unlit))==0,"Unlit object mask changed");
    check(pc_object_constant_usage(eye,std::size(eye))==1,"Eye object mask changed");
    check(pc_object_constant_usage(relative,std::size(relative))==0xff,"Relative object mask is not conservative");
    check(pc_object_constant_usage(matrix,std::size(matrix))==6,"Matrix object mask changed");
    check(pc_object_constant_usage(comment,std::size(comment))==0,"Comments incorrectly consume constants");
    const auto usage=pc_vertex_constant_usage(matrix,std::size(matrix));
    check(usage.known&&usage.uses(35)&&usage.uses(36)&&usage.uses(37)&&usage.uses(38)&&!usage.uses(39),"Matrix rows missing from full read set");
    auto unsupported=pc_vertex_constant_usage(relative,std::size(relative));check(!unsupported.known&&unsupported.uses(0)&&unsupported.uses(255),"Unknown read set does not retain all constants");
    const Word last[]{0xfffe0101,1,0xc00f0000,0xa0e400ff,0xffff};check(pc_vertex_constant_usage(last,std::size(last)).uses(255),"High constant register missing");
    const Word invalid_matrix[]{0xfffe0101,20,0xc00f0000,0x90e40000,0xa0e400ff,0xffff};check(!pc_vertex_constant_usage(invalid_matrix,std::size(invalid_matrix)).known,"Out-of-range matrix constants accepted");
    check(!pc_vertex_constant_usage(nullptr,0).known&&!pc_vertex_constant_usage(eye,std::size(eye)-1).known,"Truncated shader accepted");
}
void ordered_packet(){
    Fixture fixture;PcSurfaceBatchPlan plan;
    for(unsigned draw=0;draw<51;++draw){
        fixture.material(draw%2);fixture.vs[11][0]=draw;fixture.vs[7][0]=0x3f000000u+draw;fixture.vs[37][1]=0x80000000u+draw;
        fixture.vs[64][0]=0x7fc00000u+draw;fixture.vs[67][3]=draw;
        const auto before_vs=fixture.vs;const auto before_sampler=fixture.sampler;const auto before_textures=fixture.textures;
        check(plan.append(fixture.draw(draw)),"Compatible material/animation/transform sequence rejected");
        check(fixture.vs==before_vs&&fixture.sampler==before_sampler&&fixture.textures==before_textures,"Planner modified the caller's logical mirror");
    }
    check(plan.ready()&&plan.size()==51&&plan.material_count()==2,"Ordered family count differs");const auto packet=plan.packet();
    check(packet.textures==std::array<Word,2>{100,101}&&packet.samplers[0][2]==1&&packet.samplers[1][2]==3,"Two complete texture/sampler variants not retained");
    check(packet.index_count==51u*163u+50u,"Strip boundary index count differs");
    std::size_t out=0;unsigned parity=0;std::array<Word,2> prior{};
    for(unsigned draw=0;draw<51;++draw){
        if(draw){check(packet.encoded_indices[out++]==PcSurfaceBatch::Restart,"Missing draw boundary restart");parity=0;}
        const auto range=draw%6;check(packet.records[draw].frame0==draw%4&&packet.records[draw].frame1==(draw+1)%4&&packet.records[draw].material==draw%2&&packet.records[draw].reserved==0,"Per-draw animation/material transport differs");
        check(packet.ranges[draw].base_vertex==int(range*63)&&packet.ranges[draw].start==range*163&&packet.ranges[draw].primitives==161,"Original fallback ranges changed");
        Word bits;std::memcpy(&bits,packet.records[draw].wvp.data(),4);check(bits==0x7fc00000u+draw,"NaN transform payload bits changed");
        for(unsigned index=0;index<163;++index){
            const auto encoded=packet.encoded_indices[out++],absolute=encoded&(PcSurfaceBatch::MaxVertices-1u);
            check(encoded>>PcSurfaceBatch::VertexBits==draw&&absolute==range*63u+fixture.indices[range*163+index],"An original strip index was removed/reordered/truncated");
            if(index>=2){
                const auto a=range*63u+fixture.indices[range*163+index-2],b=range*63u+fixture.indices[range*163+index-1];
                check((parity&1?prior[1]:prior[0])==(parity&1?b:a)&&(parity&1?prior[0]:prior[1])==(parity&1?a:b),"Strip winding/parity changed across restart");++parity;
            }
            prior[0]=prior[1];prior[1]=absolute;
        }
    }
    check(out==packet.index_count,"Encoded packet tail differs");
    plan.clear();check(!plan.ready()&&plan.size()==0&&plan.packet().record_count==0,"Clear retains stale source bindings");
    check(plan.append(fixture.draw()),"One-material first draw rejected");const auto single=plan.packet();
    check(single.textures[0]==single.textures[1]&&single.samplers[0]==single.samplers[1],"One-material packet lacks complete second descriptor");
}
void incompatible_packets(){
    for(unsigned mutation=0;mutation<25;++mutation){
        Fixture fixture;PcSurfaceBatchPlan plan;check(plan.append(fixture.draw()),"Initial draw rejected");fixture.material(1);check(plan.append(fixture.draw(1)),"Second material rejected");
        const Snapshot before(plan);auto next=fixture.draw(2);using Reject=PcSurfaceBatchPlan::Rejection;Reject reason=Reject::SharedState;
        switch(mutation){
        case 0:fixture.vs[20][0]^=1;reason=Reject::SharedConstants;break;
        case 1:fixture.ps[0][0]^=1;break;
        case 2:fixture.render[195]^=1;break;
        case 3:fixture.render[175]^=1;break;
        case 4:fixture.textures[1]=7;break;
        case 5:fixture.sampler[1][2]=3;break;
        case 6:fixture.stage[0][7]=4;break;
        case 7:fixture.textures[0]=102;reason=Reject::MaterialLimit;break;
        case 8:fixture.sampler[0][8]=0;reason=Reject::MaterialLimit;break;
        case 9:fixture.vertex[15]^=1;reason=Reject::ContextOrProgram;break;
        case 10:next.context++;reason=Reject::ContextOrProgram;break;
        case 11:fixture.declaration[1]^=1;reason=Reject::ContextOrProgram;break;
        case 12:next.query_active=true;reason=Reject::Geometry;break;
        case 13:next.palette=2;reason=Reject::Geometry;break;
        case 14:next.fvf=0x252;reason=Reject::Geometry;break;
        case 15:next.vertex_offsets[0]=1;reason=Reject::Geometry;break;
        case 16:next.morph=1;reason=Reject::Geometry;break;
        case 17:next.transport_supported=false;reason=Reject::Geometry;break;
        case 18:next.wireframe=true;reason=Reject::Geometry;break;
        case 19:fixture.indices[next.range.start]=0xffff;reason=Reject::Indices;break;
        case 20:next.range.base_vertex=-1;reason=Reject::Indices;break;
        case 21:next.original_index_bytes=2;reason=Reject::Indices;break;
        case 22:next.vertex_buffers[3]=999;reason=Reject::ContextOrProgram;break;
        case 23:next.viewport[0]=1;reason=Reject::ContextOrProgram;break;
        case 24:next.state.vertex_constants=nullptr;reason=Reject::Geometry;break;
        }
        check(!plan.append(next)&&plan.last_rejection==reason,"Incompatible state accepted or rejection attributed incorrectly");before.unchanged(plan);
    }
    Fixture fixture;PcSurfaceBatchPlan plan;fixture.vertex[3]|=0x2000;
    check(!plan.append(fixture.draw())&&plan.last_rejection==PcSurfaceBatchPlan::Rejection::Program&&plan.size()==0,"Relative source addressing accepted");
    fixture=Fixture{};fixture.vs[20][0]=0x7fc00001;check(plan.append(fixture.draw()),"Shared NaN anchor rejected");fixture.vs[11][0]=0x7fc00002;
    check(plan.append(fixture.draw(1)),"Unused NaN register must not split a run");fixture.vs[20][0]=0x7fc00002;
    check(!plan.append(fixture.draw(2))&&plan.last_rejection==PcSurfaceBatchPlan::Rejection::SharedConstants,"Shared NaN payload change ignored");
    plan.clear();fixture=Fixture{};fixture.vs[20][0]=0;check(plan.append(fixture.draw()),"Shared zero anchor rejected");fixture.vs[20][0]=0x80000000u;
    check(!plan.append(fixture.draw(1)),"Shared signed-zero bits ignored");
}
void packet_capacity(){
    Fixture fixture;PcSurfaceBatchPlan plan;
    for(unsigned i=0;i<PcSurfaceBatch::MaxRecords;++i)check(plan.append(fixture.draw(i)),"Maximum record packet split early");
    const Snapshot before(plan);check(!plan.append(fixture.draw())&&plan.last_rejection==PcSurfaceBatchPlan::Rejection::RecordLimit,"Record overflow accepted");before.unchanged(plan);
}
void allocation_fallback(){
    Fixture fixture;unsigned failures=0;
    for(int operation=0;operation<10;++operation){
        PcSurfaceBatchPlan plan;allocation_failure=operation;const bool accepted=plan.append(fixture.draw());allocation_failure=-1;
        if(!accepted){++failures;check(plan.last_rejection==PcSurfaceBatchPlan::Rejection::Allocation&&plan.size()==0,"First-draw allocation failure retains a partial packet");}
    }
    check(failures>=5,"Allocation-failure coverage missed anchor/container operations");
    for(unsigned prefix:{24u,64u})for(int operation=0;operation<(prefix==64?2:1);++operation){
        PcSurfaceBatchPlan plan;for(unsigned i=0;i<prefix;++i)check(plan.append(fixture.draw(i)),"Allocation-fallback prefix rejected");
        const Snapshot before(plan);allocation_failure=operation;const bool accepted=plan.append(fixture.draw(prefix));allocation_failure=-1;
        check(!accepted&&plan.last_rejection==PcSurfaceBatchPlan::Rejection::Allocation,"Growth allocation failure was not reported");before.unchanged(plan);
    }
}
}
int main(){constant_reads();ordered_packet();incompatible_packets();packet_capacity();allocation_fallback();std::printf("surface planner: %u exact compatibility/index/transport/fallback checks passed\n",checks);}
