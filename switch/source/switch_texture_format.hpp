#pragma once
#include <cstdint>

namespace outrun::switch_runtime {

// The optional override also expands larger BC1/2/3 images. Narrow BC images
// corrupt on hardware, including the 256x32 menu label and dash textures.
inline bool g_pc_decompress_bc=false;
inline bool expand_switch_bc_texture(std::uint32_t width,std::uint32_t height) noexcept {
    return g_pc_decompress_bc||width<=32u||height<=32u;
}

}
