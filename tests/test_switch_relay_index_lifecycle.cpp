#include "switch_d3d9_relay.hpp"
#include "enhancements/performance_overlay.hpp"
#include "platform/pc_surface_batch_reference.hpp"
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <future>
#include <mutex>
#include <stdexcept>
using namespace outrun::platform;
using namespace outrun::switch_runtime;
namespace outrun::enhancements {void performance_core_poll(){}}
namespace {
unsigned checks{};
void need(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
struct Gate {
    std::mutex mutex;std::condition_variable cv;bool entered{},released{};
    void wait(){std::unique_lock<std::mutex> lock(mutex);entered=true;cv.notify_all();cv.wait(lock,[&]{return released;});}
    void started(){std::unique_lock<std::mutex> lock(mutex);need(cv.wait_for(lock,std::chrono::seconds(2),[&]{return entered;}),"worker reaches controlled gate");}
    void release(){std::lock_guard<std::mutex> lock(mutex);released=true;cv.notify_all();}
    ~Gate(){release();}
};
struct Packet {
    PcSurfaceBatch value;PcSurfaceRecord records[2]{};PcSurfaceRange ranges[2]{{0,4,0,1},{0,4,0,1}};
    std::uint32_t encoded[7]{0,1,2,PcSurfaceBatch::Restart,512,513,514};
    Packet(const std::array<std::uint32_t,4>& buffers,std::uint32_t ib){value.vertex_buffers=buffers;value.vertex_bytes=4*36;value.index_buffer=ib;value.textures={100,101};value.vertex_shader=102;value.pixel_shader=103;value.declaration=104;value.records=records;value.record_count=2;value.ranges=ranges;value.encoded_indices=encoded;value.index_count=7;}
};
}
int main(){try{
    SwitchD3D9Device device;SwitchD3D9Relay relay(device);std::string error;need(relay.start(error),"actual Switch owner starts its worker");
    std::array<std::uint32_t,4> vertices{};for(auto& v:vertices)v=relay.create_vertex_buffer(4*36,0,0,0);relay.drain();
    Gate initial;relay.enqueue([&]{initial.wait();});initial.started();
    const auto ib=relay.create_index_buffer(6,0,0x65,1);auto* staged=relay.lock(ib,0,6,0);need(staged,"pending original IB exposes staging");const std::uint16_t triangle[3]{0,1,2};std::memcpy(staged,triangle,6);relay.unlock(ib);std::memset(staged,0xff,6);
    auto* partial=relay.lock(ib,2,2,0);need(partial==staged+2,"pending partial index write uses its original offset");const std::uint16_t middle=1;std::memcpy(partial,&middle,2);relay.unlock(ib);std::memset(staged,0xff,6);
    initial.release();relay.drain();need(!std::memcmp(device.bytes(ib),triangle,6),"queued full/partial uploads own bytes and preserve untouched original indices");
    need(device.writes(ib)==0,"index construction/upload leaves no persistent writer open");
    Packet packet(vertices,ib);relay.set_indices(ib);need(relay.try_draw_surface_batch(packet.value),"actual owner transports native proof request");relay.drain();need(device.cache.stats().full_checks==1&&device.cache.stats().hits==0,"first immutable IB proof is a miss");
    need(relay.try_draw_surface_batch(packet.value),"second actual owner packet accepted");relay.drain();need(device.cache.stats().hits==1,"production owner allows immutable IB proof reuse");
    const auto locks=device.locks,unlocks=device.unlocks;relay.take_stats();auto* vb=relay.lock(vertices[0],0,4,0);need(vb,"existing vertex map available");relay.unlock(vertices[0]);const auto vb_stats=relay.take_stats();need(!vb_stats.syncs&&!vb_stats.packets&&device.locks==locks&&device.unlocks==unlocks,"vertex direct-map fast path is unchanged");
    Gate pending;relay.enqueue([&]{pending.wait();});pending.started();auto write=std::async(std::launch::async,[&]{return relay.lock(ib,0,6,0);});need(write.wait_for(std::chrono::milliseconds(30))==std::future_status::timeout,"direct index Lock waits for previously queued consumers");pending.release();auto* direct=write.get();need(direct&&device.writes(ib)==1&&device.cache.entries()==0,"direct index writer revokes proof before returning storage");
    const std::uint16_t changed[3]{0,2,3};std::memcpy(direct,changed,6);relay.unlock(ib);relay.drain();need(device.writes(ib)==0,"queued index Unlock closes backend writer");need(!device.validate(packet.value),"old encoded stream cannot reuse proof after original IB write");
    direct=relay.lock(ib,0,6,0);need(direct,"original IB can be restored");std::memcpy(direct,triangle,6);relay.unlock(ib);relay.drain();need(relay.try_draw_surface_batch(packet.value),"restored IB transports valid proof");relay.drain();need(relay.try_draw_surface_batch(packet.value),"restored IB transports warm proof");relay.drain();need(device.cache.stats().hits==2,"restored immutable IB becomes cacheable again");
    need(!relay.lock(ib,7,1,0)&&device.writes(ib)==0,"invalid index lock opens no backend writer");
    auto* a=relay.lock(ib,0,6,0);auto* b=relay.lock(ib,0,6,0);need(a&&a==b&&device.writes(ib)==2,"nested direct index locks remain tracked");relay.unlock(ib);relay.drain();need(device.writes(ib)==1,"one Unlock cannot close another index writer");relay.unlock(ib);relay.drain();need(device.writes(ib)==0,"last nested index Unlock closes write epoch");
    need(device.validate(packet.value)&&device.cache.entries()==1,"immutable proof can be retained before final release");
    {Gate owned;relay.enqueue([&]{owned.wait();});owned.started();const auto hits=device.cache.stats().hits;need(relay.try_draw_surface_batch(packet.value),"owner accepts immutable copied transport");packet.records[0].frame0=4;packet.encoded[0]^=512u;owned.release();relay.drain();need(device.cache.stats().hits==hits+1,"worker consumes owned records/indices after producer source poisoning");packet.records[0].frame0=0;packet.encoded[0]^=512u;}
    for(bool native:{false,true}){g_surface_batches_native=native;device.accept_native=false;const auto refs=device.reference_draws;need(relay.try_draw_surface_batch(packet.value),"owner accepts complete forced/reference transport");relay.drain();need(device.reference_draws==refs+2u,"native Off or decline replays every original record");}g_surface_batches_native=true;device.accept_native=true;
    const auto attempts=device.attempts;packet.encoded[0]^=512u;need(!relay.try_draw_surface_batch(packet.value),"producer rejects corrupt encoded word before publish");relay.drain();need(device.attempts==attempts,"bad producer word creates no backend request");packet.encoded[0]^=512u;
    const auto size=pc_surface_batch_inline_size(packet.value.record_count,packet.value.index_count);std::vector<std::uint8_t> wire(size);need(pc_surface_batch_write_inline(wire.data(),wire.size(),packet.value),"valid transport fixture writes");PcSurfaceBatch decoded;need(pc_surface_batch_read_inline(wire.data(),wire.size(),decoded),"public transport reader validates fixture");const_cast<std::uint32_t*>(decoded.encoded_indices)[0]^=512u;
    need(!pc_surface_batch_read_inline(wire.data(),wire.size(),decoded),"public reader retains corrupt-word rejection");need(pc_surface_batch_detail::read_inline_validated_transport(wire.data(),wire.size(),decoded),"internal boundary checks metadata without duplicate word scan");const auto refs=device.reference_draws;need(!device.try_draw_surface_batch(decoded),"native independent original-IB proof rejects corrupted owned word");need(!pc_draw_surface_batch_reference(device,decoded)&&device.reference_draws==refs,"native refusal or Off cannot silently draw/drop corrupted reference transport");
    relay.set_indices(0);relay.release(ib);relay.drain();need(device.cache.entries()==0,"ordered unbind and final IB release revoke every retained proof");
    std::printf("Switch relay index lifecycle: %u checks; actual production owner, queued/stalled writes, live proof cache and unchanged VB path passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"check %u failed: %s\n",checks,e.what());return 1;}}
