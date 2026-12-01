#pragma once
#include "platform/pc_prepared_recipe.hpp"
#include "platform/pc_pmt_records.hpp"
#include "platform/pc_replay_source_guard.hpp"
#include "platform/pc_vertex_shader_setup.hpp"

namespace outrun::platform {
class PcRenderGlobals;
struct PcPreparedRecipeCpuData {
    struct Node {std::array<float,16> world{},inverse{};};
    struct Mesh {
        std::uint32_t at{},group_id{};
        pmt_records::PmtGroup group{};
        pmt_records::PmtShaderRecord shader{};
        std::array<std::uint32_t,2> material_offsets{};
        std::array<pmt_records::PmtMaterial,2> materials{};
    };
    ordinary_replay::SourceBankRefs source;
    pmt_records::PmtObject object{};
    std::array<Node,512> nodes{};
    std::vector<Mesh> meshes;
    std::uint32_t math_environment{};
};
// Copies metadata only. No original index reads, encoded indices, compact
// geometry, GPU locks, shader creation or dynamic surface-batch scratch.
std::shared_ptr<PcPreparedRecipeOwner> pc_prepare_original_recipe(PcPreparedRecipeSupport,
    std::uint32_t resource,std::uint32_t object,const PcPmtResources&,const PcShaderCache*);
bool pc_prepared_recipe_redirects_match(const PcPreparedRecipeOwner&) noexcept;
bool pc_prepared_recipe_cached_family(const PcShaderCache*,const PcRenderGlobals*,
    std::uint32_t vertex,std::uint32_t pixel,std::uint32_t declaration) noexcept;
}
