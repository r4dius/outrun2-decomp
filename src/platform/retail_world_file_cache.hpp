#pragma once
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>
namespace outrun::platform {
struct RetailBackgroundRead;
// Game-thread coordinator owned by one asset store. Worker jobs retain only
// their independent read request, never this cache or the store.
struct RetailWorldFileCache {
    struct Checksum { unsigned models_generation{};std::uint32_t value{}; };
    std::map<std::string,std::shared_ptr<RetailBackgroundRead>> reads;
    std::map<const std::vector<std::uint8_t>*,Checksum> checksums;
};
}
