#pragma once
// Render-only history of rigid course props (cones, signs, balls). Physics
// retains its original 60 Hz matrices; each display layer borrows this pair.
#include "enhancements/frame_rate.hpp"
#include <array>
#include <cstdint>
#include <cstring>
#include <map>

namespace outrun::enhancements {
struct ObjectMotion {
    struct Pose {std::array<std::uint32_t,16> previous{};std::uint32_t model{};std::uint64_t generation{};};
    std::map<std::uint32_t,Pose> poses;
    void forget(std::uint32_t work){poses.erase(work);}
    void record(std::uint32_t work,std::uint32_t model,const std::array<std::uint32_t,16>& previous,const void* current){
        if(!display_frames()||std::memcmp(previous.data(),current,64)==0){forget(work);return;}
        poses[work]={previous,model,display_generation()};
    }
    const Pose* previous(std::uint32_t work,std::uint32_t model)const{
        if(!display_frames())return nullptr;
        const auto it=poses.find(work);
        return it!=poses.end()&&it->second.model==model&&it->second.generation==display_generation()?&it->second:nullptr;
    }
};
}
