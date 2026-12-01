#pragma once
#include "render/native_material_source.hpp"
#include "render/native_model_submission.hpp"
#include <chrono>
#include <memory>
#include <unordered_map>

namespace outrun::render {
struct TextureDecodeRequest;
class PreparedPmtMip;
class NativeModelTextureSet;
struct NativeModelPreparationProfile {
    enum Stage {
        Source, ScenePolicy, TextureUse, TextureSelection, TextureDecode, TextureUpload,
        MaterialDescription, MaterialResource, MeshResource, DrawBindings, StageCount
    };
    using Clock = std::chrono::steady_clock;
    struct Sample { Clock::duration total{}, peak{}; std::uint32_t calls{}; };
    std::array<Sample, StageCount> stages;
    unsigned prepared_texture_slots{},reused_texture_slots{};
    unsigned reused_materials{};

    // A null profile avoids clock reads on the ordinary publication path.
    class Scope {
        Sample* sample_;
        Clock::time_point start_;
    public:
        Scope(NativeModelPreparationProfile* profile, Stage stage) noexcept;
        ~Scope();
        Scope(const Scope&) = delete;
        Scope& operator=(const Scope&) = delete;
    };
};
class NativeModelTextureCache {
    struct Entry;
    typed::Resources& resources_;
    std::unordered_multimap<std::uint32_t,std::weak_ptr<Entry>> entries_;
    std::uint64_t uploads_{},hits_{},borrowed_bc_uploads_{},borrowed_bc_bytes_{};
    void prune();
    std::shared_ptr<const Entry> load(const std::shared_ptr<const NativeMeshSource>&,const TextureDecodeRequest&,
        unsigned slot,NativeModelPreparationProfile*,const PreparedPmtMip*);
    friend class NativeModelAsset;
    friend class NativeModelTextureSet;
public:
    explicit NativeModelTextureCache(typed::Resources& resources):resources_(resources){}
    NativeModelTextureCache(const NativeModelTextureCache&)=delete;
    NativeModelTextureCache& operator=(const NativeModelTextureCache&)=delete;
    std::uint64_t uploads()const noexcept{return uploads_;}
    std::uint64_t hits()const noexcept{return hits_;}
    std::uint64_t borrowed_bc_uploads()const noexcept{return borrowed_bc_uploads_;}
    std::uint64_t borrowed_bc_bytes()const noexcept{return borrowed_bc_bytes_;}
};
struct NativeModelObjectPolicy {
    bool selected{true},override_vertex_kind{};std::uint32_t vertex_kind{};
    bool prepare_sorted_alpha{};
    std::optional<std::uint32_t> shader_group_type;
};
// Indexed meshes prepared during loading. A publication may reuse an entry
// only on the same resource owner and immutable source, with an exact layout.
class NativeModelMeshSet final {
    struct Entry {typed::MeshHandle mesh;typed::VertexLayout layout;};
    typed::Resources& resources_;
    std::shared_ptr<const NativeMeshSource> source_;
    std::vector<std::vector<Entry>> objects_;
    std::size_t count_{};
    NativeModelMeshSet(typed::Resources& resources,std::shared_ptr<const NativeMeshSource> source)
        :resources_(resources),source_(std::move(source)){}
    typed::MeshHandle matching_mesh(unsigned object,unsigned group,const typed::VertexLayout&)const noexcept;
    friend class NativeModelAsset;
public:
    NativeModelMeshSet(const NativeModelMeshSet&)=delete;
    NativeModelMeshSet& operator=(const NativeModelMeshSet&)=delete;
    ~NativeModelMeshSet();
    static std::shared_ptr<const NativeModelMeshSet> prepare(typed::Resources&,
        std::shared_ptr<const NativeMeshSource>,typed::View<NativeModelObjectPolicy>,std::string& error)noexcept;
    std::size_t count()const noexcept{return count_;}
};
struct NativeModelTextureOverride {
    std::uint32_t slot{};
    NativeMaterialTexture texture;
};
struct NativeModelAssetPolicy {
    std::array<NativeMaterialPolicy,2> passes;
    typed::View<NativeModelObjectPolicy> objects;
    NativeModelGeometry geometry{NativeModelGeometry::SceneStrip};
    typed::View<std::uint32_t> extra_texture_slots;
    // The pass texture lease owns these live aliases.
    typed::View<NativeModelTextureOverride> texture_overrides;
    typed::View<std::shared_ptr<const PreparedPmtMip>> prepared_mips;
    std::shared_ptr<const NativeModelMeshSet> prepared_meshes;
    std::shared_ptr<const NativeModelTextureSet> prepared_textures;
    NativeModelTextureCache* texture_cache{};
    NativeModelPreparationProfile* preparation_profile{};
};
struct NativePreparedMaterial {
    enum class TextureMatrix : std::uint8_t { Identity, Environment, Projected };
    typed::MaterialHandle handle;
    typed::MaterialDesc descriptor;
    std::uint32_t colour_index{};
    // Stage slots in the PMT bank. Native targets and absent slots have no index.
    std::array<std::uint32_t,4> texture_slots{typed::NoIndex,typed::NoIndex,typed::NoIndex,typed::NoIndex};
    std::array<TextureMatrix,3> texture_matrices{};
    bool hidden_foliage{};
    bool needs_texture_coordinates{true};
    bool sun_alpha_candidate{};
    bool borrowed_from_geometry_owner{};
    std::uint32_t colour_exemplar{typed::NoIndex};
#if OR2_GAMEPLAY_DIAGNOSTICS
    bool opaque_alpha_candidate{};
#endif
};
// A transactional native GPU publication for one immutable model generation.
// Resources must outlive this owner. The texture lease retains the native
// texture publication (including pass-owned cubes) until material release.
// Accepted frames retain their own resolved GPU records after this owner dies.
class NativeModelAsset final {
    struct Group {
        typed::MeshHandle mesh;
        std::array<std::vector<std::uint32_t>,2> materials;
    };
    typed::Resources* resources_{};
    std::shared_ptr<const NativeMeshSource> source_;
    std::shared_ptr<const void> texture_lease_;
    std::shared_ptr<const NativeModelAsset> geometry_owner_;
    std::shared_ptr<const NativeModelMeshSet> prepared_meshes_;
    std::size_t prepared_mesh_count_{};
    std::vector<NativeModelObjectPolicy> object_policy_;
    std::vector<std::vector<Group>> objects_;
    std::vector<NativePreparedMaterial> materials_;
    std::vector<NativeMaterialTexture> textures_;
    std::vector<typed::MeshHandle> meshes_;
    std::shared_ptr<const NativeModelBindings> bindings_;
    struct Assembly;
    explicit NativeModelAsset(typed::Resources& resources):resources_(&resources){}
    static std::shared_ptr<const NativeModelAsset> create_publication(typed::Resources&,
        std::shared_ptr<const NativeMeshSource>,typed::View<NativeMaterialTexture>,
        std::shared_ptr<const void> texture_lease,const NativeModelAssetPolicy&,
        std::shared_ptr<const NativeModelAsset> geometry_owner,std::string& error,
        unsigned reuse_root_passes=0u)noexcept;
public:
    // An unpublished bank. The caller may yield between texture uploads,
    // model objects, and draw-binding meshes, or discard a replaced source.
    class PmtBuild {
        struct Impl;
        std::unique_ptr<Impl> impl_;
        explicit PmtBuild(std::unique_ptr<Impl>);
        friend class NativeModelAsset;
    public:
        enum class Result { Pending, Ready, Failed };
        ~PmtBuild();
        Result step(NativeModelPreparationProfile::Clock::time_point deadline, std::string& error,
                    NativeModelPreparationProfile* profile=nullptr) noexcept;
        std::shared_ptr<const NativeModelAsset> take_asset() noexcept;
    };
    ~NativeModelAsset();
    NativeModelAsset(const NativeModelAsset&)=delete;
    NativeModelAsset& operator=(const NativeModelAsset&)=delete;
    static std::shared_ptr<const NativeModelAsset> create(typed::Resources&,
        std::shared_ptr<const NativeMeshSource>,typed::View<NativeMaterialTexture>,
        std::shared_ptr<const void> texture_lease,const NativeModelAssetPolicy&,std::string& error)noexcept;
    // Prepare the bank's reachable DDS slots directly. The optional pass lease
    // owns external textures such as the normalization cube.
    static std::shared_ptr<const NativeModelAsset> create_from_pmt(typed::Resources&,
        std::shared_ptr<const NativeMeshSource>,const NativeModelAssetPolicy&,bool water_mipmaps,
        std::shared_ptr<const void> pass_texture_lease,std::string& error) noexcept;
    static std::unique_ptr<PmtBuild> begin_from_pmt(typed::Resources&,
        std::shared_ptr<const NativeMeshSource>,const NativeModelAssetPolicy&,bool water_mipmaps,
        std::shared_ptr<const void> pass_texture_lease,std::string& error) noexcept;
    // Retain authored texture uploads before the real pass is known. HD
    // replacements and live aliases are selected on publication instead.
    static std::shared_ptr<const NativeModelTextureSet> prepare_pmt_textures(NativeModelTextureCache&,
        std::shared_ptr<const NativeMeshSource>,const NativeModelAssetPolicy&,bool water_mipmaps,
        std::string& error)noexcept;
    // Publish another material policy using the same source, uploaded meshes and textures.
    // The caller may reuse passes with the geometry owner's exact material policy.
    static std::shared_ptr<const NativeModelAsset> rebind_materials(std::shared_ptr<const NativeModelAsset>,
        const std::array<NativeMaterialPolicy,2>&,std::string& error,
        NativeModelPreparationProfile* preparation_profile=nullptr,unsigned reuse_root_passes=0u)noexcept;
    const NativeMeshSource& source()const noexcept{return *source_;}
    const NativeModelBindings& bindings()const noexcept{return *bindings_;}
    const NativePreparedMaterial& material(unsigned object,unsigned group,unsigned material,unsigned pass)const;
    const NativePreparedMaterial* colour_memo_key(const NativePreparedMaterial& material)const noexcept{
        return material.colour_exemplar==typed::NoIndex?&material:&materials_[material.colour_exemplar];
    }
    // Expose only views that can be sampled by arbitrary external material consumers.
    typed::TextureHandle texture(std::uint32_t slot) const noexcept;
#if OR2_GAMEPLAY_DIAGNOSTICS
    std::optional<std::uint8_t> texture_alpha_floor(std::uint32_t slot) const noexcept;
#endif
    typed::MeshHandle mesh(unsigned object,unsigned group)const;
    std::size_t mesh_count()const noexcept{return geometry_owner_?geometry_owner_->mesh_count():meshes_.size()+prepared_mesh_count_;}
    std::size_t prepared_mesh_count()const noexcept{return prepared_mesh_count_;}
    std::size_t material_count()const noexcept{return materials_.size();}
};
}
