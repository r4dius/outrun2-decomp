#pragma once
// Bounded, opt-in elapsed attribution for the scene producer. These intervals
// include preemption and measurement overhead; they are not scheduled CPU cycles.
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>

#ifndef OR2_GAMEPLAY_DIAGNOSTICS
#define OR2_GAMEPLAY_DIAGNOSTICS 0
#endif

namespace outrun::platform::cpu_attribution {
inline constexpr bool Available=OR2_GAMEPLAY_DIAGNOSTICS!=0;
inline constexpr std::uint32_t Unknown=~std::uint32_t(0);
struct Context {
    std::uint32_t caller=Unknown,layer=Unknown,bank=Unknown,object=Unknown;
    std::uint32_t node=Unknown,mesh=Unknown,material=Unknown,pass=Unknown;
    std::uint32_t phase=Unknown;
};
enum class Kind : unsigned char { Work,Wait };
struct Summary {
    std::uint64_t completed_samples{},unsupported_windows{},rejected_lane_windows{},nested_windows{};
    std::uint64_t capped_windows{};
    std::uint64_t incomplete_samples{},missing_root_samples{},scope_calls{},root_calls{};
    std::uint64_t root_elapsed_ticks{},root_exclusive_ticks{},work_ticks{},wait_ticks{},unattributed_ticks{};
    std::uint64_t table_overflow_scopes{},stack_overflow_scopes{},unbalanced_scopes{},clock_order_errors{};
    std::uint64_t reset_refusals{};
    std::uint32_t entries{},max_depth{};
};
struct Bucket {
    Context context{};
    const void* zone{};
    const char* name{};
    std::uint64_t calls{},inclusive_ticks{},exclusive_ticks{},work_ticks{},wait_ticks{},unattributed_ticks{},max_ticks{};
    Kind kind=Kind::Work;
    bool root{},occupied{};
};
namespace detail {
inline constexpr unsigned BucketCount=8192,ProbeLimit=128,StackCount=128,SampleLimit=16;
inline constexpr unsigned Missing=~0u;
struct Frame {
    std::uint64_t start{},children{},child_wait{},serial{};
    unsigned bucket=Missing;
    bool in_wait{},root{};
};
struct Collector {
    std::array<Bucket,BucketCount> buckets{};
    std::array<Frame,StackCount> stack{};
    Summary totals{};
    unsigned depth{},overflow_depth{},generation{};
    std::uint64_t serial{},overflow_start{},sample_root_calls{};
    bool sample_incomplete{},overflow_in_wait{};
};
static_assert(sizeof(Collector)<=1024u*1024u,"CPU attribution must remain within its bounded memory budget");
struct ThreadState {Collector* collector{};Context context{};};
inline ThreadState& thread_state(){static thread_local ThreadState state;return state;}
inline Collector& collector(){static Collector value;return value;}
inline std::atomic<bool> requested{false};
// A coarse report/reset must not materialize or clear the bounded table while
// attribution is Off and has no retained capture to consume.
inline std::atomic<bool> dirty{false};
inline std::atomic<const void*> owner{nullptr};
inline std::atomic<std::uint64_t> rejected_lanes{0};
inline bool context_equal(const Context& a,const Context& b){
    return a.caller==b.caller&&a.layer==b.layer&&a.bank==b.bank&&a.object==b.object&&
        a.node==b.node&&a.mesh==b.mesh&&a.material==b.material&&a.pass==b.pass&&a.phase==b.phase;
}
inline unsigned bucket(Collector& c,const void* zone,const char* name,Context context,Kind kind,bool root){
    // The default report deliberately aggregates nodes and meshes. Keeping their
    // IDs in current_context permits a later focused collector without changing callers.
    context.node=context.mesh=Unknown;
    std::uint64_t hash=std::uint64_t(reinterpret_cast<std::uintptr_t>(zone));
    const auto mix=[&](std::uint32_t value){hash^=value;hash*=1099511628211ull;};
    mix(context.caller);mix(context.layer);mix(context.bank);mix(context.object);
    mix(context.material);mix(context.pass);mix(context.phase);mix(unsigned(kind));mix(root?1u:0u);
    // Probe exhaustion is incomplete attribution even when unused slots remain.
    // Bound failed-key work too: a saturated/colliding diagnostic table must not
    // turn each omitted scope into a full-table scan that distorts kept samples.
    for(unsigned probe=0;probe<ProbeLimit&&probe<BucketCount;++probe){
        const unsigned at=unsigned(hash+probe)&(BucketCount-1u);auto& b=c.buckets[at];
        if(!b.occupied){b.context=context;b.zone=zone;b.name=name;b.kind=kind;b.root=root;b.occupied=true;++c.totals.entries;return at;}
        if(b.zone==zone&&b.kind==kind&&b.root==root&&context_equal(b.context,context))return at;
    }
    ++c.totals.table_overflow_scopes;c.sample_incomplete=true;return Missing;
}
inline void quoted(std::FILE* file,const char* text){
    std::fputc('"',file);
    for(const unsigned char* p=reinterpret_cast<const unsigned char*>(text?text:"?");*p;++p){
        if(*p=='"'||*p=='\\'){std::fputc('\\',file);std::fputc(*p,file);}
        else if(*p<32u)std::fprintf(file,"\\u%04x",unsigned(*p));
        else std::fputc(*p,file);
    }
    std::fputc('"',file);
}
}
inline void set_enabled(bool value){if constexpr(Available)detail::requested.store(value,std::memory_order_release);}
inline bool enabled(){if constexpr(!Available)return false;return detail::requested.load(std::memory_order_relaxed);}
inline bool active(){if constexpr(!Available)return false;return enabled()&&detail::thread_state().collector!=nullptr;}
inline Context current_context(){if constexpr(!Available)return {};return active()?detail::thread_state().context:Context{};}
class ContextScope {
    detail::ThreadState* state_{};Context saved_{};
public:
    explicit ContextScope(Context context){if constexpr(Available)if(active()){state_=&detail::thread_state();saved_=state_->context;state_->context=context;}}
    ~ContextScope(){if(state_)state_->context=saved_;}
    ContextScope(const ContextScope&)=delete;ContextScope& operator=(const ContextScope&)=delete;
};
// Configuration is only an atomic request. The first Window binds the static
// collector to its scene-producer thread; foreign threads cannot steal that lane.
class Window {
    detail::ThreadState* state_{};detail::Collector* previous_{};Context context_{};
    unsigned depth_{};bool top_{};
public:
    explicit Window(bool supported=true){
        if constexpr(Available){
            if(!enabled())return;
            detail::dirty.store(true,std::memory_order_relaxed);
            auto& state=detail::thread_state();const void* mine=&state;
            const void* expected=nullptr;detail::owner.compare_exchange_strong(expected,mine,std::memory_order_acq_rel);
            if(detail::owner.load(std::memory_order_acquire)!=mine){detail::rejected_lanes.fetch_add(1,std::memory_order_relaxed);return;}
            auto& c=detail::collector();state_=&state;previous_=state.collector;context_=state.context;depth_=c.depth;
            if(!supported){++c.totals.unsupported_windows;if(previous_)c.sample_incomplete=true;state.collector=nullptr;return;}
            if(previous_){++c.totals.nested_windows;return;}
            if(c.totals.completed_samples>=detail::SampleLimit){++c.totals.capped_windows;return;}
            top_=true;c.depth=c.overflow_depth=0;c.sample_incomplete=false;c.sample_root_calls=0;
            if(++c.generation==0u)++c.generation;
            state.collector=&c;state.context=Context{};
        }
    }
    ~Window(){
        if(!state_)return;
        auto& c=detail::collector();
        if(top_){
            if(c.depth||c.overflow_depth){++c.totals.unbalanced_scopes;c.sample_incomplete=true;c.depth=c.overflow_depth=0;}
            ++c.totals.completed_samples;
            if(!c.sample_root_calls){++c.totals.missing_root_samples;c.sample_incomplete=true;}
            if(c.sample_incomplete)++c.totals.incomplete_samples;
        }else if(previous_&&state_->collector&&c.depth!=depth_){++c.totals.unbalanced_scopes;c.sample_incomplete=true;c.depth=depth_;}
        state_->collector=previous_;state_->context=context_;
    }
    Window(const Window&)=delete;Window& operator=(const Window&)=delete;
};
struct ScopeToken {
    detail::Collector* collector{};
    std::uint64_t serial{};
    unsigned depth{},generation{};
};
// The caller supplies its existing clock readings; the collector reads no clock.
inline ScopeToken begin(const void* zone,const char* name,std::uint64_t tick,Kind kind=Kind::Work){
    if constexpr(!Available)return {};
    if(!active())return {};
    auto& state=detail::thread_state();auto& c=*state.collector;++c.totals.scope_calls;
    if(c.depth==detail::StackCount||c.overflow_depth){
        if(!c.overflow_depth){c.overflow_start=tick;c.overflow_in_wait=kind==Kind::Wait||(c.depth&&c.stack[c.depth-1u].in_wait);}
        ++c.overflow_depth;++c.totals.stack_overflow_scopes;c.sample_incomplete=true;
        return {&c,0u,detail::StackCount+c.overflow_depth,c.generation};
    }
    const bool root=c.depth==0u;
    const auto index=detail::bucket(c,zone,name,state.context,kind,root);
    const unsigned depth=c.depth++;
    c.stack[depth]={tick,0u,0u,++c.serial,index,kind==Kind::Wait||(depth&&c.stack[depth-1u].in_wait),root};
    c.totals.max_depth=std::max(c.totals.max_depth,c.depth);
    return {&c,c.serial,depth,c.generation};
}
inline void end(ScopeToken token,std::uint64_t tick){
    if constexpr(!Available)return;
    if(!token.collector)return;
    auto& c=*token.collector;
    // A token is owned by its producer lane, including malformed/stale tokens.
    // A foreign caller must not mutate that producer's non-atomic counters.
    if(detail::owner.load(std::memory_order_acquire)!=&detail::thread_state())return;
    if(token.generation!=c.generation||detail::thread_state().collector!=&c){++c.totals.unbalanced_scopes;c.sample_incomplete=true;return;}
    if(token.depth>=detail::StackCount){
        if(!c.overflow_depth||token.depth!=detail::StackCount+c.overflow_depth){++c.totals.unbalanced_scopes;c.sample_incomplete=true;return;}
        if(--c.overflow_depth==0u){
            const auto elapsed=tick>=c.overflow_start?tick-c.overflow_start:0u;
            if(tick<c.overflow_start)++c.totals.clock_order_errors;
            c.totals.unattributed_ticks+=elapsed;
            if(c.depth){auto& parent=c.stack[c.depth-1u];parent.children+=elapsed;if(c.overflow_in_wait)parent.child_wait+=elapsed;}
        }
        return;
    }
    if(c.overflow_depth||c.depth!=token.depth+1u||c.stack[token.depth].serial!=token.serial){++c.totals.unbalanced_scopes;c.sample_incomplete=true;return;}
    const auto frame=c.stack[--c.depth];
    const auto elapsed=tick>=frame.start?tick-frame.start:0u;
    if(tick<frame.start||frame.children>elapsed){++c.totals.clock_order_errors;c.sample_incomplete=true;}
    const auto exclusive=elapsed>=frame.children?elapsed-frame.children:0u;
    const auto waits=frame.in_wait?elapsed:frame.child_wait;
    if(c.depth){auto& parent=c.stack[c.depth-1u];parent.children+=elapsed;parent.child_wait+=waits;}
    if(frame.root){++c.sample_root_calls;++c.totals.root_calls;c.totals.root_elapsed_ticks+=elapsed;c.totals.root_exclusive_ticks+=exclusive;}
    const auto unattributed=frame.bucket==detail::Missing||(frame.root&&!frame.in_wait)?exclusive:0u;
    const auto work=!unattributed&&!frame.in_wait?exclusive:0u;
    const auto wait=!unattributed&&frame.in_wait?exclusive:0u;
    c.totals.work_ticks+=work;c.totals.wait_ticks+=wait;c.totals.unattributed_ticks+=unattributed;
    if(frame.bucket!=detail::Missing){auto& b=c.buckets[frame.bucket];
        ++b.calls;b.inclusive_ticks+=elapsed;b.exclusive_ticks+=exclusive;b.work_ticks+=work;b.wait_ticks+=wait;
        b.unattributed_ticks+=unattributed;b.max_ticks=std::max(b.max_ticks,elapsed);
    }
}
inline Summary summary(){
    if constexpr(!Available)return {};
    auto result=detail::dirty.load(std::memory_order_relaxed)?detail::collector().totals:Summary{};
    result.rejected_lane_windows=detail::rejected_lanes.load(std::memory_order_relaxed);return result;
}
template<class Visitor> inline void visit(Visitor&& visitor){
    if constexpr(Available)if(detail::dirty.load(std::memory_order_relaxed))
        for(const auto& bucket:detail::collector().buckets)if(bucket.occupied)visitor(bucket);
}
// Reset/report belong at the producer's inactive frame boundary. An active
// reset is refused explicitly rather than invalidating outstanding scope tokens.
inline bool reset(){
    if constexpr(!Available)return true;
    if(!detail::dirty.load(std::memory_order_relaxed))return true;
    auto& state=detail::thread_state();const auto owner=detail::owner.load(std::memory_order_acquire);
    if(owner&&owner!=&state)return false;
    auto& c=detail::collector();if(state.collector){++c.totals.reset_refusals;return false;}
    c.buckets.fill(Bucket{});c.stack.fill(detail::Frame{});c.totals={};c.depth=c.overflow_depth=0;c.serial=0;
    c.sample_incomplete=false;c.sample_root_calls=0;detail::rejected_lanes.store(0,std::memory_order_relaxed);
    detail::dirty.store(false,std::memory_order_relaxed);return true;
}
inline void report(std::FILE* file,std::uint64_t frequency,std::uint64_t frames=0){
    if constexpr(!Available)return;
    if(!file)return;
    if(!enabled()&&!detail::dirty.load(std::memory_order_relaxed))return;
    const auto s=summary();if(!enabled()&&!s.completed_samples&&!s.unsupported_windows&&!s.rejected_lane_windows)return;
    std::fprintf(file,"[cpu attribution] lane=scene-producer elapsed-not-cycles=1 overhead-included=1 node-mesh-aggregated=1 sample-limit=16 frequency=%llu frames=%llu completed=%llu unsupported=%llu rejected-lane=%llu nested=%llu capped=%llu incomplete=%llu missing-root=%llu entries=%u max-depth=%u scopes=%llu roots=%llu root_ticks=%llu root_exclusive_ticks=%llu work_ticks=%llu wait_ticks=%llu unattributed_ticks=%llu table-overflow=%llu stack-overflow=%llu unbalanced=%llu clock-errors=%llu reset-refusals=%llu\n",
        (unsigned long long)frequency,(unsigned long long)frames,(unsigned long long)s.completed_samples,(unsigned long long)s.unsupported_windows,
        (unsigned long long)s.rejected_lane_windows,(unsigned long long)s.nested_windows,(unsigned long long)s.capped_windows,(unsigned long long)s.incomplete_samples,(unsigned long long)s.missing_root_samples,
        s.entries,s.max_depth,(unsigned long long)s.scope_calls,(unsigned long long)s.root_calls,(unsigned long long)s.root_elapsed_ticks,(unsigned long long)s.root_exclusive_ticks,
        (unsigned long long)s.work_ticks,(unsigned long long)s.wait_ticks,(unsigned long long)s.unattributed_ticks,(unsigned long long)s.table_overflow_scopes,
        (unsigned long long)s.stack_overflow_scopes,(unsigned long long)s.unbalanced_scopes,(unsigned long long)s.clock_order_errors,(unsigned long long)s.reset_refusals);
    visit([&](const Bucket& b){
        const auto& c=b.context;
        std::fprintf(file,"[cpu attribution row] kind=%s root=%u caller=%u layer=%u bank=%u object=%u node=%u mesh=%u material=%u pass=%u phase=%u zone=",
            b.kind==Kind::Wait?"wait":"work",unsigned(b.root),c.caller,c.layer,c.bank,c.object,c.node,c.mesh,c.material,c.pass,c.phase);
        detail::quoted(file,b.name);
        std::fprintf(file," calls=%llu inclusive_ticks=%llu exclusive_ticks=%llu work_ticks=%llu wait_ticks=%llu unattributed_ticks=%llu max_ticks=%llu\n",
            (unsigned long long)b.calls,(unsigned long long)b.inclusive_ticks,(unsigned long long)b.exclusive_ticks,(unsigned long long)b.work_ticks,
            (unsigned long long)b.wait_ticks,(unsigned long long)b.unattributed_ticks,(unsigned long long)b.max_ticks);
    });
}
}
