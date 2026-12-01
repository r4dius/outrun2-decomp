#include "platform/pc_replay_reference_lease.hpp"
#include <cstdlib>
#include <cstdio>
#include <new>
static bool forbid_new=false;
static unsigned checks=0,allocations=0,expected_allocation_rejections=0;
void* operator new(std::size_t n){if(forbid_new){++allocations;throw std::bad_alloc();}if(void* p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete[](void* p)noexcept{std::free(p);}
void check(bool ok){++checks;if(!ok){std::fprintf(stderr,"check %u failed\n",checks);std::abort();}}
using U=std::uint32_t;
using namespace outrun::platform::ordinary_replay;
struct RefOps {
    std::array<unsigned,16> refs{},released{};unsigned calls{},fail_at{99};bool certified{};
    bool transactional_ref_capability()const noexcept{return certified;}
    void add_ref(U h){if(calls++==fail_at)throw 1;++refs[h];}
    void release(U h)noexcept{check(refs[h]>0);--refs[h];++released[h];}
};
void ref_tests(){
    U ids[]{0,1,2,1,3,4,2};
    for(unsigned failure=0;failure<4;++failure){RefOps ops;ops.certified=true;ops.fail_at=failure;UniqueReferenceLease<> lease;
        check(lease.plan(ids,7)&&lease.planned()==4);forbid_new=true;check(!lease.acquire(ops));forbid_new=false;
        check(lease.acquired()==0);for(unsigned h=1;h<=4;++h){check(ops.refs[h]==0);check(ops.released[h]==unsigned(h<=failure));}}
    RefOps unknown;UniqueReferenceLease<> rejected;check(rejected.plan(ids,7));check(!rejected.acquire(unknown));check(unknown.calls==0);
    RefOps ok;ok.certified=true;UniqueReferenceLease<> lease;check(lease.plan(ids,7));forbid_new=true;check(lease.acquire(ok));
    check(lease.acquired()==4);check(!lease.plan(ids,7));lease.release(ok);forbid_new=false;
    for(unsigned h=1;h<=4;++h)check(ok.refs[h]==0&&ok.released[h]==1);
    UniqueReferenceLease<2> small;check(!small.plan(ids,7));check(small.planned()==0);check(allocations==expected_allocation_rejections);
}
int main(){ref_tests();std::printf("Replay reference lease: %u checks; unexpected allocations=%u\n",checks,allocations);}
