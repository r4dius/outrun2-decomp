#pragma once
#include "platform/loader_asset_pack.hpp"
#include "platform/file_read_request.hpp"
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace outrun::platform {
struct RetailWorldFileCache;

// r151: the PC installation is the source of truth.  This store resolves the
// same resource-id/mode pairs that the original async loader uses, but reads
// the retail files lazily from disk.  Generated renderer caches are separate
// and are never treated as game resources.
struct RetailAssetStore {
    RetailAssetStore()=default;
    RetailAssetStore(const RetailAssetStore&);
    RetailAssetStore& operator=(const RetailAssetStore&);
    RetailAssetStore(RetailAssetStore&&) noexcept=default;
    RetailAssetStore& operator=(RetailAssetStore&&) noexcept=default;
    std::string root;
    // Explicit resolved per-game user directory for optional port-owned assets.
    std::string optional_asset_root;
    std::map<std::uint64_t,LoaderAssetRecord> loader_cache;
    std::map<std::string,std::vector<std::uint8_t>> path_cache;
    std::uint32_t file_reads{};
    std::uint64_t bytes_read{};
    std::uint32_t cache_hits{};
    // Copied stores receive a fresh coordinator; moves transfer its owned
    // requests with the cache nodes their checksums describe.
    std::shared_ptr<RetailWorldFileCache> world_file_cache;
};

bool retail_asset_store_open(RetailAssetStore& store,const std::string& root,
                             std::string* error=nullptr);
bool retail_asset_store_is_game_root(const std::string& root);

const LoaderAssetRecord* retail_asset_lookup(RetailAssetStore& store,
                                              std::uint32_t resource_id,
                                              std::uint32_t request_mode,
                                              std::string* error=nullptr);

// guest_path is a PC path such as "\\OCP\\foo.sz".  The payload is read from
// the retail tree and cached by normalized relative path.  If inflate_sz is
// true, exactly one zlib stream is decoded with a 128 MiB output cap.
const std::vector<std::uint8_t>* retail_asset_guest_path(
    RetailAssetStore& store,const std::string& guest_path,bool inflate_sz,
    std::string* error=nullptr);

bool retail_asset_read_relative(RetailAssetStore& store,const std::string& relative,
                                std::vector<std::uint8_t>& bytes,
                                std::size_t max_bytes=128u*1024u*1024u,
                                std::string* error=nullptr);
bool retail_asset_read_relative_inflated(RetailAssetStore& store,
                                         const std::string& relative,
                                         std::vector<std::uint8_t>& bytes,
                                         std::size_t max_bytes=128u*1024u*1024u,
                                         std::string* error=nullptr);
// One complete zlib stream (a retail .sz archive) with a 128 MiB cap.
bool retail_asset_inflate_sz(const std::vector<std::uint8_t>& input,std::vector<std::uint8_t>& output,
                             std::string* error=nullptr);
std::string retail_asset_path(const RetailAssetStore& store,
                              const std::string& relative);

// One pending pathname/result shared by this service's callers, as in the
// original asynchronous open queue. The request owns a copy of the asset root;
// jobs never retain a host or RetailAssetStore reference. Calls are serialized
// by the game thread. Accepted descriptors have independent read lifetimes.
class RetailFileOpener {
public:
    explicit RetailFileOpener(const RetailAssetStore& store);
    RetailFileOpener(const RetailFileOpener&)=delete;
    RetailFileOpener& operator=(const RetailFileOpener&)=delete;
    int poll_open(const std::string& guest_path,OpenedReadFile& file,std::string& error);
private:
    struct PendingOpen;
    std::string root_;
    std::shared_ptr<PendingOpen> pending_;
};

// Port: a retail .sz read and inflated off the game thread, as the PC 448AD0
// requests load in the background. The path is resolved on the calling
// thread; the worker only reads and inflates.
struct RetailBackgroundRead {
    std::string guest_path,path;
    std::vector<std::uint8_t> bytes;
    std::string error;
    bool inflate{true},ok{};
    std::atomic<bool> done{false};
    unsigned models_generation{};   // port: MODELS (arcade_models_generation) when the read was asked
};
std::shared_ptr<RetailBackgroundRead> retail_asset_guest_path_async(const RetailAssetStore& store,const std::string& guest_path,bool inflate_sz=true);
// START requests that already have a loader record or no retail path stay on
// the ordinary lookup path. New retail reads can be admitted and polled later.
std::shared_ptr<RetailBackgroundRead> retail_asset_loader_read_async(const RetailAssetStore& store,std::uint32_t id,std::uint32_t mode);
const LoaderAssetRecord* retail_asset_publish_loader_read(RetailAssetStore& store,std::uint32_t id,std::uint32_t mode,RetailBackgroundRead& read);
void retail_asset_wait(RetailBackgroundRead& read);
// Port (enhancements/arcade_models.hpp, MODELS switched in a race): the cached files MODELS changes
// (models *_pmt.sz, course section lists cs_*_bin.sz), read again with the current choice on any
// thread (retail_asset_read_model_file: a store of its own on `root`), then put in place of the cached
// bytes on the game thread (the vectors kept: pointers the game holds stay valid). Without it a later
// load took the cached file of the earlier choice.
struct RetailModelFile {
    bool loader{};std::uint64_t loader_key{};   // a loader record (retail_asset_lookup), else the path cache
    std::string cache_key;                      // the path cache key ("I:" / "R:" + path)
    std::string relative;bool inflate{};
    std::vector<std::uint8_t> bytes;bool ok{};
};
std::vector<RetailModelFile> retail_asset_model_files(const RetailAssetStore& store);
void retail_asset_read_model_file(const std::string& root,RetailModelFile& file);
void retail_asset_replace_model_files(RetailAssetStore& store,std::vector<RetailModelFile>& files);
// The cached bytes of a guest path, without reading it (null when not read yet).
const std::vector<std::uint8_t>* retail_asset_cached(const RetailAssetStore& store,const std::string& guest_path,bool inflate_sz);
// Drops a guest path's cached bytes (a caller that copied them and holds no pointer into them: a read
// prefetched for one use); a later read reads the file again.
void retail_asset_uncache(RetailAssetStore& store,const std::string& guest_path,bool inflate_sz);
// Port enhancement (enhancements/xbox_stages.hpp): drops every cached file of a stage folder
// ("Stage/LAKE/", any case) and the reads asked for them (its content changed).
void retail_asset_forget_folder(RetailAssetStore& store,const std::string& folder);
// Whether the retail tree has a guest path's file (no read).
bool retail_asset_exists(const RetailAssetStore& store,const std::string& guest_path);
// Port: a guest path the game will read soon, read (and inflated) ahead on a worker; the read the game
// makes then takes its bytes (the same ones). Nothing on the Vita.
void retail_asset_read_ahead(const RetailAssetStore& store,const std::string& guest_path,bool inflate_sz=true);
// Port: a loader resource's model inflated (a bank to install): the read-ahead's bytes when it read them
// (a loader's raw read of a *_pmt.sz model asks for them), else retail_asset_lookup's record inflated here.
// shared: a copy kept in the path cache too (a model also read inflated by its path, retail_asset_guest_path).
bool retail_asset_lookup_inflated(RetailAssetStore& store,std::uint32_t resource_id,std::uint32_t request_mode,
                                  std::vector<std::uint8_t>& pmt,bool shared=false);
// Waits for the read, then stores it in the store's path cache (the game
// thread only); a later retail_asset_guest_path(..., inflate) returns it.
const std::vector<std::uint8_t>* retail_asset_cache_read(RetailAssetStore& store,RetailBackgroundRead& read);
// The worker thread: the platform starts it on its own thread (the Switch on
// core 1); unset, a std::thread. Synchronous (the default: every platform
// that does not turn the reads on, and the host runner, whose checks need
// the same frames every run) reads at once on the calling thread.
void retail_asset_set_background_spawner(std::function<void(std::function<void()>)> spawn);
// The game is quitting: the worker returns after its current job (the rest are dropped), so the
// platform can join its thread (the Switch: its .bss stack must be unmapped before hbl unloads the NRO).
void retail_asset_background_stop();
// A job on the background reader (in order after the reads queued before it; run here when reads are synchronous).
void retail_asset_background_job(std::function<void()> job);
void retail_asset_set_background_synchronous(bool synchronous);
bool retail_asset_background_synchronous();

} // namespace outrun::platform
