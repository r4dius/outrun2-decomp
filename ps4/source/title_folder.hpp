#pragma once
#include <string>
namespace outrun::ps4_runtime {
// The title's one folder. A folder install mounts it writable at /app0. A pkg
// install mounts the package read-only at /app0, and the game data cannot be in
// it: the title then uses /data/OutRun2006 (a PS4 homebrew's own folder in
// /data, as /data/GoldHEN), the same layout (platform/game_folder.hpp): what
// the game writes at the root, the Steam game in pc/, arcade/, cache/.
const std::string& title_directory();
}
