#pragma once
// The process' Direct3D 12 device, queue, swap chain and per-frame resources,
// shared by D3D12Display (the composed frame) and D3D12D3D9Device (the game's
// D3D9 calls). One command list is open at any time and records both; present
// submits it with the frame. Frames in flight keep their upload memory,
// descriptor tables and released resources until their fence passes.
// The window is the platform's (the D3D11 window hooks: a Win32 window or a
// UWP CoreWindow, its size, the event pump and the refresh rate).
#include "render/d3d11/d3d11_display.hpp"
#include "d3d12_shader_id.hpp"   // bytecode_id: the pipeline keys' shader names
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include <array>
#include <cstring>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <atomic>
#include <set>
namespace outrun::render::d3d12 {
using Microsoft::WRL::ComPtr;
// Development switches: OR2_D3D12_<name>, then the ports' OR2_WINDOWS_ / OR2_XBOX_<name>.
const char* env(const char* name);
void check(HRESULT hr,const char* what);
// HLSL to DXBC shader model 5.0 (the generated D3D11 shaders compile unchanged).
ComPtr<ID3DBlob> compile(const std::string& source,const char* entry,const char* target);
// True when the default adapter creates a feature level 11.0 Direct3D 12 device.
bool available();
// A non shader-visible descriptor heap with a free list (texture SRVs, RTVs, DSVs).
class DescriptorPool {
public:
    void create(ID3D12Device*,D3D12_DESCRIPTOR_HEAP_TYPE,unsigned capacity);
    unsigned allocate();
    void free(unsigned slot){free_.push_back(slot);}
    D3D12_CPU_DESCRIPTOR_HANDLE handle(unsigned slot)const{return {start_.ptr+std::size_t(slot)*increment_};}
private:
    ComPtr<ID3D12DescriptorHeap> heap_;D3D12_CPU_DESCRIPTOR_HANDLE start_{};unsigned increment_{},capacity_{},next_{};
    std::vector<unsigned> free_;
};
// A texture or buffer with the state of each subresource (level + face * levels);
// its descriptor slots go back to their pools when the GPU no longer uses it.
struct Image {
    ComPtr<ID3D12Resource> resource;
    std::vector<D3D12_RESOURCE_STATES> states;
    unsigned width{},height{},levels{1},layers{1};bool cube{};
    unsigned srv{~0u};   // slot in the SRV pool, ~0u without one
    Image()=default;Image(const Image&)=delete;Image& operator=(const Image&)=delete;
    ~Image();
    D3D12_CPU_DESCRIPTOR_HANDLE srv_handle()const;
};
// One descriptor of an RTV / DSV pool, returned with the frame.
struct View {
    DescriptorPool* pool{};unsigned slot{~0u};
    View()=default;View(const View&)=delete;View& operator=(const View&)=delete;
    ~View();
    D3D12_CPU_DESCRIPTOR_HANDLE handle()const{return pool->handle(slot);}
};
// Root signature: root CBVs (vertex and pixel b0..b3), 12 SRVs t0..t11 and 6 samplers s0..s5.
enum Root : unsigned {VsC0,VsC1,VsC2,VsC3,PsC0,PsC1,PsC2,PsC3,RootViews,RootSamplers};
class Graphics {
public:
    static Graphics& get();
    ID3D12Device* device()const{return device_.Get();}
    ID3D12GraphicsCommandList* list()const{return list_.Get();}
    ID3D12CommandQueue* queue()const{return queue_.Get();}
    ID3D12RootSignature* root()const{return root_.Get();}
    // Bumped when the open list is submitted (present, flush_wait): recorded state is gone.
    unsigned generation()const{return generation_;}
    // Per-frame upload memory (persistently mapped).
    struct Upload {std::uint8_t* cpu;D3D12_GPU_VIRTUAL_ADDRESS gpu;ID3D12Resource* resource;std::uint64_t offset;};
    Upload upload(std::size_t bytes,std::size_t align=256);
    D3D12_GPU_VIRTUAL_ADDRESS constants(const void* data,std::size_t bytes,std::size_t reserve=0);
    D3D12_GPU_VIRTUAL_ADDRESS zero_constants()const{return zero_->resource->GetGPUVirtualAddress();}   // 4 KiB of zeros
    // Shader-visible tables for this frame: 12 SRVs (missing ones are the dummy 2D / cube
    // images: t0..t5 2D, t6..t11 cube), and 6 samplers (cached by contents).
    D3D12_GPU_DESCRIPTOR_HANDLE views(const D3D12_CPU_DESCRIPTOR_HANDLE* srvs,unsigned count);
    D3D12_GPU_DESCRIPTOR_HANDLE samplers(const std::array<D3D12_SAMPLER_DESC,6>& descs);
    D3D12_GPU_DESCRIPTOR_HANDLE sampler_linear()const{return fixed_sampler(0);}
    D3D12_GPU_DESCRIPTOR_HANDLE sampler_point()const{return fixed_sampler(1);}
    D3D12_CPU_DESCRIPTOR_HANDLE dummy_srv(bool cube)const{return srv_pool.handle(cube?dummy_cube_->srv:dummy_2d_->srv);}
    DescriptorPool srv_pool,rtv_pool,dsv_pool;
    // Images: a committed texture / buffer in the default heap, its uploads and state changes.
    std::unique_ptr<Image> texture(const D3D12_RESOURCE_DESC& desc,D3D12_RESOURCE_STATES initial,const D3D12_CLEAR_VALUE* clear=nullptr,bool srv=true,bool cube=false,
                                   ComPtr<ID3D12Resource> made=nullptr);
    std::unique_ptr<Image> buffer(const void* data,std::size_t bytes,D3D12_RESOURCE_STATES state,ComPtr<ID3D12Resource> made=nullptr);
    // Resources made ahead on a worker thread: CreateCommittedResource is a kernel call
    // (about a millisecond each), so the textures and buffers a course section creates are
    // made when the game creates them, not at their first draw. `key` names one object;
    // prepared() waits for its resource if the worker has not made it yet, and returns
    // null (made at once by the caller) when it was never asked or did not match.
    void prepare(std::uint64_t key,const D3D12_RESOURCE_DESC& desc,D3D12_RESOURCE_STATES initial);
    ComPtr<ID3D12Resource> prepared(std::uint64_t key,const D3D12_RESOURCE_DESC& desc);
    void forget_prepared(std::uint64_t key);
    bool prepare_pending(std::uint64_t key);   // Port (R98): queued or being made (prepared() would make it or wait)
    static D3D12_RESOURCE_DESC buffer_resource_desc(std::size_t bytes);
    void upload_texture(Image& image,unsigned subresource,const void* rgba,std::size_t row_bytes,unsigned width,unsigned height);
    // One subresource of a block-compressed image from its packed block rows (the file's BC levels).
    void upload_blocks(Image& image,unsigned subresource,const void* blocks,std::size_t row_bytes);
    // ~0u: every subresource.
    void transition(Image& image,unsigned subresource,D3D12_RESOURCE_STATES state);
    void retire(ComPtr<ID3D12Resource> resource);
    void retire(DescriptorPool& pool,unsigned slot);
    ID3D12PipelineState* pipeline(const std::string& key,const D3D12_GRAPHICS_PIPELINE_STATE_DESC& desc);
    // Port (R103): the catalogue warm-up's pipelines made on pipeline threads: pipeline_ahead queues one (its
    // description copied; nothing if that key is made or queued already), pipeline() of that key takes it, makes it
    // at once if no thread has begun it, or waits for the thread making it. pipelines_ahead(): on (not
    // OR2_D3D12_PSO_INLINE); pipelines_ahead_wait: every one queued made (before the library is serialized).
    void pipeline_ahead(const std::string& key,const D3D12_GRAPHICS_PIPELINE_STATE_DESC& desc);
    static bool pipelines_ahead();
    void pipelines_ahead_wait();
    // The pipeline library on disk (d3d12-pipelines.cache beside OR2_HLSL_CACHE): pipelines
    // built once are loaded by the driver at the next launch instead of compiled at their
    // first draw. Written when new ones were added, at release_output and at exit (a write
    // during a race took 390 ms).
    void save_pipelines();
    // The swap chain: its current image (RENDER_TARGET after begin_output), size and present.
    void follow_window();
    // Gives the window back (a live switch to another graphics API); the next follow_window
    // creates a new swap chain.
    void release_output();
    void begin_output();
    D3D12_CPU_DESCRIPTOR_HANDLE output_rtv()const;
    unsigned output_width()const{return width_;}unsigned output_height()const{return height_;}
    bool present(unsigned interval,bool tearing,std::string& error);
    bool tearing()const{return tearing_;}
    // The flip model's vertical sync wait (frame-latency object): a buffer for the next frame.
    void wait_for_buffer(){if(latency_)WaitForSingleObjectEx(latency_,1000,TRUE);}
    // Submits the open list, waits for the GPU and opens a new one (memory pressure, resize).
    void flush_wait();
    // After a library recorded on the list (an upscaler): the heaps and root
    // signature again; recorded draw state is gone (generation).
    void restore_state(){
        ID3D12DescriptorHeap* heaps[2]{view_heap_.Get(),sampler_heap_.Get()};
        list_->SetDescriptorHeaps(2,heaps);list_->SetGraphicsRootSignature(root_.Get());++generation_;
    }
    ID3D12DescriptorHeap* view_heap()const{return view_heap_.Get();}
    // The game frame's GPU time and occlusion count (timestamp / occlusion queries,
    // read when the frame's fence has passed, never waited for).
    void begin_gpu_frame();void end_gpu_frame();
    std::uint64_t gpu_nanoseconds()const{return gpu_ns_;}
    std::uint64_t take_pixels(){const auto v=pixels_;pixels_=0;return v;}
    // The game's occlusion queries (IDirect3DQuery9: the sun's visibility, 40CBC0): Begin / End on
    // the list, a slot of the frame's range (the frame's statistic query is ended first: D3D12
    // nests no occlusion queries), resolved at each submit, read once that frame's fence passed.
    struct GameQuery {unsigned slot{~0u};std::uint64_t serial{};};
    GameQuery game_query_begin();
    void game_query_end(const GameQuery&);
    enum class QueryRead {Pending,Ready,Lost};   // Lost: its frame slot was reused
    QueryRead game_query_read(const GameQuery&,std::uint64_t& samples);
    const char* adapter_name()const{return adapter_.c_str();}
private:
    Graphics();
    static constexpr unsigned Frames=3,ViewsPerFrame=200000,ChunkBytes=16u<<20,SamplerSets=300;
    struct Chunk {ComPtr<ID3D12Resource> resource;std::uint8_t* cpu{};std::size_t size{},used{};};
    struct Frame {
        ComPtr<ID3D12CommandAllocator> allocator;std::uint64_t fence{};
        std::vector<std::unique_ptr<Chunk>> chunks;
        std::vector<ComPtr<ID3D12Resource>> garbage;
        std::vector<std::pair<DescriptorPool*,unsigned>> freed;
        bool queries{},occlusion{};
        std::uint64_t serial{},fence_serial{};unsigned game_used{};   // game queries of this frame (game_query_begin)
    };
    void open_list();void submit();void wait(std::uint64_t value);void recycle(Frame&);
    void read_queries(unsigned slot);
    D3D12_GPU_DESCRIPTOR_HANDLE fixed_sampler(unsigned set)const;
    void create_swap_chain();void output_views();
    ComPtr<IDXGIFactory4> factory_;ComPtr<ID3D12Device> device_;ComPtr<ID3D12CommandQueue> queue_;
    ComPtr<ID3D12GraphicsCommandList> list_;ComPtr<ID3D12Fence> fence_;HANDLE event_{};std::uint64_t fence_value_{};
    ComPtr<ID3D12RootSignature> root_;
    std::array<Frame,Frames> frames_{};unsigned frame_{};unsigned generation_{};
    std::vector<std::unique_ptr<Chunk>> spare_chunks_;
    ComPtr<ID3D12DescriptorHeap> view_heap_,sampler_heap_;unsigned view_increment_{},sampler_increment_{},view_used_{};
    // Contents -> set index (6 descriptors each; 0 and 1 are linear / point clamp): the descriptions as
    // a fixed-size key (no string made per lookup), hashed by 64-bit words.
    struct SamplerKey {
        std::array<D3D12_SAMPLER_DESC,6> descs;
        bool operator==(const SamplerKey& o)const{return std::memcmp(descs.data(),o.descs.data(),sizeof descs)==0;}
    };
    struct SamplerKeyHash {
        std::size_t operator()(const SamplerKey& k)const{
            static_assert(sizeof k.descs%8==0,"sampler key words");
            std::uint64_t h=0xcbf29ce484222325ull,w;const auto* p=reinterpret_cast<const unsigned char*>(k.descs.data());
            for(std::size_t i=0;i<sizeof k.descs;i+=8){std::memcpy(&w,p+i,8);h=(h^w)*0x100000001b3ull;h^=h>>29;}
            return std::size_t(h);
        }
    };
    std::unordered_map<SamplerKey,unsigned,SamplerKeyHash> sampler_sets_;
    std::array<D3D12_SAMPLER_DESC,6> last_samplers_{};unsigned last_sampler_set_{};   // the last set looked up (0: none since the cache was cleared)
    // Pipelines by key (the description's bytes): hashed by 64-bit words (a std::map compared the long
    // keys' common prefixes about 11 times per lookup).
    struct KeyHash {
        std::size_t operator()(const std::string& k)const{
            std::uint64_t h=0xcbf29ce484222325ull,w;std::size_t i=0;
            for(;i+8<=k.size();i+=8){std::memcpy(&w,k.data()+i,8);h=(h^w)*0x100000001b3ull;h^=h>>29;}
            for(;i<k.size();++i)h=(h^static_cast<unsigned char>(k[i]))*0x100000001b3ull;
            return std::size_t(h^(h>>32));
        }
    };
    std::unordered_map<std::string,ComPtr<ID3D12PipelineState>,KeyHash> pipelines_;
    ComPtr<ID3D12PipelineLibrary> library_;std::vector<std::uint8_t> library_blob_;std::string library_path_;
    std::atomic<bool> library_dirty_{};
    // R103: a description's pipeline from the library, else compiled (and stored); loaded: found in the library.
    // Any thread: one thread at a time per library name.
    ComPtr<ID3D12PipelineState> make_pipeline(const D3D12_GRAPHICS_PIPELINE_STATE_DESC& desc,bool& loaded);
    std::mutex names_mutex_;std::condition_variable names_free_;std::set<std::wstring> names_in_use_;
    struct PipelineJob {   // a description copied whole (its shaders, input layout, root signature kept)
        std::string key;D3D12_GRAPHICS_PIPELINE_STATE_DESC desc{};std::vector<std::uint8_t> vs,ps;
        std::vector<D3D12_INPUT_ELEMENT_DESC> elements;std::vector<std::string> names;ComPtr<ID3D12RootSignature> root;
        unsigned state{};ComPtr<ID3D12PipelineState> made;   // 0 queued, 1 being made, 2 done (made null: failed)
    };
    std::mutex pso_mutex_;std::condition_variable pso_wake_,pso_done_;
    std::deque<std::shared_ptr<PipelineJob>> pso_jobs_;
    std::unordered_map<std::string,std::shared_ptr<PipelineJob>,KeyHash> pso_ahead_;   // queued or made, not taken yet
    std::vector<std::thread> pso_threads_;unsigned pso_making_{};
    void pso_loop();
public:
    // The device marks its shader catalogue replay (pc_soft_d3d9.hpp): pipelines built then are warm-ups.
    void set_warming(bool on){warming_=on;}
    bool warming()const{return warming_;}
    void set_playing(bool on){playing_=on;}   // after the warm-up: a late pipeline goes to errors.log
    unsigned late_pipelines()const{return late_pipelines_;}
private:
    bool warming_{},playing_{};unsigned late_pipelines_{};
    void open_pipelines();
    struct PrepareJob {std::uint64_t key;D3D12_RESOURCE_DESC desc;D3D12_RESOURCE_STATES initial;};
    struct Made {D3D12_RESOURCE_DESC desc;ComPtr<ID3D12Resource> resource;};
    std::mutex prepare_mutex_;std::condition_variable prepare_wake_,prepare_done_;
    std::deque<PrepareJob> prepare_jobs_;std::unordered_map<std::uint64_t,Made> made_;
    std::vector<std::uint64_t> preparing_;std::vector<std::thread> prepare_threads_;   // R98: the keys being made, its threads
    bool preparing(std::uint64_t key)const{for(const auto k:preparing_)if(k==key)return true;return false;}
    void prepare_loop();
    std::unique_ptr<Image> dummy_2d_,dummy_cube_,zero_;
    ComPtr<IDXGISwapChain3> swap_chain_;
    std::array<std::unique_ptr<Image>,3> outputs_;std::array<std::unique_ptr<View>,3> output_rtvs_;
    unsigned width_{},height_{},buffers_{3};UINT swap_flags_{};bool tearing_{};HANDLE latency_{};
    ComPtr<ID3D12QueryHeap> timestamps_,occlusion_;ComPtr<ID3D12Resource> query_readback_;const std::uint64_t* query_data_{};
    std::uint64_t timestamp_frequency_{},gpu_ns_{},pixels_{};bool occlusion_open_{};
    static constexpr unsigned GameQueries=8;   // per frame
    ComPtr<ID3D12QueryHeap> game_heap_;ComPtr<ID3D12Resource> game_readback_;const std::uint64_t* game_data_{};
    bool game_open_{};unsigned game_slot_{};std::uint64_t frame_serial_{1};
    std::string adapter_;
    void screenshot();
};
// FRAME RATE (enhancements/frame_rate), as the D3D11 display: present interval
// when the output's rate is a multiple, else no vertical sync and a timer.
unsigned output_refresh();
void pace_frames(unsigned fps);
std::uint64_t take_present_wait_ns();
// Submits the frame and presents it at that pace, then pumps the window's events.
bool present_paced(std::string& error);
}
