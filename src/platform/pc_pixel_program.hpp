#pragma once
#include <cstdint>
#include <vector>
namespace outrun::platform {
namespace render_state {struct PixelPipeline;}
// Bits: PS 1.4, Sky Glow, restored light range, arcade material semantics.
std::vector<std::uint32_t> pc_pixel_program_tokens(const render_state::PixelPipeline&,std::uint32_t variant);
void pc_pixel_program_build_block(render_state::PixelPipeline&,bool skip_final);
}
