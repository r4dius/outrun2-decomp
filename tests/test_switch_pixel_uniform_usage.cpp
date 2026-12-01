#ifdef NDEBUG
#undef NDEBUG
#endif
#ifndef __SWITCH__
#define __SWITCH__
#endif
#include "../switch/source/switch_pixel_uniform_usage.cpp"
#include "support/pixel_uniform_modules.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <stdexcept>
using namespace outrun::switch_runtime;
namespace {
unsigned checks;bool reject_new{};
void need(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
bool full(PixelUniformUsage value){return !value.known&&value.tail&&value.constants==255u;}
}
void* operator new(std::size_t size){if(reject_new)throw std::bad_alloc();if(auto* p=std::malloc(size?size:1))return p;throw std::bad_alloc();}
void* operator new[](std::size_t size){return ::operator new(size);}
void operator delete(void* p)noexcept{std::free(p);}void operator delete[](void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}void operator delete[](void* p,std::size_t)noexcept{std::free(p);}
int main(){try{
    need(!g_pixel_uniform_usage,"Pixel usage experiment was enabled by default");
    need(full({}),"Unknown metadata must keep every uniform live");
    need(pixel_uniform_slot(133,0x8017)==0&&pixel_uniform_slot(164,0x8017)==3,"Certified load identities changed");
    need(pixel_uniform_slot(133,0)==-1&&pixel_uniform_slot(~0u,0x8017)==-1,"Unknown load identity admitted");
    DkMemBlockMaker maker;dkMemBlockMakerDefaults(&maker,nullptr,8192);auto code=dkMemBlockCreate(&maker);
    auto other=dkMemBlockCreate(&maker);need(code&&other,"Certificate fixture allocation failed");
    auto* bytes=static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(code));
    std::memcpy(bytes+256,pixel_uniform_fixture::Module0.data(),pixel_uniform_fixture::Module0.size());
    std::memcpy(bytes+2048,pixel_uniform_fixture::Module3.data(),pixel_uniform_fixture::Module3.size());
    std::array<PixelUniformSlot,PixelUniformSlots> slots{};
    slots[0].record(256,unsigned(pixel_uniform_fixture::Module0.size()));
    slots[3].record(2048,unsigned(pixel_uniform_fixture::Module3.size()));pixel_uniform_stats={};
    need(full(pixel_uniform_usage(nullptr,code,slots)),"Null identity admitted");
    need(full(pixel_uniform_usage(&slots[0],nullptr,slots)),"Null code admitted");
    const auto base=reinterpret_cast<std::uintptr_t>(slots.data());
    for(auto address:{base-1,base+1,base+sizeof(slots)})
        need(full(pixel_uniform_usage(reinterpret_cast<const PixelUniformSlot*>(address),code,slots)),"Foreign or misaligned identity admitted");
    const auto original=slots[0];
    for(unsigned mutation=0;mutation<6;++mutation){slots[0]=original;
        if(mutation==0)slots[0].loads=0;if(mutation==1)slots[0].loads=2;
        if(mutation==2)slots[0].bytes^=1;if(mutation==3)slots[0].offset=~0u;
        if(mutation==4)slots[0].offset=8191;if(mutation==5)slots[0].bytes=~0u;
        need(full(pixel_uniform_usage(&slots[0],code,slots)),"Malformed span admitted");
    }
    need(pixel_uniform_stats.hashes==0,"Rejected span read native bytes");slots[0]=original;
    reject_new=true;const auto first=pixel_uniform_usage(&slots[0],code,slots);
    const auto pc7=pixel_uniform_usage(&slots[3],code,slots);reject_new=false;
    need(first.known&&!first.tail&&first.constants==0,"Loaded no-PC certificate refused");
    need(pc7.known&&!pc7.tail&&pc7.constants==128,"Loaded PC7 certificate refused");
    need(pixel_uniform_stats.hashes==2&&pixel_uniform_stats.verified==2,"Cold native identity was not checked exactly once");
    reject_new=true;
    for(unsigned n=0;n<2048;++n){const auto a=pixel_uniform_usage(&slots[0],code,slots),b=pixel_uniform_usage(&slots[3],code,slots);
        need(a.known&&a.constants==0&&b.known&&b.constants==128,"Cached native identity changed");}
    reject_new=false;need(pixel_uniform_stats.hashes==2,"Native bytes rehashed per refresh");
    const auto snapshot=pixel_uniform_usage_stats();
    need(snapshot.queries==pixel_uniform_stats.queries&&snapshot.accepted==4098&&snapshot.used_refreshes==0,
         "Snapshot confused metadata queries with actual partial refreshes");
    auto old_hashes=pixel_uniform_stats.hashes;
    need(full(pixel_uniform_usage(&slots[0],other,slots)),"Another code block inherited validation");
    need(pixel_uniform_stats.hashes==old_hashes+1&&pixel_uniform_stats.mismatches==1,"New code block was not rechecked");
    need(full(pixel_uniform_usage(&slots[0],other,slots))&&pixel_uniform_stats.hashes==old_hashes+1,"Failed immutable digest retried");
    slots[0]=original;bytes[256+original.bytes-1]^=1;
    need(full(pixel_uniform_usage(&slots[0],code,slots)),"Modified native payload admitted");
    bytes[256+original.bytes-1]^=1;slots[0]=original;
    need(pixel_uniform_usage(&slots[0],code,slots).known,"Restored new identity did not validate");
    slots[0].record(original.offset,original.bytes);
    need(full(pixel_uniform_usage(&slots[0],code,slots)),"Duplicate loaded metadata admitted");
    slots[0].loads=~0u-1u;slots[0].record(original.offset,original.bytes);slots[0].record(original.offset,original.bytes);
    need(slots[0].loads==~0u&&full(pixel_uniform_usage(&slots[0],code,slots)),"Duplicate counter wrapped to an accepted identity");
    slots={};need(full(pixel_uniform_usage(&slots[0],code,slots)),"Reset inherited old native verification");
    dkMemBlockDestroy(other);dkMemBlockDestroy(code);
    need(post_aa_mock::live.empty()&&post_aa_mock::commands==0&&post_aa_mock::waits==0,"Metadata created GPU commands or retained resources");
    std::printf("PASS pixel uniform metadata: %u checks; first/reused verification allocated nothing\n",checks);return 0;
}catch(const std::exception& error){reject_new=false;std::fprintf(stderr,"FAIL: %s\n",error.what());return 1;}}
