#pragma once
// Native ports of the functions the bulk translation carried (bulk_tr.cpp, "translated
// only" in the decomp tracker): bulk_call runs these instead of the translated code, over
// the same module memory and services, so each one replaces its translation in place.
// Their calls go to another native port, else to the translated function (as the
// translated caller would), else to the module's service.
// OR2_BULK_DIFF=1 or PC[,PC..] (OR2_BULK_DIFF_EVERY=N: every Nth call, default the first
// 300): each such call also runs the translated original from the same state
// (race_diff_run, the native run's service calls answered from the translated run's) and
// reports "[bulkdiff] PC native = translated" or the bytes that differ.
#include "platform/race_translated.hpp"
#include <cstdint>
#include <vector>
namespace outrun::platform {
struct BulkEnv {
    driving::PcMatrixStack* matrices{};
    std::uint32_t* crt_random{};
    const TranslatedModule* next{};
    // Callees the caller's service answers before any port or bulk translation (the network
    // module's frontend owner methods, which native_frontend_owner_call serves there).
    bool (*service_first)(std::uint32_t pc){};
};
bool bulk_native_has(std::uint32_t pc);
std::vector<std::uint32_t> bulk_native_list();
bool bulk_native_st0(std::uint32_t pc);
// Host test hook (bulk_selftest): the ports' local frames zeroed on allocation, as the translated
// originals' guest stack is zeroed per trial; off in the game (frames keep what earlier calls left).
void bulk_native_clear_frames(bool on);
bool bulk_native_void(std::uint32_t pc);          // its EAX is undefined in the original           // its result is ST0 (float bits in EAX)   // every ported address (tests/bulk_selftest.cpp)
std::vector<std::uint32_t> bulk_native_reg_list();   // ports taking EDX / EBX / ESI / EDI arguments (PcRaceCall edx..edi)
// k.pc with EAX / ECX / stack arguments; false when pc has no native port.
bool bulk_native_call(PcRaceContext& c,const BulkEnv& env,const PcRaceCall& k,std::uint32_t& eax);
// The register-argument callee 4F9000 (traffic_boxes_4f9000) as the ports call it; the selftest
// swaps in a service call (out, ia, ib) to compare with the translation, which reaches it so.
extern std::uint32_t (*bulk_boxes_4f9000)(PcRaceContext&,std::uint32_t out,std::uint32_t a,std::uint32_t b,std::uint32_t ia,std::uint32_t ib);
}
