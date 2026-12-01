#pragma once
// LOG FILE through a background writer (switch_async_log.cpp): stdout/stderr lines never touch
// the SD card on the game threads.
#include <string>
namespace outrun::switch_runtime {
// An empty path enables live output without an SD file.
bool switch_async_log_start(const std::string& path);
// Takes ownership of the nonblocking socket. Replaces/closes the old one under
// the writer lock; stdout descriptors and the SD file are never redirected.
void switch_async_log_live_socket(int socket);
void switch_async_log_drain();   // before an exit: writes the lines still waiting
void switch_async_log_stop();    // join the writer before returning to the Homebrew Menu
}
