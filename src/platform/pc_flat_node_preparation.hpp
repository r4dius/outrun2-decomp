#pragma once
#include "platform/pc_render_queue.hpp"
#include "platform/pc_pmt_records.hpp"
#include "driving/pc_d3dx.hpp"
#include <cstdio>
#include <memory>

namespace outrun::platform {
// CPU-only preparation, owned by the current loaded Scene bank. No device
// resources or borrowed source bytes are accessed by its destructor.
struct PcFlatNodeMathKey {
    unsigned profile{},precision{};int rounding{};std::uint64_t hardware{};
    bool operator==(const PcFlatNodeMathKey& b)const noexcept{return profile==b.profile&&precision==b.precision&&rounding==b.rounding&&hardware==b.hardware;}
};
struct PcFlatPreparedNode {
    driving::PcMatrix16 world{};driving::CourseProbe world_centre{};
    float size_radius{},view_radius{},scale{};bool valid{};
};
struct PcFlatNodeObject {
    const PcModelBank* identity{};const std::uint8_t* system{};std::size_t system_size{};
    std::uint32_t resource{},index{},objects{},matrix_at{};
    pmt_records::PmtObject object{};std::array<std::uint32_t,3> info{};PcFlatNodeMathKey math;
    std::vector<pmt_records::PmtNode> nodes;std::vector<PcFlatPreparedNode> prepared;std::vector<std::uint8_t> matrix_bytes;
    const std::vector<std::vector<float>>* bounds_identity{};std::size_t bounds_count{};std::vector<float> bounds;
    // A changed source conservatively remains original until the bank/trial is
    // reset. Never repeatedly allocate/reprepare a dynamically changing object.
    mutable bool source_valid{true};
};
struct PcFlatNodeBank {
    static constexpr unsigned MaxObjects=256,MaxPreparedObjects=4,MaxNodes=512,MaxMatrices=512;
    std::vector<std::unique_ptr<PcFlatNodeObject>> objects;
};
struct PcFlatNodeStats {
    std::uint64_t preparations{},prepared_banks{},prepared_objects{},preparation_failures{};
    std::uint64_t source_checks{},source_bytes{},accepted_objects{},walked_nodes{},prepared_nodes{};
    std::uint64_t world_products_saved{},world_centres_saved{},size_radii_saved{},view_scale_lookups_saved{};
    std::uint64_t context_fallbacks{},source_fallbacks{};
};
// Called only at a serial Scene boundary while the trial is enabled. Bounded
// structural negatives and allocation failure are latched by that bank owner.
std::unique_ptr<PcFlatNodeBank> pc_prepare_flat_node_bank(const PcModelBank&) noexcept;
const PcFlatNodeObject* pc_flat_node_current(PcRenderContext&,const PcModelBank&,
    std::uint32_t object,const pmt_records::PmtObject&,std::uint32_t descriptor_flags) noexcept;
PcFlatNodeStats pc_flat_node_stats() noexcept;
void pc_flat_node_report(std::FILE*,bool enabled);

struct PcFlatNodeWalk {
    PcRenderContext& context;const driving::PcMatrix16* pending_scale{};PcViewScaleCache* memo{};
    std::uint32_t walked{},worlds{},centres{},radii{},scales{};
    explicit PcFlatNodeWalk(PcRenderContext&);
    ~PcFlatNodeWalk();
};
}
