#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>

namespace outrun::platform {
// Answers belong only to one immutable-provider serial flush. Exact keys and
// fixed storage keep the repeated negative colour-list queries inexpensive.
class PcColourAltCache {
    struct Entry {std::uint32_t list{},key{},index{},value{};bool found{};};
    std::array<Entry,4> entries_{};
    unsigned size_{},next_{};
public:
    bool find(std::uint32_t list,std::uint32_t key,std::uint32_t index,bool& found,std::uint32_t& value)const{
        for(unsigned i=0;i<size_;++i){const auto& e=entries_[i];
            if(e.list==list&&e.key==key&&e.index==index){found=e.found;value=e.value;return true;}}
        return false;
    }
    void remember(std::uint32_t list,std::uint32_t key,std::uint32_t index,bool found,std::uint32_t value){
        entries_[next_]={list,key,index,value,found};next_=(next_+1u)%entries_.size();
        if(size_<entries_.size())++size_;
    }
};
static_assert(sizeof(PcColourAltCache)<=96,"Colour answers must stay small and allocation-free");
#if OR2_GAMEPLAY_DIAGNOSTICS
inline std::atomic<std::uint64_t> g_colour_alt_queries{},g_colour_alt_callbacks{},g_colour_alt_hits{},
    g_colour_alt_bank_resolutions{},g_colour_alt_bank_omitted{};
class PcColourAltObservation {
    bool enabled_{};
    std::uint64_t queries_{},callbacks_{},hits_{},banks_{},omitted_{};
public:
    explicit PcColourAltObservation(bool enabled):enabled_(enabled){}
    PcColourAltObservation(const PcColourAltObservation&){}
    ~PcColourAltObservation(){if(enabled_&&queries_){
        g_colour_alt_queries.fetch_add(queries_,std::memory_order_relaxed);
        g_colour_alt_callbacks.fetch_add(callbacks_,std::memory_order_relaxed);
        g_colour_alt_hits.fetch_add(hits_,std::memory_order_relaxed);
        g_colour_alt_bank_resolutions.fetch_add(banks_,std::memory_order_relaxed);
        g_colour_alt_bank_omitted.fetch_add(omitted_,std::memory_order_relaxed);
    }}
    void query(){if(enabled_)++queries_;}void callback(){if(enabled_)++callbacks_;}
    void hit(){if(enabled_)++hits_;}void bank(){if(enabled_)++banks_;}void omit(){if(enabled_)++omitted_;}
};
inline void pc_colour_alt_report(std::FILE* file,bool enabled){
    if(file)std::fprintf(file,"[colour alternatives] enabled=%u queries=%llu callbacks=%llu reused=%llu bank-resolutions=%llu bank-omitted=%llu; cumulative diagnostic work-counter observations, not milliseconds\n",
        unsigned(enabled),(unsigned long long)g_colour_alt_queries.load(std::memory_order_relaxed),
        (unsigned long long)g_colour_alt_callbacks.load(std::memory_order_relaxed),
        (unsigned long long)g_colour_alt_hits.load(std::memory_order_relaxed),
        (unsigned long long)g_colour_alt_bank_resolutions.load(std::memory_order_relaxed),
        (unsigned long long)g_colour_alt_bank_omitted.load(std::memory_order_relaxed));
}
#else
struct PcColourAltObservation {
    explicit PcColourAltObservation(bool){}
    void query(){}void callback(){}void hit(){}void bank(){}void omit(){}
};
inline void pc_colour_alt_report(std::FILE*,bool){}
#endif
}
