// Actual geometry proof, live metadata, mutation epochs and allocation limits.
#include "platform/pc_surface_index_validation_cache.hpp"
#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

namespace {
std::atomic<bool> fail_allocation{};
std::atomic<unsigned long long> allocations{};
unsigned checks;
void check(bool value,const char* reason){++checks;if(!value){std::fprintf(stderr,"index validation cache: %s\n",reason);std::exit(1);}}
}
void* operator new(std::size_t size){
    if(fail_allocation.load())throw std::bad_alloc();
    allocations.fetch_add(1);if(auto* p=std::malloc(size?size:1))return p;throw std::bad_alloc();
}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}
void* operator new[](std::size_t size){return ::operator new(size);}
void operator delete[](void* p)noexcept{::operator delete(p);}
void operator delete[](void* p,std::size_t)noexcept{::operator delete(p);}

using namespace outrun::platform;
namespace {
struct Fixture {
    std::array<PcSurfaceRecord,2> records{};
    std::array<PcSurfaceRange,2> ranges{};
    std::vector<std::uint8_t> source;
    std::vector<std::uint32_t> encoded;
    PcSurfaceBatch packet{};
    explicit Fixture(unsigned words=8):source(words*2u*2u),encoded(words*2u+1u){
        packet.vertex_buffers={1,2,3,4};packet.vertex_bytes=32*36;packet.stride=36;packet.index_buffer=41;
        packet.textures={21,22};packet.vertex_shader=31;packet.pixel_shader=32;packet.declaration=33;
        for(unsigned record=0;record<2;++record){
            records[record].frame0=record;records[record].frame1=record+1;records[record].material=record;
            ranges[record]={0,32,record*words,words-2};
            for(unsigned word=0;word<words;++word){
                const std::uint16_t value=std::uint16_t((word+8u*record)%32u);
                std::memcpy(source.data()+(record*words+word)*2u,&value,2u);
                encoded[record*(words+1u)+word]=(record<<PcSurfaceBatch::VertexBits)|value;
            }
        }
        encoded[words]=PcSurfaceBatch::Restart;
        packet.records=records.data();packet.ranges=ranges.data();packet.record_count=2;
        packet.encoded_indices=encoded.data();packet.index_count=std::uint32_t(encoded.size());
    }
    bool validate(PcSurfaceIndexValidationCache& cache,std::uint64_t epoch=1,bool allowed=true){
        return cache.validate(packet,source.data(),std::uint32_t(source.size()),epoch,allowed);
    }
};
}
int main(){
    Fixture f;PcSurfaceIndexValidationCache cache;
    check(pc_surface_batch_indices_match(f.packet,f.source.data(),std::uint32_t(f.source.size())),"fixture has complete original geometry");
    check(f.validate(cache)&&cache.stats().full_checks==1&&cache.entries()==1,"first packet is independently validated and retained");
    const auto warm_allocations=allocations.load();
    fail_allocation=true;
    for(unsigned i=0;i<2000;++i){
        f.records[0].frame0=i%4;f.records[0].frame1=(i+1)%4;f.records[0].material=i%2;
        f.records[0].wvp[0]=float(i);f.records[1].light_direction[1]=float(i);
        check(f.validate(cache),"live transforms/frames/materials preserve index proof");
    }
    fail_allocation=false;
    check(allocations==warm_allocations&&cache.stats().full_checks==1&&cache.stats().hits==2000,"warm proof uses no allocation or original index scan");
    auto invalid=[&](const char* reason){const auto hits=cache.stats().hits;check(!f.validate(cache)&&cache.stats().hits==hits,reason);};
    f.records[0].frame0=4;invalid("cached packet rechecks frame bounds");f.records[0].frame0=0;
    f.records[0].material=2;invalid("cached packet rechecks material bounds");f.records[0].material=0;
    f.records[0].reserved=2;invalid("unknown record flag rejected even on matching geometry");f.records[0].reserved=0;
    f.packet.vertex_shader=0;invalid("live shader handle remains required");f.packet.vertex_shader=31;
    f.packet.textures[0]=0;invalid("live selected texture remains required");f.packet.textures[0]=21;
    f.packet.vertex_buffers[3]=0;invalid("live source stream remains required");f.packet.vertex_buffers[3]=4;
    f.packet.vertex_offsets[0]=1;invalid("live stream alignment remains required");f.packet.vertex_offsets[0]=0;
    f.packet.stride=32;invalid("stride change cannot borrow proof");f.packet.stride=36;
    f.packet.vertex_bytes=31*36;invalid("range must fit current source domain");f.packet.vertex_bytes=32*36;
    f.encoded[0]^=1u;invalid("encoded mutation takes independent validation and fails");f.encoded[0]^=1u;
    f.ranges[0].start=1;invalid("range mutation takes independent source validation");f.ranges[0].start=0;
    f.ranges[0].base_vertex=1;invalid("signed base remains part of the key and proof");f.ranges[0].base_vertex=0;
    check(f.validate(cache),"unmodified retained packet still succeeds");
    auto checks_before=cache.stats().full_checks;
    f.packet.vertex_bytes=33*36;
    check(f.validate(cache)&&cache.stats().full_checks==checks_before+1,"valid domain change still needs a fresh proof");
    f.packet.vertex_bytes=32*36;
    auto copy=f.source;checks_before=cache.stats().full_checks;
    check(cache.validate(f.packet,copy.data(),std::uint32_t(copy.size()),1)&&cache.stats().full_checks==checks_before+1,"source address change is not immutable identity");
    checks_before=cache.stats().full_checks;
    check(cache.validate(f.packet,f.source.data(),std::uint32_t(f.source.size()-1),1)==false&&cache.stats().full_checks==checks_before+1,"current original byte extent remains checked");
    // Lock invalidation precedes an in-place edit; the backend also bypasses
    // reuse while the write is open and invalidates again on Unlock.
    cache.invalidate(f.packet.index_buffer);check(cache.entries()==0,"handle revocation removes every geometry variant");
    const std::uint16_t changed=17;std::memcpy(f.source.data(),&changed,2);
    check(!f.validate(cache,1,false)&&cache.entries()==0,"an open edited source cannot use the old proof");
    const std::uint16_t original=0;std::memcpy(f.source.data(),&original,2);
    check(f.validate(cache,1,false)&&cache.entries()==0,"open source can validate but cannot retain a proof");
    check(f.validate(cache)&&cache.entries()==1,"closed source reestablishes proof");
    checks_before=cache.stats().full_checks;
    check(f.validate(cache,2)&&cache.stats().full_checks==checks_before+1&&cache.entries()==1,"adoption/replacement epoch revokes old proofs");
    checks_before=cache.stats().full_checks;
    check(f.validate(cache,0)&&f.validate(cache,0)&&cache.entries()==0&&cache.stats().full_checks==checks_before+2,"wrapped/untrusted epoch always validates without retaining");
    PcSurfaceIndexValidationCache failing;
    fail_allocation=true;const auto accepted=f.validate(failing);fail_allocation=false;
    check(accepted&&failing.entries()==0&&failing.stats().allocation_fallbacks==1,"allocation failure keeps fully validated native submission available");
    check(f.validate(failing)&&failing.entries()==1,"allocation failure can recover on a later packet");
    PcSurfaceIndexValidationCache bounded;
    for(unsigned handle=1;handle<=40;++handle){f.packet.index_buffer=handle;check(f.validate(bounded),"FIFO source proof accepted");check(bounded.entries()<=bounded.MaxEntries,"entry count bounded");}
    checks_before=bounded.stats().full_checks;f.packet.index_buffer=1;
    check(f.validate(bounded)&&bounded.stats().full_checks==checks_before+1,"oldest proof is independently revalidated after eviction");
    Fixture large(8192);PcSurfaceIndexValidationCache bytes_bounded;
    for(unsigned handle=1;handle<=16;++handle){large.packet.index_buffer=handle;check(large.validate(bytes_bounded),"large valid proof accepted");check(bytes_bounded.retained_bytes()<=bytes_bounded.MaxBytes,"retained payload budget respected");}
    check(bytes_bounded.entries()<16,"byte budget evicts before entry budget");
    Fixture oversized(16384);PcSurfaceIndexValidationCache no_large_retention;
    check(oversized.validate(no_large_retention)&&no_large_retention.entries()==0&&no_large_retention.stats().uncached_successes==1,"oversized proof keeps checked original behavior without retention");
    // Record interpretation is part of the geometry key even though the
    // native shaders do not read the fourth word. Keep old exact-strip mode
    // distinct from the optional equivalent-triangle compact mode.
    f.packet.index_buffer=41;PcSurfaceIndexValidationCache flags;
    check(f.validate(flags),"unpacked geometry flag established");checks_before=flags.stats().full_checks;
    for(auto& record:f.records)record.reserved=PcSurfaceRecord::CompactStrip;
    check(f.validate(flags)&&flags.stats().full_checks==checks_before+1,"compact interpretation cannot borrow the original encoding proof");
    for(auto& record:f.records)record.reserved=0;
    check(f.validate(flags)&&flags.stats().hits==1,"original interpretation retains its own exact proof");
#ifdef _WIN32
    // A protected source page proves a warm hit does not merely call the
    // original assembler again. The metadata-only contract likewise must not
    // inspect an encoded stream while checking its live scalar fields.
    auto* page=static_cast<std::uint8_t*>(VirtualAlloc(nullptr,4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
    check(page!=nullptr,"allocate independent source-proof page");
    std::memcpy(page,f.source.data(),f.source.size());PcSurfaceIndexValidationCache protected_source;
    check(protected_source.validate(f.packet,page,std::uint32_t(f.source.size()),1),"establish proof before protecting original bytes");
    DWORD previous{};check(VirtualProtect(page,4096,PAGE_NOACCESS,&previous)!=0,"protect original data against accidental rescan");
    const bool reused=protected_source.validate(f.packet,page,std::uint32_t(f.source.size()),1);
    const auto* encoded=f.packet.encoded_indices;f.packet.encoded_indices=reinterpret_cast<const std::uint32_t*>(page);
    const bool metadata_only=pc_surface_batch_metadata_valid(f.packet);f.packet.encoded_indices=encoded;
    DWORD unused{};check(VirtualProtect(page,4096,previous,&unused)!=0,"restore owned source page protection");
    check(reused&&protected_source.stats().hits==1&&protected_source.stats().full_checks==1,"warm hit reads no original index bytes");
    check(metadata_only,"metadata guard reads no encoded index words");protected_source.clear();
    check(VirtualFree(page,0,MEM_RELEASE)!=0,"release independent source-proof page");
#endif
    cache.clear();check(cache.entries()==0&&cache.retained_bytes()==0,"explicit clear releases cached payloads");
    std::printf("Surface index validation cache: %u geometry/lifecycle/dynamic-state/allocation/budget checks passed\n",checks);
}
