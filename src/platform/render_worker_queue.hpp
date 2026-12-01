#pragma once
// Port-only raw queue flush (405350 retains the queue) and shader reset.
// Keep the producer's palettes/matrices alive through the established snapshot
// path instead of performing a synchronous Flush on the producer.
#include "platform/pc_render_flush.hpp"
#include "platform/render_worker.hpp"
#include <stdexcept>
namespace outrun::platform {
inline void render_worker_raw_flush(PcFlushContext& fl,PcRenderContext& q){
    // 4056D0 overrides made while the worker runs wait in the undo list for the 4052C0 flush to
    // apply them (PcRenderQueue::DeferredOverride); this flush needs them in effect too: applied
    // here once the worker is idle, as without the worker (the undo list keeps their old values).
    bool deferred=false;for(const auto& u:q.opaque.undo)if(u.resource&PcRenderQueue::DeferredOverride)deferred=true;
    if(deferred){
        render_worker_fence();
        for(auto& u:q.opaque.undo)if(u.resource&PcRenderQueue::DeferredOverride){
            u.resource&=~PcRenderQueue::DeferredOverride;
            auto* bank=fl.bank(u.resource);if(!bank)throw std::runtime_error("4056D0 override bank not loaded");
            const std::uint32_t old=bank->view().u32(u.offset);bank->view().put32(u.offset,u.value);u.value=old;
        }
    }
    std::vector<std::uint32_t> order(q.opaque.count);
    for(std::uint32_t i=0;i<q.opaque.count;++i)order[i]=i;
    if(render_worker_running()&&!render_worker_thread())
        render_queue_flush_405890_async(fl,q.opaque,std::move(order),fl.matrices?fl.matrices:&q.matrices);
    else render_queue_flush_405890(fl,q.opaque,order);
}
inline void render_worker_shader_reset(PcRenderGlobals& globals){
    auto* g=&globals;
    render_worker_submit([g]{g->w(0x89ede0u)=0;g->w(0x89ede8u)=0;});
}
}
