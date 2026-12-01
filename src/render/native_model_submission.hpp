#pragma once
#include "render/native_mesh_source.hpp"
#include "render/typed_renderer.hpp"
#include <chrono>
#include <string>

namespace outrun::render {
struct NativeModelGroupBinding {
    typed::MeshHandle mesh;
    std::array<std::vector<typed::MaterialHandle>,2> materials;
};
enum class NativeModelGeometry {SceneStrip,StoredTopology};
struct NativeOrderedDraw {
    typed::Draw draw;
    std::uint32_t material{},group{};
    std::array<float,3> centre{};
};
// Load-time table: no PMT decoding, range arithmetic or material lookup remains
// in the per-frame draw loop. Resource creation/lifetime belongs to Resources.
class NativeModelBindings final {
    struct Mesh {
        std::array<std::vector<typed::Draw>,2> passes;
        std::array<std::vector<std::uint32_t>,2> materials,groups;
        std::optional<std::vector<NativeOrderedDraw>> ordered_alpha;
    };
    struct Object {bool prepared{};std::vector<Mesh> meshes;};
    std::shared_ptr<const NativeMeshSource> source_;
    std::vector<Object> objects_;
    static bool begin_object(NativeModelBindings&,std::size_t object,const std::vector<std::vector<NativeModelGroupBinding>>&,
        const std::vector<bool>& extra_sorted_objects,std::vector<bool>& sorted);
    static void incremental_check(const NativeModelBindings& reference,const std::vector<std::vector<NativeModelGroupBinding>>&,
        NativeModelGeometry,const std::vector<bool>& extra_sorted_objects);
    static void prepare_mesh(NativeModelBindings&,std::size_t object,std::size_t mesh,
        const std::vector<std::vector<NativeModelGroupBinding>>&,NativeModelGeometry,const std::vector<bool>& sorted);
public:
    // The same tables as prepare(), built a few objects at a time (a bank's preparation spread over frames or done on
    // a worker): start(), then advance() each step until it returns true, then finish() publishes the result.
    class Builder {
        std::shared_ptr<NativeModelBindings> output_;
        std::vector<std::vector<NativeModelGroupBinding>> bindings_;std::vector<bool> sorted_;
        NativeModelGeometry geometry_{};std::size_t next_{},mesh_{};bool in_object_{};std::vector<bool> object_sorted_;
    public:
        bool start(std::shared_ptr<const NativeMeshSource>,std::vector<std::vector<NativeModelGroupBinding>>,NativeModelGeometry,
            std::vector<bool> extra_sorted_objects,std::string& error)noexcept;
        // Prepares objects until `budget` has elapsed (at least one); true once every object is prepared.
        bool advance(std::chrono::nanoseconds budget,std::string& error)noexcept;
        std::shared_ptr<const NativeModelBindings> finish(std::string& error)noexcept;
        bool started()const noexcept{return bool(output_);}
    };
    static std::shared_ptr<const NativeModelBindings> prepare(std::shared_ptr<const NativeMeshSource>,
        const std::vector<std::vector<NativeModelGroupBinding>>&,NativeModelGeometry,std::string& error,
        const std::vector<bool>& extra_sorted_objects={})noexcept;
    std::shared_ptr<const NativeModelBindings> rebind_materials(
        const std::vector<std::vector<NativeModelGroupBinding>>&,std::string& error)const noexcept;
    bool prepared(unsigned object)const noexcept;
    typed::View<typed::Draw> mesh(unsigned object,unsigned mesh,unsigned pass)const;
    typed::View<std::uint32_t> mesh_materials(unsigned object,unsigned mesh,unsigned pass)const;
    typed::View<std::uint32_t> mesh_groups(unsigned object,unsigned mesh,unsigned pass)const;
    std::optional<typed::View<NativeOrderedDraw>> sorted_alpha(unsigned object,unsigned mesh)const;
};
class NativeModelSubmission final {
    std::shared_ptr<typed::ModelSubmission> batch_;
    typed::ModelSubmission& writable();
public:
    explicit NativeModelSubmission(typed::Family);
    void reserve(std::size_t instances,std::size_t draws);
    std::uint32_t transform(typed::TransformRecord);
    const typed::TransformRecord& transform_record(std::uint32_t) const noexcept;
    const typed::ColourRecord& colour_record(std::uint32_t) const noexcept;
    std::uint32_t colour(typed::ColourRecord);
    std::uint32_t palette(typed::PaletteRecord);
    std::uint32_t texture_coordinates(typed::TextureCoordinateRecord);
    std::uint32_t bindings(typed::TextureBindings);
    std::uint32_t instance(typed::Instance);
    void draw(typed::Draw, std::uint32_t instance);
    void mesh(const NativeModelBindings&,unsigned object,unsigned mesh,unsigned pass,std::uint32_t instance);
    // A transformed object can use several material/environment colour rows.
    // Share its transform, but select the correct instance by source material.
    void mesh(const NativeModelBindings&,unsigned object,unsigned mesh,unsigned pass,
        typed::View<std::uint32_t> material_instances);
    std::shared_ptr<const typed::ModelSubmission> close(typed::ModelOrigin origin={},
        std::shared_ptr<const typed::ModelDrawLayout> reused={},bool retain_commands=false);
    typed::SubmitResult submit(typed::Frame&);
};
}
