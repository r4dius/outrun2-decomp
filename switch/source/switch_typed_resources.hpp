#pragma once
// Switch implementation of the typed renderer resources (render/typed_renderer.hpp): meshes, textures, materials and
// targets created from game data at load time, in deko3d memory owned here. No D3D9 object, Lock, register array or
// render-state word is involved: this is the resource side of the renderer that replaces the D3D9 compatibility route.
//
// Lifetime: every record is reference counted. The table holds one reference until release(); a frame that recorded a
// draw holds one until that frame's GPU fence passed (SwitchTypedResources::Retained), so releasing a handle while a
// submission that uses it is still queued or in flight is safe. The last reference returns the memory to the pools.
//
// Threads: create/release from any thread (bank loads), under one mutex. Texture contents reach the GPU through copies
// recorded by the render thread (record_uploads), which also owns the queue: this class never submits.
#include "render/typed_renderer.hpp"
#include "platform/gpu_free_ranges.hpp"
#include "switch_typed_abi.hpp"
#include <array>
#include <atomic>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <functional>
#include <string>
#include <vector>
#ifdef __SWITCH__
#include <deko3d.h>

namespace outrun::switch_runtime {
namespace typed=render::typed;

// Shader input locations of the native programs (shared with tools/generate_switch_typed_shaders.py). Index 1 of
// POSITION/NORMAL and TEXCOORD 4..7 belong to the paired stream-1 record (next animation frame or morph target).
enum TypedVertexLocation:std::uint8_t {
    LocPosition=0,LocNormal=1,LocColour0=2,LocColour1=3,LocTexCoord0=4,LocTexCoord1=5,LocTexCoord2=6,LocTexCoord3=7,
    LocBlendWeights=8,LocBlendIndices=9,LocTangent=10,LocPointSize=11,LocPosition1=12,LocNormal1=13,
    LocTexCoord4=14,LocTexCoord5=15,LocTexCoord6=16,LocTexCoord7=17,LocCount=18
};
// The precompiled vertex input of a layout: one attribute per location (absent ones fixed to zero) and the strides.
struct TypedVertexInput {
    std::array<DkVtxAttribState,LocCount> attributes{};std::array<DkVtxBufferState,4> buffers{};
    std::uint32_t present{};std::uint8_t streams{};
};
bool typed_vertex_input(const typed::VertexLayout&,TypedVertexInput&,std::string& error);
// The native program key of a material (see switch_typed_resources.cpp; tools/generate_switch_typed_shaders.py).
std::uint32_t typed_program_key(const typed::MaterialDesc&);
std::uint32_t typed_program_variant_key(std::uint32_t base,bool alpha_test,unsigned cube_mask);

class SwitchTypedPrograms;
class SwitchTypedResources final:public typed::Resources {
public:
    static constexpr std::uint32_t MaterialStride=
        (sizeof(typed_abi::GpuMaterial)+DK_UNIFORM_BUF_ALIGNMENT-1u)&~(DK_UNIFORM_BUF_ALIGNMENT-1u);
    struct Span { std::uint32_t block{~0u},offset{},size{};DkGpuAddr gpu{};std::uint8_t* cpu{}; };
    struct Mesh {
        std::array<Span,4> frames{};std::uint32_t frame_count{},frame_bytes{};
        Span indices{};std::uint32_t index_count{};
        TypedVertexInput input{};typed::VertexLayout layout{};
        std::uint32_t input_state_id{};
    };
    struct Texture {
        DkImage image{};Span memory{};std::uint32_t descriptor{~0u};
        typed::TextureFormat format{};std::uint32_t width{},height{},levels{},faces{1u};bool render{},depth{},cube{};
        std::atomic<bool> uploaded{false};
    };
    struct Material {
        typed::MaterialDesc desc{};TypedVertexInput input{};
        typed_abi::GpuMaterial packed{};
        Span uniform{};
        DkRasterizerState raster{};DkColorState colour{};DkColorWriteState write{};DkBlendState blend{};
        DkDepthStencilState depth{};float alpha_reference{},depth_bias{};
        std::uint8_t stencil_read{},stencil_write{},stencil_reference{};
        std::array<std::uint32_t,4> samplers{};               // sampler descriptor indices
        std::array<std::shared_ptr<const Texture>,4> textures{};
        std::uint32_t program_key{};                           // the program with the material's own textures
        std::uint32_t base_key{};bool alpha_test{};std::uint8_t cube_mask{};
        std::uint32_t generic_base_key{};                      // the generic effect cascade's (typed_effect_generic.hpp), 0: none
    };
    struct Target {
        std::shared_ptr<const Texture> colour,depth;typed::TargetDesc desc{};
        bool back_buffer{};   // the frame's own images, resolved when the pass is recorded
        bool imported{};      // the compatibility device's images (import_target): no descriptor of its own
    };

    bool initialize(DkDevice device,std::string& error);
    void set_programs(const SwitchTypedPrograms& programs){programs_=&programs;}
    void shutdown();      // after the queue is idle

    typed::MeshHandle create_mesh(const typed::MeshDesc&)override;
    typed::TextureHandle create_texture(const typed::TextureDesc&)override;
    bool update_rgba8_texture(typed::TextureHandle,typed::View<std::uint8_t>)override;
    typed::TextureHandle retain_sampled_texture(typed::TextureHandle handle)override{return retain_texture(texture(handle));}
    typed::MaterialHandle create_material(const typed::MaterialDesc&)override;
    bool material_reads_texture_coordinates(typed::MaterialHandle)const override;
    typed::TargetHandle create_target(const typed::TargetDesc&)override;
    typed::TargetHandle back_buffer()const override{return back_buffer_;}
    typed::TextureHandle target_texture(typed::TargetHandle,typed::TargetAspect)override;
    void release(typed::MeshHandle)override;void release(typed::TextureHandle)override;
    void release(typed::MaterialHandle)override;void release(typed::TargetHandle)override;
    // Occlusion queries: a slot of SwitchTypedFrame's report memory (MaxQueries), its generation per reuse.
    static constexpr std::uint32_t MaxQueries=32u;
    typed::QueryHandle create_query()override;
    // A typed texture over an image the compatibility device made (the backend's texture import, the transitional
    // lookup of loader-made textures): its own descriptor, the image memory still the device's.
    // A typed target over the compatibility device's colour image (2D or cube, level 0) and depth image (null: none);
    // the lease is held by both records and ends when the last is gone (after the GPU's last use).
    typed::TargetHandle import_target(const DkImage& colour,std::uint32_t width,std::uint32_t height,bool cube,
                                      const DkImage* depth,std::uint32_t depth_width,std::uint32_t depth_height,
                                      std::shared_ptr<void> lease);
    typed::TextureHandle import_image(const DkImage& image,std::uint32_t width,std::uint32_t height,std::uint32_t levels,bool cube,
                                      std::shared_ptr<void> lease);   // held by the record: it ends when the record is gone
    void release(typed::QueryHandle)override;
    // With deferred model validation (SwitchTypedFrame::set_deferred_validation): mesh, texture and material releases
    // wait for apply_deferred_releases (the renderer's settle, after the backend recorded every earlier pass), so a
    // queued submission's handles still resolve when the backend validates it.
    void set_deferred_release(bool on);
    void apply_deferred_releases();
    bool query_valid(typed::QueryHandle h)const{return h.slot<MaxQueries&&h.generation&&query_generation_[h.slot].load(std::memory_order_acquire)==h.generation;}

    // Resolution (any thread): null for an invalid, stale or released handle.
    std::shared_ptr<const Mesh> mesh(typed::MeshHandle)const;
    std::shared_ptr<const Texture> texture(typed::TextureHandle)const;
    typed::TextureHandle retain_texture(std::shared_ptr<const Texture>);
    std::shared_ptr<const Material> material(typed::MaterialHandle)const;
    std::shared_ptr<const Target> target(typed::TargetHandle)const;

    // Render thread, inside the frame's command list and before any draw that samples them: the copies of the textures
    // created since the last call, then a barrier. The staging memory joins `retain` (released with the frame's fence).
    bool uploads_pending()const noexcept{return uploads_pending_.load(std::memory_order_acquire);}
    void record_uploads(DkCmdBuf cmd,std::vector<std::shared_ptr<const void>>& retain);
    DkGpuAddr image_descriptors()const noexcept;
    DkGpuAddr sampler_descriptors()const noexcept;
    static constexpr std::uint32_t MaxImages=4096u,MaxSamplers=256u;
    // CPU writes to GPU-read memory (descriptors, mesh buffers, possibly reusing freed ranges the GPU L2 still holds)
    // since the last call: the frame invalidates the L2 before its next pass reads them.
    bool take_descriptors_dirty()noexcept;
    std::string last_error()const;
    // Opaque black 1x1 images (2D, cube) for unbound stages: their image descriptors.
    std::uint32_t dummy_descriptor(bool cube)const noexcept{return cube?dummy_cube_:dummy_2d_;}
    struct Counts { std::uint32_t meshes{},textures{},materials{},targets{};std::uint64_t buffer_bytes{},image_bytes{};std::uint32_t failures{}; };
    Counts counts()const;

    struct State;   // pools and descriptor slots, shared with the records' deleters
private:
    const SwitchTypedPrograms* programs_{};
    template<class R>struct Table {
        struct Entry { std::shared_ptr<R> record;std::uint32_t generation{}; };
        std::deque<Entry> entries;std::vector<std::uint32_t> free;std::uint32_t live{};
    };
    template<class Tag,class R>typed::Handle<Tag> insert(Table<R>&,std::shared_ptr<R>);
    template<class Tag,class R>std::shared_ptr<const R> find(const Table<R>&,typed::Handle<Tag>)const;
    template<class Tag,class R>void erase(Table<R>&,typed::Handle<Tag>);
    std::shared_ptr<Texture> make_image(DkImageType,DkImageFormat,std::uint32_t w,std::uint32_t h,std::uint32_t layers,
                                        std::uint32_t levels,std::uint32_t flags);
    std::uint32_t sampler(const typed::SamplerDesc&);
    void fail(std::string);
    struct StagingBlock;
    struct StagingSlice {
        std::shared_ptr<StagingBlock> block;
        std::uint32_t offset{};
        bool allocated{};
    };
    StagingSlice reserve_staging(DkDevice,std::uint32_t bytes);
    struct Upload {
        std::shared_ptr<Texture> texture;
        std::shared_ptr<StagingBlock> stage;
        struct Copy { DkGpuAddr from;std::uint32_t level,face,width,height; };
        std::vector<Copy> copies;
        bool overwrite{};
    };
    std::shared_ptr<State> state_;
    mutable std::mutex mutex_;
    Table<Mesh> meshes_;Table<Texture> textures_;Table<Material> materials_;Table<Target> targets_;
    std::vector<TypedVertexInput> mesh_input_states_;
    std::vector<std::pair<std::array<std::uint32_t,6>,std::uint32_t>> samplers_;
    std::vector<Upload> uploads_;std::atomic<bool> uploads_pending_{false};
    std::shared_ptr<StagingBlock> pending_staging_;
    bool defer_release_{};std::vector<typed::MeshHandle> deferred_meshes_;std::vector<typed::TextureHandle> deferred_textures_;
    std::vector<typed::MaterialHandle> deferred_materials_;
    struct StagingStats {std::uint64_t textures{},blocks{},slice_bytes{},block_bytes{};} staging_stats_;
    std::string error_;std::uint32_t failures_{};
    typed::TargetHandle back_buffer_{};
    std::uint32_t dummy_2d_{},dummy_cube_{};
    std::array<std::atomic<std::uint32_t>,MaxQueries> query_generation_{};   // 0: free
    std::uint32_t query_next_generation_{1u};
};
}  // namespace outrun::switch_runtime
#endif
