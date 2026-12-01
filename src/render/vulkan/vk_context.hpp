#pragma once
#include "vk_api.hpp"
#include <array>
#include <atomic>
#include <cstdint>
#include <map>
#include <memory>
#include <vector>
#include <string>
#include <unordered_map>
#include <functional>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

namespace outrun::render::vulkan {
// Port (R99): device memory in large blocks, images and host buffers bound at offsets (vk_context.cpp)
struct MemoryArena;
struct ArenaSlot { std::shared_ptr<MemoryArena> arena; void* block{}; VkDeviceSize offset{},size{}; };
void arena_release(ArenaSlot&);
// All recovered vertex equations address c0..c95. The shader compiler checks
// this bound before reducing the current/history uniform arrays.
inline constexpr unsigned NativeVertexConstantCount=96;
struct Image {
    // Descriptor caches outlive a recording but must never alias a recycled
    // VkImageView handle. This identity does not retain the released image.
    inline static std::atomic<std::uint64_t> next_identity{1};
    const std::uint64_t descriptor_identity{next_identity.fetch_add(1,std::memory_order_relaxed)};
    VkDevice device{}; VkImage image{}; VkDeviceMemory memory{}; VkImageView view{};
    unsigned width{}, height{}, levels{1}, layers{1}; VkFormat format{};
    VkSampleCountFlagBits samples{VK_SAMPLE_COUNT_1_BIT};
    VkImageAspectFlags aspect{VK_IMAGE_ASPECT_COLOR_BIT};
    VkImageLayout layout{VK_IMAGE_LAYOUT_UNDEFINED}; bool owned{true},storage{};
    const void* retained_by{};std::uint64_t retained_epoch{};
    std::map<std::pair<unsigned,unsigned>,VkImageView> attachments;
    ArenaSlot slot;   // R99: its memory in an arena block (memory null then)
    ~Image();
    VkImageView attachment(unsigned face=0, unsigned level=0);
};
using Texture = std::shared_ptr<Image>;
struct Buffer {
    VkDevice device{}; VkBuffer buffer{}; VkDeviceMemory memory{}; void* mapped{};
    VkDeviceSize size{}, used{};
    const void* retained_by{};std::uint64_t retained_epoch{};
    ArenaSlot slot;   // R99: its memory in an arena block (memory null, mapped the block's)
    ~Buffer();
};
struct Slice { VkBuffer buffer{}; VkDeviceSize offset{}, size{}; void* mapped{}; };
struct Target { Texture colour, depth; unsigned face{}, level{}; Texture motion,linear_depth,reactive; };
struct DrawBindings {
    VkPipeline pipeline{};VkDescriptorSet descriptors{};
    std::array<std::uint32_t,5> uniforms{};
    VkViewport viewport{};VkRect2D scissor{};
    float depth_bias{},slope_bias{};std::uint32_t stencil{};
    std::array<float,4> blend{};
    unsigned vertex_count{};
    std::array<VkBuffer,10> vertices{};std::array<VkDeviceSize,10> offsets{};
    VkBuffer index{};
};
struct PipelineState {
    // No padding in the key: recovered D3D state, shader sequence and vertex layout.
    std::array<std::uint32_t,256> render{};
    std::array<std::int32_t,17> blobs{};
    std::array<std::int32_t,33> vertex_blobs{};
    std::array<std::array<std::uint32_t,3>,16> attributes{}; // binding, format, offset
    std::array<std::uint32_t,5> strides{};
    unsigned primitive{4};
    unsigned shader{}, layout{}, samples{1}, depth{}; VkFormat format{VK_FORMAT_R8G8B8A8_UNORM};
    bool temporal()const{return render[255]!=0;}
    bool paired_depth()const{return render[255]==2;}
    bool operator<(const PipelineState& b)const;
    bool operator==(const PipelineState& b)const;
};
struct PipelineStateHash {
    std::size_t operator()(const PipelineState&)const noexcept;
};
// Choose a scanout for the compositor: the smallest that fits, then the
// refresh nearest `refresh_mhz` (millihertz).
VkDisplayModePropertiesKHR select_display_mode(const std::vector<VkDisplayModePropertiesKHR>&,unsigned width,unsigned height,unsigned refresh_mhz=60000);
class Context {
public:
    // native_display: present to the screen (PS5 VideoOut, or the SDL window
    // given to set_window, whose swapchain follows its size); otherwise the
    // display is an off-screen image.
    Context(unsigned width, unsigned height, bool native_display);
    // The game window of a desktop port (OR2_VK_WINDOW builds), set before the
    // display opens; without one the display is off screen. The port supplies
    // the window system's instance extensions, the surface, the drawable size
    // in pixels and the monitor's refresh rate (SDL2 on Linux, Win32 on Windows).
    struct Window {
        std::vector<const char*> instance_extensions;
        std::function<VkSurfaceKHR(VkInstance)> create_surface;   // throws on failure
        std::function<void(int& width,int& height)> drawable_size;
        std::function<unsigned()> refresh_hz;
    };
    static void set_window(Window window);
    static bool has_window();
    // The device's per-sample shading (sampleRateShading, enabled when present): transparency_supersampling.
    bool wireframe_supported()const{return features_.fillModeNonSolid!=VK_FALSE;}
    bool sample_shading()const{return features_.sampleRateShading!=VK_FALSE;}
    // BC1..BC3 / BC7 images sampled as the D3D9 device did (texture data uploaded compressed).
    bool compressed_textures()const{return features_.textureCompressionBC!=VK_FALSE;}
    float max_sampler_anisotropy()const{return features_.samplerAnisotropy?properties_.limits.maxSamplerAnisotropy:1.f;}
    float max_sampler_lod_bias()const{return properties_.limits.maxSamplerLodBias;}
    // A larger native scanout than the compositor (the launch 3D resolution),
    // set before the display opens.
    static void prefer_scanout(unsigned width,unsigned height);
    // The native display's refresh in Hz (60 or 120; 120 for the host test
    // display), known once the display is open.
    static unsigned display_refresh();
    // Presents `frames_per_second` (60 or 120) frames a second on a 120 Hz
    // display: each flip shows for one or two vblanks (VideoOut flip rate).
    static void pace_frames(unsigned frames_per_second);
    // Window builds: the time spent waiting in present (vertical sync or the
    // frame limiter) since the last call, in nanoseconds (overlay waiting time).
    static std::uint64_t take_present_wait_ns();
    ~Context();
    Context(const Context&)=delete; Context& operator=(const Context&)=delete;
    Texture image(unsigned width,unsigned height,unsigned levels=1,unsigned layers=1,
                  VkFormat format=VK_FORMAT_R8G8B8A8_UNORM,unsigned samples=1,bool storage=false);
    void upload(const Texture&,unsigned face,unsigned level,const void* rgba,std::size_t size);
    // These common hits need only state checks. Keep the cold recording,
    // retention and barrier work out of every texture binding's call path.
    void transition(const Texture& t,VkImageLayout layout){
        if(t&&(!recording_||t->retained_by!=this||t->retained_epoch!=recording_epoch_||t->layout!=layout))transition_image(t,layout);
    }
    void target(const Target&,bool allow_parallel=true);
    void end_pass();
    void clear(const Target&,unsigned flags,std::uint32_t argb,float depth,unsigned stencil);
    Slice allocate(const void*,std::size_t,VkDeviceSize alignment=16);
    Slice uniform(unsigned slot,const void*,std::size_t);
    Slice uniform_pair(unsigned slot,const void* first,const void* second,std::size_t half_size);
    std::shared_ptr<Buffer> geometry(const void*,std::size_t);
    // Resources made ahead on a worker thread (as the D3D12 device): image and memory creation
    // are driver / kernel calls, so the textures and buffers a course section creates are made
    // when the game creates them, not at their first draw. `key` names one object; prepared_*
    // waits if the worker has not made it yet and returns null (made at once by the caller)
    // when it was never asked or its size changed.
    void prepare_image(std::uint64_t key,unsigned width,unsigned height,unsigned levels,unsigned layers);
    void prepare_buffer(std::uint64_t key,std::size_t size);
    Texture prepared_image(std::uint64_t key,unsigned width,unsigned height,unsigned levels,unsigned layers);
    std::shared_ptr<Buffer> prepared_geometry(std::uint64_t key,const void* data,std::size_t size);
    // A buffer's contents copied ahead too (after its last unlock): `data` must stay unchanged until the
    // copy is taken or cancel_fill / forget_prepared returns.
    void prepare_fill(std::uint64_t key,const void* data,std::size_t size);
    void cancel_fill(std::uint64_t key);
    void forget_prepared(std::uint64_t key);
    bool prepare_pending(std::uint64_t key);   // Port (R98): queued or being made (prepared_* would wait for it)
    void retain(const std::shared_ptr<Buffer>& b){
        if(!recording_||b->retained_by!=this||b->retained_epoch!=recording_epoch_)retain_buffer(b);
    }
    VkDescriptorSet descriptors(const std::array<Slice,3>&,const std::array<Texture,12>&,
                                const std::array<VkSampler,12>&,const std::array<Slice,2>& vertex_uniforms={});
    // Synchronous borrowed owners; normal image transitions/retention
    // run before cache hits. No borrowed reference survives this call.
    VkDescriptorSet borrowed_descriptors(const std::array<Slice,3>&,const std::array<const Texture*,12>&,
                                        const std::array<VkSampler,12>&,const std::array<Slice,2>& vertex_uniforms={});
    static std::array<std::uint32_t,5> uniform_offsets(const std::array<Slice,3>&,const std::array<Slice,2>& vertex_uniforms={});
    std::uint64_t descriptor_sets_allocated{},descriptor_sets_reused{};
    VkSampler sampler(const std::array<std::uint32_t,14>& state,unsigned levels);
    VkPipeline pipeline(const PipelineState& state,bool ahead=false);   // R103 ahead: the warm-up's, created on a pipeline thread (null now)
    std::size_t pipeline_count()const{return pipelines_.size();}
    unsigned warmed_pipelines()const{return warmed_pipelines_;}
    // Pipelines built outside a warm-up (the launch warm and the draw catalogue's replay):
    // each is logged ([vk-pipeline] late), however short; 0 in a race is the "nothing
    // compiles in race" proof. The device marks its catalogue replay with set_warming.
    void set_warming(bool on){warming_=on;}
    void set_playing(bool on){playing_=on;}   // after the device's warm-up: a late pipeline goes to errors.log
    unsigned late_pipelines()const{return late_pipelines_;}
    std::size_t loaded_driver_cache_bytes()const{return loaded_driver_cache_bytes_;}
    std::uint64_t prepared_shader_uses()const{return prepared_shader_uses_;}
    std::uint64_t linked_shader_uses()const{return linked_shader_uses_;}
    VkCommandBuffer commands();
    VkCommandBuffer bind_draw(const DrawBindings&);
    // Immutable packets recorded on workers and executed in exact draw order.
    void record_draw(const DrawBindings&,bool indexed,unsigned count,unsigned first=0,std::int32_t base=0);
    struct RecordingStats {
        unsigned workers{};std::uint64_t draws{},batches{},wait_ns{},caller_draws{},caller_ns{};
        std::array<std::uint64_t,4> worker_draws{},worker_ns{};
    };
    RecordingStats recording_stats()const;
    // Startup override; -1 restores platform defaults/environment.
    static void set_recording_workers(int count);
    // Startup override of the draws per worker batch (8..128); 0 restores the default.
    static void set_recording_batch(unsigned draws);
    std::uint64_t state_commands{},state_commands_saved{};
    std::uint64_t render_passes_started{};   // Includes empty passes: catalogue preparation must emit none.
    void finish();
    void trace_next_submission(){trace_submission_=true;}
    std::vector<std::uint8_t> readback(const Texture&,unsigned face=0,unsigned level=0);
    void resolve(const Texture& source,const Texture& destination);
    void copy(const Texture& source,const Texture& destination);
    void scale(const Texture& source,const Texture& destination,bool linear=true,bool arcade_glow=false);
    // A normalized region (x, y, width, height) of the source sampled bilinearly over the whole destination.
    void scale_region(const Texture& source,const Texture& destination,const float region[4]);
    Texture display_target();
    void present();
    VkPipelineLayout pipeline_layout()const{return pipeline_layout_;}
    VkDevice device()const{return device_;}
    VkInstance instance()const{return instance_;}
    VkPhysicalDevice physical()const{return physical_;}
    // Compute pipelines share the validated, device-specific persistent cache.
    VkPipelineCache compute_pipeline_cache(){cache_dirty_=true;return pipeline_cache_;}
    bool fsr_supported()const;
    bool fsr4_supported()const;
    // NVIDIA DLSS (OR2_VK_DLSS): the instance and device extensions NGX asks for are enabled.
    bool dlss_extensions()const{return dlss_extensions_;}
    unsigned neural_subgroup_size()const{return neural_subgroup_size_;}
    unsigned display_width()const{return display_width_;}
    unsigned display_height()const{return display_height_;}
    unsigned max_samples()const{return max_samples_;}
    bool samples_available(unsigned samples)const{return samples&&!(samples&(samples-1))&&(sample_counts_&samples)!=0;}
    VkFormat depth_format()const{return depth_format_;}
    std::uint64_t gpu_nanoseconds()const{return scene_gpu_ns_?scene_gpu_ns_:gpu_ns_;}
    // Keep the real scene/FSR/FG measurement when a second submission only
    // presents the current image. Compositor-only timings must not replace it.
    void mark_scene_timing(){start();frames_[frame_].scene_timing=true;}
    // Reconstruction, interpolation, and sampled neural passes. Results
    // are read only after the ordinary frame fence retires, never by waiting.
#ifdef OR2_FSR4_VULKAN
    static constexpr unsigned EffectTimingCount=17;
#else
    static constexpr unsigned EffectTimingCount=2;
#endif
    // Reserve a range of intervals recorded by a compute adapter. The caller
    // writes both endpoints of every interval, starting at 2+first*2.
    VkQueryPool effect_timing_queries(unsigned first,unsigned count);
    void begin_effect_timing(unsigned effect);void end_effect_timing(unsigned effect);
    std::uint64_t effect_nanoseconds(unsigned effect)const{return effect_gpu_ns_.at(effect);}
    std::uint64_t samples_passed()const{return samples_passed_;}
    // Occlusion results arrive when the recording that holds them retires
    // (its fence signals), like D3D9 GetData returning S_FALSE meanwhile.
    void begin_occlusion(); unsigned end_occlusion();
    std::uint64_t recording_epoch()const{return recording_epoch_;}
    using RetireListener=std::function<void(std::uint64_t epoch,const std::vector<std::uint64_t>& samples)>;
    unsigned add_retire_listener(RetireListener);
    void remove_retire_listener(unsigned id);
    // Submit the current recording without waiting; finish() also waits for
    // every recording in flight. poll() retires completed ones, never blocks.
    void submit();
    void poll();
    // Waits for the recordings already submitted (the one being recorded stays open).
    void wait_submitted();
    static constexpr unsigned FramesInFlight=2;
    const char* device_name()const{return properties_.deviceName;}
private:
    unsigned memory_type(unsigned bits,VkMemoryPropertyFlags flags);
    std::unique_ptr<Buffer> buffer(VkDeviceSize size,VkBufferUsageFlags usage);
    VkRenderPass render_pass(VkFormat,unsigned samples,bool depth,bool temporal=false,VkFormat temporal_depth=VK_FORMAT_R32_SFLOAT);
    VkDescriptorPool descriptor_pool();
    void start(){if(!recording_)start_recording();}
    void start_recording();void transition_image(const Texture&,VkImageLayout);void retain_buffer(const std::shared_ptr<Buffer>&);
    void setup_display(unsigned width,unsigned height); void create_swapchain(); void destroy();
    void load_pipeline_cache(); void save_pipeline_cache();
    VkShaderModule linked_shader(unsigned,const std::array<std::int32_t,33>&);
    struct RecordingWorkers;std::unique_ptr<RecordingWorkers> recording_workers_;
    void flush_recorded_draws();
    struct CacheWriter;
    std::unique_ptr<CacheWriter> cache_writer_;
public:
    struct Preparer;
private:
    std::unique_ptr<Preparer> preparer_;   // prepare_image / prepare_buffer
    std::shared_ptr<MemoryArena> arena_;   // R99
    void prepare(std::uint64_t key,unsigned width,unsigned height,unsigned levels,unsigned layers,std::size_t size,bool image);void prepare_loop();
    VkPipelineCache pipeline_cache_{};
    // Cache nodes never move on rehash and live until Context destruction.
    // Borrow the canonical key instead of copying it on each material switch.
    const PipelineState* last_pipeline_state_{};VkPipeline last_pipeline_{};
    std::string cache_path_;
    std::vector<PipelineState> cached_states_;
    std::uint64_t shader_hash_{};
    bool cache_dirty_{};
    unsigned cache_frames_{},warmed_pipelines_{},late_pipelines_{};bool warming_{},launch_warm_{},playing_{};std::size_t loaded_driver_cache_bytes_{};
    VkInstance instance_{}; VkPhysicalDevice physical_{}; VkDevice device_{}; VkQueue queue_{};
    VkPhysicalDeviceProperties properties_{}; VkPhysicalDeviceMemoryProperties memory_{};
    VkPhysicalDeviceFeatures features_{}; unsigned family_{},max_samples_{1};VkSampleCountFlags sample_counts_{VK_SAMPLE_COUNT_1_BIT};
    bool mirror_clamp_{},custom_border_{},fsr4_arithmetic_{},dlss_extensions_{};unsigned neural_subgroup_size_{};
    VkFormat depth_format_{VK_FORMAT_D24_UNORM_S8_UINT};
    // One slot per recording in flight: its commands, fence and everything the
    // GPU may still read (uploads, descriptors, framebuffers, retained images).
    struct DescriptorHash {
        std::size_t operator()(const std::array<std::uint64_t,39>& key)const noexcept {
            // Independent lanes shorten the dependency chain for the 39-word
            // descriptor key. Equality still checks every word after a hit.
            constexpr std::uint64_t prime=0x100000001b3ull;
            std::uint64_t a=0xcbf29ce484222325ull,b=0x9e3779b185ebca87ull;
            std::uint64_t c=0xc2b2ae3d27d4eb4full,d=0x165667b19e3779f9ull;
            unsigned i=0;
            for(;i+4<=key.size();i+=4){a=(a^key[i])*prime;b=(b^key[i+1])*prime;c=(c^key[i+2])*prime;d=(d^key[i+3])*prime;}
            for(;i<key.size();++i)a=(a^key[i])*prime;
            auto hash=a^(b<<13|b>>51)^(c<<29|c>>35)^(d<<47|d>>17);
            hash^=hash>>33;hash*=0xff51afd7ed558ccdull;hash^=hash>>33;
            return std::size_t(hash);
        }
    };
    struct Frame {
        VkCommandPool pool{}; VkCommandBuffer command{}; VkFence fence{}; VkSemaphore acquired{};
        bool submitted{},scene_timing{};unsigned effect_timing{}; std::uint64_t epoch{};
        std::vector<Texture> retained; std::vector<VkFramebuffer> framebuffers;
        std::vector<std::unique_ptr<Buffer>> buffers;
        std::vector<std::shared_ptr<Buffer>> retained_buffers;
        std::vector<VkDescriptorPool> pools; unsigned pool_index{},descriptor_count{};
        std::unordered_map<std::array<std::uint64_t,39>,VkDescriptorSet,DescriptorHash> descriptor_sets;

        VkQueryPool occlusion{},timestamps{}; unsigned queries{};
    };
    void retire(Frame&);
    std::array<Frame,FramesInFlight> frames_{}; unsigned frame_{};
    std::uint64_t retired_epoch_{};
    std::vector<std::pair<unsigned,RetireListener>> listeners_; unsigned next_listener_{1};
    VkCommandBuffer command_{};
    bool recording_{},pass_live_{},pass_parallel_{}; Target active_{}; VkRenderPass active_pass_{};VkFramebuffer active_framebuffer_{};
    std::uint64_t recording_epoch_{};
    std::array<Slice,6> last_uniforms_{};
    // CPU copies of the last uniforms: mapped GPU memory can be uncached, so
    // never read it back to detect unchanged constants.
    std::array<std::vector<std::uint8_t>,6> last_uniform_bytes_{};
    Slice empty_uniform_{};
    std::array<std::uint64_t,39> last_descriptors_{};
    VkDescriptorSet last_descriptor_set_{};
    DrawBindings last_bindings_{};bool bindings_valid_{};
    bool trace_submission_{};
    VkDescriptorSetLayout descriptor_layout_{}; VkPipelineLayout pipeline_layout_{};
    std::map<std::array<unsigned,5>,VkRenderPass> passes_;
    std::unordered_map<PipelineState,VkPipeline,PipelineStateHash> pipelines_;
    // R103: the catalogue warm-up's pipelines created on pipeline threads (pipeline(state, true)): each job holds its
    // create info copied whole; pipeline() of that state takes it (made here if not begun, else waited for).
    struct PipelineJob {
        PipelineState state;VkGraphicsPipelineCreateInfo info{};VkPipelineShaderStageCreateInfo stages[2]{};
        VkSpecializationInfo spec[2]{};std::vector<VkSpecializationMapEntry> entries[2];std::vector<std::uint8_t> data[2];
        VkPipelineVertexInputStateCreateInfo vertex{};std::vector<VkVertexInputBindingDescription> bindings;std::vector<VkVertexInputAttributeDescription> attributes;
        VkPipelineInputAssemblyStateCreateInfo assembly{};VkPipelineViewportStateCreateInfo viewport{};VkPipelineRasterizationStateCreateInfo raster{};
        VkPipelineMultisampleStateCreateInfo multisample{};VkPipelineDepthStencilStateCreateInfo depth{};
        VkPipelineColorBlendStateCreateInfo blending{};std::vector<VkPipelineColorBlendAttachmentState> attachments;
        VkPipelineDynamicStateCreateInfo dynamic{};std::vector<VkDynamicState> dynamics;
        unsigned st{};VkPipeline made{};   // 0 queued, 1 being created, 2 done (made null: failed)
    };
    std::mutex pso_mutex_;std::condition_variable pso_wake_,pso_done_;
    std::deque<std::shared_ptr<PipelineJob>> pso_jobs_;std::unordered_map<PipelineState,std::shared_ptr<PipelineJob>,PipelineStateHash> pso_ahead_;
    std::vector<std::thread> pso_threads_;bool pso_stop_{};
    void pso_loop();void pso_join();
    static void copy_create_info(PipelineJob&,const VkGraphicsPipelineCreateInfo&);
    std::map<std::array<std::uint32_t,15>,VkSampler> samplers_;
    std::array<VkShaderModule,15> shaders_{};
    std::map<std::pair<unsigned,std::array<std::int32_t,33>>,VkShaderModule> prepared_shaders_;
    std::map<std::pair<unsigned,std::array<std::int32_t,33>>,VkShaderModule> linked_shaders_;
    std::uint64_t prepared_shader_uses_{};
    std::uint64_t linked_shader_uses_{};
    bool query_live_{};
    std::uint64_t gpu_ns_{},scene_gpu_ns_{},samples_passed_{};std::array<std::uint64_t,EffectTimingCount> effect_gpu_ns_{};
    bool native_{},splash_hidden_{}; VkSurfaceKHR surface_{}; VkSwapchainKHR swapchain_{};
    std::vector<Texture> swap_images_; Texture host_display_;
    // Present waits per swapchain image; acquires use the frame slot's semaphore.
    std::vector<VkSemaphore> rendered_; bool acquired_live_{},present_pending_{}; unsigned swap_index_{};
    // Window builds: recreate the swapchain before the next acquire (resized
    // window, or the surface reported out of date / suboptimal).
    bool swapchain_stale_{}; int drawable_w_{},drawable_h_{};
    unsigned display_width_{},display_height_{};
};
}
