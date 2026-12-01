#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace outrun::switch_runtime {
// Source is a named Uniforms range, disjoint from the worker's TLS staging.
// Every bound byte is still initialized: copied prefix, then only zero tail.
inline void switch_native_uniform_stage(void* destination,std::size_t bound_size,
        const void* source,std::size_t source_size)noexcept{
    const auto copied=source?std::min(source_size,bound_size):0u;
    if(copied)std::memcpy(destination,source,copied);
    if(copied<bound_size)std::memset(static_cast<std::uint8_t*>(destination)+copied,0,bound_size-copied);
}
}
