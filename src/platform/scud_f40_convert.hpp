#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace outrun::platform {
// One-time, asset-only conversion. Only the required verified ROM chips are read.
bool convert_scud_f40(const std::string& rom_zip,const std::vector<std::uint8_t>& donor_sz,
                      std::vector<std::uint8_t>& output_sz,std::string& error);
}
