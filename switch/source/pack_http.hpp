#pragma once
namespace outrun::switch_runtime {
// DOWNLOAD PACK's transfers (enhancements/pack_download.hpp) through the console's ssl service.
void pack_http_install();
void pack_http_shutdown();   // the ssl service closed (the game is quitting)
}
