#include "platform/pc_scene_services.hpp"
#include "platform/pc_typed_2d.hpp"
#include "platform/pc_render_texture_state.hpp"
#include "enhancements/gameplay_debug_overlay.hpp"
#include <algorithm>
#include "platform/sprite_2d_runtime.hpp"
#include "system/race_load_guard.hpp"
#include "system/dev_hooks.hpp"
#include "platform/native_runtime.hpp"
#include "platform/pc_scene_renderer.hpp"
#include "platform/pc_file_texture.hpp"   // R100: PcDecodedTextureFile
#include "platform/retail_asset_store.hpp"
#include "platform/race_hud.hpp"
#include "platform/race_end_runtime.hpp"
#include "platform/pc_screen.hpp"
#include "system/exe_image.hpp"
#include "enhancements/arcade_models.hpp"
#include "enhancements/button_icons.hpp"
#include "enhancements/pack_download.hpp"   // the HD PACK window's icons
#include "enhancements/texture_packs.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/online_extras.hpp"
#include "system/port_fault.hpp"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <thread>
#include <cstdlib>
#include <cstring>
#include <sstream>
namespace outrun::platform {
namespace {
// 755860[bank - 0x20]: SPRANI animation paths (read from OR2006C2C.EXE).
constexpr const char* AniPath755860[PcSpriteBankCount-0x20u]={
    "SPRANI/ani_SPRANIOLL_LOGO.sz","SPRANI/ani_SPRANI_LOGO_E.sz","SPRANI/ani_SPRANI_TITLE_CVT.sz",
    "SPRANI/ani_SPRANI_METER_246GTS.sz","SPRANI/ani_SPRANI_METER_288GTS.sz","SPRANI/ani_SPRANI_METER_360.sz",
    "SPRANI/ani_SPRANI_METER_365GTS.sz","SPRANI/ani_SPRANI_METER_F40.sz","SPRANI/ani_SPRANI_METER_F50.sz",
    "SPRANI/ani_SPRANI_METER_FX.sz","SPRANI/ani_SPRANI_METER_TESTA.sz","SPRANI/ani_SPRANI_GAME_CVT.sz",
    "SPRANI/ani_SPRANI_ETC_CVT.sz","SPRANI/ani_SPRANI_FIGHT.sz","SPRANI/ani_SPRANI_SELECTOR_CVT.sz",
    "SPRANI/ani_SPRANI_LOADING_CVT.sz","SPRANI/ani_SPRANI_METER_512BB.sz","SPRANI/ani_SPRANI_METER_250GTO.sz",
    "SPRANI/ani_SPRANI_ADV_CVT.sz","SPRANI/ani_SPRANI_COMMON_CVT.sz","SPRANI/ani_SPRANI_ROUTE_CVT.sz",
    "SPRANI/ani_SPRANI_ENDING_CVT.sz","SPRANI/ani_SPRANI_NAME_CMN_CVT.sz","SPRANI/ani_SPRANI_NAME5A_CVT.sz",
    "SPRANI/ani_SPRANI_NAME5B_CVT.sz","SPRANI/ani_SPRANI_NAME5C_CVT.sz","SPRANI/ani_SPRANI_NAME5D_CVT.sz",
    "SPRANI/ani_SPRANI_NAME5E_CVT.sz","SPRANI/ani_SPRANI_EFCT_FLOR.sz","SPRANI/ani_SPRANI_RANKING_CVT.sz",
    "SPRANI/ani_SPRANI_FLAG_RANK.sz","SPRANI/ani_SPRANI_CLAR_RANK.sz","SPRANI/ani_SPRANI_JENN_RANK.sz",
    "SPRANI/ani_SPRANI_HOLL_RANK.sz","SPRANI/ani_SPRANI_CONGRATS_CVT.sz","SPRANI/ani_SPRANI_STAFFROLL_CVT.sz",
    "SPRANI/ani_SPRANI_SUMO_FE_CVT.sz",nullptr,"SPRANI/ani_SPRANI_FRUITY_CVT.sz",
    "SPRANI/ani_SPRANI_SPLASH_CVT.sz","SPRANI/ani_SPRANI_SUMO_LOADING.sz","SPRANI/ani_SPRANI_SUMO_VSLOAD.sz",
    "SPRANI/ani_SPRANI_TAEXTRA_CVT.sz"};
// 639CB8[bank]: the English XST file of every bank (read from OR2006C2C.EXE;
// the other languages' columns follow it at 639DE4..).
constexpr const char* XstPath639cb8[PcSpriteBankCount]={
"sprite/spr_font_xst.sz",
nullptr,
nullptr,
"sprite/spr_etc_xst.sz",
nullptr,
nullptr,
nullptr,
nullptr,
nullptr,
nullptr,
nullptr,
nullptr,
nullptr,
nullptr,
nullptr,
nullptr,
nullptr,
nullptr,
"sprite/spr_select_xst.sz",
"sprite/spr_warning_xst.sz",
"sprite/spr_name_entry_xst.sz",
"sprite/spr_ranking_xst.sz",
nullptr,
"sprite/spr_sumo_fe_xst.sz",
nullptr,
nullptr,
nullptr,
nullptr,
nullptr,
nullptr,
nullptr,
nullptr,
"sprite/spr_sprani_logo_xst.sz",
"sprite/spr_sprani_logo_e_xst.sz",
"sprite/spr_sprani_title_cvt_xst.sz",
"sprite/spr_sprani_meter_246gts_xst.sz",
"sprite/spr_sprani_meter_288gts_xst.sz",
"sprite/spr_sprani_meter_360_xst.sz",
"sprite/spr_sprani_meter_365gts_xst.sz",
"sprite/spr_sprani_meter_f40_xst.sz",
"sprite/spr_sprani_meter_f50_xst.sz",
"sprite/spr_sprani_meter_fx_xst.sz",
"sprite/spr_sprani_meter_testa_xst.sz",
"sprite/spr_sprani_game_cvt_Exst.sz",
"sprite/spr_sprani_etc_cvt_Exst.sz",
"sprite/spr_sprani_fight_Exst.sz",
"sprite/spr_sprani_selector_cvt_Exst.sz",
"sprite/spr_sprani_loading_cvt_Exst.sz",
"sprite/spr_sprani_meter_512bb_xst.sz",
"sprite/spr_sprani_meter_250gto_xst.sz",
"sprite/spr_sprani_adv_cvt_xst.sz",
"sprite/spr_sprani_common_cvt_xst.sz",
"sprite/spr_sprani_route_cvt_Exst.sz",
"sprite/spr_sprani_ending_cvt_xst.sz",
"sprite/spr_sprani_name_cmn_cvt_xst.sz",
"sprite/spr_sprani_name5a_cvt_xst.sz",
"sprite/spr_sprani_name5b_cvt_xst.sz",
"sprite/spr_sprani_name5c_cvt_xst.sz",
"sprite/spr_sprani_name5d_cvt_xst.sz",
"sprite/spr_sprani_name5e_cvt_xst.sz",
"sprite/spr_sprani_efct_flor_xst.sz",
"sprite/spr_sprani_ranking_cvt_Exst.sz",
"sprite/spr_sprani_FLAG_RANK_Exst.sz",
"sprite/spr_sprani_CLAR_RANK_Exst.sz",
"sprite/spr_sprani_JENN_RANK_Exst.sz",
"sprite/spr_sprani_HOLL_RANK_Exst.sz",
"sprite/spr_sprani_congrats_cvt_Exst.sz",
"sprite/spr_sprani_staffroll_cvt_xst.sz",
"sprite/spr_sprani_sumo_fe_cvt_Exst.sz",
"sprite/spr_sprani_demosplash_cvt_xst.sz",
"sprite/spr_sprani_fruity_cvt_Exst.sz",
"sprite/spr_sprani_splash_cvt_xst.sz",
"SPRITE/spr_sprani_sumo_loading_Exst.sz",
"SPRITE/spr_sprani_sumo_vsload_Exst.sz",
"SPRITE/spr_sprani_taextra_cvt_xst.sz"};
// 639CB8 + language * 0x12C: the XST of a bank in the language [7D2698] (columns E, F, G, I,
// S, J; 0 is the English table above). The other columns are read from the EXE image.
std::string xst_path_639cb8(std::uint32_t bank,std::uint32_t language){
    if(bank>=PcSpriteBankCount)return {};
    if(language==0u||language>=6u||!exe_image_loaded())return XstPath639cb8[bank]?XstPath639cb8[bank]:"";
    const std::uint32_t p=exe_image_u32(0x639cb8u+language*0x12cu+bank*4u);
    if(!p)return {};
    std::string path;
    for(std::uint32_t k=0;k<128u;++k){const char ch=char(*exe_image_bytes(p+k,1));if(!ch)break;path.push_back(ch=='\\'?'/':ch);}
    while(!path.empty()&&path.front()=='/')path.erase(path.begin());
    return path;
}
// Port (enhancements/texture_packs.hpp): the pack lookup for one XST file: its stem (the packs'
// folder name), the textures hashed from `original` (the bytes before the button-icon patch),
// the pad folder of the button family.
std::string xst_stem(const std::string& path){
    auto stem=path.substr(path.find_last_of('/')==std::string::npos?0:path.find_last_of('/')+1);
    if(const auto dot=stem.find('.');dot!=std::string::npos)stem.resize(dot);
    return stem;
}
const char* pack_pad_folder(){
    switch(enhancements::button_family()){
    case enhancements::ButtonFamily::PlayStation:case enhancements::ButtonFamily::Vita:return "PlayStation";
    case enhancements::ButtonFamily::Xbox:return "Xbox";
    case enhancements::ButtonFamily::Switch:return "Switch";
    default:return nullptr;
    }
}
// Port (R100): an XST's pack replacements made ahead on a worker, texture by texture: found (texture_pack_find), the pad
// buttons drawn in (button_icons_patch_texture) and parsed / decoded (pc_decode_texture_file), as pack_replace and the
// device would on the install: the same calls on the same bytes, for the same pack, button family and language, else
// not used. The install takes the textures done, waits for the one being made and makes the ones not begun itself.
struct PackAhead {
    struct Item { std::atomic<unsigned> state{0};   // 0 not begun, 1 the worker's, 2 done, 3 the install's
                  bool replaced{},own{};std::vector<std::uint8_t> out;std::shared_ptr<PcDecodedTextureFile> decoded; };
    std::string xst,stem,pad;std::vector<std::uint8_t> original;unsigned generation{},language{},family{};std::uint32_t bank{};
    enhancements::TexturePackSnapshotPtr pack;
    std::string button_dir;enhancements::ButtonIconSets button_sets;
    std::vector<std::uint8_t> patched;bool patch_xst{};   // R101: the XST as the install loads it (button_icons_patch_xst)
    std::vector<std::pair<std::size_t,std::size_t>> at;std::unique_ptr<Item[]> items;   // per texture index
    std::mutex lock;std::condition_variable done;
    std::chrono::steady_clock::time_point queued;std::uint32_t queued_frame{};
};
std::mutex g_ahead_lock;std::condition_variable g_ahead_wake;std::deque<std::shared_ptr<PackAhead>> g_ahead_jobs;
std::map<std::string,std::shared_ptr<PackAhead>> g_ahead;   // game thread: xst path -> its work
std::atomic<bool> g_ahead_stop{false};std::thread g_ahead_thread;
bool pack_ahead_trace(){return OR2_ENV_ON("OR2_PACK_AHEAD_TRACE");}
// One texture's replacement, as pack_replace makes it (out: the DDS, replaced: one was found)
void pack_ahead_make(PackAhead& j,unsigned index,PackAhead::Item& it){
    const auto [at,size]=j.at[index];
    const char* pad=j.pad.empty()?nullptr:j.pad.c_str();
    auto hit=enhancements::texture_pack_find(j.pack,j.stem,index,j.original.data()+at,size,pad);
    if(!hit||hit->dds.empty()){
        // R101: no replacement: the texture's own DDS, from the bytes the install loads, decoded as the device would
        const auto& from=j.patch_xst?j.patched:j.original;
        if(at+size>from.size()||size<128)return;
        auto f=std::make_shared<PcDecodedTextureFile>();f->bytes=std::make_shared<const std::vector<std::uint8_t>>(from.begin()+std::ptrdiff_t(at),from.begin()+std::ptrdiff_t(at+size));
        auto& q=f->request;q.data=f->bytes->data();q.size=std::uint32_t(f->bytes->size());
        q.width=q.height=0xffffffffu;q.mip_levels=1;q.usage=0;q.format=0;q.pool=1;q.filter=1;q.mip_filter=1;q.colour_key=0;   // the loader's
        pc_decode_texture_file(*f,!render::typed::native_renderer_required);f->state=2;
        if(f->ok){it.decoded=std::move(f);it.own=true;}
        return;
    }
    it.out=std::move(hit->dds);it.replaced=true;
    std::uint32_t ow{},oh{};if(size>=128){std::memcpy(&ow,j.original.data()+at+16,4);std::memcpy(&oh,j.original.data()+at+12,4);}
    auto lower=[](std::string s){for(auto& ch:s)if(ch>='A'&&ch<='Z')ch=char(ch-'A'+'a');return s;};
    const bool pad_folder=pad&&lower(hit->path).find("/"+lower(pad)+"/")!=std::string::npos;
    if(!pad_folder)enhancements::button_icons_patch_texture_dir(j.bank,index,j.language,it.out,ow,oh,
        enhancements::ButtonFamily(j.family),j.button_dir,j.button_sets);   // the queued configuration, never mutable UI state
    if(it.out.size()<128)return;
    auto f=std::make_shared<PcDecodedTextureFile>();f->bytes=std::make_shared<const std::vector<std::uint8_t>>(std::move(it.out));it.out.clear();
    auto& q=f->request;q.data=f->bytes->data();q.size=std::uint32_t(f->bytes->size());
    q.width=q.height=0xffffffffu;q.mip_levels=1;q.usage=0;q.format=0;q.pool=1;q.filter=1;q.mip_filter=1;q.colour_key=0;   // the loader's
    pc_decode_texture_file(*f,!render::typed::native_renderer_required);f->state=2;
    if(f->ok)it.decoded=std::move(f);else it.out=*f->bytes;   // not parsed: the device says why, as before
}
void pack_ahead_loop(){
    for(;;){
        std::shared_ptr<PackAhead> j;
        {std::unique_lock<std::mutex> g(g_ahead_lock);g_ahead_wake.wait(g,[]{return g_ahead_stop.load()||!g_ahead_jobs.empty();});
         if(g_ahead_stop.load())return;
         j=std::move(g_ahead_jobs.front());g_ahead_jobs.pop_front();}
        unsigned made=0;
        if(j->patch_xst){j->patched=j->original;try{(void)enhancements::button_icons_patch_bank(j->bank,j->language,j->patched,
            enhancements::ButtonFamily(j->family),j->button_dir,j->button_sets);}catch(...){OR2_PORT_FAULT();j->patched=j->original;}}
        for(unsigned k=0;k<j->at.size();++k){
            if(g_ahead_stop.load())break;
            if(j->bank==enhancements::ButtonIconBank&&k==enhancements::ButtonIconTexture)continue;   // the RESET atlas: the install's
            auto& it=j->items[k];unsigned zero=0;
            if(!it.state.compare_exchange_strong(zero,1u))continue;   // the install's
            try{pack_ahead_make(*j,k,it);++made;}catch(...){OR2_PORT_FAULT();it.replaced=false;it.out.clear();it.decoded.reset();}
            {std::lock_guard<std::mutex> g(j->lock);it.state.store(2u);}
            j->done.notify_all();
        }
        if(pack_ahead_trace())std::fprintf(stderr,"[pack-ahead] %s: %zu textures, %u made ahead in %.1f ms (queued at frame %u, done at %u)\n",j->stem.c_str(),j->at.size(),made,
            std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-j->queued).count(),j->queued_frame,race_load_guard().frame.load());
    }
}
// Called on the game thread, after rendering stops and before pack resources are torn down.
void pack_ahead_shutdown(){
    {std::lock_guard<std::mutex> g(g_ahead_lock);g_ahead_stop.store(true);g_ahead_jobs.clear();}
    g_ahead_wake.notify_all();
    if(g_ahead_thread.joinable())g_ahead_thread.join();
    g_ahead.clear();
}
struct PackAheadExitGuard {~PackAheadExitGuard(){pack_ahead_shutdown();}};
void pack_ahead_start(){
    // The guard is constructed when the worker is first used, and joins it before
    // the static condition variable and queue are destroyed even on early exit.
    static PackAheadExitGuard guard;
    if(!g_ahead_thread.joinable()){
        g_ahead_stop.store(false);
        g_ahead_thread=std::thread(pack_ahead_loop);
    }
}
void pack_ahead_queue(const std::string& xst,const std::vector<std::uint8_t>& original,std::uint32_t bank,std::uint32_t language){
    if(g_ahead.count(xst))return;
    auto j=std::make_shared<PackAhead>();j->xst=xst;j->bank=bank;j->language=language;j->family=unsigned(enhancements::button_family());
    j->stem=xst_stem(xst);j->original=original;j->generation=enhancements::texture_packs_generation();
    j->pack=enhancements::texture_pack_snapshot();j->button_sets=enhancements::button_icon_sets_built_in();
    if(j->family!=unsigned(enhancements::ButtonFamily::None)){
        const auto& options=enhancements::tweaks_options_path();const auto slash=options.find_last_of("/\\");
        j->button_dir=(slash==std::string::npos?std::string("."):options.substr(0,slash))+"/enhancements/buttons/"+
            enhancements::button_family_dir(enhancements::ButtonFamily(j->family));
    }
    if(const char* pad=pack_pad_folder())j->pad=pad;
    j->patch_xst=bank>=0x20u;   // ensure_bank patches the pad buttons into a SPRANI bank's XST, not a font bank's
    pc_xst_textures(j->original,[&](unsigned,std::size_t at,std::size_t size){j->at.emplace_back(at,size);});
    j->items.reset(new PackAhead::Item[j->at.size()]);
    j->queued=std::chrono::steady_clock::now();j->queued_frame=race_load_guard().frame.load();
    g_ahead[xst]=j;
    pack_ahead_start();
    {std::lock_guard<std::mutex> g(g_ahead_lock);g_ahead_jobs.push_back(std::move(j));}
    g_ahead_wake.notify_one();
}
std::shared_ptr<PackAhead> pack_ahead_take(const std::string& xst,std::uint32_t language){
    const auto it=g_ahead.find(xst);if(it==g_ahead.end())return nullptr;
    auto j=it->second;g_ahead.erase(it);
    const char* pad=pack_pad_folder();
    if(j->generation!=enhancements::texture_packs_generation()||j->pack!=enhancements::texture_pack_snapshot()||j->pad!=(pad?pad:"")||j->family!=unsigned(enhancements::button_family())||j->language!=language)return nullptr;
    if(pack_ahead_trace()){unsigned done=0;for(std::size_t k=0;k<j->at.size();++k)done+=j->items[k].state.load()==2u;
        std::fprintf(stderr,"[pack-ahead] %s taken at frame %u: %u of %zu done\n",j->stem.c_str(),race_load_guard().frame.load(),done,j->at.size());}
    return j;
}
// The install's view of texture `index`: true once the worker made it (waits for one being made); false: not begun, the
// install makes it (the worker skips it)
bool pack_ahead_ready(PackAhead& j,unsigned index){
    if(index>=j.at.size())return false;
    auto& it=j.items[index];unsigned zero=0;
    if(it.state.compare_exchange_strong(zero,3u))return false;
    if(it.state.load()==3u)return false;
    std::unique_lock<std::mutex> g(j.lock);j.done.wait(g,[&]{return it.state.load()!=1u;});
    return it.state.load()==2u;
}
PcXstTextureReplace pack_replace(const std::string& path,const std::vector<std::uint8_t>* original,std::uint32_t bank,std::uint32_t language,
                                 std::shared_ptr<PackAhead> ahead=nullptr,const std::vector<std::uint8_t>* patched=nullptr){
    const bool hd_window=patched&&bank==enhancements::ButtonIconBank;
    if(!enhancements::texture_packs_file_count()&&!hd_window)return {};
    const auto stem=xst_stem(path);
    const char* pad=pack_pad_folder();
    if(ahead&&(!original||ahead->original!=*original))ahead.reset();   // made from other bytes: not used
    return [stem,original,pad,bank,language,ahead,patched,hd_window](unsigned index,std::size_t at,std::size_t size,std::vector<std::uint8_t>& out){
        out.clear();
        const auto built_in=[&]{
            return hd_window&&index==enhancements::ButtonIconTexture&&at<=patched->size()&&size<=patched->size()-at&&
                enhancements::button_icons_window_hd(patched->data()+at,size,out);
        };
        if(!original||at>original->size()||size>original->size()-at)return built_in();
        if(ahead&&index<ahead->at.size()&&pack_ahead_ready(*ahead,index)){   // R100: made ahead
            auto& it=ahead->items[index];if(!it.replaced)return built_in();
            if(it.decoded&&it.decoded->bytes){out=*it.decoded->bytes;return true;}   // (its decoded file is taken first: not reached)
            out=std::move(it.out);return true;
        }
        static const bool timing=std::getenv("OR2_ARCADE_TIMING")!=nullptr;   // the slow replacements (HD packs)
        const auto t0=timing?std::chrono::steady_clock::now():std::chrono::steady_clock::time_point{};
        auto hit=enhancements::texture_pack_find(stem,index,original->data()+at,size,pad);
        if(!hit)return built_in();
        out=std::move(hit->dds);
        if(out.empty())return false;
        const auto t1=timing?std::chrono::steady_clock::now():t0;
        // HD lookup hashes the original bytes; platform prompts apply to the selected atlas last.
        std::uint32_t ow{},oh{};if(size>=128){std::memcpy(&ow,original->data()+at+16,4);std::memcpy(&oh,original->data()+at+12,4);}
        // A replacement from the pack's own pad folder (<pad>/...) already draws that pad's buttons:
        // kept as the pack made them (r4dius 2026-11-05: the HD pack's PlayStation buttons were drawn over).
        auto lower=[](std::string s){for(auto& ch:s)if(ch>='A'&&ch<='Z')ch=char(ch-'A'+'a');return s;};
        const bool pad_folder=pad&&lower(hit->path).find("/"+lower(pad)+"/")!=std::string::npos;
        if(!pad_folder)enhancements::button_icons_patch_texture(bank,index,language,out,ow,oh);
        if(timing){const double a=std::chrono::duration<double,std::milli>(t1-t0).count(),b=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t1).count();
            if(a+b>=5.0)std::fprintf(stderr,"[texture_timing] pack %s #%u find=%.1f ms buttons=%.1f ms\n",stem.c_str(),index,a,b);}
        return true;
    };
}
constexpr std::uint32_t RaceBanks[]{0x2bu,0x32u,0x33u,0x34u,0x43u,0x2du,0x3du,0x3eu,0x3fu,0x40u,0x41u,0x42u};
// Port (R100): SUMO_LOADING (0x48) and SUMO_VSLOAD (0x49), the loading screen's own banks the game installs as it starts:
// read from the menus on too; with RaceBanks (but CLAR_RANK, 0x3F, installed at its first use) their pack replacements
// are found ahead (pack_ahead_queue).
constexpr std::uint32_t LoadingBanks[]{0x48u,0x49u};
// The car meter bank of the car select's car (0: none)
std::uint32_t meter_bank(NativeRuntimeContext& c){
    const std::int32_t model=std::int8_t(c.event_function36.car_select.car_799d18[0x11]);
    if(model<0||model>=16||!exe_image_loaded())return 0;
    const std::uint32_t bank=exe_image_u32(0x5c6c00u+std::uint32_t(model)*4u)>>16;
    return (bank>=0x23u&&bank<=0x2au)||bank==0x30u||bank==0x31u?bank:0u;
}
// Port (consoles' background reads): in a race, the files of the 2D banks it shows later and of the
// race-end ones (the ranking, flag and character rank screens, CONGRATS, FIGHT) are read and inflated
// by the reader thread,
// so the result screen installs them from memory: its 2D character was read on the game thread
// when it appeared (41 ms spike on the Switch, 11-02). The banks are still installed at their
// first use, complete, as before.
// Read from the menus (mode 32) on (installed on the loading screen: native_sprite2d_leaf).
void prefetch_race_end_banks(NativeRuntimeContext& c,NativeSprite2d& o){
    auto* store=c.event_function36.retail_assets;
    if(!store||retail_asset_background_synchronous())return;
    const bool race=c.mode_state.current==32u||c.mode_state.current==10u||c.mode_state.current==11u||c.mode_state.current==13u||c.mode_state.current==16u;   // read from the menus on
    if(race&&!o.race_end_prefetched){
        o.race_end_prefetched=true;
        // Port (section-change spikes, 2026-11-05): the race's own 2D banks first used after the start
        // too: GAME_CVT (the checkpoint / extended-time banners: read and inflated at the first
        // checkpoint, 6 to 7 ms on the game thread on a fast PC), ADV, COMMON, ROUTE, TAEXTRA.
        auto queue_reads=[&](std::uint32_t bank){
            if(o.bank_status.count(bank))return;
            const std::string paths[2]={AniPath755860[bank-0x20u]?AniPath755860[bank-0x20u]:"",xst_path_639cb8(bank,native_race_end(c).language_7d2698)};
            for(const auto& path:paths)
                if(!path.empty()&&!retail_asset_cached(*store,path,true))o.prefetch_reads.push_back(retail_asset_guest_path_async(*store,path,true));
        };
        for(const auto bank:RaceBanks)queue_reads(bank);
        for(const auto bank:LoadingBanks)queue_reads(bank);
    }
    // R100: the car meter of the car select's car (the race HUD's 4B8F30: 5C6C00[model] >> 16, model the car +11), read
    // from the menus on as the others (each car shown keeps its own; the race takes the one of its car)
    if(race)if(const auto bank=meter_bank(c);bank&&!o.bank_status.count(bank)){
        static std::set<std::uint32_t> asked;
        if(asked.insert(bank).second){
            const std::string paths[2]={AniPath755860[bank-0x20u]?AniPath755860[bank-0x20u]:"",xst_path_639cb8(bank,native_race_end(c).language_7d2698)};
            for(const auto& path:paths)if(!path.empty()&&!retail_asset_cached(*store,path,true))o.prefetch_reads.push_back(retail_asset_guest_path_async(*store,path,true));
        }
    }
    // R100: their XSTs read, their pack replacements found ahead (not CLAR_RANK)
    if(race&&enhancements::texture_packs_file_count()){
        auto ahead=[&](std::uint32_t bank){
            if(bank==0x3fu||o.bank_status.count(bank))return;
            const auto xst=xst_path_639cb8(bank,native_race_end(c).language_7d2698);
            if(xst.empty()||g_ahead.count(xst))return;
            if(const auto* bytes=retail_asset_cached(*store,xst,true))pack_ahead_queue(xst,*bytes,bank,native_race_end(c).language_7d2698);
        };
        for(const auto bank:RaceBanks)ahead(bank);
        for(const auto bank:LoadingBanks)ahead(bank);
        if(const auto bank=meter_bank(c);bank)ahead(bank);   // the car select's car meter
    }
    if(!race&&o.prefetch_reads.empty())o.race_end_prefetched=false;   // the next race
    for(auto it=o.prefetch_reads.begin();it!=o.prefetch_reads.end();)
        if((*it)->done){(void)retail_asset_cache_read(*store,**it);it=o.prefetch_reads.erase(it);}else ++it;
}
void ensure_bank(NativeRuntimeContext& c,NativeSprite2d& o,PcSceneServices& device,std::uint32_t bank){
    if(bank>=PcSpriteBankCount||o.bank_status.count(bank))return;
    const RaceSyncLoad guard("sprite_bank",std::to_string(bank));   // system/race_load_guard.hpp
    enhancements::texture_packs_use_launch_folder();   // the packs beside options.ini
    auto& b=o.state.banks[bank];
    auto* store=c.event_function36.retail_assets;
    if(!store){o.bank_status[bank]="no retail store";return;}
    if(bank<0x20u){
        if(bank==0u)o.state.menu_label_textures.clear();
        const std::string path=xst_path_639cb8(bank,native_race_end(c).language_7d2698);std::string error;
        if(path.empty()){o.bank_status[bank]="no XST path";return;}
        const auto* bytes=retail_asset_guest_path(*store,path,true,&error);
        auto ahead=pack_ahead_take(path,native_race_end(c).language_7d2698);   // R101: its textures made ahead
        if(ahead&&(!bytes||ahead->original!=*bytes))ahead=nullptr;
        if(bytes&&pc_sprite_bank_load_xst(b,device,*bytes,error,pack_replace(path,bytes,bank,native_race_end(c).language_7d2698,ahead),
               [ahead](unsigned i,bool& hd)->std::shared_ptr<PcDecodedTextureFile>{if(!ahead||!pack_ahead_ready(*ahead,i))return nullptr;hd=!ahead->items[i].own;return ahead->items[i].decoded;},bank==0u,bank))
            o.bank_status[bank]="xst loaded ("+std::to_string(b.textures.size())+" textures)";
        else{o.bank_status[bank]="xst failed: "+error;b.state=0;}
        if(g_movie_draw_trace_banks||std::getenv("OR2_TRACE_BANKS")){std::string s;for(std::size_t i=0;i<b.textures.size();++i){std::uint32_t w=0,h=0;(void)pc_texture_logical_size(device,b.textures[i],0,w,h);   // development trace
            char t[48];std::snprintf(t,sizeof t," %zu:%u(%ux%u)%s",i,b.textures[i],w,h,ahead&&i<ahead->at.size()&&pack_ahead_ready(*ahead,unsigned(i))?"a":"");s+=t;}
            std::printf("[bank textures] bank %u %s:%s\n",bank,path.c_str(),s.c_str());}
        enhancements::button_icons_note_bank(bank,b.textures);
        if(bank==0u&&b.state==2u){
            // The HD PACK window's state icons are appended to the font bank.
            for(const int icon:{1,2}){
                enhancements::set_pack_icon_token(icon,0);
                const auto dds=enhancements::pack_icon_dds(icon);if(dds.empty())continue;
                PcTextureFileRequest q{};q.data=dds.data();q.size=dds.size();
                q.width=q.height=0xffffffffu;q.mip_levels=1;q.usage=0;q.format=0;q.pool=1;q.filter=1;q.mip_filter=1;q.colour_key=0;
                if(const auto t=pc_create_sampled_file_texture(device,q)){b.textures.push_back(t);enhancements::set_pack_icon_token(icon,std::uint32_t(b.textures.size()-1));}
            }
        }
        return;
    }
    if(!AniPath755860[bank-0x20u]){o.bank_status[bank]="no SPRANI path";return;}
    const std::string ani=AniPath755860[bank-0x20u];
    std::string status,error;
    if(const auto* bytes=retail_asset_guest_path(*store,ani,true,&error);bytes&&pc_sprite_bank_load_animation(b,bank,*bytes,error))
        status="ani loaded";
    else status="ani failed: "+error;
    error.clear();
    const std::string xst=xst_path_639cb8(bank,native_race_end(c).language_7d2698);std::vector<std::uint8_t> inflated,original;
    // button_icons (enhancements/button_icons.hpp): key / pad images as the platform's pad buttons;
    // the texture packs see the textures as shipped (original), as OutRun2006Tweaks hashes them.
    const auto* cached_xst=xst.empty()?nullptr:retail_asset_cached(*store,xst,true);
    auto ahead=xst.empty()?nullptr:pack_ahead_take(xst,native_race_end(c).language_7d2698);   // R100: its pack work made ahead
    // A prefetched XST (prefetch_race_end_banks): copied out, then dropped from the cache, where it would
    // stay for the session beside the bank's textures (2.8 MB for GAME_CVT, 3.5 MB for ROUTE).
    if(cached_xst){inflated=*cached_xst;retail_asset_uncache(*store,xst,true);cached_xst=&inflated;}
    if(!xst.empty()&&(cached_xst||retail_asset_read_relative_inflated(*store,xst,inflated,128u*1024u*1024u,&error))&&
       (ahead&&ahead->original!=inflated?(ahead=nullptr,true):true)&&   // R101: made ahead from these very bytes, else not used
       (enhancements::texture_packs_file_count()?(original=inflated,true):true)&&
       (enhancements::button_icons_patch_xst(bank,native_race_end(c).language_7d2698,inflated),true)&&
       pc_sprite_bank_load_xst(b,device,inflated,error,pack_replace(xst,&original,bank,native_race_end(c).language_7d2698,ahead,&inflated),
           [&ahead](unsigned i,bool& hd)->std::shared_ptr<PcDecodedTextureFile>{if(!ahead||!pack_ahead_ready(*ahead,i))return nullptr;hd=!ahead->items[i].own;return ahead->items[i].decoded;},false,bank))
        status+=", xst loaded ("+std::to_string(b.textures.size())+" textures)";
    else{status+=", xst failed: "+error;b.state=0;}
    if(g_movie_draw_trace_banks||std::getenv("OR2_TRACE_BANKS")){std::string s;for(std::size_t i=0;i<b.textures.size();++i){std::uint32_t w=0,h=0;(void)pc_texture_logical_size(device,b.textures[i],0,w,h);   // development trace
        char t[48];std::snprintf(t,sizeof t," %zu:%u(%ux%u)",i,b.textures[i],w,h);s+=t;}
        std::printf("[bank textures] bank %u %s packs=%u:%s\n",bank,xst.c_str(),unsigned(enhancements::texture_packs_file_count()),s.c_str());}
    enhancements::button_icons_note_bank(bank,b.textures);   // pad buttons' vertical offsets (button_icon_quad_dy)
    // The large result atlases keep their original resolution. Only their glyphs
    // get small, uncompressed 4x textures, owned and released with this bank.
    // Arcade HUD/model data also contributes to texture_packs_file_count().
    // It must not disable the project's standalone high-resolution prompts.
    for(const auto& target:enhancements::button_image_targets()){
        if(target.bank!=bank||bank==enhancements::ButtonIconBank||target.texture>=b.textures.size())continue;
        const auto source=b.textures[target.texture];std::vector<std::uint8_t> dds;
        if(!source||!enhancements::button_icons_prompt_hd(target,dds))continue;
        PcTextureFileRequest request{};request.data=dds.data();request.size=dds.size();
        request.width=request.height=0xffffffffu;request.mip_levels=1;request.pool=request.filter=request.mip_filter=1;
        if(const auto texture=pc_create_sampled_file_texture(device,request)){
            enhancements::button_icons_note_prompt(source,target,texture);b.textures.push_back(texture);
        }
    }
    o.bank_status[bank]=status;
}
}
void native_sprite2d_shutdown_prefetch(){pack_ahead_shutdown();}
const char* native_sprite2d_ani_path(std::uint32_t bank){return bank>=0x20u&&bank<PcSpriteBankCount?AniPath755860[bank-0x20u]:nullptr;}
const char* native_sprite2d_xst_path(std::uint32_t bank){return bank<PcSpriteBankCount?XstPath639cb8[bank]:nullptr;}
void native_sprite2d_ensure_bank(NativeRuntimeContext& c,PcSceneServices& device,std::uint32_t bank){ensure_bank(c,native_sprite2d(c),device,bank);}
std::uint32_t native_sprite2d_arcade_headlight(NativeRuntimeContext& c,PcSceneServices& device){
    auto& owner=native_sprite2d(c);
    if(!owner.arcade_headlight_loaded){
        owner.arcade_headlight_loaded=true;
        const auto dds=enhancements::arcade_headlight_mask(enhancements::arcade_data_dir());
        if(!dds.empty()){
            PcTextureFileRequest request{};
            request.data=dds.data();
            request.size=std::uint32_t(dds.size());
            request.width=request.height=0xffffffffu;
            request.mip_levels=1u;
            request.pool=request.filter=request.mip_filter=1u;
            owner.arcade_headlight_texture=pc_create_sampled_file_texture(device,request);
        }
    }
    return owner.arcade_headlight_texture;
}
// Port setting: the 956D88 banks are released so that 639CB8's column of the new language
// is loaded on their next use.
void native_sprite2d_reload_language(NativeRuntimeContext& c,PcSceneServices& device){
    auto& o=native_sprite2d(c);
    for(const auto& [bank,status]:o.bank_status){
        auto& b=o.state.banks[bank];
        enhancements::button_icons_note_bank(bank,{});
        for(const auto t:b.textures)if(t){pc_texture_forget_logical_size(t);pc_release_texture_reference(device,t);}
        if constexpr(!render::typed::native_renderer_required)typed_2d::textures().invalidate();
        b=PcSpriteBank{};
    }
    o.bank_status.clear();
    if(o.arcade_headlight_texture)pc_release_texture_reference(device,o.arcade_headlight_texture);
    o.arcade_headlight_texture=0;
    o.arcade_headlight_loaded=false;
}
namespace {
// 42C860 / 42C720's 42CFE0 record: token, rectangle, scale, position, colour.
void glyph_record(NativeSprite2d& o,const FrontendGlyph& g){
    std::array<std::uint8_t,0x48> r{};
    auto w32=[&](unsigned off,std::uint32_t v){std::memcpy(r.data()+off,&v,4);};
    auto wf=[&](unsigned off,float v){std::memcpy(r.data()+off,&v,4);};
    w32(0,g.token);w32(4,std::uint32_t(g.left));w32(8,std::uint32_t(g.top));w32(0xc,std::uint32_t(g.right));w32(0x10,std::uint32_t(g.bottom));
    wf(0x14,g.scale_x);wf(0x18,g.scale_y);wf(0x24,g.x);wf(0x28,g.y);w32(0x2c,g.color);
    pc_image_record_42cfe0(o.state,r,float(std::int32_t(g.mode)));
}
}
void native_sprite2d_glyph_records(NativeRuntimeContext& c,PcSceneServices& device,const std::vector<FrontendGlyph>& glyphs){
    if(glyphs.empty())return;
    auto& o=native_sprite2d(c);ensure_bank(c,o,device,0u);       // bank 0: the font XST
    o.state.update_index_8a8cdc=c.frame_state.update_index_8a8cdc;
    for(const auto& g:glyphs)glyph_record(o,g);
}
NativeSprite2d& native_sprite2d(NativeRuntimeContext& c){
    if(!c.sprite2d)c.sprite2d=std::make_shared<NativeSprite2d>();
    return *c.sprite2d;
}
bool native_sprite2d_event(NativeRuntimeContext& c,std::uint32_t callback){
    if(callback!=0x427e30u&&(callback!=0x427f70u||(c.mode_state.current!=16u&&!native_race_end_mode_active(c.mode_state.current))))return false;
    auto& o=native_sprite2d(c);auto& pool=c.event_function36.frontend_sprites;
    if(callback==0x427e30u){SpraniGlobals g{};sprani_init_427e30(pool,g);o.state.id_7551b4=g.current_7551b4;++o.inits_398;o.last_init_mode=c.mode_state.current;}
    else{pool.tick(sprani_clock_427f70(1u,std::int32_t(c.frame_state.update_index_8a8cdc),0,c.event_function36.title_pause_flag_95b214));++o.controls_398;}
    return true;
}
void native_sprite2d_set_frontend(NativeRuntimeContext& c,const std::vector<FrontendGlyph>& glyphs,const std::vector<FrontendListImage>& images,
                                  const std::vector<FrontendWindowIcon>& icons){
    auto& o=native_sprite2d(c);o.glyphs=glyphs;o.images=images;o.icons=icons;
}
// 414A40's [95AF18] / [8A8C04] (the open Bink movie and its frame texture): the host's decoded frame.
void native_sprite2d_set_movie(NativeRuntimeContext& c,const std::uint8_t* rgba,std::uint32_t width,std::uint32_t height,std::uint64_t frame){
    auto& o=native_sprite2d(c);o.movie_rgba=rgba;o.movie_width=width;o.movie_height=height;o.movie_frame=frame;
}
namespace {
bool update_native_movie_texture(NativeSprite2d& movie){
    namespace typed=render::typed;
    auto& backend=typed::backend();
    auto* resources=backend.resources.load(std::memory_order_acquire);
    if(!resources)return false;
    const auto width=movie.movie_width,height=movie.movie_height;
    const typed::View<std::uint8_t> pixels{movie.movie_rgba,std::size_t(width)*height*4u};
    const auto previous=backend.texture_tokens.find(movie.movie_texture);
    if(!previous||previous->width!=width||previous->height!=height){
        const typed::TextureLevel level{pixels,width,height,width*4u,0u,0u};
        const auto texture=resources->create_texture({typed::TextureFormat::Rgba8,width,height,1u,1u,{&level,1u}});
        const auto token=backend.texture_tokens.publish(*resources,{texture,width,height,1u,1u,true});
        if(!token)return false;
        backend.texture_tokens.release(movie.movie_texture);
        movie.movie_texture=token;
        movie.movie_texture_width=width;movie.movie_texture_height=height;
    }else{
        if(movie.movie_uploaded==movie.movie_frame)return true;
        if(!resources->update_rgba8_texture(previous->handle,pixels))return false;
    }
    movie.movie_uploaded=movie.movie_frame;
    ++movie.movie_uploads;
    return true;
}
bool update_device_movie_texture(NativeSprite2d& o,PcSceneServices& device){
    if(!o.movie_texture||o.movie_texture_width!=o.movie_width||o.movie_texture_height!=o.movie_height){
        if(o.movie_surface)device.release(o.movie_surface);
        if(o.movie_texture)device.release(o.movie_texture);
        o.movie_surface=0;o.movie_uploaded=~0ull;
        o.movie_texture=device.create_texture(o.movie_width,o.movie_height,1u,1u,0x15u,0u);   // 414C00: D3DXCreateTexture(.., 1, 1, A8R8G8B8, 0, ..)
        o.movie_texture_width=o.movie_width;o.movie_texture_height=o.movie_height;
        if(o.movie_texture)o.movie_surface=device.get_surface_level(o.movie_texture,0u);
    }
    if(!o.movie_texture||!o.movie_surface)return false;
    if(o.movie_uploaded!=o.movie_frame){
        std::uint32_t pitch=0;
        auto* texels=device.lock_rect(o.movie_surface,pitch);
        if(!texels||pitch<o.movie_width*4u)return false;
        for(std::uint32_t y=0;y<o.movie_height;++y){                     // RGBA rows to B,G,R,A texels
            const auto* s=o.movie_rgba+std::size_t(y)*o.movie_width*4u;auto* d=texels+std::size_t(y)*pitch;
            for(std::uint32_t x=0;x<o.movie_width;++x){   // one word per texel: R and B swapped
                std::uint32_t v;std::memcpy(&v,s+x*4,4);v=(v&0xff00ff00u)|((v>>16)&0xffu)|((v&0xffu)<<16);std::memcpy(d+x*4,&v,4);}
        }
        device.unlock_rect(o.movie_surface);
        o.movie_uploaded=o.movie_frame;++o.movie_uploads;
    }
    return true;
}
// 414A40: draw the open movie as a 640x480 quad in the same 2D queue as the title prompt.
void movie_414a40(NativeSprite2d& o,PcSceneServices& device,std::uint32_t update_index){
    if(!o.movie_rgba||!o.movie_width||!o.movie_height)return;
    const bool ready=render::typed::native_renderer_required?update_native_movie_texture(o):update_device_movie_texture(o,device);
    if(!ready){++o.movie_failures;return;}
    o.state.update_index_8a8cdc=update_index;
    pc_movie_414a40(o.state,o.movie_texture,1.0f,1.0f);
    ++o.movie_draws;
}
}
bool native_sprite2d_display(NativeRuntimeContext& c,PcSceneRenderer& r,std::uint32_t callback){
    if(callback==0x414a40u){
        movie_414a40(native_sprite2d(c),r.flush_context().device,c.frame_state.update_index_8a8cdc);
        return true;
    }
    if(callback==0x49e4b0u){
        // Event 405 display: the frontend UI's image and text submissions of
        // this frame into the 2D queue (the widget displays' 42D280 / 42D300
        // and 42C860 -> 42CFE0 calls, images first).
        auto& o=native_sprite2d(c);auto& device=r.flush_context().device;
        if(o.images.empty()&&o.glyphs.empty()&&o.icons.empty())return true;
        ensure_bank(c,o,device,0u);ensure_bank(c,o,device,3u);
        o.state.update_index_8a8cdc=c.frame_state.update_index_8a8cdc;
        for(const auto& im:o.images){
            if(im.pc==0x42d280u)pc_image_42d280(o.state,im.token,im.x,im.y,std::uint32_t(im.frame),im.layer,im.color);
            else if(im.pc==0x42d300u)pc_image_42d300(o.state,im.mode,im.token,im.x,im.y,im.width,im.height,im.layer,im.color);
        }
        if(dev_hooks().trace_glyphs){std::fprintf(stderr,"49E4B0 glyphs:");for(const auto& g:o.glyphs)std::fprintf(stderr," [t%u m%u %.0f,%.0f c%08x]",g.token,g.mode,g.x,g.y,g.color);std::fprintf(stderr,"\n");}
        for(const auto& g:o.glyphs)glyph_record(o,g);
        // 429530(token, x, y, layer, frame): 428A10 under T(x, y) (race_hud
        // sprani_draw_428a10), then 429460 with that matrix and blend stack.
        auto& pool=c.event_function36.frontend_sprites;auto& stack=r.matrices();
        for(const auto& ic:o.icons){
            ensure_bank(c,o,device,ic.token>>16);
            SpraniGlobals g{};g.current_7551b4=o.state.id_7551b4;
            std::vector<SpraniDraw> draws;std::array<float,3> blend{};
            auto t=sprani_translation(ic.x,ic.y);
            t[0]=t[5]=ic.size/28.f;t[5]*=ic.vertical_scale;
            if(!sprani_draw_428a10(pool,g,stack,ic.token,&t,std::uint32_t(ic.layer),ic.frame,1.0f,1.0f,0.0f,draws,blend))continue;
            for(const auto& d:draws){
                const auto root=pc_sprani_scene_root(o.state,d.token);
                if(!root){++o.state.pool_missing_roots;continue;}
                driving::pc_matrix_push(stack);
                auto top=stack.current();for(unsigned k=0;k<16;++k)top.putf(k*4,d.matrix[k]);
                o.state.blend_9564e0=blend;o.state.id_7551b4=d.id_7551b4;o.state.mask_986b28=0;
                pc_sprani_render_429460(o.state,device,stack,root,d.frame,d.scale,d.layer);
                driving::pc_matrix_pop(stack);
            }
        }
        ++o.ui_displays;o.ui_glyphs+=std::uint32_t(o.glyphs.size());o.ui_images+=std::uint32_t(o.images.size());o.ui_icons+=std::uint32_t(o.icons.size());
        return true;
    }
    if(callback!=0x428170u)return false;
    auto& o=native_sprite2d(c);auto& pool=c.event_function36.frontend_sprites;
    auto& device=r.flush_context().device;
    for(const auto& in:pool.instances())if(in.allocated&&in.visible)ensure_bank(c,o,device,in.token>>16);
    o.state.update_index_8a8cdc=c.frame_state.update_index_8a8cdc;
    pc_sprite_pool_display_428170(o.state,device,r.matrices(),pool);
    ++o.displays;
    return true;
}
// 42D710: the frame leaf flushing the 2D sprite queue (449050 end, arg 0x15).
// Port (R101): the banks the frontend installs whole as its menus open (SUMO_FE_CVT 0x44 at the main menu, 129 textures;
// ETC_CVT 0x2C, the font bank 0 and bank 3 with the first windows; fixed banks, whatever the player does): read from boot
// and made ahead (pack_ahead_queue). The boot's own splash bank (0x47) is installed by the first frames: nothing earlier.
constexpr std::uint32_t FrontendBanks[]{0x47u,0x44u,0x2cu,0x00u,0x03u};   // 0x47 SPLASH_CVT: the boot's splash (R101 b)
void prefetch_frontend_banks(NativeRuntimeContext& c,NativeSprite2d& o){
    auto* store=c.event_function36.retail_assets;if(!store)return;
    static std::set<std::uint32_t> asked;
    for(auto it=o.prefetch_reads.begin();it!=o.prefetch_reads.end();)   // (as prefetch_race_end_banks: the reads done kept)
        if((*it)->done){(void)retail_asset_cache_read(*store,**it);it=o.prefetch_reads.erase(it);}else ++it;
    for(const auto bank:FrontendBanks){
        if(o.bank_status.count(bank))continue;
        const auto xst=xst_path_639cb8(bank,native_race_end(c).language_7d2698);if(xst.empty())continue;
        if(asked.insert(bank).second){
            if(bank>=0x20u&&AniPath755860[bank-0x20u]&&!retail_asset_cached(*store,AniPath755860[bank-0x20u],true))o.prefetch_reads.push_back(retail_asset_guest_path_async(*store,AniPath755860[bank-0x20u],true));
            if(!retail_asset_cached(*store,xst,true))o.prefetch_reads.push_back(retail_asset_guest_path_async(*store,xst,true));
        }
        if(!g_ahead.count(xst))if(const auto* bytes=retail_asset_cached(*store,xst,true))pack_ahead_queue(xst,*bytes,bank,native_race_end(c).language_7d2698);
    }
}
void native_sprite2d_boot_prefetch(NativeRuntimeContext& c){
    if(!c.event_function36.retail_assets)return;
    enhancements::texture_packs_use_launch_folder();   // the packs beside options.ini (as ensure_bank)
    prefetch_frontend_banks(c,native_sprite2d(c));
}
bool native_sprite2d_leaf(NativeRuntimeContext& c,PcSceneRenderer& r,std::uint32_t pc,std::uint32_t arg){
    if(pc!=0x42d710u)return false;
    auto& o=native_sprite2d(c);auto& fc=r.flush_context();
    prefetch_race_end_banks(c,o);
    prefetch_frontend_banks(c,o);   // R101
    // The race's 2D banks installed on its loading screen, not at their first use in the race (with an HD
    // pack, their textures made on the game thread were the slow race frames, PS5 11-06). Not CLAR_RANK
    // (0x3F): installed early it changed the race's picture from stage 2 on (the optimisation thread's
    // checks: 107 of 151 captures; the 11 others, together, 151 of 151); it stays a first use.
    if(c.mode_state.current==13u)
        for(const auto bank:{0x2bu,0x32u,0x33u,0x34u,0x43u,0x2du,0x3du,0x3eu,0x40u,0x41u,0x42u})ensure_bank(c,o,fc.device,bank);
    const auto before=o.state.draws;
    PcSceneSprite* sprite=nullptr;
#if !OR2_NATIVE_SCENE_SERVICES
    if constexpr(!render::typed::native_renderer_required)sprite=fc.device.sprite();
#endif
    o.state.sprite_95b218=render::typed::native_renderer_required?typed_2d::active():sprite!=nullptr;
    // OR2_2D_DUMP=N (diagnostic): every Nth flush, the queued nodes ("2dq <flush>: ...").
    {static const unsigned every=std::getenv("OR2_2D_DUMP")?unsigned(std::strtoul(std::getenv("OR2_2D_DUMP"),nullptr,10)):0u;
     if(every&&o.flushes%every==0u)std::fprintf(stderr,"2dq %u mode %u:%s\n",unsigned(o.flushes),unsigned(c.mode_state.current),pc_2d_queue_dump(o.state).c_str());}
    pc_2d_flush_42d710(o.state,fc,sprite,0,arg,r.frame().layer_7d25f0);
    // The shared diagnostics bypass the game's bounded sprite queue. Two draws,
    // including the scrolling graph, replace hundreds of individual glyph draws.
    if(!g_pc_overlay_text.empty()&&arg>20u){
        const gameplay_diag::DebugUiScope keep_info;
        const auto* fonts=c.event_function36.frontend_fonts;
        if(fonts&&fonts->fonts[9].token==9u){
            ensure_bank(c,o,fc.device,0u);
            if(o.state.banks[0].textures.size()>9u)
                enhancements::draw_performance_overlay(fc.device,fonts->fonts[9],o.state.banks[0].textures[9],
                    g_pc_overlay_text,o.state.screen_740c94,o.state.screen_740c98,o.performance_overlay);
        }
    }
#if OR2_GAMEPLAY_DIAGNOSTICS
    if(arg>20u&&enhancements::gameplay_debug_visible()){
        const auto* fonts=c.event_function36.frontend_fonts;
        if(fonts&&fonts->fonts[9].token==9u){
            ensure_bank(c,o,fc.device,0u);
            if(o.state.banks[0].textures.size()>9u){
                const gameplay_diag::DebugUiScope keep_inspector;
                enhancements::draw_text_panel(fc.device,fonts->fonts[9],o.state.banks[0].textures[9],
                    enhancements::gameplay_debug_rows(),2.f-fc.device.diagnostic_side(),g_pc_overlay_text.empty()?2.f:4.f+o.performance_overlay.height,150.f,6.5f/16.f,0xffffd080,
                    o.state.screen_740c94,o.state.screen_740c98,o.debug_overlay,true);
            }
        }
    }
#endif
    // Port enhancement (online_extras): the online chat and notices, bottom left above the help bar.
    if(arg>20u){
        const auto lines=enhancements::online_extras_panel();
        const auto* fonts=c.event_function36.frontend_fonts;
        if(!lines.empty()&&fonts&&fonts->fonts[9].token==9u){
            ensure_bank(c,o,fc.device,0u);
            if(o.state.banks[0].textures.size()>9u){
                std::vector<std::pair<std::string,std::uint32_t>> rows;for(const auto& l:lines)rows.push_back({l.text,l.colour});
                constexpr float Scale=0.72f;const float line=float(fonts->fonts[9].height)*Scale+2.f,top=388.f-8.f-line*float(rows.size());
                enhancements::draw_text_panel(fc.device,fonts->fonts[9],o.state.banks[0].textures[9],rows,8.f,top,520.f,Scale,0xffffc15c,
                    o.state.screen_740c94,o.state.screen_740c98,o.online_overlay);
            }
        }
    }
    o.last_flush_draws=o.state.draws-before;++o.flushes;
    if(o.last_flush_draws)++o.frames_drawn;
    return true;
}
std::string native_sprite2d_status(const NativeRuntimeContext& c){
    std::ostringstream s;
    if(!c.sprite2d){s<<"2D renderer: not used";return s.str();}
    const auto& o=*c.sprite2d;const auto& st=o.state;
    s<<"2D renderer event398 inits="<<o.inits_398<<" (last in mode "<<o.last_init_mode<<")"<<" controls="<<o.controls_398<<" displays="<<o.displays<<" ui_displays="<<o.ui_displays<<" glyphs="<<o.ui_glyphs<<" images="<<o.ui_images<<" icons="<<o.ui_icons<<" flushes="<<o.flushes<<" frames_drawn="<<o.frames_drawn<<" last_draws="<<o.last_flush_draws
     <<" movie_draws="<<o.movie_draws<<" movie_uploads="<<o.movie_uploads<<" movie_failures="<<o.movie_failures<<" pool_draws="<<st.pool_draws<<" missing_roots="<<st.pool_missing_roots<<" sprite_nodes="<<st.sprite_nodes<<" strips="<<st.sprite_draws;
    s<<std::hex<<" missing:";for(const auto& [pc,n]:st.missing_counts)s<<' '<<pc<<'x'<<std::dec<<n<<std::hex;
    s<<std::dec<<" banks:";for(const auto& [b,t]:o.bank_status)s<<" ["<<std::hex<<b<<std::dec<<": "<<t<<"]";
    return s.str();
}
}
