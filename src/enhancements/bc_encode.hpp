#pragma once
// Port enhancement (not in the PC game): HD texture pack pictures made DXT1 / DXT5. A pack's
// pictures are uncompressed (the HD GUI Pack: A8B8G8R8 up to 4096x4096, 64 MiB each): a 2D bank
// sent about 3 GB to the GPU at once, the PS5's menus froze for seconds after the Ferrari logo
// (r4dius 2026-11-06, a slight loss accepted). DXT5 is a quarter of the size (DXT1, an eighth, for
// a picture without transparency). Encoded once off the game thread, kept in the launch folder's
// cache (texture_packs.cpp).
#include <cstdint>
#include <vector>

namespace outrun::enhancements {
// `dds` an A8R8G8B8 DDS (normalize_pack_dds: B, G, R, A bytes), one face, its width and height
// multiples of 4: made a DXT1 (every texel opaque) or DXT5 DDS with the same levels (levels below
// 4x4 padded by repeating their edge texels). False (unchanged) for anything else.
bool dds_encode_bc(std::vector<std::uint8_t>& dds);
// A DXT1 / DXT3 / DXT5 DDS.
bool dds_is_bc(const std::vector<std::uint8_t>& dds);
}
