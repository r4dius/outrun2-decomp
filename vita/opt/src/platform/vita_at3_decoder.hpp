#pragma once
// PS Vita (vita/opt): the PSP version's streamed music, ATRAC3 in RIFF WAVE (format tag 0x270,
// 44.1 kHz stereo, 192-byte joint-stereo blocks of 1024 samples), decoded with FFmpeg's atrac3
// decoder. The 'fact' chunk holds the playable length and the encoder delay to skip (the 'smpl'
// loop of every PSP track is exactly that range: the whole track).
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace outrun::platform {
class VitaAt3Decoder {
public:
    VitaAt3Decoder();
    ~VitaAt3Decoder();
    VitaAt3Decoder(const VitaAt3Decoder&)=delete;
    VitaAt3Decoder& operator=(const VitaAt3Decoder&)=delete;
    // A RIFF WAVE whose format tag is 0x270 (ATRAC3).
    static bool probe(const std::vector<std::uint8_t>& file);
    // Takes the whole file. False with the reason for an unsupported layout or no decoder.
    bool open(std::vector<std::uint8_t> file,std::string& error);
    enum class Result { Data, End, Error };
    // Appends the next block's frames (interleaved stereo S16, up to 1024) to out.
    Result decode(std::vector<std::int16_t>& out,std::string& error);
    void rewind();   // back to the first playable sample
    std::uint32_t rate()const{return rate_;}
    std::uint32_t channels()const{return channels_;}
    std::uint64_t total_samples()const{return total_;}
private:
    std::vector<std::uint8_t> file_;
    std::size_t data_at_{},data_size_{},block_{},next_{};
    std::uint32_t rate_{},channels_{};
    std::uint64_t total_{},skip_{},decoded_{},emitted_{};
    struct Codec;
    Codec* codec_{};
    void close_codec();
    bool open_codec(std::string& error);
};
}
