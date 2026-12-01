#pragma once
// sceGxm textures of the direct backend: DDS images (BC1/2/3 kept compressed, swizzled, with
// their mip levels; RGBA8 swizzled when the sizes are powers of two) and linear RGBA8 images
// (render targets, images updated by the CPU), in GPU-mapped memory (gxm_context.hpp).
#include "platform/pc_dds.hpp"
#include <psp2/gxm.h>
#include <cstdint>
namespace outrun::vita_runtime::gxm {
struct Image {
    SceGxmTexture texture{};void* data{};
    unsigned width{},height{},levels{1};bool cube{},linear{};
    std::size_t bytes{};
    unsigned stride()const{return (width+7u)&~7u;}   // linear images: texels per row
};
// A DDS texture (faces[face][level]). False when out of memory.
bool make_dds_image(Image& image,const platform::PcDdsTexture& texture);
// A linear RGBA8 image (rows top first); `rgba` may be null (cleared).
bool make_linear_image(Image& image,unsigned width,unsigned height,const std::uint8_t* rgba);
// New texels for a linear image: written into a new block when the GPU may still read the old one.
void update_linear_image(Image& image,const std::uint8_t* rgba,unsigned width,unsigned height);
void free_image(Image& image);   // released once the frames in flight are done
}
