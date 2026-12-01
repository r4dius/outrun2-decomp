// Host command/lifetime contract for the actual Switch AA resource owner.
// The mock validates host control flow, not native GPU layouts or execution.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../switch/source/switch_post_aa.cpp"
#include <cstdio>
using outrun::switch_runtime::SwitchPostAa;
namespace mock=post_aa_mock;
int main(){
    auto device=reinterpret_cast<DkDevice>(1);auto queue=reinterpret_cast<DkQueue>(1);
    SwitchPostAa aa;aa.available=3;
    mock::reset();
    for(unsigned i=0;i<1000;++i)assert(aa.prepare(device,queue,0,1920,1080));
    assert(!aa.mode&&!aa.images&&!aa.data&&!aa.image_bytes&&!aa.data_bytes);
    assert(!mock::attempts&&!mock::waits&&!mock::commands);
    for(unsigned mode: {1u,2u}){
        assert(aa.prepare(device,queue,mode,83,61));
        assert(mock::live.size()==2&&aa.image_bytes&&aa.data_bytes);
        auto images=aa.images,data=aa.data;auto attempts=mock::attempts,waits=mock::waits;
        for(unsigned i=0;i<100;++i)assert(aa.prepare(device,queue,mode,83,61));
        assert(aa.images==images&&aa.data==data&&mock::attempts==attempts&&mock::waits==waits);
        DkImage source{},target{};DkShader vertex{};
        auto draws=mock::draws,dispatches=mock::dispatches,indirects=mock::indirects,uploads=mock::uploads;
        const DkImageRect from{7,5,0,83,61,1},to{0,0,0,166,122,1};
        aa.record(reinterpret_cast<DkCmdBuf>(1),vertex,source,target,from,to);
        assert(mock::draws-draws==(mode==1?3u:1u));
        assert(mock::dispatches-dispatches==(mode==1?0u:3u)&&mock::indirects-indirects==(mode==1?0u:2u));
        assert(mock::uploads-uploads==(mode==1?2u:0u));
        assert(!aa.lookup_upload_pending);
        uploads=mock::uploads;aa.record(reinterpret_cast<DkCmdBuf>(1),vertex,source,target,from,to);assert(mock::uploads==uploads);
        assert(aa.prepare(device,queue,mode,37,23));assert(mock::live.size()==2&&aa.width==37&&aa.height==23);
        assert(mock::waits==waits+1);
        assert(aa.prepare(device,queue,0,37,23));assert(mock::live.empty());
        assert(!aa.images&&!aa.data&&!aa.mode&&!aa.width&&!aa.height&&!aa.image_bytes&&!aa.data_bytes);
    }
    assert(mock::allocations==mock::destroys);
    for(unsigned fail: {1u,2u}){
        mock::reset();mock::fail_attempt=fail;
        assert(!aa.prepare(device,queue,1,64,48));
        assert(mock::live.empty()&&!aa.images&&!aa.data&&!aa.mode&&!aa.image_bytes&&!aa.data_bytes);
        assert(mock::allocations==mock::destroys);
        mock::fail_attempt=0;assert(aa.prepare(device,queue,1,64,48));aa.release(queue);assert(mock::live.empty());
    }
    mock::reset();mock::fail_from_attempt=1;
    assert(!aa.prepare(device,queue,1,64,48));
    assert(mock::live.empty()&&!aa.images&&!aa.data&&!aa.mode&&!aa.image_bytes&&!aa.data_bytes);
    mock::fail_from_attempt=0;assert(aa.prepare(device,queue,1,64,48));assert(aa.images&&aa.data);aa.release(queue);
    mock::reset();aa.available=0;
    assert(!aa.prepare(device,queue,1,64,48)&&!mock::allocations);
    aa.available=3;assert(!aa.prepare(device,queue,3,64,48)&&!mock::allocations);
    assert(!aa.prepare(device,queue,1,0,48)&&!mock::allocations);
    assert(aa.prepare(device,queue,0,1920,1080)&&!mock::commands&&!mock::waits);
    std::puts("Switch post-AA host lifecycle: inactive/reuse/resize/release/allocation-failure/command-count contracts pass; no native GPU validation.");
}
