#pragma once
#include "platform/pc_pmt_loader.hpp"
#include "platform/pc_replay_source_guard.hpp"
#include <cstdio>
#include <memory>

namespace outrun::platform {
struct PcFlushContext;
// Initial output-qualified source cohort. Other objects/banks stay ordinary.
inline constexpr std::uint32_t PcStaticMaterialResource=219u;
inline constexpr std::array<std::uint32_t,6> PcStaticMaterialObjects{0,1,2,3,4,5};
struct PcStaticMaterialProgram {
    pmt_records::PmtMaterial material{};
    std::uint32_t object{},offset{};
    std::uint32_t source_blend{},destination_blend{},blend_operation{};
    std::uint32_t stage_mode{},address_u{},address_v{},filter{},mip_filter{};
};
struct PcStaticMaterialBank {
    struct ObjectLinks {std::uint32_t at{},materials{},count{};std::array<std::uint32_t,256> programs{};};
    ordinary_replay::SourceBankRefs source;
    const PcPmtResources* identity{};
    std::vector<PcStaticMaterialProgram> programs;
    std::array<ObjectLinks,PcStaticMaterialObjects.size()> objects;
    mutable bool source_valid{true};
};
// Scene-owned CPU scratch. Nested/unsupported flushes decline, without copying
// an input-state snapshot or allocating another per-draw/per-flush table.
struct PcStaticMaterialScratch {
    const PcPmtResources* bank{};const PcStaticMaterialBank* owner{};
    bool active{},checked{},valid{};
};
enum class PcStaticMaterialRefusal:std::uint32_t {
    Ready,LayersFast,ArcadeCombiner,ArcadeCubeSampler,CubeFog,IncomingFixedMaterial,
    PixelMode,AppliedMode,UnknownDirty,UnknownSamplerPolicy,UnknownTextureState, // AppliedMode is a retained report slot; mode0 accepts its history.
    GoalObserver,RuntimeObserver,Count
};
struct PcStaticMaterialContext {
    bool layers_fast{},arcade{},cube_sampler{},cube_fog{};
    std::uint32_t fixed_material{},pixel_mode{},applied_mode{},dirty{},unknown_sampler{};
    bool unknown_texture{},goal{},attribution{};
};
inline PcStaticMaterialRefusal pc_static_material_context_refusal(const PcStaticMaterialContext& c)noexcept{
    using R=PcStaticMaterialRefusal;
    if(c.layers_fast)return R::LayersFast;if(c.arcade)return R::ArcadeCombiner;
    if(c.cube_sampler)return R::ArcadeCubeSampler;if(c.cube_fog)return R::CubeFog;
    if(c.fixed_material)return R::IncomingFixedMaterial;if(c.pixel_mode)return R::PixelMode;
    // The unchanged mode0 pixel tail consumes/writes AppliedMode as before;
    // the specialized material prefix neither reads nor depends on it.
    if(c.dirty>1u)return R::UnknownDirty;
    if(c.unknown_sampler)return R::UnknownSamplerPolicy;if(c.unknown_texture)return R::UnknownTextureState;
    if(c.goal)return R::GoalObserver;if(c.attribution)return R::RuntimeObserver;return R::Ready;
}
struct PcStaticMaterialStats {
    std::uint64_t preparations{},prepared_banks{},prepared_programs{},preparation_failures{};
    std::uint64_t source_checks{},source_bytes{},source_fallbacks{},program_fallbacks{},unavailable_flushes{},dispatches{},guards{},direct_calls{},empty_guards{},empty_cleanups{};
    std::array<std::uint64_t,std::size_t(PcStaticMaterialRefusal::Count)> refusals{};
};
using PcStaticMaterialExeReader=std::uint32_t(*)(std::uint32_t);
// CPU-only ownership, prepared at a serial Scene boundary while enabled. The
// optional reader supplies immutable executable data to focused parser tests.
std::unique_ptr<PcStaticMaterialBank> pc_prepare_static_material_bank(std::uint32_t resource,PcPmtResources&,
    PcStaticMaterialExeReader reader=nullptr) noexcept;
void pc_static_material_clear_links(PcPmtResources&)noexcept;
void pc_static_material_refresh_links(PcPmtResources&,std::uint32_t object)noexcept;
PcStaticMaterialScratch* pc_static_material_begin(PcFlushContext&) noexcept;
void pc_static_material_end(PcStaticMaterialScratch*) noexcept;
const PcStaticMaterialProgram* pc_static_material_program(PcStaticMaterialScratch&,PcFlushContext&,
    const PcPmtResources&,std::uint32_t program,std::uint32_t object,std::uint32_t material) noexcept;
void pc_static_material_note_refusal(PcStaticMaterialRefusal)noexcept;
void pc_static_material_note_direct()noexcept;
void pc_static_material_note_empty(bool cleanup=false)noexcept;
PcStaticMaterialStats pc_static_material_stats()noexcept;
void pc_static_material_report(std::FILE*,bool enabled);
}
