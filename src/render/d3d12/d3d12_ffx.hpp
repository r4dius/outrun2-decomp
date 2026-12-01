#pragma once
// AMD FSR 3.1 / FSR 4 through AMD's FidelityFX API DLLs (d3d12_ffx.cpp).
#include "d3d12_upscaler.hpp"
namespace outrun::render::d3d12 {
bool ffx_available(enhancements::FsrVersion);
std::unique_ptr<Upscaler> make_ffx_upscaler(enhancements::FsrVersion,std::string& error);
}
