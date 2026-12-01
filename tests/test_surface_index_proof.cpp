// Exact immutable-source proofs and ordinary/proved planner equivalence.
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <new>
#include <type_traits>
#include <vector>
namespace {int allocation_failure=-1;std::uint64_t source_reads{};}
void* operator new(std::size_t size){
    if(allocation_failure>=0&&allocation_failure--==0)throw std::bad_alloc();
    if(auto* p=std::malloc(size?size:1))return p;throw std::bad_alloc();
}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}
std::uint16_t surface_index_test_read(const std::uint8_t* p){++source_reads;std::uint16_t n;std::memcpy(&n,p,2);return n;}
#define OR2_SURFACE_INDEX_TEST_READ surface_index_test_read
#include "platform/pc_surface_batch_plan.hpp"
using namespace outrun::platform;
namespace {
unsigned checks;
void check(bool value,const char* message){++checks;if(!value){std::fprintf(stderr,"range proof: %s\n",message);std::exit(1);}}
using Word=std::uint32_t;
struct CountingRead {
    std::uint64_t& reads;
    std::uint16_t operator()(const std::uint8_t* p)const{++reads;std::uint16_t n;std::memcpy(&n,p,2);return n;}
};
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
    PcSurfaceIndexSource source()const{return {this,reinterpret_cast<const std::uint8_t*>(indices.data()),indices.size()*2u,14,378,7};}
    void material(unsigned slot){textures[0]=100+slot;sampler[0][2]=slot?3u:1u;}
};
struct PacketCopy {
    PcSurfaceBatch packet;
    std::vector<PcSurfaceRecord> records;
    std::vector<PcSurfaceRange> ranges;
    std::vector<Word> indices;
    template<class Plan>explicit PacketCopy(const Plan& plan):packet(plan.packet()),records(packet.records,packet.records+packet.record_count),
        ranges(packet.ranges,packet.ranges+packet.record_count),indices(packet.encoded_indices,packet.encoded_indices+packet.index_count){}
    template<class Plan>void compare(const Plan& plan)const{
        const auto p=plan.packet();
        check(p.record_count==packet.record_count&&p.index_count==packet.index_count&&p.textures==packet.textures&&p.samplers==packet.samplers,"Packet counts/materials changed");
        check(p.vertex_buffers==packet.vertex_buffers&&p.vertex_offsets==packet.vertex_offsets&&p.vertex_bytes==packet.vertex_bytes&&
            p.stride==packet.stride&&p.index_buffer==packet.index_buffer&&p.vertex_shader==packet.vertex_shader&&p.pixel_shader==packet.pixel_shader&&
            p.declaration==packet.declaration&&p.vertex_signature==packet.vertex_signature&&p.pixel_signature==packet.pixel_signature,"Shared packet handles changed");
        check(!std::memcmp(p.records,records.data(),records.size()*sizeof(PcSurfaceRecord)),"Record bits changed");
        check(!std::memcmp(p.ranges,ranges.data(),ranges.size()*sizeof(PcSurfaceRange)),"Original fallback ranges changed");
        check(!std::memcmp(p.encoded_indices,indices.data(),indices.size()*4u),"Strip indices/restarts/parity changed");
    }
};
void opaque_exact_keys(){
    static_assert(!std::is_aggregate_v<PcSurfaceIndexProof>);
    static_assert(!std::is_copy_constructible_v<PcSurfaceIndexProofSet>&&!std::is_move_constructible_v<PcSurfaceIndexProofSet>);
    Fixture f;PcSurfaceIndexProofSet set;auto source=f.source();auto range=f.draw().range;std::uint64_t reads=0;
    set.begin(source,true);auto proof=set.prove(source,range,CountingRead{reads});
    check(proof.valid_for(source,range)&&reads==163&&set.cached_ranges()==1,"First range was not fully proved");
    auto duplicate=set.prove(source,range,CountingRead{reads});
    check(duplicate.valid_for(source,range)&&reads==163,"Exact immutable range was rescanned");
    for(unsigned change=0;change<10;++change){auto other=source;auto r=range;
        switch(change){
        case 0:other.owner=&set;break;case 1:other.indices+=2;break;case 2:--other.bytes;break;
        case 3:++other.index_buffer;break;case 4:--other.vertices;break;case 5:++other.revision;break;
        case 6:++r.base_vertex;break;case 7:--r.vertices;break;case 8:++r.start;break;case 9:--r.primitives;break;
        }
        check(!proof.valid_for(other,r),"Changed source/range field reused another exact proof");
        if(change<6){const auto before=reads;check(!set.prove(other,r,CountingRead{reads}).valid_for(other,r)&&reads==before,"Mismatched source scope performed a read or issued proof");}
        set.begin(other,true);auto fresh=set.prove(other,r,CountingRead{reads});
        check(!proof.valid_for(source,range),"Run reset retained a stale proof");
        check(fresh.valid_for(other,r)==surface_index_detail::validate(other,r,surface_index_detail::Read16{}),"New exact scope differs from full validation");
        set.begin(source,true);proof=set.prove(source,range,CountingRead{reads});
    }
    set.end();check(!proof.valid_for(source,range),"End retained proof authority");
    set.begin(source,false);const auto before=reads;
    check(!set.prove(source,range,CountingRead{reads}).valid_for(source,range)&&reads==before,"Missing immutable capability issued proof");
    check(surface_index_detail::validate(source,range,CountingRead{reads})&&reads==before+163,"No-capability fallback did not fully validate");
    check(surface_index_detail::validate(source,range,CountingRead{reads})&&reads==before+326,"No-capability fallback cached untrusted contents");
}
void malformed_sources(){
    for(unsigned change=0;change<17;++change){Fixture f;PcSurfaceIndexProofSet set;auto source=f.source();auto r=f.draw().range;
        switch(change){case 0:source.owner=nullptr;break;case 1:source.indices=nullptr;break;case 2:source.index_buffer=0;break;
        case 3:source.vertices=0;break;case 4:source.vertices=513;break;case 5:r.base_vertex=-1;break;
        case 6:r.vertices=0;break;case 7:r.vertices=379;break;case 8:r.primitives=0;break;
        case 9:r.start=std::numeric_limits<Word>::max();break;case 10:r.primitives=std::numeric_limits<Word>::max();break;
        case 11:source.bytes=325;break;case 12:r.base_vertex=378;break;
        case 13:f.indices[0]=std::uint16_t(r.vertices);break;case 14:f.indices[162]=std::uint16_t(r.vertices);break;
        case 15:f.indices[162]=0xffff;break;case 16:r.base_vertex=1;r.vertices=378;break;}
        std::uint64_t reads=0;set.begin(source,true);auto proof=set.prove(source,r,CountingRead{reads});
        check(!proof.valid_for(source,r)&&set.cached_ranges()==0,"Malformed source issued cached proof");
        check(reads==((change==13)?1u:(change==14||change==15)?163u:0u),"Bounds or final-index validation read count differs");
    }
    Fixture f;PcSurfaceIndexProofSet set;auto source=f.source();auto r=f.draw().range;set.begin(source,true);auto old=set.prove(source,r);
    set.end();f.indices[162]=0xffff;set.begin(source,true);
    check(!old.valid_for(source,r)&&!set.prove(source,r).valid_for(source,r),"In-place edit after capability revocation retained proof");
}
void bounded_cache(){
    Fixture f;PcSurfaceIndexProofSet set;auto source=f.source();set.begin(source,true);std::uint64_t reads=0;
    auto r=f.draw().range;r.primitives=1;
    for(unsigned i=0;i<20;++i){r.start=i*3;check(set.prove(source,r,CountingRead{reads}).valid_for(source,r),"Cache overflow rejected valid range");}
    check(set.cached_ranges()==16&&reads==60,"Proof cache was not bounded at sixteen ranges");
    r.start=0;auto first=set.prove(source,r,CountingRead{reads});check(first.valid_for(source,r)&&reads==60,"Overflow evicted a live cached range");
    r.start=57;check(set.prove(source,r,CountingRead{reads}).valid_for(source,r)&&reads==63,"Uncached overflow range skipped full validation");
    check(set.prove(source,r,CountingRead{reads}).valid_for(source,r)&&reads==66,"Uncached overflow range was silently retained");
}
void exact_packet_and_read_counts(){
    Fixture f;PcSurfaceBatchPlan ordinary,proven,raw;
    PcSurfaceIndexProofSet set;const auto source=f.source();set.begin(source,true);
    std::uint64_t preflight=0,baseline_preflight=0,fast_encoding=0,raw_validation_and_encoding=0;
    for(unsigned number=0;number<51;++number){
        f.material(number%2);f.vs[7][0]=0x3f000000u+number;f.vs[37][1]=0x80000000u+number;
        f.vs[64][0]=0x7fc00000u+number;f.vs[67][3]=number;const auto draw=f.draw(number);
        check(surface_index_detail::validate(source,draw.range,CountingRead{baseline_preflight}),"Ordinary preflight fixture invalid");
        const auto proof=set.prove(source,draw.range,CountingRead{preflight});
        check(proof.valid_for(source,draw.range)&&ordinary.append(draw),"Ordinary full-state append rejected");
        const auto before=source_reads;check(proven.append(draw,source,proof),"Proved first/full-state append rejected");fast_encoding+=source_reads-before;
        PacketCopy(ordinary).compare(proven);
    }
    check(preflight==6u*163u&&baseline_preflight==51u*163u&&fast_encoding==51u*163u,"Unique proof plus one encoding pass count differs");
    for(unsigned i=0;i<51;++i){f.material(i%2);const auto before=source_reads;check(raw.append(f.draw(i)),"Raw reference append failed");raw_validation_and_encoding+=source_reads-before;}
    check(raw_validation_and_encoding==2u*baseline_preflight,"Untrusted planner path lost its validation/encoding reads");
    const auto baseline_reads=baseline_preflight+raw_validation_and_encoding,fast_reads=preflight+fast_encoding;
    check(baseline_reads==24939&&fast_reads==9291,"Read-count arithmetic changed");
    std::printf("synthetic 51-record/six-range run: baseline %llu source reads, proof+encoding %llu; no timing claim\n",
        static_cast<unsigned long long>(baseline_reads),static_cast<unsigned long long>(fast_reads));
    const auto p=proven.packet();std::size_t at=0;
    for(unsigned draw=0;draw<p.record_count;++draw){if(draw)check(p.encoded_indices[at++]==PcSurfaceBatch::Restart,"Restart removed");
        for(unsigned i=0;i<163;++i){const auto source_index=f.indices[(draw%6)*163+i];
            check(p.encoded_indices[at++]==((draw<<9)|((draw%6)*63+source_index)),"Authored degenerate or strip parity changed");}}
}
void proof_does_not_authorize_state(){
    for(unsigned change=0;change<13;++change){Fixture f;auto source=f.source();PcSurfaceIndexProofSet set;set.begin(source,true);
        PcSurfaceBatchPlan plan;auto first=f.draw();auto p=set.prove(source,first.range);check(plan.append(first,source,p),"State-test anchor failed");
        const PacketCopy before(plan);auto draw=f.draw(1);auto proof=set.prove(source,draw.range);
        switch(change){case 0:f.vs[20][0]^=1;break;case 1:f.ps[0][0]^=1;break;case 2:f.render[195]^=1;break;
        case 3:f.textures[1]=7;break;case 4:f.sampler[1][2]=3;break;case 5:f.stage[0][7]=4;break;
        case 6:f.vertex[15]^=1;break;case 7:++draw.context;break;case 8:f.declaration[1]^=1;break;
        case 9:draw.query_active=true;break;case 10:draw.palette=2;break;case 11:draw.vertex_buffers[3]=999;break;case 12:draw.index_buffer=999;break;}
        check(!plan.append(draw,source,proof),"Index proof authorized incompatible full state");before.compare(plan);
    }
    for(unsigned change=0;change<6;++change){Fixture f;auto source=f.source();PcSurfaceIndexProofSet set;set.begin(source,true);auto draw=f.draw();auto proof=set.prove(source,draw.range);
        switch(change){case 0:f.vertex[3]|=0x2000;break;case 1:draw.state.vertex_constants=nullptr;break;case 2:draw.transport_supported=false;break;
        case 3:draw.fvf=0;break;case 4:draw.vertex_offsets[0]=1;break;case 5:draw.wireframe=true;break;}
        PcSurfaceBatchPlan plan;check(!plan.append(draw,source,proof)&&plan.size()==0,"First-anchor index proof bypassed program/geometry validation");
    }
}
void proven_suffix_and_failure_atomicity(){
    Fixture f;auto source=f.source();PcSurfaceIndexProofSet set;set.begin(source,true);PcSurfaceBatchPlan ordinary;PcSurfaceBatchPlan fast;
    auto first=f.draw();auto proof=set.prove(source,first.range);check(ordinary.append(first)&&fast.append(first,source,proof),"Suffix anchor failed");
    const auto original=ordinary.packet();PcSurfaceRecord record=original.records[0];
    for(unsigned i=1;i<30;++i){auto d=f.draw(i);record.frame0=d.frame0;record.frame1=d.frame1;record.wvp[0]=float(i);
        auto next=set.prove(source,d.range);check(ordinary.append_proven(d.range,d.original_indices,d.original_index_bytes,record)&&
            fast.append_proven(d.range,source,next,record),"Proved suffix failed");PacketCopy(ordinary).compare(fast);}
    const PacketCopy before(fast);auto d=f.draw(3);auto stale=set.prove(source,d.range);set.begin(source,true);
    check(!fast.append_proven(d.range,source,stale,record),"Stale suffix proof accepted");before.compare(fast);
    for(unsigned change=0;change<5;++change){auto src=source;auto range=d.range;auto rec=record;auto valid=set.prove(source,d.range);
        switch(change){case 0:++src.index_buffer;break;case 1:--src.bytes;break;case 2:++range.start;break;case 3:rec.frame0=4;break;case 4:rec.reserved=1;break;}
        check(!fast.append_proven(range,src,valid,rec),"Mismatched suffix packet accepted");before.compare(fast);
    }
    unsigned failures=0;
    for(int operation=0;operation<12;++operation){PcSurfaceBatchPlan plan;auto r=set.prove(source,first.range);allocation_failure=operation;
        const bool accepted=plan.append(first,source,r);allocation_failure=-1;
        if(!accepted){++failures;check(plan.size()==0&&plan.last_rejection==PcSurfaceBatchPlan::Rejection::Allocation,"Proved first allocation left partial state");}}
    check(failures>=5,"First-anchor allocation coverage missing");
    for(unsigned prefix:{24u,64u})for(int operation=0;operation<(prefix==64?2:1);++operation){PcSurfaceBatchPlan plan;
        for(unsigned i=0;i<prefix;++i){auto draw=f.draw(i);auto p=set.prove(source,draw.range);check(plan.append(draw,source,p),"OOM prefix failed");}
        const PacketCopy saved(plan);auto draw=f.draw(prefix);auto p=set.prove(source,draw.range);allocation_failure=operation;
        const bool accepted=plan.append(draw,source,p);allocation_failure=-1;
        check(!accepted&&plan.last_rejection==PcSurfaceBatchPlan::Rejection::Allocation,"Proved growth allocation failure not reported");saved.compare(plan);
    }
}
void prepared_capacity_and_limits(){
    Fixture f;auto source=f.source();PcSurfaceIndexProofSet set;set.begin(source,true);PcSurfaceBatchPlan plan;
    check(plan.prepare_capacity(512,512u*163u+511u),"Bounded proof packet capacity could not be prepared");
    allocation_failure=0;
    for(unsigned i=0;i<512;++i){const auto draw=f.draw(i);const auto proof=set.prove(source,draw.range);
        check(proof.valid_for(source,draw.range)&&plan.append(draw,source,proof),"Prepared proof path allocated or rejected a valid record");}
    check(allocation_failure==0,"Prepared proof or append path performed an allocation");allocation_failure=-1;
    const PacketCopy before(plan);const auto draw=f.draw(0);const auto proof=set.prove(source,draw.range);
    check(!plan.append(draw,source,proof)&&plan.last_rejection==PcSurfaceBatchPlan::Rejection::RecordLimit,"Proof bypassed the record bound");before.compare(plan);
    const auto packet=plan.packet();auto record=packet.records[0];
    check(!plan.append_proven(draw.range,source,proof,record)&&
        plan.last_rejection==PcSurfaceBatchPlan::Rejection::RecordLimit,"Proof suffix bypassed the record bound");before.compare(plan);
    for(unsigned change=0;change<4;++change){PcSurfaceBatchPlan empty;auto input=f.draw();const auto valid=set.prove(source,input.range);
        switch(change){case 0:input.original_indices+=2;break;case 1:--input.original_index_bytes;break;
        case 2:input.vertex_bytes-=36;break;case 3:input.range.primitives=std::numeric_limits<Word>::max();break;}
        check(!empty.append(input,source,valid)&&empty.size()==0,"Proof authorized mismatched first-anchor source/capacity metadata");}
}
void aggregate_index_limit(){
    constexpr std::size_t limit=PcSurfaceBatch::MaxRecords*(PcSurfaceBatch::MaxVertices*4u+1u);
    Fixture f;f.indices.assign(limit,0);const auto source=f.source();PcSurfaceIndexProofSet set;set.begin(source,true);
    auto draw=f.draw();draw.range.primitives=Word(limit-2u);const auto proof=set.prove(source,draw.range);
    PcSurfaceBatchPlan ordinary,fast;check(proof.valid_for(source,draw.range)&&ordinary.append(draw)&&fast.append(draw,source,proof),"Exact aggregate index limit rejected");
    const PacketCopy before(fast);before.compare(ordinary);draw.range.primitives=1;
    const auto short_proof=set.prove(source,draw.range);const auto reads=source_reads;
    check(short_proof.valid_for(source,draw.range)&&!fast.append(draw,source,short_proof)&&
        fast.last_rejection==PcSurfaceBatchPlan::Rejection::Indices,"Valid range proof bypassed aggregate index bound");
    check(source_reads==reads,"Rejected aggregate overflow unnecessarily scanned source indices");before.compare(fast);
    check(!ordinary.append(draw)&&ordinary.last_rejection==PcSurfaceBatchPlan::Rejection::Indices,"Ordinary aggregate overflow contract differs");before.compare(ordinary);
    const auto record=fast.packet().records[0];
    check(!fast.append_proven(draw.range,source,short_proof,record)&&fast.last_rejection==PcSurfaceBatchPlan::Rejection::Indices,
        "Valid suffix proof bypassed aggregate index bound");before.compare(fast);
}
template<class T>void input(std::FILE* file,T& value){check(std::fread(&value,1,sizeof value,file)==sizeof value,"Truncated captured input");}
Word input_word(std::FILE* file){Word n;input(file,n);return n;}
std::vector<Word> input_words(std::FILE* file){const auto n=input_word(file);check(n<=8192,"Oversized captured program");std::vector<Word> words(n);for(auto& w:words)input(file,w);return words;}
void captured_replay(const char* path){
    auto* file=std::fopen(path,"rb");check(file!=nullptr,"Cannot open retained captured stream");
    std::array<char,8> magic;input(file,magic);check(!std::memcmp(magic.data(),"OR2RPRO1",8),"Captured stream format changed");
    const auto groups=input_word(file);check(groups==30,"Retained group count changed");
    std::uint64_t preflight=0,proof_reads=0,raw_reads=0,fast_reads=0,records=0;
    for(unsigned group=0;group<groups;++group){
        const auto draws=input_word(file);check(draws>=4&&draws<=512,"Captured run outside bound");
        PcSurfaceBatchPlan ordinary;PcSurfaceBatchPlan raw,fast;PcSurfaceIndexProofSet set;PcSurfaceIndexSource source;
        std::vector<std::uint8_t> original;
        for(unsigned n=0;n<draws;++n){
            Fixture state;PcSurfaceDrawView draw;input(file,draw.context);draw.transport_supported=input_word(file)!=0;
            input(file,draw.vertex_bytes);input(file,draw.stride);input(file,draw.index_buffer);input(file,draw.vertex_shader);input(file,draw.pixel_shader);
            input(file,draw.declaration);input(file,draw.vertex_signature);input(file,draw.pixel_signature);input(file,draw.range);
            input(file,draw.frame0);input(file,draw.frame1);input(file,draw.topology);input(file,draw.fvf);input(file,draw.vertex_kind);input(file,draw.vertex_frames);
            input(file,draw.pass);input(file,draw.palette);input(file,draw.morph);input(file,draw.entry_flags);draw.query_active=input_word(file)!=0;draw.wireframe=input_word(file)!=0;
            input(file,draw.vertex_buffers);input(file,draw.vertex_offsets);input(file,draw.viewport);input(file,state.render);input(file,state.sampler);input(file,state.stage);
            input(file,state.textures);input(file,state.ps);input(file,state.vs);state.vertex=input_words(file);state.pixel=input_words(file);state.declaration=input_words(file);
            const auto bytes=input_word(file);check(bytes<=(1u<<24),"Captured source span too large");std::vector<std::uint8_t> incoming(bytes);
            check(std::fread(incoming.data(),1,bytes,file)==bytes,"Truncated captured original indices");
            if(!n){original=std::move(incoming);source={&original,original.data(),original.size(),draw.index_buffer,draw.vertex_bytes/draw.stride,group+1u};set.begin(source,true);}
            else check(incoming==original&&source.index_buffer==draw.index_buffer&&source.vertices==draw.vertex_bytes/draw.stride,"Captured exact source identity changed inside run");
            draw.original_indices=original.data();draw.original_index_bytes=original.size();
            draw.state={&state.render,&state.sampler,&state.stage,&state.textures,state.ps.data(),state.vs.data()};
            draw.vertex_tokens={state.vertex.data(),state.vertex.size()};draw.pixel_tokens={state.pixel.data(),state.pixel.size()};draw.declaration_words={state.declaration.data(),state.declaration.size()};
            check(surface_index_detail::validate(source,draw.range,CountingRead{preflight}),"Captured preflight failed");
            auto before=source_reads;check(raw.append(draw),"Captured ordinary instrumented planner rejected run");raw_reads+=source_reads-before;
            check(ordinary.append(draw),"Current ordinary planner rejected captured compatibility run");
            const auto proof=set.prove(source,draw.range,CountingRead{proof_reads});before=source_reads;
            check(proof.valid_for(source,draw.range)&&fast.append(draw,source,proof),"Captured proof-aware full-state planner rejected run");
            fast_reads+=source_reads-before;PacketCopy(ordinary).compare(fast);++records;
        }
        set.end();
    }
    check(std::fgetc(file)==EOF,"Unexpected captured stream tail");std::fclose(file);
    check(records==418&&preflight==68134&&raw_reads==136268,"Captured original triple-pass source-read count differs");
    check(proof_reads==22657&&fast_reads==68134,"Captured unique proof plus single encoding count differs");
    std::printf("retained 30-run/418-record replay: baseline %llu source reads, proof+encoding %llu; exact full packets; no timing/acceptance claim\n",
        static_cast<unsigned long long>(preflight+raw_reads),static_cast<unsigned long long>(proof_reads+fast_reads));
}
}
int main(int argc,char** argv){
    if(argc==1||!std::strcmp(argv[1],"proof")){opaque_exact_keys();malformed_sources();bounded_cache();}
    else if(!std::strcmp(argv[1],"planner")){exact_packet_and_read_counts();proof_does_not_authorize_state();proven_suffix_and_failure_atomicity();prepared_capacity_and_limits();aggregate_index_limit();}
    else if(argc==3&&!std::strcmp(argv[1],"capture"))captured_replay(argv[2]);
    else {std::fprintf(stderr,"Usage: test_surface_index_proof [proof|planner|capture stream]\n");return 2;}
    std::printf("surface index proof: %u exact key/state/packet/read-count/fallback checks passed\n",checks);
}
