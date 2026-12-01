#pragma once
// The remaining original functions translated in bulk (tools/x86tr/lists/bulk.txt ->
// bulk_tr.cpp, every function the port does not implement yet, network excluded): a
// module's service runs one over the module's own memory when it has no port of it.
// Its calls to ported functions go back to that service.
#include "platform/race_translated.hpp"
#include <cstdint>
#include <map>
namespace outrun::platform {
bool bulk_translated(std::uint32_t pc);
bool bulk_in_module(std::uint32_t pc);   // in bulk_tr.cpp itself (bulk_translated: or a native port)
// pc with the call's EAX / ECX and stack words over m; throws what the translated code
// throws (an unmapped address, an unported callee of the service).
// `next`: another translated set its code may call straight into (the LAN network set).
// The pure ported callees of the request manager's code as a translated set, for bulk_call's `next`.
const TranslatedModule& bulk_pure_callees();
// RET n of a stdcall / thiscall function (0: cdecl or no arguments): its argument count * 4.
std::uint32_t bulk_callee_pops(std::uint32_t pc);
const TranslatedPops* bulk_pops_table();   // the same table ({0, 0} ends it)
std::uint32_t bulk_call(PcRaceMemory& m,const PcRaceService& service,const PcRaceCall& k,
                        driving::PcMatrixStack* matrices=nullptr,std::uint32_t* crt_random=nullptr,
                        const TranslatedModule* next=nullptr);
// The network runtime's native code for pc (set by pc_network once it started): bulk_call asks it
// before translating, so a bulk port calling a ported Demonware / lobby function runs that port.
using BulkNetworkHook=bool(*)(PcRaceMemory& m,const PcRaceService& service,const PcRaceCall& k,std::uint32_t& eax);
void bulk_set_network_hook(BulkNetworkHook hook);
// The translated original only (bulk_call runs a native port of pc first when there is one).
std::uint32_t bulk_call_translated(PcRaceMemory& m,const PcRaceService& service,const PcRaceCall& k,
                        driving::PcMatrixStack* matrices=nullptr,std::uint32_t* crt_random=nullptr,
                        const TranslatedModule* next=nullptr);
struct BulkStats {std::map<std::uint32_t,std::uint32_t> calls,faults;};
BulkStats& bulk_stats();
}
