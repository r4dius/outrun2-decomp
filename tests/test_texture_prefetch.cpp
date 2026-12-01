// Synthetic PMT and texture pack: required uploads keep working, while the
// alternate version for a possible later settings switch stays off race frames.
#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/retail_asset_store.hpp"
#include "enhancements/texture_packs.hpp"
#include "enhancements/arcade_models.hpp"
#include "enhancements/tweaks.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <cstdio>
#include <stdexcept>
#include <atomic>
#include <thread>
using namespace outrun;
namespace {
unsigned checks{};
void check(bool b,const char* s){++checks;if(!b)throw std::runtime_error(s);}
struct Device:platform::PcSoftD3D9Device {
 unsigned uploads{};
 Device():PcSoftD3D9Device(16,16){}
 std::uint32_t create_texture_from_file(const platform::PcTextureFileRequest& r)override{
  ++uploads;return PcSoftD3D9Device::create_texture_from_file(r);
 }
};
}
int main(){try{
 namespace fs=std::filesystem;
 const auto root=fs::temp_directory_path()/("or2-prefetch-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 fs::create_directories(root/"textures/arcade");
 std::vector<std::uint8_t> dds(136);driving::Bytes d(dds.data(),dds.size());
 d.put32(0,0x20534444);d.put32(4,124);d.put32(8,0x81007);d.put32(12,4);d.put32(16,4);d.put32(20,8);
 d.put32(28,1);d.put32(76,32);d.put32(80,4);d.put32(84,0x31545844);d.put32(108,0x1000);d.put16(128,0xf800);
#if OR2_ENHANCEMENTS
 const auto name=enhancements::texture_pack_name(enhancements::xxh32(dds.data(),dds.size()),4,4);
#else
 const std::string name="alternate.dds";
#endif
 auto alternate=dds;alternate[128]=0xe0;alternate[129]=0x07;
 {std::ofstream out(root/"textures/arcade"/name,std::ios::binary);out.write(reinterpret_cast<const char*>(alternate.data()),alternate.size());}
 enhancements::tweaks_load((root/"options.ini").string());
 enhancements::set_tweak(enhancements::Tweak::ArcadeTextures,false);
 enhancements::texture_packs_set_root(root.string());platform::retail_asset_set_background_synchronous(false);
 check(enhancements::arcade_textures_available()==bool(OR2_ENHANCEMENTS),"alternate pack discovery follows the build capability");
 std::vector<std::uint8_t> pmt(16+64+dds.size());driving::Bytes bytes(pmt.data(),pmt.size());
 bytes.put32(8,64);bytes.put32(12,dds.size());bytes.put32(16+8,1);bytes.put32(16+0x2c+0x10,8);
 std::copy(dds.begin(),dds.end(),pmt.begin()+16+64);
 {
  Device device;platform::PcSceneRenderer scene(device);std::string error;
  check(scene.queue_bank(0x300,std::move(pmt),error),"required bank queues");
  for(unsigned i=0;i<4&&scene.bank_queued(0x300);++i)scene.step_banks(1000.,false);
  check(!scene.bank_queued(0x300)&&scene.bank_resources(0x300),"required bank completes with optional preparation disabled");
  check(device.uploads==1,"required current-version texture uploads normally");
  for(unsigned i=0;i<120;++i)scene.step_banks(1000.,false);
  check(device.uploads==1,"120 racing frames create no unused alternate textures");
  scene.step_banks(1000.,true);
  check(device.uploads==(OR2_ENHANCEMENTS?2u:1u),"optional preparation follows the build capability outside racing frames");
  check(device.errors.empty(),"bank upload and deferred preparation leave no device errors");
 }
#if OR2_ENHANCEMENTS
 // A queued lookup keeps its original index while the game publishes other packs. The reader
 // deliberately overlaps repeated switches; consulting a mutable global map is not permitted.
 const auto a=root/"snapshots/a",b=root/"snapshots/b";
 for(const auto& dir:{a,b}){
  fs::create_directories(dir/"textures/load");
  {std::ofstream opts(dir/"options.ini");opts<<"hd_pack_compress=0\n";}
  const auto& pixels=dir==a?dds:alternate;
  std::ofstream out(dir/"textures/load"/name,std::ios::binary);out.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());
 }
 enhancements::tweaks_load((a/"options.ini").string());enhancements::texture_packs_set_root(a.string());
 const auto old_index=enhancements::texture_pack_snapshot();
 enhancements::texture_packs_set_root(b.string());
 const auto new_index=enhancements::texture_pack_snapshot();
 auto read=[&](const enhancements::TexturePackSnapshotPtr& index){return enhancements::texture_pack_find(index,"test",0,dds.data(),dds.size(),nullptr);};
 const auto old_hit=read(old_index),new_hit=read(new_index);
 check(old_hit&&old_hit->dds==dds,"old queued index retains the first pack after a switch");
 check(new_hit&&new_hit->dds==alternate,"new queued index uses the replacement pack");
 std::atomic<bool> start{false},ok{true};
 std::thread reader([&]{
  while(!start.load())std::this_thread::yield();
  for(unsigned i=0;i<100;++i){const auto hit=read(old_index);if(!hit||hit->dds!=dds)ok=false;}
 });
 start=true;
 for(unsigned i=0;i<30;++i)enhancements::texture_packs_set_root((i&1?a:b).string());
 reader.join();check(ok.load(),"worker lookup is stable during concurrent pack publication");
 // Homebrew exit must join idle workers, not leave detached stacks mapped in the loader's process.
 fs::create_directories(root/"arcade");
 {std::ofstream marker(root/"arcade/cs_cs_palm_xmt.gz",std::ios::binary);marker.put('\0');}
 enhancements::texture_packs_set_root(root.string());
 std::atomic<unsigned> worker_starts{0};
 enhancements::arcade_set_worker_setup([&]{++worker_starts;});
 enhancements::arcade_prefetch_textures("shutdown_pmt.sz",std::vector<std::uint8_t>(16),false);
 const auto until=std::chrono::steady_clock::now()+std::chrono::seconds(2);
 while(!worker_starts&&std::chrono::steady_clock::now()<until)std::this_thread::yield();
 check(worker_starts==1,"conversion worker actually started before shutdown");
 enhancements::texture_packs_shutdown();enhancements::texture_packs_shutdown();
 enhancements::arcade_prefetch_textures("shutdown_pmt.sz",std::vector<std::uint8_t>(16),false);
 check(worker_starts==1,"shutdown is idempotent and prevents restarting conversion workers");
 enhancements::arcade_set_worker_setup({});
 platform::RetailAssetStore store{};store.root=root.string();
 platform::retail_asset_read_ahead(store,"shutdown-test.bin",false);
 platform::retail_asset_background_stop();platform::retail_asset_background_stop();
 fs::remove(root/"arcade/cs_cs_palm_xmt.gz");fs::remove(root/"arcade");
#endif
 enhancements::tweaks_load("");enhancements::texture_packs_set_root("");enhancements::set_tweak(enhancements::Tweak::ArcadeTextures,false);
#if OR2_ENHANCEMENTS
 fs::remove_all(root/"snapshots");
#endif
 fs::remove(root/"textures/arcade"/name);fs::remove(root/"textures/arcade");fs::remove(root/"textures");fs::remove(root);
 std::printf("Texture prefetch scheduling: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Texture prefetch failed: %s\n",e.what());return 1;}}
