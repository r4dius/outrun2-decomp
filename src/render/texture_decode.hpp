#pragma once
#include "render/texture_image_data.hpp"
#include <cstddef>
#include <string>

namespace outrun::render {
using TextureImage=platform::PcDdsTexture;
enum class TextureMipFilter:std::uint8_t {Copy,Nearest,Box};
struct TextureDecodeRequest {
    const std::uint8_t* data{};std::uint32_t size{};
    bool cube{};std::uint32_t mip_levels{};TextureMipFilter mip_filter{TextureMipFilter::Box};
    // Keep the same decoded format and authored texels as the full request.
    bool omit_generated_levels{};
};
struct AuthoredBcTexture {
    struct Level { const std::uint8_t* data; std::size_t size; std::uint32_t width, height; };
    TextureImage::Format format{};
    std::uint32_t width{}, height{}, levels{}, faces{};
    std::vector<Level> data;
};
struct TextureImageDescription {
    TextureImage::Format format{};
    std::uint32_t width{},height{},levels{};
};
// Validate the DDS and describe its decoded shape without copying any texels.
bool describe_texture_image(const TextureDecodeRequest&,TextureImageDescription&);
// Face-major views into the immutable request, valid for the lifetime of its bytes.
// Returns false when conversion or mip generation is required, or the DDS is invalid.
bool view_authored_bc_texture(const TextureDecodeRequest&,AuthoredBcTexture&);
// Source-format decode and missing-mip generation shared by every renderer.
// An authored partial chain stays partial when mip_levels requests that size.
// Zero and ~0u request the complete chain. GPU allocation/upload is separate.
bool decode_texture_image(const TextureDecodeRequest&,TextureImage&,std::string& error);
std::vector<std::uint8_t> texture_image_rgba(const TextureImage&,unsigned face,unsigned level);
// Expand a validated, tightly packed BC1, BC2 or BC3 level into width × height RGBA8 bytes.
void expand_bc_texture_level(TextureImage::Format,std::uint32_t width,std::uint32_t height,
    const std::uint8_t* blocks,std::uint8_t* rgba);
}
