#pragma once
#include <array>
#include <cstdint>
#include <type_traits>

namespace outrun::platform {
// Original register bits transported per draw. The first supported family reads
// C7, C37 and C64..67; every other consumed constant must remain shared. This
// layout is also the std430 GPU record (seven 16-byte vectors).
struct PcSurfaceRecord {
    static constexpr std::uint32_t CompactStrip=1u;
    std::array<float,16> wvp;
    std::array<float,4> blend;
    std::array<float,4> light_direction;
    // CompactStrip authorizes only an independently proven, strictly ordered
    // nondegenerate triangle stream. The original ranges remain the fallback.
    std::uint32_t frame0{},frame1{},material{},reserved{};
};
static_assert(std::is_standard_layout_v<PcSurfaceRecord> && sizeof(PcSurfaceRecord)==112);

// Kept separately from GPU records so an allocation/shader failure can replay
// the original draws in the same order with the original 16-bit index buffer.
struct PcSurfaceRange {
    std::int32_t base_vertex{};
    std::uint32_t vertices{},start{},primitives{};
};

// Borrowed only for the duration of the call. A relay must copy all pointed-to
// data before returning. Resource IDs use the caller's normal handle namespace.
// Submission accepts responsibility for every record: a backend which cannot
// batch must replay the complete reference sequence, never silently drop it.
struct PcSurfaceBatch {
    static constexpr unsigned VertexBits=9,MaxVertices=1u<<VertexBits,MaxRecords=512;
    static constexpr std::uint32_t Restart=0xffffffffu;
    std::array<std::uint32_t,4> vertex_buffers{},vertex_offsets{};
    std::uint32_t vertex_bytes{},stride{36},index_buffer{};
    std::array<std::uint32_t,2> textures{};
    std::array<std::array<std::uint32_t,14>,2> samplers{};
    std::uint32_t vertex_shader{},pixel_shader{},declaration{};
    std::uint32_t vertex_signature{},pixel_signature{};
    const PcSurfaceRecord* records{};
    const PcSurfaceRange* ranges{};
    std::uint32_t record_count{};
    const std::uint32_t* encoded_indices{};
    std::uint32_t index_count{};
};
}
