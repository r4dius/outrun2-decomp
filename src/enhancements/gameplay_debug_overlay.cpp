#include "enhancements/gameplay_debug_overlay.hpp"
#include "enhancements/enhancements_menu.hpp"
#include "runtime/host_platform.hpp"
#include "platform/structural_cpu_trials.hpp"
#include <algorithm>
#include <array>
#include <atomic>

namespace outrun::enhancements {
namespace {
namespace gd = platform::gameplay_diag;
using Row = EnhancementsRow;
using Page = EnhancementsPage;
std::atomic<unsigned> page{0}, selected{0};
bool minus_pending{}, minus_used{}, info_toggle{};
constexpr std::array<const char*, 4> Titles{{"BASELINE", "DISPLAY", "GPU PASSES", "UPDATES"}};
constexpr unsigned VisibleControls = 17;   // a whole Rendering / Passes / Updates page at once (the first page still scrolls)
std::vector<Row> controls(unsigned p) {
    switch (p) {
    // Reset and Back are private inspector data keys, not menu buttons.
    case 0: return {Row::DiagPreset, Row::Reset, Row::DiagProfile, Row::DiagTiming, Row::DiagCounters, Row::DiagTracking, Row::DiagAttribution, Row::DiagCpuInputs, Row::DiagObjectConstants, Row::DiagNodeGroups, Row::DiagPreparedRecipes, Row::DiagFlatNodes, Row::DiagMaterialControl, Row::DiagIdentityCentres, Row::DiagNativeLight, Row::DiagPixelUniforms, Row::DiagWorldDepth, Row::DiagSurfaceBatches, Row::DiagSurfaceCpu, Row::DiagSurfaceNative, Row::DiagSurfaceMin, Row::DiagSurfaceIndexCompact, Row::DiagSurfaceIndexCache, Row::DiagSurfaceValidate, Row::Back, Row::DiagReport};
    case 1: return enhancements_rows(Page::DiagnosticRendering, true);
    case 2: return enhancements_rows(Page::DiagnosticPasses, true);
    default: return enhancements_rows(Page::DiagnosticUpdates, true);
    }
}
}

bool gameplay_debug_take_info_toggle() { const bool result=info_toggle;info_toggle=false;return result; }
bool gameplay_debug_visible() { return gd::Built && gd::panel_visible.load(); }
void gameplay_debug_show(bool show) {
    if constexpr (gd::Built) {
        if(show&&!gameplay_debug_visible())gd::report_requested=true;
        gd::command(show ? "diag panel on" : "diag panel off");
    }
}

std::uint64_t gameplay_debug_input(unsigned mode, std::uint64_t held, std::uint64_t down) {
    if constexpr (!gd::Built) return 0;
    using namespace runtime;
    constexpr std::uint64_t dpad=PadUp|PadDown|PadLeft|PadRight;
    if (!gd::race_mode(mode)) { gameplay_debug_show(false);minus_pending=minus_used=info_toggle=false;return 0; }
    if (down & PadMinus) { minus_pending=true;minus_used=false; }
    if (!(held & PadMinus) && minus_pending) { info_toggle=!minus_used;minus_pending=minus_used=false; }
    if ((held & PadMinus) && (down & (PadX | PadStickL | PadStickR))) minus_used=true;
    const bool toggle = ((held & PadMinus) && (down & PadY)) || ((held & PadY) && (down & PadMinus));
    if (toggle) {
        minus_used=true;gameplay_debug_show(!gameplay_debug_visible());
        return PadMinus|PadY|(gameplay_debug_visible()?dpad:0);
    }
    if (!gameplay_debug_visible()) return (held & PadMinus) ? std::uint64_t(PadMinus) : 0;
    const std::uint64_t action=down&((held&PadMinus)?~std::uint64_t(0):dpad);
    if ((held&PadMinus) && (action & (PadA|PadB|dpad|PadL|PadR))) minus_used=true;
    if (action & PadB) gameplay_debug_show(false);
    if (action & PadA) gd::preset(0);
    if (action & (PadL|PadR)) {
        page=(page.load()+((action&PadR)?1u:unsigned(Titles.size()-1)))%Titles.size();
        selected=0;
    }
    const auto rows=controls(page.load());
    if (!rows.empty()) {
        if(action&PadDown)selected=(selected.load()+1)%rows.size();
        if(action&PadUp)selected=(selected.load()+unsigned(rows.size())-1)%rows.size();
        const Row row=rows[std::min<std::size_t>(selected.load(),rows.size()-1)];
        if(action&(PadLeft|PadRight)) {
            if(row==Row::DiagReport)gd::report_requested=true;
            else if(row==Row::Back)gd::command((action&PadRight)?"diag control-ui on":"diag control-ui off");
            else if(row==Row::Reset) {
                const int value=int(gd::wireframe.load())+((action&PadRight)?1:-1);
                const char* commands[]{"diag wireframe off","diag wireframe visible","diag wireframe all"};
                if(value>=0&&value<3)gd::command(commands[value]);
            } else enhancements_step(row,(action&PadRight)!=0);
        }
    }
    // Own held directions too: a held debug direction must not leak into HUD,
    // music, menus or the native pad mapping on subsequent input samples.
    return dpad|((held&PadMinus)?std::uint64_t(PadMinus|PadY|PadA|PadB|PadL|PadR):0);
}

const std::vector<std::pair<std::string,std::uint32_t>>& gameplay_debug_rows() {
    static std::vector<std::pair<std::string,std::uint32_t>> result;
    if(!gameplay_debug_visible()){result.clear();return result;}
    const auto frame=gd::counters.observed_frames.load();
    const auto revision=gd::configuration_revision.load();
    const auto mask=gd::requested.load();
    const unsigned current_page=page.load(),current_selection=selected.load(),wire=gd::wireframe.load();
    static std::uint64_t last_frame{},last_mask{};
    static unsigned last_revision=~0u,last_page=~0u,last_selection=~0u,last_wire=~0u;
    if(!result.empty()&&last_revision==revision&&last_page==current_page&&last_selection==current_selection&&
        last_mask==mask&&last_wire==wire&&frame>=last_frame&&frame-last_frame<12)return result;
    last_frame=frame;last_revision=revision;last_page=current_page;last_selection=current_selection;last_mask=mask;last_wire=wire;
    result.clear();result.reserve(24);
    const auto add=[&](std::string text,std::uint32_t colour=0xffaebfd0){result.emplace_back(std::move(text),colour);};
    const auto& resources=gd::resource_values();
    add("RESOURCE SNAPSHOT",0xff8dcfff);
    add("OBJ LIVE/RET  "+resources[0]);
    add("TEX/SURF "+resources[1]+"  BUF/SH "+resources[2]);
    add("HOST "+resources[3]+"  DATA "+resources[4]);
    add("GPU POOL RES  "+resources[5]);
    add("BANK/PEND "+resources[6]+"  INPUT "+resources[7]);
    add("RAM USED/LIMIT "+resources[8]);
    const auto average=[&](std::uint64_t total){return std::to_string(frame?total/frame:0);};
    const bool counts=gd::work_counters.load();
    add(counts?"SCENE REQ/PRIM "+average(gd::counters.draws.load())+" / "+average(gd::counters.primitives.load())+" avg":"SCENE REQ/PRIM Disabled");
    add(counts?"NODE/REJECT "+average(gd::counters.nodes.load())+" / "+average(gd::counters.outside.load())+" avg":"NODE/REJECT Disabled");
    const auto full=gd::counters.queue_full.load();
    add(counts?"OMITTED "+average(gd::counters.draws_skipped.load())+" avg  QUEUE FULL "+std::to_string(full):"OMITTED/QUEUE Disabled",counts&&full?0xffff8b80:0xffaebfd0);
    add(std::string("MANAGER INPUTS ")+(platform::cpu_inputs_lazy()?"Lazy":"Eager ref")+"  FULL TOTAL "+std::to_string(platform::g_cpu_input_reference_worlds.load()));
    const auto requested=platform::g_object_constants_requested,computed=platform::g_object_constants_computed;
    add("OBJ CONST REQ/MADE/SKIP "+std::to_string(requested)+" / "+std::to_string(computed)+" / "+std::to_string(requested>=computed?requested-computed:0));
    add("GROUP TEST/REJECT/SKIP/READ "+std::to_string(platform::g_node_cull_groups_tested)+" / "+std::to_string(platform::g_node_cull_groups_rejected)+" / "+std::to_string(platform::g_node_cull_groups_nodes_saved)+" / "+std::to_string(platform::g_node_cull_groups_nodes_read));
    add("SURFACE RUN/DRAW TOTAL "+std::to_string(platform::g_surface_batches_runs)+" / "+std::to_string(platform::g_surface_batches_records));
    add("SURFACE NATIVE/REF TOTAL "+std::to_string(platform::g_surface_batches_native_runs.load(std::memory_order_relaxed))+" / "+std::to_string(platform::g_surface_batches_reference_runs.load(std::memory_order_relaxed)));
    add("SURFACE CPU DRAW/WORLD SKIP "+std::to_string(platform::g_surface_batches_cpu_draws_saved)+" / "+std::to_string(platform::g_surface_batches_cpu_worlds_saved));
    add("INDEX CACHE HIT/CHECK TOTAL "+std::to_string(platform::g_surface_index_cache_hits.load(std::memory_order_relaxed))+" / "+std::to_string(platform::g_surface_index_cache_checks.load(std::memory_order_relaxed)));
    add("ENCODED INDEX WORDS SKIPPED "+std::to_string(platform::g_surface_indices_saved.load(std::memory_order_relaxed)));
    add(std::string("DEBUG / ")+Titles[current_page]+" "+std::to_string(current_page+1)+"/4",0xff8dcfff);
    const auto rows=controls(current_page);
    const unsigned first=current_selection<VisibleControls?0:current_selection-VisibleControls+1;
    for(unsigned i=first;i<std::min<unsigned>(first+VisibleControls,unsigned(rows.size()));++i) {
        int value{};std::vector<std::string> choices;const char* label{};
        if(rows[i]==Row::Back){label="PAUSE UI";choices={gd::control_ui.load()?"On":"Off"};}
        else if(rows[i]==Row::Reset){label="WIREFRAME";choices={!gd::wireframe_supported.load()?"Unavailable":wire==0?"Off":wire==1?"Visible":"All resident"};}
        else{label=enhancements_row_label(rows[i]);choices=enhancements_choices(rows[i],value);}
        std::string text=i==current_selection?"> ":"  ";text+=label;
        if(!choices.empty()&&value>=0&&unsigned(value)<choices.size())text+="  "+choices[unsigned(value)];
        if(rows[i]==Row::DiagReport)text+="  >";
        add(std::move(text),i==current_selection?0xffffd080:0xffe5edf5);
    }
    add("D-pad: edit / - L R: page",0xff9eafbf);
    add("- A: all on / - Y: close",0xff9eafbf);
    return result;
}
}
