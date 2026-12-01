#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../switch/source/switch_surface_batch_validate.hpp"
#include <array>
#include <cassert>
#include <limits>
int main(){
    using namespace outrun::platform;using namespace outrun::switch_runtime;
    const std::uint16_t original[]{0,1,2,2,3,4,5,5,6};
    const PcSurfaceRecord records[]{PcSurfaceRecord{},PcSurfaceRecord{}};
    const PcSurfaceRange ranges[]{{32,7,0,2},{40,7,4,3}};
    std::array<std::uint32_t,10> encoded{32,33,34,34,PcSurfaceBatch::Restart,512+43,512+44,512+45,512+45,512+46};
    PcSurfaceBatch batch;batch.vertex_bytes=64u*36u;batch.records=records;batch.ranges=ranges;batch.record_count=2;batch.encoded_indices=encoded.data();batch.index_count=encoded.size();
    batch.vertex_buffers={1,2,3,4};batch.index_buffer=5;batch.vertex_shader=6;batch.pixel_shader=7;batch.declaration=8;batch.textures={9,10};
    auto valid=[&]{return switch_surface_indices_match(batch,reinterpret_cast<const std::uint8_t*>(original),sizeof original);};
    assert(valid());
    for(unsigned i=0;i<encoded.size();++i){const auto saved=encoded[i];encoded[i]^=1u;assert(!valid());encoded[i]=saved;}
    auto saved=batch;
    for(auto count:{0u,1u,513u,std::numeric_limits<unsigned>::max()}){batch.record_count=count;assert(!valid());}batch=saved;
    batch.index_count=9;assert(!valid());batch=saved;
    batch.vertex_bytes=36;assert(!valid());batch=saved;
    batch.vertex_bytes=513u*36u;assert(!valid());batch=saved;
    batch.stride=32;assert(!valid());batch=saved;
    std::array<PcSurfaceRange,2> changed_ranges{ranges[0],ranges[1]};batch.ranges=changed_ranges.data();
    changed_ranges[0].start=0xffffffffu;assert(!valid());changed_ranges[0]=ranges[0];
    changed_ranges[0].primitives=0xffffffffu;assert(!valid());changed_ranges[0]=ranges[0];
    changed_ranges[0].base_vertex=-1;assert(!valid());changed_ranges[0]=ranges[0];
    changed_ranges[0].vertices=1;assert(!valid());batch=saved;
    std::array<PcSurfaceRecord,2> changed_records{records[0],records[1]};batch.records=changed_records.data();
    changed_records[1].frame0=4;assert(!valid());changed_records[1]=records[1];
    changed_records[1].frame1=4;assert(!valid());changed_records[1]=records[1];
    changed_records[1].material=2;assert(!valid());changed_records[1]=records[1];
    changed_records[1].reserved=2;assert(!valid());batch=saved;
    assert(!switch_surface_indices_match(batch,nullptr,sizeof original));
    assert(!switch_surface_indices_match(batch,reinterpret_cast<const std::uint8_t*>(original),sizeof original-1u));
}
