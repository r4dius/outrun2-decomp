#pragma once
#include <cstdint>
namespace outrun::platform {
struct NativeGhostRuntime;
struct PcRaceContext;
struct PcRaceCall;
// Reset through views of an existing record owner; no owner is created here.
// All caller views are restored on success and exception. Written bytes remain.
std::uint32_t records_owner_reset_47f1e0(NativeGhostRuntime&,PcRaceContext&,const PcRaceCall&);
}
