#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
namespace outrun::platform::ordinary_replay {
// Ops must explicitly certify: add_ref either throws before acquisition or
// returns after acquisition, and release never throws. Unknown devices cannot
// supply this certificate through existing generic PcD3D9Device APIs.
template<std::size_t Capacity=32> class UniqueReferenceLease {
    std::array<std::uint32_t,Capacity> handles_{};
    std::size_t count_{},acquired_{};
public:
    UniqueReferenceLease()=default;
    UniqueReferenceLease(const UniqueReferenceLease&)=delete;
    UniqueReferenceLease& operator=(const UniqueReferenceLease&)=delete;
    bool plan(const std::uint32_t* handles,std::size_t count)noexcept {
        if(acquired_||(count&&!handles))return false;
        count_=0;
        for(std::size_t i=0;i<count;++i){if(!handles[i])continue;bool duplicate=false;
            for(std::size_t j=0;j<count_;++j)duplicate|=handles_[j]==handles[i];
            if(duplicate)continue;
            if(count_==Capacity){count_=0;return false;}handles_[count_++]=handles[i];}
        return true;
    }
    template<class Ops> bool acquire(Ops& ops)noexcept {
        if(acquired_||!ops.transactional_ref_capability())return false;
        try{for(;acquired_<count_;++acquired_)ops.add_ref(handles_[acquired_]);return true;}
        catch(...){release(ops);return false;}
    }
    template<class Ops> void release(Ops& ops)noexcept {
        while(acquired_)ops.release(handles_[--acquired_]);
    }
    std::size_t planned()const noexcept{return count_;}
    std::size_t acquired()const noexcept{return acquired_;}
    // Deliberately no implicit release on an arbitrary destructor thread.
    // The renderer owner must call release at the ordered producer drain edge.
};
}
