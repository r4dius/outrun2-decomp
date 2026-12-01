// Ordered complete replay, native refusal, owned inline spans and ring wrapping.
#include "platform/pc_surface_batch_reference.hpp"
#include "platform/pc_d3d9_state.hpp"
#include "render/d3d9_relay.hpp"
#include "render/d3d9_compact_packets.hpp"
#include "enhancements/hud_widescreen.hpp"
#include "platform/soft_particle_context.hpp"
#include "platform/render_worker_device.hpp"
#include <cstdlib>
#include <cstdio>
#include <future>
#include <new>
#include <stdexcept>
#include <vector>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
namespace {thread_local bool count_allocations{};thread_local unsigned allocations{};}
void* operator new(std::size_t size){if(count_allocations)++allocations;if(auto* p=std::malloc(size?size:1))return p;throw std::bad_alloc();}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}
using namespace outrun;
using namespace outrun::platform;
namespace {
unsigned checks;
void need(bool ok,const char* text){++checks;if(!ok)throw std::runtime_error(text);}
using Words=std::vector<std::uint32_t>;
struct Fixture {
    std::vector<PcSurfaceRecord> records{3};
    std::vector<PcSurfaceRange> ranges{{2,6,5,3},{8,4,12,1},{1,6,20,2}};
    std::vector<std::uint32_t> encoded;
    PcSurfaceBatch batch()const{
        PcSurfaceBatch b;b.vertex_buffers={101,102,103,104};b.vertex_offsets={4,8,12,16};b.vertex_bytes=16*36;b.index_buffer=500;
        b.textures={701,702};b.vertex_shader=801;b.pixel_shader=802;b.declaration=803;b.vertex_signature=103;b.pixel_signature=17;
        for(unsigned material=0;material<2;++material)for(unsigned type=0;type<14;++type)b.samplers[material][type]=0xa0000000u+material*0x100u+type;
        b.records=records.data();b.ranges=ranges.data();b.record_count=unsigned(records.size());b.encoded_indices=encoded.data();b.index_count=unsigned(encoded.size());return b;
    }
    Fixture(){
        for(unsigned i=0;i<3;++i){auto& r=records[i];r.frame0=i;r.frame1=3-i;r.material=i&1;
            std::uint32_t bits[24];for(unsigned k=0;k<24;++k)bits[k]=0x3e000000u+i*0x1000u+k;
            bits[i]=0x80000000u;bits[20+i]=0x7fc00100u+i;
            std::memcpy(r.wvp.data(),bits,64);std::memcpy(r.blend.data(),bits+16,16);std::memcpy(r.light_direction.data(),bits+20,16);
            if(i)encoded.push_back(PcSurfaceBatch::Restart);
            for(unsigned k=0;k<ranges[i].primitives+2;++k)encoded.push_back((i<<PcSurfaceBatch::VertexBits)+unsigned(ranges[i].base_vertex)+(k==3?2:k));
        }
    }
    void compact_indices(){
        records[0].reserved=records[2].reserved=PcSurfaceRecord::CompactStrip;
        // Same complete original fallback ranges; only repeated-index
        // degenerates disappear from the independently checked GPU transport.
        encoded={2,3,4,PcSurfaceBatch::Restart,512+8,512+9,512+10,PcSurfaceBatch::Restart,1024+1,1024+2,1024+3};
    }
};
class Probe:public PcD3D9StateDevice {
public:
    bool accept{},capture{true};unsigned attempts{},native{},dips{},mutations{},throw_draw{};
    std::vector<Words> seen;std::vector<PcSurfaceRecord> captured_records;std::vector<PcSurfaceRange> captured_ranges;Words captured_indices;
    std::uint32_t create_vertex_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{return 0;}
    std::uint32_t create_index_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{return 0;}
    std::uint8_t* lock(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{return nullptr;}
    void unlock(std::uint32_t)override{}
    std::uint32_t create_vertex_declaration(const PcVertexElement*)override{return 0;}
    std::uint32_t create_vertex_shader(const std::uint32_t*)override{return 0;}
    std::uint32_t create_pixel_shader(const std::uint32_t*)override{return 0;}
    std::uint32_t create_texture_from_file(const PcTextureFileRequest&)override{return 0;}
    void release(std::uint32_t)override{}
    std::uint32_t get_declaration(std::uint32_t,PcVertexElement*)override{return 0;}
    void set_vertex_shader_constant_f(std::uint32_t at,const float* data,std::uint32_t count)override{++mutations;PcD3D9StateDevice::set_vertex_shader_constant_f(at,data,count);}
    void set_stream_source(std::uint32_t s,std::uint32_t b,std::uint32_t o,std::uint32_t stride)override{++mutations;PcD3D9StateDevice::set_stream_source(s,b,o,stride);}
    void set_indices(std::uint32_t value)override{++mutations;PcD3D9StateDevice::set_indices(value);}
    void set_texture(std::uint32_t s,std::uint32_t value)override{++mutations;PcD3D9StateDevice::set_texture(s,value);}
    void set_sampler_state(std::uint32_t s,std::uint32_t t,std::uint32_t value)override{++mutations;PcD3D9StateDevice::set_sampler_state(s,t,value);}
    void observe(unsigned type,int base,unsigned min,unsigned vertices,unsigned start,unsigned primitives){
        if(!capture)return;Words value{type,unsigned(base),min,vertices,start,primitives};
        const auto add=[&](const void* p,unsigned words){const auto at=value.size();value.resize(at+words);std::memcpy(value.data()+at,p,words*4u);};
        add(vs_constants[7].data(),4);add(vs_constants[37].data(),4);add(vs_constants[64].data(),16);
        for(unsigned i=0;i<2;++i){value.push_back(streams[i].buffer);value.push_back(streams[i].offset);value.push_back(streams[i].stride);}
        value.insert(value.end(),sampler[0].begin(),sampler[0].end());value.push_back(textures[0]);value.push_back(indices);
        value.push_back(enhancements::ui_layer_context());value.push_back(g_pc_soft_particles);seen.push_back(std::move(value));
    }
    std::uint32_t draw_indexed_primitive(std::uint32_t type,std::int32_t base,std::uint32_t min,std::uint32_t vertices,std::uint32_t start,std::uint32_t primitives)override{
        ++dips;if(throw_draw&&dips==throw_draw)throw std::runtime_error("injected draw failure");observe(type,base,min,vertices,start,primitives);return 0;
    }
    bool try_draw_surface_batch(const PcSurfaceBatch& b)override{
        ++attempts;if(!accept)return false;++native;
        if(capture){captured_records.assign(b.records,b.records+b.record_count);captured_ranges.assign(b.ranges,b.ranges+b.record_count);captured_indices.assign(b.encoded_indices,b.encoded_indices+b.index_count);
            for(unsigned i=0;i<b.record_count;++i){pc_surface_batch_apply_record(*this,b,i);const auto& range=b.ranges[i];observe(5,range.base_vertex,0,range.vertices,range.start,range.primitives);}}
        return true;
    }
};
std::vector<std::uint8_t> state(const PcD3D9StateDevice& d){
    std::vector<std::uint8_t> out;const auto add=[&](const void* p,std::size_t n){const auto* bytes=static_cast<const std::uint8_t*>(p);out.insert(out.end(),bytes,bytes+n);};
    add(d.render.data(),sizeof d.render);add(d.stage.data(),sizeof d.stage);add(d.sampler.data(),sizeof d.sampler);add(d.textures.data(),sizeof d.textures);
    add(d.vs_constants.data(),sizeof d.vs_constants);add(d.ps_constants.data(),sizeof d.ps_constants);add(d.streams.data(),sizeof d.streams);
    add(&d.indices,4);add(&d.declaration,4);add(&d.vertex_shader,4);add(&d.pixel_shader,4);return out;
}
void initialize(PcD3D9Device& d,const PcSurfaceBatch& b){
    std::array<float,256*4> constants;for(unsigned i=0;i<constants.size();++i){const auto bits=0x3c000000u+i;std::memcpy(&constants[i],&bits,4);}
    d.set_vertex_shader_constant_f(0,constants.data(),256);d.set_pixel_shader_constant_f(0,constants.data(),8);
    for(unsigned i=0;i<256;++i)d.set_render_state(i,i^0xb0000000u);
    for(unsigned i=0;i<8;++i)for(unsigned k=0;k<33;++k)d.set_texture_stage_state(i,k,0x90000000u+i*64+k);
    for(unsigned i=1;i<16;++i){d.set_texture(i,900+i);for(unsigned k=0;k<14;++k)d.set_sampler_state(i,k,0x80000000u+i*16+k);}
    d.set_stream_source(2,1201,44,16);d.set_stream_source(3,1202,48,20);
    d.set_vertex_shader(b.vertex_shader);d.set_pixel_shader(b.pixel_shader);d.set_vertex_declaration(b.declaration);d.set_indices(b.index_buffer);
    pc_surface_batch_apply_record(d,b,b.record_count-1);
}
std::vector<Words> expected(const PcSurfaceBatch& b,unsigned ui,bool soft){
    std::vector<Words> result;
    for(unsigned i=0;i<b.record_count;++i){const auto& r=b.records[i];const auto& range=b.ranges[i];Words value{5,unsigned(range.base_vertex),0,range.vertices,range.start,range.primitives};
        const auto add=[&](const void* p,unsigned words){const auto at=value.size();value.resize(at+words);std::memcpy(value.data()+at,p,words*4);};
        add(r.blend.data(),4);add(r.light_direction.data(),4);add(r.wvp.data(),16);
        for(unsigned frame:{r.frame0,r.frame1}){value.push_back(b.vertex_buffers[frame]);value.push_back(b.vertex_offsets[frame]);value.push_back(b.stride);}
        value.insert(value.end(),b.samplers[r.material].begin(),b.samplers[r.material].end());value.push_back(b.textures[r.material]);value.push_back(b.index_buffer);value.push_back(ui);value.push_back(soft);result.push_back(std::move(value));
    }return result;
}
void reference_and_validation(){
    Fixture f;auto b=f.batch();need(pc_surface_batch_valid(b),"fixture invalid");Probe d;initialize(d,b);const auto before=state(d);
    need(pc_draw_surface_batch_reference(d,b)&&d.seen==expected(b,0,false)&&state(d)==before,"reference loses order/raw constants/DIP args/LAST or shared state");
    Probe throwing;initialize(throwing,b);const auto last=state(throwing);throwing.throw_draw=2;bool failed=false;
    try{pc_draw_surface_batch_reference(throwing,b);}catch(const std::runtime_error&){failed=true;}
    need(failed&&state(throwing)==last,"exception does not restore LAST dynamic state");
    const auto reject=[&](const PcSurfaceBatch& bad){const auto mutations=d.mutations,draws=d.dips;const auto refs=g_surface_batches_reference_runs.load();
        need(!pc_surface_batch_valid(bad)&&!pc_draw_surface_batch_reference(d,bad),"malformed batch accepted");
        need(d.mutations==mutations&&d.dips==draws&&g_surface_batches_reference_runs.load()==refs&&state(d)==before,"malformed batch partially changes state/draws");};
    for(unsigned count:{0u,513u,0xffffffffu}){auto x=b;x.record_count=count;reject(x);}
    for(unsigned count:{0u,0xffffffffu}){auto x=b;x.index_count=count;reject(x);}
    {auto x=b;x.records=nullptr;reject(x);x=b;x.ranges=nullptr;reject(x);x=b;x.encoded_indices=nullptr;reject(x);}
    for(unsigned bytes:{0u,513u*36u}){auto x=b;x.vertex_bytes=bytes;reject(x);}
    {auto x=b;x.vertex_offsets[3]=0xfffffffcu;reject(x);x=b;x.vertex_buffers[3]=0;reject(x);x=b;x.stride=35;reject(x);x=b;x.textures[1]=0;reject(x);}
    for(unsigned field=0;field<4;++field){auto saved=f.records.back();auto& r=f.records.back();if(field==0)r.frame0=4;if(field==1)r.frame1=4;if(field==2)r.material=2;if(field==3)r.reserved=2;reject(f.batch());r=saved;}
    for(unsigned field=0;field<5;++field){auto saved=f.ranges.back();auto& r=f.ranges.back();if(field==0)r.base_vertex=-1;if(field==1)r.vertices=0;if(field==2)r.vertices=0xffffffffu;if(field==3)r.start=0xffffffffu;if(field==4)r.primitives=0xffffffffu;reject(f.batch());r=saved;}
    for(unsigned i=0;i<f.encoded.size();++i){const auto saved=f.encoded[i];f.encoded[i]^=0x200;reject(f.batch());f.encoded[i]=saved;}
    pc_texture_redirect_set(701,702);pc_texture_redirect_set(702,703);reject(b);pc_texture_redirect_set(701,0);pc_texture_redirect_set(702,0);
    const auto size=pc_surface_batch_inline_size(b.record_count,b.index_count);std::vector<std::uint8_t> wire(size,0xca);
    need(pc_surface_batch_write_inline(wire.data(),wire.size(),b),"valid inline write fails");PcSurfaceBatch decoded;
    need(pc_surface_batch_read_inline(wire.data(),wire.size(),decoded)&&pc_surface_batch_valid(decoded),"valid inline read fails");
    need(std::memcmp(decoded.records,b.records,b.record_count*sizeof(PcSurfaceRecord))==0&&std::memcmp(decoded.ranges,b.ranges,b.record_count*sizeof(PcSurfaceRange))==0&&std::memcmp(decoded.encoded_indices,b.encoded_indices,b.index_count*4u)==0,"inline payload changes source bits");
    for(std::size_t truncated:{std::size_t(0),sizeof(PcSurfaceBatchInlineHeader)-1,size-1}){const auto prior=decoded;need(!pc_surface_batch_read_inline(wire.data(),truncated,decoded)&&decoded.records==prior.records&&decoded.record_count==prior.record_count,"truncated packet changed output");}
    auto header=*reinterpret_cast<const PcSurfaceBatchInlineHeader*>(wire.data());header.index_count=0xffffffffu;std::memcpy(wire.data(),&header,sizeof header);
    need(!pc_surface_batch_read_inline(wire.data(),wire.size(),decoded),"overflow inline packet accepted");
    need(!pc_surface_batch_detail::read_inline_validated_transport(wire.data(),wire.size(),decoded),"internal reader accepts overflowing header");
    need(pc_surface_batch_write_inline(wire.data(),wire.size(),b),"restore valid transport after bad header");
    need(pc_surface_batch_detail::read_inline_validated_transport(wire.data(),wire.size(),decoded),"internal reader rejects valid owned metadata");
    auto* owned_record=const_cast<PcSurfaceRecord*>(decoded.records);const auto saved_frame=owned_record[0].frame0;owned_record[0].frame0=4;
    const auto prior=decoded;need(!pc_surface_batch_detail::read_inline_validated_transport(wire.data(),wire.size(),decoded)&&decoded.records==prior.records,"internal reader fails to atomically reject malformed live metadata");owned_record[0].frame0=saved_frame;
    auto* encoded=const_cast<std::uint32_t*>(decoded.encoded_indices);encoded[0]^=512u;
    need(!pc_surface_batch_read_inline(wire.data(),wire.size(),decoded),"public reader lost full encoded-word validation");
    need(pc_surface_batch_detail::read_inline_validated_transport(wire.data(),wire.size(),decoded),"internal owned boundary performs a duplicate encoded-word validation");
    const auto draws=d.dips;need(!pc_draw_surface_batch_reference(d,decoded)&&d.dips==draws,"corrupt internal span bypasses complete reference validation");encoded[0]^=512u;
#ifdef _WIN32
    SYSTEM_INFO system{};GetSystemInfo(&system);const auto page_bytes=std::size_t(system.dwPageSize);
    const auto prefix=sizeof(PcSurfaceBatchInlineHeader)+b.record_count*(sizeof(PcSurfaceRecord)+sizeof(PcSurfaceRange));
    need(prefix<page_bytes&&wire.size()-prefix<page_bytes,"bounded protected-page fixture");
    auto* pages=static_cast<std::uint8_t*>(VirtualAlloc(nullptr,page_bytes*2u,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));need(pages!=nullptr,"allocate protected encoded transport");
    auto* start=pages+page_bytes-prefix;std::memcpy(start,wire.data(),wire.size());DWORD previous{};
    need(VirtualProtect(pages+page_bytes,page_bytes,PAGE_NOACCESS,&previous)!=0,"protect encoded word page");
    const bool no_scan=pc_surface_batch_detail::read_inline_validated_transport(start,wire.size(),decoded);
    DWORD unused{};need(VirtualProtect(pages+page_bytes,page_bytes,previous,&unused)!=0,"restore encoded page access");
    need(no_scan,"internal reader reads no encoded words");need(VirtualFree(pages,0,MEM_RELEASE)!=0,"release protected transport");
#endif
    f.compact_indices();b=f.batch();Probe compact;initialize(compact,b);const auto compact_last=state(compact);
    need(pc_surface_batch_valid(b),"known compact record flag rejected");
    need(pc_draw_surface_batch_reference(compact,b)&&compact.seen==expected(b,0,false)&&state(compact)==compact_last,
        "compact transport changed original reference ranges or LAST state");
}
void relay_cases(){
    for(bool indices_compact:{false,true})for(bool compact:{false,true})for(unsigned mode=0;mode<3;++mode){
        render::g_relay_compact_packets=compact;render::g_relay_defer_constants=compact;render::g_relay_context_fast=compact;
        Fixture f;if(indices_compact)f.compact_indices();auto b=f.batch();Probe d;d.accept=mode!=1;g_surface_batches_native=mode!=2;
        render::D3D9Relay queue(d);initialize(queue,b);queue.drain();const auto last=state(d),mirror=state(queue);const auto want=expected(b,3,true);
        std::promise<void> entered,release;auto released=release.get_future().share();queue.enqueue([&]{entered.set_value();released.wait();});entered.get_future().wait();
        unsigned made=0;bool accepted=false;{enhancements::UiLayerFlushScope ui(true,true);SoftParticleScope soft(true);allocations=0;count_allocations=true;accepted=queue.try_draw_surface_batch(b);count_allocations=false;made=allocations;}
        need(accepted&&made==0&&state(queue)==mirror,"relay allocates batch owner or changes LAST logical mirror");
        // Poison live source allocations before releasing the worker. A
        // shallow borrowed-pointer capture fails deterministically without
        // needing to dereference freed storage in the broken implementation.
        std::memset(f.records.data(),0xd5,f.records.size()*sizeof(PcSurfaceRecord));
        std::memset(f.ranges.data(),0xe7,f.ranges.size()*sizeof(PcSurfaceRange));std::fill(f.encoded.begin(),f.encoded.end(),0xdeadbeefu);
        b={};f.records.clear();f.ranges.clear();f.encoded.clear();release.set_value();queue.drain();
        need(d.seen==want&&state(d)==last,"relay loses borrowed data/order/context/shared or LAST state");
        need(d.attempts==(mode==2?0u:1u)&&d.native==(mode==0?1u:0u)&&d.dips==(mode==0?0u:3u),"native accept/refusal/forced reference path mismatch");
    }
    g_surface_batches_native=true;render::g_relay_compact_packets=false;render::g_relay_defer_constants=false;render::g_relay_context_fast=false;
    Fixture f;Probe d;render::D3D9Relay queue(d);initialize(queue,f.batch());queue.drain();queue.take_stats();auto bad=f.batch();f.records.back().material=2;
    need(!queue.try_draw_surface_batch(bad),"producer accepts invalid tail after earlier valid records");queue.drain();need(!d.dips&&!d.attempts&&!queue.take_stats().packets,"rejected producer packet left queued work");
}
void ring_wrap(){
    Fixture f;const auto prototype=f.records.front();f.records.assign(512,prototype);f.ranges.assign(512,PcSurfaceRange{0,3,0,1});f.encoded.clear();
    for(unsigned i=0;i<512;++i){if(i)f.encoded.push_back(PcSurfaceBatch::Restart);for(unsigned vertex=0;vertex<3;++vertex)f.encoded.push_back((i<<PcSurfaceBatch::VertexBits)|vertex);}
    Probe d;d.accept=true;d.capture=false;render::D3D9Relay queue(d);auto b=f.batch();initialize(queue,b);queue.drain();
    for(unsigned i=0;i<150;++i)need(queue.try_draw_surface_batch(b),"maximum-record packet rejected during wrap");
    queue.drain();need(d.native==150&&!d.dips,"ring padding/wrap loses or repeats surface packets");
    f.encoded.clear();for(unsigned i=0;i<512;++i){f.ranges[i].primitives=2046;if(i)f.encoded.push_back(PcSurfaceBatch::Restart);for(unsigned index=0;index<2048;++index)f.encoded.push_back((i<<PcSurfaceBatch::VertexBits)|(index%3u));}
    b=f.batch();need(pc_surface_batch_valid(b),"oversized valid packet fixture rejected");
    const auto calls=d.native;queue.take_stats();need(!queue.try_draw_surface_batch(b),"packet larger than half-ring accepted");queue.drain();
    need(d.native==calls&&!queue.take_stats().packets,"oversized packet partially entered the ring");
}
void redirect_boundary(){
    Fixture f;Probe d;d.accept=true;g_surface_batches_native=true;render::D3D9Relay queue(d);initialize(queue,f.batch());queue.drain();
    std::promise<void> entered,release;auto go=release.get_future().share();queue.enqueue([&]{entered.set_value();go.wait();});entered.get_future().wait();
    need(queue.try_draw_surface_batch(f.batch()),"pre-swap batch rejected");
    std::promise<void> drain_entered;auto drained=std::async(std::launch::async,[&]{drain_entered.set_value();static_cast<PcD3D9Device&>(queue).diagnostic_drain();});drain_entered.get_future().wait();
    const bool waited=drained.wait_for(std::chrono::milliseconds(20))==std::future_status::timeout;
    release.set_value();drained.get();queue.drain();
    need(waited&&d.native==1,"resource-boundary drain did not wait for accepted batch replay");
    pc_texture_redirect_set(701,702);need(!queue.try_draw_surface_batch(f.batch()),"redirect mutation accepts already-resolved packet IDs");pc_texture_redirect_set(701,0);
}
void traversal_forwarding(){
    Fixture f;Probe d;d.accept=true;initialize(d,f.batch());RenderWorkerDevice wrapper(d);
    need(wrapper.state_mirror()==&d&&wrapper.try_draw_surface_batch(f.batch())&&d.attempts==1,"idle traversal wrapper does not forward the batch/mirror");
    std::promise<void> entered,release;auto go=release.get_future().share();render_worker_start();
    render_worker_submit([&]{entered.set_value();go.wait();});entered.get_future().wait();
    const bool declined=!wrapper.try_draw_surface_batch(f.batch())&&d.attempts==1&&wrapper.state_mirror()==nullptr;
    bool forwarded=false;render_worker_submit([&]{forwarded=wrapper.state_mirror()==&d&&wrapper.try_draw_surface_batch(f.batch());});
    release.set_value();render_worker_fence_slow();render_worker_stop();
    need(declined,"busy main-thread traversal wrapper consumed borrowed spans");
    need(forwarded&&d.attempts==2,"traversal worker does not forward batch directly");
}
void diagnostic_contract(){
    if constexpr(gameplay_diag::Built){
        namespace gd=gameplay_diag;Fixture f;Probe d;d.accept=true;render::D3D9Relay queue(d);initialize(queue,f.batch());queue.drain();
        gd::command("diag counters on");gd::preset(1);gd::frame_begin(16,1000);queue.take_stats();
        need(queue.try_draw_surface_batch(f.batch()),"isolated batch not accepted as suppressed work");queue.drain();
        need(!d.attempts&&!d.dips&&gd::counters.draws_skipped==3&&!queue.take_stats().packets,"GPU draw isolation emits batch or loses original logical suppression counts");
        gd::preset(0);gd::command("diag tracking on");gd::frame_begin(16,2000);
        need(!queue.try_draw_surface_batch(f.batch()),"detailed binding attribution does not retain per-record original path");
        need(pc_draw_surface_batch_reference(queue,f.batch()),"detailed binding reference fallback failed");queue.drain();
        const auto& bindings=gd::resource_bindings();
        need(!d.attempts&&d.dips==3&&gd::counters.draws==3,"binding fallback loses original draw accounting");
        need(bindings.at(701)==2&&bindings.at(702)==1&&bindings.at(101)==1&&bindings.at(104)==1&&bindings.at(102)==2&&bindings.at(103)==2,"binding fallback records only LAST material/frame pair");
        gd::command("diag tracking off");gd::command("diag counters off");gd::preset(0);gd::frame_begin(32,3000);
    }
}
}
int main(){try{reference_and_validation();relay_cases();ring_wrap();redirect_boundary();traversal_forwarding();diagnostic_contract();std::printf("Surface batch transport: %u checks; complete reference/native refusal, raw spans, no producer heap, malformed atomicity, ring wrap, redirect drain and worker forwarding\n",checks);return 0;}
catch(const std::exception& e){count_allocations=false;std::fprintf(stderr,"Surface batch transport FAIL: %s\n",e.what());return 1;}}
