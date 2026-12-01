#pragma once
#include <cstdint>
#include <vector>

namespace outrun::platform {
// Shared CPU image data. Preserve the existing type identity for its readers;
// no device handles, rendering state or graphics API headers are involved.
struct PcDdsTexture {
    enum class Format { bc1,bc2,bc3,rgba8 };
    Format format{Format::rgba8};
    bool cube{};
    std::uint32_t width{},height{},levels{};
    struct Level {std::uint32_t width{},height{};std::vector<std::uint8_t> data;};
    // Compressed blocks or RGBA8 bytes, indexed by face then mip level.
    std::vector<std::vector<Level>> faces;
    int alpha_floor{-1};
};
}
