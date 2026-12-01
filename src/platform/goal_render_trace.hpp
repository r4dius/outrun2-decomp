#pragma once
// Bounded render investigation: snapshots of the actual PMT
// flush, retained across moving, paused and resumed frames. No file I/O from
// draw calls. A frame pointer is copied with each asynchronous flush context.
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <set>
#include <string>
namespace outrun::platform {
struct GoalRenderTrace {
    static constexpr unsigned Phases=24,FramesPerPhase=12,EntriesPerFrame=512;
    using Matrix=std::array<std::uint32_t,16>;
    struct Entry {std::uint32_t resource{},object{},node{},mesh{},pass{},flags{},bank_tag{};
        std::uint32_t object_index{},node_index{},material{~0u},material_flags{},depth_write{},depth_compare{},depth_bias{},slope_bias{};
        Matrix world{},view{},projection{};};
    struct GpuEntry {
        std::uint64_t epoch{},pipeline{},vertex_buffer{},index_buffer{},uniform_buffer{},source_constants{};
        std::uint64_t geometry_hash{};
        std::uint64_t source_wvp{};
        std::uint32_t vs{},ps{},fvf{},count{},first{},samples{},depth_format{};std::int32_t base{};
        std::uint32_t flags{},order{};std::array<float,4> viewport{};
        std::uint32_t cull{},depth_compare{},depth_bias{},alpha_blend{},colour_write{};
        const std::uint8_t* constant_memory{};
        std::array<std::uint32_t,5> uniform_offsets{};Matrix uploaded_constants{},uploaded_wvp{};
    };
    struct Frame {
        std::uint32_t frame{},mode{},variant{},stage{},section{},pause{},rate{},updates{},models{},phase{};
        float blend{};std::int64_t accumulator{};
        std::atomic<unsigned> entries{};
        std::array<Entry,EntriesPerFrame> draws{};
        std::atomic<unsigned> gpu_entries{};
        std::atomic<unsigned> gpu_body_entries{},gpu_post_entries{},gpu_constant_checks{},gpu_constant_mismatches{};
        unsigned final_constant_checks{},final_constant_mismatches{};
        std::array<GpuEntry,512> gpu_draws{};
        void record(const Entry& e){
            const auto i=entries.fetch_add(1,std::memory_order_relaxed);
            if(i<draws.size())draws[i]=e;
        }
        void record_gpu(GpuEntry e){
            e.order=gpu_entries.fetch_add(1,std::memory_order_relaxed);
            if(e.uniform_buffer&&!(e.flags&3u)){
                gpu_constant_checks.fetch_add(1,std::memory_order_relaxed);
                if(e.source_constants!=GoalRenderTrace::hash(e.uploaded_constants))gpu_constant_mismatches.fetch_add(1,std::memory_order_relaxed);
                if(e.source_wvp&&e.source_wvp!=GoalRenderTrace::hash(e.uploaded_wvp))gpu_constant_mismatches.fetch_add(1,std::memory_order_relaxed);
            }
            if(e.flags&3u){const auto n=gpu_post_entries.fetch_add(1,std::memory_order_relaxed);gpu_draws[448u+n%64u]=e;}
            else{const auto n=gpu_body_entries.fetch_add(1,std::memory_order_relaxed);if(n<448)gpu_draws[n]=e;}
        }
        void verify_gpu_uploads(){
            // Called before finishing this scene, while its fenced upload
            // storage is still alive. Detect a later draw overwriting an
            // earlier draw's constants, beyond the immediate upload check.
            const auto n=std::min(gpu_body_entries.load(),448u);
            for(unsigned i=0;i<n;++i){const auto& e=gpu_draws[i];if(!e.constant_memory)continue;
                Matrix c0,c64;std::memcpy(c0.data(),e.constant_memory,64);std::memcpy(c64.data(),e.constant_memory+64u*16u,64);
                ++final_constant_checks;
                if(c0!=e.uploaded_constants||c64!=e.uploaded_wvp)++final_constant_mismatches;
            }
        }
    };
    // A runtime array preserves the bounded contiguous snapshots without
    // expanding a huge nested aggregate constructor in every translation unit.
    std::unique_ptr<Frame[]> frames{std::make_unique<Frame[]>(Phases*FramesPerPhase)};
    std::array<unsigned,Phases> seen{},captured{};
    std::string path;Frame* current{};bool was_active{},paused{},dump_requested{};unsigned visit{};
    bool trace_materials{};std::uint32_t selected_stage{~0u};
    std::uint32_t first_frame{},last_frame{~0u};
    ~GoalRenderTrace(){if(!path.empty())dump();}
    static std::uint64_t hash(const Matrix& m){
        std::uint64_t h=14695981039346656037ull;
        for(auto v:m){h^=v;h*=1099511628211ull;}return h;
    }
    Frame* begin(bool active,std::uint32_t frame,std::uint32_t mode,std::uint32_t variant,
        std::uint32_t stage,std::uint32_t section,std::uint32_t pause,std::uint32_t rate,
        std::uint32_t updates,std::uint32_t models,float blend,std::int64_t accumulator){
        current=nullptr;
        // A delayed investigation must not exhaust its bounded snapshots on
        // the starting grid before reaching the reported rendering defect.
        if(frame<first_frame||frame>last_frame)return nullptr;
        if(!active){if(was_active)dump_requested=true;was_active=false;return nullptr;}
        const unsigned group=stage==0u?12u:0u;
        if(!was_active&&!dump_requested){
            for(unsigned i=group;i<group+12u;++i){seen[i]=captured[i]=0;}
            paused=false;++visit;
        }
        was_active=true;if(pause)paused=true;
        const unsigned phase=group+(models?6u:0u)+(mode==19u||mode==33u?3u:0u)+(pause?1u:paused?2u:0u);
        const auto n=seen[phase]++;
        if(captured[phase]>=FramesPerPhase||(n>=4u&&(n-4u)%8u))return nullptr;
        auto& f=frames[phase*FramesPerPhase+captured[phase]++];
        f.frame=frame;f.mode=mode;f.variant=variant;f.stage=stage;f.section=section;
        f.pause=pause;f.rate=rate;f.updates=updates;f.models=models;f.phase=phase;
        f.blend=blend;f.accumulator=accumulator;f.entries.store(0,std::memory_order_relaxed);
        f.gpu_entries.store(0,std::memory_order_relaxed);
        f.gpu_body_entries=0;f.gpu_post_entries=0;f.gpu_constant_checks=0;f.gpu_constant_mismatches=0;
        f.final_constant_checks=f.final_constant_mismatches=0;
        current=&f;
        if(pause&&(captured[phase]==4u||captured[phase]==FramesPerPhase))dump_requested=true;
        return current;
    }
    // Call only after the render/relay workers have settled, in pause/results
    // or shutdown. The arrays are never reused while a snapshot may refer to them.
    bool dump(){
        if(path.empty())return false;
        auto* out=std::fopen(path.c_str(),"wb");if(!out)return false;
        std::fprintf(out,"Course PMT flush trace v4; visit=%u; matrix values are IEEE-754 hex words.\n",visit);
        std::set<std::uint64_t> matrices;
        auto matrix=[&](const Matrix& m){const auto h=hash(m);if(matrices.insert(h).second){
            std::fprintf(out,"matrix %016llx",(unsigned long long)h);
            for(auto v:m)std::fprintf(out," %08x",v);std::fputc('\n',out);}return h;};
        for(unsigned phase=0;phase<Phases;++phase)for(unsigned i=0;i<captured[phase];++i){
            const auto& f=frames[phase*FramesPerPhase+i];const auto n=f.entries.load(std::memory_order_relaxed);
            std::fprintf(out,"frame=%u mode=%u variant=%u stage=%u section=%u pause=%u fps=%u updates=%u models=%u phase=%u blend=%.9g accumulator=%lld entries=%u dropped=%u\n",
                f.frame,f.mode,f.variant,f.stage,f.section,f.pause,f.rate,f.updates,f.models,f.phase,
                f.blend,(long long)f.accumulator,n,n>EntriesPerFrame?n-EntriesPerFrame:0);
            for(unsigned k=0;k<std::min(n,EntriesPerFrame);++k){const auto& e=f.draws[k];
                const auto w=matrix(e.world),v=matrix(e.view),p=matrix(e.projection);
                std::fprintf(out," draw resource=%x object=%x node=%x mesh=%x pass=%u flags=%x bank-tag=%x world=%016llx view=%016llx projection=%016llx\n",
                    e.resource,e.object,e.node,e.mesh,e.pass,e.flags,e.bank_tag,
                    (unsigned long long)w,(unsigned long long)v,(unsigned long long)p);
                if(e.material!=~0u)std::fprintf(out,"  material bank=%u object=%u node=%u material=%u pass=%u flags=%08x depth-write=%u depth-compare=%u depth-bias=%08x slope-bias=%08x\n",
                    e.resource,e.object_index,e.node_index,e.material,e.pass,e.material_flags,e.depth_write,e.depth_compare,e.depth_bias,e.slope_bias);
            }
            const auto gpu_count=f.gpu_entries.load(std::memory_order_relaxed);
            const unsigned bodies=f.gpu_body_entries.load(),posts=f.gpu_post_entries.load();
            std::fprintf(out," gpu-packets=%u gpu-body=%u gpu-post=%u constant-checks=%u constant-mismatches=%u\n",gpu_count,bodies,posts,f.gpu_constant_checks.load(),f.gpu_constant_mismatches.load());
            std::fprintf(out," gpu-final-constant-checks=%u gpu-final-constant-mismatches=%u\n",f.final_constant_checks,f.final_constant_mismatches);
            for(unsigned k=0;k<std::min(bodies,448u)+std::min(posts,64u);++k){const auto& e=f.gpu_draws[k<std::min(bodies,448u)?k:448u+k-std::min(bodies,448u)];
                const auto constants=matrix(e.uploaded_constants);
                const auto wvp=matrix(e.uploaded_wvp);
                std::fprintf(out," gpu-wvp source-c64=%016llx uploaded-c64=%016llx depth-format=%u\n",(unsigned long long)e.source_wvp,(unsigned long long)wvp,e.depth_format);
                std::fprintf(out," gpu-state cull=%u depth-compare=%u depth-bias=%08x alpha-blend=%u colour-write=%u\n",e.cull,e.depth_compare,e.depth_bias,e.alpha_blend,e.colour_write);
                std::fprintf(out," gpu epoch=%llu pipeline=%llx vb=%llx ib=%llx uniform-buffer=%llx vs=%x ps=%x fvf=%x count=%u first=%u base=%d samples=%u source-c0=%016llx uploaded-c0=%016llx offsets=%u,%u,%u,%u,%u order=%u flags=%x geometry=%llx viewport=%.9g,%.9g,%.9g,%.9g\n",
                    (unsigned long long)e.epoch,(unsigned long long)e.pipeline,(unsigned long long)e.vertex_buffer,
                    (unsigned long long)e.index_buffer,(unsigned long long)e.uniform_buffer,e.vs,e.ps,e.fvf,e.count,e.first,e.base,e.samples,
                    (unsigned long long)e.source_constants,(unsigned long long)constants,
                    e.uniform_offsets[0],e.uniform_offsets[1],e.uniform_offsets[2],e.uniform_offsets[3],e.uniform_offsets[4],
                    e.order,e.flags,(unsigned long long)e.geometry_hash,e.viewport[0],e.viewport[1],e.viewport[2],e.viewport[3]);
            }
        }
        const bool ok=std::ferror(out)==0;std::fclose(out);dump_requested=false;return ok;
    }
};
inline std::unique_ptr<GoalRenderTrace> g_goal_render_trace;
// Development capture trigger read by the presentation thread.
inline std::atomic<bool> g_goal_render_capture_active{};
inline void configure_goal_render_trace(std::string path){
    g_goal_render_trace=std::make_unique<GoalRenderTrace>();g_goal_render_trace->path=std::move(path);
}
inline GoalRenderTrace::Frame* current_goal_render_trace(){return g_goal_render_trace?g_goal_render_trace->current:nullptr;}
}
