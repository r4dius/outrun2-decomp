#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace outrun::platform {
// One-time, asset-only conversion. Only the required verified ROM chips are read.
bool convert_scud_f40(const std::string& rom_zip,const std::vector<std::uint8_t>& donor_sz,
                      std::vector<std::uint8_t>& output_sz,std::string& error);
// True when archive_sz holds exactly what this build's conversion writes (CRC-32 of the inflated payload): an
// archive converted by an older build is converted again.
bool scud_f40_archive_current(const std::vector<std::uint8_t>& archive_sz);
}
