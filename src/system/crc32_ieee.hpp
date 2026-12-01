#pragma once

#include <cstddef>
#include <cstdint>

#if defined(__aarch64__) && defined(__ARM_FEATURE_CRC32) && !defined(__AARCH64EB__)
#include <arm_acle.h>
#include <cstring>
#else
#include <algorithm>
#include <zlib.h>
#endif

namespace outrun::system {

// Use the same reflected IEEE polynomial and initial value on every platform.
inline std::uint32_t crc32_ieee(const std::uint8_t* data,std::size_t size){
#if defined(__aarch64__) && defined(__ARM_FEATURE_CRC32) && !defined(__AARCH64EB__)
    std::uint32_t crc=0xffffffffu;
    for(;size>=8u;data+=8u,size-=8u){
        std::uint64_t word;
        std::memcpy(&word,data,sizeof(word));
        crc=__crc32d(crc,word);
    }
    for(;size;--size,++data)crc=__crc32b(crc,*data);
    return ~crc;
#else
    uLong crc=0;
    while(size){
        const auto count=static_cast<uInt>(std::min<std::size_t>(size,1u<<30u));
        crc=::crc32(crc,data,count);
        data+=count;
        size-=count;
    }
    return static_cast<std::uint32_t>(crc);
#endif
}

} // namespace outrun::system
