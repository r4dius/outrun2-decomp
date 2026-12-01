#pragma once
#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace outrun::render {
inline bool g_relay_batch_reuse=true;
// Experimental handoff policy, independent of storage reuse. Explicit fences,
// queries, copies and frame-end calls still publish immediately.
inline bool g_relay_grouped_publish=false;

class D3D9CommandBatch {
    std::vector<unsigned char> storage_;
    std::size_t used_{};
    bool reuse_{};
public:
    // Reserve before any pending-uniform emitter can clear its dirty masks.
    // Failure changes neither queued bytes nor the logical used range.
    void reserve_storage(std::size_t bytes){storage_.reserve(bytes);}
    bool empty()const{return used_==0;}
    std::size_t size()const{return used_;}
    const unsigned char* data()const{return storage_.data();}
    unsigned char* data(){return storage_.data();}
    void truncate(std::size_t size){
        if(size>used_)throw std::logic_error("Invalid render batch truncation");
        used_=size;if(!reuse_)storage_.resize(used_);
    }
    unsigned char* append(std::size_t bytes,bool reuse){
        if(reuse!=reuse_){storage_.resize(used_);reuse_=reuse;}
        const auto offset=used_,end=used_+bytes;
        if(!reuse)storage_.resize(end);
        else if(storage_.size()<end)storage_.resize(std::max(end,std::size_t(64u<<10)));
        used_=end;return storage_.data()+offset;
    }
    void clear(){used_=0;if(!reuse_)storage_.clear();}
};
}
