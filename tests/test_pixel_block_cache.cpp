// Exact FIFO equivalence and owned-renderer combiner lookup benchmark.
#include "platform/pc_pixel_block_cache.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <random>
#include <vector>
using Cache=outrun::platform::PcPixelBlockCache;
namespace {
unsigned checks=0;
void check(bool ok){++checks;if(!ok){std::fprintf(stderr,"FAIL pixel block cache check %u\n",checks);std::exit(1);}}
struct Reference {
 std::array<Cache::Entry,64> entries{};unsigned next{};
 Cache::Entry& acquire(const Cache::Block& block,bool& inserted){
  unsigned quick=2166136261u;for(unsigned at=0;at<block.size();at+=4){unsigned word;std::memcpy(&word,block.data()+at,4);quick=(quick^word)*16777619u;}
  for(auto& entry:entries)if(entry.valid&&entry.quick==quick&&entry.block==block){inserted=false;return entry;}
  auto& entry=entries[next];next=(next+1)%unsigned(entries.size());entry={};entry.block=block;entry.quick=quick;entry.valid=true;inserted=true;return entry;
 }
};
void equivalence(std::vector<Cache::Block> blocks){
 Reference original;Cache candidate;std::mt19937 random(0x41bc28);unsigned misses=0;
 for(unsigned run=0;run<100000;++run){
  const auto& block=blocks[random()%blocks.size()];bool a=false,b=false;
  auto& left=original.acquire(block,a);auto& right=candidate.acquire(block,run%7u!=0u,b);
  check(a==b);check(&left-original.entries.data()==&right-candidate.entries().data());check(original.next==candidate.next());
  if(a){++misses;left.hash=right.hash=misses*19;}
  const auto variant=random()%16u;left.shaders[variant]=right.shaders[variant]=random();left.shader_valid|=1u<<variant;right.shader_valid|=1u<<variant;
  check(left.block==right.block&&left.hash==right.hash&&left.quick==right.quick&&left.shaders==right.shaders&&left.shader_valid==right.shader_valid&&left.valid==right.valid);
 }
 for(unsigned index=0;index<64;++index){const auto& a=original.entries[index];const auto& b=candidate.entries()[index];check(a.block==b.block&&a.shaders==b.shaders&&a.shader_valid==b.shader_valid&&a.valid==b.valid);}
}
volatile std::uint64_t retained=0;
template<class Get> double timed(Get&& get,const std::vector<Cache::Block>& blocks,unsigned iterations){
 const auto start=std::chrono::steady_clock::now();std::uint64_t sum=0;unsigned random=0x49f3e0;
 for(unsigned run=0;run<iterations;++run){random=random*1664525u+1013904223u;sum+=get(blocks[(random>>16)%blocks.size()]).hash;}
 retained=sum;return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
}
}
int main(int argc,char** argv){
 std::vector<Cache::Block> blocks(96);std::mt19937 random(0x89bc28);
 for(auto& block:blocks)for(auto& byte:block)byte=std::uint8_t(random());equivalence(blocks);
 // Every differing bit must remain significant, including sampled-fingerprint collisions.
 blocks.assign(1,{});for(unsigned byte=0;byte<264;++byte)for(unsigned bit=0;bit<8;++bit){Cache::Block block{};block[byte]=std::uint8_t(1u<<bit);blocks.push_back(block);}equivalence(blocks);
 blocks.assign(64,{});for(unsigned n=0;n<64;++n)blocks[n][80]=std::uint8_t(n);equivalence(blocks);
 if(argc>1){
  std::ifstream input(argv[1],std::ios::binary);check(bool(input));std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(input)),{});check(!bytes.empty()&&bytes.size()%264u==0u);blocks.resize(bytes.size()/264u);std::memcpy(blocks.data(),bytes.data(),bytes.size());equivalence(blocks);
  Reference original;Cache candidate;for(const auto& block:blocks){bool inserted;original.acquire(block,inserted);candidate.acquire(block,true,inserted);}
  const unsigned iterations=argc>2?unsigned(std::strtoul(argv[2],nullptr,10)):1000000u;double a=0,b=0;
  for(unsigned round=0;round<4;++round){auto reference=[&](const auto& block)->auto&{bool inserted;return original.acquire(block,inserted);};auto indexed=[&](const auto& block)->auto&{bool inserted;return candidate.acquire(block,true,inserted);};
   if(round&1){b+=timed(indexed,blocks,iterations);a+=timed(reference,blocks,iterations);}else{a+=timed(reference,blocks,iterations);b+=timed(indexed,blocks,iterations);}
  }
  std::printf("Owned combiner lookup: %zu blocks, %u x4 requests; reference %.3f ms, indexed %.3f ms (kernel only)\n",blocks.size(),iterations,a,b);
 }
 std::printf("Pixel block cache: %u checks; all block bits, forced collisions, FIFO eviction, 16 shader variants and live reference/index toggles\n",checks);
}
