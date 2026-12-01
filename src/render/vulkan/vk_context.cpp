#include "vk_context.hpp"
#include "platform/glow_capture.hpp"
#include "render/pipeline_work_trace.hpp"
#include "render/typed_policy.hpp"
#include "system/port_fault.hpp"
#include "system/dev_hooks.hpp"
#include "system/race_load_guard.hpp"   // R99: the arena trace's frame
#include "system/fault_log.hpp"
#include "pc_vk_shaders.hpp"
#include "vk_stencil_shader.hpp"
#include "platform/pc_d3d9_state.hpp"
#include "enhancements/frame_rate.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <tuple>
#include <chrono>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <deque>
#include <exception>
#ifdef OR2_PS5_PAYLOAD
#include "runtime/frame_profile.hpp"
#ifndef OR2_PS4
#include <sys/param.h>
#include <sys/cpuset.h>
#endif
extern "C" int sceSystemServiceHideSplashScreen(void);
#endif
#ifdef OR2_VK_DLSS
#include <nvsdk_ngx_vk.h>
#endif
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace outrun::render::vulkan {
using namespace platform::d3d9;
namespace {
// Diagnostic OR2_VK_COPY_STATS (plain getenv: works in release, PS5 tests): CPU copies into the mapped
// GPU memory, per presented frame over each 300 frames. ring = per-draw copies (vertices, uniforms,
// texture staging), whole = a D3D9 buffer copied whole into a new GPU buffer after an unlock, ahead =
// the same copy made on the preparation thread. The D3D9 layer keeps every buffer in CPU memory
// (PcSoftD3D9Device) and copies it into the GPU's mapped memory; the Switch hands out the GPU memory
// itself. These counters size that extra copy.
struct CopyStats {
    std::atomic<std::uint64_t> ring{},ring_n{},uniform{},uniform_n{},texture{},texture_n{},whole{},whole_n{},ahead{},ahead_n{};
    unsigned frames{};
};
bool copy_stats_on(){static const bool on=std::getenv("OR2_VK_COPY_STATS")!=nullptr;return on;}
CopyStats& copy_stats(){static CopyStats s;return s;}
void copy_count(std::atomic<std::uint64_t>& bytes,std::atomic<std::uint64_t>& calls,std::size_t size){
    if(!copy_stats_on())return;
    bytes.fetch_add(size,std::memory_order_relaxed);calls.fetch_add(1,std::memory_order_relaxed);}
void copy_stats_frame(){
    if(!copy_stats_on())return;
    auto& s=copy_stats();if(++s.frames<300u)return;
    const double f=double(s.frames);
    auto kb=[&](std::atomic<std::uint64_t>& a){return double(a.exchange(0,std::memory_order_relaxed))/1024.0/f;};
    auto n=[&](std::atomic<std::uint64_t>& a){return double(a.exchange(0,std::memory_order_relaxed))/f;};
    const double uniform=kb(s.uniform),uniform_n=n(s.uniform_n),texture=kb(s.texture),texture_n=n(s.texture_n);
    const double ring=kb(s.ring)-uniform-texture,ring_n=n(s.ring_n)-uniform_n-texture_n;
    const double whole=kb(s.whole),whole_n=n(s.whole_n),ahead=kb(s.ahead),ahead_n=n(s.ahead_n);
    std::fprintf(stdout,"[vk-copy] game frame %u, per frame over %u: vertices %.1f KiB (%.0f), uniforms %.1f KiB (%.0f), "
        "textures %.1f KiB (%.1f), whole buffers %.1f KiB (%.1f), ahead %.1f KiB (%.1f)\n",
        platform::race_load_guard().frame.load(std::memory_order_relaxed),s.frames,ring,ring_n,uniform,uniform_n,texture,texture_n,whole,whole_n,ahead,ahead_n);
    std::fflush(stdout);s.frames=0;
}
constexpr unsigned QueryCapacity=32768, SetsPerPool=1024;
PipelineState arcade_glow_pipeline(VkFormat format){
    PipelineState p{};
    p.layout=1;p.format=format;
    p.render[RS_CULLMODE]=CULL_NONE;p.render[RS_COLORWRITEENABLE]=15;
    return p;
}
std::atomic<int> recording_worker_override{-1};
std::atomic<unsigned> recording_batch_size{0};   // 0: RecordingWorkers::BatchSize
constexpr std::size_t MaxCacheBytes=64*1024*1024,MaxCachedStates=8192;
// Only fixed-width scalar/array fields, no handles or pointers are persisted.
static_assert(sizeof(PipelineState)==1460,"Bump cache version if pipeline key changes");
struct CacheHeader {char magic[8];std::uint32_t version,key_size,keys,bytes;std::uint64_t shaders,checksum;};
std::uint64_t hash_bytes(const void* data,std::size_t size,std::uint64_t hash=0xcbf29ce484222325ull){
    const auto* bytes=static_cast<const unsigned char*>(data);for(std::size_t i=0;i<size;++i)hash=(hash^bytes[i])*0x100000001b3ull;return hash;
}
// The frame limiter's sleep. Windows: a high-resolution waitable timer, as the Direct3D displays
// (a plain sleep follows the system timer, up to 15.6 ms late, and later still when the process's
// timer requests are not honoured); elsewhere the standard sleep, which is precise.
void sleep_until_precise(std::chrono::steady_clock::time_point at){
    const auto now=std::chrono::steady_clock::now();if(at<=now)return;
#ifdef _WIN32
    static HANDLE timer=CreateWaitableTimerExW(nullptr,nullptr,CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,TIMER_ALL_ACCESS);
    LARGE_INTEGER due;due.QuadPart=-LONGLONG(std::chrono::duration_cast<std::chrono::nanoseconds>(at-now).count()/100);
    if(timer&&SetWaitableTimer(timer,&due,0,nullptr,nullptr,FALSE)){WaitForSingleObject(timer,INFINITE);return;}
#endif
    std::this_thread::sleep_until(at);
}
VkCompareOp comparison(unsigned value){return VkCompareOp(std::clamp(value,1u,8u)-1);}
VkStencilOp stencil(unsigned value){
    constexpr VkStencilOp ops[]{VK_STENCIL_OP_KEEP,VK_STENCIL_OP_KEEP,VK_STENCIL_OP_ZERO,VK_STENCIL_OP_REPLACE,
        VK_STENCIL_OP_INCREMENT_AND_CLAMP,VK_STENCIL_OP_DECREMENT_AND_CLAMP,VK_STENCIL_OP_INVERT,
        VK_STENCIL_OP_INCREMENT_AND_WRAP,VK_STENCIL_OP_DECREMENT_AND_WRAP};
    return ops[std::min(value,8u)];
}
VkBlendFactor blend(unsigned value){
    constexpr VkBlendFactor factors[]{VK_BLEND_FACTOR_ONE,VK_BLEND_FACTOR_ZERO,VK_BLEND_FACTOR_ONE,
        VK_BLEND_FACTOR_SRC_COLOR,VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR,VK_BLEND_FACTOR_SRC_ALPHA,
        VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,VK_BLEND_FACTOR_DST_ALPHA,VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA,
        VK_BLEND_FACTOR_DST_COLOR,VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR,VK_BLEND_FACTOR_SRC_ALPHA_SATURATE,
        VK_BLEND_FACTOR_SRC_ALPHA,VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,VK_BLEND_FACTOR_CONSTANT_COLOR,
        VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR};
    if(value>=std::size(factors))throw std::runtime_error("Unsupported D3D blend factor");
    return factors[value];
}
VkSamplerAddressMode address(unsigned value){
    return value==5?VK_SAMPLER_ADDRESS_MODE_MIRROR_CLAMP_TO_EDGE:value==2?VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT:value==3?
        VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE:value==4?VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER:VK_SAMPLER_ADDRESS_MODE_REPEAT;
}
}
// The driver synchronizes access to this cache (created without external
// synchronization flags). Join the writer before destroying it or the device.
struct Context::CacheWriter {
    struct Packet {
        std::string path;
        CacheHeader header{};
        std::vector<PipelineState> keys;
        VkDevice device{};
        VkPipelineCache cache{};
    };
    std::mutex mutex;std::condition_variable wake;std::unique_ptr<Packet> pending;
    bool stop{};std::atomic<bool> failed{false};std::thread thread;
    CacheWriter():thread([this]{run();}){}
    ~CacheWriter(){
        {std::lock_guard<std::mutex> lock(mutex);stop=true;}
        wake.notify_one();if(thread.joinable())thread.join();
    }
    void queue(Packet packet){
        auto next=std::make_unique<Packet>(std::move(packet));
        {std::lock_guard<std::mutex> lock(mutex);pending=std::move(next);}
        wake.notify_one();
    }
    bool write(Packet& packet){
        const auto begin=std::chrono::steady_clock::now();
        std::vector<std::uint8_t> data;
        VkResult result=VK_INCOMPLETE;
        for(unsigned attempt=0;attempt<3&&result==VK_INCOMPLETE;++attempt){
            std::size_t size=0;
            if(vkGetPipelineCacheData(packet.device,packet.cache,&size,nullptr)!=VK_SUCCESS||size<32||size>MaxCacheBytes)return false;
            data.resize(size);
            result=vkGetPipelineCacheData(packet.device,packet.cache,&size,data.data());
            if(result==VK_SUCCESS)data.resize(size);
        }
        if(result!=VK_SUCCESS||data.size()<32)return false;
        std::sort(packet.keys.begin(),packet.keys.end());
        auto& h=packet.header;h.bytes=unsigned(data.size());
        h.checksum=hash_bytes(data.data(),data.size(),hash_bytes(packet.keys.data(),packet.keys.size()*sizeof(PipelineState)));
        const auto temporary=packet.path+".tmp";auto* file=std::fopen(temporary.c_str(),"wb");if(!file)return false;
        bool ok=std::fwrite(&h,sizeof h,1,file)==1&&std::fwrite(packet.keys.data(),sizeof(PipelineState),packet.keys.size(),file)==packet.keys.size()&&
            std::fwrite(data.data(),1,data.size(),file)==data.size();
        if(std::fclose(file)!=0)ok=false;
#ifdef _WIN32
        if(ok)std::remove(packet.path.c_str());   // the C runtime's rename does not replace an existing file on Windows
#endif
        if(ok&&std::rename(temporary.c_str(),packet.path.c_str())==0){
            std::fprintf(stdout,"[vk-cache] saved %zu bytes, %zu keys in %.3f ms (worker)\n",data.size(),packet.keys.size(),
                std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count());return true;
        }
        std::remove(temporary.c_str());return false;
    }
    void run(){
        for(;;){std::unique_ptr<Packet> packet;
            {std::unique_lock<std::mutex> lock(mutex);wake.wait(lock,[this]{return stop||pending;});
                if(!pending){if(stop)return;continue;}packet=std::move(pending);}
            try{if(write(*packet))continue;}catch(...){OR2_PORT_FAULT();}
            failed.store(true,std::memory_order_relaxed);
            std::fprintf(stderr,"[vk-cache] background save of %s failed; a later snapshot will retry\n",packet->path.c_str());
        }
    }
};
// Port (R99): device memory sub-allocated. A vkAllocateMemory per image / buffer (the driver's allocation lock, a
// kernel call, and maxMemoryAllocationCount: 4096 on many drivers) became large blocks (64 MiB device-local for images,
// 16 MiB host-visible mapped once for buffers), a first-fit free list each; a resource is bound at an offset aligned as
// its requirements say. Images and buffers never share a block (bufferImageGranularity). A request over half a block
// keeps its own allocation. Freed ranges are merged and reused; the blocks stay until the device goes.
// Development: OR2_VK_DEDICATED=1, one allocation per resource as before (the A/B).
struct MemoryArena {
    struct Block { VkDeviceMemory memory{};VkDeviceSize size{};void* mapped{};std::map<VkDeviceSize,VkDeviceSize> free; };
    VkDevice device{};std::mutex m;std::condition_variable wake;bool dead{},want{};std::thread grower;
    std::map<std::pair<unsigned,bool>,std::vector<std::unique_ptr<Block>>> pools;   // (memory type, host buffers)
    static VkDeviceSize block_size(bool host){return host?16ull<<20:64ull<<20;}
    static bool take(Block& b,VkDeviceSize size,VkDeviceSize align,ArenaSlot& s,void** mapped){
        for(auto it=b.free.begin();it!=b.free.end();++it){
            const VkDeviceSize start=it->first,len=it->second,at=(start+align-1)/align*align;
            if(at+size>start+len)continue;
            b.free.erase(it);
            if(at>start)b.free[start]=at-start;
            if(at+size<start+len)b.free[at+size]=start+len-at-size;
            s.block=&b;s.offset=at;s.size=size;if(mapped)*mapped=b.mapped?static_cast<unsigned char*>(b.mapped)+at:nullptr;
            return true;
        }
        return false;
    }
    static VkDeviceSize left(const std::vector<std::unique_ptr<Block>>& blocks){VkDeviceSize n=0;for(const auto& b:blocks)for(const auto& [_,k]:b->free)n+=k;return n;}
    // false: the caller allocates it itself (too large, or no block could be made)
    bool allocate(VkDevice dev,unsigned type,bool host,VkDeviceSize size,VkDeviceSize align,ArenaSlot& s,VkDeviceMemory& memory,void** mapped){
        if(size>block_size(host)/2)return false;
        std::unique_lock<std::mutex> g(m);if(dead)return false;
        if(!device){device=dev;grower=std::thread([this]{grow_loop();});}   // joined by retire()
        auto key=std::make_pair(type,host);auto& blocks=pools[key];
        bool done=false;
        for(auto& b:blocks)if(take(*b,size,align,s,mapped)){memory=b->memory;done=true;break;}
        if(!done){
            // The pool's first use (at boot): the blocks the game's peak needs, measured (2 image, 4 host blocks in
            // a race without pack, R106), made now and kept. Later the grower keeps a block ahead.
            const unsigned count=blocks.empty()?(host?4u:2u):1u;
            g.unlock();std::vector<std::unique_ptr<Block>> made;
            for(unsigned k=0;k<count;++k)if(auto b=make_block(type,host,"in place"))made.push_back(std::move(b));
            g.lock();if(dead||made.empty())return false;
            for(auto& b:made)blocks.push_back(std::move(b));
            for(auto& b:blocks)if(take(*b,size,align,s,mapped)){memory=b->memory;done=true;break;}
            if(!done)return false;
        }
        // Less than a block free in the pool: the grower thread makes the next one (a kernel call), so a frame's
        // allocation does not (a texture pack's large textures fill blocks in a few frames).
        if(left(blocks)<block_size(host)){want=true;wake.notify_one();}
        return true;
    }
    std::unique_ptr<Block> make_block(unsigned type,bool host,const char* who){
        auto b=std::make_unique<Block>();b->size=block_size(host);
        VkMemoryAllocateInfo info{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};info.allocationSize=b->size;info.memoryTypeIndex=type;
        if(vkAllocateMemory(device,&info,nullptr,&b->memory)!=VK_SUCCESS)return nullptr;
        if(host&&vkMapMemory(device,b->memory,0,VK_WHOLE_SIZE,0,&b->mapped)!=VK_SUCCESS){vkFreeMemory(device,b->memory,nullptr);return nullptr;}
        b->free[0]=b->size;
        // Development: OR2_VK_ARENA_TRACE, each block made: the game frame and the thread (the grower or in place)
        if(OR2_ENV_ON("OR2_VK_ARENA_TRACE"))std::fprintf(stderr,"[vk-arena] new block %s type %u %llu MiB frame %u %s\n",host?"host":"image",type,
            (unsigned long long)(b->size>>20),platform::race_load_guard().frame.load(std::memory_order_relaxed),who);
        return b;
    }
    void grow_loop(){
        std::unique_lock<std::mutex> g(m);
        for(;;){
            wake.wait(g,[&]{return dead||want;});
            if(dead)return;
            want=false;
            std::vector<std::pair<unsigned,bool>> short_of;
            for(const auto& [key,blocks]:pools)if(left(blocks)<block_size(key.second))short_of.push_back(key);
            for(const auto& key:short_of){
                g.unlock();auto b=make_block(key.first,key.second,"by the grower");g.lock();
                if(dead){if(b){if(b->mapped)vkUnmapMemory(device,b->memory);vkFreeMemory(device,b->memory,nullptr);}return;}
                if(b)pools[key].push_back(std::move(b));
            }
        }
    }
    void release(void* block,VkDeviceSize offset,VkDeviceSize size){
        std::lock_guard<std::mutex> g(m);if(dead)return;
        auto& f=static_cast<Block*>(block)->free;
        auto it=f.emplace(offset,size).first;
        if(const auto next=std::next(it);next!=f.end()&&it->first+it->second==next->first){it->second+=next->second;f.erase(next);}
        if(it!=f.begin()){const auto prev=std::prev(it);if(prev->first+prev->second==it->first){prev->second+=it->second;f.erase(it);}}
    }
    // the device goes: its blocks with it (a resource still alive after that is released by nothing)
    void retire(){
        {std::lock_guard<std::mutex> g(m);dead=true;}
        wake.notify_all();if(grower.joinable())grower.join();
        std::lock_guard<std::mutex> g(m);
        for(auto& [_,blocks]:pools)for(auto& b:blocks){if(b->mapped)vkUnmapMemory(device,b->memory);vkFreeMemory(device,b->memory,nullptr);}
        pools.clear();
    }
    ~MemoryArena(){if(grower.joinable()){{std::lock_guard<std::mutex> g(m);dead=true;}wake.notify_all();grower.join();}}
};
void arena_release(ArenaSlot& s){if(s.arena&&s.block)s.arena->release(s.block,s.offset,s.size);s.arena.reset();s.block=nullptr;}
Image::~Image(){
    for(auto& [_,v]:attachments)vkDestroyImageView(device,v,nullptr);
    if(view)vkDestroyImageView(device,view,nullptr);
    if(owned&&image)vkDestroyImage(device,image,nullptr);
    if(memory)vkFreeMemory(device,memory,nullptr);
    arena_release(slot);
}
VkImageView Image::attachment(unsigned face,unsigned level){
    if(face>=layers||level>=levels)throw std::runtime_error("Vulkan attachment subresource outside image");
    const auto key=std::make_pair(face,level);
    if(auto it=attachments.find(key);it!=attachments.end())return it->second;
    VkImageViewCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    info.image=image;info.viewType=VK_IMAGE_VIEW_TYPE_2D;info.format=format;
    info.subresourceRange={aspect,level,1,face,1};VkImageView result{};
    require(vkCreateImageView(device,&info,nullptr,&result),"Create attachment view");
    attachments[key]=result;return result;
}
Buffer::~Buffer(){
    if(mapped&&memory)vkUnmapMemory(device,memory);
    if(buffer)vkDestroyBuffer(device,buffer,nullptr);
    if(memory)vkFreeMemory(device,memory,nullptr);
    arena_release(slot);
}
bool PipelineState::operator<(const PipelineState& b)const{
    // Fixed-width fields with no padding (asserted above). Byte order need not
    // be numeric: map ordering only requires a stable strict total order.
    return std::memcmp(this,&b,sizeof(*this))<0;
}
bool PipelineState::operator==(const PipelineState& b)const{
    return std::memcmp(this,&b,sizeof(*this))==0;
}
std::size_t PipelineStateHash::operator()(const PipelineState& s)const noexcept{
    // Most of the 256 D3D state slots are absent from a pipeline. Hash the
    // slots the adapter fills and the complete shader/layout suffix, instead
    // of repeatedly walking long common prefixes in a comparison tree.
    // Equality still compares the full key: even a future unlisted slot can
    // only collide, never select another material's pipeline.
    // Independent accumulators avoid a multiply dependency for every word
    // of these large keys. No pointer/object representation is hashed.
    constexpr std::uint64_t prime=1099511628211ull;
    std::uint64_t h0=0xcbf29ce484222325ull,h1=0x9e3779b185ebca87ull;
    std::uint64_t h2=0xc2b2ae3d27d4eb4full,h3=0x165667b19e3779f9ull;
    constexpr unsigned slots[]{RS_ZENABLE,RS_FILLMODE,RS_ZWRITEENABLE,RS_SRCBLEND,RS_DESTBLEND,
        RS_CULLMODE,RS_ZFUNC,RS_ALPHABLENDENABLE,52u,53u,54u,55u,56u,58u,59u,
        RS_COLORWRITEENABLE,RS_BLENDOP,185u,186u,187u,188u,189u,250u,RS_SEPARATEALPHABLENDENABLE,
        RS_SRCBLENDALPHA,RS_DESTBLENDALPHA,RS_BLENDOPALPHA,254u,255u};
    unsigned k=0;for(;k+4<=std::size(slots);k+=4){
        h0=(h0^s.render[slots[k]])*prime;h1=(h1^s.render[slots[k+1]])*prime;
        h2=(h2^s.render[slots[k+2]])*prime;h3=(h3^s.render[slots[k+3]])*prime;
    }
    for(;k<std::size(slots);++k)h0=(h0^s.render[slots[k]])*prime;
    const auto* tail=reinterpret_cast<const unsigned char*>(&s)+offsetof(PipelineState,blobs);
    constexpr auto bytes=sizeof(PipelineState)-offsetof(PipelineState,blobs);
    std::size_t i=0;for(;i+32<=bytes;i+=32){
        std::uint64_t a,b,c,d;std::memcpy(&a,tail+i,8);std::memcpy(&b,tail+i+8,8);
        std::memcpy(&c,tail+i+16,8);std::memcpy(&d,tail+i+24,8);
        h0=(h0^a)*prime;h1=(h1^b)*prime;h2=(h2^c)*prime;h3=(h3^d)*prime;
    }
    for(;i+8<=bytes;i+=8){std::uint64_t v;std::memcpy(&v,tail+i,8);h0=(h0^v)*prime;}
    if constexpr(bytes%8){std::uint32_t v;std::memcpy(&v,tail+bytes-4,4);h1=(h1^v)*prime;}
    auto h=h0^(h1<<13|h1>>51)^(h2<<29|h2>>35)^(h3<<47|h3>>17);
    h^=h>>33;h*=0xff51afd7ed558ccdull;h^=h>>33;
    return std::size_t(h);
}
namespace {unsigned preferred_width{},preferred_height{},native_refresh{120};Context::Window game_window;bool window_set{};
// Window pacing (pace_frames): vertical sync, or a frame limiter at window_limit_fps.
bool window_vsync{true},window_mode_changed{};unsigned window_limit_fps{};
std::chrono::steady_clock::time_point window_next_frame{};std::uint64_t window_wait_ns{};}
std::uint64_t Context::take_present_wait_ns(){const auto v=window_wait_ns;window_wait_ns=0;return v;}
void Context::set_window(Window window){game_window=std::move(window);window_set=static_cast<bool>(game_window.create_surface);}
bool Context::has_window(){return window_set;}
#ifdef OR2_PS5_PAYLOAD
extern "C" int wsi_videoout_set_flip_rate(int rate);   // PS5 RADV VideoOut WSI
#endif
void Context::prefer_scanout(unsigned width,unsigned height){preferred_width=width;preferred_height=height;}
unsigned Context::display_refresh(){
#ifdef OR2_VK_WINDOW
    // The refresh rate of the window's monitor.
    if(window_set){const unsigned hz=game_window.refresh_hz?game_window.refresh_hz():0u;return hz>1u?hz:60u;}
#endif
    return native_refresh;
}
void Context::pace_frames(unsigned frames_per_second){
#ifdef OR2_VK_WINDOW
    // Window: FIFO (vertical sync) when the monitor's refresh is a multiple of
    // the rate (59 / 60 / 61 Hz count as 60); any other rate (120 on a 60 or
    // 144 Hz monitor) presents without vertical sync (IMMEDIATE, else MAILBOX)
    // and is held to the rate by present().
    const unsigned fps=std::max(1u,frames_per_second),refresh=display_refresh(),k=(refresh+fps/2u)/fps;
    const bool multiple=k>=1u&&(refresh>k*fps?refresh-k*fps:k*fps-refresh)<=k;
    // FIFO presents at every vblank (Vulkan has no swap interval): a rate below the refresh (60 on a
    // 120 Hz monitor) keeps vertical sync and the timer holds each frame for its k vblanks.
    window_limit_fps=multiple&&k==1u?0u:fps;window_vsync=multiple;window_next_frame={};window_mode_changed=true;
    std::fprintf(stdout,"[vk-window] %u fps on a %u Hz monitor (%s)\n",fps,refresh,
        multiple?(k==1u?"vertical sync":"vertical sync, timer paced"):"no vertical sync, timer paced");
#elif defined(OR2_PS5_PAYLOAD)
    static unsigned paced{};
    if(native_refresh>=120u&&paced!=frames_per_second){paced=frames_per_second;const int result=wsi_videoout_set_flip_rate(frames_per_second>=120u?0:1);
        std::fprintf(stdout,"[vk-display] %u fps on %u Hz (flip rate %d)\n",frames_per_second,native_refresh,result);}
#else
    (void)frames_per_second;
#endif
}
VkDisplayModePropertiesKHR select_display_mode(const std::vector<VkDisplayModePropertiesKHR>& modes,unsigned width,unsigned height,unsigned refresh_mhz){
    const VkDisplayModePropertiesKHR* best=nullptr;
    auto fits=[&](const auto& m){return m.parameters.visibleRegion.width>=width&&m.parameters.visibleRegion.height>=height;};
    auto area=[](const auto& m){return std::uint64_t(m.parameters.visibleRegion.width)*m.parameters.visibleRegion.height;};
    auto refresh=[&](const auto& m){return std::abs(std::int64_t(m.parameters.refreshRate)-std::int64_t(refresh_mhz));};
    for(const auto& mode:modes){
        if(!mode.parameters.visibleRegion.width||!mode.parameters.visibleRegion.height)continue;
        if(!best||
           (fits(mode)!=fits(*best)?fits(mode):
            area(mode)!=area(*best)?(fits(mode)?area(mode)<area(*best):area(mode)>area(*best)):
            refresh(mode)<refresh(*best)))best=&mode;
    }
    if(!best)throw std::runtime_error("No valid native display mode");
    return *best;
}
#include "vk_recording.inc"
Context::Context(unsigned width,unsigned height,bool native_display):native_(native_display){
    try{
        load_global();
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};app.pApplicationName="OutRun2006";app.apiVersion=VK_API_VERSION_1_1;
        std::vector<const char*> extensions;
        if(native_){
#ifdef OR2_PS5_PAYLOAD
            extensions={VK_KHR_SURFACE_EXTENSION_NAME,VK_KHR_DISPLAY_EXTENSION_NAME};
#elif defined(OR2_VK_WINDOW)
            // The window system's surface extensions, as the port names them.
            if(!window_set)throw std::runtime_error("No game window for the Vulkan surface");
            extensions=game_window.instance_extensions;
#else
            throw std::runtime_error("This build presents no Vulkan display");
#endif
        }
#ifdef OR2_VK_DLSS
        // NVIDIA DLSS: NGX's instance extensions, when the loader offers them all.
        unsigned ngx_instance_count=0,ngx_device_count=0;const char** ngx_instance=nullptr;const char** ngx_device=nullptr;
        bool ngx_ok=NVSDK_NGX_SUCCEED(NVSDK_NGX_VULKAN_RequiredExtensions(&ngx_instance_count,&ngx_instance,&ngx_device_count,&ngx_device));
        if(ngx_ok){
            const auto enumerate=reinterpret_cast<PFN_vkEnumerateInstanceExtensionProperties>(get_instance_proc_addr(nullptr,"vkEnumerateInstanceExtensionProperties"));
            unsigned n=0;if(enumerate)enumerate(nullptr,&n,nullptr);std::vector<VkExtensionProperties> offered(n);
            if(enumerate)enumerate(nullptr,&n,offered.data());
            for(unsigned i=0;i<ngx_instance_count;++i){
                if(std::none_of(offered.begin(),offered.end(),[&](const auto& e){return std::strcmp(e.extensionName,ngx_instance[i])==0;})){ngx_ok=false;break;}}
            if(ngx_ok)for(unsigned i=0;i<ngx_instance_count;++i)
                if(std::none_of(extensions.begin(),extensions.end(),[&](const char* e){return std::strcmp(e,ngx_instance[i])==0;}))extensions.push_back(ngx_instance[i]);
        }
#endif
        VkInstanceCreateInfo info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};info.pApplicationInfo=&app;
        info.enabledExtensionCount=unsigned(extensions.size());info.ppEnabledExtensionNames=extensions.data();
        require(vkCreateInstance(&info,nullptr,&instance_),"Create Vulkan instance");load_instance(instance_,native_);
        unsigned count=0;require(vkEnumeratePhysicalDevices(instance_,&count,nullptr),"Enumerate Vulkan devices");
        if(!count)throw std::runtime_error("No Vulkan physical device");
        std::vector<VkPhysicalDevice> devices(count);require(vkEnumeratePhysicalDevices(instance_,&count,devices.data()),"Get Vulkan devices");
        bool found=false;
        for(auto candidate:devices){
            vkGetPhysicalDeviceQueueFamilyProperties(candidate,&count,nullptr);std::vector<VkQueueFamilyProperties> families(count);
            vkGetPhysicalDeviceQueueFamilyProperties(candidate,&count,families.data());
            for(unsigned i=0;i<count;++i)if(families[i].queueFlags&VK_QUEUE_GRAPHICS_BIT){
                physical_=candidate;family_=i;found=true;break;
            }
            if(found)break;
        }
        if(!found)throw std::runtime_error("No graphics queue");
        vkGetPhysicalDeviceProperties(physical_,&properties_);vkGetPhysicalDeviceMemoryProperties(physical_,&memory_);
        if(!OR2_ENV_ON("OR2_VK_DEDICATED"))arena_=std::make_shared<MemoryArena>();   // R99 (its device: the first allocation's)
        vkGetPhysicalDeviceFeatures(physical_,&features_);
        const auto samples=sample_counts_=properties_.limits.framebufferColorSampleCounts&properties_.limits.framebufferDepthSampleCounts;
        max_samples_=(samples&VK_SAMPLE_COUNT_4_BIT)?4:(samples&VK_SAMPLE_COUNT_2_BIT)?2:1;
#ifdef OR2_VK_TEST_HOOKS
        // Compare the supported fallback depth format on the same GPU/runtime.
        if(env("DEPTH32"))depth_format_=VK_FORMAT_D32_SFLOAT_S8_UINT;
#endif
        VkFormatProperties format{};vkGetPhysicalDeviceFormatProperties(physical_,depth_format_,&format);
        if(!(format.optimalTilingFeatures&VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT))depth_format_=VK_FORMAT_D32_SFLOAT_S8_UINT;
        vkGetPhysicalDeviceFormatProperties(physical_,depth_format_,&format);
        if(!(format.optimalTilingFeatures&VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT))throw std::runtime_error("No Vulkan depth/stencil format");
        const float priority=1;VkDeviceQueueCreateInfo queue{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        queue.queueFamilyIndex=family_;queue.queueCount=1;queue.pQueuePriorities=&priority;
        VkPhysicalDeviceFeatures enabled{};enabled.fillModeNonSolid=features_.fillModeNonSolid;
        enabled.sampleRateShading=features_.sampleRateShading;   // transparency_supersampling
        enabled.independentBlend=features_.independentBlend;
        enabled.textureCompressionBC=features_.textureCompressionBC;
        enabled.shaderInt16=features_.shaderInt16;
        enabled.shaderStorageImageExtendedFormats=features_.shaderStorageImageExtendedFormats;
        enabled.shaderStorageImageReadWithoutFormat=features_.shaderStorageImageReadWithoutFormat;
        enabled.shaderStorageImageWriteWithoutFormat=features_.shaderStorageImageWriteWithoutFormat;
        enabled.samplerAnisotropy=features_.samplerAnisotropy;enabled.occlusionQueryPrecise=features_.occlusionQueryPrecise;
        require(vkEnumerateDeviceExtensionProperties(physical_,nullptr,&count,nullptr),"Enumerate device extensions");
        std::vector<VkExtensionProperties> advertised(count);
        require(vkEnumerateDeviceExtensionProperties(physical_,nullptr,&count,advertised.data()),"Get device extensions");
        auto extension=[&](const char* name){return std::any_of(advertised.begin(),advertised.end(),[&](const auto& e){return std::strcmp(e.extensionName,name)==0;});};
        std::vector<const char*> device_extensions;
        if(native_)device_extensions.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
        mirror_clamp_=extension(VK_KHR_SAMPLER_MIRROR_CLAMP_TO_EDGE_EXTENSION_NAME);
        if(mirror_clamp_)device_extensions.push_back(VK_KHR_SAMPLER_MIRROR_CLAMP_TO_EDGE_EXTENSION_NAME);
        VkPhysicalDeviceCustomBorderColorFeaturesEXT borders{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUSTOM_BORDER_COLOR_FEATURES_EXT};
        if(extension(VK_EXT_CUSTOM_BORDER_COLOR_EXTENSION_NAME)){
            VkPhysicalDeviceFeatures2 queried{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};queried.pNext=&borders;
            vkGetPhysicalDeviceFeatures2(physical_,&queried);custom_border_=borders.customBorderColors!=0;
            if(custom_border_)device_extensions.push_back(VK_EXT_CUSTOM_BORDER_COLOR_EXTENSION_NAME);
        }
#ifdef OR2_FSR4_VULKAN
        VkPhysicalDeviceShaderFloat16Int8Features arithmetic{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT16_INT8_FEATURES};
        VkPhysicalDeviceShaderIntegerDotProductFeatures dots{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_INTEGER_DOT_PRODUCT_FEATURES};
        if(extension(VK_KHR_SHADER_FLOAT16_INT8_EXTENSION_NAME)&&extension(VK_KHR_SHADER_INTEGER_DOT_PRODUCT_EXTENSION_NAME)){
            VkPhysicalDeviceFeatures2 queried{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};queried.pNext=&arithmetic;arithmetic.pNext=&dots;
            vkGetPhysicalDeviceFeatures2(physical_,&queried);
            fsr4_arithmetic_=features_.shaderInt16&&arithmetic.shaderFloat16&&arithmetic.shaderInt8&&dots.shaderIntegerDotProduct;
            if(fsr4_arithmetic_){
                device_extensions.push_back(VK_KHR_SHADER_FLOAT16_INT8_EXTENSION_NAME);
                device_extensions.push_back(VK_KHR_SHADER_INTEGER_DOT_PRODUCT_EXTENSION_NAME);
            }
        }
        VkPhysicalDeviceSubgroupSizeControlFeaturesEXT subgroups{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_SIZE_CONTROL_FEATURES_EXT};
        if(fsr4_arithmetic_&&extension(VK_EXT_SUBGROUP_SIZE_CONTROL_EXTENSION_NAME)){
            const auto props2=reinterpret_cast<PFN_vkGetPhysicalDeviceProperties2>(get_instance_proc_addr(instance_,"vkGetPhysicalDeviceProperties2"));
            if(props2){
                VkPhysicalDeviceFeatures2 queried{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};queried.pNext=&subgroups;
                vkGetPhysicalDeviceFeatures2(physical_,&queried);
                VkPhysicalDeviceSubgroupSizeControlPropertiesEXT sizes{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_SIZE_CONTROL_PROPERTIES_EXT};
                VkPhysicalDeviceProperties2 properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};properties.pNext=&sizes;props2(physical_,&properties);
                // The largest FSR4 group has 256 invocations. Wave32 reduces
                // register pressure in the INT8 convolution kernels on RDNA.
                if(subgroups.subgroupSizeControl&&(sizes.requiredSubgroupSizeStages&VK_SHADER_STAGE_COMPUTE_BIT)&&
                   sizes.minSubgroupSize<=32&&sizes.maxSubgroupSize>=32&&sizes.maxComputeWorkgroupSubgroups>=8){
                    neural_subgroup_size_=32;
                    device_extensions.push_back(VK_EXT_SUBGROUP_SIZE_CONTROL_EXTENSION_NAME);
                }
            }
            subgroups.computeFullSubgroups=VK_FALSE;
        }
#endif
#ifdef OR2_VK_DLSS
        // NGX's device extensions (all of them or DLSS stays off), with buffer device addresses.
        VkPhysicalDeviceBufferDeviceAddressFeatures addresses{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES};
        if(ngx_ok){
            for(unsigned i=0;i<ngx_device_count;++i)if(!extension(ngx_device[i])){ngx_ok=false;break;}
            if(ngx_ok){
                for(unsigned i=0;i<ngx_device_count;++i)
                    if(std::none_of(device_extensions.begin(),device_extensions.end(),[&](const char* e){return std::strcmp(e,ngx_device[i])==0;}))
                        device_extensions.push_back(ngx_device[i]);
                if(std::any_of(device_extensions.begin(),device_extensions.end(),[](const char* e){return std::strcmp(e,VK_KHR_BUFFER_DEVICE_ADDRESS_EXTENSION_NAME)==0;})){
                    VkPhysicalDeviceFeatures2 queried{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};queried.pNext=&addresses;
                    vkGetPhysicalDeviceFeatures2(physical_,&queried);addresses.pNext=nullptr;
                }
                dlss_extensions_=true;
            }
        }
#endif
        VkDeviceCreateInfo dev{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};dev.queueCreateInfoCount=1;dev.pQueueCreateInfos=&queue;dev.pEnabledFeatures=&enabled;
        dev.enabledExtensionCount=unsigned(device_extensions.size());dev.ppEnabledExtensionNames=device_extensions.data();
        if(custom_border_)dev.pNext=&borders;
#ifdef OR2_FSR4_VULKAN
        if(fsr4_arithmetic_){dots.pNext=const_cast<void*>(dev.pNext);dev.pNext=&arithmetic;}
        if(neural_subgroup_size_){subgroups.pNext=const_cast<void*>(dev.pNext);dev.pNext=&subgroups;}
#endif
#ifdef OR2_VK_DLSS
        if(addresses.bufferDeviceAddress){addresses.pNext=const_cast<void*>(dev.pNext);dev.pNext=&addresses;}
#endif
        require(vkCreateDevice(physical_,&dev,nullptr,&device_),"Create Vulkan device");load_device(device_,native_);
        vkGetDeviceQueue(device_,family_,0,&queue_);
        for(auto& f:frames_){
            VkCommandPoolCreateInfo pool{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};pool.queueFamilyIndex=family_;
            require(vkCreateCommandPool(device_,&pool,nullptr,&f.pool),"Create command pool");
            VkCommandBufferAllocateInfo commands{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};commands.commandPool=f.pool;
            commands.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY;commands.commandBufferCount=1;
            require(vkAllocateCommandBuffers(device_,&commands,&f.command),"Allocate command buffer");
            VkFenceCreateInfo fence{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};require(vkCreateFence(device_,&fence,nullptr,&f.fence),"Create frame fence");
            VkSemaphoreCreateInfo semaphore{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
            if(native_)require(vkCreateSemaphore(device_,&semaphore,nullptr,&f.acquired),"Create acquire semaphore");
        }
        std::array<VkDescriptorSetLayoutBinding,17> bindings{};
        for(unsigned i=0;i<bindings.size();++i){bindings[i].binding=i;bindings[i].descriptorCount=1;
            bindings[i].descriptorType=i<3||i>=15?VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC:VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            bindings[i].stageFlags=i==16?VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT:i>=15?VK_SHADER_STAGE_VERTEX_BIT:VK_SHADER_STAGE_FRAGMENT_BIT;}
        VkDescriptorSetLayoutCreateInfo layout{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};layout.bindingCount=unsigned(bindings.size());layout.pBindings=bindings.data();
        require(vkCreateDescriptorSetLayout(device_,&layout,nullptr,&descriptor_layout_),"Create descriptor layout");
        VkPipelineLayoutCreateInfo pipeline{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};pipeline.setLayoutCount=1;pipeline.pSetLayouts=&descriptor_layout_;
        require(vkCreatePipelineLayout(device_,&pipeline,nullptr,&pipeline_layout_),"Create pipeline layout");
        auto shader=[&](unsigned i,const auto& words){VkShaderModuleCreateInfo s{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};s.codeSize=sizeof(words);s.pCode=words;
            require(vkCreateShaderModule(device_,&s,nullptr,&shaders_[i]),"Create SPIR-V module");};
        shader(4,shaders::display_vert);shader(5,shaders::display_frag);shader(6,shaders::full_vert);shader(7,shaders::fxaa_frag);
        shader(12,shaders::generation_stability_frag);
        if constexpr(!typed::native_renderer_required){
            shader(0,shaders::pc_vert);shader(1,shaders::ffp_frag);shader(2,shaders::ps11_frag);shader(3,shaders::ps14_frag);
            shader(8,shaders::native_vert);shader(9,shaders::pc_fsr_vert);shader(10,shaders::native_fsr_vert);shader(11,shaders::ffp_fsr_frag);
            shader(14,shaders::stencil_frag);
            if(features_.sampleRateShading){const auto words=sample_interpolated_shader(shaders::ffp_frag,std::size(shaders::ffp_frag));
                VkShaderModuleCreateInfo info{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};info.codeSize=words.size()*4;info.pCode=words.data();
                require(vkCreateShaderModule(device_,&info,nullptr,&shaders_[13]),"Create sample-interpolated FFP shader");}
            for(const auto& prepared:shaders::prepared_shaders){VkShaderModuleCreateInfo info{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
                info.codeSize=prepared.bytes;info.pCode=prepared.words;VkShaderModule module{};
                require(vkCreateShaderModule(device_,&info,nullptr,&module),"Create offline prepared shader");prepared_shaders_[{prepared.kind,prepared.key}]=module;
                if(features_.sampleRateShading&&(prepared.kind==1||prepared.kind==2)){
                    const auto words=sample_interpolated_shader(prepared.words,prepared.bytes/4);info.codeSize=words.size()*4;info.pCode=words.data();
                    require(vkCreateShaderModule(device_,&info,nullptr,&module),"Create offline sample-interpolated shader");prepared_shaders_[{prepared.kind+7,prepared.key}]=module;
                }}
            if(!prepared_shaders_.empty())std::fprintf(stdout,"[vk-shaders] %zu offline prepared programs\n",prepared_shaders_.size());
            shader_hash_=hash_bytes(shaders::pc_vert,sizeof shaders::pc_vert);
            for(const auto bytes:{std::make_pair(shaders::ffp_frag,sizeof shaders::ffp_frag),std::make_pair(shaders::ps11_frag,sizeof shaders::ps11_frag),
                std::make_pair(shaders::ps14_frag,sizeof shaders::ps14_frag),std::make_pair(shaders::display_vert,sizeof shaders::display_vert),
                std::make_pair(shaders::display_frag,sizeof shaders::display_frag),std::make_pair(shaders::full_vert,sizeof shaders::full_vert),
                std::make_pair(shaders::fxaa_frag,sizeof shaders::fxaa_frag),std::make_pair(shaders::generation_stability_frag,sizeof shaders::generation_stability_frag),std::make_pair(shaders::native_vert,sizeof shaders::native_vert),
                std::make_pair(shaders::pc_fsr_vert,sizeof shaders::pc_fsr_vert),std::make_pair(shaders::native_fsr_vert,sizeof shaders::native_fsr_vert),
                std::make_pair(shaders::ffp_fsr_frag,sizeof shaders::ffp_fsr_frag),std::make_pair(shaders::ps11_fsr_frag,sizeof shaders::ps11_fsr_frag),
                std::make_pair(shaders::ps14_fsr_frag,sizeof shaders::ps14_fsr_frag),std::make_pair(shaders::stencil_frag,sizeof shaders::stencil_frag)})
                shader_hash_=hash_bytes(bytes.first,bytes.second,shader_hash_);
        }else{
            // The shared Context still presents and filters the typed frame. Its cache only warms these display pipelines.
            shader_hash_=hash_bytes(shaders::display_vert,sizeof shaders::display_vert);
            for(const auto bytes:{std::make_pair(shaders::display_frag,sizeof shaders::display_frag),
                std::make_pair(shaders::full_vert,sizeof shaders::full_vert),std::make_pair(shaders::fxaa_frag,sizeof shaders::fxaa_frag),
                std::make_pair(shaders::generation_stability_frag,sizeof shaders::generation_stability_frag)})
                shader_hash_=hash_bytes(bytes.first,bytes.second,shader_hash_);
        }
        // Existing canonical pipeline keys stay valid; the driver cache keys
        // include module bytecode, so the new SSAA modules cannot reuse old code.
        if(const auto* path=vulkan::env("VK_CACHE"))cache_path_=path;
        pipelines_.max_load_factor(.75f);pipelines_.reserve(1024);
        load_pipeline_cache();
        const auto warm_begin=std::chrono::steady_clock::now();launch_warm_=true;
        const auto bundled=[&](bool ahead){
            if constexpr(typed::native_renderer_required)return;
            if(!vulkan::env("VK_SKIP_PROFILE_WARMUP"))for(const auto& words:shaders::prepared_pipeline_states){
                static_assert(sizeof words==sizeof(PipelineState),"Prepared pipeline key size");
                PipelineState state;std::memcpy(&state,words.data(),sizeof state);
                if(state.samples>max_samples_)continue;
                this->pipeline(state,ahead);
            }
        };
        // Queue the complete population before joining it. Workers compile in
        // parallel while the caller claims unstarted jobs; every required
        // pipeline is ready before startup ends, including on an empty cache.
        for(const auto& state:cached_states_)this->pipeline(state,true);
        bundled(true);
        this->pipeline(arcade_glow_pipeline(VK_FORMAT_R8G8B8A8_UNORM),true);
        for(const auto& state:cached_states_)this->pipeline(state);
        const auto loaded_pipeline_count=pipelines_.size();
        bundled(false);
        this->pipeline(arcade_glow_pipeline(VK_FORMAT_R8G8B8A8_UNORM));
        warmed_pipelines_=unsigned(pipelines_.size());launch_warm_=false;
        cached_states_.clear();
        if(warmed_pipelines_)std::fprintf(stdout,"[vk-cache] warmed %u pipelines in %.3f ms\n",warmed_pipelines_,
            std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-warm_begin).count());
        cache_dirty_=pipelines_.size()!=loaded_pipeline_count;
        vkGetPhysicalDeviceQueueFamilyProperties(physical_,&count,nullptr);std::vector<VkQueueFamilyProperties> families(count);
        vkGetPhysicalDeviceQueueFamilyProperties(physical_,&count,families.data());
        for(auto& f:frames_){
            VkQueryPoolCreateInfo q{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};q.queryType=VK_QUERY_TYPE_OCCLUSION;q.queryCount=QueryCapacity;
            require(vkCreateQueryPool(device_,&q,nullptr,&f.occlusion),"Create occlusion pool");
            if(families[family_].timestampValidBits){q.queryType=VK_QUERY_TYPE_TIMESTAMP;q.queryCount=2+EffectTimingCount*2;
                require(vkCreateQueryPool(device_,&q,nullptr,&f.timestamps),"Create timestamps");}
        }
#ifdef OR2_VK_WINDOW
        // The window's swapchain; the off-screen image stands in while the window is minimized.
        display_width_=width;display_height_=height;host_display_=image(width,height);
        if(native_){
            surface_=game_window.create_surface(instance_);
            VkBool32 supported=0;require(vkGetPhysicalDeviceSurfaceSupportKHR(physical_,family_,surface_,&supported),"Check window queue");
            if(!supported)throw std::runtime_error("The graphics queue cannot present to the window");
            create_swapchain();
        }
#else
        if(native_)setup_display(width,height);
        else{display_width_=width;display_height_=height;host_display_=image(width,height);}
#endif
        std::fprintf(stdout,"Vulkan GPU: %s, API %u.%u.%u, display %ux%u\n",properties_.deviceName,
            VK_API_VERSION_MAJOR(properties_.apiVersion),VK_API_VERSION_MINOR(properties_.apiVersion),VK_API_VERSION_PATCH(properties_.apiVersion),display_width_,display_height_);
        // Native PS5 recording overlaps the game thread; other platforms
        // opt in explicitly. Zero keeps the serial diagnostic reference.
        unsigned worker_count=0;
#ifdef OR2_PS5_PAYLOAD
        if(native_display)worker_count=2;
#endif
        if(const char* value=vulkan::env("VK_RECORD_WORKERS"))worker_count=unsigned(std::min(4ul,std::strtoul(value,nullptr,10)));
        if(const char* value=vulkan::env("VK_RECORD_BATCH"))recording_batch_size.store(unsigned(std::strtoul(value,nullptr,10)),std::memory_order_relaxed);
        const auto override=recording_worker_override.load(std::memory_order_relaxed);
        if(override>=0)worker_count=unsigned(override);
        if(worker_count){try{recording_workers_=std::make_unique<RecordingWorkers>(device_,family_,pipeline_layout_,worker_count);}
            catch(const std::exception& e){OR2_PORT_FAULT();std::fprintf(stderr,"[vk-workers] unavailable: %s; serial recording\n",e.what());}}
        std::fprintf(stdout,"[vk-workers] recording workers=%u batch=%u\n",recording_workers_?worker_count:0u,recording_workers_?recording_workers_->batch:0u);
    }catch(...){destroy();throw;}
}
Context::~Context(){destroy();}
void Context::destroy(){
    if(device_){
        preparer_.reset();   // the worker's unclaimed resources, before the device
        pso_join();   // R103: the pipeline threads, before the cache and the device
        if(recording_workers_){recording_workers_->seal();recording_workers_->wait(false);}
        vkDeviceWaitIdle(device_);recording_workers_.reset();
        try{save_pipeline_cache();}catch(...){OR2_PORT_FAULT();}
        // Drain the latest pending snapshot while the cache and device are alive.
        cache_writer_.reset();
        for(auto& f:frames_){
            for(auto framebuffer:f.framebuffers)vkDestroyFramebuffer(device_,framebuffer,nullptr);f.framebuffers.clear();
            f.retained.clear();f.retained_buffers.clear();f.buffers.clear();
        }
        active_={};host_display_.reset();swap_images_.clear();
        for(auto& [_,p]:pipelines_)vkDestroyPipeline(device_,p,nullptr);
        if(pipeline_cache_)vkDestroyPipelineCache(device_,pipeline_cache_,nullptr);
        for(auto& [_,p]:passes_)vkDestroyRenderPass(device_,p,nullptr);
        for(auto& [_,s]:samplers_)vkDestroySampler(device_,s,nullptr);
        for(auto s:shaders_)if(s)vkDestroyShaderModule(device_,s,nullptr);
        for(const auto& entry:prepared_shaders_)vkDestroyShaderModule(device_,entry.second,nullptr);
        for(const auto& entry:linked_shaders_)vkDestroyShaderModule(device_,entry.second,nullptr);
        for(auto& f:frames_){
            for(auto p:f.pools)vkDestroyDescriptorPool(device_,p,nullptr);
            if(f.timestamps)vkDestroyQueryPool(device_,f.timestamps,nullptr);if(f.occlusion)vkDestroyQueryPool(device_,f.occlusion,nullptr);
        }
        if(pipeline_layout_)vkDestroyPipelineLayout(device_,pipeline_layout_,nullptr);
        if(descriptor_layout_)vkDestroyDescriptorSetLayout(device_,descriptor_layout_,nullptr);
        for(auto& f:frames_){
            if(f.fence)vkDestroyFence(device_,f.fence,nullptr);if(f.pool)vkDestroyCommandPool(device_,f.pool,nullptr);
            if(f.acquired)vkDestroySemaphore(device_,f.acquired,nullptr);
        }
        for(auto s:rendered_)vkDestroySemaphore(device_,s,nullptr);rendered_.clear();
        if(arena_){arena_->retire();arena_.reset();}   // R99: the memory blocks, before the device
#ifdef OR2_VK_DLSS
        // NGX keeps the device it was initialised with (DLSS availability is queried at start).
        if(dlss_extensions_)NVSDK_NGX_VULKAN_Shutdown1(device_);
#endif
        if(swapchain_)vkDestroySwapchainKHR(device_,swapchain_,nullptr);vkDestroyDevice(device_,nullptr);device_=VK_NULL_HANDLE;
    }
    if(surface_)vkDestroySurfaceKHR(instance_,surface_,nullptr);if(instance_)vkDestroyInstance(instance_,nullptr);
}
void Context::load_pipeline_cache(){
    std::vector<std::uint8_t> data;
    if(!cache_path_.empty())if(auto* file=std::fopen(cache_path_.c_str(),"rb")){
        CacheHeader header{};
        bool valid=std::fread(&header,sizeof header,1,file)==1&&std::memcmp(header.magic,"OR2VKPC2",8)==0&&header.version==2&&
            header.key_size==sizeof(PipelineState)&&header.keys<=MaxCachedStates&&header.bytes>=32&&header.bytes<=MaxCacheBytes;
        if(valid){cached_states_.resize(header.keys);data.resize(header.bytes);
            valid=std::fread(cached_states_.data(),sizeof(PipelineState),header.keys,file)==header.keys&&
                std::fread(data.data(),1,data.size(),file)==data.size()&&std::fgetc(file)==EOF;
            if(valid){std::uint32_t vk_header[4]{};std::memcpy(vk_header,data.data(),16);
                valid=vk_header[0]>=32&&vk_header[0]<=data.size()&&vk_header[1]==VK_PIPELINE_CACHE_HEADER_VERSION_ONE&&
                    vk_header[2]==properties_.vendorID&&vk_header[3]==properties_.deviceID&&
                    std::memcmp(data.data()+16,properties_.pipelineCacheUUID,VK_UUID_SIZE)==0&&
                    hash_bytes(data.data(),data.size(),hash_bytes(cached_states_.data(),cached_states_.size()*sizeof(PipelineState)))==header.checksum;}
            for(const auto& key:cached_states_)if(key.layout>3||(key.shader>2&&!(key.layout==2&&key.shader==3))||(key.samples!=1&&key.samples!=2&&key.samples!=4)||
                key.samples>max_samples_||key.depth>1||(key.format!=VK_FORMAT_R8G8B8A8_UNORM&&key.format!=VK_FORMAT_B8G8R8A8_UNORM))valid=false;
        }
        std::fclose(file);
        if(!valid){data.clear();cached_states_.clear();std::fprintf(stdout,"[vk-cache] ignored incompatible/corrupt cache\n");}
        else{
            // The driver cache identifies shaders internally and is already
            // checked against device/driver UUID and checksum. A changed game
            // shader invalidates only our eager-warm keys, not unchanged AMD
            // FSR/FG binaries that would otherwise compile again for seconds.
            if(header.shaders!=shader_hash_){cached_states_.clear();std::fprintf(stdout,"[vk-cache] game shaders changed; retaining compatible driver binaries\n");}
            std::fprintf(stdout,"[vk-cache] loaded %zu bytes, %zu pipeline keys\n",data.size(),cached_states_.size());
        }
    }
    loaded_driver_cache_bytes_=data.size();
    VkPipelineCacheCreateInfo info{VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO};info.initialDataSize=data.size();info.pInitialData=data.data();
    auto result=vkCreatePipelineCache(device_,&info,nullptr,&pipeline_cache_);
    if(result!=VK_SUCCESS&&!data.empty()){loaded_driver_cache_bytes_=0;cached_states_.clear();info.initialDataSize=0;info.pInitialData=nullptr;result=vkCreatePipelineCache(device_,&info,nullptr,&pipeline_cache_);}
    require(result,"Create Vulkan pipeline cache");
}
void Context::save_pipeline_cache(){
    if(cache_writer_&&cache_writer_->failed.exchange(false,std::memory_order_relaxed))cache_dirty_=true;
    if(!pipeline_cache_||!cache_dirty_||cache_path_.empty()||pipelines_.size()>MaxCachedStates)return;
    CacheWriter::Packet snapshot;snapshot.path=cache_path_;snapshot.device=device_;snapshot.cache=pipeline_cache_;
    snapshot.keys.reserve(pipelines_.size());for(const auto& entry:pipelines_)snapshot.keys.push_back(entry.first);
    auto& h=snapshot.header;std::memcpy(h.magic,"OR2VKPC2",8);h.version=2;h.key_size=sizeof(PipelineState);
    h.keys=unsigned(snapshot.keys.size());h.shaders=shader_hash_;
    if(!cache_writer_)cache_writer_=std::make_unique<CacheWriter>();
    cache_writer_->queue(std::move(snapshot));cache_dirty_=false;
}
unsigned Context::memory_type(unsigned bits,VkMemoryPropertyFlags flags){
    for(unsigned i=0;i<memory_.memoryTypeCount;++i)if((bits&(1u<<i))&&(memory_.memoryTypes[i].propertyFlags&flags)==flags)return i;
    throw std::runtime_error("No compatible Vulkan memory type");
}
std::unique_ptr<Buffer> Context::buffer(VkDeviceSize size,VkBufferUsageFlags usage){
    auto b=std::make_unique<Buffer>();b->device=device_;b->size=size;
    VkBufferCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};info.size=size;info.usage=usage;
    require(vkCreateBuffer(device_,&info,nullptr,&b->buffer),"Create buffer");VkMemoryRequirements requirements{};
    vkGetBufferMemoryRequirements(device_,b->buffer,&requirements);VkMemoryAllocateInfo memory{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    memory.allocationSize=requirements.size;memory.memoryTypeIndex=memory_type(requirements.memoryTypeBits,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VkDeviceMemory block{};
    if(arena_&&arena_->allocate(device_,memory.memoryTypeIndex,true,requirements.size,requirements.alignment,b->slot,block,&b->mapped)){   // R99
        b->slot.arena=arena_;require(vkBindBufferMemory(device_,b->buffer,block,b->slot.offset),"Bind buffer");return b;}
    require(vkAllocateMemory(device_,&memory,nullptr,&b->memory),"Allocate upload memory");require(vkBindBufferMemory(device_,b->buffer,b->memory,0),"Bind buffer");
    require(vkMapMemory(device_,b->memory,0,VK_WHOLE_SIZE,0,&b->mapped),"Map buffer");return b;
}
Texture Context::image(unsigned w,unsigned h,unsigned levels,unsigned layers,VkFormat format,unsigned samples,bool storage){
    if(!w||!h||w>properties_.limits.maxImageDimension2D||h>properties_.limits.maxImageDimension2D||!levels||(layers!=1&&layers!=6))throw std::runtime_error("Invalid Vulkan image size");
    auto t=std::make_shared<Image>();t->device=device_;t->width=w;t->height=h;t->levels=levels;t->layers=layers;t->format=format;t->samples=VkSampleCountFlagBits(samples);
    const bool depth=format==VK_FORMAT_D24_UNORM_S8_UINT||format==VK_FORMAT_D32_SFLOAT_S8_UINT;
    if(depth)t->aspect=VK_IMAGE_ASPECT_DEPTH_BIT|VK_IMAGE_ASPECT_STENCIL_BIT;
    VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};info.imageType=VK_IMAGE_TYPE_2D;info.format=format;info.extent={w,h,1};
    info.mipLevels=levels;info.arrayLayers=layers;info.samples=t->samples;info.tiling=VK_IMAGE_TILING_OPTIMAL;
    const bool blocks=format>=VK_FORMAT_BC1_RGB_UNORM_BLOCK&&format<=VK_FORMAT_BC7_SRGB_BLOCK;   // sampled only
    info.usage=VK_IMAGE_USAGE_TRANSFER_DST_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT|(depth?VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT:blocks?VK_IMAGE_USAGE_SAMPLED_BIT:VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_SAMPLED_BIT);
    if(storage){if(depth||samples!=1)throw std::runtime_error("FSR storage image must be single-sampled colour");info.usage|=VK_IMAGE_USAGE_STORAGE_BIT;t->storage=true;}
    if(layers==6)info.flags=VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
    require(vkCreateImage(device_,&info,nullptr,&t->image),"Create image");VkMemoryRequirements requirements{};vkGetImageMemoryRequirements(device_,t->image,&requirements);
    VkMemoryAllocateInfo memory{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};memory.allocationSize=requirements.size;memory.memoryTypeIndex=memory_type(requirements.memoryTypeBits,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    VkDeviceMemory block{};
    if(arena_&&arena_->allocate(device_,memory.memoryTypeIndex,false,requirements.size,requirements.alignment,t->slot,block,nullptr)){   // R99
        t->slot.arena=arena_;require(vkBindImageMemory(device_,t->image,block,t->slot.offset),"Bind image");}
    else{require(vkAllocateMemory(device_,&memory,nullptr,&t->memory),"Allocate image memory");require(vkBindImageMemory(device_,t->image,t->memory,0),"Bind image");}
    VkImageViewCreateInfo view{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};view.image=t->image;view.viewType=layers==6?VK_IMAGE_VIEW_TYPE_CUBE:VK_IMAGE_VIEW_TYPE_2D;
    view.format=format;view.subresourceRange={VkImageAspectFlags(depth?VK_IMAGE_ASPECT_DEPTH_BIT:VK_IMAGE_ASPECT_COLOR_BIT),0,levels,0,layers};
    require(vkCreateImageView(device_,&view,nullptr,&t->view),"Create image view");return t;
}
void Context::start_recording(){
    if(recording_)return;
    poll();
    auto& f=frames_[frame_];
    if(f.submitted){
        // The slot's previous recording (FramesInFlight submissions ago) must
        // be complete before its uploads, descriptors and images are reused.
#ifdef OR2_PS5_PAYLOAD
        const runtime::ProfileScope wait(runtime::profile_key(runtime::ProfileRenderer,0,runtime::ProfPcFence));
#endif
        // The GPU (or the swap chain's vertical sync behind it) holding the CPU: waiting, not CPU work.
        const auto waited=std::chrono::steady_clock::now();
        require(vkWaitForFences(device_,1,&f.fence,VK_TRUE,std::numeric_limits<std::uint64_t>::max()),"Wait Vulkan frame");
        window_wait_ns+=std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-waited).count());
        retire(f);
    }
    for(auto framebuffer:f.framebuffers)vkDestroyFramebuffer(device_,framebuffer,nullptr);f.framebuffers.clear();active_={};f.retained.clear();f.retained_buffers.clear();
    for(auto& b:f.buffers)b->used=0;
    // Sets are immutable and belong to this frame slot. Its fence has retired,
    // so the same buffers and dynamic ranges can be rebound on the next use.
    // Bound historical material keys/pools; only a full cache resets pools.
    if(f.descriptor_sets.size()>=4096||f.pool_index>=4){
        f.descriptor_sets.clear();
        for(auto p:f.pools)require(vkResetDescriptorPool(device_,p,0),"Reset descriptors");
        f.pool_index=f.descriptor_count=0;
    }
    f.queries=0;
    f.epoch=++recording_epoch_;last_uniforms_={};empty_uniform_={};last_descriptor_set_={};bindings_valid_=false;
    require(vkResetCommandPool(device_,f.pool,0),"Reset commands");
    command_=f.command;
    VkCommandBufferBeginInfo info{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};info.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    require(vkBeginCommandBuffer(command_,&info),"Begin commands");recording_=true;
    // Absent uniform bindings have a stable zero slice at offset zero of the
    // slot's first buffer. Allocate it before any caller uploads this frame.
    const float zero[4]{};empty_uniform_=allocate(zero,sizeof zero);
    f.scene_timing=false;f.effect_timing=0;
    if(f.timestamps){vkCmdResetQueryPool(command_,f.timestamps,0,2+EffectTimingCount*2);vkCmdWriteTimestamp(command_,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,f.timestamps,0);}
}
void Context::retire(Frame& f){
    if(!f.submitted)return;
    f.submitted=false;
    if(f.timestamps){
        std::uint64_t times[2]{};
        if(vkGetQueryPoolResults(device_,f.timestamps,0,2,sizeof(times),times,8,VK_QUERY_RESULT_64_BIT)==VK_SUCCESS)
            {gpu_ns_=std::uint64_t(double(times[1]-times[0])*properties_.limits.timestampPeriod);if(f.scene_timing)scene_gpu_ns_=gpu_ns_;}
        for(unsigned effect=0;effect<EffectTimingCount;++effect)if(f.effect_timing&(1u<<effect)){
            if(vkGetQueryPoolResults(device_,f.timestamps,2+effect*2,2,sizeof(times),times,8,VK_QUERY_RESULT_64_BIT)==VK_SUCCESS)
                effect_gpu_ns_[effect]=std::uint64_t(double(times[1]-times[0])*properties_.limits.timestampPeriod);
        }
    }
    std::vector<std::uint64_t> samples(f.queries);
    if(f.queries){require(vkGetQueryPoolResults(device_,f.occlusion,0,f.queries,samples.size()*8,samples.data(),8,VK_QUERY_RESULT_64_BIT|VK_QUERY_RESULT_WAIT_BIT),"Read occlusion samples");
        for(auto n:samples)samples_passed_+=n;}
    retired_epoch_=std::max(retired_epoch_,f.epoch);
    for(auto& [_,listener]:listeners_)listener(f.epoch,samples);
}
void Context::poll(){
    // Retire in submission order so listeners see epochs ascending.
    // frame_ is the oldest slot: the next to record, after the newer ones.
    for(unsigned k=0;k<FramesInFlight;++k){auto& f=frames_[(frame_+k)%FramesInFlight];
        if(!f.submitted)continue;
        const auto status=vkGetFenceStatus(device_,f.fence);
        if(status==VK_NOT_READY)break;
        require(status,"Poll Vulkan frame");retire(f);
    }
}
unsigned Context::add_retire_listener(RetireListener listener){listeners_.emplace_back(next_listener_,std::move(listener));return next_listener_++;}
void Context::remove_retire_listener(unsigned id){
    listeners_.erase(std::remove_if(listeners_.begin(),listeners_.end(),[&](const auto& l){return l.first==id;}),listeners_.end());
}
// Raw users (compositor/FXAA/tests) may alter bindings without going through
// bind_draw. Invalidate before returning the command buffer to those callers.
VkCommandBuffer Context::commands(){
    start();if(pass_live_&&pass_parallel_)target(active_,false);bindings_valid_=false;return command_;
}
VkCommandBuffer Context::bind_draw(const DrawBindings& next){
    start();if(pass_live_&&pass_parallel_)target(active_,false);
    record_bindings(command_,pipeline_layout_,next,last_bindings_,bindings_valid_,state_commands,state_commands_saved);return command_;
}
void Context::end_pass(){
    if(pass_live_){if(query_live_)throw std::runtime_error("End render pass inside occlusion query");
        flush_recorded_draws();vkCmdEndRenderPass(command_);pass_live_=pass_parallel_=false;}
}
void Context::transition_image(const Texture& t,VkImageLayout layout){
    if(!t)return;start();
    if(t->retained_by!=this||t->retained_epoch!=recording_epoch_){
        frames_[frame_].retained.push_back(t);t->retained_by=this;t->retained_epoch=recording_epoch_;
    }
    if(t->layout==layout)return;
    end_pass();VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    barrier.oldLayout=t->layout;barrier.newLayout=layout;barrier.srcQueueFamilyIndex=barrier.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
    barrier.image=t->image;barrier.subresourceRange={t->aspect,0,t->levels,0,t->layers};
    const bool undefined=t->layout==VK_IMAGE_LAYOUT_UNDEFINED;
    barrier.srcAccessMask=undefined?0:VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT;
    barrier.dstAccessMask=VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT;
    vkCmdPipelineBarrier(command_,undefined?VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT:VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
        VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,0,0,nullptr,0,nullptr,1,&barrier);t->layout=layout;
}
Slice Context::allocate(const void* data,std::size_t size,VkDeviceSize alignment){
    start();alignment=std::max(alignment,properties_.limits.minUniformBufferOffsetAlignment);
    auto& buffers=frames_[frame_].buffers;
    for(auto& b:buffers){const auto offset=(b->used+alignment-1)/alignment*alignment;
        if(offset+size<=b->size){b->used=offset+size;auto* mapped=static_cast<unsigned char*>(b->mapped)+offset;
            if(data){std::memcpy(mapped,data,size);copy_count(copy_stats().ring,copy_stats().ring_n,size);}return {b->buffer,offset,size,mapped};}}
    buffers.push_back(buffer(std::max<VkDeviceSize>(4*1024*1024,size+alignment),VK_BUFFER_USAGE_VERTEX_BUFFER_BIT|VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT|VK_BUFFER_USAGE_TRANSFER_SRC_BIT));
    return allocate(data,size,alignment);
}
void Context::upload(const Texture& t,unsigned face,unsigned level,const void* data,std::size_t size){
    const unsigned w=std::max(1u,t->width>>level),h=std::max(1u,t->height>>level);
    // RGBA8 texels, or 4x4 blocks of 8 (BC1) / 16 bytes (BC2, BC3, BC7).
    const bool blocks=t->format>=VK_FORMAT_BC1_RGB_UNORM_BLOCK&&t->format<=VK_FORMAT_BC7_SRGB_BLOCK;
    const std::size_t block=t->format<=VK_FORMAT_BC1_RGBA_SRGB_BLOCK?8u:16u;
    const std::size_t expected=blocks?std::size_t((w+3)/4)*((h+3)/4)*block:std::size_t(w)*h*4;
    if(level>=t->levels||face>=t->layers||size!=expected)throw std::runtime_error("Vulkan texture upload size mismatch");
    const auto slice=allocate(data,size);copy_count(copy_stats().texture,copy_stats().texture_n,size);transition(t,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);end_pass();
    VkBufferImageCopy copy{};copy.bufferOffset=slice.offset;copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,level,face,1};copy.imageExtent={w,h,1};
    vkCmdCopyBufferToImage(command_,slice.buffer,t->image,t->layout,1,&copy);
    // Make repeated uploads to one subresource ordered even without a layout change.
    transition(t,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}
Slice Context::uniform(unsigned slot,const void* data,std::size_t size){
    start();auto& previous=last_uniforms_.at(slot);auto& bytes=last_uniform_bytes_[slot];
    if(previous.buffer&&previous.size==size&&std::memcmp(bytes.data(),data,size)==0)return previous;
    bytes.assign(static_cast<const std::uint8_t*>(data),static_cast<const std::uint8_t*>(data)+size);
    copy_count(copy_stats().uniform,copy_stats().uniform_n,size);
    return previous=allocate(data,size);
}
Slice Context::uniform_pair(unsigned slot,const void* first,const void* second,std::size_t half_size){
    start();auto& previous=last_uniforms_.at(slot);auto& bytes=last_uniform_bytes_[slot];
    const auto size=half_size*2;
    if(previous.buffer&&previous.size==size&&std::memcmp(bytes.data(),first,half_size)==0&&std::memcmp(bytes.data()+half_size,second,half_size)==0)return previous;
    bytes.resize(size);std::memcpy(bytes.data(),first,half_size);std::memcpy(bytes.data()+half_size,second,half_size);
    copy_count(copy_stats().uniform,copy_stats().uniform_n,size);
    return previous=allocate(bytes.data(),size);
}
bool Context::fsr4_supported()const{
    if(!fsr4_arithmetic_||!features_.shaderStorageImageWriteWithoutFormat||!features_.shaderStorageImageExtendedFormats||!fsr_supported())return false;
    VkFormatProperties properties{};vkGetPhysicalDeviceFormatProperties(physical_,VK_FORMAT_R16G16B16A16_SFLOAT,&properties);
    const auto required=VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT|VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT|VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT;
    return (properties.optimalTilingFeatures&required)==required;
}
bool Context::fsr_supported()const{
    if(properties_.limits.maxVertexInputAttributes<32||properties_.limits.maxVertexInputBindings<10||!features_.independentBlend)return false;
    for(auto format:{VK_FORMAT_R8G8B8A8_UNORM,VK_FORMAT_R32G32_SFLOAT,VK_FORMAT_R32_SFLOAT,VK_FORMAT_R8_UNORM}){
        VkFormatProperties properties{};vkGetPhysicalDeviceFormatProperties(physical_,format,&properties);
        const auto required=VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT|VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BLEND_BIT|
            VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT|VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT;
        if((properties.optimalTilingFeatures&required)!=required)return false;
    }return true;
}
VkRenderPass Context::render_pass(VkFormat format,unsigned samples,bool depth,bool temporal,VkFormat temporal_depth){
    const std::array<unsigned,5> key{unsigned(format),samples,unsigned(depth),unsigned(temporal),unsigned(temporal_depth)};
    if(auto it=passes_.find(key);it!=passes_.end())return it->second;
    VkAttachmentDescription attachments[5]{};
    const VkFormat formats[]{format,depth_format_,VK_FORMAT_R32G32_SFLOAT,temporal_depth,VK_FORMAT_R8_UNORM};
    for(unsigned i=0;i<5;++i){auto& a=attachments[i];a.format=formats[i];a.samples=VkSampleCountFlagBits(samples);
        a.loadOp=a.stencilLoadOp=VK_ATTACHMENT_LOAD_OP_LOAD;a.storeOp=a.stencilStoreOp=VK_ATTACHMENT_STORE_OP_STORE;
        a.initialLayout=a.finalLayout=i==1?VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;}
    VkAttachmentReference colours[]{{0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL},{2,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL},{3,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL},{4,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL}};
    VkAttachmentReference z{1,VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    VkSubpassDescription subpass{};subpass.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount=temporal?4:1;subpass.pColorAttachments=colours;if(depth)subpass.pDepthStencilAttachment=&z;
    VkSubpassDependency dependencies[2]{};dependencies[0].srcSubpass=VK_SUBPASS_EXTERNAL;dependencies[0].dstSubpass=0;dependencies[1].srcSubpass=0;dependencies[1].dstSubpass=VK_SUBPASS_EXTERNAL;
    for(auto& d:dependencies){d.srcStageMask=d.dstStageMask=VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;d.srcAccessMask=VK_ACCESS_MEMORY_WRITE_BIT;d.dstAccessMask=VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT;}
    VkRenderPassCreateInfo info{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};info.attachmentCount=temporal?5:depth?2:1;info.pAttachments=attachments;
    info.subpassCount=1;info.pSubpasses=&subpass;info.dependencyCount=2;info.pDependencies=dependencies;
    VkRenderPass result{};require(vkCreateRenderPass(device_,&info,nullptr,&result),"Create render pass");passes_[key]=result;return result;
}
void Context::target(const Target& target,bool allow_parallel){
    if(!target.colour)throw std::runtime_error("Missing Vulkan colour target");start();
    if(pass_live_&&target.colour==active_.colour&&target.depth==active_.depth&&target.face==active_.face&&target.level==active_.level&&target.motion==active_.motion&&(!pass_parallel_||allow_parallel))return;
    end_pass();transition(target.colour,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);transition(target.depth,VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
    const auto w=std::max(1u,target.colour->width>>target.level),h=std::max(1u,target.colour->height>>target.level);
    if(target.depth&&(target.depth->width!=w||target.depth->height!=h||target.depth->samples!=target.colour->samples))throw std::runtime_error("Vulkan depth/colour target mismatch");
    if(target.motion){for(const auto& image:{target.motion,target.linear_depth,target.reactive}){
        if(!image||image->width!=w||image->height!=h||image->samples!=VK_SAMPLE_COUNT_1_BIT)throw std::runtime_error("FSR attachment mismatch");transition(image,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);}}
    active_=target;active_pass_=render_pass(target.colour->format,unsigned(target.colour->samples),bool(target.depth),bool(target.motion),target.linear_depth?target.linear_depth->format:VK_FORMAT_R32_SFLOAT);
    VkImageView views[]{target.colour->attachment(target.face,target.level),target.depth?target.depth->attachment():VK_NULL_HANDLE,target.motion?target.motion->attachment():VK_NULL_HANDLE,target.linear_depth?target.linear_depth->attachment():VK_NULL_HANDLE,target.reactive?target.reactive->attachment():VK_NULL_HANDLE};
    VkFramebufferCreateInfo framebuffer{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};framebuffer.renderPass=active_pass_;framebuffer.attachmentCount=target.motion?5:target.depth?2:1;framebuffer.pAttachments=views;framebuffer.width=w;framebuffer.height=h;framebuffer.layers=1;
    VkFramebuffer result{};require(vkCreateFramebuffer(device_,&framebuffer,nullptr,&result),"Create framebuffer");frames_[frame_].framebuffers.push_back(result);
    VkRenderPassBeginInfo info{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};info.renderPass=active_pass_;info.framebuffer=result;info.renderArea.extent={w,h};active_framebuffer_=result;
    pass_parallel_=bool(recording_workers_)&&allow_parallel&&!query_live_;
    vkCmdBeginRenderPass(command_,&info,pass_parallel_?VK_SUBPASS_CONTENTS_SECONDARY_COMMAND_BUFFERS:VK_SUBPASS_CONTENTS_INLINE);pass_live_=true;++render_passes_started;
}
void Context::clear(const Target& target,unsigned flags,std::uint32_t argb,float depth,unsigned stencil_value){
    this->target(target);VkClearAttachment a[5]{};unsigned count=0;
    if(flags&1){a[count].aspectMask=VK_IMAGE_ASPECT_COLOR_BIT;auto& c=a[count++].clearValue.color.float32;
        c[0]=float((argb>>16)&255)/255;c[1]=float((argb>>8)&255)/255;c[2]=float(argb&255)/255;c[3]=float(argb>>24)/255;}
    // A depth/stencil clear between game layers leaves their colour intact.
    // Preserve the metadata for those pixels too; only a colour clear starts
    // a new scene image. Otherwise the road's depth/motion disappear beneath
    // later vehicle/transparent layers before reconstruction.
    if(target.motion&&(flags&1)){for(unsigned slot=1;slot<=3;++slot){a[count].aspectMask=VK_IMAGE_ASPECT_COLOR_BIT;a[count].colorAttachment=slot;
        a[count].clearValue.color.float32[0]=slot==2?depth:0.f;
        a[count++].clearValue.color.float32[1]=slot==2?depth:0.f;}}
    if(target.depth&&(flags&6)){a[count].aspectMask=(flags&2?VK_IMAGE_ASPECT_DEPTH_BIT:0)|(flags&4?VK_IMAGE_ASPECT_STENCIL_BIT:0);a[count++].clearValue.depthStencil={depth,stencil_value&255};}
    VkClearRect rect{};rect.rect.extent={std::max(1u,target.colour->width>>target.level),std::max(1u,target.colour->height>>target.level)};rect.layerCount=1;
    if(count){
        if(pass_parallel_){auto& packet=recording_workers_->append(frame_,recording_epoch_,active_pass_,active_framebuffer_);
            packet.kind=RecordingWorkers::Command::ClearAttachments;
            auto* clear=new (&packet.clear) RecordingWorkers::Clear{};clear->count=count;clear->rect=rect;
            std::copy(a,a+count,clear->attachments.begin());recording_workers_->ready();
        }else vkCmdClearAttachments(command_,count,a,1,&rect);
    }
}
std::shared_ptr<Buffer> Context::geometry(const void* data,std::size_t size){
#ifdef OR2_PS5_PAYLOAD
    static unsigned uploads=0;const bool trace=++uploads<=4;
    if(trace)std::fprintf(stdout,"[vk-geometry] %u allocate %zu bytes\n",uploads,size);
#endif
    auto result=std::shared_ptr<Buffer>(buffer(size,VK_BUFFER_USAGE_VERTEX_BUFFER_BIT|VK_BUFFER_USAGE_INDEX_BUFFER_BIT));
    std::memcpy(result->mapped,data,size);copy_count(copy_stats().whole,copy_stats().whole_n,size);
#ifdef OR2_PS5_PAYLOAD
    if(trace)std::fprintf(stdout,"[vk-geometry] %u ready\n",uploads);
#endif
    return result;
}
// ---- resources made ahead (prepare_image / prepare_buffer) ----
struct Context::Preparer {
    struct Job { std::uint64_t key{};unsigned w{},h{},levels{},layers{};std::size_t size{};bool image{};const void* fill{}; };
    struct Made { Job job;Texture image;std::shared_ptr<Buffer> buffer;bool filled{}; };
    std::mutex m;std::condition_variable wake,done;
    std::deque<Job> jobs;std::unordered_map<std::uint64_t,Made> made;
    std::vector<std::uint64_t> working;bool stop{};   // R98: the keys being made
    std::vector<std::thread> threads;
    bool busy_on(std::uint64_t key)const{for(const auto k:working)if(k==key)return true;return false;}
    bool queued(std::uint64_t key)const{for(const auto& j:jobs)if(j.key==key)return true;return busy_on(key);}
    static bool same(const Job& a,const Job& b){return a.image==b.image&&a.w==b.w&&a.h==b.h&&a.levels==b.levels&&a.layers==b.layers&&a.size==b.size;}
    ~Preparer(){{std::lock_guard<std::mutex> g(m);stop=true;}wake.notify_all();for(auto& t:threads)if(t.joinable())t.join();}
    // Port (R98 / R99): a quarter of the hardware threads (1 to 3). One a vkAllocateMemory per image, several made the
    // render thread wait for the driver's allocation lock (NVIDIA, 40 to 257 ms frames, R100 / R102); with the
    // sub-allocated memory (MemoryArena) they bind at offsets. OR2_PREPARE_THREADS=N (development: the A/B).
    void start(Context* c){if(threads.empty())for(unsigned k=0,n=OR2_ENV_COUNT("OR2_PREPARE_THREADS")?OR2_ENV_COUNT("OR2_PREPARE_THREADS"):std::clamp(std::thread::hardware_concurrency()/4u,1u,3u);k<n;++k)threads.emplace_back([c]{c->prepare_loop();});}
};
void Context::prepare(std::uint64_t key,unsigned width,unsigned height,unsigned levels,unsigned layers,std::size_t size,bool image){
    Preparer::Job job;job.key=key;job.w=width;job.h=height;job.levels=levels;job.layers=layers;job.size=size;job.image=image;
    if(!preparer_)preparer_=std::make_unique<Preparer>();
    auto& p=*preparer_;
    std::lock_guard<std::mutex> g(p.m);
    p.start(this);   // joined by destroy()
    p.made.erase(job.key);
    for(auto it=p.jobs.begin();it!=p.jobs.end();)it=it->key==job.key?p.jobs.erase(it):std::next(it);
    p.jobs.push_back(job);p.wake.notify_one();
}
void Context::prepare_loop(){
    auto& p=*preparer_;
    for(;;){
        Preparer::Job j;
        {std::unique_lock<std::mutex> g(p.m);
         // the first job whose key no other thread is making (a fill waits for its creation)
         auto next=[&]{for(auto it=p.jobs.begin();it!=p.jobs.end();++it)if(!p.busy_on(it->key))return it;return p.jobs.end();};
         p.wake.wait(g,[&]{return p.stop||next()!=p.jobs.end();});
         if(p.stop)return;
         const auto it=next();j=*it;p.jobs.erase(it);p.working.push_back(j.key);}
        Preparer::Made made{j,{},{}};
        if(j.fill){   // the buffer made ahead at creation, when it is ready
            std::lock_guard<std::mutex> g(p.m);
            const auto it=p.made.find(j.key);
            if(it!=p.made.end()&&Preparer::same(it->second.job,j)&&it->second.buffer){made.buffer=std::move(it->second.buffer);p.made.erase(it);}
        }
        try{   // vkCreate* / vkAllocateMemory are thread-safe on the device; a failure leaves it to the first draw
            if(j.image)made.image=image(j.w,j.h,j.levels,j.layers);
            else if(!made.buffer)made.buffer=std::shared_ptr<Buffer>(buffer(j.size,VK_BUFFER_USAGE_VERTEX_BUFFER_BIT|VK_BUFFER_USAGE_INDEX_BUFFER_BIT));
            if(j.fill&&made.buffer){std::memcpy(made.buffer->mapped,j.fill,j.size);made.filled=true;copy_count(copy_stats().ahead,copy_stats().ahead_n,j.size);}
        }catch(...){OR2_PORT_FAULT();made.image.reset();made.buffer.reset();}   // logged; the first draw makes it
        {std::lock_guard<std::mutex> g(p.m);
         if(made.image||made.buffer)p.made[j.key]=std::move(made);
         p.working.erase(std::find(p.working.begin(),p.working.end(),j.key));}
        p.done.notify_all();p.wake.notify_all();   // a job of this key may wait
    }
}
void Context::prepare_image(std::uint64_t key,unsigned width,unsigned height,unsigned levels,unsigned layers){
    prepare(key,width,height,levels,layers,0,true);
}
void Context::prepare_buffer(std::uint64_t key,std::size_t size){
    if(!size)return;
    prepare(key,0,0,0,0,size,false);
}
void Context::prepare_fill(std::uint64_t key,const void* data,std::size_t size){
    if(!size||!data)return;
    if(!preparer_)preparer_=std::make_unique<Preparer>();
    auto& p=*preparer_;
    std::lock_guard<std::mutex> g(p.m);
    p.start(this);   // joined by destroy()
    // A queued job of this key (its creation's) is replaced; the one being made is kept for the copy.
    for(auto it=p.jobs.begin();it!=p.jobs.end();)it=it->key==key?p.jobs.erase(it):std::next(it);
    Preparer::Job job;job.key=key;job.size=size;job.fill=data;
    p.jobs.push_back(job);p.wake.notify_one();
}
void Context::cancel_fill(std::uint64_t key){
    if(!preparer_)return;
    auto& p=*preparer_;
    std::unique_lock<std::mutex> g(p.m);
    for(auto it=p.jobs.begin();it!=p.jobs.end();)it=it->key==key&&it->fill?p.jobs.erase(it):std::next(it);
    if(p.busy_on(key))p.done.wait(g,[&]{return !p.busy_on(key);});
    if(const auto it=p.made.find(key);it!=p.made.end())it->second.filled=false;   // the buffer stays, its contents will change
}
namespace {
// The worker's resource for `want`: waits while it is queued or being made (taken out of the
// queue and made here would race the worker).
template<class T> T take_prepared(std::unique_ptr<Context::Preparer>& p,const Context::Preparer::Job& want,T Context::Preparer::Made::* field,bool* filled=nullptr){
    if(!p)return {};
    std::unique_lock<std::mutex> g(p->m);
    if(p->queued(want.key))p->done.wait(g,[&]{return !p->queued(want.key);});
    const auto it=p->made.find(want.key);if(it==p->made.end())return {};
    auto made=std::move(it->second);p->made.erase(it);
    if(!Context::Preparer::same(made.job,want))return {};   // the object changed since
    if(filled)*filled=made.filled;
    return std::move(made.*field);
}
}
Texture Context::prepared_image(std::uint64_t key,unsigned width,unsigned height,unsigned levels,unsigned layers){
    Preparer::Job want;want.key=key;want.w=width;want.h=height;want.levels=levels;want.layers=layers;want.image=true;
    return take_prepared(preparer_,want,&Preparer::Made::image);
}
std::shared_ptr<Buffer> Context::prepared_geometry(std::uint64_t key,const void* data,std::size_t size){
    Preparer::Job want;want.key=key;want.size=size;
    bool filled=false;
    auto b=take_prepared(preparer_,want,&Preparer::Made::buffer,&filled);
    if(!b)return geometry(data,size);
    if(!filled){std::memcpy(b->mapped,data,size);copy_count(copy_stats().whole,copy_stats().whole_n,size);}   // else copied ahead from the same bytes (prepare_fill)
    return b;
}
bool Context::prepare_pending(std::uint64_t key){
    if(!preparer_)return false;
    std::lock_guard<std::mutex> g(preparer_->m);
    return preparer_->queued(key);
}
void Context::forget_prepared(std::uint64_t key){
    if(!preparer_)return;
    std::unique_lock<std::mutex> g(preparer_->m);
    for(auto it=preparer_->jobs.begin();it!=preparer_->jobs.end();)it=it->key==key?preparer_->jobs.erase(it):std::next(it);
    if(preparer_->busy_on(key))preparer_->done.wait(g,[&]{return !preparer_->busy_on(key);});
    preparer_->made.erase(key);
}
void Context::retain_buffer(const std::shared_ptr<Buffer>& buffer){
    start();if(buffer->retained_by==this&&buffer->retained_epoch==recording_epoch_)return;
    frames_[frame_].retained_buffers.push_back(buffer);buffer->retained_by=this;buffer->retained_epoch=recording_epoch_;
}
VkDescriptorPool Context::descriptor_pool(){
    auto& f=frames_[frame_];
    if(f.descriptor_count==SetsPerPool){++f.pool_index;f.descriptor_count=0;}
    if(f.pool_index==f.pools.size()){
        const VkDescriptorPoolSize sizes[]{{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,SetsPerPool*5},{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,SetsPerPool*12}};
        VkDescriptorPoolCreateInfo info{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};info.maxSets=SetsPerPool;info.poolSizeCount=2;info.pPoolSizes=sizes;VkDescriptorPool pool{};
        require(vkCreateDescriptorPool(device_,&info,nullptr,&pool),"Create descriptor pool");f.pools.push_back(pool);
    }
    ++f.descriptor_count;return f.pools[f.pool_index];
}
std::array<std::uint32_t,5> Context::uniform_offsets(const std::array<Slice,3>& uniforms,const std::array<Slice,2>& vertex_uniforms){
    std::array<std::uint32_t,5> offsets{};
    for(unsigned i=0;i<5;++i){const auto& slice=i<3?uniforms[i]:vertex_uniforms[i-3];
        if(slice.offset>std::numeric_limits<std::uint32_t>::max())throw std::runtime_error("Vulkan dynamic uniform offset exceeds 32 bits");
        offsets[i]=std::uint32_t(slice.offset);}
    return offsets;
}
VkDescriptorSet Context::descriptors(const std::array<Slice,3>& uniforms,const std::array<Texture,12>& textures,const std::array<VkSampler,12>& samplers,const std::array<Slice,2>& vertex_uniforms){
    std::array<const Texture*,12> borrowed{};for(unsigned i=0;i<12;++i)borrowed[i]=&textures[i];
    return borrowed_descriptors(uniforms,borrowed,samplers,vertex_uniforms);
}
VkDescriptorSet Context::borrowed_descriptors(const std::array<Slice,3>& uniforms,const std::array<const Texture*,12>& textures,const std::array<VkSampler,12>& samplers,const std::array<Slice,2>& vertex_uniforms){
    start();for(const auto* t:textures)if(t&&*t)transition(*t,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    // Immutable sets persist within their fenced frame slot. Image transitions
    // and retention still run before every hit, including sampled targets.
    std::array<std::uint64_t,39> key{};unsigned at=0;
    auto handle=[](auto h){std::uint64_t value=0;static_assert(sizeof(h)<=sizeof(value));std::memcpy(&value,&h,sizeof(h));return value;};
    // Offsets are dynamic: changed matrices/constants do not require another
    // descriptor allocation/update. Buffer identities and ranges still do.
    for(const auto& u:uniforms){key[at++]=handle(u.buffer);key[at++]=0;key[at++]=u.size;}
    for(const auto& u:vertex_uniforms){key[at++]=handle(u.buffer);key[at++]=0;key[at++]=u.size;}
    for(unsigned i=0;i<12;++i){const auto* t=textures[i]?textures[i]->get():nullptr;key[at++]=t?t->descriptor_identity:0;key[at++]=t?handle(samplers[i]):0;}
    if(last_descriptor_set_&&key==last_descriptors_){++descriptor_sets_reused;return last_descriptor_set_;}
    // Real race draws interleave materials (A, B, A) and reuse them next
    // frame. Keys use image identities rather than recyclable driver handles;
    // stale entries retain no image and can never match a newly created one.
    auto& descriptor_sets=frames_[frame_].descriptor_sets;
    if(auto it=descriptor_sets.find(key);it!=descriptor_sets.end()){
        ++descriptor_sets_reused;last_descriptors_=key;return last_descriptor_set_=it->second;
    }
    VkDescriptorSetAllocateInfo info{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};info.descriptorPool=descriptor_pool();info.descriptorSetCount=1;info.pSetLayouts=&descriptor_layout_;
    VkDescriptorSet result{};require(vkAllocateDescriptorSets(device_,&info,&result),"Allocate draw descriptors");++descriptor_sets_allocated;
    VkDescriptorBufferInfo buffers[5]{};VkDescriptorImageInfo images[12]{};VkWriteDescriptorSet writes[17]{};unsigned count=0;
    if(!empty_uniform_.buffer){const float zero[4]{};empty_uniform_=allocate(zero,sizeof zero);}
    // All five dynamic bindings are initialized, including those absent from
    // this shader. Their caller-supplied dynamic offsets remain zero.
    for(unsigned i=0;i<5;++i){const auto& u=i<3?uniforms[i]:vertex_uniforms[i-3];
        buffers[i]=u.buffer?VkDescriptorBufferInfo{u.buffer,0,u.size}:VkDescriptorBufferInfo{empty_uniform_.buffer,empty_uniform_.offset,empty_uniform_.size};
        auto& w=writes[count++];w.sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;w.dstSet=result;w.dstBinding=i<3?i:i+12;w.descriptorCount=1;w.descriptorType=VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;w.pBufferInfo=&buffers[i];}
    for(unsigned i=0;i<12;++i)if(textures[i]&&*textures[i]){images[i]={samplers[i],(*textures[i])->view,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};auto& w=writes[count++];w.sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;w.dstSet=result;w.dstBinding=i+3;w.descriptorCount=1;w.descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;w.pImageInfo=&images[i];}
    vkUpdateDescriptorSets(device_,count,writes,0,nullptr);
    // Bound cache memory even for an unusually large submission. Existing
    // entries remain valid and uncached sets still belong to the same pools.
    if(descriptor_sets.size()<4096)descriptor_sets.emplace(key,result);
    last_descriptors_=key;last_descriptor_set_=result;return result;
}
VkSampler Context::sampler(const std::array<std::uint32_t,14>& state,unsigned levels){
    std::array<std::uint32_t,15> key{};std::copy(state.begin(),state.end(),key.begin());key[14]=levels;
    // D3D9 retains MAXANISOTROPY after a material returns to point/linear
    // filtering. It is active only with an anisotropic MINFILTER, as in the
    // D3D11/D3D12 backends; otherwise even bloom/cube passes inherit 16 taps.
    if(state[SAMP_MINFILTER]!=3u)key[SAMP_MAXANISOTROPY]=1u;
    if(auto it=samplers_.find(key);it!=samplers_.end())return it->second;
    VkSamplerCreateInfo info{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};info.magFilter=state[SAMP_MAGFILTER]==1?VK_FILTER_NEAREST:VK_FILTER_LINEAR;
    info.minFilter=state[SAMP_MINFILTER]==1?VK_FILTER_NEAREST:VK_FILTER_LINEAR;
    info.mipmapMode=state[SAMP_MIPFILTER]==2?VK_SAMPLER_MIPMAP_MODE_LINEAR:VK_SAMPLER_MIPMAP_MODE_NEAREST;
    info.addressModeU=address(state[1]);info.addressModeV=address(state[2]);info.addressModeW=address(state[3]);
    if(!mirror_clamp_&&(state[1]==5||state[2]==5||state[3]==5))throw std::runtime_error("Vulkan device lacks D3D MIRRORONCE sampling");
    // Avoid undefined NaN bias behavior while preserving D3D9's base-mip sampling.
    const float bias=f(state[SAMP_MIPMAPLODBIAS]);
    info.mipLodBias=bias==bias?std::clamp(bias,-properties_.limits.maxSamplerLodBias,properties_.limits.maxSamplerLodBias):0.f;
    info.minLod=float(std::min(state[SAMP_MAXMIPLEVEL],levels-1));info.maxLod=sampler_base_mip(state[SAMP_MIPFILTER],state[SAMP_MIPMAPLODBIAS])?info.minLod:float(levels-1);
    if(features_.samplerAnisotropy&&state[SAMP_MINFILTER]==3u&&state[SAMP_MAXANISOTROPY]>1){info.anisotropyEnable=VK_TRUE;info.maxAnisotropy=std::min(float(state[SAMP_MAXANISOTROPY]),properties_.limits.maxSamplerAnisotropy);}
    info.borderColor=state[SAMP_BORDERCOLOR]==0xffffffff?VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE:state[SAMP_BORDERCOLOR]==0xff000000?VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK:VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
    VkSamplerCustomBorderColorCreateInfoEXT border{VK_STRUCTURE_TYPE_SAMPLER_CUSTOM_BORDER_COLOR_CREATE_INFO_EXT};
    if(state[SAMP_ADDRESSU]==4||state[SAMP_ADDRESSV]==4||state[SAMP_ADDRESSW]==4){const auto c=state[SAMP_BORDERCOLOR];if(c!=0&&c!=0xffffffff&&c!=0xff000000){
        if(!custom_border_)throw std::runtime_error("Vulkan device lacks D3D custom sampler border colours");
        info.borderColor=VK_BORDER_COLOR_FLOAT_CUSTOM_EXT;info.pNext=&border;border.format=VK_FORMAT_R8G8B8A8_UNORM;
        border.customBorderColor.float32[0]=float((c>>16)&255)/255;border.customBorderColor.float32[1]=float((c>>8)&255)/255;
        border.customBorderColor.float32[2]=float(c&255)/255;border.customBorderColor.float32[3]=float(c>>24)/255;
    }}
    VkSampler result{};require(vkCreateSampler(device_,&info,nullptr,&result),"Create sampler");samplers_[key]=result;return result;
}
VkShaderModule Context::linked_shader(unsigned kind,const std::array<std::int32_t,33>& key){
    const auto id=std::make_pair(kind,key);
    if(auto it=linked_shaders_.find(id);it!=linked_shaders_.end())return it->second;
    const auto base_kind=kind==8||kind==9?kind-7:kind;
    const auto& source=base_kind==4?shaders::link_native_fsr_vert_template:base_kind==6?shaders::link_ps11_fsr_frag_template:base_kind==7?shaders::link_ps14_fsr_frag_template:base_kind==3?shaders::link_native_vert_template:base_kind==1?shaders::link_ps11_frag_template:shaders::link_ps14_frag_template;
    // Pixel dispatch checks each entry independently, just like the recovered
    // shader; count is not an early-termination condition in that code.
    auto words=link_shader(source,key.data(),base_kind==3||base_kind==4?32:16);
    if(kind==8||kind==9)words=sample_interpolated_shader(words.data(),words.size());
    VkShaderModuleCreateInfo info{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    info.codeSize=words.size()*sizeof(words[0]);info.pCode=words.data();VkShaderModule module{};
    require(vkCreateShaderModule(device_,&info,nullptr,&module),"Create directly linked shader");
    linked_shaders_[id]=module;return module;
}
VkPipeline Context::pipeline(const PipelineState& requested,bool ahead){
    if constexpr(typed::native_renderer_required){
        if(requested.temporal()||(requested.layout!=1u&&requested.layout!=2u))
            throw std::logic_error("Compatibility pipeline requested by the native Vulkan renderer");
    }
    auto state=requested;
    // D3D keeps the last values of disabled tests/blending. They cannot alter
    // pixels and must not trigger another shader compilation for that draw.
    auto& rkey=state.render;
    if(!state.depth){rkey[RS_ZENABLE]=0;rkey[52]=0;}
    if(!rkey[RS_ZENABLE]){rkey[RS_ZWRITEENABLE]=0;rkey[RS_ZFUNC]=0;}
    if(!rkey[52])for(unsigned i:{53u,54u,55u,56u,58u,59u})rkey[i]=0;
    if(!rkey[52])rkey[185]=0;
    if(!rkey[185])for(unsigned i:{186u,187u,188u,189u})rkey[i]=0;
    if(!rkey[52]||!rkey[185]||rkey[RS_COLORWRITEENABLE]||state.shader||state.temporal())rkey[250]=0;
    if(!rkey[RS_ALPHABLENDENABLE])for(unsigned i:{RS_SRCBLEND,RS_DESTBLEND,RS_BLENDOP,RS_SEPARATEALPHABLENDENABLE})rkey[i]=0;
    if(!rkey[RS_SEPARATEALPHABLENDENABLE])for(unsigned i:{RS_SRCBLENDALPHA,RS_DESTBLENDALPHA,RS_BLENDOPALPHA})rkey[i]=0;
    // Consecutive materials often change only constants/textures. Compare the
    // complete canonical state once before looking up the pipeline cache.
    if(last_pipeline_&&std::memcmp(&state,last_pipeline_state_,sizeof state)==0)return last_pipeline_;
    if(auto it=pipelines_.find(state);it!=pipelines_.end()){
        last_pipeline_state_=&it->first;return last_pipeline_=it->second;
    }
    // R103: created ahead (the warm-up's): taken, created here if not begun, waited for if being created
    std::shared_ptr<PipelineJob> taken;
    {std::unique_lock<std::mutex> g(pso_mutex_);
     if(const auto it=pso_ahead_.find(state);it!=pso_ahead_.end()){
         taken=it->second;
         if(ahead)return VK_NULL_HANDLE;   // queued already
         pso_ahead_.erase(it);
         if(taken->st==0u){pso_jobs_.erase(std::find(pso_jobs_.begin(),pso_jobs_.end(),taken));taken->st=1u;g.unlock();
             PipelineWorkTrace work("vulkan","draw-claim");
             VkPipeline p{};if(vkCreateGraphicsPipelines(device_,pipeline_cache_,1,&taken->info,nullptr,&p)!=VK_SUCCESS)p=VK_NULL_HANDLE;taken->made=p;taken->st=2u;work.finish();}
         else pso_done_.wait(g,[&]{return taken->st==2u;});
     }}
    if(taken&&taken->made){const auto inserted=pipelines_.emplace(state,taken->made).first;last_pipeline_state_=&inserted->first;last_pipeline_=taken->made;cache_dirty_=true;return last_pipeline_;}
    if(ahead&&OR2_ENV_ON("OR2_VK_PSO_INLINE"))ahead=false;
    const auto compile_begin=std::chrono::steady_clock::now();
#ifdef OR2_PS5_PAYLOAD
    static unsigned vertex_pipelines=0;const bool trace=state.layout==3&&++vertex_pipelines<=4;
    if(trace)std::fprintf(stdout,"[vk-pipeline] native %u begin VS=%d,%d,%d,%d PS=%u\n",vertex_pipelines,state.vertex_blobs[0],state.vertex_blobs[1],state.vertex_blobs[2],state.vertex_blobs[3],state.shader);
#endif
    const auto& r=state.render;
    VkPipelineShaderStageCreateInfo stages[2]{};for(auto& stage:stages){stage.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;stage.pName="main";}
    stages[0].stage=VK_SHADER_STAGE_VERTEX_BIT;stages[0].module=shaders_[state.temporal()?(state.layout==3?10:9):state.layout==1?4:state.layout==2?6:state.layout==3?8:0];
    const bool sample_interpolation=!state.temporal()&&state.samples>1&&r[254]==1&&features_.sampleRateShading;
    stages[1].stage=VK_SHADER_STAGE_FRAGMENT_BIT;stages[1].module=shaders_[state.temporal()?11:state.layout==1?5:state.layout==2?(state.shader==3?12:7):1+state.shader];
    if(sample_interpolation&&(state.layout==0||state.layout==3)&&!state.shader)stages[1].module=shaders_[13];
    std::array<VkSpecializationMapEntry,17> entries{};for(unsigned i=0;i<entries.size();++i)entries[i]={i,i*4,4};
    VkSpecializationInfo specialization{unsigned(entries.size()),entries.data(),sizeof(state.blobs),state.blobs.data()};
    if((state.layout==0||state.layout==3)&&state.shader)stages[1].pSpecializationInfo=&specialization;
    const VkSpecializationMapEntry fxaa_entry{0,0,4};
    const VkSpecializationInfo fxaa_specialization{1,&fxaa_entry,4,&state.blobs[0]};
    if(!state.temporal()&&state.layout==2&&state.shader==0)stages[1].pSpecializationInfo=&fxaa_specialization;
    std::array<VkSpecializationMapEntry,33> vertex_entries{};for(unsigned i=0;i<vertex_entries.size();++i)vertex_entries[i]={i,i*4,4};
    VkSpecializationInfo vertex_specialization{unsigned(vertex_entries.size()),vertex_entries.data(),sizeof(state.vertex_blobs),state.vertex_blobs.data()};
    if(state.layout==3)stages[0].pSpecializationInfo=&vertex_specialization;
    bool prepared_vertex=false,prepared_pixel=false;
    bool linked_vertex=false,linked_pixel=false;
    const bool link_only=vulkan::env("VK_LINK_ONLY")!=nullptr;
    if(state.layout==3){auto it=prepared_shaders_.find({state.temporal()?4u:3u,state.vertex_blobs});
        if(!link_only&&it!=prepared_shaders_.end()){
            stages[0].module=it->second;stages[0].pSpecializationInfo=nullptr;prepared_vertex=true;++prepared_shader_uses_;
        }else{
            stages[0].module=linked_shader(state.temporal()?4:3,state.vertex_blobs);
            vertex_entries[0]={32,32*4,4};vertex_specialization.mapEntryCount=1;
            stages[0].pSpecializationInfo=&vertex_specialization;linked_vertex=true;++linked_shader_uses_;
        }
    }
    // The pixel program's fixed-function state (vk_draw_pipeline.inc, render[251..253] = value + 1;
    // 0 = the uniforms): constants 17..19 of the linked module; a prepared module's key holds the slots as they are.
    std::array<std::int32_t,3> fixed_values{int(r[251])-1,int(r[252])-1,int(r[253])-1};
    std::array<VkSpecializationMapEntry,3> fixed_entries{{{17,0,4},{18,4,4},{19,8,4}}};
    VkSpecializationInfo fixed_specialization{3,fixed_entries.data(),sizeof fixed_values,fixed_values.data()};
    if((state.layout==0||state.layout==3)&&state.shader){std::array<std::int32_t,33> key{};std::copy(state.blobs.begin(),state.blobs.end(),key.begin());
        const auto kind=state.temporal()?state.shader+5:sample_interpolation?state.shader+7:state.shader;
        auto prepared_key=key;for(unsigned i=0;i<3;++i)prepared_key[17+i]=int(r[251+i]);
        auto it=prepared_shaders_.find({kind,prepared_key});
        if(!link_only&&it!=prepared_shaders_.end()){
            stages[1].module=it->second;stages[1].pSpecializationInfo=nullptr;prepared_pixel=true;++prepared_shader_uses_;
        }else{
            stages[1].module=linked_shader(kind,key);stages[1].pSpecializationInfo=&fixed_specialization;linked_pixel=true;++linked_shader_uses_;
        }
    }
    // Only a colour-disabled, alpha-test-free winding volume selects this
    // module. Its early tests avoid running the general colour combiner for
    // every depth-failing fragment of a large multisampled shadow volume.
    if(r[250]){stages[1].module=shaders_[14];stages[1].pSpecializationInfo=nullptr;}
    VkVertexInputBindingDescription binding{0,state.layout==1?32u:180u,VK_VERTEX_INPUT_RATE_VERTEX};
    VkVertexInputAttributeDescription attributes[12]{};
    for(unsigned i=0;i<12;++i)attributes[i]={i,0,i==11?VK_FORMAT_R32_SFLOAT:VK_FORMAT_R32G32B32A32_SFLOAT,i*16};
    if(state.layout==1){attributes[0]={0,0,VK_FORMAT_R32G32_SFLOAT,0};attributes[1]={1,0,VK_FORMAT_R32G32B32A32_SFLOAT,8};attributes[2]={2,0,VK_FORMAT_R32G32_SFLOAT,24};}
    VkPipelineVertexInputStateCreateInfo vertex{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    if(state.layout!=2){vertex.vertexBindingDescriptionCount=1;vertex.pVertexBindingDescriptions=&binding;vertex.vertexAttributeDescriptionCount=state.layout==1?3:12;vertex.pVertexAttributeDescriptions=attributes;}
    VkVertexInputBindingDescription native_bindings[10]{};VkVertexInputAttributeDescription native_attributes[32]{};
    if(state.layout==3){
        for(unsigned i=0;i<5;++i)native_bindings[i]={i,state.strides[i],i==4?VK_VERTEX_INPUT_RATE_INSTANCE:VK_VERTEX_INPUT_RATE_VERTEX};
        for(unsigned i=0;i<16;++i){const auto& a=state.attributes[i];native_attributes[i]={i,a[0],VkFormat(a[1]),a[2]};}
        if(state.temporal()){
            for(unsigned i=0;i<5;++i)native_bindings[i+5]={i+5,state.strides[i],i==4?VK_VERTEX_INPUT_RATE_INSTANCE:VK_VERTEX_INPUT_RATE_VERTEX};
            for(unsigned i=0;i<16;++i)native_attributes[i+16]={i+16,state.attributes[i][0]+5,VkFormat(state.attributes[i][1]),state.attributes[i][2]};}
        vertex.vertexBindingDescriptionCount=state.temporal()?10:5;vertex.pVertexBindingDescriptions=native_bindings;vertex.vertexAttributeDescriptionCount=state.temporal()?32:16;vertex.pVertexAttributeDescriptions=native_attributes;
    }
    VkPipelineInputAssemblyStateCreateInfo assembly{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};assembly.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    if(state.layout==3&&state.primitive==5)assembly.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
    VkPipelineViewportStateCreateInfo viewport{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};viewport.viewportCount=viewport.scissorCount=1;
    VkPipelineRasterizationStateCreateInfo raster{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};raster.lineWidth=1;
    raster.frontFace=VK_FRONT_FACE_CLOCKWISE;raster.cullMode=r[RS_CULLMODE]==CULL_NONE?VK_CULL_MODE_NONE:r[RS_CULLMODE]==CULL_CCW?VK_CULL_MODE_BACK_BIT:VK_CULL_MODE_FRONT_BIT;
    raster.polygonMode=r[RS_FILLMODE]==2?VK_POLYGON_MODE_LINE:r[RS_FILLMODE]==1?VK_POLYGON_MODE_POINT:VK_POLYGON_MODE_FILL;
    if(raster.polygonMode!=VK_POLYGON_MODE_FILL&&!features_.fillModeNonSolid)throw std::runtime_error("Vulkan device lacks non-solid rasterization");
    raster.depthBiasEnable=VK_TRUE;
    VkPipelineMultisampleStateCreateInfo multisample{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};multisample.rasterizationSamples=VkSampleCountFlagBits(state.samples);
    // Port: transparency_supersampling (key slot render[254], vk_d3d9 transparency_mode): 1 = the
    // alpha test per sample (per-sample shading).
    if(state.samples>1u&&r[254]==1u&&features_.sampleRateShading){multisample.sampleShadingEnable=VK_TRUE;multisample.minSampleShading=1.0f;}
    VkPipelineDepthStencilStateCreateInfo depth{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};depth.depthTestEnable=r[RS_ZENABLE]!=0;depth.depthWriteEnable=r[RS_ZWRITEENABLE]!=0;depth.depthCompareOp=comparison(r[RS_ZFUNC]);
    depth.stencilTestEnable=r[52]!=0;depth.front={stencil(r[53]),stencil(r[55]),stencil(r[54]),comparison(r[56]),r[58],r[59],0};depth.back=depth.front;
    if(r[185])depth.back={stencil(r[186]),stencil(r[188]),stencil(r[187]),comparison(r[189]),r[58],r[59],0};
    VkPipelineColorBlendAttachmentState colour{};colour.colorWriteMask=r[RS_COLORWRITEENABLE]&15;colour.blendEnable=r[RS_ALPHABLENDENABLE]!=0;
    const bool separate=r[RS_SEPARATEALPHABLENDENABLE]!=0;colour.srcColorBlendFactor=blend(r[RS_SRCBLEND]);colour.dstColorBlendFactor=blend(r[RS_DESTBLEND]);
    colour.srcAlphaBlendFactor=blend(r[separate?RS_SRCBLENDALPHA:RS_SRCBLEND]);colour.dstAlphaBlendFactor=blend(r[separate?RS_DESTBLENDALPHA:RS_DESTBLEND]);
    colour.colorBlendOp=VkBlendOp(std::clamp(r[RS_BLENDOP],1u,5u)-1);colour.alphaBlendOp=VkBlendOp(std::clamp(r[separate?RS_BLENDOPALPHA:RS_BLENDOP],1u,5u)-1);
    VkPipelineColorBlendStateCreateInfo blending{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};VkPipelineColorBlendAttachmentState temporal_blend[4]{colour,{},{},{}};
    // Auxiliary buffers describe the visible colour surface, not whether
    // D3D updates its hardware Z buffer. Opaque cars can draw after a layer
    // depth clear with ZWRITE off; keeping the road metadata warps the car.
    const bool opaque_overwrite=!colour.blendEnable||(r[RS_SRCBLEND]==2&&r[RS_DESTBLEND]==1&&r[RS_BLENDOP]==1);
    const bool alpha_blend=colour.blendEnable&&(r[RS_SRCBLEND]==5||r[RS_SRCBLEND]==2)&&r[RS_DESTBLEND]==6&&r[RS_BLENDOP]==1;
    const bool visible_colour=(r[RS_COLORWRITEENABLE]&7)!=0;
    for(unsigned i=1;i<4;++i)temporal_blend[i].colorWriteMask=i==3?(visible_colour?VK_COLOR_COMPONENT_R_BIT:0):
        (visible_colour&&(r[RS_ZWRITEENABLE]||opaque_overwrite||alpha_blend)?15:0);
    // An alpha material may contain opaque car/foliage pixels while ZWRITE
    // is off. Match its colour coverage: alpha=1 replaces the background's
    // motion/depth/validity; alpha=0 leaves it untouched. Partial coverage
    // stays reactive because no single surface describes the composition.
    for(unsigned i=1;i<4;++i){
        auto& auxiliary=temporal_blend[i];auxiliary.blendEnable=alpha_blend||(i==3&&!opaque_overwrite);
        auxiliary.colorBlendOp=auxiliary.alphaBlendOp=alpha_blend||i!=3?VK_BLEND_OP_ADD:VK_BLEND_OP_MAX;
        auxiliary.srcColorBlendFactor=alpha_blend?VK_BLEND_FACTOR_SRC_ALPHA:VK_BLEND_FACTOR_ONE;
        auxiliary.dstColorBlendFactor=alpha_blend?VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA:VK_BLEND_FACTOR_ONE;
        auxiliary.srcAlphaBlendFactor=VK_BLEND_FACTOR_ONE;auxiliary.dstAlphaBlendFactor=VK_BLEND_FACTOR_ZERO;
    }
    blending.attachmentCount=state.temporal()?4:1;blending.pAttachments=state.temporal()?temporal_blend:&colour;
    const VkDynamicState dynamics[]{VK_DYNAMIC_STATE_VIEWPORT,VK_DYNAMIC_STATE_SCISSOR,VK_DYNAMIC_STATE_DEPTH_BIAS,VK_DYNAMIC_STATE_BLEND_CONSTANTS,VK_DYNAMIC_STATE_STENCIL_REFERENCE};
    VkPipelineDynamicStateCreateInfo dynamic{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};dynamic.dynamicStateCount=std::size(dynamics);dynamic.pDynamicStates=dynamics;
    VkGraphicsPipelineCreateInfo info{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};info.stageCount=2;info.pStages=stages;
    info.pVertexInputState=&vertex;info.pInputAssemblyState=&assembly;info.pViewportState=&viewport;info.pRasterizationState=&raster;info.pMultisampleState=&multisample;
    info.pDepthStencilState=&depth;info.pColorBlendState=&blending;info.pDynamicState=&dynamic;info.layout=pipeline_layout_;info.renderPass=render_pass(state.format,state.samples,state.depth!=0,state.temporal(),state.paired_depth()?VK_FORMAT_R32G32_SFLOAT:VK_FORMAT_R32_SFLOAT);
    if(ahead){   // Immutable creation data belongs to the compilation job.
        auto job=std::make_shared<PipelineJob>();job->state=state;copy_create_info(*job,info);
        std::lock_guard<std::mutex> g(pso_mutex_);
        if(pso_threads_.empty()){
            unsigned available=0,workers=3;
#if defined(OR2_PS5_PAYLOAD) && !defined(OR2_PS4)
            // hardware_concurrency() reports zero in the native runtime.
            // Prefer the application's actual affinity mask. Leave one slot
            // for the startup caller; cap the compiler pool at seven workers.
            cpuset_t mask;CPU_ZERO(&mask);
            if(cpuset_getaffinity(CPU_LEVEL_WHICH,CPU_WHICH_TID,-1,sizeof mask,&mask)==0)
                for(unsigned core=0;core<64;++core)if(CPU_ISSET(core,&mask))++available;
            workers=available?std::clamp(available>1?available-1:1u,1u,7u):6u;
#elif !defined(OR2_PS5_PAYLOAD)
            available=std::thread::hardware_concurrency();
            workers=std::clamp(available?available/2u:2u,1u,3u);
#endif
            // Cold-start A/B: the native entry reads the corresponding file
            // from the resolved user directory. No race-time option is added.
            if(const auto* value=vulkan::env("VK_PSO_WORKERS")){
                char* end=nullptr;const auto requested=std::strtoul(value,&end,10);
                if(end!=value&&!*end&&requested>=1&&requested<=7)workers=unsigned(requested);
            }
            for(unsigned k=0;k<workers;++k)pso_threads_.emplace_back([this]{pso_loop();});
            std::fprintf(stdout,"[vk-cache] pipeline compilation workers=%u (+ caller), available CPUs=%u\n",workers,available);
        }
        pso_ahead_.emplace(state,job);pso_jobs_.push_back(std::move(job));pso_wake_.notify_one();
        return VK_NULL_HANDLE;
    }
    VkPipeline result{};require(vkCreateGraphicsPipelines(device_,pipeline_cache_,1,&info,nullptr,&result),"Create D3D Vulkan pipeline");const auto inserted=pipelines_.emplace(state,result).first;last_pipeline_state_=&inserted->first;last_pipeline_=result;cache_dirty_=true;
    const auto compile_ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-compile_begin).count();
    if(!warming_&&!launch_warm_){
        ++late_pipelines_;
        std::fprintf(stdout,"[vk-pipeline] late #%u: built outside the warm-ups (key=%zu layout=%u VS=%d,%d,%d PS=%u samples=%u) in %.3f ms\n",
            late_pipelines_,pipelines_.size(),state.layout,state.vertex_blobs[0],state.vertex_blobs[1],state.vertex_blobs[2],state.shader,state.samples,compile_ms);
        if(playing_)platform::fault_log("[shaders] a Vulkan pipeline was built during play in %.1f ms (#%u, layout %u, PS %u, samples %u): missing from the shader catalogue",
            compile_ms,late_pipelines_,state.layout,state.shader,state.samples);
    }
    if(compile_ms>=10)std::fprintf(stdout,"[vk-pipeline] compiled key=%zu layout=%u VS=%d,%d,%d PS=%u prepared=%u/%u linked=%u/%u samples=%u in %.3f ms\n",
        pipelines_.size(),state.layout,state.vertex_blobs[0],state.vertex_blobs[1],state.vertex_blobs[2],state.shader,unsigned(prepared_vertex),unsigned(prepared_pixel),unsigned(linked_vertex),unsigned(linked_pixel),state.samples,compile_ms);
#ifdef OR2_PS5_PAYLOAD
    if(trace)std::fprintf(stdout,"[vk-pipeline] native %u ready\n",vertex_pipelines);
#endif
    return result;
}
void Context::copy_create_info(PipelineJob& j,const VkGraphicsPipelineCreateInfo& info){
    j.info=info;
    for(unsigned s=0;s<2&&s<info.stageCount;++s){
        j.stages[s]=info.pStages[s];
        if(const auto* sp=info.pStages[s].pSpecializationInfo){
            j.entries[s].assign(sp->pMapEntries,sp->pMapEntries+sp->mapEntryCount);
            j.data[s].assign(static_cast<const std::uint8_t*>(sp->pData),static_cast<const std::uint8_t*>(sp->pData)+sp->dataSize);
            j.spec[s]=*sp;j.spec[s].pMapEntries=j.entries[s].data();j.spec[s].pData=j.data[s].data();j.stages[s].pSpecializationInfo=&j.spec[s];
        }
    }
    j.info.pStages=j.stages;
    j.vertex=*info.pVertexInputState;
    j.bindings.assign(j.vertex.pVertexBindingDescriptions,j.vertex.pVertexBindingDescriptions+j.vertex.vertexBindingDescriptionCount);
    j.attributes.assign(j.vertex.pVertexAttributeDescriptions,j.vertex.pVertexAttributeDescriptions+j.vertex.vertexAttributeDescriptionCount);
    j.vertex.pVertexBindingDescriptions=j.bindings.data();j.vertex.pVertexAttributeDescriptions=j.attributes.data();j.info.pVertexInputState=&j.vertex;
    j.assembly=*info.pInputAssemblyState;j.info.pInputAssemblyState=&j.assembly;
    j.viewport=*info.pViewportState;j.info.pViewportState=&j.viewport;
    j.raster=*info.pRasterizationState;j.info.pRasterizationState=&j.raster;
    j.multisample=*info.pMultisampleState;j.info.pMultisampleState=&j.multisample;
    j.depth=*info.pDepthStencilState;j.info.pDepthStencilState=&j.depth;
    j.blending=*info.pColorBlendState;j.attachments.assign(j.blending.pAttachments,j.blending.pAttachments+j.blending.attachmentCount);
    j.blending.pAttachments=j.attachments.data();j.info.pColorBlendState=&j.blending;
    j.dynamic=*info.pDynamicState;j.dynamics.assign(j.dynamic.pDynamicStates,j.dynamic.pDynamicStates+j.dynamic.dynamicStateCount);
    j.dynamic.pDynamicStates=j.dynamics.data();j.info.pDynamicState=&j.dynamic;
}
void Context::pso_loop(){
    for(;;){
        std::shared_ptr<PipelineJob> job;
        {std::unique_lock<std::mutex> g(pso_mutex_);pso_wake_.wait(g,[&]{return pso_stop_||!pso_jobs_.empty();});
         if(pso_stop_)return;
         job=std::move(pso_jobs_.front());pso_jobs_.pop_front();job->st=1u;}
        PipelineWorkTrace work("vulkan","worker");
        VkPipeline p{};if(vkCreateGraphicsPipelines(device_,pipeline_cache_,1,&job->info,nullptr,&p)!=VK_SUCCESS)p=VK_NULL_HANDLE;   // failed: its draw creates it (and reports)
        work.finish();
        {std::lock_guard<std::mutex> g(pso_mutex_);job->made=p;job->st=2u;}
        pso_done_.notify_all();
    }
}
void Context::pso_join(){
    {std::lock_guard<std::mutex> g(pso_mutex_);pso_stop_=true;pso_jobs_.clear();}
    pso_wake_.notify_all();
    for(auto& t:pso_threads_)if(t.joinable())t.join();
    pso_threads_.clear();
    for(auto& [_,j]:pso_ahead_)if(j->made)vkDestroyPipeline(device_,j->made,nullptr);   // made, never taken
    pso_ahead_.clear();
}
VkQueryPool Context::effect_timing_queries(unsigned first,unsigned count){
    if(!count||first>=EffectTimingCount||count>EffectTimingCount-first)throw std::out_of_range("GPU effect timing range");
    start();auto& f=frames_[frame_];
    if(f.timestamps)f.effect_timing|=((1u<<count)-1)<<first;
    return f.timestamps;
}
void Context::begin_effect_timing(unsigned effect){
    if(effect>=EffectTimingCount)throw std::out_of_range("GPU effect timing");
    start();flush_recorded_draws();auto& f=frames_[frame_];
    if(f.timestamps)vkCmdWriteTimestamp(command_,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,f.timestamps,2+effect*2);
}
void Context::end_effect_timing(unsigned effect){
    if(effect>=EffectTimingCount)throw std::out_of_range("GPU effect timing");
    flush_recorded_draws();auto& f=frames_[frame_];
    if(f.timestamps){vkCmdWriteTimestamp(command_,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,f.timestamps,3+effect*2);f.effect_timing|=1u<<effect;}
}
void Context::begin_occlusion(){
    start();if(pass_live_&&pass_parallel_)target(active_,false);auto& f=frames_[frame_];
    if(f.queries==QueryCapacity)throw std::runtime_error("Vulkan per-submission draw limit exceeded");
    if(!pass_live_||query_live_)throw std::runtime_error("Invalid Vulkan occlusion begin");
    // Reset only a block that will be used, outside the render pass. Ordinary
    // native draws use no diagnostic queries and do not clear 32768 slots.
    constexpr unsigned ResetBatch=256;
    if(f.queries%ResetBatch==0){const auto current=active_;end_pass();
        vkCmdResetQueryPool(command_,f.occlusion,f.queries,ResetBatch);target(current,false);}
    vkCmdBeginQuery(command_,f.occlusion,f.queries,features_.occlusionQueryPrecise?VK_QUERY_CONTROL_PRECISE_BIT:0);query_live_=true;
}
unsigned Context::end_occlusion(){auto& f=frames_[frame_];vkCmdEndQuery(command_,f.occlusion,f.queries);query_live_=false;return f.queries++;}
void Context::submit(){
    if(!recording_)return;end_pass();auto& f=frames_[frame_];
    if(f.timestamps)vkCmdWriteTimestamp(command_,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,f.timestamps,1);
#ifdef OR2_PS5_PAYLOAD
    static unsigned submissions=0;++submissions;const bool trace=submissions<=4||trace_submission_;trace_submission_=false;
    if(trace)std::fprintf(stdout,"[vk-submit] %u begin acquired=%u queries=%u\n",submissions,unsigned(acquired_live_),f.queries);
#endif
    require(vkEndCommandBuffer(command_),"End commands");require(vkResetFences(device_,1,&f.fence),"Reset frame fence");
    VkSubmitInfo info{VK_STRUCTURE_TYPE_SUBMIT_INFO};info.commandBufferCount=1;info.pCommandBuffers=&command_;
    // Acquired swapchain images are first touched at the colour-output stage.
    VkPipelineStageFlags wait=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    if(acquired_live_){info.waitSemaphoreCount=1;info.pWaitSemaphores=&f.acquired;info.pWaitDstStageMask=&wait;
        info.signalSemaphoreCount=1;info.pSignalSemaphores=&rendered_.at(swap_index_);}
    require(vkQueueSubmit(queue_,1,&info,f.fence),"Submit Vulkan frame");
    f.submitted=true;recording_=false;frame_=(frame_+1)%FramesInFlight;
    if(acquired_live_){VkPresentInfoKHR p{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};p.waitSemaphoreCount=1;p.pWaitSemaphores=&rendered_[swap_index_];p.swapchainCount=1;p.pSwapchains=&swapchain_;p.pImageIndices=&swap_index_;
#ifdef OR2_PS5_PAYLOAD
        if(trace)std::fprintf(stdout,"[vk-present] image=%u layout=%u\n",swap_index_,unsigned(swap_images_[swap_index_]->layout));
#endif
        // The present is queued behind the frame; no CPU wait here. The slot
        // fence (waited before the slot records again) bounds frames in flight.
#ifdef OR2_VK_WINDOW
        const auto presented=vkQueuePresentKHR(queue_,&p);
        if(presented==VK_ERROR_OUT_OF_DATE_KHR||presented==VK_SUBOPTIMAL_KHR)swapchain_stale_=true;
        else require(presented,"Present Vulkan frame");
#else
        require(vkQueuePresentKHR(queue_,&p),"Present Vulkan frame");
#endif
        acquired_live_=false;
#ifdef OR2_PS5_PAYLOAD
        // VideoOut flips do not dismiss the Shell's launch image. EGL does
        // this internally; a native Vulkan title must do it explicitly once
        // a frame has been rendered and queued for display.
        if(!splash_hidden_){const int result=sceSystemServiceHideSplashScreen();
            std::fprintf(stdout,"[vk-display] hide-splash=%08x\n",unsigned(result));
            splash_hidden_=result==0;}
#endif
    }
}
void Context::finish(){
    submit();
    wait_submitted();
}
void Context::wait_submitted(){
    {
#ifdef OR2_PS5_PAYLOAD
        const runtime::ProfileScope wait(runtime::profile_key(runtime::ProfileRenderer,0,runtime::ProfPcFence));
#endif
        for(unsigned k=0;k<FramesInFlight;++k){auto& f=frames_[(frame_+k)%FramesInFlight];
            if(!f.submitted)continue;
            require(vkWaitForFences(device_,1,&f.fence,VK_TRUE,std::numeric_limits<std::uint64_t>::max()),"Wait Vulkan frame");
            retire(f);
        }
    }
}
std::vector<std::uint8_t> Context::readback(const Texture& t,unsigned face,unsigned level){
    if(t->aspect!=VK_IMAGE_ASPECT_COLOR_BIT||t->samples!=VK_SAMPLE_COUNT_1_BIT||face>=t->layers||level>=t->levels)throw std::runtime_error("Invalid colour readback");
    const unsigned pixel_size=t->format==VK_FORMAT_R32G32_SFLOAT||t->format==VK_FORMAT_R32G32_UINT?8:
        t->format==VK_FORMAT_R8_UNORM?1:t->format==VK_FORMAT_R8G8_UNORM?2:4;
    const unsigned w=std::max(1u,t->width>>level),h=std::max(1u,t->height>>level);auto b=buffer(std::size_t(w)*h*pixel_size,VK_BUFFER_USAGE_TRANSFER_DST_BIT);
    transition(t,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);end_pass();VkBufferImageCopy copy{};copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,level,face,1};copy.imageExtent={w,h,1};
    vkCmdCopyImageToBuffer(command_,t->image,t->layout,b->buffer,1,&copy);finish();std::vector<std::uint8_t> result(std::size_t(w)*h*pixel_size);
    std::memcpy(result.data(),b->mapped,result.size());if(t->format==VK_FORMAT_B8G8R8A8_UNORM)for(std::size_t i=0;i<result.size();i+=4)std::swap(result[i],result[i+2]);return result;
}
void Context::copy(const Texture& source,const Texture& destination){
    transition(source,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);transition(destination,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);end_pass();
    VkImageCopy copy{};copy.srcSubresource=copy.dstSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};copy.extent={source->width,source->height,1};
    vkCmdCopyImage(command_,source->image,source->layout,destination->image,destination->layout,1,&copy);
}
void Context::scale(const Texture& source,const Texture& destination,bool linear,bool arcade_glow){
    if(source==destination)return;
    if(source->samples!=VK_SAMPLE_COUNT_1_BIT||destination->samples!=VK_SAMPLE_COUNT_1_BIT)throw std::runtime_error("Scale requires single-sampled images");
    if(arcade_glow){
        const auto uv=platform::ArcadeGlowReduce;const float region[4]{uv.x,uv.y,uv.width,uv.height};
        scale_region(source,destination,region);return;
    }
    transition(source,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);transition(destination,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);end_pass();
    VkImageBlit b{};b.srcSubresource=b.dstSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
    b.srcOffsets[1]={int(source->width),int(source->height),1};b.dstOffsets[1]={int(destination->width),int(destination->height),1};
    vkCmdBlitImage(commands(),source->image,source->layout,destination->image,destination->layout,1,&b,linear?VK_FILTER_LINEAR:VK_FILTER_NEAREST);
}
void Context::scale_region(const Texture& source,const Texture& destination,const float region[4]){
    if(source==destination)return;
    if(source->samples!=VK_SAMPLE_COUNT_1_BIT||destination->samples!=VK_SAMPLE_COUNT_1_BIT)throw std::runtime_error("Scale requires single-sampled images");
    // Reuse the existing textured display pipeline. VkImageBlit rounds
    // source rectangles to whole pixels, which shifts small emitters.
    const float u=region[0],v=region[1],width=region[2],height=region[3];
    const float vertices[3][8]{{-1,1,1,1,1,1,u,v},
        {3,1,1,1,1,1,u+2*width,v},{-1,-3,1,1,1,1,u,v+2*height}};
    std::array<Texture,12> textures{};textures[0]=source;
    std::array<VkSampler,12> samplers{};
    std::array<std::uint32_t,14> sampling{};
    sampling[1]=sampling[2]=sampling[3]=3;sampling[5]=sampling[6]=2;
    samplers[0]=sampler(sampling,1);
    const auto descriptor=descriptors({},textures,samplers);
    const auto vertex=allocate(vertices,sizeof vertices);
    target({destination,{}});
    DrawBindings draw{};
    draw.pipeline=pipeline(arcade_glow_pipeline(destination->format));draw.descriptors=descriptor;
    draw.viewport={0,0,float(destination->width),float(destination->height),0,1};
    draw.scissor={{0,0},{destination->width,destination->height}};
    draw.vertex_count=1;draw.vertices[0]=vertex.buffer;draw.offsets[0]=vertex.offset;
    record_draw(draw,false,3);
}
void Context::resolve(const Texture& source,const Texture& destination){
    transition(source,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);transition(destination,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);end_pass();
    VkImageResolve resolve{};resolve.srcSubresource=resolve.dstSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};resolve.extent={source->width,source->height,1};
    vkCmdResolveImage(command_,source->image,source->layout,destination->image,destination->layout,1,&resolve);
}
void Context::setup_display(unsigned width,unsigned height){
    unsigned count=0;require(vkGetPhysicalDeviceDisplayPropertiesKHR(physical_,&count,nullptr),"Enumerate PS5 displays");
    if(!count)throw std::runtime_error("RADV has no native display");std::vector<VkDisplayPropertiesKHR> displays(count);
    require(vkGetPhysicalDeviceDisplayPropertiesKHR(physical_,&count,displays.data()),"Get PS5 display");const auto display=displays[0].display;
    require(vkGetDisplayModePropertiesKHR(physical_,display,&count,nullptr),"Enumerate PS5 display modes");std::vector<VkDisplayModePropertiesKHR> modes(count);
    require(vkGetDisplayModePropertiesKHR(physical_,display,&count,modes.data()),"Get PS5 display modes");if(!count)throw std::runtime_error("No native display mode");
    // RADV reports 4K first, independently of the attached screen. Use the
    // smallest scanout that fits the compositor and the launch 3D resolution,
    // at the refresh nearest the display rate (Options > Settings FRAME RATE).
    // The 3D render resolution is scaled into it.
    for(const auto& m:modes)std::fprintf(stdout,"[vk-display] mode %ux%u %.3fHz\n",m.parameters.visibleRegion.width,m.parameters.visibleRegion.height,m.parameters.refreshRate/1000.0);
    // The 120 Hz mode whenever VideoOut offers it: FRAME RATE 60 then shows
    // each frame for two vblanks (pace_frames), so the row applies at once.
    const auto mode=select_display_mode(modes,std::max(width,preferred_width),std::max(height,preferred_height),120000u);
    display_width_=mode.parameters.visibleRegion.width;display_height_=mode.parameters.visibleRegion.height;
    std::fprintf(stdout,"[vk-display] compositor=%ux%u scanout=%ux%u refresh=%.3fHz\n",width,height,display_width_,display_height_,mode.parameters.refreshRate/1000.0);
    native_refresh=mode.parameters.refreshRate>=100000u?120u:60u;
    require(vkGetPhysicalDeviceDisplayPlanePropertiesKHR(physical_,&count,nullptr),"Enumerate display planes");std::vector<VkDisplayPlanePropertiesKHR> planes(count);
    require(vkGetPhysicalDeviceDisplayPlanePropertiesKHR(physical_,&count,planes.data()),"Get display planes");bool found=false;unsigned plane_index=0;
    for(unsigned i=0;i<planes.size();++i){unsigned n=0;require(vkGetDisplayPlaneSupportedDisplaysKHR(physical_,i,&n,nullptr),"Get plane displays");std::vector<VkDisplayKHR> supported(n);
        require(vkGetDisplayPlaneSupportedDisplaysKHR(physical_,i,&n,supported.data()),"Read plane displays");if(std::find(supported.begin(),supported.end(),display)!=supported.end()){plane_index=i;found=true;break;}}
    if(!found)throw std::runtime_error("No display plane supports VideoOut");
    VkDisplaySurfaceCreateInfoKHR surface{VK_STRUCTURE_TYPE_DISPLAY_SURFACE_CREATE_INFO_KHR};surface.displayMode=mode.displayMode;surface.planeIndex=plane_index;surface.planeStackIndex=planes[plane_index].currentStackIndex;
    surface.transform=VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;surface.alphaMode=VK_DISPLAY_PLANE_ALPHA_OPAQUE_BIT_KHR;surface.imageExtent={display_width_,display_height_};
    require(vkCreateDisplayPlaneSurfaceKHR(instance_,&surface,nullptr,&surface_),"Create native display surface");VkBool32 supported=0;
    require(vkGetPhysicalDeviceSurfaceSupportKHR(physical_,family_,surface_,&supported),"Check display queue");if(!supported)throw std::runtime_error("Graphics queue cannot present");
    VkSurfaceCapabilitiesKHR caps{};require(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_,surface_,&caps),"Get display capabilities");
    require(vkGetPhysicalDeviceSurfaceFormatsKHR(physical_,surface_,&count,nullptr),"Enumerate display formats");std::vector<VkSurfaceFormatKHR> formats(count);
    require(vkGetPhysicalDeviceSurfaceFormatsKHR(physical_,surface_,&count,formats.data()),"Get display formats");
    auto format=std::find_if(formats.begin(),formats.end(),[](auto f){return f.format==VK_FORMAT_B8G8R8A8_UNORM||f.format==VK_FORMAT_R8G8B8A8_UNORM;});
    if(format==formats.end())throw std::runtime_error("No native RGBA8 swapchain format");
    unsigned images=std::max(3u,caps.minImageCount);if(caps.maxImageCount)images=std::min(images,caps.maxImageCount);
    VkSwapchainCreateInfoKHR swap{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};swap.surface=surface_;swap.minImageCount=images;swap.imageFormat=format->format;swap.imageColorSpace=format->colorSpace;
    swap.imageExtent={display_width_,display_height_};swap.imageArrayLayers=1;swap.imageUsage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;swap.imageSharingMode=VK_SHARING_MODE_EXCLUSIVE;
    swap.preTransform=VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;swap.compositeAlpha=VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;swap.presentMode=VK_PRESENT_MODE_FIFO_KHR;swap.clipped=VK_TRUE;
    require(vkCreateSwapchainKHR(device_,&swap,nullptr,&swapchain_),"Create VideoOut swapchain");require(vkGetSwapchainImagesKHR(device_,swapchain_,&count,nullptr),"Enumerate swapchain images");std::vector<VkImage> handles(count);
    require(vkGetSwapchainImagesKHR(device_,swapchain_,&count,handles.data()),"Get swapchain images");
    for(auto handle:handles){auto image=std::make_shared<Image>();image->device=device_;image->image=handle;image->width=display_width_;image->height=display_height_;image->format=format->format;image->owned=false;swap_images_.push_back(image);}
    VkSemaphoreCreateInfo semaphore{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    rendered_.resize(swap_images_.size());for(auto& s:rendered_)require(vkCreateSemaphore(device_,&semaphore,nullptr,&s),"Create present semaphore");
}
#ifdef OR2_VK_WINDOW
// The window's swapchain at its drawable size: FIFO (vsync), RGBA8. Called
// again when the window changes size; the GPU is idle first, and the frames
// in flight drop their framebuffers (they may hold the old images' views).
void Context::create_swapchain(){
    int w=0,h=0;game_window.drawable_size(w,h);
    VkSurfaceCapabilitiesKHR caps{};require(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_,surface_,&caps),"Get window capabilities");
    VkExtent2D extent=caps.currentExtent;
    if(extent.width==0xffffffffu)extent={unsigned(std::max(w,1)),unsigned(std::max(h,1))};
    swapchain_stale_=false;drawable_w_=w;drawable_h_=h;
    if(!extent.width||!extent.height)return;   // minimized: keep the old swapchain until the window shows again
    if(swapchain_){
        require(vkDeviceWaitIdle(device_),"Wait for the window resize");
        for(unsigned k=0;k<FramesInFlight;++k){auto& f=frames_[k];
            if(k!=frame_||!recording_){retire(f);for(auto framebuffer:f.framebuffers)vkDestroyFramebuffer(device_,framebuffer,nullptr);f.framebuffers.clear();}}
        swap_images_.clear();
        for(auto s:rendered_)vkDestroySemaphore(device_,s,nullptr);rendered_.clear();
    }
    unsigned count=0;
    require(vkGetPhysicalDeviceSurfaceFormatsKHR(physical_,surface_,&count,nullptr),"Enumerate window formats");std::vector<VkSurfaceFormatKHR> formats(count);
    require(vkGetPhysicalDeviceSurfaceFormatsKHR(physical_,surface_,&count,formats.data()),"Get window formats");
    auto format=std::find_if(formats.begin(),formats.end(),[](auto f){return f.format==VK_FORMAT_B8G8R8A8_UNORM||f.format==VK_FORMAT_R8G8B8A8_UNORM;});
    if(format==formats.end())throw std::runtime_error("No RGBA8 swapchain format for the window");
    unsigned images=std::max(3u,caps.minImageCount);if(caps.maxImageCount)images=std::min(images,caps.maxImageCount);
    VkSwapchainCreateInfoKHR swap{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};swap.surface=surface_;swap.minImageCount=images;swap.imageFormat=format->format;swap.imageColorSpace=format->colorSpace;
    swap.imageExtent=extent;swap.imageArrayLayers=1;swap.imageUsage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;swap.imageSharingMode=VK_SHARING_MODE_EXCLUSIVE;
#ifdef OR2_VK_TEST_HOOKS
    if(env("SCREENSHOT_DIR")){
        if(!(caps.supportedUsageFlags&VK_IMAGE_USAGE_TRANSFER_SRC_BIT))throw std::runtime_error("Window surface does not support development screenshot copies");
        swap.imageUsage|=VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    }
#endif
    swap.preTransform=caps.currentTransform;
    swap.compositeAlpha=(caps.supportedCompositeAlpha&VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR)?VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR:VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
    swap.presentMode=VK_PRESENT_MODE_FIFO_KHR;
    if(!window_vsync){   // above the monitor's rate: no vertical sync when the surface offers it
        require(vkGetPhysicalDeviceSurfacePresentModesKHR(physical_,surface_,&count,nullptr),"Enumerate present modes");std::vector<VkPresentModeKHR> modes(count);
        require(vkGetPhysicalDeviceSurfacePresentModesKHR(physical_,surface_,&count,modes.data()),"Get present modes");
        for(auto want:{VK_PRESENT_MODE_IMMEDIATE_KHR,VK_PRESENT_MODE_MAILBOX_KHR})
            if(std::find(modes.begin(),modes.end(),want)!=modes.end()){swap.presentMode=want;break;}
    }
    window_mode_changed=false;
    swap.clipped=VK_TRUE;swap.oldSwapchain=swapchain_;
    VkSwapchainKHR created{};require(vkCreateSwapchainKHR(device_,&swap,nullptr,&created),"Create window swapchain");
    if(swapchain_)vkDestroySwapchainKHR(device_,swapchain_,nullptr);swapchain_=created;
    require(vkGetSwapchainImagesKHR(device_,swapchain_,&count,nullptr),"Enumerate swapchain images");std::vector<VkImage> handles(count);
    require(vkGetSwapchainImagesKHR(device_,swapchain_,&count,handles.data()),"Get swapchain images");
    for(auto handle:handles){auto image=std::make_shared<Image>();image->device=device_;image->image=handle;image->width=extent.width;image->height=extent.height;image->format=format->format;image->owned=false;swap_images_.push_back(image);}
    VkSemaphoreCreateInfo semaphore{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    rendered_.resize(swap_images_.size());for(auto& s:rendered_)require(vkCreateSemaphore(device_,&semaphore,nullptr,&s),"Create present semaphore");
    std::fprintf(stdout,"[vk-window] swapchain %ux%u, %zu images\n",extent.width,extent.height,swap_images_.size());
}
#endif
Texture Context::display_target(){
    if(!native_)return host_display_;
    // Start (or continue) the recording first: it waits for the slot whose
    // acquire semaphore is reused below.
    start();
    if(!acquired_live_){
#ifdef OR2_PS5_PAYLOAD
        static unsigned acquires=0;const bool trace=++acquires<=4;
        if(trace)std::fprintf(stdout,"[vk-acquire] %u begin\n",acquires);
#endif
#ifdef OR2_VK_WINDOW
        int w=0,h=0;game_window.drawable_size(w,h);
        if(swapchain_stale_||window_mode_changed||w!=drawable_w_||h!=drawable_h_)create_swapchain();
        // Minimized: draw off screen, present nothing.
        if(!w||!h||swap_images_.empty())return host_display_;
        for(int attempt=0;;++attempt){
            const auto waited=std::chrono::steady_clock::now();   // FIFO: the vertical sync wait can be here
            const auto result=vkAcquireNextImageKHR(device_,swapchain_,std::numeric_limits<std::uint64_t>::max(),frames_[frame_].acquired,VK_NULL_HANDLE,&swap_index_);
            window_wait_ns+=std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-waited).count());
            if(result==VK_SUCCESS)break;
            if(result==VK_SUBOPTIMAL_KHR){swapchain_stale_=true;break;}
            if(result==VK_ERROR_OUT_OF_DATE_KHR&&attempt==0){create_swapchain();if(swap_images_.empty())return host_display_;continue;}
            require(result,"Acquire window image");
        }
#else
        {
#ifdef OR2_PS5_PAYLOAD
            const runtime::ProfileScope wait(runtime::profile_key(runtime::ProfileRenderer,0,runtime::ProfAcquire));
#endif
            require(vkAcquireNextImageKHR(device_,swapchain_,std::numeric_limits<std::uint64_t>::max(),frames_[frame_].acquired,VK_NULL_HANDLE,&swap_index_),"Acquire VideoOut image");
        }
#endif
        acquired_live_=true;
#ifdef OR2_PS5_PAYLOAD
        if(trace)std::fprintf(stdout,"[vk-acquire] %u image=%u\n",acquires,swap_index_);
#endif
    }
    return swap_images_[swap_index_];
}
void Context::present(){
    copy_stats_frame();
#ifdef OR2_VK_WINDOW
    if(native_&&acquired_live_)transition(swap_images_[swap_index_],VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
    const auto begin=std::chrono::steady_clock::now();
    submit();
    if(native_&&window_limit_fps){
        // The frame limiter: sleep to about 1 ms before the deadline (sleep_until_precise), then yield;
        // at 1000 Hz and above it only yields.
        const auto period=std::chrono::nanoseconds(1000000000ull/window_limit_fps);const auto now=std::chrono::steady_clock::now();
        if(window_next_frame==std::chrono::steady_clock::time_point{}||now>window_next_frame+period)window_next_frame=now;
        window_next_frame+=period;
        const auto coarse=window_next_frame-std::chrono::milliseconds(1);
        if(coarse>now)sleep_until_precise(coarse);
        while(std::chrono::steady_clock::now()<window_next_frame)std::this_thread::yield();
    }
    window_wait_ns+=std::uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-begin).count());
#else
    if(native_)transition(display_target(),VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
    submit();
#endif
    // Checkpoint once per 120 displayed frames, outside command recording.
    // Empty/unchanged caches do no IO. Closing an app also saves new keys.
    if(++cache_frames_==120){cache_frames_=0;save_pipeline_cache();}}
}
