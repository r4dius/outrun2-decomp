    // Bounded forward read copy, included inside PcRaceMemory's public section.
    // The caller owns live writable destination bytes and serializes this memory.
    // No source pointer escapes this call; refused shapes use the original loop.
    enum class ForwardCopyRefusal : unsigned {
        PendingRemap, Lazy, GuestWrap, HostRange, MetadataAlias, RegionBudget,
        OversizedRegion, PartialOverlay, DestinationOverlap, Unmapped, Count
    };
    struct ForwardCopyCounts {
        std::uint64_t calls{},empty_calls{},bulk_copies{},bulk_bytes{},region_tests{};
        std::uint64_t fallback_reads{},fallback_writes{};
        std::array<std::uint64_t,unsigned(ForwardCopyRefusal::Count)> refusals{};
    };
    static constexpr unsigned ForwardCopyRegionBudget=1024u;
    // True means a nonempty one-owner memcpy ran. False means the original
    // byte loop ran (or n==0). Faults preserve its successful prefix and first read.
    // Optional counts must not alias source/destination/owner storage.
    bool copy_read_forward(std::uint32_t source,std::uint8_t* destination,std::size_t n,
                           ForwardCopyCounts* counts=nullptr) const {
        if(counts)++counts->calls;
        if(!n){if(counts)++counts->empty_calls;return false;}
        const auto refuse=[&](ForwardCopyRefusal why){
            if(counts)++counts->refusals[unsigned(why)];return false;
        };
        const auto bulk=[&](){
            // Do not finalize even a complete pending remap here: the original
            // first u8 owns that observable lifecycle/version transition.
            if(remap_)return refuse(ForwardCopyRefusal::PendingRemap);
            if(lazy_fill_||lazy_range_)return refuse(ForwardCopyRefusal::Lazy);
            constexpr std::uint64_t GuestEnd=std::uint64_t{1}<<32;
            if(n>GuestEnd-source)return refuse(ForwardCopyRefusal::GuestWrap);
            constexpr auto HostMax=~std::uintptr_t{0};
            const auto target=reinterpret_cast<std::uintptr_t>(destination);
            if(!destination||n>HostMax-target)return refuse(ForwardCopyRefusal::HostRange);
            const auto overlaps=[&](const void* pointer,std::size_t bytes){
                if(!bytes)return false;
                const auto at=reinterpret_cast<std::uintptr_t>(pointer);
                if(bytes>HostMax-at)return true;
                return target<at+bytes&&at<target+n;
            };
            if(overlaps(this,sizeof(*this))||
               overlaps(regions_.data(),regions_.size()*sizeof(Region)))
                return refuse(ForwardCopyRefusal::MetadataAlias);
            const std::uint64_t lo=source,hi=lo+n;
            unsigned examined=0;
            // The FIRST overlapping region dominates every byte only if it
            // covers the complete interval. Never skip a newer partial overlay.
            for(std::size_t i=regions_.size();i-->0;){
                if(examined==ForwardCopyRegionBudget)return refuse(ForwardCopyRefusal::RegionBudget);
                ++examined;if(counts)++counts->region_tests;
                const auto& region=regions_[i];if(!region.size)continue;
                if(region.size>GuestEnd)return refuse(ForwardCopyRefusal::OversizedRegion);
                const std::uint64_t rlo=region.base,rhi=rlo+region.size;
                if(hi<=rlo||lo>=rhi)continue;
                if(lo<rlo||hi>rhi)return refuse(ForwardCopyRefusal::PartialOverlay);
                const auto offset=std::size_t(lo-rlo);
                const auto storage=reinterpret_cast<std::uintptr_t>(region.data);
                if(!region.data||offset>HostMax-storage||n>HostMax-(storage+offset))
                    return refuse(ForwardCopyRefusal::HostRange);
                const auto address=storage+offset;
                if(target<address+n&&address<target+n)
                    return refuse(ForwardCopyRefusal::DestinationOverlap);
                // Reads of map_const regions are permitted. No writable view,
                // mapped()/find()/build(), cache, reference or allocation is used.
                std::memcpy(destination,region.data+offset,n);
                if(counts){++counts->bulk_copies;counts->bulk_bytes+=n;}
                return true;
            }
            return refuse(ForwardCopyRefusal::Unmapped);
        };
        if(bulk())return true;
        for(std::size_t i=0;i<n;++i){
            if(counts)++counts->fallback_reads;
            destination[i]=u8(source+std::uint32_t(i));
            if(counts)++counts->fallback_writes;
        }
        return false;
    }
