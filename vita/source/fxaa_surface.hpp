#pragma once
#include <utility>
namespace outrun::vita_runtime {
// Called only after ending the FXAA scene. Keep the back buffer's depth,
// stencil and identity; exchange only colour storage and its sampled image.
template<class Image,class Surface>
void fxaa_exchange_colour(Image& back_image,Surface& back,Image& filtered_image,Surface& filtered){
    std::swap(back_image,filtered_image);
    std::swap(back.colour,filtered.colour);
    std::swap(back.colour_data,filtered.colour_data);
}
}
