#pragma once
// Vulkan implementation of the typed renderer (render/typed_renderer.hpp) for the PC and PS5 ports: the same records
// and the same native programs as the Switch (tools/generate_switch_typed_shaders.py, compiled to SPIR-V by
// tools/compile_vulkan_typed_shaders.py), on the shared vulkan::Context. No D3D9 state, register array or per-draw
// constant upload: per draw, the instance / transform / colour row / material / texture-coordinate record / palette
// are dynamic offsets into the submission's tables, copied once into the context's frame ring.
//
// It records into the context's command buffer between the compatibility device's own work (Context::commands()
// already makes the device rebind everything after foreign commands). Refusals are explicit (SubmitResult) and come
// before any draw of the refused submission; nothing is replayed through the D3D9 device.
#include "render/typed_renderer.hpp"
#include "render/typed_gpu_abi.hpp"
#include "render/typed_program_diagnostics.hpp"
#include "vk_context.hpp"
#include <array>
#include <atomic>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace outrun::render::vulkan {
namespace typed=render::typed;

// Native vertex input locations, as switch_typed_resources.hpp (TypedVertexLocation).
inline constexpr unsigned TypedLocationCount=18;
struct TypedVertexInput {
    std::vector<VkVertexInputAttributeDescription> attributes;   // locations the layout supplies
    std::array<std::uint32_t,2> strides{};std::uint32_t present{},streams{};
    std::uint64_t hash{};
};
bool typed_vertex_input(const typed::VertexLayout&,TypedVertexInput&,std::string& error);
std::uint32_t typed_program_key(const typed::MaterialDesc&);                       // = the Switch key
std::uint32_t typed_program_variant_key(std::uint32_t base,bool alpha_test,unsigned cube_mask);

class TypedResources final:public typed::Resources {
public:
    struct Mesh { std::array<std::shared_ptr<Buffer>,4> frames;std::uint32_t frame_count{},frame_bytes{};
                  std::shared_ptr<Buffer> indices;std::uint32_t index_count{};TypedVertexInput input; };
    struct TextureRecord { vulkan::Texture image;bool cube{},depth{}; };
    struct Material {
        typed::MaterialDesc desc{};TypedVertexInput input;std::uint32_t program_key{},base_key{};bool alpha_test{};
        std::uint32_t generic_base_key{};   // the generic effect cascade's (render/typed_effect_generic.hpp), 0: none
        typed_gpu::GpuMaterial packed{};
        std::uint8_t cube_mask{};std::uint64_t raster_hash{};
        std::array<std::shared_ptr<const TextureRecord>,4> textures{};std::array<VkSampler,4> samplers{};
    };
    struct Target { std::shared_ptr<const TextureRecord> colour,depth;typed::TargetDesc desc{};bool back_buffer{}; };

    explicit TypedResources(Context&);
    // Runs before this object uses the Vulkan context from a producer thread (create_mesh / texture / target): the
    // owner makes the context's thread idle first (TypedHost: the relay drained), the context being single-threaded.
    void set_context_guard(std::function<void()> guard){context_guard_=std::move(guard);}
    ~TypedResources()override;
    typed::MeshHandle create_mesh(const typed::MeshDesc&)override;
    typed::TextureHandle create_texture(const typed::TextureDesc&)override;
    bool supports_bc_textures()const override{return context_.compressed_textures();}
    bool update_rgba8_texture(typed::TextureHandle,typed::View<std::uint8_t>)override;
    typed::TextureHandle retain_sampled_texture(typed::TextureHandle)override;
    typed::TextureHandle retain_sampled_image(Texture);
    // A typed target over the compatibility device's images (the car reflection cube and its depth surface): shared,
    // so typed passes and the device's draws land in the same image in submission order.
    typed::TargetHandle retain_target(Texture colour,Texture depth);
    typed::MaterialHandle create_material(const typed::MaterialDesc&)override;
    bool material_reads_texture_coordinates(typed::MaterialHandle)const override;
    typed::TargetHandle create_target(const typed::TargetDesc&)override;
    typed::TargetHandle back_buffer()const override{return back_buffer_;}
    typed::TextureHandle target_texture(typed::TargetHandle,typed::TargetAspect)override;
    void release(typed::MeshHandle)override;void release(typed::TextureHandle)override;
    void release(typed::MaterialHandle)override;void release(typed::TargetHandle)override;
    // Occlusion queries: a slot (MaxQueries) and its generation per reuse; TypedFrame issues them.
    static constexpr std::uint32_t MaxQueries=32u;
    typed::QueryHandle create_query()override;
    void release(typed::QueryHandle)override;
    bool query_valid(typed::QueryHandle h)const{std::lock_guard l(mutex_);return h.slot<MaxQueries&&h.generation&&query_generation_[h.slot]==h.generation;}

    std::shared_ptr<const Mesh> mesh(typed::MeshHandle)const;
    std::shared_ptr<const TextureRecord> texture(typed::TextureHandle)const;
    std::shared_ptr<const Material> material(typed::MaterialHandle)const;
    std::shared_ptr<const Target> target(typed::TargetHandle)const;
    std::uint32_t failures()const{std::lock_guard l(mutex_);return failures_;}
private:
    std::function<void()> context_guard_;
    template<class R>struct Table { struct Entry { std::shared_ptr<R> record;std::uint32_t generation{}; };
                                    std::deque<Entry> entries;std::vector<std::uint32_t> free; };
    template<class Tag,class R>typed::Handle<Tag> insert(Table<R>&,std::shared_ptr<R>);
    template<class Tag,class R>std::shared_ptr<const R> find(const Table<R>&,typed::Handle<Tag>)const;
    template<class Tag,class R>void erase(Table<R>&,typed::Handle<Tag>);
    VkSampler sampler(const typed::SamplerDesc&);
    void fail(const std::string&);
    Context& context_;mutable std::mutex mutex_;
    Table<Mesh> meshes_;Table<TextureRecord> textures_;Table<Material> materials_;Table<Target> targets_;
    std::vector<std::pair<std::array<std::uint32_t,6>,VkSampler>> samplers_;
    typed::TargetHandle back_buffer_{};std::uint32_t failures_{};
    std::array<std::uint32_t,MaxQueries> query_generation_{};std::uint32_t query_next_generation_{1u};
};

class TypedFrame final:public typed::Frame {
public:
    struct BackBuffer { Target target;Texture resolve_target;float x{},y{},width{},height{};unsigned pc_width{640u},pc_height{480u};
                        bool ui_rect{},ui_full{}; };   // the 2D layer's placement (PassDesc::ui_layer)
    struct Hooks {
        void* owner{};
        // In order with the compatibility device's work (null: record at once on this thread).
        void (*post)(void* owner,void (*fn)(void*),void* argument){};
        // The frame's back buffer and the PC-screen rectangle (false: no frame being recorded).
        bool (*back_buffer)(void* owner,BackBuffer&){};
    };
    TypedFrame(Context&,TypedResources&,Hooks);
    ~TypedFrame()override;
    typed::SubmitResult begin_pass(const typed::PassDesc&,const typed::PassBlock&)override;
    typed::SubmitResult submit_models(std::shared_ptr<const typed::ModelSubmission>)override;
    typed::SubmitResult submit_sprites(std::shared_ptr<const typed::SpriteSubmission>)override;
    typed::SubmitResult submit_particles(std::shared_ptr<const typed::ParticleSubmission>)override;
    typed::SubmitResult submit_shadows(std::shared_ptr<const typed::ShadowSubmission>)override;
    typed::SubmitResult end_pass()override;
    typed::SubmitResult resolve(const typed::ResolveDesc&)override;
    typed::SubmitResult begin_query(typed::QueryHandle)override;
    typed::SubmitResult end_query()override;
    bool query_result(typed::QueryHandle,std::uint64_t& samples)override;
    void synchronize()override;
    struct Stats {
        std::uint64_t passes{},submissions{},draws{},refused{},dropped{},pipelines{},late_pipelines{},pipeline_searches{},pipeline_reuses{};
#if OR2_GAMEPLAY_DIAGNOSTICS
        std::uint64_t opaque_alpha_draws{};
#endif
    };
    Stats stats()const{return stats_;}
    struct Pass;
private:
    struct Programs;
    static void record_pass(void*);
    void record(Pass&);
    VkPipeline pipeline(const TypedResources::Material&,std::uint32_t program_index,const TypedVertexInput&,VkFormat colour,
                        VkSampleCountFlagBits samples,VkFormat depth,bool mirrored,typed::Topology,bool sample_shading,bool reference);
    VkRenderPass compatible_pass(VkFormat colour,VkSampleCountFlagBits samples,VkFormat depth);
    VkDescriptorSet allocate_set();
    typed::SubmitResult refuse(typed::SubmitStatus,std::uint32_t element=typed::NoIndex);
    template<class Submission>typed::SubmitResult submit_list(std::uint8_t kind,std::shared_ptr<const Submission>);
    Context& context_;TypedResources& resources_;Hooks hooks_;
    std::unique_ptr<Programs> programs_;
    VkDescriptorSetLayout set_layout_{};VkPipelineLayout layout_{};
    std::unordered_map<std::uint64_t,VkPipeline> pipelines_;
    std::unordered_map<std::uint64_t,VkRenderPass> passes_;
    std::unordered_set<std::uint32_t> missing_model_programs_;
    // Descriptor pools of the recording being made, and of the recordings in flight (reset when theirs retires).
    // A query issue of a recording: its pool index, the query slot / generation and the samples per engine pixel.
    struct QueryIssue { std::uint32_t index{},slot{},generation{};double density{1.0}; };
    struct Pools { std::uint64_t epoch{};std::vector<VkDescriptorPool> pools;unsigned used{},sets{};
                   std::vector<std::shared_ptr<const void>> retained;std::vector<QueryIssue> queries; };
    std::deque<Pools> in_flight_;unsigned listener_{};
    std::vector<VkDescriptorPool> spare_pools_;
    Pools& current();
    std::shared_ptr<Buffer> zero_vertices_;vulkan::Texture dummy_2d_,dummy_cube_;VkSampler dummy_sampler_{};
    std::unique_ptr<Pass> open_;
    Stats stats_{};
    typed::ModelProgramCensus model_programs_;
    // Occlusion queries: a VkQueryPool of QueryPoolSize indices handed to issues and freed when their recording
    // retires (its result read then, no wait); the newest answer per slot.
    static constexpr std::uint32_t QueryPoolSize=256u;
    VkQueryPool query_pool_{};std::vector<std::uint32_t> free_query_indices_;
    std::array<std::atomic<std::uint64_t>,TypedResources::MaxQueries> query_samples_{};
    std::array<std::atomic<std::uint32_t>,TypedResources::MaxQueries> query_answered_{};
    typed::QueryHandle open_query_{};
};
}
