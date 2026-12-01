// Exact bounds and eliminated work, using synthetic and owned streamed PMTs.
#include "platform/pmt_bounds_task.hpp"
#include "support/pmt_node_bounds_reference.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <stdexcept>
using namespace outrun::platform;
namespace {
unsigned checks;
void check(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
void equal(const std::vector<float>& a,const std::vector<float>& b){
    check(a.size()==b.size()&&(!a.size()||!std::memcmp(a.data(),b.data(),a.size()*sizeof(float))),"Bounds differ from retained reference");
}
void synthetic(){
    using namespace pmt_records;
    PcPmtResources bank;bank.system.resize(0x600);std::vector<std::uint8_t> video(4u*70u*12u);bank.video=video.data();bank.video_size=video.size();
    auto bytes=bank.view();PmtObject object{};object.info=0x80;object.nodes=0x100;object.meshes=0x200;object.primitives=0x220;
    object.draws=0x240;object.ranges=0x280;object.groups=0x2a0;object.index_buffers=0x340;object.vertex_buffers=0x300;
    std::memcpy(bank.system.data()+0x18,&object,sizeof object);
    bytes.put32(object.info,object.nodes);bytes.put32(object.info+4,object.nodes+2u*sizeof(PmtNode));bytes.put32(object.info+8,object.meshes);
    PmtNode node{};node.flags=3;node.mesh[0]=0;node.mesh[1]=node.mesh[2]=node.mesh[3]=-1;
    std::memcpy(bank.system.data()+object.nodes,&node,sizeof node);node.matrix=41;node.radius=1234;
    std::memcpy(bank.system.data()+object.nodes+sizeof node,&node,sizeof node);
    const PmtMesh mesh{0,1};const PmtPrimitive primitive{0,{0,0},{1,0}};const PmtDraw draw{};const PmtRange range{4,0,2,0};
    PmtGroup group{};group.frames=4;group.vertex_bytes=70u*12u;group.stride=12;group.unknown04[5]=12;
    std::memcpy(bank.system.data()+object.meshes,&mesh,sizeof mesh);std::memcpy(bank.system.data()+object.primitives,&primitive,sizeof primitive);
    std::memcpy(bank.system.data()+object.draws,&draw,sizeof draw);std::memcpy(bank.system.data()+object.ranges,&range,sizeof range);
    std::memcpy(bank.system.data()+object.groups,&group,sizeof group);
    bytes.put32(object.index_buffers,0x360);bytes.put32(0x364,0x380);
    const std::uint16_t indices[]{65,65,1,1,0,0};std::memcpy(bank.system.data()+0x380,indices,sizeof indices);
    for(unsigned frame=0;frame<4;++frame){
        const auto record=0x400u+frame*8u;bytes.put32(object.vertex_buffers+frame*4u,record);bytes.put32(record+4u,frame*group.vertex_bytes);
        for(unsigned index=0;index<70;++index){const float position[]{float(frame+index),float(index%3),-float(index%5)};
            std::memcpy(video.data()+frame*group.vertex_bytes+index*12u,position,12);}
    }
    for(unsigned mutation=0;mutation<4;++mutation){
        if(mutation==1)bytes.putf(object.nodes+sizeof(PmtNode)+4,1.f);
        if(mutation==2){const float nan=std::numeric_limits<float>::quiet_NaN();std::memcpy(video.data(),&nan,4);}
        if(mutation==3){const float negative_zero=-0.f;std::memcpy(video.data()+12,&negative_zero,4);}
        const auto expected=test_reference::node_bounds(bank,0x18);
        for(unsigned quota:{1u,7u,4096u}){
            PmtBoundsTask optimized(bank,0x18),reference(bank,0x18,false);
            check(!optimized.step(0)&&optimized.last_work()==0,"Zero quota does work");
            while(!optimized.step(quota))check(optimized.last_work()<=quota,"Optimized step exceeds quota");
            while(!reference.step(quota))check(reference.last_work()<=quota,"Reference step exceeds quota");
            equal(optimized.take(),expected);equal(reference.take(),expected);
            check(reference.vertex_evaluations()==48,"Reference covers both nodes and four frames");
            if(!mutation){
                check(optimized.reused_nodes()==1&&optimized.evaluated_nodes()==1,"Repeated local geometry is not reused");
                check(optimized.vertex_evaluations()==16&&optimized.duplicate_vertices()==8,"Small indices deduplicate while indices 64+ retain calculation");
            }else check(optimized.reused_nodes()==0,"Changed centre reused a stale bound");
        }
    }
}
}
int main(int argc,char** argv){try{
    synthetic();std::uint64_t references=0,evaluations=0,original=0,reused=0,nodes=0,banks=0;
    if(argc>1&&std::strcmp(argv[1],"--stream")==0)for(;;){
        std::uint32_t size=0;const auto read=std::fread(&size,1,4,stdin);if(!read&&std::feof(stdin))break;
        check(read==4&&size>=16&&size<=128u*1024u*1024u,"Invalid stream size");
        std::vector<std::uint8_t> archive(size);check(std::fread(archive.data(),1,size,stdin)==size,"Truncated archive");
        const outrun::driving::Bytes input(archive.data(),archive.size());const auto system=input.u32(8),video=input.u32(12);
        check(16ull+system+video<=size,"Invalid archive sections");
        PcPmtResources bank;bank.system.assign(archive.begin()+16,archive.begin()+16+system);bank.video=archive.data()+16+system;bank.video_size=video;
        for(unsigned object=0;object<input.u32(20);++object){
            const auto offset=0x18u+object*0x3cu;const auto expected=test_reference::node_bounds(bank,offset);
            PmtBoundsTask optimized(bank,offset),reference(bank,offset,false);
            while(!optimized.step(4096))check(optimized.last_work()<=4096,"Owned step exceeds quota");
            while(!reference.step(4096))check(reference.last_work()<=4096,"Owned reference step exceeds quota");
            references+=optimized.index_references();evaluations+=optimized.vertex_evaluations();original+=reference.vertex_evaluations();
            reused+=optimized.reused_nodes();nodes+=expected.size();equal(optimized.take(),expected);equal(reference.take(),expected);
        }
        ++banks;
    }
    std::printf("PMT bounds work: %u checks; %llu banks; %llu exact radii; %llu reused nodes; %llu optimized index references; %llu vertex evaluations versus %llu original\n",checks,
        (unsigned long long)banks,(unsigned long long)nodes,(unsigned long long)reused,(unsigned long long)references,(unsigned long long)evaluations,(unsigned long long)original);
    return 0;
}catch(const std::exception& error){std::fprintf(stderr,"FAIL: %s\n",error.what());return 1;}}
