#pragma once
// Development (OR2_TYPED_STRICT=1): what the D3D9 compatibility device still renders, in every
// game mode (menus, start sequence, race, results, photo), not only race frames. Each draw, clear and StretchRect, and
// each resource the device makes or fills (file texture, vertex / index buffer, buffer lock, texture upload) is
// counted by gameplay mode. Linux additionally records stack offsets from the
// executable's start. Switch uses bounded counters and never stops the game.
#include "platform/gameplay_diagnostics.hpp"
#if defined(__SWITCH__)
#include "platform/pc_compatibility_draw_trace.hpp"
#endif
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <mutex>
#if defined(__linux__) && !defined(__SWITCH__)
#include <execinfo.h>
extern "C" char __executable_start;
#endif

namespace outrun::render::compatibility_census {
enum Kind : unsigned { DrawIndexed, DrawUp, Clear, StretchRect, TextureFile, Buffer, BufferLock, TextureUpload,
                      SurfaceBatch, PreparedPass, EmptyTexture, DepthSurface, Shader, Declaration, KindCount };
inline const char* kind_name(unsigned k){
    static const char* names[KindCount]{"draw-indexed","draw-up","clear","stretch-rect","texture-file","buffer-create",
        "buffer-lock","texture-upload","surface-batch","prepared-pass","empty-texture","depth-surface",
        "shader-create","declaration-create"};
    return k<KindCount?names[k]:"?";
}
inline bool legacy_batch(Kind kind){return kind==SurfaceBatch||kind==PreparedPass;}
// 1: count and report at exit; 2: the first compatibility draw / clear / StretchRect stops the process (exit 3) after
// printing its stack, so no D3D9 rendering can go unnoticed. Resource kinds are counted in both.
inline int level(){
#if defined(__SWITCH__)
    if constexpr(!platform::gameplay_diag::Built)return 0;
#endif
    static const int value=[]{
        const char* setting=std::getenv("OR2_TYPED_STRICT");
        if(!setting||(setting[0]!='1'&&setting[0]!='2'))return 0;
#if defined(__SWITCH__)
        return 1;
#else
        return int(setting[0]-'0');
#endif
    }();
    return value;
}
inline bool on(){return level()!=0;}
inline std::mutex& mutex(){static std::mutex m;return m;}
inline std::uint64_t report_total(std::FILE* out,const std::array<std::uint64_t,KindCount>& by_kind){
    std::uint64_t total=0;
    for(const auto count:by_kind)total+=count;
    std::fprintf(out,"[strict census] total=%llu draw-indexed=%llu draw-up=%llu clear=%llu stretch-rect=%llu",
        (unsigned long long)total,(unsigned long long)by_kind[DrawIndexed],(unsigned long long)by_kind[DrawUp],
        (unsigned long long)by_kind[Clear],(unsigned long long)by_kind[StretchRect]);
#if defined(__SWITCH__)
    std::fprintf(out," surface-batch=%llu prepared-pass=%llu",
        (unsigned long long)by_kind[SurfaceBatch],(unsigned long long)by_kind[PreparedPass]);
#endif
    std::fputc('\n',out);
    return total;
}

#if defined(__SWITCH__)
inline constexpr unsigned OtherMode=256u,OtherLayer=9u;
struct SwitchCounts {
    std::array<std::array<std::uint64_t,KindCount>,OtherMode+1u> modes{};
    std::array<std::array<std::uint64_t,KindCount>,OtherLayer+1u> layers{};
};
inline SwitchCounts& counts(){static SwitchCounts value;return value;}
inline void note(Kind kind){
    if(!on())return;
    const auto mode=platform::gameplay_diag::mode.load(std::memory_order_relaxed);
    unsigned layer=OtherLayer;
#if OR2_GAMEPLAY_DIAGNOSTICS
    const auto scoped_layer=platform::pc_compatibility_draw_trace::current.layer;
    if(scoped_layer<OtherLayer)layer=scoped_layer;
#endif
    std::lock_guard lock(mutex());
    auto& table=counts();
    ++table.modes[mode<OtherMode?mode:OtherMode][kind];
    if(kind==DrawIndexed||kind==DrawUp||legacy_batch(kind))++table.layers[layer][kind];
}
inline std::uint64_t report(std::FILE* out){
    if(!on())return 0;
    std::lock_guard lock(mutex());
    const auto& table=counts();
    std::array<std::uint64_t,KindCount> totals{};
    for(unsigned mode=0;mode<table.modes.size();++mode){
        for(unsigned kind=0;kind<KindCount;++kind){
            const auto count=table.modes[mode][kind];
            if(!count)continue;
            totals[kind]+=count;
            std::fprintf(out,"[strict census] %llu %s mode=%u stack=\n",
                (unsigned long long)count,kind_name(kind),mode==OtherMode?~0u:mode);
        }
    }
    for(unsigned layer=0;layer<table.layers.size();++layer){
        const auto& row=table.layers[layer];
        if(!row[DrawIndexed]&&!row[DrawUp]&&!row[SurfaceBatch]&&!row[PreparedPass])continue;
        std::fprintf(out,"[strict render layers] layer=%u indexed=%llu up=%llu surface-batch=%llu prepared-pass=%llu\n",
            layer==OtherLayer?~0u:layer,(unsigned long long)row[DrawIndexed],(unsigned long long)row[DrawUp],
            (unsigned long long)row[SurfaceBatch],(unsigned long long)row[PreparedPass]);
    }
    return report_total(out,totals);
}
#else
struct Key {
    unsigned kind{},mode{};std::array<std::uintptr_t,8> frames{};
    bool operator<(const Key& o)const{
        if(kind!=o.kind)return kind<o.kind;
        if(mode!=o.mode)return mode<o.mode;
        return frames<o.frames;
    }
};
inline std::map<Key,std::uint64_t>& table(){static std::map<Key,std::uint64_t> t;return t;}
inline void note(unsigned kind){
    if(!on())return;
    Key k;k.kind=kind;k.mode=platform::gameplay_diag::mode.load(std::memory_order_relaxed);
#if defined(__linux__)
    void* frames[11];const int n=backtrace(frames,11);
    const auto base=reinterpret_cast<std::uintptr_t>(&__executable_start);
    for(int i=2;i<n&&i-2<int(k.frames.size());++i)k.frames[std::size_t(i-2)]=reinterpret_cast<std::uintptr_t>(frames[i])-base;
#endif
    std::lock_guard lock(mutex());++table()[k];
    if(level()==2&&(kind<=StretchRect||kind==SurfaceBatch||kind==PreparedPass)){
        std::fprintf(stderr,"[strict census] FAIL: compatibility %s in mode %u, stack=",kind_name(kind),k.mode);
        for(const auto f:k.frames)if(f)std::fprintf(stderr,"%llx,",(unsigned long long)f);
        std::fputc('\n',stderr);std::fflush(stderr);std::_Exit(3);
    }
}
// The report; returns the total counted.
inline std::uint64_t report(std::FILE* out){
    if(!on())return 0;
    std::lock_guard lock(mutex());
    std::array<std::uint64_t,KindCount> by_kind{};
    for(const auto& [k,n]:table()){
        if(k.kind<KindCount)by_kind[k.kind]+=n;
        std::fprintf(out,"[strict census] %llu %s mode=%u stack=",(unsigned long long)n,kind_name(k.kind),k.mode);
        for(const auto f:k.frames)if(f)std::fprintf(out,"%llx,",(unsigned long long)f);
        std::fputc('\n',out);
    }
    return report_total(out,by_kind);
}
#endif
}
