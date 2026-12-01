#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace outrun::render {
enum class MeshSourceSection {System,Video};
struct MeshSourceRange {
    MeshSourceSection section{MeshSourceSection::System};
    std::uint32_t offset{},bytes{};
};
struct MeshSourceBytes {const std::uint8_t* data{};std::size_t size{};};
struct MeshSourceDraw {
    std::uint32_t base_vertex{},material{},first_index{},primitive_count{},stored_topology{},source_range{},source_offset{};
};
struct MeshSourcePrimitive {
    std::uint32_t group{};
    std::array<std::vector<MeshSourceDraw>,2> passes;
    bool referenced{};
};
struct MeshSourceMesh {std::uint32_t first_primitive{},primitive_count{};bool referenced{};};
struct MeshSourceNode {
    std::uint32_t flags{},animation{};
    std::array<float,3> centre{};float radius{};
    std::int32_t lod_bias{},matrix{},child{},sibling{};
    std::array<std::int32_t,4> meshes{};
};
struct MeshSourceGroup {
    std::uint32_t stride{};
    std::vector<MeshSourceRange> vertex_frames;
    MeshSourceRange indices;
    bool referenced{};
};
struct MeshSourceObject {
    std::uint32_t source_offset{},source_tag{},material_count{},colour_count{};
    std::uint32_t mesh_offset{}, node_offset{};
    MeshSourceRange materials,colours;
    std::vector<MeshSourceNode> nodes;
    std::vector<MeshSourceMesh> meshes;
    std::vector<MeshSourcePrimitive> primitives;
    std::vector<MeshSourceGroup> groups;
};

// Immutable original asset storage. Ranges refer to file sections, never GPU
// objects or mutable loader slots. Retain this owner until native uploads finish.
// This geometry input does not select shaders, infer material semantics or grant
// rendering acceptance. Ordinary scene draws use strips; direct query/sky paths
// must explicitly select their original stored topology.
class NativeMeshSource final {
    std::shared_ptr<const std::vector<std::uint8_t>> storage_;
    std::uint32_t system_bytes_{},video_bytes_{};
    std::vector<MeshSourceObject> objects_;
    std::unordered_map<std::uint32_t,std::array<MeshSourceRange,2>> material_alternatives_;
    explicit NativeMeshSource(std::shared_ptr<const std::vector<std::uint8_t>> bytes):storage_(std::move(bytes)){}
    void decode();
public:
    static std::shared_ptr<const NativeMeshSource> open(std::vector<std::uint8_t> bytes,std::string& error)noexcept;
    static std::shared_ptr<const NativeMeshSource> open_shared(
        std::shared_ptr<const std::vector<std::uint8_t>> archive,std::string& error)noexcept;
    MeshSourceBytes bytes(MeshSourceRange range)const;
    // Optional car-lighting alternatives are indexed once from the immutable
    // source footer. Choosing PC/arcade lighting never mutates geometry bytes.
    MeshSourceBytes material(std::uint32_t object,std::uint32_t index,bool pc_lighting)const;
    // Resolve the immutable system offsets carried by the engine's visible queue.
    std::uint32_t object_index(std::uint32_t source_offset) const;
    std::uint32_t mesh_index(std::uint32_t object, std::uint32_t source_offset) const;
    std::uint32_t node_index(std::uint32_t object, std::uint32_t source_offset) const;
    std::optional<std::array<float,3>> primitive_centre(std::uint32_t object, std::uint32_t group,
        const MeshSourceDraw&) const;
    const std::vector<MeshSourceObject>& objects()const noexcept{return objects_;}
    std::uint32_t system_size()const noexcept{return system_bytes_;}
    std::uint32_t video_size()const noexcept{return video_bytes_;}
};
}
