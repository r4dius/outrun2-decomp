#pragma once
#include "platform/pc_render_cpu_cache.hpp"
#include "render/native_model_asset.hpp"
#include "render/native_model_parameters.hpp"
#include <functional>
#if OR2_GAMEPLAY_DIAGNOSTICS
#include <map>
#endif
#include <optional>

namespace outrun::platform {

struct PcFlushContext;
struct PcRenderQueue;
struct PcPmtResources;
struct PcTypedCourseLayout;

struct PcTypedModelBank {
    const PcPmtResources* owner{};
    std::shared_ptr<const render::NativeModelAsset> asset;
};
enum class PcTypedModelView : std::uint8_t { Ordinary, ReflectionSky, NearCamera };
struct PcTypedModelBankSelection {
    std::uint64_t key{}; // Resource ID followed by the two view bits.
    PcTypedModelBank bank;
};
struct PcTypedModelBankCensus {
    std::uint64_t direct_queues{},direct_entries{},direct_scans{},owner_lookups{},publication_lookups{};
};
struct PcTypedTextureCoordinateCensus {
    std::uint64_t generated_rows{},omitted_bindings{};
};
#if OR2_GAMEPLAY_DIAGNOSTICS
struct PcTypedWorldDrawCensus {
    struct Bank {
        std::uint64_t drawn_entry_passes{},material_runs{},draws{},indices{};
    };
    std::map<std::uint32_t,Bank> banks;
};
#endif

struct PcTypedModelInputs {
    render::typed::PassBlock pass;
    std::array<render::NativeModelColourPolicy,2> colour_policy;
    render::typed::Vector specular_lighting_scale{.5f,.5f,.5f,1.f};
    render::typed::Matrix inverse_carry{};
    render::typed::Vector specular_carry{};
    std::array<float,2> animation_weights{1.f,0.f};
    // Slot 3 belongs to the surrounding pass. The other stages derive from
    // their prepared material and effective world-view transform.
    render::typed::Matrix fourth_texture_matrix{};
    render::typed::Matrix projected_texture_matrix{};
};

// A prepared set of banks and the actual render destination for this flush.
// The owner publishes this context at a render boundary. A null context
// selects the existing route. The scene can retry a refused batch before any
// draws were accepted, but never after the native renderer owns its commands.
struct PcTypedModelQueue : PcTypedModelInputs {
    explicit PcTypedModelQueue(render::typed::Frame& target):frame(target){}
    render::typed::Frame& frame;
    render::typed::PassDesc destination;
    // The scene holds these publications for the synchronous submission call.
    render::typed::View<PcTypedModelBankSelection> prepared_banks;
    PcTypedModelBankCensus* bank_census{};
    PcTypedTextureCoordinateCensus* texture_coordinate_census{};
    PcWorldInverseCache* inverse_cache{};
    PcWorldInverseCache::Counters* inverse_census{};
    std::function<PcTypedModelBank(std::uint32_t)> bank;
    std::function<PcTypedModelBank(std::uint32_t,PcTypedModelView)> styled_bank;
    std::function<render::typed::TextureHandle(std::uint32_t,const PcPmtResources&)> colour_texture;
#if OR2_GAMEPLAY_DIAGNOSTICS || defined(__SWITCH__)
    std::function<render::typed::TextureHandle(std::uint32_t,std::shared_ptr<const void>&)> hold_colour_texture;
#endif
#if OR2_GAMEPLAY_DIAGNOSTICS
    std::shared_ptr<PcTypedCourseLayout>* retained_course_layout{};
    PcTypedWorldDrawCensus* world_draw_census{};
#endif
};

render::typed::SubmitResult pc_submit_typed_model_queue(PcFlushContext&, const PcRenderQueue&,
    const std::vector<std::uint32_t>& order, const PcTypedModelQueue&, std::string& error,
    bool* accepted=nullptr);

#if OR2_GAMEPLAY_DIAGNOSTICS || defined(__SWITCH__)
std::optional<render::typed::SubmitResult> pc_try_submit_typed_model_source(PcFlushContext&,const PcRenderQueue&,
    const std::vector<std::uint32_t>& order,const PcTypedModelQueue&,
    render::typed::View<PcTypedModelBankSelection> published,std::string& error,bool& accepted);
#endif

}
