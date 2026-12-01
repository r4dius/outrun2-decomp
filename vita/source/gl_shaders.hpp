#pragma once
// Cg programs of the Vita D3D9 device, generated per pipeline state and
// compiled at run time by vitaGL (SceShaccCg): the fixed-function texture
// stage cascade, the D3D9 pixel shader blobs (vita/tools/glsl_to_cg.py) and
// the vertex stage of the CPU-transformed vertices. Each program contains only
// the stages, samplers and varyings its state uses (no uber branching on the
// Vita GPU).
#include <array>
#include <cstdint>
#include <string>
#include <vector>
namespace outrun::vita_runtime {
// Varyings: bit 0..7 texture coordinates t0..t7, bit 8 specular colour (d1),
// bit 9 fog factor, bit 10 depth (z, w) for the table fog.
enum : std::uint32_t { VaryTexMask=0xffu,VarySpecular=0x100u,VaryFog=0x200u,VaryDepth=0x400u };
struct FfpStage {
    std::uint32_t colour_op{},colour_arg[3]{},alpha_op{},alpha_arg[3]{},result{},coord{};
    std::uint8_t texture{};   // 0 none, 1 2D, 2 cube
};
struct FragmentKey {
    // kind 0: fixed function (stages); 1: ps 1.1 blobs; 2: ps 1.4 blobs
    std::uint32_t kind{};
    std::array<FfpStage,4> stages{};std::uint32_t stage_count{};bool specular_add{};
    std::vector<std::int32_t> blobs;std::uint32_t texture_2d{},texture_cube{};   // ps: stage masks
    std::uint32_t split_cube{};    // cube stages rendered by the game (six 2D faces: vitaGL has no cube render target)
    std::uint32_t alpha_func{8};   // D3DCMP (8 = always: no test)
    std::uint32_t fog_mode{};      // 0 none, 1 EXP, 2 EXP2, 3 LINEAR (table), 4 vertex fog factor
    bool fog_depth_w{};            // table fog on w (D3DRS_... eye distance) instead of z
    std::string text()const;       // the cache key
    std::uint32_t varyings()const; // what the vertex stage must output
};
// The D3D9 vertex shader on the GPU: its blobs, the input registers the
// declaration feeds (others read 0,0,0,1) and those fed D3DCOLOR (BGRA).
struct VertexKey {
    std::vector<std::int32_t> blobs;std::uint32_t inputs{},colours{};
    std::string text()const;
};
constexpr unsigned NativeVertexConstants=96;   // as the Vulkan device (vk_context.hpp)
// The CPU-transformed vertices (gl_d3d9.cpp's Vertex records, packed).
std::string vertex_cg(std::uint32_t varyings);
std::string vertex_native_cg(const VertexKey& key,std::uint32_t varyings);
// The fixed-function transform of untransformed user-pointer vertices on the GPU (the sceGxm device),
// as PcSoftD3D9Device::draw_primitive_up does it on the CPU: world x view x projection (uniform W),
// no lighting; diffuse white when absent; specular rgb, its alpha the fog factor. A VertexKey whose
// only blob is FfpVertexBlob marks it; its inputs hold the FVF. Inputs a_v0 position, a_v1 diffuse,
// a_v2 specular, a_v3.. texture sets.
constexpr std::int32_t FfpVertexBlob=-100;
std::string vertex_ffp_cg(std::uint32_t fvf,std::uint32_t varyings);
std::string fragment_cg(const FragmentKey& key,std::uint32_t varyings);
}
