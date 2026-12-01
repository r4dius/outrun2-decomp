#pragma once
#include <cstdint>

namespace outrun::enhancements {
// Dlss: NVIDIA DLSS Super Resolution, the adapter of a port that registers it (set_fsr_versions).
// MetalFx: Apple MetalFX spatial upscaling (macOS): no history, no sharpening, no Native AA preset.
enum class FsrVersion : std::uint8_t { Off, Fsr31, Fsr4Int8, Dlss, MetalFx };
enum class FsrQuality : std::uint8_t { NativeAA, Quality, Balanced, Performance, UltraPerformance };
struct FsrSettings {
    FsrVersion version{FsrVersion::Off};
    FsrQuality quality{FsrQuality::Quality};
    bool sharpening{true};
    float sharpness{0.2f};
    // Explicit neural processing limit; final display/UI resolution stays unchanged.
    // Zero runs the archived Quality network at the full selected output size.
    std::uint32_t fsr4_max_height{1080};
    bool frame_generation{};
    // Frames shown per rendered frame with frame generation: 2 (FSR 3.1, DLSS), 3 or 4 (DLSS
    // multi frame generation); the frame rate is then 60 times it.
    std::uint8_t frame_generation_factor{2};
};
}
