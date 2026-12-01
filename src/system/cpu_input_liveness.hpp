#pragma once
// Same-binary manager-input comparison, absent from shipped runtimes. This
// never selects legacy ownership, mapping or copied-value refresh behavior.
#include "system/dev_hooks.hpp"
#include <atomic>
#include <cstdint>
namespace outrun::platform {
#if defined(OR2_GAMEPLAY_DIAGNOSTICS) && OR2_GAMEPLAY_DIAGNOSTICS
inline constexpr bool CpuInputReferenceAvailable=true;
#else
inline constexpr bool CpuInputReferenceAvailable=!ReleaseBuild;
#endif
inline bool g_cpu_inputs_lazy=!OR2_ENV_ON("OR2_CPU_INPUTS_REFERENCE");
inline std::atomic<std::uint64_t> g_cpu_input_reference_worlds{0};
inline bool cpu_inputs_lazy(){if constexpr(!CpuInputReferenceAvailable)return true;return g_cpu_inputs_lazy;}
inline bool cpu_inputs_set_lazy(bool on){if constexpr(!CpuInputReferenceAvailable)return false;g_cpu_inputs_lazy=on;return true;}
}
