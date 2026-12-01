#pragma once
// Port enhancement (not in the PC game): HD packs downloaded from the ENHANCEMENTS menu
// (GRAPHICS > HD PACK, the "(download)" values). The packs offered are listed in <launch folder>/hd_packs.txt (beside
// options.ini, written with the known packs when missing), one "name = url" line each:
//   url        a .zip file over HTTPS (redirects followed)
//   github:owner/repo   the first .zip of that repository's latest release
// A pack is downloaded to packs/<name>.tmp.zip and renamed packs/<name>.zip when complete: it is
// not unpacked (HD GUI is 318 MB zipped, 3.2 GB of DDS unpacked: the PS5's storage took minutes to
// write it), texture_packs.hpp reads its files from the zip. HD PACK then lists and takes it. The transfer is the platform's (pack_download_set_http): without
// one HD PACK offers no download.
#include "enhancements/config.hpp"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace outrun::enhancements {
// A platform's HTTPS GET: the body handed to `sink` as it comes (false from it: stop), `total` the
// Content-Length (0 unknown). True only for a complete 200 answer; `error` says why otherwise.
using PackHttpSink=std::function<bool(const std::uint8_t* data,std::size_t size,std::uint64_t total)>;
using PackHttpGet=bool(*)(const std::string& url,const PackHttpSink& sink,std::string& error);
// A pack's zip (stored / deflated entries, no zip64): its files (folders left out, names checked
// to stay inside it); false and `error` on any failure.
struct PackZipEntry { std::string name;std::uint32_t method{},crc{},packed{},size{},local{}; };
bool pack_zip_list(const std::string& zip,std::vector<PackZipEntry>& entries,std::string& error);
// One entry's bytes, its CRC checked; empty on any failure. Any thread.
std::vector<std::uint8_t> pack_zip_read(const std::string& zip,const PackZipEntry& entry);
// The one folder holding every entry ("My Pack/"), "" when there is none or it is textures/ or load/.
std::string pack_zip_top(const std::vector<PackZipEntry>& entries);
// Unpacks `zip` into `dir` (that top folder taken off); false and `error` on any failure.
// `progress(done, total)` (KiB) after each entry.
bool pack_unzip(const std::string& zip,const std::string& dir,std::string& error,
                const std::function<void(std::size_t,std::size_t)>& progress={});
struct PackListEntry { std::string name,url; };
// The same pack: names equal without case and without a " by <author>" (a pack installed by hand
// as "HD GUI" is hd_packs.txt's "HD GUI by envido32").
bool pack_same(const std::string& a,const std::string& b);
// hd_packs.txt's lines ("name = url"; # comments), names checked as hd_pack values.
std::vector<PackListEntry> pack_list_parse(const std::string& text);
// The known packs, hd_packs.txt's first content.
const char* pack_list_default();
#if OR2_ENHANCEMENTS
void pack_download_set_http(PackHttpGet get);
// The listed packs not in packs/ yet (none without a platform transfer): HD PACK's "(download)" values.
std::vector<std::string> pack_download_missing();
// hd_packs.txt's packs, in its order (installed or not).
std::vector<std::string> pack_download_listed();
// The download in progress ("HD GUI 45%"), else the last one's failure, else "".
std::string pack_download_status();
bool pack_download_busy();
void pack_download_clear_result();
// That listed pack's download starts on a thread (one at a time).
bool pack_download_start(const std::string& name);
// Waiting for the download in progress to end (asked during it).
bool pack_download_queued(const std::string& name);
// Game thread, each frame: a finished download is listed and chosen in HD PACK (saved in options.ini).
void pack_download_poll();
// The HD PACK window's state icons, drawn here (32x32 A8R8G8B8 DDS, white on transparent, tinted
// by the row's text colour): 1 a check (the pack in use), 2 a down arrow (to download).
// The font bank loads them after its own textures (sprite_2d_runtime.cpp), as the RESET button.
std::vector<std::uint8_t> pack_icon_dds(int icon);
void set_pack_icon_token(int icon,std::uint32_t token);   // the texture's index in the font bank; 0: none
std::uint32_t pack_icon_token(int icon);
#else
inline void pack_download_set_http(PackHttpGet){}
inline std::vector<std::string> pack_download_missing(){return {};}
inline std::vector<std::string> pack_download_listed(){return {};}
inline std::string pack_download_status(){return {};}
inline bool pack_download_busy(){return false;}
inline void pack_download_clear_result(){}
inline bool pack_download_start(const std::string&){return false;}
inline bool pack_download_queued(const std::string&){return false;}
inline void pack_download_poll(){}
inline std::vector<std::uint8_t> pack_icon_dds(int){return {};}
inline void set_pack_icon_token(int,std::uint32_t){}
inline std::uint32_t pack_icon_token(int){return 0;}
#endif
}
