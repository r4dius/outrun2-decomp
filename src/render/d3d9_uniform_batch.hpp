#pragma once
#include <array>
#include <cstdint>
#include <cstddef>
#if defined(_MSC_VER)
#include <intrin.h>
#endif
namespace outrun::render {
inline bool g_relay_defer_constants=false;
// The authoritative shadow is updated immediately. Only emission waits until
// the next draw/query/resource/callback boundary; overlapping writes therefore
// retain their final raw bits. Dirty contiguous registers share one packet.
template<std::size_t Registers> class D3D9UniformBatch {
    static constexpr std::size_t Words=(Registers+63)/64;
    static_assert(Words<=64);
    std::array<std::uint64_t,Words> bits_{};
    std::uint64_t active_{},calls_{};
    static unsigned first(std::uint64_t x){
#if defined(_MSC_VER)
        unsigned long bit;_BitScanForward64(&bit,x);return unsigned(bit);
#else
        return unsigned(__builtin_ctzll(x));
#endif
    }
    static std::uint64_t mask(unsigned n){return n==64?~std::uint64_t(0):(std::uint64_t(1)<<n)-1;}
public:
    void mark(unsigned start,unsigned count){
        ++calls_;
        while(count){const auto word=start/64u,bit=start%64u,n=unsigned(count<64u-bit?count:64u-bit);
            bits_[word]|=mask(n)<<bit;active_|=std::uint64_t(1)<<word;start+=n;count-=n;}
    }
    template<class Emit> std::uint64_t flush(Emit&& emit){
        std::uint64_t packets=0;
        while(active_){
            unsigned word=first(active_),bit=first(bits_[word]),start=word*64u+bit,count=0;
            for(;;){
                const auto tail=bits_[word]>>bit;const auto inverse=~tail;
                const auto n=inverse?first(inverse):64u;
                bits_[word]&=~(mask(n)<<bit);count+=n;
                if(!bits_[word])active_&=~(std::uint64_t(1)<<word);
                if(bit+n<64u||word+1u>=Words||!(bits_[word+1u]&1u))break;
                ++word;bit=0;
            }
            emit(start,count);++packets;
        }
        const auto saved=calls_>=packets?calls_-packets:0;calls_=0;return saved;
    }
};
}
