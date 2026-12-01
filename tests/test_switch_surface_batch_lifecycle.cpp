#ifdef NDEBUG
#undef NDEBUG
#endif
#ifndef __SWITCH__
#define __SWITCH__
#endif
#include "../switch/source/switch_surface_batch.cpp"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>

int main(){
    using namespace outrun::switch_runtime;
    namespace mock=post_aa_mock;
    mock::reset();SwitchSurfaceBatch batch;std::string error;
    const std::uint32_t indices[]{0u,1u,2u,0xffffffffu,512u,513u,514u};
    SwitchSurfaceRecord records[2]{};records[1].material=1u;
    SwitchSurfaceBatch::Upload first,second;
    assert(!batch.upload(indices,7,records,2,first));
    assert(!batch.ready()&&batch.reserved_bytes()==0u&&mock::allocations==0u&&mock::commands==0u);
    const auto temporary=std::filesystem::temp_directory_path()/("or2-surface-batch-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directory(temporary);
    const auto vertex=temporary/"vertex.dksh",pixel=temporary/"pixel.dksh";
    for(const auto& path:{vertex,pixel}){std::ofstream output(path,std::ios::binary);const std::string bytes(512,'s');output.write(bytes.data(),bytes.size());}
    assert(!batch.initialize(nullptr,"missing",pixel.string().c_str(),error));assert(!batch.ready());
    assert(!batch.initialize(nullptr,vertex.string().c_str(),pixel.string().c_str(),error,"missing"));assert(!batch.ready()&&mock::allocations==0u);
    mock::fail_attempt=mock::attempts+1u;
    assert(!batch.initialize(nullptr,vertex.string().c_str(),pixel.string().c_str(),error));assert(!batch.ready()&&mock::live.empty());
    mock::fail_attempt=mock::attempts+2u;
    assert(!batch.initialize(nullptr,vertex.string().c_str(),pixel.string().c_str(),error));assert(!batch.ready()&&mock::live.empty());
    mock::fail_attempt=0;
    assert(batch.initialize(nullptr,vertex.string().c_str(),pixel.string().c_str(),error,pixel.string().c_str()));
    const auto allocations=mock::allocations;
    for(unsigned i=0;i<100;++i)assert(batch.initialize(nullptr,vertex.string().c_str(),pixel.string().c_str(),error));
    assert(mock::allocations==allocations&&mock::waits==0u&&mock::commands==0u);
    batch.begin_frame(0u);
    assert(batch.upload(indices,7,records,2,first));
    assert(first.index_count==7u&&first.record_count==2u);
    assert(std::memcmp(reinterpret_cast<void*>(first.indices),indices,sizeof indices)==0);
    assert(std::memcmp(reinterpret_cast<void*>(first.records),records,sizeof records)==0);
    assert(batch.upload(indices,7,records,2,second));
    assert(second.indices>=first.records+sizeof records);
    const auto used=batch.used();
    assert(!batch.upload(indices,0xffffffffu,records,2,second)&&batch.used()==used);
    assert(!batch.upload(indices,7,records,0xffffffffu,second)&&batch.used()==used);
    assert(!batch.upload(nullptr,7,records,2,second)&&batch.used()==used);
    assert(!batch.upload(indices,7,nullptr,2,second)&&batch.used()==used);
    std::array<SwitchSurfaceBatch::Buffer,4> frames{};
    std::array<DkResHandle,2> textures{};
    batch.record(nullptr,first,frames,textures);
    assert(mock::draws==1u);
    assert(mock::barriers==1u);
    assert((surface_batch_mock::restart==std::vector<bool>{true,false}));
    const auto* tested_pixel=surface_batch_mock::pixel;
    batch.record(nullptr,first,frames,textures,true);assert(surface_batch_mock::pixel!=tested_pixel&&mock::draws==2u);
    assert(mock::barriers==2u);
    // Another in-flight frame writes a disjoint region, leaving frame 0 intact.
    batch.begin_frame(1u);assert(batch.upload(indices,7,records,2,second));
    assert(second.indices==first.indices+SwitchSurfaceBatch::SlotBytes);
    assert(std::memcmp(reinterpret_cast<void*>(first.records),records,sizeof records)==0);
    // Model the owner's slot fence before reusing frame 0.
    dkQueueWaitIdle(nullptr);batch.begin_frame(0u);
    assert(batch.upload(indices,7,records,2,second)&&second.indices==first.indices);
    batch.record(nullptr,second,frames,textures);
    assert(mock::barriers==3u);
    batch.shutdown(reinterpret_cast<DkQueue>(1));
    assert(!batch.ready()&&batch.used()==0u&&mock::live.empty());
    const auto waits=mock::waits;batch.shutdown(reinterpret_cast<DkQueue>(1));assert(mock::waits==waits);
    std::filesystem::remove_all(temporary);
    std::puts("surface batch lifecycle: allocation failures, ring spans, slot reuse and restart passed");
}
