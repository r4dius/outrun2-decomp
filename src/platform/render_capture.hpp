#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
namespace outrun::platform {
// The backend consumes this on its render thread. Input/network callbacks only request it.
void request_render_capture();
bool take_render_capture_request();
void render_capture_result(bool saved);
int take_render_capture_result(); // 0 none, 1 saved, -1 failed
// Explicit destination; no cwd changes or fallback directories. Screenshots are opaque RGBA.
bool write_capture_png(const std::string& path,std::uint32_t width,std::uint32_t height,
    const std::uint8_t* rgba,std::size_t bytes,std::size_t pitch);
// The JPEG implementation requires libjpeg-turbo. It encodes padded RGBA rows
// directly at their original dimensions, with bounded scanline working memory.
bool write_capture_jpeg(const std::string& path,std::uint32_t width,std::uint32_t height,
    const std::uint8_t* rgba,std::size_t bytes,std::size_t pitch);
}
