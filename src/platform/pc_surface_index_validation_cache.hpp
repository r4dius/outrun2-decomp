#pragma once
#include "platform/pc_surface_batch_reference.hpp"
#include "platform/pc_surface_batch_indices.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <type_traits>
#include <vector>

namespace outrun::platform {
// Cache only an independent original-IB/encoded-index proof. The backend must
// still check its live shaders, resources, constants, streams, target and state.
//
// Source contents must remain unchanged between validation and reuse. Revoke
// the handle on successful Lock, Unlock, final Release and same-handle creation;
// bypass while locked. Change the nonzero epoch on BOTH sides of adoption or
// bulk replacement. Epoch zero is permanently uncacheable after wrap. Pointer
// equality and resource handles alone never establish immutable contents.
class PcSurfaceIndexValidationCache {
public:
    static constexpr std::size_t MaxEntries=32,MaxBytes=512u*1024u,MaxEntryBytes=128u*1024u;
    struct Stats {
        std::uint64_t hits{},full_checks{},successful_full_checks{},allocation_fallbacks{},uncached_successes{};
    };
    const Stats& stats()const{return stats_;}
    std::size_t entries()const{return entries_.size();}
    std::size_t retained_bytes()const{return retained_bytes_;}
    void clear(){entries_.clear();retained_bytes_=0;epoch_=0;}
    void invalidate(std::uint32_t handle){
        for(std::size_t i=0;i<entries_.size();){
            if(entries_[i].index_buffer==handle){retained_bytes_-=entries_[i].bytes();entries_.erase(entries_.begin()+i);}
            else ++i;
        }
    }
    bool validate(const PcSurfaceBatch& packet,const std::uint8_t* original,std::uint32_t original_bytes,
                  std::uint64_t source_epoch,bool allow_cache=true){
        if(!source_epoch){clear();allow_cache=false;}
        else if(epoch_!=source_epoch){clear();epoch_=source_epoch;}
        if(!allow_cache)invalidate(packet.index_buffer);
        // This deliberately runs on hits too: record frames/material/flags,
        // pointer/count/domain and resource IDs remain live, not cached state.
        if(!original||!pc_surface_batch_metadata_valid(packet))return false;
        if(allow_cache)for(const auto& entry:entries_){
            if(entry.matches(packet,original,original_bytes)){
                ++stats_.hits;return true;
            }
        }
        ++stats_.full_checks;
        if(!pc_surface_batch_indices_match(packet,original,original_bytes))return false;
        ++stats_.successful_full_checks;
        const std::uint64_t bytes=std::uint64_t(packet.record_count)*(sizeof(PcSurfaceRange)+sizeof(std::uint32_t))+
                                  std::uint64_t(packet.index_count)*sizeof(std::uint32_t);
        if(!allow_cache||bytes>MaxEntryBytes){++stats_.uncached_successes;return true;}
        try{
            Entry entry;entry.original=original;entry.original_bytes=original_bytes;
            entry.index_buffer=packet.index_buffer;entry.vertex_bytes=packet.vertex_bytes;entry.stride=packet.stride;
            entry.ranges.assign(packet.ranges,packet.ranges+packet.record_count);
            entry.flags.reserve(packet.record_count);
            for(std::uint32_t i=0;i<packet.record_count;++i)entry.flags.push_back(packet.records[i].reserved);
            entry.encoded.assign(packet.encoded_indices,packet.encoded_indices+packet.index_count);
            // At most one new bounded entry exists alongside the payload
            // budget. Reserve before eviction so allocation failure preserves
            // previous proofs and still submits this fully validated packet.
            entries_.reserve(MaxEntries);
            while(!entries_.empty()&&(entries_.size()==MaxEntries||retained_bytes_+bytes>MaxBytes)){
                retained_bytes_-=entries_.front().bytes();entries_.erase(entries_.begin());
            }
            retained_bytes_+=entry.bytes();entries_.push_back(std::move(entry));
        }catch(const std::bad_alloc&){++stats_.allocation_fallbacks;}
        return true;
    }
private:
    struct Entry {
        const std::uint8_t* original{};
        std::uint32_t original_bytes{},index_buffer{},vertex_bytes{},stride{};
        std::vector<PcSurfaceRange> ranges;
        std::vector<std::uint32_t> flags,encoded;
        std::size_t bytes()const{return ranges.size()*sizeof(PcSurfaceRange)+(flags.size()+encoded.size())*sizeof(std::uint32_t);}
        bool matches(const PcSurfaceBatch& packet,const std::uint8_t* source,std::uint32_t source_bytes)const{
            static_assert(std::is_trivially_copyable_v<PcSurfaceRange>&&sizeof(PcSurfaceRange)==16);
            if(original!=source||original_bytes!=source_bytes||index_buffer!=packet.index_buffer||
               vertex_bytes!=packet.vertex_bytes||stride!=packet.stride||ranges.size()!=packet.record_count||
               encoded.size()!=packet.index_count)return false;
            for(std::size_t i=0;i<flags.size();++i)if(flags[i]!=packet.records[i].reserved)return false;
            return !std::memcmp(ranges.data(),packet.ranges,ranges.size()*sizeof(PcSurfaceRange))&&
                   !std::memcmp(encoded.data(),packet.encoded_indices,encoded.size()*sizeof(std::uint32_t));
        }
    };
    std::vector<Entry> entries_;
    std::uint64_t epoch_{};
    std::size_t retained_bytes_{};
    Stats stats_;
};
}
