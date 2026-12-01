#pragma once
// Original PSP assets, decoded once at load time. No PC PMT / DDS intermediate.
#include <array>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace outrun::platform::psp {
using Matrix=std::array<float,16>;
inline constexpr Matrix Identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
class Archive {
public:
    ~Archive();
    bool open(const std::string& path,std::string& error);
    bool read(const std::string& relative,std::vector<std::uint8_t>& out,std::string& error);
    bool contains(const std::string& relative)const;
    static std::uint32_t hash_path(const std::string& relative);
private:
    struct Entry {std::uint32_t hash,offset,size;};
    std::vector<Entry> entries_;std::FILE* file_{};mutable std::mutex mutex_;
};
struct Layout {
    std::uint32_t type{};std::uint16_t stride{},position{},normal{},uv{},colour{};
    std::uint8_t position_type{},normal_type{},uv_type{},colour_type{},morph_count{1};
};
Layout vertex_layout(std::uint32_t type);
struct TextureLevel {unsigned width{},height{};std::vector<std::uint8_t> indices;};
struct Texture {
    unsigned width{},height{},bits{};
    std::vector<std::uint32_t> palette; // ABGR words (RGBA bytes), including the PSP CLUT mapping.
    std::vector<TextureLevel> levels;  // linear rows; GXM twiddle is a backend operation.
};
struct Material {
    std::int32_t texture{-1};
    std::array<float,4> uv{1,1,0,0};
    Matrix texture_matrix{Identity};
    std::array<float,4> diffuse{1,1,1,1},ambient{1,1,1,0},emissive{0,0,0,0};
    std::uint32_t blend{},alpha_test{0xff0001},depth_test{7},texture_function{},
        texture_filter{0x101},texture_wrap{},texture_mapping{},environment_colour{};
    std::uint32_t blend_src_fix{0xffffff},blend_dst_fix{},colour_mask{},alpha_mask{};
    bool textured{true},blended{},alpha_enabled{},depth_enabled{true},depth_mask{},
        reverse_normals{true},runtime_projection{},cull_enabled{};
    std::uint8_t front_face{};
};
struct Draw {
    Layout layout;
    std::uint32_t vertex_offset{},vertices{},material{},primitive{};
    std::array<float,4> sphere{};
};
struct Node {
    std::uint32_t flags{},animation{};
    std::array<float,3> centre{};float radius{};
    std::int32_t lod_bias{},matrix{-1},child{-1},sibling{-1};
    std::array<std::int32_t,4> mesh{-1,-1,-1,-1};
};
struct Mesh {std::array<std::vector<std::uint32_t>,2> draws;};
struct Object {
    std::vector<Node> nodes;
    std::vector<Mesh> meshes;
    std::vector<Matrix> matrices;
    std::uint32_t shader_kind{},group_type{};
};
struct Model {
    std::vector<Object> objects;
    std::vector<Material> materials;
    std::vector<Draw> draws;
    std::vector<Texture> textures;
    std::vector<std::uint8_t> vertices;
    std::uint64_t source_bytes{},texture_bytes{},packed_vertex_bytes{};
    std::uint32_t bbox_commands{},runtime_projections{},animated_nodes{},external_calls{},morph_draws{};
};
bool is_pmt(const std::vector<std::uint8_t>& bytes);
std::shared_ptr<Model> parse_pmt(const std::vector<std::uint8_t>& bytes,std::string& error);
// Validates every table/list, retains bit 15. Adds only the PC owner's size word in memory.
bool section_owner_image(const std::vector<std::uint8_t>& raw,std::vector<std::uint8_t>& out,std::string& error);
Matrix multiply(const Matrix& a,const Matrix& b);
}
