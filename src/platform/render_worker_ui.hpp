#pragma once
#include "enhancements/hud_widescreen.hpp"
#include "platform/gameplay_diagnostics.hpp"
#include "platform/render_worker.hpp"
#include "platform/soft_particle_context.hpp"

namespace outrun::platform {
// Keep layer placement, reduced-resolution particles and the diagnostics
// visibility policy when a draw crosses the traversal worker.
template<class F> void render_worker_submit_ui(F&& f){
    const auto context=enhancements::ui_layer_context();
    const bool soft=g_pc_soft_particles;
    const bool diagnostic_ui=gameplay_diag::Built&&gameplay_diag::control_ui_depth!=0;
    const bool inspector=gameplay_diag::Built&&gameplay_diag::preserve_ui!=0&&gameplay_diag::control_ui_depth==0;
    render_worker_submit([g=std::decay_t<F>(std::forward<F>(f)),context,soft,diagnostic_ui,inspector]()mutable{
        const gameplay_diag::UiScope keep_diagnostic_ui(diagnostic_ui);
        enhancements::UiLayerFlushScope ui((context&1u)!=0,(context&2u)!=0);
        SoftParticleScope particles(soft);
        if(inspector){const gameplay_diag::DebugUiScope keep_inspector;g();}else g();});
}
}
