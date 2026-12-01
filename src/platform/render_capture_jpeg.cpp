#include "platform/render_capture.hpp"

#include <csetjmp>
#include <cstdio>
#include <limits>
#include <new>
#include <jpeglib.h>

namespace outrun::platform {
namespace {
// Keep mutable error state outside the setjmp stack frame. libjpeg errors must
// return to the caller instead of terminating a running game.
struct JpegCapture {
    jpeg_compress_struct codec{};
    jpeg_error_mgr error{};
    std::jmp_buf jump;
    char output_buffer[64u << 10];
};
void jpeg_capture_error(j_common_ptr codec) {
    auto* capture = static_cast<JpegCapture*>(codec->client_data);
    std::longjmp(capture->jump, 1);
}
}

bool write_capture_jpeg(const std::string& path, std::uint32_t width,
    std::uint32_t height, const std::uint8_t* rgba, std::size_t bytes,
    std::size_t pitch) {
    if (path.empty() || !rgba || !width || !height || width > 16384u || height > 16384u ||
        pitch < std::size_t(width) * 4u || height > std::numeric_limits<std::size_t>::max() / pitch ||
        bytes < std::size_t(height) * pitch) return false;
    auto* capture = new(std::nothrow) JpegCapture{};
    if (!capture) return false;
    auto* file = std::fopen(path.c_str(), "wb");
    if (!file) { delete capture; return false; }
    // Group libjpeg's small destination writes before calling the SD driver.
    // The buffer stays alive through fclose, including the error path.
    if (std::setvbuf(file, capture->output_buffer, _IOFBF, sizeof capture->output_buffer)) {
        std::fclose(file); std::remove(path.c_str()); delete capture; return false;
    }
    capture->codec.err = jpeg_std_error(&capture->error);
    capture->error.error_exit = jpeg_capture_error;
    capture->codec.client_data = capture;
    if (setjmp(capture->jump)) {
        jpeg_destroy_compress(&capture->codec);
        std::fclose(file);
        std::remove(path.c_str());
        delete capture;
        return false;
    }
    jpeg_create_compress(&capture->codec);
    jpeg_stdio_dest(&capture->codec, file);
    capture->codec.image_width = width;
    capture->codec.image_height = height;
    capture->codec.input_components = 4;
    capture->codec.in_color_space = JCS_EXT_RGBX;
    jpeg_set_defaults(&capture->codec);
    jpeg_set_quality(&capture->codec, 85, TRUE);
    capture->codec.dct_method = JDCT_FASTEST;
    capture->codec.optimize_coding = FALSE;
    jpeg_start_compress(&capture->codec, TRUE);
    // libjpeg-turbo consumes RGBA rows directly. No second full-size RGB image,
    // resampling, progressive pass, or optimized-Huffman pass is needed.
    while (capture->codec.next_scanline < height) {
        auto* row = const_cast<JSAMPLE*>(rgba + std::size_t(capture->codec.next_scanline) * pitch);
        jpeg_write_scanlines(&capture->codec, &row, 1);
    }
    jpeg_finish_compress(&capture->codec);
    jpeg_destroy_compress(&capture->codec);
    const bool ok = std::fclose(file) == 0;
    if (!ok) std::remove(path.c_str());
    delete capture;
    return ok;
}
}
