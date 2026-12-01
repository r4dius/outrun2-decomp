#pragma once
#include <algorithm>
#include <cstdint>
namespace outrun::platform {
class PcReflectionSchedule {
    std::uint32_t cube_{},initialized_{};
public:
    void reset(){cube_=initialized_=0;}
    bool ready()const noexcept{return initialized_==63u;}
    unsigned count(std::uint32_t cube,unsigned requested,unsigned budget){
        if(cube!=cube_){cube_=cube;initialized_=0;}
        // Populate every new cube face before reducing its temporal cadence.
        return budget&&ready()?std::min(requested,budget):requested;
    }
    void rendered(unsigned face){if(face<6u)initialized_|=1u<<face;}
};
}
