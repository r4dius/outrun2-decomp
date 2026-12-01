// A deferred early menu flush must keep its 4:3 identity after the game
// thread leaves that scope; scene draws must never inherit another thread's UI.
#include "render/d3d9_relay.hpp"
#include "render/d3d9_state_packet.hpp"
#include "render/d3d9_compact_packets.hpp"
#include "platform/vehicle_model_draw.hpp"
#include "platform/soft_particle_context.hpp"
#include "platform/performance_trials.hpp"
#include "platform/render_worker_device.hpp"
#include "enhancements/hud_widescreen.hpp"
#include "system/dev_hooks.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <future>
#include <thread>
#include <stdexcept>
#include <vector>
using namespace outrun;
namespace {
unsigned checks;
void check(bool ok,const char* text){++checks;if(!ok){std::fprintf(stderr,"FAIL: %s\n",text);std::exit(1);}}
// DIP memo regression begin: this fixture also runs without a backend library.
struct MemoProbe:platform::PcD3D9StateDevice {
    std::uint32_t create_vertex_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{return 0;}
    std::uint32_t create_index_buffer(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{return 0;}
    std::uint8_t* lock(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{return nullptr;}
    void unlock(std::uint32_t)override{}
    std::uint32_t create_vertex_declaration(const platform::PcVertexElement*)override{return 0;}
    std::uint32_t create_vertex_shader(const std::uint32_t*)override{return 0;}
    std::uint32_t create_pixel_shader(const std::uint32_t*)override{return 0;}
    std::uint32_t create_texture_from_file(const platform::PcTextureFileRequest&)override{return 0;}
    std::uint32_t get_declaration(std::uint32_t,platform::PcVertexElement*)override{return 0;}
    void release(std::uint32_t)override{}
    std::uint32_t draw_indexed_primitive(std::uint32_t,std::int32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{return 0;}
};
void dip_memo_ownership(){
    MemoProbe source;
    source.render[168]=8;source.note_dip_state(7);source.render[24]=17;source.note_dip_state(11);
    source.sampler[3][10]=16;source.stage[2][5]=13;source.textures[4]=91;
    source.streams[1]={37,48,36};source.indices=41;source.declaration=43;source.vertex_shader=47;source.pixel_shader=53;
    source.vs_constants[7]={1.f,-0.f,3.f,4.f};source.ps_constants[2]={5.f,6.f,7.f,8.f};
    source.transform_world[12]=9.f;source.shader_prefetch_later=true;
    const std::uint32_t viewport[]{4,5,640,480,0,0x3f800000};source.set_viewport(viewport);
    const auto original=source.dip_states;const auto key=source.dip_states.rbegin()->first;
    auto same_state=[&](const MemoProbe& value){
        std::uint32_t actual[6]{};const_cast<MemoProbe&>(value).get_viewport(actual);
        return value.render==source.render&&value.sampler==source.sampler&&value.stage==source.stage&&value.textures==source.textures&&
            !std::memcmp(value.streams.data(),source.streams.data(),sizeof value.streams)&&
            value.indices==source.indices&&value.declaration==source.declaration&&value.vertex_shader==source.vertex_shader&&value.pixel_shader==source.pixel_shader&&
            !std::memcmp(value.vs_constants.data(),source.vs_constants.data(),sizeof value.vs_constants)&&
            !std::memcmp(value.ps_constants.data(),source.ps_constants.data(),sizeof value.ps_constants)&&
            value.transform_world==source.transform_world&&value.shader_prefetch_later==source.shader_prefetch_later&&
            !std::memcmp(actual,viewport,sizeof actual);
    };
    MemoProbe copied(source);
    check(copied.dip_states==original&&same_state(copied),"State copy construction preserves census values and unrelated pipeline state");
    copied.note_dip_state(3);
    check(source.dip_states==original&&copied.dip_states.at(key)==14,"Copied state increments its own census instead of the source memo");
    copied.note_dip_state(5);
    check(source.dip_states==original&&copied.dip_states.at(key)==19,"Repeated copied-state draws retain a local memo");
    MemoProbe assigned;assigned.render[168]=1;assigned.note_dip_state(101);
    assigned=source;
    check(assigned.dip_states==original&&same_state(assigned),"Nonempty state assignment replaces counts and preserves other state");
    assigned.note_dip_state(13);
    check(source.dip_states==original&&assigned.dip_states.at(key)==24,"State assignment never retains the source counter pointer");
    const auto copied_counts=copied.dip_states;source.note_dip_state(29);
    copied.note_dip_state(2);
    check(copied.dip_states.at(key)==copied_counts.at(key)+2&&source.dip_states.at(key)==40,"Source and copied memos remain independent after both counters change");
    auto destroyed_copy=[](){MemoProbe temporary;temporary.note_dip_state(19);return std::make_unique<MemoProbe>(temporary);}();
    destroyed_copy->note_dip_state(5);
    check(destroyed_copy->dip_states.size()==1&&destroyed_copy->dip_states.begin()->second==24,"Copy remains independent after source destruction");
    MemoProbe destroyed_assignment;
    {MemoProbe temporary;temporary.note_dip_state(23);destroyed_assignment=temporary;}
    destroyed_assignment.note_dip_state(7);
    check(destroyed_assignment.dip_states.size()==1&&destroyed_assignment.dip_states.begin()->second==30,"Assigned state survives source destruction");
    MemoProbe moving(assigned);const auto moving_counts=moving.dip_states;
    MemoProbe moved(std::move(moving));
    check(moved.dip_states==moving_counts&&same_state(moved),"State move construction preserves census and unrelated state");
    const auto moved_from_before=moving.dip_states.find(key);const auto moved_from_count=moved_from_before==moving.dip_states.end()?0:moved_from_before->second;
    moving.note_dip_state(2);
    check(moved.dip_states==moving_counts&&moving.dip_states.at(key)==moved_from_count+2,"Moved-from state cannot increment the moved-to census");
    moved.note_dip_state(3);
    check(moved.dip_states.at(key)==27&&moving.dip_states.at(key)==moved_from_count+2,"Both states acquire independent memos after a move");
    MemoProbe move_source(assigned),move_target;move_target.render[168]=1;move_target.note_dip_state(103);
    move_target=std::move(move_source);
    check(move_target.dip_states==moving_counts&&same_state(move_target),"Nonempty move assignment preserves transferred counts and state");
    const auto assigned_from_before=move_source.dip_states.find(key);const auto assigned_from_count=assigned_from_before==move_source.dip_states.end()?0:assigned_from_before->second;
    move_source.note_dip_state(5);move_target.note_dip_state(7);
    check(move_source.dip_states.at(key)==assigned_from_count+5&&move_target.dip_states.at(key)==31,"Move assignment clears both previous counter memos");
    const auto before_self=move_target.dip_states;move_target=move_target;move_target.note_dip_state(11);
    check(move_target.dip_states.at(key)==before_self.at(key)+11,"Self assignment safely reacquires its local counter");
    source.reset_state();source.note_dip_state(17);
    check(copied.dip_states.at(key)==copied_counts.at(key)+2,"Resetting source pipeline state cannot change a copied census");
}
// DIP memo regression end.
struct Observation {unsigned kind;bool ui,soft,full;std::uint32_t state{},constant{},offset{};};
class Probe:public platform::PcSoftD3D9Device {
public:
    Probe():PcSoftD3D9Device(64,48){}
    unsigned clears{};
    unsigned surface_calls{};
    platform::DiagnosticTextureAlpha alpha{};
    std::atomic<unsigned> alpha_calls{0};
    std::atomic<std::uint32_t> alpha_requested{0};
    platform::DiagnosticTextureAlpha diagnostic_texture_alpha(std::uint32_t physical_handle)override{
        alpha_requested.store(physical_handle,std::memory_order_relaxed);
        alpha_calls.fetch_add(1,std::memory_order_relaxed);
        return physical_handle==alpha.handle?alpha:platform::DiagnosticTextureAlpha{};
    }
    bool try_draw_surface_batch(const platform::PcSurfaceBatch&)override{++surface_calls;return true;}
    void clear(std::uint32_t flags,std::uint32_t colour,float depth,std::uint32_t stencil)override{
        ++clears;PcSoftD3D9Device::clear(flags,colour,depth,stencil);
    }
    void observe(unsigned kind){std::uint32_t constant;std::memcpy(&constant,vs_constants[0].data(),4);
        seen.push_back({kind,enhancements::ui_layer_flush(),platform::g_pc_soft_particles,enhancements::ui_layer_full_frame(),render[platform::d3d9::RS_TEXTUREFACTOR],constant,streams[0].offset});}
    std::uint32_t draw_indexed_primitive(std::uint32_t,std::int32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{observe(0);return 0;}
    void draw_primitive_up(std::uint32_t,std::uint32_t,const void*,std::uint32_t)override{observe(1);}
    void draw_indexed_primitive_up(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,const void*,std::uint32_t,const void*,std::uint32_t)override{observe(2);}
    class Sprite:public platform::PcD3DXSprite {
    public:
        explicit Sprite(Probe& p):p_(p){}
        void set_transform(const float[16])override{}
        void begin(std::uint32_t)override{p_.observe(3);}
        void draw(std::uint32_t,const std::int32_t*,const float*,const float*,std::uint32_t)override{p_.observe(4);}
        void end()override{p_.observe(5);}
    private:Probe& p_;
    } sprite_{*this};
    platform::PcD3DXSprite* sprite()override{return &sprite_;}
    std::array<unsigned,5> setters{};
    void set_stream_source(std::uint32_t i,std::uint32_t b,std::uint32_t o,std::uint32_t st)override{++setters[0];PcSoftD3D9Device::set_stream_source(i,b,o,st);}
    void set_transform(std::uint32_t i,const float* m)override{++setters[1];PcSoftD3D9Device::set_transform(i,m);}
    void set_light(std::uint32_t i,const std::uint32_t* l)override{++setters[2];PcSoftD3D9Device::set_light(i,l);}
    void light_enable(std::uint32_t i,std::uint32_t on)override{++setters[3];PcSoftD3D9Device::light_enable(i,on);}
    void set_material(const float* m)override{++setters[4];PcSoftD3D9Device::set_material(m);}
    std::vector<Observation> seen;
};
void group(render::D3D9Relay& relay,Probe& probe){
    float vertices[3][4]{};const std::uint16_t indices[]{0,1,2};
    relay.draw_indexed_primitive(4,0,0,3,0,1);
    relay.draw_primitive_up(4,1,vertices,sizeof(vertices[0]));
    relay.draw_indexed_primitive_up(4,0,3,1,indices,0x65,vertices,sizeof(vertices[0]));
    relay.sprite()->begin(0);relay.sprite()->draw(0,nullptr,nullptr,nullptr,0xffffffff);relay.sprite()->end();
    relay.enqueue([&]{probe.observe(6);});
}
void expected(const Probe& probe,const std::vector<bool>& flags){
    check(probe.seen.size()==flags.size()*7,"All recorded draw kinds and callbacks are replayed");
    for(std::size_t i=0;i<probe.seen.size();++i){
        check(probe.seen[i].kind==i%7,"Packet order retained");
        check(probe.seen[i].ui==flags[i/7],"Deferred draw retains its recorded early UI/scene placement");
    }
}
platform::DiagnosticTextureAlpha alpha_evidence(std::uint32_t handle){
    platform::DiagnosticTextureAlpha value{};value.known=true;value.handle=handle;value.minimum_alpha=128;
    value.width=7;value.height=5;value.levels=3;value.faces=1;value.format=0x31545844u;
    value.payload_crc32=0x89abcdefu;value.content_revision=0xfedcba98u;value.payload_bytes=0x1234000012340001ull;return value;
}
bool same_alpha(const platform::DiagnosticTextureAlpha& a,const platform::DiagnosticTextureAlpha& b){
    // Compare every field, never unspecified POD padding.
    return a.known==b.known&&a.handle==b.handle&&a.minimum_alpha==b.minimum_alpha&&a.width==b.width&&a.height==b.height&&
        a.levels==b.levels&&a.faces==b.faces&&a.format==b.format&&a.payload_crc32==b.payload_crc32&&
        a.content_revision==b.content_revision&&a.payload_bytes==b.payload_bytes;
}
void alpha_forwarding(){
    static_assert(std::is_trivially_copyable_v<platform::DiagnosticTextureAlpha>);
    Probe probe;platform::RenderWorkerDevice worker(probe);
    const auto physical=probe.create_texture(7,5,3,0,21,0);probe.alpha=alpha_evidence(physical);
    platform::pc_texture_redirect_set(physical,physical+0x1000u);
    check(same_alpha(worker.diagnostic_texture_alpha(physical),probe.alpha)&&probe.alpha_requested.load()==physical,
        "Serial traversal alpha query forwards exact POD and already-resolved physical handle without redirecting again");
    std::promise<void> entered,release;auto go=release.get_future().share();platform::render_worker_start();
    platform::render_worker_submit([&]{entered.set_value();go.wait();});entered.get_future().wait();
    const auto calls=probe.alpha_calls.load();
    auto main_query=std::async(std::launch::async,[&]{return worker.diagnostic_texture_alpha(physical);});
    const bool nonblocking=main_query.wait_for(std::chrono::seconds(2))==std::future_status::ready;
    platform::DiagnosticTextureAlpha main_value{};if(nonblocking)main_value=main_query.get();
    platform::DiagnosticTextureAlpha worker_value{};bool on_worker=false;
    platform::render_worker_submit([&]{on_worker=platform::render_worker_thread();worker_value=worker.diagnostic_texture_alpha(physical);});
    const auto before_release=probe.alpha_calls.load();release.set_value();platform::render_worker_fence_slow();
    // Even when the queue is idle, a running traversal owns its resources.
    const auto idle_value=worker.diagnostic_texture_alpha(physical);platform::render_worker_stop();
    if(!nonblocking)(void)main_query.get();
    check(nonblocking&&same_alpha(main_value,{})&&before_release==calls,
        "Main traversal alpha query returns fully unknown without waiting for or inspecting a stalled worker");
    check(on_worker&&same_alpha(worker_value,probe.alpha)&&probe.alpha_requested.load()==physical,
        "Actual traversal worker forwards the complete physical alpha query directly");
    check(same_alpha(idle_value,{}),"Main traversal alpha query stays unknown while the worker runs, even with no pending commands");
    check(same_alpha(worker.diagnostic_texture_alpha(physical),probe.alpha),"Stopped traversal resumes serial alpha forwarding");
    platform::pc_texture_redirect_set(physical,0);

    for(bool compact:{false,true}){
        render::g_relay_compact_packets=compact;Probe device;render::D3D9Relay relay(device);
        std::promise<void> relay_entered,relay_release;auto relay_go=relay_release.get_future().share();
        relay.enqueue([&]{relay_entered.set_value();relay_go.wait();});relay_entered.get_future().wait();
        const auto handle=relay.create_texture(7,5,3,0,21,0);const auto expected=alpha_evidence(handle);
        relay.enqueue([&,expected]{std::uint32_t width=0,height=0;
            if(!device.texture_level_size(handle,0,width,height)||width!=expected.width||height!=expected.height)
                throw std::runtime_error("Alpha metadata mutation preceded its queued texture creation");
            device.alpha=expected;});
        platform::pc_texture_redirect_set(handle,handle+0x2000u);
        auto read=std::async(std::launch::async,[&]{return relay.diagnostic_texture_alpha(handle);});
        const bool drained=read.wait_for(std::chrono::milliseconds(100))==std::future_status::timeout;
        const auto calls_before_release=device.alpha_calls.load();relay_release.set_value();const auto value=read.get();
        check(drained&&calls_before_release==0,"Relay alpha query waits for queued texture creation and metadata mutation before its getter");
        check(same_alpha(value,expected)&&device.alpha_requested.load()==handle&&device.alpha_calls.load()==1,
            "Relay alpha getter observes completed metadata and preserves every POD field and physical handle");
        check(same_alpha(relay.diagnostic_texture_alpha(handle+1u),{}),"Relay alpha getter preserves an unknown physical resource result");
        platform::pc_texture_redirect_set(handle,0);relay.release(handle);relay.drain();
    }
    render::g_relay_compact_packets=false;
}
void query_policy(bool fixed_clock,bool async_requested){
    // Run each mode in a separate process: production reads the profile flag once.
#ifdef _WIN32
    check(_putenv_s("OR2_HOST_ASYNC_QUERIES",async_requested?"1":"")==0,"Set isolated query policy environment");
#else
    check((async_requested?setenv("OR2_HOST_ASYNC_QUERIES","1",1):unsetenv("OR2_HOST_ASYNC_QUERIES"))==0,
        "Set isolated query policy environment");
#endif
    platform::dev_hooks().fixed_clock=fixed_clock;
    bool asynchronous=!fixed_clock;
#if defined(OR2_DEV_HOST_HOOKS)
    asynchronous=asynchronous||async_requested;
#endif
    class QueryProbe final:public platform::PcSoftD3D9Device {
    public:
        QueryProbe():PcSoftD3D9Device(64,48){}
        std::atomic<unsigned> reads{0},issues{0};
        std::uint32_t query_get_data(std::uint32_t,std::uint32_t& samples)override{
            reads.fetch_add(1,std::memory_order_relaxed);samples=713u;return 0u;
        }
        void query_issue(std::uint32_t query,std::uint32_t flags)override{
            issues.fetch_add(1,std::memory_order_relaxed);PcSoftD3D9Device::query_issue(query,flags);
        }
    } device;
    render::D3D9Relay queue(device);
    const auto handle=device.create_occlusion_query();
    queue.query_issue(handle,2u);queue.query_issue(handle,1u);queue.drain();
    check(device.issues.load()==2u,"Query BEGIN/END reaches the worker in order");
    std::promise<void> entered,release;const auto go=release.get_future().share();
    queue.enqueue([&]{entered.set_value();go.wait();});entered.get_future().wait();
    struct Result {std::uint32_t status{},samples{};};
    auto poll=std::async(std::launch::async,[&]{Result value;value.samples=0xfeedu;
        value.status=queue.query_get_data(handle,value.samples);return value;});
    const bool returned=poll.wait_for(std::chrono::milliseconds(asynchronous?2000:150))==std::future_status::ready;
    const auto reads_while_stalled=device.reads.load(std::memory_order_relaxed);
    release.set_value();const auto first=poll.get();queue.drain();
    check(returned==asynchronous,"Issued query profile poll is nonblocking; fixed-clock reference capture still drains");
    check(reads_while_stalled==0u,"No backend query getter bypasses the stalled worker");
    if(asynchronous){
        check(first.status==1u&&first.samples==0u,"Pending async poll returns S_FALSE without inventing samples");
        check(device.reads.load()==1u,"Exactly one queued poll reads the backend after release");
        std::promise<void> cache_entered,cache_release;const auto cache_go=cache_release.get_future().share();
        queue.enqueue([&]{cache_entered.set_value();cache_go.wait();});cache_entered.get_future().wait();
        auto cached=std::async(std::launch::async,[&]{Result value;value.status=queue.query_get_data(handle,value.samples);return value;});
        const bool cache_returned=cached.wait_for(std::chrono::seconds(2))==std::future_status::ready;
        const auto cached_reads=device.reads.load();cache_release.set_value();const auto value=cached.get();queue.drain();
        check(cache_returned&&value.status==0u&&value.samples==713u,"Completed async answer is consumed without another drain");
        check(cached_reads==1u&&device.reads.load()==1u,"Cached query result does not issue or directly perform another read");
    }else{
        check(first.status==0u&&first.samples==713u&&device.reads.load()==1u,
            "Fixed-clock capture receives the exact device answer after its reference fence");
    }
    // No relay issue history still requires the existing safe direct-call fence.
    const auto unissued=device.create_occlusion_query();
    std::promise<void> unknown_entered,unknown_release;const auto unknown_go=unknown_release.get_future().share();
    queue.enqueue([&]{unknown_entered.set_value();unknown_go.wait();});unknown_entered.get_future().wait();
    auto unknown=std::async(std::launch::async,[&]{Result value;value.status=queue.query_get_data(unissued,value.samples);return value;});
    const bool unknown_waited=unknown.wait_for(std::chrono::milliseconds(150))==std::future_status::timeout;
    unknown_release.set_value();const auto unknown_value=unknown.get();queue.drain();
    check(unknown_waited&&unknown_value.status==0u&&unknown_value.samples==713u,
        "Query without relay issue history retains safe synchronous fallback in every policy");
}
void buffer_read_lifetime(){
    struct BufferProbe:platform::PcSoftD3D9Device {
        BufferProbe():PcSoftD3D9Device(16,16){}
        bool views{true};unsigned locks{},unlocks{};
        std::uint8_t* lock(unsigned h,unsigned off,unsigned size,unsigned flags)override{
            auto* data=PcSoftD3D9Device::lock(h,off,size,flags);if(data)++locks;return data;
        }
        void unlock(unsigned h)override{PcSoftD3D9Device::unlock(h);++unlocks;}
        platform::PcBufferReadView buffer_read_view(unsigned h)override{return views?PcSoftD3D9Device::buffer_read_view(h):platform::PcBufferReadView{};}
        unsigned open(unsigned h)const{const auto* o=object(h);return o?o->buffer_locked:0u;}
    };
    for(const bool native_view:{true,false}){
        BufferProbe device,replacement;device.views=native_view;render::D3D9Relay queue(device);
        const auto upload=[&](unsigned h,unsigned offset,unsigned size,unsigned char value){
            auto* data=queue.lock(h,offset,size,0);check(data!=nullptr,"Writable buffer range exists");
            std::memset(data,value,size);queue.unlock(h);queue.drain();
        };
        const auto live=queue.create_vertex_buffer(64,0,0,0);upload(live,0,64,0x2a);queue.take_stats();
        for(unsigned i=0;i<8;++i){const auto view=queue.buffer_read_view(live);
            check(view.data&&view.size==64&&view.data[0]==0x2a&&view.data[63]==0x2a,"Const mirror returns current complete bytes");}
        const auto stats=queue.take_stats();check(stats.bytes==0&&stats.packets==0&&stats.syncs==0,"Warm const views emit no writes or synchronization");
        const auto released=queue.create_vertex_buffer(64,0,0,0);upload(released,0,64,0x33);
        queue.release(released);queue.drain();check(!queue.buffer_read_view(released).data,"Released handle cannot expose an obsolete mirror");
        const auto write_only=queue.create_vertex_buffer(64,8,0,0);upload(write_only,0,64,0x2a);upload(write_only,3,1,0x71);
        check(device.open(write_only)==0,"Copying an upload mirror releases its temporary source mapping");
        const auto partial=queue.buffer_read_view(write_only);check(partial.data&&partial.data[2]==0x2a&&partial.data[3]==0x71,"Mirror bootstrap preserves partial writes");
        // Cross the ordinary packet threshold after a mirror already exists.
        constexpr unsigned large=3u<<20;const auto direct=queue.create_vertex_buffer(large,0,0,0);
        upload(direct,0,large,0x14);upload(direct,3,1,0x52);upload(direct,0,large,0x68);
        const auto updated=queue.buffer_read_view(direct);
        check(device.open(direct)==0&&updated.data&&updated.size==large&&updated.data[0]==0x68&&updated.data[large-1]==0x68,
            "Large direct write closes before refreshing its current mirror");
        check(device.locks==device.unlocks,"Native-view and mapped-fallback paths close all backend mappings");
        const auto next=replacement.create_vertex_buffer(64,0,0,0);check(next==live,"Replacement preserves the logical buffer handle");
        auto* data=replacement.lock(next,0,64,0);check(data!=nullptr,"Replacement bytes are writable");std::memset(data,0x51,64);replacement.unlock(next);
        queue.set_device(replacement);const auto adopted=queue.buffer_read_view(live);
        check(adopted.data&&adopted.data[0]==0x51&&adopted.data[63]==0x51,"Read view cannot reuse another device's mirrored bytes");
    }
}
}
int main(int argc,char** argv){
    if(argc==2){
        const std::string mode=argv[1];
        if(mode=="--query-fixed-sync")query_policy(true,false);
        else if(mode=="--query-fixed-async")query_policy(true,true);
        else if(mode=="--query-ordinary")query_policy(false,false);
        else{std::fprintf(stderr,"Unknown relay test mode: %s\n",argv[1]);return 2;}
        std::printf("d3d9_relay %s: %u checks\n",argv[1],checks);return 0;
    }
    check(argc==1,"Relay test accepts only a documented isolated query mode");
    dip_memo_ownership();
    buffer_read_lifetime();
    alpha_forwarding();
    {
        render::D3D9UniformBatch<256> dirty;std::array<bool,256> expected{};std::uint32_t seed=0x6026;
        for(unsigned n=0;n<3000;++n){
            seed=seed*1664525u+1013904223u;const auto start=(seed>>16)&255u;
            seed=seed*1664525u+1013904223u;const auto count=1u+(seed%std::min(256u-start,100u));
            dirty.mark(start,count);for(unsigned i=start;i<start+count;++i)expected[i]=true;
            if(n%17u==0){std::array<bool,256> seen{};unsigned previous_end=0;
                dirty.flush([&](unsigned a,unsigned count){check(count&&a+count<=256&&a>=previous_end,"Deferred ranges are ordered, bounded and nonempty");
                    for(unsigned i=a;i<a+count;++i){check(expected[i]&&!seen[i],"Deferred ranges contain exactly written registers");seen[i]=true;}previous_end=a+count;});
                check(seen==expected,"Deferred range union covers cross-word and overlapping writes");expected={};
            }
        }
    }

    for(bool fast:{false,true}){
        platform::g_vehicle_matrix_copy_fast=fast;
        for(unsigned seed=0;seed<256;++seed){
            std::array<std::uint8_t,192> arena{};
            for(unsigned i=0;i<arena.size();++i)arena[i]=std::uint8_t(seed+i*37u);
            driving::PcMatrixStack stack{driving::Bytes(arena.data(),arena.size()),64,1,3};
            platform::PcVehicleDrawCall call{};call.pc=0x405360u;call.argc=6;call.args.fill(0x12345678u);
            const auto before=arena;
            platform::vehicle_draw_matrix_capture(call,stack);
            check(std::memcmp(call.matrix.data(),arena.data()+64,64)==0,"Matrix capture preserves all raw bits");
            check(arena==before&&call.pc==0x405360u&&call.argc==6&&call.args[5]==0x12345678u,"Capture leaves stack and packet fields unchanged");
            for(auto& byte:call.matrix)byte^=0x55u;
            auto expected=arena;std::memcpy(expected.data()+64,call.matrix.data(),64);
            platform::vehicle_draw_matrix_apply(call,stack);
            check(arena==expected&&stack.depth==1&&stack.current_offset==64,"Matrix apply changes only the current slot");
        }
        for(auto offset:{std::ptrdiff_t(-1),std::ptrdiff_t(129)}){
            std::array<std::uint8_t,192> arena{};const auto before=arena;
            driving::PcMatrixStack stack{driving::Bytes(arena.data(),arena.size()),offset,0,3};
            platform::PcVehicleDrawCall call{};call.matrix.fill(0x81u);bool capture_failed=false,apply_failed=false;
            try{platform::vehicle_draw_matrix_capture(call,stack);}catch(const std::out_of_range&){capture_failed=true;}
            try{platform::vehicle_draw_matrix_apply(call,stack);}catch(const std::out_of_range&){apply_failed=true;}
            check(capture_failed&&apply_failed&&arena==before,"Invalid matrix arenas fail without writing");
        }
    }
    platform::g_vehicle_matrix_copy_fast=false;
    for(bool defer:{false,true}){
        render::g_relay_defer_constants=defer;
        render::g_relay_compact_packets=true;render::g_relay_coalesce_states=true;
        Probe device;render::D3D9Relay queue(device);
        const auto key=platform::d3d9::RS_TEXTUREFACTOR;
        queue.set_render_state(key,7);queue.set_render_state(platform::d3d9::RS_FOGENABLE,1);
        queue.set_render_state(key,9);queue.draw_indexed_primitive(4,0,0,3,0,1);queue.drain();
        check(device.seen.back().state==9&&queue.take_stats().state_elided>0,"Coalesced states retain the final value before the draw");
        queue.set_render_state(key,11);queue.enqueue([&]{device.observe(6);});
        queue.set_render_state(key,12);queue.draw_indexed_primitive(4,0,0,3,0,1);queue.drain();
        check(device.seen[1].state==11&&device.seen[2].state==12,"Callbacks split state coalescing windows");
        float first[16]{},middle[16]{},last[16]{};
        for(unsigned i=0;i<16;++i){first[i]=float(i+1);middle[i]=float(100+i);last[i]=float(200+i);}
        queue.set_vertex_shader_constant_f(0,first,4);
        queue.set_vertex_shader_constant_f(2,middle,4);
        queue.set_vertex_shader_constant_f(0,last,4);queue.drain();
        check(std::memcmp(device.vs_constants[0].data(),last,sizeof last)==0,"Partial constant overlaps preserve the last assignment");
        check(std::memcmp(device.vs_constants[4].data(),middle+8,32)==0,"Partial overlap retains the uncovered tail");
        queue.set_vertex_shader_constant_f(0,first,4);queue.set_render_state(key,13);
        queue.set_vertex_shader_constant_f(0,last,4);queue.draw_indexed_primitive(4,0,0,3,0,1);queue.drain();
        const auto combined_stats=queue.take_stats();
        check(std::memcmp(device.vs_constants[0].data(),last,sizeof last)==0&&(combined_stats.state_elided+combined_stats.uniforms_elided)>0,"Equal constant ranges can coalesce across independent states");
        const auto before_callback=device.seen.size();
        queue.set_vertex_shader_constant_f(0,first,4);queue.enqueue([&]{device.observe(6);});
        queue.set_vertex_shader_constant_f(0,last,4);queue.draw_indexed_primitive(4,0,0,3,0,1);queue.drain();
        std::uint32_t first_bits,last_bits;std::memcpy(&first_bits,first,4);std::memcpy(&last_bits,last,4);
        check(device.seen[before_callback].constant==first_bits&&device.seen[before_callback+1].constant==last_bits,"Callbacks consume pending constants before later writes");
        // Alternating stream/state values and raw floating bits, including NaNs.
        std::uint32_t seed=0x2006;
        for(unsigned n=0;n<128;++n){
            float values[4];for(auto& value:values){seed=1664525u*seed+1013904223u;std::memcpy(&value,&seed,4);}
            queue.set_render_state(key,n*2+1);queue.set_stream_source(0,0,n+1,16);
            queue.set_vertex_shader_constant_f(0,values,1);queue.set_render_state(key,n*2+2);
            queue.set_stream_source(0,0,n+2,16);queue.draw_indexed_primitive(4,0,0,3,0,1);queue.drain();
            check(device.seen.back().state==n*2+2&&device.seen.back().offset==n+2,"Coalesced stream and render state match the original final state");
            check(std::memcmp(device.vs_constants[0].data(),values,16)==0,"Coalescing retains every floating-point bit");
        }
        render::g_relay_coalesce_states=false;render::g_relay_compact_packets=false;render::g_relay_defer_constants=false;
    }
    {
        platform::g_relay_coalesce_clear=true;Probe device;render::D3D9Relay queue(device);
        queue.clear(7,0x12345678u,1.f,0);queue.clear(7,0x12345678u,1.f,0);queue.drain();
        check(device.clears==1&&queue.take_stats().clear_elided==1,"Only identical consecutive clears are omitted");
        queue.clear(7,0x12345678u,1.f,0);queue.enqueue([]{});queue.clear(7,0x12345678u,1.f,0);queue.drain();
        check(device.clears==3,"External callbacks invalidate clear reuse");
        queue.clear(7,0x12345678u,1.f,0);queue.clear(7,0x12345678u,0.f,0);queue.clear(7,0x12345678u,-0.f,0);queue.drain();
        check(device.clears==6,"Depth bits, including signed zero, remain part of the clear key");
        queue.clear(7,0,1.f,0);queue.draw_indexed_primitive(4,0,0,3,0,1);queue.clear(7,0,1.f,0);queue.drain();
        check(device.clears==8,"A draw prevents clear omission");
        platform::g_relay_coalesce_clear=false;
    }
    for(unsigned policy:{1u,2u}){
        platform::g_relay_idle_policy.store(policy);Probe device;render::D3D9Relay queue(device);
        std::vector<unsigned> order;
        for(unsigned i=0;i<256;++i){queue.enqueue([&,i]{order.push_back(i);});
            if(i%16u==0)std::this_thread::sleep_for(std::chrono::milliseconds(1));}
        queue.drain();check(order.size()==256,"Idle policies wake for every queued callback");
        for(unsigned i=0;i<order.size();++i)check(order[i]==i,"Idle sleep retains callback ordering");
    }
    platform::g_relay_idle_policy.store(0);
    for(bool compact:{false,true})for(bool context:{false,true})for(bool reuse:{false,true})for(bool grouped:{false,true}){
        render::g_relay_compact_packets=compact;
        render::g_relay_context_fast=context;
        render::g_relay_batch_reuse=reuse;render::g_relay_grouped_publish=grouped;
        Probe packets;render::D3D9Relay ordered(packets);
        const unsigned count=compact?100000u:50000u;packets.seen.reserve(count);
        for(unsigned i=0;i<count;++i){
            float constants[4];const std::uint32_t bits[4]{i,i^0x80000000u,0x7fc01234u,0x3f800000u};std::memcpy(constants,bits,16);
            enhancements::UiLayerFlushScope ui((i&1u)!=0,(i&2u)!=0);platform::SoftParticleScope soft((i&4u)!=0);
            ordered.set_render_state(platform::d3d9::RS_TEXTUREFACTOR,i);
            ordered.set_stream_source(0,0,i,16);
            ordered.set_vertex_shader_constant_f(0,constants,1);
            ordered.draw_indexed_primitive(4,0,0,3,i,1);
        }
        ordered.drain();const auto stats=ordered.take_stats();
        check(stats.bytes>8u<<20,"Stress sequence crosses the relay ring boundary");
        check(packets.seen.size()==count,"Both publication policies flush the final short tail");
        for(unsigned i=0;i<count;++i){const auto& draw=packets.seen[i];
            check(draw.state==i&&draw.constant==i&&draw.offset==i,"Every deferred draw observes its own ordered state");
            check(draw.ui==((i&1u)!=0)&&draw.full==((i&2u)!=0)&&draw.soft==((i&4u)!=0),"Batched handoffs preserve UI and particle context through ring wrap");
        }
        if(grouped)check(stats.publications<count/2u,"Grouped policy reduces atomic publications");
        std::printf("relay stress compact=%u context=%u reuse=%u grouped=%u: packets=%llu publications=%llu wakeups=%llu\n",unsigned(compact),unsigned(context),unsigned(reuse),unsigned(grouped),
            (unsigned long long)stats.packets,(unsigned long long)stats.publications,(unsigned long long)stats.wakeups);
    }
    render::g_relay_compact_packets=false;
    render::g_relay_batch_reuse=true;render::g_relay_grouped_publish=false;
    {
        using Op=render::D3D9Relay::Op;Probe device;
        alignas(16) std::array<std::uint8_t,64> packet{};
        const std::uint32_t payload[8]{4,0x80000000u,0,3,0,1,0xdeadbeefu,0xface1234u};
        auto* destination=render::d3d9_compact_header(packet.data(),Op::OpDip,sizeof payload,0x80000003u,77u);
        std::memcpy(destination,payload,sizeof payload);bool replayed=false;
        render::d3d9_replay_compact<Op>(device,packet.data(),44,[&](const std::uint8_t* legacy){
            replayed=true;std::uint32_t ui,soft;std::memcpy(&ui,legacy+8,4);std::memcpy(&soft,legacy+12,4);
            check(ui==0x80000003u&&soft==77u&&std::memcmp(legacy+16,payload,sizeof payload)==0,"Compact draws preserve all context, argument and temporal-identity bits");});
        check(replayed,"Compact indexed draw is dispatched");
        for(std::uint32_t header:{(4u<<8)|unsigned(Op::OpVsConst),(64u<<8)|unsigned(Op::OpRenderState),(4u<<8)|255u}){
            std::memcpy(packet.data(),&header,4);bool failed=false;
            try{render::d3d9_replay_compact<Op>(device,packet.data(),4,[](const std::uint8_t*){});}catch(const std::runtime_error&){failed=true;}
            check(failed,"Truncated or unknown compact commands are rejected before payload access");
        }
    }
    for(bool packet_mode:{false,true}){
    render::g_relay_compact_packets=packet_mode;
    Probe probe;render::D3D9Relay relay(probe);
    std::promise<void> entered,release;auto go=release.get_future().share();
    relay.enqueue([&]{entered.set_value();go.wait();});entered.get_future().wait();
    group(relay,probe);
    {enhancements::UiLayerFlushScope ui;
        group(relay,probe);
        {enhancements::UiLayerFlushScope nested;group(relay,probe);}
        group(relay,probe);
    }
    group(relay,probe);
    // Every scope is over before the render thread executes the buffered draws.
    release.set_value();relay.drain();expected(probe,{false,true,true,true,false});
    check(!enhancements::ui_layer_flush(),"Game-thread scope restored");
    probe.seen.clear();
    std::promise<void> entered2,release2;auto go2=release2.get_future().share();
    relay.enqueue([&]{entered2.set_value();go2.wait();});entered2.get_future().wait();
    group(relay,probe);
    {enhancements::UiLayerFlushScope ui;
        release2.set_value();relay.drain();
        expected(probe,{false});
        check(enhancements::ui_layer_flush(),"Render replay cannot modify the game thread's active scope");
    }
    probe.seen.clear();
    {enhancements::UiLayerFlushScope ui;relay.enqueue([]{throw std::runtime_error("test replay failure");});}
    relay.enqueue([&]{probe.observe(6);});bool failed=false;
    try{relay.drain();}catch(const std::exception&){failed=true;}
    check(failed,"Render exception reaches caller");
    check(probe.seen.size()==1&&!probe.seen[0].ui,"Exception restores render-thread UI scope before next packet");
    check(!enhancements::ui_layer_flush(),"Exception does not leak into game thread");
    probe.seen.clear();
    std::promise<void> entered_soft,release_soft;auto go_soft=release_soft.get_future().share();
    relay.enqueue([&]{entered_soft.set_value();go_soft.wait();});entered_soft.get_future().wait();
    float vertex[3][4]{};
    relay.draw_primitive_up(4,1,vertex,sizeof(vertex[0]));
    {platform::SoftParticleScope soft(true);
        relay.draw_primitive_up(4,1,vertex,sizeof(vertex[0]));
        {platform::SoftParticleScope sharp(false);relay.draw_primitive_up(4,1,vertex,sizeof(vertex[0]));}
        relay.draw_primitive_up(4,1,vertex,sizeof(vertex[0]));
    }
    relay.draw_primitive_up(4,1,vertex,sizeof(vertex[0]));
    release_soft.set_value();relay.drain();
    check(probe.seen.size()==5,"All soft/sharp draw contexts arrive after the scopes end");
    const bool soft_flags[]{false,true,false,true,false};
    for(unsigned i=0;i<5;++i)check(probe.seen[i].soft==soft_flags[i],"Deferred smoke cannot leak into sharp particles or UI");
    check(!platform::g_pc_soft_particles,"Game-thread soft particle context restored");
    {platform::SoftParticleScope soft(true);relay.enqueue([]{throw std::runtime_error("soft replay failure");});}
    relay.enqueue([&]{check(!platform::g_pc_soft_particles,"Throwing replay restores render-thread particle context");});
    try{relay.drain();}catch(const std::exception&){}
    // Creations while the render thread is busy: no wait (they return with it still blocked), handles at
    // once, the objects made in packet order; a new buffer's first lock and its write reach the device.
    {
        std::promise<void> entered3,release3;auto go3=release3.get_future().share();
        relay.enqueue([&]{entered3.set_value();go3.wait();});entered3.get_future().wait();
        std::uint32_t vb=0,tex=0,decl=0,cube=0,query=0;
        auto made=std::async(std::launch::async,[&]{
            vb=relay.create_vertex_buffer(64,0,0,0);
            check(relay.buffer_size(vb)==64u,"A new buffer's size answers without its creation");
            auto* p=relay.lock(vb,16,8,0);check(p!=nullptr,"A new buffer's first lock answers before its creation");
            for(unsigned k=0;k<8;++k)p[k]=std::uint8_t(0xa0u+k);
            relay.unlock(vb);
            tex=relay.create_texture(4,4,1,0,21,0);cube=relay.create_cube_texture(8,1,0,21,0);
            const platform::PcVertexElement elements[]{{0,0,2,0,0,0},{0xff,0,17,0,0,0}};
            decl=relay.create_vertex_declaration(elements);query=relay.create_occlusion_query();});
        check(made.wait_for(std::chrono::seconds(5))==std::future_status::ready,"Creations do not wait for the render thread");
        made.get();
        check(vb&&tex&&decl&&cube&&vb!=tex&&tex!=cube&&cube!=decl,"Each creation has its own handle");
        release3.set_value();relay.drain();
        const auto* bytes=probe.lock(vb,0,64,0);check(bytes!=nullptr,"The buffer exists on the device");
        bool ok=true;for(unsigned k=0;k<64;++k)ok&=bytes[k]==(k>=16&&k<24?std::uint8_t(0xa0u+k-16):0u);
        check(ok,"The first lock's write reached the device, the rest stays zero");
        std::uint32_t w=0,h=0;check(relay.texture_level_size(tex,0,w,h)&&w==4&&h==4,"The texture exists with its size");
        check(relay.texture_level_size(cube,0,w,h)&&w==8,"The cube exists with its size");
        check(relay.get_declaration(decl,nullptr)==2u,"The declaration exists");
        check(query>=platform::PcSoftD3D9Device::QueryBase&&probe.create_occlusion_query()==query+1u,"The query exists; the next one takes the next handle");
        // A creation in place on the device's own thread takes a handle after the reserved ones.
        const auto direct=probe.create_vertex_buffer(16,0,0,0);
        check(direct>vb&&direct>tex&&direct>cube&&direct>decl,"Reserved handles are never given again");
        auto* again=relay.lock(vb,0,4,0);check(again&&again[0]==0u,"A second lock sees the device's bytes");relay.unlock(vb);
        relay.drain();
    }
    // A readable new buffer (no D3DUSAGE_WRITEONLY): its first lock's copy is kept, a later lock (a read back,
    // the car shadow's) answers with the render thread busy, and a write through it reaches the device.
    // A write-only one: a later lock waits for the render thread, as before.
    {
        const auto vb=relay.create_vertex_buffer(32,0,0,1),wo=relay.create_vertex_buffer(32,8,0,0);
        for(const auto b:{vb,wo}){auto* p=relay.lock(b,0,32,0);for(unsigned k=0;k<32;++k)p[k]=std::uint8_t(b+k);relay.unlock(b);}
        std::promise<void> entered4,release4;auto go4=release4.get_future().share();
        relay.enqueue([&]{entered4.set_value();go4.wait();});entered4.get_future().wait();
        auto read=std::async(std::launch::async,[&]{
            const auto* p=relay.lock(vb,0,32,0x10);bool same=p!=nullptr;
            for(unsigned k=0;same&&k<32;++k)same=p[k]==std::uint8_t(vb+k);
            relay.unlock(vb);
            auto* w=relay.lock(vb,8,4,0);for(unsigned k=0;k<4;++k)w[k]=std::uint8_t(0xc0u+k);relay.unlock(vb);
            return same;});
        check(read.wait_for(std::chrono::seconds(5))==std::future_status::ready,"A readable buffer's read back does not wait for the render thread");
        check(read.get(),"The read back gives the bytes written");
        auto wait=std::async(std::launch::async,[&]{const auto* p=relay.lock(wo,0,32,0x10);const bool ok=p&&p[0]==std::uint8_t(wo);relay.unlock(wo);return ok;});
        check(wait.wait_for(std::chrono::milliseconds(100))==std::future_status::timeout,"A write-only buffer's later lock waits for the render thread");
        release4.set_value();
        check(wait.get(),"It then reads the device's bytes");
        relay.drain();
        const auto* bytes=probe.lock(vb,0,32,0);bool ok=bytes!=nullptr;
        for(unsigned k=0;ok&&k<32;++k)ok=bytes[k]==(k>=8&&k<12?std::uint8_t(0xc0u+k-8):std::uint8_t(vb+k));
        check(ok,"The kept copy's write reached the device: its bytes equal the copy");
        const auto* kept=relay.lock(vb,0,32,0x10);bool equal=kept!=nullptr;
        for(unsigned k=0;equal&&k<32;++k)equal=kept[k]==bytes[k];
        relay.unlock(vb);relay.drain();
        check(equal,"The kept copy equals the device's bytes");
    }
    {
        Probe state_device;render::D3D9Relay states(state_device);
        auto matrix=states.transform_world;matrix[12]=7.f;
        std::array<std::uint32_t,26> light{};light[0]=3;
        std::array<float,17> material{};material[0]=.25f;
        auto set=[&]{states.set_stream_source(0,0,12,24);states.set_transform(0x100,matrix.data());
            states.set_light(0,light.data());states.light_enable(0,1);states.set_material(material.data());};
        set();states.drain();states.take_stats();
        for(unsigned i=0;i<1000;++i)set();
        states.drain();check(states.take_stats().packets==0,"Unchanged stream, matrix, light and material produce no replay packets");
        for(auto count:state_device.setters)check(count==1,"Unchanged state is not replayed on the render thread");
        // A bitwise change must reach the device, even for equal numerical values.
        matrix[0]=-0.f;set();states.drain();
        check(std::signbit(state_device.transform_world[0]),"Signed zero reaches the render device unchanged");
        const std::uint32_t nan=0x7fc01234;std::memcpy(&material[1],&nan,4);set();states.drain();states.take_stats();
        set();states.drain();check(states.take_stats().packets==0,"Identical NaN payload does not resend a material");
        check(std::memcmp(state_device.material.data(),material.data(),sizeof material)==0,"NaN material payload is preserved exactly");
        matrix[12]=8.f;light[1]=0x3f800000;material[0]=.5f;
        states.set_stream_source(0,0,16,28);states.set_transform(0x100,matrix.data());
        states.set_light(0,light.data());states.light_enable(0,0);states.set_material(material.data());states.drain();
        check(state_device.streams[0].offset==16&&state_device.streams[0].stride==28&&state_device.transform_world[12]==8.f&&
            state_device.lights[0][1]==light[1]&&state_device.light_on[0]==0&&state_device.material[0]==.5f,
            "Every changed state reaches the render device after redundant calls");
    }
    probe.seen.clear();
    {enhancements::UiLayerFlushScope full(true,true);group(relay,probe);}
    group(relay,probe);relay.drain();
    for(unsigned i=0;i<probe.seen.size();++i)check(probe.seen[i].full==(i<7u),"Deferred diagnostics preserve full-display scope without leaking into scene draws");
    check(!enhancements::ui_layer_full_frame(),"Full-display scope restored on the game thread");
    {
        probe.seen.clear();platform::RenderWorkerDevice worker_device(relay);
        platform::RenderWorkerDevice direct_device(probe);platform::PcSurfaceBatch forwarding_token{};
        const auto previous_surface_calls=probe.surface_calls;
        check(direct_device.try_draw_surface_batch(forwarding_token)&&probe.surface_calls==previous_surface_calls+1,"Idle traversal device forwards surface batch without changing its borrowed spans");
        std::promise<void> worker_entered,worker_release;auto worker_go=worker_release.get_future().share();
        platform::render_worker_start();
        platform::render_worker_submit([&]{worker_entered.set_value();worker_go.wait();});
        worker_entered.get_future().wait();
        check(!direct_device.try_draw_surface_batch(forwarding_token)&&probe.surface_calls==previous_surface_calls+1,"Busy traversal device declines surface batch before any underlying work");
        bool forwarded_on_worker=false;platform::render_worker_submit([&]{forwarded_on_worker=direct_device.try_draw_surface_batch(forwarding_token);});
        float vertices[3][4]{};
        {enhancements::UiLayerFlushScope ui(true,true);platform::SoftParticleScope soft(true);
         worker_device.draw_primitive_up(4,1,vertices,sizeof vertices[0]);}
        {platform::SoftParticleScope soft(true);worker_device.draw_primitive_up(4,1,vertices,sizeof vertices[0]);}
        worker_device.draw_primitive_up(4,1,vertices,sizeof vertices[0]);
        worker_release.set_value();platform::render_worker_fence_slow();platform::render_worker_stop();relay.drain();
        check(forwarded_on_worker&&probe.surface_calls==previous_surface_calls+2,"Traversal worker itself forwards complete surface batches directly");
        check(probe.seen.size()==3,"Both worker queues retain every deferred draw");
        for(unsigned i=0;i<probe.seen.size();++i)std::printf("worker draw %u: ui=%u full=%u soft=%u\n",i,
            probe.seen[i].ui,probe.seen[i].full,probe.seen[i].soft);
        for(unsigned i=0;i<probe.seen.size();++i){
            check(probe.seen[i].ui==(i==0),"Traversal worker preserves UI context through the relay");
            check(probe.seen[i].full==(i==0),"Traversal worker preserves physical-output UI placement");
            check(probe.seen[i].soft==(i<2),"Traversal worker preserves soft-particle eligibility without leaking it");
        }
    }
#if OR2_GAMEPLAY_DIAGNOSTICS
    {
        namespace gd=platform::gameplay_diag;
        Probe device;render::D3D9Relay queue(device);
        gd::preset(1);gd::frame_begin(16,1000);
        group(queue,device);queue.drain();
        check(device.seen.size()==3,"GPU isolation omits indexed, UP and sprite draws while preserving begin/end and callbacks");
        for(const auto& item:device.seen)check(item.kind==3||item.kind==5||item.kind==6,"No draw packet reaches the backend when GPU emission is disabled");
        device.seen.clear();
        {const gd::UiScope menu(true);group(queue,device);}
        queue.drain();check(device.seen.size()==7,"Preserved pause UI survives deferred replay after producer scope exits");
        device.seen.clear();gd::command("diag control-ui off");
        platform::RenderWorkerDevice worker(queue);platform::render_worker_start();
        {const gd::UiScope menu(true);float vertices[3][4]{};worker.draw_primitive_up(4,1,vertices,sizeof vertices[0]);}
        platform::render_worker_fence_slow();platform::render_worker_stop();queue.drain();
        check(device.seen.empty(),"UI suppression survives traversal-worker and relay queues");
        device.seen.clear();
        std::promise<void> inspector_entered,inspector_release;auto inspector_go=inspector_release.get_future().share();
        platform::render_worker_start();platform::render_worker_submit([&]{inspector_entered.set_value();inspector_go.wait();});
        inspector_entered.get_future().wait();
        {const gd::DebugUiScope inspector;float vertices[3][4]{};worker.draw_primitive_up(4,1,vertices,sizeof vertices[0]);}
        inspector_release.set_value();platform::render_worker_fence_slow();platform::render_worker_stop();queue.drain();
        check(device.seen.size()==1,"Inspector survives both worker hops while scene and pause UI are suppressed");
        gd::preset(0);gd::frame_begin(16,2000);
        const auto vb=queue.create_vertex_buffer(128,0,0,0);
        const auto texture=queue.create_texture(16,8,1,0,21,0);
        const auto surface=queue.get_surface_level(texture,0);
        auto inventory=queue.diagnostic_resources();check(inventory.supported,"Relay resource inventory drains creation packets");
        bool saw_buffer=false,saw_texture=false,saw_surface=false;
        for(const auto& r:inventory.objects){
            if(r.handle==vb)saw_buffer=r.payload_bytes==128;
            if(r.handle==texture)saw_texture=r.width==16&&r.height==8;
            if(r.handle==surface)saw_surface=r.parent==texture&&r.payload_bytes==0;
        }
        check(saw_buffer&&saw_texture&&saw_surface,"Inventory distinguishes buffer payload, texture extent and aliased surface without double counting");
        gd::track_resources=true;queue.set_stream_source(0,vb,0,16);queue.set_texture(0,texture);
        queue.draw_indexed_primitive(4,0,0,3,0,1);queue.drain();
        check(gd::resource_bindings().count(vb)&&gd::resource_bindings().count(texture),"Accepted-draw inventory records buffers and bound textures");
        gd::track_resources=false;queue.release(surface);queue.release(texture);queue.release(vb);queue.drain();
        gd::preset(0);gd::frame_begin(32,3000);
    }
#endif
    }
    render::g_relay_compact_packets=false;
    std::printf("d3d9_relay: %u checks; delayed UI, nested scopes, concurrent scene, sprites, exception restoration, creations without waits, kept copies of readable buffers\n",checks);
}
