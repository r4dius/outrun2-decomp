#pragma once
// NVIDIA DLSS super resolution through NGX (d3d12_dlss.cpp).
#include "d3d12_upscaler.hpp"
namespace outrun::render::d3d12 {
bool dlss_available();
std::unique_ptr<Upscaler> make_dlss_upscaler(enhancements::FsrQuality,std::string& error);
}
