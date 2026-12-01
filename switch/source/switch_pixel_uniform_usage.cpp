#include "switch_pixel_uniform_usage.hpp"
#ifdef __SWITCH__
#include "system/sha256.hpp"
#include <cstddef>
namespace outrun::switch_runtime {
namespace {
struct Expected {std::uint32_t spec,key,bytes;platform::Sha256Digest digest;PixelUniformUsage usage;};
constexpr std::array<Expected,PixelUniformSlots> Entries{{
#include "switch_pixel_uniform_usage.inc"
}};
}
// Called only while loading the existing native catalogue. Runtime draws use
// the slot already stored in the selected Variant's former padding.
PixelUniformStats pixel_uniform_usage_stats()noexcept{return pixel_uniform_stats;}
int pixel_uniform_slot(std::uint32_t spec,std::uint32_t key)noexcept{
    for(unsigned i=0;i<Entries.size();++i)if(Entries[i].spec==spec&&Entries[i].key==key)return int(i);
    return -1;
}
PixelUniformUsage pixel_uniform_usage(const PixelUniformSlot* source,DkMemBlock code,
    const std::array<PixelUniformSlot,PixelUniformSlots>& slots)noexcept{
    ++pixel_uniform_stats.queries;
    const auto address=reinterpret_cast<std::uintptr_t>(source),base=reinterpret_cast<std::uintptr_t>(slots.data());
    if(!source||!code||address<base||address-base>=sizeof slots||(address-base)%sizeof(PixelUniformSlot)){
        ++pixel_uniform_stats.unknown;return {};
    }
    const auto index=unsigned((address-base)/sizeof(PixelUniformSlot));const auto& expected=Entries[index];
    const auto limit=dkMemBlockGetSize(code);
    if(source->loads!=1u||source->bytes!=expected.bytes||source->offset>limit||source->bytes>limit-source->offset){
        ++pixel_uniform_stats.unknown;return {};
    }
    if(!source->checked||source->checked_block!=code){
        source->checked=true;source->checked_block=code;source->usage={};++pixel_uniform_stats.hashes;
        const auto* bytes=static_cast<const std::uint8_t*>(dkMemBlockGetCpuAddr(code))+source->offset;
        if(platform::sha256(bytes,source->bytes)==expected.digest){source->usage=expected.usage;++pixel_uniform_stats.verified;}
        else ++pixel_uniform_stats.mismatches;
    }
    if(source->usage.known)++pixel_uniform_stats.accepted;
    return source->usage;
}
}
#endif
