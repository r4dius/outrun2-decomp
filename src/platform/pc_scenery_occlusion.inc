// Port: occlusion feedback for the extended DRAW DISTANCE scenery (pc_scenery_occlusion.hpp).
// Included by pc_render_queue.cpp inside namespace outrun::platform.
namespace scenery_occlusion {
#if OR2_NATIVE_SCENE_SERVICES
// The native renderer keeps the ordinary view and size tests. The optional
// feedback experiment requires the compatibility device's query pool.
bool enabled(){return false;}
bool list_needed(std::uint32_t,std::uint32_t,std::uint32_t){return false;}
void protect_list(std::uint32_t,std::uint32_t,std::uint32_t,std::vector<std::uint8_t>&&){}
void object_begin(PcSceneServices&,const PcRenderView&,std::uint32_t,std::uint32_t,bool){}
void object_end(){}
void root(std::int32_t){}
bool skip(std::uint32_t,std::uint32_t,const float*,float){return false;}
void queued(std::uint32_t,std::uint32_t){}
std::uint32_t draw_begin(PcSceneServices&,std::uint32_t,std::uint32_t,int&){return 0;}
void draw_end(PcSceneServices&,std::uint32_t){}
void stats_take(std::uint32_t& skipped,std::uint32_t& queries){skipped=0;queries=0;}
#else
namespace {
// A hidden node is drawn (and counted) again every 2nd frame: one that comes into view (over a crest,
// past a building's edge) is drawn at most one frame late plus the answer's latency (none on a
// lockstep D3D11 run, two frames on the Switch). Every 4th frame leaves out more but showed the
// late sails of moving boats on the C2C coast (2026-11-20).
constexpr std::uint32_t DefaultInterval=2;
// Development A/B: OR2_SCENERY_OCCLUSION_INTERVAL=n (1: every frame, nothing left out).
std::uint32_t test_interval(){
    if(const auto t=tuned_interval.load(std::memory_order_relaxed))return t;
    if constexpr(!DevSwitches)return DefaultInterval;
    static const std::uint32_t n=[]{const char* e=std::getenv("OR2_SCENERY_OCCLUSION_INTERVAL");const auto v=e?std::uint32_t(std::strtoul(e,nullptr,10)):0u;return v?v:DefaultInterval;}();
    return n;
}
// While the camera stands still (the start line, a stop) nothing can come out from behind the
// scenery but a moving object: a hidden node is then drawn again every 8th frame, and at the first
// frame the camera moves again.
constexpr std::uint32_t StillInterval=8;
// A node is left out once 3 frames in a row passed no sample, and only past 150 units: a palm a
// passing car covers for one frame must not blink when it comes back (C2C, 2026-11-20).
constexpr std::uint32_t HiddenFrames=3;
constexpr float MinDistance=150.f;
constexpr std::uint32_t LongHidden=30;
// A node in view is counted again 8 to 31 frames later: leaving the view late only delays the saving,
// and its queries cost about a PC draw each (C2C after the first crest: ~180 a frame).
constexpr std::uint32_t VisibleMin=8,VisibleSpread=24;
constexpr unsigned QueryBlock=512;         // queries created at once
// Development trial (off): OR2_SCENERY_TINY=n counts a node whose draws of a counted frame pass at
// most n samples (output pixels) as hidden. Tried 2026-11-20 at 4: 7% fewer draws on the C2C hill but
// nodes up to ~200 pixels drawn late in half the frames, so it stays off.
std::uint32_t tiny_samples(PcD3D9Device& d){
    if constexpr(!DevSwitches)return 0u;
    static const unsigned pixels=[]{const char* e=std::getenv("OR2_SCENERY_TINY");return e?unsigned(std::strtoul(e,nullptr,10)):0u;}();
    return pixels?std::uint32_t(double(pixels)*d.occlusion_sample_density()+0.5):0u;
}
constexpr std::uint32_t MaxAge=8;         // an answer still missing after 8 frames counts as visible
constexpr std::uint32_t None32=0xffffffffu;
struct Result {std::uint32_t frame{None32};std::uint16_t issued{},resolved{};bool any{};std::uint32_t samples{};};
struct Node {
    std::uint32_t queued_pass{};          // the main pass that queued it (State::pass)
    std::uint32_t decided{None32};        // the frame of the last complete answer
    std::uint32_t next_test{};
    std::uint32_t next_query{};           // a node in view: the frame it is counted again
    std::uint32_t last_test{};
    bool hidden{};
    std::uint8_t zero_streak{};           // answered frames in a row with no sample
    std::array<Result,4> results{};       // by frame % 4: the answers of the frames in flight
};
struct Pending {std::uint64_t key;std::uint32_t frame,query;};
struct List {std::uint64_t key{};const std::vector<std::uint8_t>* mask{};};
struct State {
    std::unordered_map<std::uint64_t,Node> nodes;
    std::unordered_map<std::uint32_t,List> lists;                         // node list address -> its mask
    std::unordered_map<std::uint64_t,std::vector<std::uint8_t>> masks;   // (object part, section) -> protected nodes
    std::vector<Pending> pending;
    std::vector<std::uint32_t> free_queries;
    PcD3D9Device* device{};
    const std::vector<std::uint8_t>* list{};   // the object being walked (main pass, extended list)
    bool root{};                                // the listed root being walked is filtered
    std::uint32_t frame{None32},cut{},pass{},pass_counter{},moving_since{};
    bool have_view{},still{},was_allowed{true},out_of_queries{};
    std::array<float,16> view{};
    std::uint32_t skipped{},queries{};
    std::uint64_t report_issued{},report_answered{},report_dropped{},report_skipped{};std::uint32_t report_frames{};
};
State& state(){static State s;return s;}
std::uint64_t key_of(std::uint32_t resource,std::uint32_t node){return (std::uint64_t(resource)<<32)|node;}
std::uint32_t spread(std::uint64_t key){key^=key>>29;key*=0xbf58476d1ce4e5b9ull;key^=key>>32;return std::uint32_t(key);}
std::uint32_t trace_node(){if constexpr(!DevSwitches)return 0u;static const std::uint32_t n=[]{const char* e=std::getenv("OR2_SCENERY_OCCLUSION_TRACE");return e?std::uint32_t(std::strtoul(e,nullptr,10)):0u;}();return n;}
void trace(const char* what,std::uint64_t key,std::uint32_t frame,std::uint32_t a=0,std::uint32_t b=0){if(trace_node()&&std::uint32_t(key)==trace_node())std::fprintf(stdout,"[occlusion trace] %s frame %u %u %u%c",what,frame,a,b,10);}
void reset(State& s){s.nodes.clear();s.pending.clear();s.free_queries.clear();s.have_view=false;s.frame=None32;s.out_of_queries=false;}
// The answers ready now, oldest first; a node's frame is decided once all its draws answered.
void resolve(State& s,PcD3D9Device& d,std::uint32_t frame){
    std::size_t kept=0;
    const auto tiny=s.pending.empty()?0u:tiny_samples(d);
    const auto wait=d.query_answer_frames();
    for(auto& p:s.pending){
        if(frame-p.frame<wait){s.pending[kept++]=p;continue;}   // cannot answer yet: not asked
        std::uint32_t samples=0;
        const bool ready=d.query_get_data(p.query,samples)==0u;
        if(!ready&&frame-p.frame<=MaxAge){s.pending[kept++]=p;continue;}
        if(!ready){samples=1;++s.report_dropped;}   // no answer: visible
        else ++s.report_answered;
        if(const auto it=s.nodes.find(p.key);it!=s.nodes.end()){
            auto& n=it->second;auto& r=n.results[p.frame%4u];
            if(r.frame==p.frame){
                ++r.resolved;r.samples+=samples;r.any=r.any||r.samples>tiny;trace("answer",p.key,p.frame,samples,r.issued);
                if(r.resolved>=r.issued&&(n.decided==None32||p.frame>n.decided)){
                    const bool was=n.hidden;
                    n.decided=p.frame;
                    n.zero_streak=r.any?0:std::uint8_t(std::min<unsigned>(n.zero_streak+1u,255u));
                    n.hidden=n.zero_streak>=(was?1u:HiddenFrames);   // once hidden, a test passing no sample keeps it so
                    if(n.hidden&&!was)n.next_test=frame+1u+spread(p.key)%test_interval();
                    if(!n.hidden){const auto t=tuned_visible.load(std::memory_order_relaxed);
                        n.next_query=frame+(t?t+spread(p.key^frame)%(3u*t):VisibleMin+spread(p.key^frame)%VisibleSpread);}
                }
            }
        }
        // Expired unanswered queries return to the pool too (a new BEGIN restarts them): dropping them made
        // the pool create new blocks, each creation waiting for the Switch relay worker.
        s.free_queries.push_back(p.query);
    }
    s.pending.resize(kept);
}
// A cut: the eye jumped or the view turned since the previous frame (or frames were skipped).
bool camera_cut(State& s,const PcRenderView& view,std::uint32_t frame){
    std::array<float,16> v;std::memcpy(v.data(),view.view_95d860.data(),64);
    bool cut=!s.have_view||frame!=s.frame+1u;
    if(!cut){
        for(unsigned r=0;r<3&&!cut;++r){   // each axis turned less than ~8 degrees
            const float dot=v[r*4]*s.view[r*4]+v[r*4+1]*s.view[r*4+1]+v[r*4+2]*s.view[r*4+2];
            cut=!(dot>0.99f);
        }
        // the eye: e_j = -sum_k t_k V[j][k] (row vectors: p V, the origin at the eye)
        float moved=0.f;
        for(unsigned j=0;j<3;++j){
            const float a=-(v[12]*v[j*4]+v[13]*v[j*4+1]+v[14]*v[j*4+2]);
            const float b=-(s.view[12]*s.view[j*4]+s.view[13]*s.view[j*4+1]+s.view[14]*s.view[j*4+2]);
            moved+=(a-b)*(a-b);
        }
        cut=cut||!(moved<30.f*30.f);
        // still: the eye moved less than 1 cm and no axis turned more than ~0.1 degree
        bool still=moved<0.01f*0.01f;
        for(unsigned r=0;r<3&&still;++r)still=v[r*4]*s.view[r*4]+v[r*4+1]*s.view[r*4+1]+v[r*4+2]*s.view[r*4+2]>0.999998f;
        if(s.still&&!still)s.moving_since=frame;
        s.still=still&&!cut;
    }else{s.still=false;s.moving_since=frame;}
    s.view=v;s.have_view=true;
    return cut;
}
}
bool flush_main(PcD3D9Device& d);
bool enabled(){
    if(!allowed.load(std::memory_order_relaxed))return false;
    if(!enhancements::tweak_on(enhancements::Tweak::DisableStageCulling)||enhancements::tweak_draw_distance()==0u)return false;
    if(render_worker_running()||gameplay_diag::wireframe_all()||gameplay_diag::disabled(gameplay_diag::Feature::GpuDraws)||!stage_view_cull())return false;
    if constexpr(DevSwitches){
        static const bool off=[]{const char* e=std::getenv("OR2_SCENERY_OCCLUSION");return e&&std::strcmp(e,"off")==0;}();
        if(off)return false;
    }
    return true;
}
bool list_needed(std::uint32_t list,std::uint32_t part,std::uint32_t section){
    // The mask belongs to the object's section tables and the section, not to the list's address: a
    // list rebuilt at a new address every frame reuses it.
    auto& s=state();const auto key=(std::uint64_t(part)<<32)|section;
    const auto m=s.masks.find(key);
    if(m==s.masks.end())return true;
    if(s.lists.size()>=8192u)s.lists.clear();
    s.lists[list]=List{key,&m->second};
    return false;
}
void protect_list(std::uint32_t list,std::uint32_t part,std::uint32_t section,std::vector<std::uint8_t>&& mask){
    auto& s=state();const auto key=(std::uint64_t(part)<<32)|section;
    if(s.masks.size()>=4096u){s.masks.clear();s.lists.clear();}
    if(s.lists.size()>=8192u)s.lists.clear();
    auto& stored=s.masks[key];stored=std::move(mask);
    s.lists[list]=List{key,&stored};
}
void object_begin(PcD3D9Device& d,const PcRenderView& view,std::uint32_t list,std::uint32_t frame,bool offscreen){
    auto& s=state();s.list=nullptr;s.root=false;   // the pass stays for the objects of other lists
    if(!allowed.load(std::memory_order_relaxed)){s.was_allowed=false;s.pass=0;return;}
    if(!enabled())return;
    // A whole object (no node list: the course's background objects, 44DE10 / 44E290): every node a
    // candidate. On the C2C start line one such object (58 nodes, 1.6 to 2.5 km away, hidden behind
    // the start buildings) was 200 draws a frame passing no sample, as on the PC.
    const auto it=list?s.lists.find(list):s.lists.end();
    if(list&&it==s.lists.end())return;
    if(offscreen||!flush_main(d)){s.pass=0;return;}
    if(s.device!=&d){reset(s);s.device=&d;}
    if(!s.was_allowed){   // back on: everything is counted again, the same device's queries kept
        auto free=std::move(s.free_queries);for(const auto& q:s.pending)free.push_back(q.query);
        const bool out=s.out_of_queries;reset(s);s.free_queries=std::move(free);s.out_of_queries=out;s.was_allowed=true;}
    if(frame!=s.frame){
        resolve(s,d,frame);
        // The log (every 300 counted frames): queries issued, answered, dropped unanswered after MaxAge,
        // nodes left out, all per frame; the Switch relay reports its own side ([render thread queries]).
        if(++s.report_frames>=300u){
            const double n=double(s.report_frames);
            std::printf("[scenery occlusion] per frame: issued %.1f answered %.1f dropped-unanswered %.1f nodes-left-out %.1f pending %zu pool %zu\n",
                double(s.report_issued)/n,double(s.report_answered)/n,double(s.report_dropped)/n,double(s.report_skipped)/n,s.pending.size(),s.free_queries.size());
            s.report_issued=s.report_answered=s.report_dropped=s.report_skipped=0;s.report_frames=0;
        }
        if(camera_cut(s,view,frame))s.cut=frame;
        s.frame=frame;++s.pass_counter;
    }
    s.pass=s.pass_counter;
    if(list)s.list=it->second.mask;
    else{static const std::vector<std::uint8_t> none;s.list=&none;s.root=true;}   // the walk from node 0: no list loop sets it
}
void object_end(){auto& s=state();s.list=nullptr;s.root=false;}
void root(std::int32_t node){
    auto& s=state();
    s.root=s.list&&node>=0&&!(std::size_t(node)<s.list->size()&&(*s.list)[std::size_t(node)]);
}
bool skip(std::uint32_t resource,std::uint32_t node,const float* v,float r){
    auto& s=state();if(!s.root)return false;
    const auto it=s.nodes.find(key_of(resource,node));
    if(it==s.nodes.end())return false;
    auto& n=it->second;
    if(!n.hidden||n.decided<s.cut)return false;   // seen, or decided before a camera cut
    // Wholly past MinDistance (the walk's own radius), or hidden for LongHidden counted frames in a row
    // (a large background node whose bounds reach the car): a briefly covered object near the car
    // is always drawn.
    if(!(v[2]+r<-MinDistance)&&n.zero_streak<LongHidden)return false;
    if(s.frame>=n.next_test||n.last_test<s.moving_since){   // its test frame, or the camera moves again
        n.next_test=s.frame+(s.still?StillInterval:test_interval());n.last_test=s.frame;trace("test",it->first,s.frame);return false;}
    trace("skip",it->first,s.frame);++s.skipped;++s.report_skipped;return true;
}
void queued(std::uint32_t resource,std::uint32_t node){
    auto& s=state();if(!s.root)return;
    s.nodes[key_of(resource,node)].queued_pass=s.pass;
}
bool flush_main(PcD3D9Device& d){
    const auto target=d.get_render_target(0),back=d.get_back_buffer();
    const bool main=target&&target==back;
    if(target)d.release(target);   // get_back_buffer is not reference counted by the port devices
    return main;
}
std::uint32_t draw_begin(PcD3D9Device& d,std::uint32_t resource,std::uint32_t node,int& main){
    auto& s=state();
    if(!s.pass||&d!=s.device)return 0;
    const auto it=s.nodes.find(key_of(resource,node));
    if(it==s.nodes.end()||it->second.queued_pass!=s.pass)return 0;
    if(main<0)main=flush_main(d)?1:0;   // once per flush: a reflection face or another target is not counted
    if(!main)return 0;
    if(!it->second.hidden&&it->second.decided!=None32&&s.frame<it->second.next_query)return 0;   // in view: not this frame
    auto& r=it->second.results[s.frame%4u];
    if(r.frame!=s.frame)r=Result{s.frame,0,0,false};
    if(s.free_queries.empty()&&!s.out_of_queries){
        // Created by blocks: the Switch relay waits for its worker at each creation (SwitchD3D9Relay::
        // create_occlusion_query), so one at a time between the draws stalled the first race frames for
        // seconds (Switch, 2026-11-20). In a block only the first creation waits.
        for(unsigned k=0;k<QueryBlock;++k){
            const auto created=d.create_occlusion_query();
            if(!created){s.out_of_queries=true;break;}
            s.free_queries.push_back(created);
        }
    }
    if(s.free_queries.empty()){   // none left: drawn, not counted, so taken as seen
        r.any=true;it->second.hidden=false;it->second.decided=s.frame;return 0;}
    const std::uint32_t q=s.free_queries.back();s.free_queries.pop_back();
    ++r.issued;
    d.query_issue(q,2u);   // D3DISSUE_BEGIN
    s.pending.push_back({it->first,s.frame,q});++s.queries;++s.report_issued;
    return q;
}
void draw_end(PcD3D9Device& d,std::uint32_t query){if(query)d.query_issue(query,1u);}   // D3DISSUE_END
void stats_take(std::uint32_t& skipped,std::uint32_t& queries){
    auto& s=state();skipped=s.skipped;queries=s.queries;s.skipped=s.queries=0;
}
#endif
}
