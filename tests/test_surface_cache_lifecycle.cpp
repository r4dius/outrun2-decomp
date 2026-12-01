#include "platform/pc_soft_d3d9.hpp"
#include "platform/pc_surface_index_validation_cache.hpp"
#include <cstdio>
#include <cstring>
#include <limits>
#include <stdexcept>
using namespace outrun::platform;
namespace {
unsigned checks{};
void require(bool condition,const char* message){++checks;if(!condition)throw std::runtime_error(message);}
struct Inspect:PcSoftD3D9Device {
    Inspect():PcSoftD3D9Device(8,8){}
    std::uint64_t epoch()const{return adopt_epoch_;}
    void epoch_for_test(std::uint64_t value){adopt_epoch_=value;}
    std::uint32_t locked(std::uint32_t handle)const{const auto* o=object(handle);return o?o->buffer_locked:0;}
    void lock_count_for_test(std::uint32_t handle,std::uint32_t value){object(handle)->buffer_locked=value;}
    const std::uint8_t* bytes(std::uint32_t handle)const{const auto* o=object(handle);return o?o->bytes.data():nullptr;}
};
struct Fixture {
    PcSurfaceBatch packet{};PcSurfaceRecord records[2]{};PcSurfaceRange ranges[2]{{0,4,0,1},{0,4,0,1}};
    std::uint32_t indices[7]{0,1,2,PcSurfaceBatch::Restart,512,513,514};
    explicit Fixture(std::uint32_t handle){
        packet.vertex_buffers={1,2,3,4};packet.vertex_bytes=4*36;packet.index_buffer=handle;
        packet.textures={5,6};packet.vertex_shader=7;packet.pixel_shader=8;packet.declaration=9;
        packet.records=records;packet.record_count=2;packet.ranges=ranges;packet.encoded_indices=indices;packet.index_count=7;
    }
};
}
int main(){try{
    Inspect source,destination;PcD3D9Device& api=source;
    require(source.epoch()==1&&destination.epoch()==1,"initial lifetime epochs are nonzero");
    const auto ib=api.create_index_buffer(6,0,0,0);require(ib!=0,"index buffer exists");
    require(!api.lock(ib,7,1,0)&&source.locked(ib)==0,"failed lock does not open a write epoch");
    auto* bytes=api.lock(ib,0,6,0);require(bytes&&source.locked(ib)==1,"successful virtual lock opens write epoch");
    const std::uint16_t triangle[3]{0,1,2};std::memcpy(bytes,triangle,sizeof triangle);
    require(api.lock(ib,0,6,0)==bytes&&source.locked(ib)==2,"nested locks remain conservative");
    api.unlock(ib);require(source.locked(ib)==1,"one unlock cannot close another writer");
    Fixture fixture(ib);PcSurfaceIndexValidationCache cache;
    require(cache.validate(fixture.packet,source.bytes(ib),6,source.epoch(),!source.locked(ib)),"locked source fully validates");
    require(cache.entries()==0&&cache.stats().hits==0,"open writer cannot leave a reusable proof");
    api.unlock(ib);require(source.locked(ib)==0,"last unlock closes write epoch");
    api.unlock(ib);require(source.locked(ib)==0,"unmatched unlock does not underflow");
    require(cache.validate(fixture.packet,source.bytes(ib),6,source.epoch()),"unlocked source validates");
    require(cache.validate(fixture.packet,source.bytes(ib),6,source.epoch())&&cache.stats().hits==1,"same source proof is reusable");
    const auto pointer=source.bytes(ib);
    const auto checks_before=cache.stats().full_checks;
    PcSoftD3D9Device* generic_destination=&destination;generic_destination->adopt(source);
    require(source.epoch()==2&&destination.epoch()==2,"nonvirtual adoption advances donor and recipient epochs");
    require(destination.bytes(ib)==pointer&&!source.bytes(ib),"adoption moves storage without changing its address");
    require(cache.validate(fixture.packet,destination.bytes(ib),6,destination.epoch())&&cache.stats().full_checks==checks_before+1,
            "identical pointer and handle cannot reuse a proof across adoption");
    const auto reused=source.create_index_buffer(6,0,0,0);require(reused==ib,"donor handle namespace may restart");
    const auto self_epoch=destination.epoch();generic_destination->adopt(destination);
    require(destination.epoch()==self_epoch,"self-adoption leaves the lifetime unchanged");
    destination.lock_count_for_test(ib,std::numeric_limits<std::uint32_t>::max());
    require(destination.lock(ib,0,6,0)&&destination.locked(ib)==std::numeric_limits<std::uint32_t>::max(),"write-lock saturation remains open");
    destination.unlock(ib);require(destination.locked(ib)==std::numeric_limits<std::uint32_t>::max(),"saturated write epoch never becomes cacheable");
    source.epoch_for_test(std::numeric_limits<std::uint64_t>::max());destination.epoch_for_test(std::numeric_limits<std::uint64_t>::max());
    destination.adopt(source);require(source.epoch()==0&&destination.epoch()==0,"lifetime wrap becomes permanently uncacheable");
    Inspect third;source.adopt(third);require(source.epoch()==0&&third.epoch()==2,"zero lifetime is never reused after another adoption");
    std::printf("Surface cache lifecycle: %u checks passed\n",checks);return 0;
}catch(const std::exception& failure){std::fprintf(stderr,"check %u failed: %s\n",checks,failure.what());return 1;}}
