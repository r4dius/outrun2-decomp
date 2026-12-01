#pragma once
// A shader's name in the Direct3D 12 pipeline keys: its bytecode's 64-bit hash (FNV-1a), never the
// blob's address, which a later blob takes once it is freed (a released pixel shader's blob, then
// another shader's: the key found the first one's pipeline, its bytecode drawn for the second; parts of
// the menu car missing in D3D12 under load, 2026-11-07). 0 for no blob.
#include <d3dcommon.h>
#include <cstdint>
namespace outrun::render::d3d12 {
inline std::uint64_t bytecode_id(ID3DBlob* blob){
    if(!blob)return 0;
    std::uint64_t h=1469598103934665603ull;
    const auto* p=static_cast<const unsigned char*>(blob->GetBufferPointer());
    for(SIZE_T i=0,n=blob->GetBufferSize();i<n;++i)h=(h^p[i])*1099511628211ull;
    return h;
}
}
