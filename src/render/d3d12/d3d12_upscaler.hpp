#pragma once
// Temporal upscalers of the Direct3D 12 device (Options > Settings UPSCALING):
// the scene drawn with jitter at the render size into colour, motion, depth
// and reactivity targets (d3d12_temporal.inc), reconstructed at the output
// size by an upscaler recording on the frame's command list.
#include "d3d12_context.hpp"
#include "enhancements/fsr.hpp"
#include <memory>
#include <string>
namespace outrun::render::d3d12 {
// colour RGBA8, motion RG32F (current to previous, render pixels, y down),
// depth R32F (device depth), reactive R8: PIXEL_SHADER_RESOURCE |
// NON_PIXEL_SHADER_RESOURCE; output RGBA8 at the output size: UNORDERED_ACCESS.
struct UpscalerInputs {Image* colour{};Image* depth{};Image* motion{};Image* reactive{};Image* output{};};
class Upscaler {
public:
    virtual ~Upscaler()=default;
    virtual bool configure(enhancements::Resolution render,enhancements::Resolution output,std::string& error)=0;
    // Records on the open list. The list's root signature and descriptor heaps
    // may change: the caller restores them (Graphics::restore_state).
    virtual bool dispatch(const enhancements::FsrPreparedFrame&,const enhancements::FsrSettings&,const UpscalerInputs&,std::string& error)=0;
    // Builds now what `settings` needs that dispatch would otherwise build (DLSS: a feature for a
    // new quality), so a race frame never does: called every frame the scene begins.
    virtual bool prepare(const enhancements::FsrSettings&,std::string&){return true;}
};
// The upscalers this build and adapter provide.
bool upscaler_available(enhancements::FsrVersion);
std::unique_ptr<Upscaler> make_upscaler(enhancements::FsrVersion,std::string& error);
}
