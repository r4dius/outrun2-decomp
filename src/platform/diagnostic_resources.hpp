#pragma once
#include <cstdint>
#include <vector>
namespace outrun::platform {
// Optional selected-upload evidence for one already resolved physical texture
// handle. Unknown is mandatory for mutable, incomplete or non-DDS resources.
// CRC identifies data; it never substitutes for the ownership/lifetime proof.
struct DiagnosticTextureAlpha {
    bool known{};
    // format follows PcDdsTexture::Format: BC1, BC2, BC3, RGBA8 (0..3).
    std::uint32_t handle{},minimum_alpha{},width{},height{},levels{},faces{},format{},payload_crc32{},content_revision{};
    std::uint64_t payload_bytes{};
};
struct DiagnosticResource {
    std::uint32_t handle{},kind{},references{},parent{},width{},height{},levels{};
    std::uint64_t host_bytes{},payload_bytes{};
    bool pending_retirement{};
};
struct DiagnosticResources {
    bool supported{};
    std::vector<DiagnosticResource> objects;
    // Backend pool reservations, if known. Not per-object residency or usage.
    std::uint64_t reserved_gpu_pool_bytes{};
    bool reserved_gpu_pool_known{};
    std::uint64_t process_used_bytes{},process_limit_bytes{};
    bool process_memory_known{};
};
}
