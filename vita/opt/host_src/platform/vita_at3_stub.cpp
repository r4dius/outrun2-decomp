// host_nro check build (host_tree.sh) and ARM bench: the PSP ATRAC3 music decoder without FFmpeg.
// The bench plays the PC music path; a PSP track request reports that no decoder is built in.
#include "platform/vita_at3_decoder.hpp"
namespace outrun::platform {
struct VitaAt3Decoder::Codec {};
VitaAt3Decoder::VitaAt3Decoder()=default;
VitaAt3Decoder::~VitaAt3Decoder(){close_codec();}
bool VitaAt3Decoder::probe(const std::vector<std::uint8_t>&){return false;}
bool VitaAt3Decoder::open(std::vector<std::uint8_t>,std::string& error){error="ATRAC3: no decoder in the ARM bench";return false;}
VitaAt3Decoder::Result VitaAt3Decoder::decode(std::vector<std::int16_t>&,std::string& error){error="ATRAC3: no decoder";return Result::Error;}
void VitaAt3Decoder::rewind(){}
void VitaAt3Decoder::close_codec(){}
bool VitaAt3Decoder::open_codec(std::string& error){error="ATRAC3: no decoder";return false;}
}
