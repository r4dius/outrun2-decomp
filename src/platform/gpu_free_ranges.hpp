#pragma once
// Reusable suballocations after the owning backend's GPU fence has passed.
#include <algorithm>
#include <cstdint>
#include <vector>
namespace outrun::platform {
class GpuFreeRanges {
public:
    struct Range {std::uint32_t block,offset,size;};
    bool take(std::uint32_t size,std::uint32_t alignment,Range& out){
        for(std::size_t i=0;i<ranges_.size();++i){
            const auto r=ranges_[i];const auto at=(std::uint64_t(r.offset)+alignment-1u)&~std::uint64_t(alignment-1u);
            if(at+size>std::uint64_t(r.offset)+r.size)continue;
            ranges_.erase(ranges_.begin()+i);out={r.block,std::uint32_t(at),size};
            if(at>r.offset)give({r.block,r.offset,std::uint32_t(at-r.offset)});
            if(at+size<std::uint64_t(r.offset)+r.size)give({r.block,std::uint32_t(at+size),std::uint32_t(r.offset+r.size-at-size)});
            return true;
        }
        return false;
    }
    void give(Range r){
        if(!r.size)return;
        auto at=std::lower_bound(ranges_.begin(),ranges_.end(),r,[](const Range& a,const Range& b){return a.block<b.block||(a.block==b.block&&a.offset<b.offset);});
        at=ranges_.insert(at,r);
        if(at!=ranges_.begin()){
            const auto prev=at-1;
            if(prev->block==at->block&&prev->offset+prev->size==at->offset){prev->size+=at->size;at=ranges_.erase(at)-1;}
        }
        if(at+1!=ranges_.end()&&at->block==(at+1)->block&&at->offset+at->size==(at+1)->offset){at->size+=(at+1)->size;ranges_.erase(at+1);}
    }
private:
    std::vector<Range> ranges_;
};
}
