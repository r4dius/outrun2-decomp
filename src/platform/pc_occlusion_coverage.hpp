#pragma once
#include "platform/pc_scene_services.hpp"
#include <cmath>
#include <limits>
namespace outrun::platform {
// One non-overlapping query, expressed in logical pixels for screen effects.
// Keep the density of the issued draw, including while its GPU work is pending.
struct PcOcclusionCoverage {
    double density{1.0};
    void begin(PcSceneServices& device,std::uint32_t query){
        device.query_issue(query,2);
        density=device.occlusion_sample_density();
        if(!(density>0.0)||!std::isfinite(density))density=1.0;
    }
    std::uint32_t get(PcSceneServices& device,std::uint32_t query,std::uint32_t& pixels)const{
        std::uint32_t samples{};const auto result=device.query_get_data(query,samples);
        if(result==0){const double n=double(samples)/density;
            pixels=n>=double(std::numeric_limits<std::uint32_t>::max())?std::numeric_limits<std::uint32_t>::max():std::uint32_t(n+0.5);}
        return result;
    }
};
}
