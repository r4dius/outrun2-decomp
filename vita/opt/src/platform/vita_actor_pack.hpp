#pragma once
#include <cstdint>
#include <string>
namespace outrun::platform {
class PcRaceMemory;
// Startup-owned state. All model choices are fixed until the next launch, so
// caches, draw tables and resource contents always use the same asset family.
bool vita_actor_configure(const std::string& root,const std::string& home,std::string& message);
std::string vita_actor_path(const std::string& root,const std::string& relative);
const std::uint8_t* vita_actor_player_layout(unsigned model,const std::uint8_t* original);
void vita_actor_car_tables(PcRaceMemory& memory);
std::uint32_t vita_actor_hand(std::uint32_t handle);
std::uint32_t vita_actor_cube(std::uint32_t token);
bool vita_actor_colour(std::uint32_t list,std::uint32_t key,std::uint32_t index,std::uint32_t& alternate,bool& handled);
}
