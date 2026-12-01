#pragma once
// Port: prepared native draws on the Switch device (deko3d), the endpoint the whole-pass native
// renderer emits through (the deko3d counterpart of render/vulkan's PreparedPassContext).
// Everything here is built before a pass is accepted (registration / preparation) and only bound
// and drawn during emission: shader pair, vertex attribute layout, raster/depth/blend state objects,
// texture handles and the addresses of the draw's uniform blocks in a per-frame arena. Nothing reads
// or writes the D3D9 logical arrays, and no generic draw entry point runs.
#ifdef __SWITCH__
#include <deko3d.h>
#endif
#include <array>
#include <cstdint>
#include <cstddef>

namespace outrun::switch_runtime {
#ifdef __SWITCH__
// Raster, depth/stencil, colour, write mask and blend, as D3D9 render words map to them
// (the same mapping as SwitchD3D9Device::apply_render_states).
struct SwitchPreparedRaster {
    DkRasterizerState raster{};DkDepthStencilState depth{};DkColorState colour{};
    DkColorWriteState write{};DkBlendState blend{};
    float depth_bias{},slope_bias{};
    std::array<float,4> blend_constant{};
    std::uint8_t stencil_reference{},stencil_read{},stencil_write{};
    bool bias{},stencil{};
};
// words: the D3D9 render-state words of the draw (index = D3DRENDERSTATETYPE).
SwitchPreparedRaster switch_prepare_raster(const std::array<std::uint32_t,256>& words,unsigned diag_mode);

struct SwitchPreparedVertex {
    const DkShader* shader{};
    std::array<DkVtxAttribState,16> attributes{};
    std::uint32_t streams{};   // vertex buffers the layout reads (1 or 2)
};
// The uniform blocks a programmable draw reads, as GPU addresses in the frame's arena.
enum SwitchPreparedUbo:unsigned {VsConst,VsProgram,VsFix,PsConst,PsProgram,PsFixed,UboCount};
struct SwitchPreparedDraw {
    const DkShader* pixel{};
    std::uint32_t vertex_uniform_bytes{0x1100u}; // explicit selected native shader ABI
    const SwitchPreparedVertex* vertex{};
    const SwitchPreparedRaster* raster{};
    std::array<DkGpuAddr,2> vertex_buffer{};std::array<std::uint32_t,2> vertex_size{},stride{};
    DkGpuAddr index_buffer{};
    std::array<DkResHandle,12> textures{};   // 2D 0..5, cube 6..11, as bind_pixel_textures
    std::array<DkGpuAddr,UboCount> ubo{};
    DkPrimitive primitive{DkPrimitive_TriangleStrip};
    std::uint32_t index_count{},first_index{};std::int32_t base_vertex{};
};
// Per-frame-slot upload arena for uniform blocks (CPU-written, GPU-read). A slot is reused only
// after the renderer waited for that slot's previous frame.
class SwitchUniformArena {
public:
    static constexpr std::uint32_t SlotBytes=4u<<20;
    bool initialize(DkDevice device,unsigned slots);
    void destroy();
    void begin_frame(unsigned slot)noexcept{slot_=slot;used_=0;}
    // false: the slot is full (the caller refuses before acceptance).
    bool allocate(std::uint32_t size,std::uint32_t alignment,std::uint8_t*& cpu,DkGpuAddr& gpu)noexcept;
    bool ready()const noexcept{return block_!=nullptr;}
    std::uint32_t used()const noexcept{return used_;}
private:
    DkMemBlock block_{};unsigned slots_{},slot_{};std::uint32_t used_{};
};
#endif
}
