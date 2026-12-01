#pragma once
// Port enhancement music_wav (tweaks.hpp, menu CUSTOM MUSIC): a track of the 771AD8 table played from the
// player's Sound/<name>.flac or Sound/<name>.wav (a full-length Rush a Difficulty 1989, or any replacement).
// The hooks (music-wav.patch) are read_sound_file (game_host) and MusicStream (music_stream.cpp), which
// decodes the file here (WAVE) or in music_flac.cpp (FLAC) next to Ogg Vorbis.
#include "enhancements/config.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace outrun::enhancements {
// A RIFF WAVE file's PCM: 16 / 24-bit integer or 32-bit float, mono or stereo, 8..192 kHz.
struct WavInfo { std::uint32_t rate{},channels{},bits{},format{}; std::size_t data{},size{}; };
bool music_wav_parse(const std::vector<std::uint8_t>& file,WavInfo& out);
// Up to `frames` frames from the data byte offset `at`, appended as interleaved stereo 16-bit;
// returns the offset after them.
std::size_t music_wav_decode(const std::vector<std::uint8_t>& file,const WavInfo&,std::size_t at,std::size_t frames,
                             std::vector<std::int16_t>& out);
// "name.ogg" -> {"name.flac", "name.wav"} (the order they are tried) with the key on; empty otherwise
// (or for another extension).
std::vector<std::string> music_custom_names(const std::string& track);
#if !OR2_ENHANCEMENTS
// The original game: the .ogg tracks only.
inline bool music_wav_parse(const std::vector<std::uint8_t>&,WavInfo&){return false;}
inline std::size_t music_wav_decode(const std::vector<std::uint8_t>&,const WavInfo&,std::size_t,std::size_t,std::vector<std::int16_t>&){return 0;}
inline std::vector<std::string> music_custom_names(const std::string&){return {};}
#endif
}
