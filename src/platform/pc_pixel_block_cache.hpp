#pragma once
#include "platform/pc_render_state.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace outrun::platform {
// Exact FIFO combiner cache. The sampled fingerprint only selects candidates;
// every hit compares all block bytes, including unused/history-dependent words.
class PcPixelBlockCache {
public:
    using Block=std::array<std::uint8_t,0x108>;
    static Block program_key(const render_state::CombinerBlock& block){
        Block key{};
        // The original linker permits out-of-array slot reads. Preserve its
        // full legacy key for those exceptional blocks instead of projecting it.
        if((block.slots&15u)>9u){std::memcpy(key.data(),&block,sizeof block);return key;}
        const auto copy=[&](std::size_t offset,std::size_t size){std::memcpy(key.data()+offset,reinterpret_cast<const std::uint8_t*>(&block)+offset,size);};
        copy(offsetof(render_state::CombinerBlock,alpha_op),sizeof block.alpha_op);
        copy(offsetof(render_state::CombinerBlock,alpha_arg),sizeof block.alpha_arg);
        copy(offsetof(render_state::CombinerBlock,colour_op),sizeof block.colour_op);
        copy(offsetof(render_state::CombinerBlock,colour_arg),sizeof block.colour_arg);
        copy(offsetof(render_state::CombinerBlock,slots),sizeof block.slots);
        copy(offsetof(render_state::CombinerBlock,bound_mask),sizeof block.bound_mask);
        return key;
    }
    struct Entry {
        Block block{};
        std::uint32_t hash{},quick{};
        std::array<std::uint32_t,16> shaders{};
        std::uint16_t shader_valid{};
        bool valid{};
    };
private:
    std::array<Entry,64> entries_{};
    std::array<std::uint64_t,128> buckets_{};
    std::array<std::uint8_t,64> bucket_of_{};
    unsigned next_{};
    static unsigned bucket(const Block& block){
        // Cover operation families and the live slot/binding words. Fingerprint
        // collisions are harmless and tested; no word is omitted from equality.
        std::uint32_t hash=0x811c9dc5u;
        for(unsigned at:{0u,32u,116u,148u,200u,232u,236u,240u}){
            std::uint32_t word;std::memcpy(&word,block.data()+at,4);
            hash=(hash^word)*16777619u;
        }
        hash^=hash>>16;hash^=hash>>8;
        return hash&127u;
    }
    static std::uint32_t reference_hash(const Block& block){
        std::uint32_t hash=0x811c9dc5u;
        for(unsigned at=0;at<block.size();at+=4){
            std::uint32_t word;std::memcpy(&word,block.data()+at,4);
            hash=(hash^word)*16777619u;
        }
        return hash;
    }
    static unsigned first_bit(std::uint64_t mask){
#if defined(__GNUC__) || defined(__clang__)
        return unsigned(__builtin_ctzll(mask));
#else
        // Compilers lower this portable power-of-two search to a bit scan.
        unsigned bit=0;
        if(!(mask&0xffffffffu)){mask>>=32;bit+=32;}
        if(!(mask&0xffffu)){mask>>=16;bit+=16;}
        if(!(mask&0xffu)){mask>>=8;bit+=8;}
        if(!(mask&0xfu)){mask>>=4;bit+=4;}
        if(!(mask&3u)){mask>>=2;bit+=2;}
        return bit+unsigned(!(mask&1u));
#endif
    }
public:
    Entry& acquire(const Block& block,bool indexed,bool& inserted){
        unsigned selected=0;
        std::uint32_t quick=0;
        if(indexed){
            selected=bucket(block);
            auto candidates=buckets_[selected];
            while(candidates){
                const auto index=first_bit(candidates);candidates&=candidates-1u;
                auto& entry=entries_[index];
                if(entry.block==block){inserted=false;return entry;}
            }
        }else{
            quick=reference_hash(block);
            for(auto& entry:entries_)
                if(entry.valid&&entry.quick==quick&&entry.block==block){inserted=false;return entry;}
        }
        if(!indexed)selected=bucket(block);
        const unsigned index=next_;next_=(next_+1u)%unsigned(entries_.size());
        auto& entry=entries_[index];
        if(entry.valid)buckets_[bucket_of_[index]]&=~(std::uint64_t(1)<<index);
        entry={};entry.block=block;entry.quick=indexed?reference_hash(block):quick;entry.valid=true;
        bucket_of_[index]=std::uint8_t(selected);buckets_[selected]|=std::uint64_t(1)<<index;
        inserted=true;return entry;
    }
    const auto& entries()const{return entries_;}
    unsigned next()const{return next_;}
    auto begin()const{return entries_.begin();}
    auto end()const{return entries_.end();}
};
}
