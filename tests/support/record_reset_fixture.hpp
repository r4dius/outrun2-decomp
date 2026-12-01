#pragma once
#include "platform/native_runtime.hpp"
#include "platform/race_end_runtime.hpp"
#include "platform/race_ghosts_runtime.hpp"
#include "platform/retail_asset_store.hpp"
#include "platform/records_owner_reset.hpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
namespace record_reset_fixture {
using namespace outrun::platform;
namespace fs=std::filesystem;
inline void write(const fs::path&p,const unsigned char*b,std::size_t n){std::ofstream f(p,std::ios::binary);f.write(reinterpret_cast<const char*>(b),std::streamsize(n));if(!f)throw std::runtime_error("fixture capture");}
struct Fixture {
 RetailAssetStore retail;
 std::unique_ptr<NativeRuntimeContext> context=std::make_unique<NativeRuntimeContext>();
 fs::path output;
 Fixture(const char* root,const fs::path&out,const std::string&name,bool loaded=true){
  output=fs::absolute(out)/(name+"-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));if(!fs::create_directories(output/"isolated-user"))throw std::runtime_error("fresh fixture output");
  std::string error;if(!retail_asset_store_open(retail,root,&error))throw std::runtime_error(error);context->event_function36.retail_assets=&retail;context->event_function36.frontend_save_directory=(output/"isolated-user").string();
  if(loaded){const auto model=native_scene_owner_service(*context,0x48b140,0,{}),variant=native_scene_owner_service(*context,0x48b1a0,0,{}),gear=native_scene_owner_service(*context,0x48b180,0,{});const std::array<unsigned,3>args{model,variant,gear};native_scene_owner_service(*context,0x480fe0,0,args);native_scene_owner_service(*context,0x481230,0,args);if(!context->race_ghosts||context->race_ghosts->fault||context->start_mode.scene_owner_fault||context->race_ghosts->record_inits!=1||context->race_ghosts->record_loads!=1||context->race_ghosts->file_loads!=30)throw std::runtime_error("true records init/load precondition");}
 }
 NativeGhostRuntime& owner(){if(!context->race_ghosts)throw std::runtime_error("owner absent");return *context->race_ghosts;}
 void capture(const std::string&label){auto&g=owner();write(output/(label+"-block.bin"),g.records.block.data(),g.records.block.size());write(output/(label+"-tail.bin"),g.records.tail.data(),g.records.tail.size());write(output/(label+"-save.bin"),g.save_object.data(),g.save_object.size());for(const auto&[at,b]:g.heap)write(output/(label+"-heap-"+std::to_string(at)+".bin"),b.data(),b.size());}
};
inline auto expected_block(const NativeGhostRuntime&g,unsigned flag,unsigned preset){auto b=g.records.block;std::fill(b.begin()+8,b.begin()+8+0x242*4,0);outrun::driving::Bytes bytes(b.data(),b.size());bytes.put32(0x810128-PcRecordState::BlockBase,2);bytes.put8(0x810444-PcRecordState::BlockBase,flag?3:static_cast<unsigned char>(preset));return b;}
inline std::vector<unsigned> metadata(const NativeGhostRuntime&g){return {g.next_block,g.fault,g.init_calls,g.load_calls,g.releases,g.save_reads,g.save_writes,g.file_loads,g.record_inits,g.record_loads,g.save_prepares,g.save_stores,g.car_inits,g.car_controls,g.car_destroys,g.cars_opened,g.displays,g.shadows,g.display_faults,g.objects_drawn};}
inline bool regions_equal(const std::vector<PcRaceMemory::Region>&a,const std::vector<PcRaceMemory::Region>&b){if(a.size()!=b.size())return false;for(unsigned i=0;i<a.size();++i)if(a[i].base!=b[i].base||a[i].data!=b[i].data||a[i].size!=b[i].size||a[i].writable!=b[i].writable)return false;return true;}
inline bool rest_equal(const NativeGhostRuntime&a,const NativeGhostRuntime&b){return a.records.tail==b.records.tail&&a.heap==b.heap&&a.save_object==b.save_object&&a.state.block==b.state.block&&a.state.table==b.state.table&&a.state.words==b.state.words&&a.state.queue==b.state.queue&&a.state.bytes_64bfec==b.state.bytes_64bfec&&a.alpha_842038==b.alpha_842038&&a.record_queue_841ff0==b.record_queue_841ff0&&a.files==b.files&&a.save_directory==b.save_directory&&a.error==b.error&&metadata(a)==metadata(b)&&a.draw_list.empty()&&b.draw_list.empty()&&regions_equal(a.display_memory.regions(),b.display_memory.regions())&&a.display_words.variant==b.display_words.variant&&a.display_words.mode==b.display_words.mode&&a.display_words.player_ptr==b.display_words.player_ptr&&a.display_words.net==b.display_words.net&&a.display_words.flags==b.display_words.flags&&a.display_error==b.display_error;}
struct Views {
 struct Point{unsigned at;const void*data;bool writable;};
 std::vector<PcRaceMemory::Region> regions;
 std::vector<Point> points;
 explicit Views(const PcRaceMemory&m):regions(m.regions()) {for(const auto&r:regions)if(r.size)for(unsigned at:{r.base,unsigned(r.base+r.size-1)}){bool writable=true;const void*p=m.at(at,1);try{(void)m.at(at,1,true);}catch(const std::logic_error&){writable=false;}points.push_back({at,p,writable});}}
 bool equal(const PcRaceMemory&m)const{if(!regions_equal(regions,m.regions()))return false;for(const auto&p:points){if(m.at(p.at,1)!=p.data)return false;bool writable=true;try{(void)m.at(p.at,1,true);}catch(const std::logic_error&){writable=false;}if(writable!=p.writable)return false;}return true;}
 void save(const fs::path&path)const{std::ofstream f(path);f<<"regions "<<regions.size()<<" points "<<points.size()<<'\n';for(const auto&r:regions)f<<std::hex<<r.base<<' '<<reinterpret_cast<std::uintptr_t>(r.data)<<' '<<r.size<<' '<<r.writable<<'\n';for(const auto&p:points)f<<"point "<<std::hex<<p.at<<' '<<reinterpret_cast<std::uintptr_t>(p.data)<<' '<<p.writable<<'\n';if(!f)throw std::runtime_error("views capture");}
};
}
