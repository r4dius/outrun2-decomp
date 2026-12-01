#pragma once
// HLSL bytecode cache shared by the Direct3D 11 and 12 devices: the shaders are
// specialised per game program and compiled at their first draw (D3DCompile, tens of
// milliseconds each: a visible stutter when a new material appears). Each compiled
// blob is kept in memory and appended to a file, OR2_HLSL_CACHE=<path> (the Windows
// port sets <game folder>/d3d-shaders.cache), so later launches compile nothing.
// The key is the full source, entry point, target and flags (two 64-bit hashes plus
// the length): a changed generator gives new keys, never a stale blob.
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <string>
namespace outrun::render::hlsl_cache {
// D3DCompile through the cache. Throws std::runtime_error with the compiler's message.
Microsoft::WRL::ComPtr<ID3DBlob> compile(const std::string& source,const char* name,const char* entry,const char* target,unsigned flags);
// Starts compiling in the background (one worker thread) unless the blob is cached or already
// being compiled: a device calls it when the game creates a shader, so the first draw that
// needs it finds it ready, or waits only for what is left of its compile.
void prefetch(std::string source,const char* name,const char* entry,const char* target,unsigned flags);
// Blobs answered from the cache / compiled since the start (performance overlay, logs).
struct Stats { unsigned hits{},compiled{},loaded{},prefetched{},waited{}; double compile_ms{}; };
Stats stats();
// The devices say when the game is drawing after its shader catalogue warm-up (pc_soft_d3d9.hpp):
// a compile at a draw then goes to errors.log (no shader may compile during play).
void set_playing(bool on);
}
