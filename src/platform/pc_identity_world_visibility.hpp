#pragma once
#include "platform/pc_render_queue.hpp"
#include "platform/pc_pmt_records.hpp"
#include "platform/structural_cpu_trials.hpp"
#include <cstdint>
#include <cstdio>
namespace outrun::platform {
// Independent, frame-fenced experiment. Its default-Off flag is declared in
// structural_cpu_trials.hpp. No source preparation or owner cache is required.
struct PcIdentityWorldStats {
    std::uint64_t object_checks{},objects{},centres_tested{},centres_saved{},centre_fallbacks{};
};
// The queue's serial producer owns these totals. Read after its frame fence.
PcIdentityWorldStats pc_identity_world_stats() noexcept;
void pc_identity_world_report(std::FILE* file);
namespace identity_world_detail {
// Normal finite binary32 inputs and positive zero only. Preserve the selected
// ReferenceSse W=1 reciprocal/Newton result rather than mathematical identity.
bool centre(const pmt_records::PmtNode& node,driving::CourseProbe& output) noexcept;
class Walk {
    PcIdentityWorldStats local_;
public:
    Walk() noexcept;
    Walk(const Walk&)=delete;
    Walk& operator=(const Walk&)=delete;
    ~Walk();
    bool admit(PcRenderContext& context) noexcept;
    bool transform(const pmt_records::PmtNode& node,driving::CourseProbe& output) noexcept;
};
}
}
