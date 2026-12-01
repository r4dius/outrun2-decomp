#pragma once
// PC race course AREA manager (event 390, function 0):
//   init 44CB00, control 44F7C0 (= 44E590 area loader state machine,
//   44CF00 stage loader state machine, tail 44F190 event-object/ending
//   state), display 44F120 (44DE10 course geometry, 44E290 stage objects),
//   destroy 44B7F0.
// The port is a line-by-line transliteration over PC addresses: every global
// it reads or writes is addressed by its PC address in a PcRaceMemory whose
// regions the caller maps (the area block 7D2D80..7D34C8 and the area .data
// words 635F2C..636BC4 live in PcRaceAreaState; the course table/descriptor
// data, geometry files, car 799D18 fields, stage objects 79ECC8 etc. are
// mapped by their owner). Reading an unmapped address throws
// PcRaceUnmapped: nothing is ever invented for missing data.
// Every PC function outside the area module is reached through one service
// call (PcRaceCall: entry PC, EAX/ECX register arguments and the stack
// arguments in PC order; the service returns the original EAX). The render
// leaves (405360, 4052B0, 4052C0, 4044E0 ...) are appended to a draw list
// with the current matrix, like PcVehicleDrawCall, for the caller to execute
// on the renderer.
#include "driving/pc_matrix_stack.hpp"
#include "platform/vehicle_model_draw.hpp"
#include <array>
#include <cstdint>
#include <cstring>
#include <functional>
#include <memory>
#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>
namespace outrun::enhancements {struct ObjectMotion;}
namespace outrun::platform {
struct PcRaceUnmapped : std::out_of_range {
    std::uint32_t address;
    PcRaceUnmapped(std::uint32_t a,std::size_t n);
};
// Byte regions addressed by 32-bit PC addresses. Regions are not owned.
class PcRaceMemory {
public:
    struct Region { std::uint32_t base; std::uint8_t* data; std::size_t size; bool writable; };
    // Does not finalize a remap, build a table, run a fill or change revisions.
    // The borrowed prefix expires at the next mapping operation.
    struct CurrentPrefixView {
        const Region* data;std::size_t size;bool remapping,reads_may_fill;
    };
    CurrentPrefixView current_prefix_view()const noexcept{
        return {regions_.data(),remap_?cursor_:regions_.size(),remap_,bool(lazy_fill_||lazy_range_)};
    }
    void map(std::uint32_t base,std::uint8_t* data,std::size_t size){map_entry({base,data,size,true});}
    void map_const(std::uint32_t base,const std::uint8_t* data,std::size_t size){map_entry({base,const_cast<std::uint8_t*>(data),size,false});}
    // A fixed list of constant ranges ({base, data, size}: the EXE ranges), mapped as one
    // block. In a remap, the same list found at the cursor (where it was mapped last, its first and
    // last regions the same) is taken whole; else each range is mapped.
    template<class E> void map_const_list(const E* list,std::size_t n){
        if(!n)return;
        if(remap_&&block_list_==static_cast<const void*>(list)&&block_at_==cursor_&&cursor_+n<=regions_.size()){
            const auto& f=regions_[cursor_];const auto& l=regions_[cursor_+n-1];
            if(f.base==list[0].base&&f.data==list[0].data&&f.size==list[0].size&&!f.writable&&
               l.base==list[n-1].base&&l.data==list[n-1].data&&l.size==list[n-1].size&&!l.writable){cursor_+=n;return;}
        }
        block_list_=list;block_at_=remap_?cursor_:regions_.size();
        for(std::size_t i=0;i<n;++i)map_const(list[i].base,list[i].data,list[i].size);
    }
    // The region list of src (regions()) mapped as one block, as map_const_list (version_).
    void map_regions_of(const PcRaceMemory& src){
        const auto& list=src.regions();const std::size_t n=list.size();
        if(!n)return;
        if(remap_&&rblock_src_==&src&&rblock_version_==src.version_&&rblock_n_==n&&rblock_at_==cursor_&&cursor_+n<=regions_.size()){
            const auto& f=regions_[cursor_];const auto& l=regions_[cursor_+n-1];
            if(same(f,list[0])&&same(l,list[n-1])){cursor_+=n;return;}
        }
        rblock_src_=&src;rblock_version_=src.version_;rblock_n_=n;rblock_at_=remap_?cursor_:regions_.size();
        for(const auto& r:list)map_entry(r);
    }
    // clear() starts a remap. Owners clear and map the same list before every call; each
    // map() then compares the next old region's base and size and takes the new data and permission
    // in place. The whole list again with the bases and sizes of the last built table keeps that
    // table (no list copy, no comparison in build()); the first difference, or any access before
    // the list ends, takes the original path with the list cut there.
    void clear(){
        if(!remap_){remap_=true;saved_dirty_=dirty_;saved_built_=built_;}
        cursor_=0;dirty_=true;lazy_fill_=nullptr;lazy_range_=nullptr;
    }
    // The regions at `a` / `b` are filled by `fill(user)` at the first data access to either
    // (at(), bytes(): before any view of them exists); mapped() does not fill. Dropped by clear().
    void set_lazy(std::uint32_t a,std::uint32_t b,void(*fill)(void*),void* user){
        if(a!=lazy_a_||b!=lazy_b_)pages_.bump();   // the pages mark the lazy regions
        pages_.lazy_tag=Pages::next_lazy_tag();     // no lazy page answers before its fill
        lazy_a_=a;lazy_b_=b;lazy_fill_=fill;lazy_range_=nullptr;lazy_user_=user;
        forget_hits();}   // no cached piece answers a lazy region before its fill
    // The regions at `a` / `b` filled page by page: an access to a 256-byte page not
    // filled since this arm calls fill(user, lo, hi) for the page's part [lo, hi) of its region first
    // (mapped() does not fill). lazy_pages_again(): a new arm (every page filled again at its next
    // access). Dropped by clear() and set_lazy().
    using LazyRangeFill=void(*)(void* user,std::uint32_t lo,std::uint32_t hi);
    void set_lazy_pages(std::uint32_t a,std::uint32_t b,LazyRangeFill fill,void* user){
        if(a!=lazy_a_||b!=lazy_b_)pages_.bump();
        lazy_a_=a;lazy_b_=b;lazy_fill_=nullptr;lazy_range_=fill;lazy_user_=user;
        lazy_pages_again();
    }
    void lazy_pages_again(){++lazy_epoch_;pages_.lazy_tag=Pages::next_lazy_tag();forget_hits();}   // the tag too
    std::size_t mark() const {finish_remap();return regions_.size();}
    void release(std::size_t mark){   // drops mappings made after mark
        finish_remap();
        if(mark>=regions_.size())return;
        regions_.resize(mark);++version_;if(mark<built_)dirty_=true;
    }
    // Before the table is current (mappings added since the last build), a newest-first scan
    // gives the same answer without building it: the newest region overlapping the access
    // owns it whole if it covers it, else the access straddles a piece edge (refused).
    // Owners that test mapped() between their map() calls build the table once, at the
    // first access, instead of at every test.
    bool mapped(std::uint32_t a,std::size_t n) const {
        if(remap_&&n)return scan(a,n,cursor_)!=nullptr;   // the list mapped so far
        return n&&dirty_?scan(a,n)!=nullptr:find(a,n)!=nullptr;}
    // The pieces of the last lookups answer again without a search while the
    // table is current and the access lies outside the overlays mapped since
    // (find() answers such an access from the table too; most accesses hit one).
    std::uint8_t* at(std::uint32_t a,std::size_t n,bool write=false) const {
        // The table's page directory (Built::dir); the region's data and permission are
        // this memory's. The former path is at_mid().
        if(!dirty_&&(std::uint64_t(a)+n<=overlay_lo_||a>=overlay_hi_))if(const auto* d=table_->dir.get())if(const std::uint16_t* l2=(*d)[a>>20].get()){
            const std::uint32_t k=l2[(a>>PageShift)&PageMask];
            if(k-1u<0xfffeu&&(a&(PageBytes-1u))+n<=PageBytes){
                const Region& r=regions_[k-1u];
                if((!write||r.writable)&&r.base!=lazy_a_&&r.base!=lazy_b_)return r.data+(a-r.base);
            }
        }
        return at_mid(a,n,write);
    }
    std::uint8_t* at_mid(std::uint32_t a,std::size_t n,bool write) const;   // race_area.cpp
private:
    std::uint8_t* at_mid_inline(std::uint32_t a,std::size_t n,bool write) const {
        const std::uint64_t lo=a,hi=lo+n;
        if(!dirty_&&(regions_.size()==built_||hi<=overlay_lo_||lo>=overlay_hi_)){
            {   // the direct page table (see Page)
                if(const Page* l2=pages_.l2(a)){
                    const Page& e=l2[(a>>PageShift)&PageMask];
                    if(e.gen!=pages_.gen){}
                    else if(e.flags&PageValid){
                        if((a&(PageBytes-1u))+n<=PageBytes&&(!write||(e.flags&PageWritable))&&
                           !((e.flags&PageLazy)&&(lazy_fill_||(lazy_range_&&e.lepoch!=lazy_epoch_))))
                            return reinterpret_cast<std::uint8_t*>(std::intptr_t(a)+e.delta);
                    }else if(e.flags&PageSplit){if(auto* p=split_lookup(std::size_t(e.delta),a,n,write))return p;}
                }
            }
            const auto& h=hits_[hit_slot(a)];if(lo>=h.lo&&hi<=h.hi&&(h.write||!write))return h.data+(a-h.base);
        }
        return at_slow(a,n,write);
    }
public:
    std::uint8_t u8(std::uint32_t a) const {return *at(a,1);}
#include "platform/pc_memory_copy_read.inc"
    std::int8_t i8(std::uint32_t a) const {return std::int8_t(u8(a));}
    std::uint16_t u16(std::uint32_t a) const {std::uint16_t v;std::memcpy(&v,at(a,2),2);return v;}
    std::int16_t i16(std::uint32_t a) const {return std::int16_t(u16(a));}
    std::uint32_t u32(std::uint32_t a) const {std::uint32_t v;std::memcpy(&v,at(a,4),4);return v;}
    std::int32_t i32(std::uint32_t a) const {return std::int32_t(u32(a));}
    float f32(std::uint32_t a) const {float v;std::memcpy(&v,at(a,4),4);return v;}
    void put8(std::uint32_t a,std::uint8_t v) const {*at(a,1,true)=v;}
    void put16(std::uint32_t a,std::uint16_t v) const {std::memcpy(at(a,2,true),&v,2);}
    void put32(std::uint32_t a,std::uint32_t v) const {std::memcpy(at(a,4,true),&v,4);}
    void putf(std::uint32_t a,float v) const {std::memcpy(at(a,4,true),&v,4);}
    // Bounded writable view (matrix leaves).
    driving::Bytes bytes(std::uint32_t a,std::size_t n) const {return driving::Bytes(at(a,n,true),n);}
    const std::vector<Region>& regions() const {finish_remap();return regions_;}
    // Region identity/order/storage/permissions, not the mutable contents.
    // A complete identical remap retains the token. Pair it with this object's
    // address: copy construction can retain another owner's revision.
    std::uint64_t layout_version() const {finish_remap();return version_;}
private:
    const Region* find(std::uint32_t a,std::size_t n) const;
    const Region* scan(std::uint32_t a,std::size_t n,std::size_t end=~std::size_t(0)) const {
        const std::uint64_t lo=a,hi=lo+n;
        for(auto it=regions_.rbegin()+std::ptrdiff_t(regions_.size()-std::min(end,regions_.size()));it!=regions_.rend();++it){
            if(!it->size)continue;
            const std::uint64_t rlo=it->base,rhi=rlo+it->size;
            if(hi<=rlo||lo>=rhi)continue;
            return lo>=rlo&&hi<=rhi?&*it:nullptr;
        }
        return nullptr;
    }
    std::uint8_t* at_slow(std::uint32_t a,std::size_t n,bool write) const;
    struct Hit { std::uint64_t lo{1},hi{0};std::uint32_t base{};std::uint8_t* data{};bool write{}; };
    // Direct-mapped by the address' 1 KB block: one compare per access (a car work or a record
    // block keeps its slot), instead of a scan of the last four pieces.
    static constexpr unsigned HitSlots=64;
    static unsigned hit_slot(std::uint32_t a){return (a>>10)&(HitSlots-1u);}
    mutable std::array<Hit,HitSlots> hits_{};
    void forget_hits() const {hits_.fill(Hit{});}
    std::uint32_t lazy_a_{},lazy_b_{};mutable void(*lazy_fill_)(void*){};void* lazy_user_{};
    // set_lazy_pages state: the arm's epoch and, per page of the two regions, the epoch it
    // was filled in (page index from the region's first page).
    LazyRangeFill lazy_range_{};std::uint32_t lazy_epoch_{1};
    mutable std::vector<std::uint32_t> lazy_filled_a_,lazy_filled_b_;
    void fill_lazy_pages(const Region& r,std::uint32_t a,std::size_t n) const;
    const void* block_list_{};std::size_t block_at_{~std::size_t(0)};   // map_const_list
    // Changes of regions_ (any region added, replaced by a different one or dropped).
    // Starts at a value no other memory had (a destroyed memory's address may be reused).
    static std::uint64_t fresh_version(){static std::uint64_t n=0;return (++n)<<32;}
    mutable std::uint64_t version_{fresh_version()};
    const PcRaceMemory* rblock_src_{};std::uint64_t rblock_version_{};std::size_t rblock_n_{},rblock_at_{~std::size_t(0)};
    static bool same(const Region& a,const Region& b){return a.base==b.base&&a.size==b.size&&a.data==b.data&&a.writable==b.writable;}
    mutable std::vector<Region> regions_;
    // Remap state: clear() .. the end of the same list (see clear()).
    mutable bool remap_{},saved_dirty_{};mutable std::size_t cursor_{},saved_built_{};
    // The direct page table. dir[a >> 20] -> 4096 pages of 256 bytes; a page lying inside one
    // piece of the table holds host - guest (delta) and the region's permission. Never copied
    // (a copied memory starts without one: its regions point elsewhere).
    // A page cut by piece edges (small cells, records) holds the first piece reaching it (PageSplit):
    // the pieces from there, in address order, answer without a search.
    static constexpr std::uint32_t PageValid=1u,PageWritable=2u,PageLazy=4u,PageSplit=8u;
    static constexpr std::uint32_t PageShift=8u,PageBytes=1u<<PageShift,PageMask=(1u<<(20u-PageShift))-1u,PagesPerMb=PageMask+1u;
    std::uint8_t* split_lookup(std::size_t k,std::uint32_t a,std::size_t n,bool write) const {
        const auto& pieces=table_->pieces;const std::uint64_t lo=a,hi=lo+n;
        for(;k<pieces.size()&&pieces[k].lo<hi;++k){
            const auto& p=pieces[k];
            if(lo>=p.lo&&hi<=p.hi){
                const auto& r=regions_[p.region];
                if((write&&!r.writable)||((lazy_fill_||lazy_range_)&&(r.base==lazy_a_||r.base==lazy_b_)))return nullptr;
                return r.data+(a-r.base);
            }
            if(p.hi>lo)return nullptr;   // straddles a piece edge: the original path refuses it
        }
        return nullptr;
    }
    // An entry is made at a miss for that page only, in the current generation; invalidating
    // the table is ++gen (entries of an older generation are ignored).
    // rtag / wtag: the tag a read / a write needs (gen or lazy_tag; 0: the long path).
    struct Page { std::intptr_t delta; std::uint32_t flags,gen,lepoch,rtag,wtag; };   // lepoch: set_lazy_pages
    struct Pages {
        using Dir=std::array<std::unique_ptr<Page[]>,4096>;
        std::unique_ptr<Dir> dir;std::uint32_t gen{1},lazy_tag{0x80000001u};
        static std::uint32_t next_lazy_tag(){static std::uint32_t t=0x80000001u;return ++t;}
        void bump(){++gen;lazy_tag=next_lazy_tag();}
        const Page* l2(std::uint32_t a)const{return dir?(*dir)[a>>20].get():nullptr;}
        Pages()=default;Pages(const Pages&){}Pages& operator=(const Pages&){dir.reset();bump();return *this;}
    };
    mutable Pages pages_;
    mutable unsigned kept_{};mutable bool data_changed_{};
    void fill_page(std::uint32_t a) const;
    void fill_table_page(std::uint32_t a) const;   // Built::dir
    void map_entry(const Region& r){
        if(remap_){
            if(cursor_<regions_.size()&&regions_[cursor_].base==r.base&&regions_[cursor_].size==r.size){
                if(regions_[cursor_].data!=r.data||regions_[cursor_].writable!=r.writable){data_changed_=true;++version_;}
                regions_[cursor_++]=r;return;}
            regions_.resize(cursor_);remap_=false;++version_;   // differs from here on: the original path (dirty_ is set)
        }
        regions_.push_back(r);++version_;added();
    }
    void finish_remap() const {
        if(!remap_)return;
        remap_=false;if(regions_.size()!=cursor_)++version_;regions_.resize(cursor_);
        if(!saved_dirty_&&table_&&cursor_==saved_built_){   // the built table's list again: it stays current
            dirty_=false;last_=0;last2_=0;built_=cursor_;overlay_lo_=~0ull;overlay_hi_=0;forget_hits();
            ++kept_;if(data_changed_)pages_.bump();   // the deltas follow the data
        }else{kept_=0;pages_.bump();}
        data_changed_=false;
    }
public:
    // Lookup table: the address space cut at every region edge, each piece
    // owned by the newest region covering it (later mappings shadow earlier
    // ones), sorted; rebuilt after a mapping change; last hit cached. An
    // access must lie inside one piece (an access straddling a shadowing
    // boundary is refused instead of reading the older region).
    struct Piece { std::uint64_t lo,hi; std::size_t region; };
    // A built table with the region list it was built from. The last 32 are
    // shared by every PcRaceMemory of the thread: owners that map the same list
    // for every call reuse the table instead of rebuilding it, including those
    // that map into a fresh PcRaceMemory each call (the race-end HUD, ~370
    // regions, the ghost frame, the car shadow volumes: up to 50 builds per
    // race frame on the console before).
    // dir, per 256-byte page, the region (+1) whose piece covers the page (0: not filled,
    // 0xFFFF: the former path); filled at the first miss on the page (fill_table_page).
    struct Built { std::vector<Region> regions; std::vector<Piece> pieces;
        using Dir=std::array<std::unique_ptr<std::uint16_t[]>,4096>; mutable std::unique_ptr<Dir> dir; };
private:
    mutable std::vector<Piece> scratch_;   // build() works here, then swaps into its cache entry
    mutable std::shared_ptr<const Built> table_;   // the current table (shared with the cache)
    mutable bool dirty_{true};
    mutable std::size_t last_{};
    // Regions [built_, size) were mapped after the last build (temporary
    // locals of a call, released again by its mark): looked up first, newest
    // first, instead of rebuilding the pieces for each of them.
    mutable std::size_t built_{};
    static constexpr std::size_t MaxOverlays=8;
    // Address span of the overlays mapped since the last build (an access
    // outside it skips their scan; kept as a superset after release()).
    mutable std::uint64_t overlay_lo_{~0ull},overlay_hi_{};
    mutable std::size_t last2_{};          // the piece hit before last_
    void added(){
        if(dirty_)return;
        const auto& r=regions_.back();
        if(r.size){overlay_lo_=std::min<std::uint64_t>(overlay_lo_,r.base);overlay_hi_=std::max<std::uint64_t>(overlay_hi_,std::uint64_t(r.base)+r.size);}
        if(regions_.size()-built_>MaxOverlays)dirty_=true;
    }
    void build() const;
};
// One call of a PC function outside the ported module (or a render leaf).
struct PcRaceCall {
    std::uint32_t pc{};
    std::uint32_t eax{},ecx{};            // register arguments (0 when unused)
    std::uint32_t argc{};
    std::array<std::uint32_t,12> args{};  // stack arguments, first = [esp+4]
    std::uint32_t esp{};                  // translated callers: the guest ESP at the call (by-value / later arguments)
    std::uint32_t edx{},ebx{},esi{},edi{}; // translated callers: the other register arguments (register-argument callees)
};
using PcRaceService=std::function<std::uint32_t(const PcRaceCall&)>;
// Symbolic addresses of PC stack locals passed to services by pointer (the
// service may write them through PcRaceMemory: the port maps them while the
// call runs).
constexpr std::uint32_t PcRaceLocal44E590=0x7fff0000u;   // 44E590 [esp+8] (46C380/4F03A0)
constexpr std::uint32_t PcRaceLocal44C310A=0x7fff0010u;  // 44C310 locals passed to 44FC60
constexpr std::uint32_t PcRaceLocal44C310B=0x7fff0014u;
// Pseudo PC of the Direct3D SetRenderState(state, value) calls in the draw
// list (IDirect3DDevice9 vtable +0xE4 through the device 89BD60).
constexpr std::uint32_t PcRaceSetRenderState=0x000000e4u;
constexpr std::uint32_t PcRaceTrafficShadow=0x000000e5u;
inline constexpr unsigned PcFlagmanExtraMotionCount=5;
struct PcRaceContext {
    PcRaceMemory& m;
    driving::PcMatrixStack& matrices;
    PcRaceService service;
    std::vector<PcVehicleDrawCall>* draws{}; // render leaves (display only)
    enhancements::ObjectMotion* object_motion{}; // optional native high-rate prop history
    bool arcade_course_model{}; // actual model bank, independent of the requested setting
    std::uint64_t section_list_revision{};
    // Native authored flagman clips; zero leaves the original six-slot cycle.
    std::array<std::uint32_t,PcFlagmanExtraMotionCount> flagman_extra_motions{};
    std::function<unsigned(std::uint32_t)> vehicle_visual_model{};
};
// Area module state: .bss block 7D2D80..7D34C8 and the module's .data words
// 635F2C..636BC4 (EXE initial image: 635F2C lookup cache, 636048 matrices,
// 636078.. event instance arrays, 6366B8 ending table, 63685C stage table,
// 6368C4 debug ending, 6369C0 event records, 636BB8 counter, 636BBC/636BC0).
struct PcRaceAreaState {
    static constexpr std::uint32_t BlockBase=0x7d2d80u,BlockEnd=0x7d34c8u;
    static constexpr std::uint32_t DataBase=0x635f2cu,DataEnd=0x636bc4u;
    std::vector<std::uint8_t> block=std::vector<std::uint8_t>(BlockEnd-BlockBase);
    std::vector<std::uint8_t> data;
    PcRaceAreaState(); // data = EXE image
    void map(PcRaceMemory& m){m.map(BlockBase,block.data(),block.size());m.map(DataBase,data.data(),data.size());}
};
// Read-only EXE tables the module reads (5D4DC8..5D5E58: 5D4DC8 course ->
// object ID table read at 44DFBE, 5D4FD8 16-byte
// kind records, 5D5408 0x14-byte course records).
void race_area_map_tables(PcRaceMemory& m);
extern std::uint8_t RaceAreaDataImage[0xc98];   // EXE .data 635F2C..636BC4
// Event callbacks. work is unused by the area callbacks (the PC ignores it).
void race_area_init_44cb00(PcRaceContext&);
void race_area_control_44f7c0(PcRaceContext&,std::uint32_t entry_ecx);
void race_area_display_44f120(PcRaceContext&);
// The car reflection cube's face scene (414050), as draw leaves like 44F120:
// 44CD30 the course environment model (the section model of [7D3188]+14: on a route
// (car +5C) when [7D2E88] == 0x14 (44CD63) the [7D2E60] objects 0 / 1 / 2 by
// the car's +64 position and the 451350 side; else the section node lists of [7D3070] for
// the [desc+60] objects, then 5D4ED0[[desc]]), between 4044E0(6) / 4044E0(7).
void race_env_model_44cd30(PcRaceContext&);
// 451C20(sky work [79F6DC]): the two layers' environment sky objects (+C, alpha +40 > [6281F0],
// matrix +50) on the inverse view 95DBA0 (411220), then 404540.
void race_env_sky_451c20(PcRaceContext&,std::uint32_t work);
void race_area_destroy_44b7f0(PcRaceContext&);
// Parts, exposed for the probes and for other modules.
void race_area_control_44e590(PcRaceContext&,std::uint32_t entry_ecx);
std::uint32_t race_area_stage_44cf00(PcRaceContext&);
void race_area_objects_44f190(PcRaceContext&);
void race_area_geometry_44de10(PcRaceContext&,std::uint32_t car,std::uint32_t desc);
void race_area_stage_draw_44e290(PcRaceContext&,std::uint32_t car,std::uint32_t desc);
std::uint32_t race_area_ending_44d410(PcRaceContext&);
void race_area_stats_44ede0(PcRaceContext&);
std::uint32_t race_area_geometry_load_44c310(PcRaceContext&,std::uint32_t token,std::uint32_t lane);
std::uint32_t race_area_fade_44c530(PcRaceContext&);
std::uint32_t race_area_record_44c8d0(const PcRaceMemory&,std::uint32_t id);
std::uint32_t race_area_value_44c940(PcRaceMemory&,std::uint32_t id);
void race_area_sky_ids_44c420(PcRaceContext&,std::uint32_t out,std::uint32_t second);
std::uint32_t race_area_sky_time_44c610(const PcRaceMemory&);
std::uint32_t race_area_sky_steps_44c640(const PcRaceMemory&);
}
