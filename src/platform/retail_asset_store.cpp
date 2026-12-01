#include "runtime/frame_profile.hpp"   // development: the stutter log (read_ahead_async)
#include "platform/retail_asset_store.hpp"
#include "system/race_load_guard.hpp"
#include "platform/retail_world_file_cache.hpp"
#include "platform/blocking_work.hpp"
#include "system/port_fault.hpp"
#include "system/dev_hooks.hpp"
#include "system/perf.hpp"
#include "platform/frontend_vehicle_data.hpp"
#include <array>
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <mutex>
#include <thread>
#include <array>
#include "platform/load_operation_trace.hpp"
#include <cstring>
#include <limits>
#include <utility>
#include <zlib.h>
#include <map>
#ifndef _WIN32
#include <strings.h>
#endif
#include "system/files.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/arcade_models.hpp"
#include "enhancements/xbox_stages.hpp"

namespace outrun::platform {
namespace {
struct ResourcePath { std::uint32_t id,mode; const char* path; bool inflate_for_owner; };

// Mirrors the original resource table entries exercised by the current native
// frontend/START/GAME route.  Paths are retail paths, not generated pack names.
constexpr ResourcePath Fixed[] = {
 {0xBA,2,"Common/obj_vshadow_pmt.sz",false},{0xBB,2,"Common/obj_pc_color_pmt.sz",false},
 {0x2C,8,"Sprite/spr_SPRANI_ETC_CVT_Exst.sz",false},{0x33,8,"Sprite/spr_sprani_common_cvt_xst.sz",false},
 {0x48,8,"Sprite/spr_SPRANI_SUMO_LOADING_Exst.sz",false},{0x44,9,"Sprite/spr_SPRANI_SUMO_FE_CVT_Exst.sz",false},
 {LoaderAssetSelectTableId,0,"Common/sel_dl_edit0.tgt",false},
 {0x2F,2,"Sprite/spr_SPRANI_LOADING_CVT_Exst.sz",false},{0x49,2,"Sprite/spr_SPRANI_SUMO_VSLOAD_Exst.sz",false},
 {0x2B,8,"Sprite/spr_SPRANI_GAME_CVT_Exst.sz",false},{0x2D,8,"Sprite/spr_sprani_fight_Exst.sz",false},
 {0x3E,8,"Sprite/spr_sprani_FLAG_RANK_Exst.sz",false},{0x3F,8,"Sprite/spr_sprani_CLAR_RANK_Exst.sz",false},
 {0x40,8,"Sprite/spr_sprani_JENN_RANK_Exst.sz",false},{0x41,8,"Sprite/spr_sprani_HOLL_RANK_Exst.sz",false},
 {0x46,8,"Sprite/spr_sprani_fruity_cvt_Exst.sz",false},{0x4A,8,"Sprite/spr_SPRANI_TAEXTRA_CVT_xst.sz",false},
 {0x23,8,"Sprite/spr_sprani_meter_246gts_xst.sz",false},{0x24,8,"Sprite/spr_sprani_meter_288gts_xst.sz",false},
 {0x25,8,"Sprite/spr_sprani_meter_360_xst.sz",false},{0x26,8,"Sprite/spr_sprani_meter_365gts_xst.sz",false},
 {0x27,8,"Sprite/spr_sprani_meter_f40_xst.sz",false},{0x28,8,"Sprite/spr_sprani_meter_f50_xst.sz",false},
 {0x29,8,"Sprite/spr_sprani_meter_fx_xst.sz",false},{0x2A,8,"Sprite/spr_sprani_meter_testa_xst.sz",false},
 {0x30,8,"Sprite/spr_sprani_meter_512bb_xst.sz",false},{0x31,8,"Sprite/spr_sprani_meter_250gto_xst.sz",false},
 {0x3C,9,"Sprite/spr_sprani_efct_flor_xst.sz",false},
 {0xBA,8,"Common/obj_vshadow_pmt.sz",false},{0x57,8,"Common/obj_course_obj_common_pmt.sz",false},
 {0x1EF,8,"Common/obj_course_obj_gates_pmt.sz",false},{0xBB,8,"Common/obj_pc_color_pmt.sz",false},
 {0xBE,8,"CHR/obj_chr_dr_m00_pmt.sz",false},{LoaderAssetMotionTableId,0,"Common/motdata_table.bin",false},
 {LoaderAssetBoneTableId,0,"Common/bone.bin",false},{LoaderAssetMotionGroup6Id,0,"Anims/mot_driver_bin.sz",true},
 {LoaderAssetMotionGroup32Id,0,"Anims/mot_OR2SP_DRIVER_bin.sz",true},
 {0xBC,8,"DRIVER/obj_driver_rival_pmt.sz",false},{0xC8,8,"DRIVER/obj_driver_special_pmt.sz",false},
 {0x30022,0,"Anims/mot_OR2SP_FAL_bin.sz",true},{0x30023,0,"Anims/mot_P51_AA_bin.sz",true},
 {0x30024,0,"Anims/mot_P51_AB_bin.sz",true},{0x30025,0,"Anims/mot_P51_FA_bin.sz",true},
 {0x30026,0,"Anims/mot_P51_FB_bin.sz",true},{0x30027,0,"Anims/mot_P51_HT_bin.sz",true},
 {0x30017,0,"Anims/mot_ETC_bin.sz",true},{0x30021,0,"Anims/mot_OR2SP_ETC_bin.sz",true},
 {0xC3,9,"CHR/CHR_AUT04_CVT.bin",false},
 {0x162,9,"Stage/CLOU_R/cs_CS_CLOU_R_pmt.sz",false},{0x19E,9,"Stage/CLOU_R/obj_COURSE_OBJ_CS_CLOU_R_pmt.sz",false},
 {0x180,9,"Stage/CLOU_R/cs_ENV_CLOU_R_pmt.sz",false},
 {0xDB,9,"Stage/BEAC/cs_CS_BEAC_pmt.sz",false},{0xFE,9,"Stage/BEAC/obj_course_obj_cs_beac_pmt.sz",false},
 {0x126,9,"Stage/BEAC/cs_ENV_BEAC_pmt.sz",false},
 // 0x44DBB0(10), primary +0x44 for BEAC.
 {0x117,10,"Stage/BEAC/obj_course_obj_sky_beac_pmt.sz",false},
};

constexpr const char* FrontendScripts[LoaderAssetFrontendScriptCount] = {
 "Request_Course_SP","Request_Course_OR2","Req_Course_MIX_PS2","Req_Course_MIX_PSP",
 "Req_Palm_Beach","Req_Deep_Lake","Req_Industrial_Complex","Req_Alpine","Req_Snow_Mountain",
 "Req_Cloudy_Highland","Req_Castle_Wall","Req_Ghost_Forest","Req_Coniferous_Forest","Req_Desert",
 "Req_Tulip_Garden","Req_Metropolis","Req_Ancient_Ruins","Req_Cape_Way","Req_Imperial_Avenue",
 "Req_Beach","Req_Sequoia","Req_Niagara","Req_Las_Vegas","Req_Alaska","Req_Grand_Canyon",
 "Req_San_Francisco","Req_Amazon","Req_MachuPicchu","Req_Yose","Req_Maya","Req_New_York",
 "Req_Prince_Edward","Req_Florida","Req_Easter_Island","Req_Palm_Beach_r","Req_Deep_Lake_r",
 "Req_Industrial_Complex_r","Req_Alpine_r","Req_Snow_Mountain_r","Req_Cloudy_Highland_r",
 "Req_Castle_Wall_r","Req_Ghost_Forest_r","Req_Coniferous_Forest_r","Req_Desert_r",
 "Req_Tulip_Garden_r","Req_Metropolis_r","Req_Ancient_Ruins_r","Req_Cape_Way_r",
 "Req_Imperial_Avenue_r","Req_Beach_r","Req_Sequoia_r","Req_Niagara_r","Req_Las_Vegas_r",
 "Req_Alaska_r","Req_Grand_Canyon_r","Req_San_Francisco_r","Req_Amazon_r","Req_MachuPicchu_r",
 "Req_Yose_r","Req_Maya_r","Req_New_York_r","Req_Prince_Edward_r","Req_Florida_r","Req_Easter_Island_r"
};

void fail(std::string* error,const char* message){ if(error)*error=message; }
std::uint64_t key(std::uint32_t id,std::uint32_t mode){return (std::uint64_t(mode)<<32u)|id;}

bool file_exists(const std::string& path){
    std::FILE* f=std::fopen(path.c_str(),"rb");if(!f)return false;std::fclose(f);return true;
}

std::string normalize_relative(std::string path){
    while(!path.empty()&&(path.front()=='\\'||path.front()=='/'))path.erase(path.begin());
    for(char& c:path)if(c=='\\')c='/';
    if(path.find("..")!=std::string::npos)return {};
    return path;
}

struct InflateScratch {
    z_stream stream{};bool ready{};std::array<std::uint8_t,64u*1024u> chunk{};
    bool begin(){
        if(ready&&inflateReset(&stream)==Z_OK)return true;
        if(ready){inflateEnd(&stream);stream={};ready=false;}
        ready=inflateInit(&stream)==Z_OK;return ready;
    }
    ~InflateScratch(){if(ready)inflateEnd(&stream);}
};
bool inflate_exact(const std::vector<std::uint8_t>& input,std::vector<std::uint8_t>& output,
                   std::size_t max_bytes,std::string* error){
    output.clear();
    if(input.empty()){fail(error,"empty zlib stream");return false;}
    if(input.size()>std::numeric_limits<uInt>::max()){fail(error,"compressed retail asset too large");return false;}
    const bool reuse=g_inflate_reuse.load(std::memory_order_relaxed);
    z_stream fresh{};InflateScratch* scratch=nullptr;
    if(reuse){static thread_local std::unique_ptr<InflateScratch> pooled;
        if(!pooled)pooled=std::make_unique<InflateScratch>();scratch=pooled.get();}
    auto& stream=reuse?scratch->stream:fresh;
    const bool initialized=reuse?scratch->begin():inflateInit(&stream)==Z_OK;
    if(!initialized){fail(error,"zlib inflateInit failed");return false;}
    const auto finish=[&]{if(!reuse)inflateEnd(&stream);};
    stream.next_in=const_cast<Bytef*>(reinterpret_cast<const Bytef*>(input.data()));
    stream.avail_in=static_cast<uInt>(input.size());
    std::vector<std::uint8_t> fresh_chunk;if(!reuse)fresh_chunk.resize(64u*1024u);
    auto* chunk=reuse?scratch->chunk.data():fresh_chunk.data();constexpr std::size_t chunk_size=64u*1024u;
    int rc=Z_OK;
    while(rc==Z_OK){
        stream.next_out=reinterpret_cast<Bytef*>(chunk);
        stream.avail_out=static_cast<uInt>(chunk_size);
        rc=inflate(&stream,Z_NO_FLUSH);
        const auto produced=chunk_size-stream.avail_out;
        if(produced>max_bytes-output.size()){
            finish();output.clear();fail(error,"inflated retail asset exceeds limit");return false;
        }
        output.insert(output.end(),chunk,chunk+produced);
    }
    const bool ok=rc==Z_STREAM_END&&stream.avail_in==0u;
    finish();
    if(!ok){output.clear();fail(error,"retail .sz is not one complete zlib stream");return false;}
    return true;
}

const ResourcePath* fixed_path(std::uint32_t id,std::uint32_t mode){
    for(const auto& item:Fixed)if(item.id==id&&item.mode==mode)return &item;
    return nullptr;
}
}

bool retail_asset_inflate_sz(const std::vector<std::uint8_t>& input,std::vector<std::uint8_t>& output,std::string* error){
    return inflate_exact(input,output,128u*1024u*1024u,error);
}
namespace {
#ifndef _WIN32
// The game names its files in several cases ("CARS/" for the Cars folder...).
// FAT/exFAT/NTFS ignore case; a case-sensitive file system (a PS5 package,
// Linux) needs each path component matched against the real directory names.
std::string case_resolved(const std::string& root,const std::string& rel){
    static std::map<std::string,std::string> resolved;static std::mutex resolved_mutex;
    const auto key=root+"|"+rel;
    {std::lock_guard<std::mutex> lock(resolved_mutex);
     if(const auto it=resolved.find(key);it!=resolved.end())return it->second;}
    // Directory IO stays outside the cache mutex: music preparation must not
    // block unrelated asset-path lookups on the game thread.
    std::string dir=root.empty()?".":root,out;
    for(std::size_t start=0;start<=rel.size();){
        const auto slash=rel.find('/',start);
        const auto part=rel.substr(start,slash==std::string::npos?std::string::npos:slash-start);
        std::string match=part;
        for(const auto& name:directory_names(dir))if(strcasecmp(name.c_str(),part.c_str())==0){match=name;break;}
        out+=(out.empty()?"":"/")+match;dir+="/"+match;
        if(slash==std::string::npos)break;
        start=slash+1;
    }
    {std::lock_guard<std::mutex> lock(resolved_mutex);resolved.emplace(key,out);}
    return out;
}
#endif
}
std::string retail_asset_path(const RetailAssetStore& store,const std::string& relative){
    auto rel=normalize_relative(relative);if(rel.empty())return {};
    if(rel==ScudF40Path&&!store.optional_asset_root.empty()){
        const auto path=store.optional_asset_root+"/"+rel;
        if(file_exists(path))return path;
    }
    if(store.root.empty())return rel;
    const std::string root=(store.root.back()=='/'||store.root.back()=='\\')?store.root.substr(0,store.root.size()-1):store.root;
#if defined(OR2_VITA)
    // Port: psp_stage_pack (enhancements/tweaks.hpp), a converted PSP file in psp_pack/ first (the Vita only).
    if(enhancements::tweak_on(enhancements::Tweak::PspStagePack)&&file_exists(root+"/psp_pack/"+rel))return root+"/psp_pack/"+rel;
#endif
#ifndef _WIN32
    if(!file_exists(root+"/"+rel))rel=case_resolved(root,rel);
#endif
    return root+"/"+rel;
}

bool retail_asset_store_is_game_root(const std::string& root){
    RetailAssetStore s{};s.root=root;
    return file_exists(retail_asset_path(s,"Scripts/bin/Races.bin"))&&
           file_exists(retail_asset_path(s,"Scripts/bin/csc_data_cvt.bin"))&&
           file_exists(retail_asset_path(s,"Stage/BEAC/coli_CS_BEAC_bin.sz"))&&
           file_exists(retail_asset_path(s,"CARS/obj_plcar_250gto_pmt.sz"))&&
           file_exists(retail_asset_path(s,"Sprite/spr_SPRANI_SUMO_FE_CVT_Exst.sz"));
}

RetailAssetStore::RetailAssetStore(const RetailAssetStore& other)
    :root(other.root),optional_asset_root(other.optional_asset_root),loader_cache(other.loader_cache),path_cache(other.path_cache),
     file_reads(other.file_reads),bytes_read(other.bytes_read),cache_hits(other.cache_hits){}
RetailAssetStore& RetailAssetStore::operator=(const RetailAssetStore& other){
    if(this!=&other){RetailAssetStore copy(other);*this=std::move(copy);}
    return *this;
}
bool retail_asset_store_open(RetailAssetStore& store,const std::string& root,std::string* error){
    if(error)error->clear();
    if(root.empty()||!retail_asset_store_is_game_root(root)){
        fail(error,"path is not an OutRun 2006 retail data root");return false;
    }
    std::string owned_root=root; // root may refer to store.root itself.
    store={};store.root=std::move(owned_root);
    enhancements::xbox_stages_set_data_root(store.root);
    enhancements::arcade_prefetch_stage_environments(store.root);   // Port: the race starts' arcade textures ahead
    return true;
}

namespace {
// Port (race intro, 2026-11-06): files read ahead. As the race car is shown (mode 13) the game reads the
// first stage's models, its drivers and the race cars of the cars the menu showed, each read and inflated
// on the game thread (1 to 4 ms apiece, 35 ms in all, system/race_load_guard.hpp). Once their names are
// known (read_ahead_after: a stage's collision read, a car shown in the menu) a worker reads them; the
// game's read takes the same bytes instead (a MODELS switch since: read again). Not on the Vita (its memory).
// config: what the bytes depend on besides the file, fixed as it is queued (read_ahead_config); a take under
// another one is dropped (the game reads the file itself).
struct ReadAheadFile { std::string relative,root,config; std::vector<std::uint8_t> bytes; bool inflate{},started{},done{},ok{}; unsigned generation{},group{}; };
struct ReadAhead {
    std::mutex m;std::condition_variable wake,finished;
    std::map<std::string,std::shared_ptr<ReadAheadFile>> files;   // "I:" / "R:" (inflated or not) + the lower-case path
    std::deque<std::string> jobs,ready;                           // keys: to read (the newest first); read, oldest first
    std::size_t bytes{};bool started{},stop{};std::thread thread;
};
ReadAhead& read_ahead(){static auto* r=new ReadAhead;return *r;}   // never destroyed: the worker may wait on it at exit
thread_local bool t_read_ahead_worker=false;
constexpr std::size_t ReadAheadBudget=32u<<20;   // read and not taken yet; the oldest dropped past it
std::string read_ahead_key(const std::string& relative,bool inflate){
    auto k=std::string(inflate?"I:":"R:")+normalize_relative(relative);
    for(char& c:k)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
    return k;
}
// The resolved file and the choices a read follows (arcade or PC models, car lighting, arcade textures,
// the arcade data folder, MODELS' generation). The language is in the file name.
std::string read_ahead_config(const std::string& root,const std::string& relative){
    RetailAssetStore s{};s.root=root;
    std::string c=retail_asset_path(s,relative);
    c+='|';c+=enhancements::tweak_on(enhancements::Tweak::ArcadeModels)?'m':'-';
    c+=enhancements::tweak_on(enhancements::Tweak::CarLightingPc)?'l':'-';
    c+=enhancements::tweak_on(enhancements::Tweak::ArcadeTextures)?'t':'-';
    c+='|';c+=enhancements::arcade_data_dir();
    c+='|';c+=std::to_string(enhancements::arcade_models_generation());
    c+='|';c+=std::to_string(enhancements::xbox_stage_redirect_generation());   // a bonus section in a course's slot
    return c;
}
bool read_ahead_log(){static const bool on=std::getenv("OR2_READ_AHEAD_LOG")!=nullptr;return on;}   // trace only
void read_ahead_loop(){
    enhancements::arcade_apply_worker_setup();   // the conversion worker's core and priority
    auto& r=read_ahead();
    for(;;){
        std::string key;std::shared_ptr<ReadAheadFile> f;
        {std::unique_lock<std::mutex> g(r.m);r.wake.wait(g,[&r]{return !r.jobs.empty()||r.stop;});
         if(r.stop)return;
         key=std::move(r.jobs.back());r.jobs.pop_back();   // the newest first: the closest to its use
         const auto it=r.files.find(key);if(it==r.files.end()||it->second->started)continue;   // read by the game thread meanwhile (or a job queued twice)
         f=it->second;f->started=true;f->generation=enhancements::arcade_models_generation();}
        std::vector<std::uint8_t> bytes;bool ok=false;
        try{
            t_read_ahead_worker=true;RetailAssetStore own{};own.root=f->root;
            LoadOperationTrace timing("asset read-ahead",0,0,0,0,0,0,f->relative.c_str());
            ok=f->inflate?retail_asset_read_relative_inflated(own,f->relative,bytes,128u<<20,nullptr):
                           retail_asset_read_relative(own,f->relative,bytes,128u<<20,nullptr);
        }catch(const std::exception&){OR2_PORT_FAULT();ok=false;}
        t_read_ahead_worker=false;
        {std::lock_guard<std::mutex> g(r.m);
         f->done=true;f->ok=ok;
         if(ok&&r.files.count(key)){f->bytes=std::move(bytes);r.bytes+=f->bytes.size();r.ready.push_back(key);}
         while(r.bytes>ReadAheadBudget&&!r.ready.empty()){
             const auto old=r.files.find(r.ready.front());r.ready.pop_front();
             if(old==r.files.end()||!old->second->done)continue;   // taken already (or asked again since)
             if(read_ahead_log())std::fprintf(stderr,"[read_ahead] dropped %s (over budget)\n",old->first.c_str());
             r.bytes-=old->second->bytes.size();old->second->bytes.clear();old->second->ok=false;r.files.erase(old);
         }
         if(read_ahead_log())std::fprintf(stderr,"[read_ahead] frame %u read %s %zu KB (held %zu KB)\n",race_load_guard().frame.load(),key.c_str(),f->bytes.size()>>10,r.bytes>>10);}
        r.finished.notify_all();
    }
}
// group: a menu car's files (MenuCar): the ones of an earlier car not begun yet are dropped (only hovered).
constexpr unsigned MenuCar=1u;
void read_ahead_queue(const std::string& root,const std::string& relative,bool inflate,unsigned group=0u){
    auto& r=read_ahead();const auto key=read_ahead_key(relative,inflate);
    {std::lock_guard<std::mutex> g(r.m);
     if(r.stop||r.files.count(key))return;
     if(!r.started){
         try{r.thread=std::thread(read_ahead_loop);r.started=true;}
         catch(const std::exception&){OR2_PORT_FAULT();r.stop=true;return;}   // no thread: the game reads as before
     }
     if(group)for(auto it=r.files.begin();it!=r.files.end();)
         it=it->second->group==group&&!it->second->started?r.files.erase(it):std::next(it);   // (their jobs are skipped)
     auto f=std::make_shared<ReadAheadFile>();f->relative=normalize_relative(relative);f->root=root;f->group=group;
     f->inflate=inflate;f->config=read_ahead_config(root,f->relative);
     r.files.emplace(key,std::move(f));r.jobs.push_back(key);}
    r.wake.notify_one();
    if(read_ahead_log())std::fprintf(stderr,"[read_ahead] frame %u queued %s\n",race_load_guard().frame.load(),key.c_str());
}
// Whether a file is being read ahead (1) or was (2); 0: not, one not begun yet dropped (the caller's to read).
int read_ahead_begun(const std::string& relative,bool inflate){
    auto& r=read_ahead();std::lock_guard<std::mutex> g(r.m);
    const auto it=r.files.find(read_ahead_key(relative,inflate));if(it==r.files.end())return 0;
    if(it->second->done)return 2;
    if(it->second->started)return 1;
    r.files.erase(it);return 0;
}
// The bytes of a file read ahead (waiting for the worker if it is on it); false: none (one not begun
// is the caller's to read).
bool read_ahead_take(const std::string& relative,bool inflate,std::vector<std::uint8_t>& out){
    if(t_read_ahead_worker)return false;
    auto& r=read_ahead();const auto key=read_ahead_key(relative,inflate);
    const auto t0=std::chrono::steady_clock::now();
    std::unique_lock<std::mutex> g(r.m);
    const auto it=r.files.find(key);if(it==r.files.end())return false;
    auto f=it->second;
    if(!f->started){r.files.erase(it);return false;}
    r.finished.wait(g,[&f]{return f->done;});
    const auto now=r.files.find(key);if(now==r.files.end()||now->second!=f)return false;   // dropped meanwhile
    r.files.erase(now);
    if(!f->ok)return false;
    r.bytes-=f->bytes.size();
    if(f->generation!=enhancements::arcade_models_generation())return false;   // MODELS switched since
    if(f->config!=read_ahead_config(f->root,f->relative)){   // read under other choices: dropped
        if(read_ahead_log())std::fprintf(stderr,"[read_ahead] dropped %s (other choices)\n",key.c_str());
        return false;
    }
    out=std::move(f->bytes);g.unlock();
    // Development check (OR2_READ_AHEAD_CHECK): each file served read again here and compared.
    if(OR2_ENV_ON("OR2_READ_AHEAD_CHECK")){
        std::vector<std::uint8_t> again;RetailAssetStore own{};own.root=f->root;t_read_ahead_worker=true;
        const bool ok=inflate?retail_asset_read_relative_inflated(own,f->relative,again,128u<<20,nullptr):
                              retail_asset_read_relative(own,f->relative,again,128u<<20,nullptr);
        t_read_ahead_worker=false;
        if(!ok||again!=out)std::fprintf(stderr,"[read_ahead_check] DIFFERENT %s: served %zu bytes, read %zu\n",key.c_str(),out.size(),again.size());
        else std::fprintf(stderr,"[read_ahead_check] same %s\n",key.c_str());
    }
    // Its arcade textures asked as the game's own read would have (at the read, the conversion folder may
    // not have been known yet).
    enhancements::arcade_prefetch_textures(f->relative,out,!inflate);
    if(read_ahead_log())std::fprintf(stderr,"[read_ahead] frame %u taken %s (waited %.2f ms)\n",race_load_guard().frame.load(),key.c_str(),
        std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count());
    return true;
}
std::string lower_ascii(std::string s){for(char& c:s)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return s;}
bool ends_with(const std::string& s,const std::string& x){return s.size()>=x.size()&&s.compare(s.size()-x.size(),x.size(),x)==0;}
void read_ahead_resource(const RetailAssetStore& store,const std::string& relative){
#if !defined(OR2_VITA)
    if(!t_read_ahead_worker&&!store.root.empty())read_ahead_queue(store.root,relative,true);
#else
    (void)store;(void)relative;
#endif
}
// After a game-thread read: the files it announces.
void read_ahead_after(const RetailAssetStore& store,const std::string& relative){
#if !defined(OR2_VITA)
    if(t_read_ahead_worker||store.root.empty())return;
    const auto rel=normalize_relative(relative),low=lower_ascii(rel);
    // A language's 2D picture (Sprite/spr_SPRANI_<name>_<L>xst.sz): its letter kept. The loading screen's
    // (SUMO_VSLOAD, inflated as the race car is shown, 3.8 ms; the cache does not keep it) read ahead
    // again for the next race.
    static std::atomic<char> language{0};
    if(low.rfind("sprite/spr_sprani_",0)==0&&ends_with(low,"xst.sz")&&low.size()>8&&low[low.size()-8]=='_'){
        language=rel[rel.size()-7];
        if(low.find("_sumo_vsload_")!=std::string::npos)read_ahead_queue(store.root,rel,true);
        return;
    }
    // A stage's collision (Stage/<S>/coli_CS_<S>_bin.sz, read as the stage is prepared): its models
    // read as the race starts there.
    if(low.rfind("stage/",0)==0&&ends_with(low,"_bin.sz")){
        const auto slash=rel.find('/',6);
        if(slash!=std::string::npos&&low.compare(slash+1,8,"coli_cs_")==0){
            const auto dir=rel.substr(0,slash+1),code=rel.substr(slash+9,rel.size()-(slash+9)-7);
            read_ahead_queue(store.root,dir+"cs_CS_"+code+"_pmt.sz",false);   // START (raw), then the race area (inflated)
            read_ahead_queue(store.root,dir+"cs_CS_"+code+"_pmt.sz",true);
            read_ahead_queue(store.root,dir+"cs_ENV_"+code+"_pmt.sz",true);
            read_ahead_queue(store.root,dir+"obj_course_obj_sky_"+lower_ascii(code)+"_pmt.sz",true);
        }
        return;
    }
    // A car shown in the menu (CARS/obj_plcar_<car>_pmt.sz): its race model; the first one, the drivers.
    if(low.rfind("cars/obj_plcar_",0)==0&&ends_with(low,"_pmt.sz")){
        read_ahead_queue(store.root,"CARS/obj_rc_"+rel.substr(15,rel.size()-15-7)+"_pmt.sz",true,MenuCar);
        static std::atomic<bool> drivers{false};
        if(const char l=language.load())read_ahead_queue(store.root,std::string("Sprite/spr_SPRANI_SUMO_VSLOAD_")+l+"xst.sz",true);
        if(!drivers.exchange(true)){
            const auto dir=retail_asset_path(store,"CHR");
            for(const auto& name:directory_names(dir)){
                const auto n=lower_ascii(name);
                if((n.rfind("obj_chr_dr_",0)==0||n.rfind("obj_chr_aut",0)==0)&&ends_with(n,"_pmt.sz"))read_ahead_queue(store.root,"CHR/"+name,true);
            }
        }
    }
#else
    (void)store;(void)relative;
#endif
}
}

BlockingWorkHooks& blocking_work_hooks(){static BlockingWorkHooks hooks;return hooks;}
bool retail_asset_read_relative(RetailAssetStore& store,const std::string& relative,
                                std::vector<std::uint8_t>& bytes,std::size_t max_bytes,
                                std::string* error){
    if(error)error->clear();
    const RaceSyncLoad guard("file",relative);   // system/race_load_guard.hpp: a read on the game thread in a race
    BlockingWork blocking;   // port glue: the mixer runs during the read (blocking_work.hpp)
    // Port: a bonus section raced in this course's slot (enhancements/xbox_stages.hpp), its file of the
    // same name; the loaders that inflate themselves get it as a .sz (stored blocks, as below).
    if(std::vector<std::uint8_t> xbox;enhancements::xbox_stage_redirect_read(normalize_relative(relative),xbox)){
        uLongf n=compressBound(uLong(xbox.size()));bytes.resize(n);
        if(compress2(bytes.data(),&n,xbox.data(),uLong(xbox.size()),Z_NO_COMPRESSION)==Z_OK){bytes.resize(n);++store.file_reads;return true;}
        bytes.clear();
    }
    if(read_ahead_take(relative,false,bytes)){++store.file_reads;store.bytes_read+=bytes.size();return true;}   // Port: read ahead
    // Port: arcade_models (enhancements/arcade_models.hpp), the arcade file of the same name converted
    // on the fly; the loaders that inflate themselves get it as a .sz again: stored blocks (zlib level 0,
    // the same bytes once inflated), where compressing took ~7 ms on the game thread for the player car as
    // the race car is shown (2026-11-06).
    if(std::vector<std::uint8_t> arcade;enhancements::arcade_models_read(normalize_relative(relative),retail_asset_path(store,relative),arcade)){
        uLongf n=compressBound(uLong(arcade.size()));bytes.resize(n);
        if(compress2(bytes.data(),&n,arcade.data(),uLong(arcade.size()),Z_NO_COMPRESSION)==Z_OK){bytes.resize(n);read_ahead_after(store,relative);++store.file_reads;return true;}
        bytes.clear();
    }
    const auto path=retail_asset_path(store,relative);
    if(path.empty()){fail(error,"invalid retail relative path");return false;}
    std::FILE* file=std::fopen(path.c_str(),"rb");if(!file){fail(error,"retail file missing");return false;}
    if(std::fseek(file,0,SEEK_END)!=0){std::fclose(file);fail(error,"cannot size retail file");return false;}
    const auto length=std::ftell(file);if(length<0||static_cast<std::uint64_t>(length)>max_bytes){std::fclose(file);fail(error,"retail file exceeds size limit");return false;}
    std::rewind(file);bytes.resize(static_cast<std::size_t>(length));
    const auto got=bytes.empty()?0u:std::fread(bytes.data(),1,bytes.size(),file);const int extra=std::fgetc(file);std::fclose(file);
    if(got!=bytes.size()||extra!=EOF){bytes.clear();fail(error,"retail file read mismatch");return false;}
    enhancements::arcade_prefetch_textures(relative,bytes,true);   // Port: its arcade textures converted ahead (arcade_models.hpp)
    read_ahead_after(store,relative);   // Port: the files it announces read ahead
    ++store.file_reads;store.bytes_read+=bytes.size();return true;
}

bool retail_asset_read_relative_inflated(RetailAssetStore& store,const std::string& relative,
                                         std::vector<std::uint8_t>& bytes,std::size_t max_bytes,
                                         std::string* error){
    if(error)error->clear();
    const RaceSyncLoad guard("file",relative);   // system/race_load_guard.hpp: a read on the game thread in a race
    BlockingWork blocking;   // port glue: the mixer runs during the read and the inflate (blocking_work.hpp)
    if(enhancements::xbox_stage_redirect_read(normalize_relative(relative),bytes)){++store.file_reads;return true;}   // Port: a bonus section
    if(read_ahead_take(relative,true,bytes)){read_ahead_after(store,relative);++store.file_reads;return true;}   // Port: read ahead
    if(enhancements::arcade_models_read(normalize_relative(relative),retail_asset_path(store,relative),bytes)){++store.file_reads;return true;}   // Port: arcade_models
    std::vector<std::uint8_t> compressed;
    if(!retail_asset_read_relative(store,relative,compressed,max_bytes,error))return false;
    return inflate_exact(compressed,bytes,max_bytes,error);
}

namespace {
// The file of a loader request (resource, mode) and whether its owner gets it inflated; false: none.
bool lookup_path(std::uint32_t resource_id,std::uint32_t request_mode,std::string& relative,bool& inflate_owner);
}
const LoaderAssetRecord* retail_asset_lookup(RetailAssetStore& store,
                                              std::uint32_t resource_id,
                                              std::uint32_t request_mode,
                                              std::string* error){
    if(error)error->clear();
    const auto k=key(resource_id,request_mode);
    if(auto it=store.loader_cache.find(k);it!=store.loader_cache.end()){
        ++store.cache_hits;return &it->second;
    }
    std::string relative;bool inflate_owner=false;
    if(!lookup_path(resource_id,request_mode,relative,inflate_owner))return nullptr;
    LoaderAssetRecord record{};record.resource_id=resource_id;record.request_mode=request_mode;
    // Port: a model read raw here is installed as a bank (inflated: retail_asset_lookup_inflated), the
    // inflate on the game thread (4 ms for bank 57 as the race area starts, 2026-11-06): read ahead.
    if(!inflate_owner&&ends_with(lower_ascii(relative),"_pmt.sz"))read_ahead_resource(store,relative);
    // Port: the same file under another request mode (a car the menu showed, mode 11 or 0, then the race's
    // mode 8) is copied, not read and converted again (2.5 ms as the race car is shown, 2026-11-06).
    for(const auto& [other_key,other]:store.loader_cache){
        std::string other_relative;bool other_inflate=false;
        if(other.resource_id!=resource_id||!lookup_path(other.resource_id,other.request_mode,other_relative,other_inflate)||
           other_relative!=relative||other_inflate!=inflate_owner)continue;
        record.bytes=other.bytes;++store.cache_hits;
        return &store.loader_cache.emplace(k,std::move(record)).first->second;
    }
    const bool ok=inflate_owner?
        retail_asset_read_relative_inflated(store,relative,record.bytes,128u*1024u*1024u,error):
        retail_asset_read_relative(store,relative,record.bytes,128u*1024u*1024u,error);
    if(!ok)return nullptr;
    return &store.loader_cache.emplace(k,std::move(record)).first->second;
}
namespace {
bool model_file(const std::string& relative){
    auto name=relative;for(auto& c:name)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
    if(const auto s=name.find_last_of("/\\");s!=std::string::npos)name.erase(0,s+1);
    auto ends=[&](const char* x){const std::size_t n=std::strlen(x);return name.size()>n&&name.compare(name.size()-n,n,x)==0;};
    return ends("_pmt.sz")||(ends("_bin.sz")&&name.compare(0,3,"cs_")==0);
}
}
std::vector<RetailModelFile> retail_asset_model_files(const RetailAssetStore& store){
    std::vector<RetailModelFile> out;
    for(const auto& [k,record]:store.loader_cache){
        RetailModelFile f;f.loader=true;f.loader_key=k;
        if(lookup_path(record.resource_id,record.request_mode,f.relative,f.inflate)&&model_file(f.relative))out.push_back(std::move(f));
    }
    for(const auto& [k,bytes]:store.path_cache){
        if(k.size()<3||!model_file(k.substr(2)))continue;
        RetailModelFile f;f.cache_key=k;f.relative=k.substr(2);f.inflate=k[0]=='I';out.push_back(std::move(f));
    }
    return out;
}
void retail_asset_read_model_file(const std::string& root,RetailModelFile& f){
    RetailAssetStore own{};own.root=root;f.bytes.clear();
    f.ok=f.inflate?retail_asset_read_relative_inflated(own,f.relative,f.bytes,128u*1024u*1024u,nullptr):
                   retail_asset_read_relative(own,f.relative,f.bytes,128u*1024u*1024u,nullptr);
}
void retail_asset_replace_model_files(RetailAssetStore& store,std::vector<RetailModelFile>& files){
    for(auto& f:files){
        if(!f.ok)continue;
        if(f.loader){if(auto it=store.loader_cache.find(f.loader_key);it!=store.loader_cache.end())it->second.bytes=std::move(f.bytes);}
        else if(auto it=store.path_cache.find(f.cache_key);it!=store.path_cache.end()){
            if(store.world_file_cache)store.world_file_cache->checksums.erase(&it->second);
            it->second=std::move(f.bytes);
        }
    }
}
namespace {
bool lookup_path(std::uint32_t resource_id,std::uint32_t request_mode,std::string& relative,bool& inflate_owner){
    relative.clear();inflate_owner=false;
    if(resource_id==ScudF40Resource&&(request_mode==8u||request_mode==11u||request_mode==0u)){
        relative=ScudF40Path;return true;
    }
    if(resource_id>=LoaderAssetFrontendScriptBaseId&&
       resource_id<LoaderAssetFrontendScriptBaseId+LoaderAssetFrontendScriptCount&&request_mode==0u){
        const auto lane=resource_id-LoaderAssetFrontendScriptBaseId;
        relative="Scripts/bin/"+std::string(FrontendScripts[lane])+".bin";
    }else{
        // 48BFE0 preloads models in mode 11; 49BA80 uses mode 8.
        // Both resolve the same PC PMT source, with distinct ownership keys.
        if(request_mode==8u||request_mode==11u){
            for(std::size_t i=0;i<VehicleResourceIds.size();++i)
                if(VehicleResourceIds[i]==resource_id){relative=VehicleResourcePaths[i];break;}
        }
        if(relative.empty()){
            const auto* item=fixed_path(resource_id,request_mode);
            if(item){relative=item->path;inflate_owner=item->inflate_for_owner;}
            else if(request_mode==0u){
                // 4BF2E0 (the OUTRUN2SP course screen) requests the model in mode 0: the same
                // 633558 PMT path, its own ownership key.
                for(std::size_t i=0;i<VehicleResourceIds.size();++i)
                    if(VehicleResourceIds[i]==resource_id){relative=VehicleResourcePaths[i];break;}
            }
            if(relative.empty())return false;
        }
    }
    return true;
}
}

const std::vector<std::uint8_t>* retail_asset_guest_path(
    RetailAssetStore& store,const std::string& guest_path,bool inflate_sz,
    std::string* error){
    if(error)error->clear();
    const auto relative=normalize_relative(guest_path);
    if(relative.empty()){fail(error,"invalid guest asset path");return nullptr;}
    const std::string cache_key=(inflate_sz?"I:":"R:")+relative;
    if(auto it=store.path_cache.find(cache_key);it!=store.path_cache.end()){
        ++store.cache_hits;return &it->second;
    }
    std::vector<std::uint8_t> bytes;
    const bool ok=inflate_sz?
        retail_asset_read_relative_inflated(store,relative,bytes,128u*1024u*1024u,error):
        retail_asset_read_relative(store,relative,bytes,128u*1024u*1024u,error);
    if(!ok)return nullptr;
    return &store.path_cache.emplace(cache_key,std::move(bytes)).first->second;
}

namespace {
struct BackgroundWorker {
    std::mutex mutex;std::condition_variable wake,finished;
    std::deque<std::function<void()>> jobs;
    std::function<void(std::function<void()>)> spawn=[](std::function<void()> body){std::thread(std::move(body)).detach();};
    bool started{},synchronous{true};   // background reads only where the platform turns them on (the Switch)
    bool stop{};                        // retail_asset_background_stop: the worker returns
};
// Never destroyed: the worker thread may still wait on it at exit.
BackgroundWorker& worker(){static auto* w=new BackgroundWorker;return *w;}
void run_read(RetailBackgroundRead& r){
    std::vector<std::uint8_t> compressed;
    // Port: a bonus section raced in this course's slot (enhancements/xbox_stages.hpp).
    if(enhancements::xbox_stage_redirect_read(normalize_relative(r.guest_path),compressed)){
        if(r.inflate){r.bytes=std::move(compressed);r.ok=true;return;}
        uLongf n=compressBound(uLong(compressed.size()));r.bytes.resize(n);
        if(compress2(r.bytes.data(),&n,compressed.data(),uLong(compressed.size()),Z_NO_COMPRESSION)==Z_OK){r.bytes.resize(n);r.ok=true;return;}
        r.bytes.clear();compressed.clear();
    }
    // Port: arcade_models, the arcade file of the same name converted on the fly.
    if(r.inflate&&enhancements::arcade_models_read(normalize_relative(r.guest_path),r.path,r.bytes)){r.ok=true;return;}
    if(!r.inflate&&enhancements::arcade_models_read(normalize_relative(r.guest_path),r.path,compressed)){
        uLongf n=compressBound(uLong(compressed.size()));r.bytes.resize(n);
        if(compress2(r.bytes.data(),&n,compressed.data(),uLong(compressed.size()),1)==Z_OK){r.bytes.resize(n);r.ok=true;return;}
        r.bytes.clear();compressed.clear();
    }
    std::FILE* file=std::fopen(r.path.c_str(),"rb");
    if(!file){r.error="retail file missing";return;}
    std::fseek(file,0,SEEK_END);const long length=std::ftell(file);std::rewind(file);
    if(length<0||std::uint64_t(length)>128u*1024u*1024u){std::fclose(file);r.error="retail file exceeds size limit";return;}
    compressed.resize(std::size_t(length));
    const auto got=compressed.empty()?0u:std::fread(compressed.data(),1,compressed.size(),file);std::fclose(file);
    if(got!=compressed.size()){r.error="retail file read mismatch";return;}
    enhancements::arcade_prefetch_textures(r.guest_path,compressed,true);   // Port: its arcade textures converted ahead (arcade_models.hpp)
    if(!r.inflate){r.bytes=std::move(compressed);r.ok=true;return;}
    r.ok=inflate_exact(compressed,r.bytes,128u*1024u*1024u,&r.error);
}
void worker_loop(){
    auto& w=worker();
    for(;;){
        std::function<void()> job;
        {std::unique_lock<std::mutex> lock(w.mutex);w.wake.wait(lock,[&w]{return !w.jobs.empty()||w.stop;});
         if(w.stop)return;
         job=w.jobs.front();}
        {OR2_PERF_ZONE("background asset read/inflate");job();}
        {std::lock_guard<std::mutex> lock(w.mutex);w.jobs.pop_front();}
        w.finished.notify_all();
    }
}
// Port executor for file work requested by 42F620; the existing platform
// spawner and FIFO also continue to serve the other retail asset clients.
void submit_background(std::function<void()> job){
    auto& w=worker();bool inline_run;
    {std::lock_guard<std::mutex> lock(w.mutex);
     inline_run=w.synchronous||w.stop;   // stopped: no worker any more
     if(!inline_run&&!w.started){
         try{w.spawn(worker_loop);w.started=true;}
         catch(const std::exception& e){OR2_PORT_FAULT();
             std::fprintf(stderr,"asset reader: %s; reading on the game thread\n",e.what());
             w.synchronous=true;inline_run=true;}
     }
     if(!inline_run)w.jobs.push_back(job);}
    if(inline_run)job();else w.wake.notify_one();
}

struct OpenReadState {
    std::FILE* file{};
    std::size_t size{};
    std::vector<std::uint8_t> bytes;
    std::string error;
    std::atomic<bool> opened{false},read{false};
    ~OpenReadState(){if(file)std::fclose(file);}
};
class RetailOpenedRead final:public FileReadRequest {
    std::shared_ptr<OpenReadState> state_;
    bool submitted_{},consumed_{};
public:
    // Port descriptor owner for the read submitted by 42F620 state1.
    explicit RetailOpenedRead(std::shared_ptr<OpenReadState> state):state_(std::move(state)){}
    // 42F620 state1/state2: submit through the platform executor, then poll the
    // same opened stream; synchronous completion needs no extra pending call.
    int poll_read(std::vector<std::uint8_t>& bytes,std::string& error)override{
        if(consumed_){error="file read already consumed";return -1;}
        if(!submitted_){
            submitted_=true;
            submit_background([s=state_]{
                try{
                    s->bytes.resize(s->size);
                    const auto got=s->bytes.empty()?0u:std::fread(s->bytes.data(),1,s->bytes.size(),s->file);
                    if(got!=s->bytes.size()){s->bytes.clear();s->error="retail file read mismatch";}
                }catch(const std::exception& e){OR2_PORT_FAULT();s->bytes.clear();s->error=e.what();}
                s->read.store(true,std::memory_order_release);
            });
        }
        if(!state_->read.load(std::memory_order_acquire))return 0;
        consumed_=true;error=state_->error;
        if(!error.empty())return -1;
        bytes=std::move(state_->bytes);return 1;
    }
};
}
struct RetailFileOpener::PendingOpen {
    std::string name;
    std::shared_ptr<OpenReadState> state=std::make_shared<OpenReadState>();
};
// Port per-host coordinator for 42F620's asynchronous-open branch.
RetailFileOpener::RetailFileOpener(const RetailAssetStore& store):root_(store.root){}
// 4239C0's shared pending pathname/result: admission returns zero; a later
// matching call accepts the completed descriptor. This is a native transport,
// not a reproduction of the original worker's scheduling or cache internals.
int RetailFileOpener::poll_open(const std::string& guest_path,OpenedReadFile& file,std::string& error){
    file.reset();error.clear();
    if(pending_){
        if(pending_->name!=guest_path||!pending_->state->opened.load(std::memory_order_acquire))return 0;
        auto state=std::move(pending_->state);pending_.reset();
        if(!state->file){error=state->error;return -1;}
        file=std::make_shared<RetailOpenedRead>(std::move(state));return 1;
    }
    auto pending=std::make_shared<PendingOpen>();pending->name=guest_path;pending_=pending;
    submit_background([root=root_,pending]{
        auto& s=*pending->state;
        try{
            const auto relative=normalize_relative(pending->name);
            if(relative.empty()||root.empty())s.error="invalid guest asset path or missing asset root";
            else{
                RetailAssetStore store;store.root=root;
                const auto path=retail_asset_path(store,relative);
                s.file=std::fopen(path.c_str(),"rb");
                if(!s.file)s.error="retail file missing";
                else{
                    const int seek=std::fseek(s.file,0,SEEK_END);const long length=std::ftell(s.file);
                    if(seek||length<0||std::uint64_t(length)>128u*1024u*1024u||std::fseek(s.file,0,SEEK_SET)){
                        std::fclose(s.file);s.file=nullptr;s.error="retail file exceeds size limit or cannot seek";
                    }else s.size=std::size_t(length);
                }
            }
        }catch(const std::exception& e){OR2_PORT_FAULT();if(s.file){std::fclose(s.file);s.file=nullptr;}s.error=e.what();}
        s.opened.store(true,std::memory_order_release);
    });
    // Admission and acceptance are distinct even when a synchronous provider
    // has already completed the open. There is no frame-count/time delay.
    return 0;
}
// Port: a background read of a file cached already (a copy: the race area read again the drivers the robots
// had read, 13 ms behind the queued reads at its start, 2026-11-06), or being read ahead (its worker began
// it): the worker's bytes, else read as any (null: none of them; one not begun yet is dropped, read as any).
static std::shared_ptr<RetailBackgroundRead> read_ahead_async(const RetailAssetStore& store,const std::string& guest_path,bool inflate_sz){
    // stutter log "ev3006:<part>" (fork stutters, 2026-11-21, development): 1 the cache copy, 2 begun, 3 the path, 4 the take
    const bool timed=outrun::runtime::frame_profile_hitches();std::uint64_t t0=timed?OR2_PROFILE_TICK():0u;
    struct Lap{bool on;std::uint64_t& t;void operator()(std::uint32_t part){if(!on)return;const auto now=OR2_PROFILE_TICK();
        outrun::runtime::hitch_frame().add(outrun::runtime::profile_key(outrun::runtime::ProfileEvent,3006u,part),now-t);t=now;}} lap{timed,t0};
    if(const auto* cached=retail_asset_cached(store,guest_path,inflate_sz)){
        struct Done{Lap& l;~Done(){l(1u);}} done{lap};
        auto r=std::make_shared<RetailBackgroundRead>();
        r->guest_path=guest_path;r->inflate=inflate_sz;r->models_generation=enhancements::arcade_models_generation();
        r->bytes=*cached;r->ok=true;r->done=true;return r;
    }
    const int ahead=read_ahead_begun(guest_path,inflate_sz);lap(2u);
    if(!ahead)return nullptr;
    auto r=std::make_shared<RetailBackgroundRead>();
    r->guest_path=guest_path;r->inflate=inflate_sz;r->models_generation=enhancements::arcade_models_generation();
    r->path=retail_asset_path(store,normalize_relative(guest_path));lap(3u);
    // Read already: taken at once, not behind the reads queued before it (10 ms at the race area start).
    if(ahead==2&&read_ahead_take(r->guest_path,r->inflate,r->bytes)){lap(4u);r->ok=true;r->done=true;return r;}
    submit_background([r]{if(read_ahead_take(r->guest_path,r->inflate,r->bytes))r->ok=true;else run_read(*r);r->done=true;});
    return r;
}
std::shared_ptr<RetailBackgroundRead> retail_asset_guest_path_async(const RetailAssetStore& store,const std::string& guest_path,bool inflate_sz){
    if(auto ahead=read_ahead_async(store,guest_path,inflate_sz))return ahead;   // Port: read ahead
    const bool timed=outrun::runtime::frame_profile_hitches();const std::uint64_t t0=timed?OR2_PROFILE_TICK():0u;   // "ev3006:5" the path and submit (development)
    struct Done{bool on;std::uint64_t t;~Done(){if(on)outrun::runtime::hitch_frame().add(outrun::runtime::profile_key(outrun::runtime::ProfileEvent,3006u,5u),OR2_PROFILE_TICK()-t);}} done{timed,t0};
    auto r=std::make_shared<RetailBackgroundRead>();
    r->guest_path=guest_path;r->inflate=inflate_sz;r->models_generation=enhancements::arcade_models_generation();
    const auto relative=normalize_relative(guest_path);
    if(relative.empty()){r->error="invalid guest asset path";r->done=true;return r;}
    // Port (fork stutters, 2026-11-21): the file is looked for by the reader too. Its stat on the
    // Switch's SD card took 8 to 16 ms of the game thread at each C2C section change.
    submit_background([r,root=store.root,relative]{RetailAssetStore s{};s.root=root;r->path=retail_asset_path(s,relative);
        if(r->path.empty())r->error="invalid guest asset path";else run_read(*r);r->done=true;});
    return r;
}
std::shared_ptr<RetailBackgroundRead> retail_asset_loader_read_async(const RetailAssetStore& store,std::uint32_t id,std::uint32_t mode){
    if(retail_asset_background_synchronous()||store.loader_cache.count(key(id,mode)))return {};
    std::string relative;bool inflate=false;
    if(!lookup_path(id,mode,relative,inflate)||!retail_asset_exists(store,relative))return {};
    for(const auto& [_,other]:store.loader_cache){
        std::string other_path;bool other_inflate=false;
        if(other.resource_id==id&&lookup_path(id,other.request_mode,other_path,other_inflate)&&
           other_path==relative&&other_inflate==inflate)return {};
    }
    auto read=std::make_shared<RetailBackgroundRead>();
    read->guest_path=relative;read->inflate=inflate;
    read->models_generation=enhancements::arcade_models_generation();
    const auto root=store.root;
    submit_background([root,read]{
        try{
            RetailAssetStore worker_store;worker_store.root=root;
            read->ok=read->inflate?
                retail_asset_read_relative_inflated(worker_store,read->guest_path,read->bytes,128u<<20,&read->error):
                retail_asset_read_relative(worker_store,read->guest_path,read->bytes,128u<<20,&read->error);
        }catch(const std::exception& e){OR2_PORT_FAULT();read->error=e.what();}
        read->done=true;
    });
    return read;
}
const LoaderAssetRecord* retail_asset_publish_loader_read(RetailAssetStore& store,std::uint32_t id,std::uint32_t mode,RetailBackgroundRead& read){
    if(!read.done||!read.ok||read.bytes.empty()||read.models_generation!=enhancements::arcade_models_generation())return nullptr;
    const auto [it,inserted]=store.loader_cache.try_emplace(key(id,mode));
    if(inserted){
        ++store.file_reads;store.bytes_read+=read.bytes.size();
        it->second.resource_id=id;it->second.request_mode=mode;it->second.bytes=std::move(read.bytes);
        if(!read.inflate&&model_file(normalize_relative(read.guest_path)))read_ahead_resource(store,read.guest_path);
    }
    return &it->second;
}
const std::vector<std::uint8_t>* retail_asset_cached(const RetailAssetStore& store,const std::string& guest_path,bool inflate_sz){
    const auto it=store.path_cache.find((inflate_sz?"I:":"R:")+normalize_relative(guest_path));
    return it==store.path_cache.end()?nullptr:&it->second;
}
void retail_asset_wait(RetailBackgroundRead& read){
    if(read.done)return;
    auto& w=worker();
    std::unique_lock<std::mutex> lock(w.mutex);
    w.finished.wait(lock,[&read]{return read.done.load();});
}
const std::vector<std::uint8_t>* retail_asset_cache_read(RetailAssetStore& store,RetailBackgroundRead& read){
    retail_asset_wait(read);
    if(!read.ok)return nullptr;
    const std::string cache_key=(read.inflate?"I:":"R:")+normalize_relative(read.guest_path);
    if(auto it=store.path_cache.find(cache_key);it!=store.path_cache.end())return &it->second;
    // Port (enhancements/arcade_models.hpp): asked before a MODELS switch and done after it, a model
    // file or section list is read again with the current choice (the banks and lists it meets are).
    if(read.models_generation!=enhancements::arcade_models_generation()&&model_file(normalize_relative(read.guest_path))){
        std::vector<std::uint8_t> again;
        const bool ok=read.inflate?retail_asset_read_relative_inflated(store,read.guest_path,again,128u*1024u*1024u,nullptr):
                                   retail_asset_read_relative(store,read.guest_path,again,128u*1024u*1024u,nullptr);
        if(ok)read.bytes=std::move(again);
    }
    ++store.file_reads;store.bytes_read+=read.bytes.size();
    return &store.path_cache.emplace(cache_key,std::move(read.bytes)).first->second;
}
void retail_asset_set_background_spawner(std::function<void(std::function<void()>)> spawn){
    auto& w=worker();std::lock_guard<std::mutex> lock(w.mutex);w.spawn=std::move(spawn);
}
void retail_asset_background_job(std::function<void()> job){submit_background(std::move(job));}
void retail_asset_background_stop(){
    auto& w=worker();
    {std::lock_guard<std::mutex> lock(w.mutex);w.stop=true;w.synchronous=true;}   // a later request reads inline
    w.wake.notify_all();
    auto& r=read_ahead();
    {std::lock_guard<std::mutex> g(r.m);r.stop=true;}r.wake.notify_all();
    if(r.thread.joinable())r.thread.join();   // release the stack mapping before a homebrew loader unmaps the game
}
void retail_asset_set_background_synchronous(bool synchronous){
    auto& w=worker();std::lock_guard<std::mutex> lock(w.mutex);w.synchronous=synchronous;
}
bool retail_asset_background_synchronous(){
    auto& w=worker();std::lock_guard<std::mutex> lock(w.mutex);return w.synchronous;
}

void retail_asset_forget_folder(RetailAssetStore& store,const std::string& folder){
    for(auto it=store.path_cache.begin();it!=store.path_cache.end();){
        if(!enhancements::xbox_stage_redirect_folder(it->first.substr(2),folder)){++it;continue;}
        if(store.world_file_cache)store.world_file_cache->checksums.erase(&it->second);
        it=store.path_cache.erase(it);
    }
    for(auto it=store.loader_cache.begin();it!=store.loader_cache.end();){
        std::string relative;bool inflate=false;
        if(lookup_path(it->second.resource_id,it->second.request_mode,relative,inflate)&&enhancements::xbox_stage_redirect_folder(relative,folder))
            it=store.loader_cache.erase(it);
        else ++it;
    }
    if(store.world_file_cache)
        for(auto it=store.world_file_cache->reads.begin();it!=store.world_file_cache->reads.end();)
            it=enhancements::xbox_stage_redirect_folder(it->first.substr(2),folder)?store.world_file_cache->reads.erase(it):std::next(it);
}
void retail_asset_uncache(RetailAssetStore& store,const std::string& guest_path,bool inflate_sz){
    store.path_cache.erase((inflate_sz?"I:":"R:")+normalize_relative(guest_path));
}
bool retail_asset_exists(const RetailAssetStore& store,const std::string& guest_path){
    const auto relative=normalize_relative(guest_path);
    return !relative.empty()&&file_exists(retail_asset_path(store,relative));
}
bool retail_asset_lookup_inflated(RetailAssetStore& store,std::uint32_t resource_id,std::uint32_t request_mode,
                                  std::vector<std::uint8_t>& pmt,bool shared){
    std::string relative;bool inflate_owner=false;
    if(!lookup_path(resource_id,request_mode,relative,inflate_owner))return false;
    const auto* record=retail_asset_lookup(store,resource_id,request_mode);   // the loader's record (as before)
    if(!record)return false;
    if(inflate_owner){pmt=record->bytes;return true;}
    // The same model asked inflated by its path too (the race area's 448AD0 read of bank 57): one copy for
    // both, in the path cache (a second read converted it again on the game thread: 6 ms, 2026-11-06).
    const std::string cache_key="I:"+normalize_relative(relative);
    if(const auto it=store.path_cache.find(cache_key);it!=store.path_cache.end()){pmt=it->second;return true;}
    if(!read_ahead_take(relative,true,pmt)&&!retail_asset_inflate_sz(record->bytes,pmt))return false;
    if(shared)store.path_cache.emplace(cache_key,pmt);
    return true;
}
void retail_asset_read_ahead(const RetailAssetStore& store,const std::string& guest_path,bool inflate_sz){
#if !defined(OR2_VITA)
    if(store.root.empty()||normalize_relative(guest_path).empty())return;
    if(retail_asset_cached(store,guest_path,inflate_sz))return;   // read already
    read_ahead_queue(store.root,guest_path,inflate_sz);
#else
    (void)store;(void)guest_path;(void)inflate_sz;
#endif
}
} // namespace outrun::platform
