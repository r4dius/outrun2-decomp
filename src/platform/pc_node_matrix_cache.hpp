#pragma once
#include "driving/pc_d3dx.hpp"
#include "driving/pc_x87.hpp"
#include <cstring>
#include <new>
#include <vector>

namespace outrun::platform {
// The caller supplies a cheap node-based slot hint. Both complete matrices and
// the arithmetic environment still decide equality, so collisions, mutable
// bank data, reloaded banks and changing object roots cannot reuse stale output.
class PcNodeMatrixCache {
    using Matrix=driving::PcMatrix16;
    struct Entry {Matrix local{},parent{},output{};unsigned environment{};bool valid{};};
    std::vector<Entry> entries_;
    Matrix fallback_{};
    bool allocation_unavailable_{};
public:
    static constexpr unsigned Capacity=4096;
    std::uint64_t hits{},misses{};
    static unsigned environment(){
        return (unsigned(driving::pc_d3dx_cpu_profile())<<8)|unsigned(driving::x87_precision());
    }
    const Matrix& multiply(unsigned hint,const Matrix& local,const Matrix& parent,unsigned math_environment){
        if(entries_.empty()&&!allocation_unavailable_){
            try{entries_.resize(Capacity);}catch(const std::bad_alloc&){allocation_unavailable_=true;}
        }
        if(allocation_unavailable_){fallback_=driving::pc_d3dx_matrix_multiply(local,parent);++misses;return fallback_;}
        auto& entry=entries_[hint&(Capacity-1)];
        if(!entry.valid||entry.environment!=math_environment||
           std::memcmp(entry.local.data(),local.data(),64)||std::memcmp(entry.parent.data(),parent.data(),64)){
            entry.local=local;entry.parent=parent;entry.environment=math_environment;
            entry.output=driving::pc_d3dx_matrix_multiply(local,parent);entry.valid=true;++misses;
        }else ++hits;
        return entry.output;
    }
};
}
