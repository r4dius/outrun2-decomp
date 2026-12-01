// Render the owned title animation over a synthetic opaque movie frame.
// The prompt must survive the movie's immediate draw and retain its blink.
#include "platform/pc_sprite_2d.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/frontend_sprites.hpp"
#include "system/exe_image.hpp"
#include <zlib.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>

using namespace outrun;
namespace {
std::vector<unsigned char> inflate_file(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    const std::vector<unsigned char> packed{std::istreambuf_iterator<char>(file), {}};
    std::vector<unsigned char> data(32u << 20); uLongf size = data.size();
    if (packed.empty() || uncompress(data.data(), &size, packed.data(), packed.size()) != Z_OK)
        throw std::runtime_error("Cannot inflate owned title assets: " + path);
    data.resize(size); return data;
}
unsigned word(const unsigned char* p) { unsigned n; std::memcpy(&n, p, 4); return n; }
float real(const unsigned char* p) { float n; std::memcpy(&n, p, 4); return n; }
}
int main(int argc, char** argv) { try {
    if (argc < 2) return 2;
    const std::string root = argv[1];
    if (!std::ifstream(root + "/Sprani/ani_SPRANI_SUMO_FE_CVT.sz") ||
        !std::ifstream(root + "/Sprite/spr_SPRANI_SUMO_FE_CVT_Exst.sz")) {
        std::fprintf(stderr, "SKIP: owned title assets are not configured\n"); return 77;
    }
    platform::PcSoftD3D9Device device(640, 480);
    platform::PcSprite2dState state; state.sprite_95b218 = true;
    std::string error;
    if (!platform::pc_sprite_bank_load_animation(state.banks[0x44], 0x44,
            inflate_file(root + "/Sprani/ani_SPRANI_SUMO_FE_CVT.sz"), error) ||
        !platform::pc_sprite_bank_load_xst(state.banks[0x44], device,
            inflate_file(root + "/Sprite/spr_SPRANI_SUMO_FE_CVT_Exst.sz"), error))
        throw std::runtime_error(error);
    const auto scene_root = platform::pc_sprani_scene_root(state, 0x4400d8);
    if (!scene_root) throw std::runtime_error("Missing original title prompt scene");
    const auto offset = scene_root - platform::PcSpraniAnimationBase(0x44);
    const auto* data = state.banks[0x44].animation.data() + offset;
    const auto dims = word(data);
    platform::FrontendSprites pool;
    std::vector<platform::FrontendSpriteTiming> timings(0xd9, {1, 60, 640, 480});
    timings[0xd8] = {real(data + 8), real(data + 12), float(short(dims)), float(short(dims >> 16)), real(data + 4)};
    if (!pool.bind_timing(0x44, timings)) throw std::runtime_error("Invalid title timing");
    const auto handle = pool.create(0x4400d8, 0, 0);
    const auto movie = device.create_texture(640, 480, 1, 1, 21, 0);
    const auto surface = device.get_surface_level(movie, 0);
    unsigned pitch; auto* pixels = device.lock_rect(surface, pitch);
    if (!pixels) throw std::runtime_error("Movie frame allocation failed");
    for (unsigned y = 0; y < 480; ++y) for (unsigned x = 0; x < 640; ++x) {
        const unsigned color = 0xff336699; std::memcpy(pixels + y * pitch + x * 4, &color, 4);
    }
    device.unlock_rect(surface);
    platform::PcRenderGlobals globals; platform::PcFlushContext context{device, globals, {}, {}};
    std::array<unsigned char, 64 * 64> matrices{};
    driving::PcMatrixStack stack{driving::Bytes(matrices.data(), matrices.size()), 0, 0, 64};
    if (!platform::exe_image_autoload()) {
        std::fprintf(stderr, "SKIP: owned executable data is not configured\n"); return 77;
    }
    platform::PcRenderQueue opaque, alpha;
    platform::PcRenderView view;
    platform::PcRenderContext queues{opaque, alpha, view, stack, {}};
    if (platform::renderer_init_404250(context, queues, 0))
        throw std::runtime_error("Production renderer initialization failed");
    std::vector<unsigned char> background;
    std::size_t minimum = 640u * 480u, maximum = 0;
    for (int frame = -1; frame <= 120; frame += frame < 0 ? 1 : 6) {
        state.cursor_956bf4 = state.count_95b220 = 0; state.heads_956c00.fill(0);
        device.clear(0xff000000, 1);
        if (frame >= 0) { pool.set_frame(handle, frame); platform::pc_sprite_pool_display_428170(state, device, stack, pool); }
        platform::pc_movie_414a40(state, movie, 1, 1);
        platform::pc_2d_flush_42d710(state, context, device.sprite(), 0, platform::Pc2dLayerCount, 8);
        if (state.missing || !device.errors.empty()) throw std::runtime_error("Title queue render failed");
        if (frame < 0) { background = device.rgba(); continue; }
        std::size_t changed = 0;
        for (std::size_t i = 0; i < background.size(); i += 4)
            changed += std::memcmp(background.data() + i, device.rgba().data() + i, 3) != 0;
        std::printf("Title prompt frame %d: %zu changed pixels\n", frame, changed);
        if (changed > maximum && argc > 2) device.write_png(argv[2]);
        minimum = std::min(minimum, changed); maximum = std::max(maximum, changed);
    }
    if (maximum < 20 || maximum >= 640u * 480u / 2u || minimum == maximum)
        throw std::runtime_error("Original title prompt must be visible, blink and preserve the movie");
    std::printf("Title movie prompt: original artwork, deferred composition and blink passed (%zu..%zu pixels)\n", minimum, maximum);
    return 0;
} catch (const std::exception& e) { std::fprintf(stderr, "%s\n", e.what()); return 1; } }
