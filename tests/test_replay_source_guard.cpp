#include "platform/pc_replay_source_guard.hpp"
#include <cstdlib>
#include <cstdio>
#include <new>
#include <stdexcept>
static bool forbid_new=false;
static unsigned checks=0,allocations=0,expected_allocation_rejections=0;
void* operator new(std::size_t n){if(forbid_new){++allocations;throw std::bad_alloc();}if(void* p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete[](void* p)noexcept{std::free(p);}
void check(bool ok){++checks;if(!ok){std::fprintf(stderr,"check %u failed\n",checks);std::abort();}}
using namespace outrun::platform;
using namespace outrun::platform::ordinary_replay;
void put(PcPmtResources& b,U at,U word){std::memcpy(b.system.data()+at,&word,4);}
template<class T> void put_record(PcPmtResources& b,U at,const T& v){std::memcpy(b.system.data()+at,&v,sizeof v);}
void typed_source_tests(){
    using namespace pmt_records;
    PcPmtResources b;b.system.resize(4096);b.object_count_0c=1;b.object_table_20=20;b.texture_table_24=1200;
    PmtObject o{};o.info=128;o.nodes=256;o.matrices=384;o.meshes=512;o.primitives=544;o.draws=576;o.ranges=640;
    o.groups=704;o.materials=768;o.colours=864;o.index_buffers=1024;o.vertex_buffers=1040;o.shader_records=1120;put_record(b,24,o);
    put(b,128,256);put(b,132,384);put(b,136,512);put(b,128+0x2c,1);put(b,128+0x30,1);
    PmtNode node{};node.flags=0x2a;node.animation=16;node.matrix=0;node.mesh[0]=0;put_record(b,256,node);
    node.animation=18;node.matrix=1;put_record(b,312,node);
    PmtMesh mesh{0,1};put_record(b,512,mesh);PmtPrimitive prim{};prim.draws[1]=1;put_record(b,544,prim);
    PmtDraw draw{};put_record(b,576,draw);PmtRange range{5,0,6,0};put_record(b,640,range);
    PmtGroup group{};group.frames=4;group.vertex_bytes=360;group.unknown20=0x152;group.stride=36;group.unknown28=2;put_record(b,704,group);
    PmtMaterial material{};material.layer[0].texture=1;material.layer[1].texture=material.layer[2].texture=~0u;put_record(b,768,material);
    put(b,1024,21);for(U i=0;i<4;++i)put(b,1040+i*4,11+i);PmtShaderRecord shader{};shader.vertex_shader=7;shader.declaration=8;put_record(b,1120,shader);
    put(b,1200,1220);put(b,1224,99);
    SourceBankRefs proof;check(capture_coastal_dependencies(proof,219,b,24));auto lookup=[&](U){return &b;};
    forbid_new=true;check(proof.reacquire_and_match(lookup)==&b);forbid_new=false;
    for(U at:{24u,128u,172u,176u,256u,312u,384u,448u,512u,544u,576u,640u,704u,768u,864u,1024u,1040u,1052u,1120u,1200u,1224u}){
        b.system[at]^=1;check(!proof.reacquire_and_match(lookup));b.system[at]^=1;}
    b.system[3000]^=1;check(proof.reacquire_and_match(lookup)==&b); // Unconsumed bytes are not scanned.
    auto broken=b;put(broken,132,0xffffffffu);SourceBankRefs invalid;check(!capture_coastal_dependencies(invalid,219,broken,24));
    auto relocated=b;auto relocated_object=o;relocated_object.matrices=1408;relocated_object.meshes=368;
    put_record(relocated,24,relocated_object);put_record(relocated,368,mesh);put(relocated,132,1408);put(relocated,136,368);
    SourceBankRefs relocated_proof;check(pmt_node_count(relocated.system.data(),relocated.system.size(),relocated_object)==2);
    check(capture_coastal_dependencies(relocated_proof,219,relocated,24));
    check(relocated_proof.reacquire_and_match([&](U){return &relocated;})==&relocated);
    relocated.system[1408]^=1;check(!relocated_proof.reacquire_and_match([&](U){return &relocated;}));relocated.system[1408]^=1;
    relocated.system[368]^=1;check(!relocated_proof.reacquire_and_match([&](U){return &relocated;}));relocated.system[368]^=1;
    auto invalid_extent=relocated_object;invalid_extent.meshes=0xffffffffu;put_record(relocated,24,invalid_extent);
    SourceBankRefs bad_extent;check(!capture_coastal_dependencies(bad_extent,219,relocated,24));
    forbid_new=true;bool threw=false;try{SourceBankRefs allocation;allocation.begin(219,b);allocation.retain(b,24,60);}catch(const std::bad_alloc&){threw=true;}
    forbid_new=false;check(threw);++expected_allocation_rejections;
    check(allocations==expected_allocation_rejections);
}
void source_tests(){
    PcPmtResources bank;bank.system.resize(512);std::array<std::uint8_t,128> original{};
    bank.source=original.data();bank.source_bytes=original.size();bank.video=original.data()+32;bank.video_size=96;
    bank.object_count_0c=6;bank.object_table_20=20;bank.texture_table_24=24;bank.texture_records_04=40;
    put(bank,24,64);put(bank,68,123);put(bank,128,456);
    SourceBankRefs proof;proof.begin(219,bank);check(proof.retain(bank,128,64));check(proof.retain_texture_slot(bank,1));
    unsigned calls=0;auto lookup=[&](U id)->const PcPmtResources*{++calls;check(id==219);return &bank;};
    forbid_new=true;check(proof.reacquire_and_match(lookup)==&bank);forbid_new=false;check(calls==1);
    for(U at=128;at<192;++at){bank.system[at]^=1;check(!proof.reacquire_and_match(lookup));bank.system[at]^=1;}
    put(bank,24,96);check(!proof.reacquire_and_match(lookup));put(bank,24,64);
    put(bank,68,999);check(!proof.reacquire_and_match(lookup));put(bank,68,123);
    ++bank.object_count_0c;check(!proof.reacquire_and_match(lookup));--bank.object_count_0c;
    ++bank.source_bytes;check(!proof.reacquire_and_match(lookup));--bank.source_bytes;
    ++bank.video_size;check(!proof.reacquire_and_match(lookup));--bank.video_size;
    ++bank.texture_records_04;check(!proof.reacquire_and_match(lookup));--bank.texture_records_04;
    PcPmtResources replacement=bank;check(!proof.reacquire_and_match([&](U){return &replacement;}));
    check(!proof.reacquire_and_match([](U)->const PcPmtResources*{return nullptr;}));
    check(!proof.reacquire_and_match([](U)->const PcPmtResources*{throw 17;}));
    // Release the old owner completely; matcher may compare an identity value
    // but must never follow it before obtaining the current provider result.
    auto old=std::make_unique<PcPmtResources>(bank);SourceBankRefs dead;dead.begin(219,*old);check(dead.retain(*old,128,4));old.reset();
    check(!dead.reacquire_and_match([&](U){return &replacement;}));
    SourceBankRefs invalid;invalid.begin(219,bank);check(!invalid.retain(bank,0xfffffffeu,8));check(!invalid.reacquire_and_match(lookup));
    SourceBankRefs empty;empty.begin(219,bank);check(!empty.reacquire_and_match(lookup));
    ColourKey keys[]{{1,148,0},{1,149,0}};bool alternate=false;unsigned seen=0;
    auto colour=[&](U,U,U,U& out){++seen;out=alternate?777u:~0u;return true;};
    forbid_new=true;check(fresh_no_alternatives(keys,2,colour));forbid_new=false;check(seen==2);
    alternate=true;check(!fresh_no_alternatives(keys,2,colour));
    check(!fresh_no_alternatives(keys,2,[](U,U,U,U&)->bool{throw 1;}));
    check(!fresh_no_alternatives(keys,17,colour));check(allocations==0);
}
int main(){source_tests();typed_source_tests();std::printf("Replay source guard: %u checks; expected allocation rejections=%u; unexpected allocations=%u\n",checks,expected_allocation_rejections,allocations-expected_allocation_rejections);}
