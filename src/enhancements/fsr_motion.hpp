#pragma once
#include "enhancements/config.hpp"
#include <cstdint>

namespace outrun::enhancements {
// Metadata only: no changes to the game's queue records, matrices or sorting.
// Static geometry is identified by its world transform; moving entities need
// an owner scope (e.g. the vehicle work address), not a draw-order index.
void fsr_begin_capture(bool enabled);
// A batching preflight runs before per-draw identity is assigned. A zero
// current identity alone does not prove that temporal metadata is inactive.
bool fsr_capture_active();
void fsr_queue_entry(const void* entry,const void* world_matrix,
                     std::uint32_t resource,std::uint32_t object,std::uint32_t node,std::uint32_t mesh);
std::uint64_t fsr_draw_identity();
class FsrOwnerScope {
public:
    explicit FsrOwnerScope(const void* owner);
    ~FsrOwnerScope();
private: std::uint64_t previous_{};
};
class FsrDrawScope {
public:
    FsrDrawScope(const void* entry,unsigned pass,unsigned primitive,unsigned draw);
    ~FsrDrawScope();
private: std::uint64_t previous_{};
};
// The render thread (render/d3d9_relay): a draw recorded on the game thread carries the identity
// fsr_draw_identity gave there; replayed, the device reads it back through this scope (the
// capture state is per thread, so the render thread had none: no motion vectors).
class FsrReplayIdentity {
public:
    explicit FsrReplayIdentity(std::uint64_t identity);
    ~FsrReplayIdentity();
private: std::uint64_t previous_{};bool was_{};
};
#if !OR2_ENHANCEMENTS || defined(__SWITCH__)
// The original game and the Switch have no temporal FSR backend. Compile out
// per-owner/per-draw TLS access as well as metadata allocation on these builds.
inline void fsr_begin_capture(bool){}
inline bool fsr_capture_active(){return false;}
inline void fsr_queue_entry(const void*,const void*,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t){}
inline std::uint64_t fsr_draw_identity(){return 0u;}
inline FsrOwnerScope::FsrOwnerScope(const void*){}
inline FsrOwnerScope::~FsrOwnerScope(){}
inline FsrDrawScope::FsrDrawScope(const void*,unsigned,unsigned,unsigned){}
inline FsrDrawScope::~FsrDrawScope(){}
inline FsrReplayIdentity::FsrReplayIdentity(std::uint64_t){}
inline FsrReplayIdentity::~FsrReplayIdentity(){}
#endif
}
