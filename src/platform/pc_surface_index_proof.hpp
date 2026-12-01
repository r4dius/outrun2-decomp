#pragma once
#include "platform/pc_surface_batch.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>

namespace outrun::platform {
// This source borrows the exact original IB upload bytes. Its owner guarantees
// that the storage remains alive and immutable for one serial proof scope.
// A live device handle, a final mutable PMT section or a hash is insufficient.
struct PcSurfaceIndexSource {
    const void* owner{};
    const std::uint8_t* indices{};
    std::size_t bytes{};
    std::uint32_t index_buffer{},vertices{};
    std::uint64_t revision{};
    bool operator==(const PcSurfaceIndexSource& other)const{
        return owner==other.owner&&indices==other.indices&&bytes==other.bytes&&
            index_buffer==other.index_buffer&&vertices==other.vertices&&revision==other.revision;
    }
};
namespace surface_index_detail {
inline bool same_range(const PcSurfaceRange& a,const PcSurfaceRange& b){
    return a.base_vertex==b.base_vertex&&a.vertices==b.vertices&&a.start==b.start&&a.primitives==b.primitives;
}
inline bool bounded(const PcSurfaceIndexSource& source,const PcSurfaceRange& range){
    if(!source.owner||!source.indices||!source.index_buffer||!source.vertices||
       source.vertices>PcSurfaceBatch::MaxVertices||range.base_vertex<0||!range.vertices||!range.primitives)return false;
    const auto base=std::uint32_t(range.base_vertex);
    if(base>=source.vertices||range.vertices>source.vertices-base)return false;
    return std::uint64_t(range.start)+std::uint64_t(range.primitives)+2u<=source.bytes/2u;
}
inline std::uint16_t read16(const std::uint8_t* address){
#if defined(OR2_SURFACE_INDEX_TEST_READ)
    // Only standalone contract tests replace the read, to count actual passes.
    return OR2_SURFACE_INDEX_TEST_READ(address);
#else
    std::uint16_t result;std::memcpy(&result,address,sizeof result);return result;
#endif
}
struct Read16 {
    std::uint16_t operator()(const std::uint8_t* address)const{return read16(address);}
};
template<class Reader>
bool validate(const PcSurfaceIndexSource& source,const PcSurfaceRange& range,Reader&& read){
    if(!bounded(source,range))return false;
    for(std::uint64_t i=0;i<std::uint64_t(range.primitives)+2u;++i){
        const auto index=read(source.indices+(std::uint64_t(range.start)+i)*2u);
        if(index>=range.vertices||std::uint64_t(std::uint32_t(range.base_vertex))+index>=source.vertices)return false;
    }
    return true;
}
}
class PcSurfaceIndexProofSet;
class PcSurfaceIndexProof {
    friend class PcSurfaceIndexProofSet;
    const PcSurfaceIndexProofSet* set_{};
    PcSurfaceIndexSource source_{};
    PcSurfaceRange range_{};
    std::uint64_t epoch_{};
    PcSurfaceIndexProof(const PcSurfaceIndexProofSet* set,const PcSurfaceIndexSource& source,const PcSurfaceRange& range,std::uint64_t epoch):
        set_(set),source_(source),range_(range),epoch_(epoch){}
public:
    PcSurfaceIndexProof()=default;
    // A token must not outlive its originating set. Every return/exception from
    // the serial run must end that scope before a bank can be replaced.
    bool valid_for(const PcSurfaceIndexSource& source,const PcSurfaceRange& range)const;
};
class PcSurfaceIndexProofSet {
    friend class PcSurfaceIndexProof;
    std::array<PcSurfaceRange,16> ranges_{};
    PcSurfaceIndexSource source_{};
    std::size_t count_{};
    std::uint64_t epoch_{};
    bool immutable_{};
    bool advance(){
        // Never reuse an epoch, even if a scope were renewed 2^64 times.
        if(epoch_==std::numeric_limits<std::uint64_t>::max())return false;
        ++epoch_;return true;
    }
public:
    PcSurfaceIndexProofSet()=default;
    PcSurfaceIndexProofSet(const PcSurfaceIndexProofSet&)=delete;
    PcSurfaceIndexProofSet& operator=(const PcSurfaceIndexProofSet&)=delete;
    PcSurfaceIndexProofSet(PcSurfaceIndexProofSet&&)=delete;
    PcSurfaceIndexProofSet& operator=(PcSurfaceIndexProofSet&&)=delete;
    void begin(const PcSurfaceIndexSource& source,bool immutable){
        immutable_=advance()&&immutable;source_=source;count_=0;
    }
    void end(){advance();count_=0;immutable_=false;source_={};}
    std::size_t cached_ranges()const{return count_;}
private:
    template<class Reader>
    PcSurfaceIndexProof prove_impl(const PcSurfaceIndexSource& source,const PcSurfaceRange& range,Reader&& read){
        if(!immutable_||!(source==source_)||!surface_index_detail::bounded(source,range))return {};
        for(std::size_t i=0;i<count_;++i)if(surface_index_detail::same_range(ranges_[i],range))
            return PcSurfaceIndexProof(this,source,range,epoch_);
        if(!surface_index_detail::validate(source,range,read))return {};
        // Overflow retains full validation without evicting issued proofs or
        // rejecting otherwise valid geometry. No map/allocation is required.
        if(count_<ranges_.size())ranges_[count_++]=range;
        return PcSurfaceIndexProof(this,source,range,epoch_);
    }
public:
    PcSurfaceIndexProof prove(const PcSurfaceIndexSource& source,const PcSurfaceRange& range){
        return prove_impl(source,range,surface_index_detail::Read16{});
    }
#if defined(OR2_SURFACE_INDEX_TEST_READ)
    template<class Reader>
    PcSurfaceIndexProof prove(const PcSurfaceIndexSource& source,const PcSurfaceRange& range,Reader&& read){
        return prove_impl(source,range,read);
    }
#endif
};
inline bool PcSurfaceIndexProof::valid_for(const PcSurfaceIndexSource& source,const PcSurfaceRange& range)const{
    return set_&&set_->immutable_&&epoch_==set_->epoch_&&source==source_&&source==set_->source_&&surface_index_detail::same_range(range,range_);
}
}
