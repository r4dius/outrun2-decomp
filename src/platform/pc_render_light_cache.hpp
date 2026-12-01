#pragma once
#include "platform/pc_render_cpu_cache.hpp"
#include "platform/pc_render_state.hpp"

namespace outrun::platform {
// Only local directions and positions are cached. View-dependent eye position,
// material colours, light intensity and device submissions remain live.
class PcWorldLightCache {
public:
    struct Constants {
        std::array<std::array<float,4>,5> direction{},position{};
    };
private:
    struct Entry {
        driving::PcMatrix16 inverse{};
        std::array<std::array<std::uint32_t,7>,5> light{};
        Constants constants;
        unsigned valid{};
        bool occupied{};
    };
    std::vector<Entry> entries_;
    unsigned environment_{~0u};
public:
    const Constants& get(const driving::PcMatrix16& inverse,const render_state::Light (&lights)[5],const std::uint32_t (&enabled)[5]){
        if(!(enabled[0]|enabled[1]|enabled[2]|enabled[3]|enabled[4])){static const Constants empty{};return empty;}
        const auto environment=render_cpu_math_key()|(unsigned(driving::pc_d3dx_cpu_profile())<<8);
        if(entries_.empty())entries_.resize(1024);
        if(environment!=environment_){for(auto& entry:entries_)entry.occupied=false;environment_=environment;}
        std::uint32_t words[16];std::memcpy(words,inverse.data(),64);
        std::uint32_t hash=0x811c9dc5u;for(auto word:words)hash=(hash^word)*0x01000193u;
        auto& entry=entries_[(hash^(hash>>15))&1023u];
        if(!entry.occupied||std::memcmp(entry.inverse.data(),inverse.data(),64)){
            entry.inverse=inverse;entry.valid=0;entry.occupied=true;
        }
        for(unsigned k=0;k<5;++k){
            if(!enabled[k])continue;
            const auto& light=lights[k];
            const std::array<std::uint32_t,7> key{light.type,light.direction[0],light.direction[1],light.direction[2],light.position[0],light.position[1],light.position[2]};
            if((entry.valid&(1u<<k))&&entry.light[k]==key)continue;
            entry.light[k]=key;entry.valid|=1u<<k;
            if(light.type!=1u){
                auto direction=driving::render_math::vec3_transform_normal({render_state::f32(light.direction[0]),render_state::f32(light.direction[1]),render_state::f32(light.direction[2])},inverse);
                direction=driving::render_math::vec3_normalize(direction);
                entry.constants.direction[k]={direction[0],direction[1],direction[2],0.f};
            }
            if(light.type!=3u){
                const auto position=driving::render_math::vec3_transform_coord({render_state::f32(light.position[0]),render_state::f32(light.position[1]),render_state::f32(light.position[2])},inverse);
                entry.constants.position[k]={position[0],position[1],position[2],0.f};
            }
        }
        return entry.constants;
    }
};
}
