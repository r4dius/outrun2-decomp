#pragma once
// Port enhancement music_wav (tweaks.hpp, menu CUSTOM MUSIC): a track of the 771AD8 table played from
// the player's Sound/<name>.flac (OutRun2006Tweaks' FLAC music). A native FLAC decoder: fixed, LPC,
// constant and verbatim subframes, stereo decorrelation, 4..32-bit samples; mono or stereo only.
// MusicStream (music_stream.cpp) decodes one frame per refill.
#include "enhancements/config.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace outrun::enhancements {
// STREAMINFO and the byte range of the frames ([first, size)).
struct FlacInfo { std::uint32_t rate{},channels{},bits{}; std::uint64_t samples{}; std::size_t first{},size{}; };
bool music_flac_parse(const std::vector<std::uint8_t>& file,FlacInfo& out);
// The frame at byte offset `at` (or the next valid one), appended as interleaved stereo 16-bit;
// returns the offset after it, `info.size` at the end of the file.
std::size_t music_flac_decode(const std::vector<std::uint8_t>& file,const FlacInfo& info,std::size_t at,
                              std::vector<std::int16_t>& out);
#if !OR2_ENHANCEMENTS
// The original game: the .ogg tracks only.
inline bool music_flac_parse(const std::vector<std::uint8_t>&,FlacInfo&){return false;}
inline std::size_t music_flac_decode(const std::vector<std::uint8_t>&,const FlacInfo& info,std::size_t,std::vector<std::int16_t>&){return info.size;}
#endif
}
