#include "platform/pc_surface_strip_compact.hpp"
#include "platform/pc_surface_batch_indices.hpp"
#include "support/surface_strip_compact_reference.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <random>
#include <vector>

namespace {int fail_after=-1;unsigned checks;}
void* operator new(std::size_t n){if(fail_after>=0&&fail_after--==0)throw std::bad_alloc();if(auto* p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void operator delete(void* p)noexcept{std::free(p);}void operator delete(void* p,std::size_t)noexcept{std::free(p);}
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"compact strip line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
using namespace outrun::platform;
using Triangle=std::array<std::uint16_t,3>;
// Independent segment-indexing oracle, not the encoder's tail/BFS mechanism.
std::vector<Triangle> triangles(const std::vector<std::uint16_t>& input){
    std::vector<Triangle> out;std::size_t begin=0;
    for(std::size_t end=0;end<=input.size();++end)if(end==input.size()||input[end]==0xffffu){
        for(std::size_t k=begin;k+2u<end;++k){
            const auto a=input[k],b=input[k+1u],c=input[k+2u];
            if(a!=b&&a!=c&&b!=c)out.push_back(((k-begin)&1u)?Triangle{b,a,c}:Triangle{a,b,c});
        }begin=end+1u;
    }return out;
}
void exercise(const std::vector<std::uint16_t>& input){
    if(input.size()<3)return;
    const PcSurfaceRange range{0,8,0,std::uint32_t(input.size()-2u)};PcSurfaceCompactStrip compact;
    const auto* bytes=reinterpret_cast<const std::uint8_t*>(input.data());
    const bool reduced=compact.initialize(bytes,input.size()*2u,range,8);
    PcSurfaceCompactStripReference before;const auto old=before.initialize(bytes,input.size()*2u,range,8);
    CHECK(reduced==old);
    if(!reduced)return;
    CHECK(compact.size()==before.size()&&!std::memcmp(compact.data(),before.data(),compact.size()*2u));
    const std::vector<std::uint16_t> output(compact.data(),compact.data()+compact.size());
    CHECK(output.size()<input.size());CHECK(triangles(input)==triangles(output));
    CHECK(compact.matches(bytes,input.size()*2u,range,8));
    auto changed=range;++changed.start;CHECK(!compact.matches(bytes,input.size()*2u,changed,8));
    std::array<PcSurfaceRecord,2> records{};for(auto& r:records)r.reserved=PcSurfaceRecord::CompactStrip;
    const std::array<PcSurfaceRange,2> ranges{range,range};std::vector<std::uint32_t> encoded;
    for(unsigned draw=0;draw<2;++draw){if(draw)encoded.push_back(PcSurfaceBatch::Restart);
        for(auto word:output)encoded.push_back(word==0xffffu?PcSurfaceBatch::Restart:(draw<<9)|word);}
    PcSurfaceBatch b{};b.vertex_buffers={1,2,3,4};b.vertex_bytes=8u*36u;b.index_buffer=5;b.textures={6,7};
    b.vertex_shader=8;b.pixel_shader=9;b.declaration=10;b.records=records.data();b.ranges=ranges.data();b.record_count=2;
    b.encoded_indices=encoded.data();b.index_count=std::uint32_t(encoded.size());
    CHECK(pc_surface_batch_metadata_valid(b));CHECK(pc_surface_batch_valid(b));
    CHECK(pc_surface_batch_indices_match(b,bytes,std::uint32_t(input.size()*2u)));
    for(std::size_t i=2;i<output.size();++i){
        const auto a=output[i-2],c=output[i-1],d=output[i];
        if(a==0xffffu||c==0xffffu||d==0xffffu||a==c||a==d||c==d)continue;
        auto reversed=encoded;std::swap(reversed[i-2],reversed[i-1]);b.encoded_indices=reversed.data();
        CHECK(pc_surface_batch_valid(b));CHECK(!pc_surface_batch_indices_match(b,bytes,std::uint32_t(input.size()*2u)));
        b.encoded_indices=encoded.data();break;
    }
    for(std::size_t i=2;i<input.size();++i){
        if(input[i-2]==input[i-1]||input[i-2]==input[i]||input[i-1]==input[i])continue;
        auto changed=input;std::swap(changed[i-2],changed[i-1]);
        CHECK(!pc_surface_batch_indices_match(b,reinterpret_cast<const std::uint8_t*>(changed.data()),std::uint32_t(changed.size()*2u)));break;
    }
    std::vector<std::uint32_t> mixed;
    for(auto word:input)mixed.push_back(word);mixed.push_back(PcSurfaceBatch::Restart);
    for(auto word:output)mixed.push_back(word==0xffffu?PcSurfaceBatch::Restart:512u|word);
    records[0].reserved=0;b.encoded_indices=mixed.data();b.index_count=std::uint32_t(mixed.size());
    CHECK(pc_surface_batch_valid(b));CHECK(pc_surface_batch_indices_match(b,bytes,std::uint32_t(input.size()*2u)));
    std::vector<std::uint8_t> inline_bytes(pc_surface_batch_inline_size(b.record_count,b.index_count));
    CHECK(pc_surface_batch_write_inline(inline_bytes.data(),inline_bytes.size(),b));PcSurfaceBatch copied;
    CHECK(pc_surface_batch_read_inline(inline_bytes.data(),inline_bytes.size(),copied));
    CHECK(pc_surface_batch_indices_match(copied,bytes,std::uint32_t(input.size()*2u)));
    records[0].reserved=PcSurfaceRecord::CompactStrip;b.encoded_indices=encoded.data();b.index_count=std::uint32_t(encoded.size());
    records[0].reserved=2;CHECK(!pc_surface_batch_metadata_valid(b));records[0].reserved=PcSurfaceRecord::CompactStrip;
    auto bad=encoded;bad[0]|=1u<<9;b.encoded_indices=bad.data();CHECK(!pc_surface_batch_valid(b));
    CHECK(!pc_surface_batch_indices_match(b,bytes,std::uint32_t(input.size()*2u)));b.encoded_indices=encoded.data();
}
int main(){
    unsigned patterns=0;
    const std::array<std::array<std::uint16_t,5>,3> labels{{{{0,1,2,3,4}},{{0,7,31,127,511}},{{3,15,80,4096,65534}}}};
    for(unsigned n=3;n<=5;++n)for(unsigned a=0;a<n;++a)for(unsigned b=0;b<n;++b)if(a!=b)
        for(unsigned x=0;x<n;++x)for(unsigned y=0;y<n;++y)for(unsigned z=0;z<n;++z)if(x!=y&&x!=z&&y!=z){
            unsigned seen=(1u<<a)|(1u<<b)|(1u<<x)|(1u<<y)|(1u<<z);if(seen!=(1u<<n)-1u)continue;
            for(unsigned parity=0;parity<2;++parity){++patterns;for(const auto& values:labels){
                const std::array<std::uint16_t,3> target{values[x],values[y],values[z]};
                const auto expected=PcSurfaceCompactStripReference::bridges({values[a],values[b],parity},{target});
                const auto actual=surface_strip_detail::lookup_bridges(values[a],values[b],parity,target);
                for(unsigned end=0;end<2;++end){CHECK(actual[end].valid==expected[end].valid);CHECK(actual[end].count==expected[end].count);
                    CHECK(std::equal(actual[end].words.begin(),actual[end].words.begin()+actual[end].count,expected[end].words.begin()));}
            }}
        }
    CHECK(patterns==600);
    for(unsigned length=3;length<=7;++length){unsigned combinations=1;for(unsigned i=0;i<length;++i)combinations*=3;
        for(unsigned code=0;code<combinations;++code){std::vector<std::uint16_t> words(length);auto n=code;
            for(auto& word:words){word=std::uint16_t(n%3u);n/=3u;}exercise(words);}}
    std::mt19937 rng(3366220);
    for(unsigned sample=0;sample<1000;++sample){std::vector<std::uint16_t> words(3u+rng()%40u);for(auto& word:words)word=std::uint16_t(rng()%8u);exercise(words);}
    exercise({0,0,1,2});exercise({0,1,2,2,3,3,4,5});exercise({0,1,2,2,2,2,2,4,5});
    const std::vector<std::uint16_t> original{0,0,1,2,2,3,3,4,5};
    const PcSurfaceRange range{0,8,0,std::uint32_t(original.size()-2u)};
    const auto* bytes=reinterpret_cast<const std::uint8_t*>(original.data());
    PcSurfaceCompactStrip original_result;CHECK(original_result.initialize(bytes,original.size()*2u,range,8));
    const std::vector<std::uint16_t> expected(original_result.data(),original_result.data()+original_result.size());
    bool failed=false,succeeded=false;
    for(int fault=0;fault<12;++fault){auto copy=original_result;fail_after=fault;
        const bool ok=copy.initialize(bytes,original.size()*2u,range,8);fail_after=-1;
        failed|=!ok;succeeded|=ok;CHECK(std::vector<std::uint16_t>(copy.data(),copy.data()+copy.size())==expected);}
    CHECK(failed&&succeeded);
    auto bad=range;bad.start=~0u;CHECK(!original_result.initialize(bytes,original.size()*2u,bad,8));
    CHECK(!original_result.initialize(nullptr,0,range,8));CHECK(!original_result.initialize(bytes,original.size()*2u,range,513));
    const std::uint16_t degenerate[]{0,0,0,1,1,2,2};PcSurfaceCompactStrip all;
    CHECK(!all.initialize(reinterpret_cast<const std::uint8_t*>(degenerate),sizeof degenerate,{0,8,0,5},8));
    std::printf("Surface strip compaction checks: %u\n",checks);
}
