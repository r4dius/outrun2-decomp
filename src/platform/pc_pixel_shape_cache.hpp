#pragma once
#include "platform/pc_render_state.hpp"
#include <array>
#include <cstdint>
#include <cstring>

namespace outrun::platform {
// Exact code identity for single-entry stages. Complex/overflow combiners
// retain the original path. Uniform words do not select linked instructions.
class PcPixelShapeCache {
public:
    using Key=std::array<std::uint32_t,22>;
    struct Entry {Key key{};render_state::CombinerBlock block{};std::uint32_t shader{};bool exposure{},valid{};};
    struct Stats {std::uint64_t hits{},misses{},fallbacks{};};
    Stats stats;
    static bool key(const render_state::PixelPipeline& pipeline,unsigned variant,bool skip_final,Key& out){
        out={};unsigned counts=0;
        for(unsigned s=0;s<5;++s){
            const auto& stage=pipeline.stage[s];
            if(stage.colour_count>1u||stage.alpha_count>1u)return false;
            counts|=(stage.colour_count|(stage.alpha_count<<1))<<(s*2u);
            if(stage.colour_count){out[s*4u]=stage.entry[0].colour_op;out[s*4u+1u]=stage.entry[0].colour_arg;}
            if(stage.alpha_count){out[s*4u+2u]=stage.entry[0].alpha_op;out[s*4u+3u]=stage.entry[0].alpha_arg;}
        }
        unsigned bound=0;
        for(unsigned s=0;s<4;++s){if(pipeline.texture[s].bound>1u)return false;bound|=pipeline.texture[s].bound<<s;}
        out[20]=counts|(unsigned(skip_final)<<16)|(variant<<24);out[21]=bound;return true;
    }
    unsigned slot(const Key& key)const{
        // Only bucket selection is sampled; every hit compares all 88 bytes.
        std::uint32_t h=0x811c9dc5u;
        for(unsigned i:{0u,1u,2u,3u,16u,18u,20u,21u})h=(h^key[i])*16777619u;
        return (h^(h>>16))&127u;
    }
    Entry& entry(unsigned index){return entries_[index];}
    bool find(const Key& key,unsigned& index){
        index=slot(key);const auto& e=entries_[index];
        if(e.valid&&e.key==key){++stats.hits;return true;}
        ++stats.misses;return false;
    }
    void remember(unsigned index,const Key& key,const render_state::CombinerBlock& block,std::uint32_t shader,bool exposure){
        auto& e=entries_[index];e.key=key;e.block=block;e.shader=shader;e.exposure=exposure;e.valid=true;
    }
    using Constants=std::array<std::array<std::uint32_t,9>,2>;
    static Constants constants(const render_state::PixelPipeline& pipeline,bool skip_final){
        Constants out{};unsigned slot=0;
        for(unsigned s=0;s<5;++s){
            if(skip_final&&s==4)continue;
            const auto& stage=pipeline.stage[s];
            if(stage.colour_count||stage.alpha_count){out[0][slot]=stage.entry[0].constant_a;out[1][slot]=stage.entry[0].constant_b;++slot;}
        }
        return out;
    }
    static void materialize(render_state::CombinerBlock& block,const Entry& entry,const Constants& constants){
        // Preserve the original history words. Ordinary combiner assembly
        // overwrites these six arrays, the slot count and binding mask only.
        std::memcpy(block.alpha_op,entry.block.alpha_op,sizeof block.alpha_op);
        std::memcpy(block.alpha_arg,entry.block.alpha_arg,sizeof block.alpha_arg);
        std::memcpy(block.colour_op,entry.block.colour_op,sizeof block.colour_op);
        std::memcpy(block.colour_arg,entry.block.colour_arg,sizeof block.colour_arg);
        std::memcpy(block.constant_a,constants[0].data(),sizeof block.constant_a);
        std::memcpy(block.constant_b,constants[1].data(),sizeof block.constant_b);
        block.slots=entry.block.slots;block.bound_mask=entry.block.bound_mask;
    }
private:
    std::array<Entry,128> entries_{};
};
}
