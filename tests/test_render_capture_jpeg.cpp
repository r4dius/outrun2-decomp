#include "platform/render_capture.hpp"
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <vector>
#include <jpeglib.h>
#if defined(__unix__) && !defined(__SWITCH__)
#include <csignal>
#include <sys/resource.h>
#endif

int main(int argc, char** argv) { try {
    unsigned checks = 0;
    auto check = [&](bool value) { ++checks; if (!value) throw std::runtime_error("JPEG capture regression"); };
    check(argc == 2);
    const std::string path = argv[1];
    constexpr unsigned Width = 67, Height = 37, Pitch = Width * 4 + 20;
    std::vector<std::uint8_t> pixels(Pitch * Height, 231);
    for (unsigned y = 0; y < Height; ++y) for (unsigned x = 0; x < Width; ++x) {
        auto* p = pixels.data() + y * Pitch + x * 4;
        p[0] = 20 + x * 2; p[1] = 40 + y * 3; p[2] = 180 - x; p[3] = (x + y) & 255;
    }
    using outrun::platform::write_capture_jpeg;
    check(!write_capture_jpeg(path, Width, Height, pixels.data(), pixels.size() - 1, Pitch));
    check(!write_capture_jpeg(path, Width, Height, pixels.data(), pixels.size(), Width * 4 - 1));
    check(!write_capture_jpeg(path, 0, Height, pixels.data(), pixels.size(), Pitch));
    check(!write_capture_jpeg(path + "/missing/image.jpg", Width, Height, pixels.data(), pixels.size(), Pitch));
    check(write_capture_jpeg(path, Width, Height, pixels.data(), pixels.size(), Pitch));
    auto* file = std::fopen(path.c_str(), "rb"); check(file != nullptr);
    jpeg_decompress_struct codec{}; jpeg_error_mgr error{};
    codec.err = jpeg_std_error(&error); jpeg_create_decompress(&codec);
    jpeg_stdio_src(&codec, file); check(jpeg_read_header(&codec, TRUE) == JPEG_HEADER_OK);
    check(codec.image_width == Width && codec.image_height == Height);
    codec.out_color_space = JCS_RGB; jpeg_start_decompress(&codec);
    check(codec.output_width == Width && codec.output_height == Height && codec.output_components == 3);
    std::vector<std::uint8_t> decoded(Width * Height * 3);
    while (codec.output_scanline < Height) {
        auto* row = decoded.data() + codec.output_scanline * Width * 3;
        check(jpeg_read_scanlines(&codec, &row, 1) == 1);
    }
    jpeg_finish_decompress(&codec); jpeg_destroy_decompress(&codec); std::fclose(file);
    double total_error = 0;
    for (unsigned y = 0; y < Height; ++y) for (unsigned x = 0; x < Width; ++x) for (unsigned c = 0; c < 3; ++c) {
        const auto delta = std::abs(int(decoded[(y * Width + x) * 3 + c]) - int(pixels[y * Pitch + x * 4 + c]));
        check(delta <= 15); total_error += delta;
    }
    check(total_error / (Width * Height * 3) < 3);
    check(std::remove(path.c_str()) == 0);
#if defined(__unix__) && !defined(__SWITCH__)
    // Exercise libjpeg's error callback on a short write, not just fopen failure.
    rlimit previous{}, limited{};
    check(getrlimit(RLIMIT_FSIZE, &previous) == 0);
    limited = previous; limited.rlim_cur = 512;
    const auto previous_signal = std::signal(SIGXFSZ, SIG_IGN);
    check(setrlimit(RLIMIT_FSIZE, &limited) == 0);
    const bool short_write = write_capture_jpeg(path, Width, Height, pixels.data(), pixels.size(), Pitch);
    const int restored = setrlimit(RLIMIT_FSIZE, &previous);
    std::signal(SIGXFSZ, previous_signal);
    check(restored == 0 && !short_write);
    auto* partial = std::fopen(path.c_str(), "rb");
    check(partial == nullptr);
    if (partial) std::fclose(partial);
#endif
    std::printf("JPEG capture: %u dimensions, padded-row, orientation, RGB and failure checks passed\n", checks);
    return 0;
} catch (const std::exception& e) { std::fprintf(stderr, "%s\n", e.what()); return 1; } }
