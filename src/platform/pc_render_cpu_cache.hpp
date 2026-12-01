#pragma once
#include "driving/pc_d3dx.hpp"
#include "driving/pc_x87.hpp"
#include "platform/pc_animation_blend_cache.hpp"
#include "platform/pc_colour_alt_cache.hpp"
#include <array>
#include <atomic>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>

namespace outrun::platform {
// Diagnostic reference selection; the normal renderer uses the equivalent
// cached paths. Platforms drain their render queues before changing it.
inline bool g_render_cpu_fast=true;
inline bool g_render_cpu_state_fast=true;
inline bool g_render_cpu_light_fast=false; // opt-in until native measurements justify the lookup cost
inline bool g_render_cpu_program_fast=false; // code-only combiner cache key; isolated native trial
inline bool g_render_cpu_colour_fast=false; // reuse identical material constants inside one flush
inline bool g_render_cpu_layers_fast=false; // reuse unchanged material texture layers inside one flush
inline bool g_render_cpu_shape_fast=false; // reuse linked single-entry stage programs before combiner assembly
inline bool g_render_animation_fast=true; // exact repeated frame/blend arithmetic within one flush
inline bool g_render_colour_alt_fast=true; // immutable colour answers and used alternate handles only
inline bool g_surface_disabled_dispatch_fast=true; // skip disabled optional collector call machinery
inline bool g_render_pixel_view_fast=true; // leave deferred blocks untouched until a real reader
#if OR2_GAMEPLAY_DIAGNOSTICS
inline std::atomic<std::uint64_t> g_pixel_view_materializations{};
inline void pc_pixel_view_report(std::FILE* file,bool enabled){
    if(file)std::fprintf(file,"[pixel view] enabled=%u materializations=%llu; cumulative diagnostic work-counter observations, not milliseconds\n",
        unsigned(enabled),(unsigned long long)g_pixel_view_materializations.load(std::memory_order_relaxed));
}
#else
inline void pc_pixel_view_report(std::FILE*,bool){}
#endif

inline unsigned render_cpu_math_key(){
#if defined(OR2_X87_CHEAP_RENDER)
    return 0; // render_math::matrix_inverse uses X87Render, independent of CPU profile/precision
#else
    return unsigned(driving::x87_precision());
#endif
}

// Owned by the renderer, whose state is already serialized. In particular,
// accessing this cache requires no emulated thread-local lookup on Switch.
class PcWorldInverseCache {
    using Matrix=driving::PcMatrix16;
    struct Entry {Matrix input{},output{};bool valid{},ok{};};
    std::vector<Entry> entries_;
    unsigned environment_{~0u};
public:
    // Caller-owned diagnostic observations. No counters are stored in the cache.
    // calculations includes cold raw calls; failure_hits is a subset of hits.
    struct Counters {
        std::uint64_t requests{},hits{},calculations{},failure_hits{},raw_unprepared{};
    };
    // Prepare while refusal/allocation failure can still take the ordinary path.
    bool prepare()noexcept{
        if(prepared())return true;
        try{entries_.resize(4096);return true;}catch(...){return false;}
    }
    bool prepared()const noexcept{return !entries_.empty();}
    void release()noexcept{
        // clear() would retain the device's allocation after detach.
        std::vector<Entry>{}.swap(entries_);environment_=~0u;
    }
    // Never allocate after a batch has been accepted. A cold owner computes the
    // original arithmetic directly, preserving the caller's failure carry.
    bool inverse_prepared(Matrix& output,const Matrix& input,Counters* counters=nullptr)noexcept{
        if(entries_.empty()){
            if(counters){++counters->requests;++counters->calculations;++counters->raw_unprepared;}
            return driving::render_math::matrix_inverse(output,input);
        }
        const unsigned environment=render_cpu_math_key();
        if(counters)return lookup_prepared<true>(output,input,environment,counters);
        return lookup_prepared<false>(output,input,environment,nullptr);
    }
    // Preserve the existing lazy allocation and its throwing failure semantics.
    bool inverse(Matrix& output,const Matrix& input){
        const unsigned environment=render_cpu_math_key();
        if(entries_.empty())entries_.resize(4096);
        return lookup_prepared<false>(output,input,environment,nullptr);
    }
private:
    template<bool Observe>
    bool lookup_prepared(Matrix& output,const Matrix& input,unsigned environment,Counters* counters)noexcept{
        if constexpr(Observe)++counters->requests;
        if(environment!=environment_){for(auto& entry:entries_)entry.valid=false;environment_=environment;}
        std::uint32_t words[16];std::memcpy(words,input.data(),sizeof words);
        std::uint32_t hash=0x811c9dc5u;for(const auto word:words)hash=(hash^word)*0x01000193u;
        auto& entry=entries_[(hash^(hash>>15))&4095u];
        if(!entry.valid||std::memcmp(entry.input.data(),input.data(),sizeof words)){
            if constexpr(Observe)++counters->calculations;
            entry.input=input;entry.valid=true;entry.output=output;
            entry.ok=driving::render_math::matrix_inverse(entry.output,input);
        }else{
            if constexpr(Observe){++counters->hits;if(!entry.ok)++counters->failure_hits;}
        }
        if(entry.ok)output=entry.output;
        return entry.ok;
    }
};

class PcColourByteCache {
    std::array<float,256> values_{};
    unsigned precision_{~0u};std::uint32_t scale_{};bool valid_{};
public:
    const std::array<float,256>& values(float scale){
        unsigned precision=0;
#if !defined(OR2_X87_CHEAP_RENDER)
        precision=unsigned(driving::x87_precision());
#endif
        std::uint32_t bits;std::memcpy(&bits,&scale,4);
        if(!valid_||precision_!=precision||scale_!=bits){
            using X=driving::X87Render;
            for(unsigned byte=0;byte<256;++byte)values_[byte]=driving::x87_float(X(int(byte))*X(scale));
            precision_=precision;scale_=bits;valid_=true;
        }
        return values_;
    }
};
}
