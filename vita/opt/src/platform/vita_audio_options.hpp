#pragma once
// PS Vita (vita/opt): the audio rows of ENHANCEMENTS > GRAPHICS (live, saved to options.ini).
//   AUDIO  Full (default) / No music (no BGM file read, decoded or mixed) / Off (nothing mixed: the
//          mixer thread only advances the playing voices' positions, so voices still end on time;
//          the output plays silence)  -- options.ini vita_audio=full|nomusic|off
//   MUSIC  PC (the retail Sound/*.ogg, Ogg Vorbis) / PSP (the PSP version's ATRAC3 tracks read from
//          ALL.PSP: \MUSIC\<name>.AT3, same order as the PC table 771AD8; a track the PSP lacks,
//          SEGA441, and a missing archive play the PC file)  -- options.ini vita_music=pc|psp
// A change applies at once: the mixer thread stops the music, or plays the last requested track
// again from its start with the new source.
#include <cstdint>
#include <string>
#include <vector>

namespace outrun::platform {
enum class VitaAudioMode : std::uint8_t { Full, NoMusic, Off };
enum class VitaMusicSource : std::uint8_t { Pc, Psp };
VitaAudioMode vita_audio_mode();
void set_vita_audio_mode(VitaAudioMode);
VitaMusicSource vita_music_source();
void set_vita_music_source(VitaMusicSource);
// Bumped by every change: the mixer thread compares it with the generation it last applied.
unsigned vita_audio_generation();
// Reads vita_audio / vita_music from options.ini (boot) and opens the PSP archive for the music
// (data_root/ALL.PSP, or options.ini psp_archive as the stage renderer reads it).
void vita_audio_options_configure(const std::string& data_root,const std::string& options_ini);
const char* vita_audio_mode_key(VitaAudioMode);
const char* vita_music_source_key(VitaMusicSource);
// The PSP track of PC table index `track` (nullptr: the PSP has none).
const char* vita_psp_music_name(unsigned track);
bool vita_psp_music_available(unsigned track);
// Thread-safe read of the PSP track's RIFF file (the music loader thread).
bool vita_psp_music_read(unsigned track,std::vector<std::uint8_t>& bytes,std::string& error);
}
