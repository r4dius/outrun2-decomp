#pragma once
// Port: occlusion feedback for the scenery the extended DRAW DISTANCE adds (implementation in
// pc_scenery_occlusion.inc, compiled with pc_render_queue.cpp).
//
// DRAW DISTANCE (draw_distance.hpp) draws, beside the current section's node list, the lists of the
// next sections: what can be seen from those sections, not from the car. From the car most of it is
// behind the terrain or too thin to cover a pixel. Coast 2 Coast at DRAW DISTANCE 128, 1920x1080
// (Windows D3D11, OR2_CENSUS_PIXELS, 2026-11-20): on the stopped start line 1090 of 1450 draws and on
// the first hill top 961 of 1454 passed no depth-tested sample; the original lists alone draw 722 and
// 359. Each such draw still cost its traversal, material setup, constants and submission: the CPU of
// the main thread follows the draw count.
//
// The draws of a node only the extension adds (not in the lists of the current section or the
// sections behind it, which hold everything the PC draws) are counted by occlusion queries. A node
// whose draws passed no sample in 3 counted frames in a row, and whose bounds lie wholly past 150
// units, is no longer queued, except every 2nd frame (8th while the camera stands still), when it is
// drawn and counted again; it is drawn again from the first frame one sample passes. A camera cut (a
// jump of the eye or a turn of the view) draws every node again. A node coming into view is thus
// drawn at most one frame late plus the answer's latency; the original game shows these nodes only
// when their section is reached.
#include "platform/pc_scene_services_fwd.hpp"
#include <atomic>
#include <cstdint>
#include <vector>

namespace outrun::platform {
struct PcRenderView;
}
namespace outrun::platform::scenery_occlusion {
// The filter applies: stage culling off (DRAW DISTANCE High / Max), no render worker, not a diagnostic
// draw mode, `allowed` set. A/B: the gameplay diagnostic command "diag scenery-occlusion off|on"
// (consoles: the live command channel; desktop: OR2_GAMEPLAY_DIAG), or OR2_SCENERY_OCCLUSION=off.
// Off by default: on the Switch, over the same replayed C2C start and hill (2026-11-21), the queries
// cost more main-thread CPU (+1.2 ms) than the draws they remove save (GPU -0.4 ms).
inline std::atomic<bool> allowed{false};
// Development tuning (gameplay diagnostic "diag occlusion-interval N" / "diag occlusion-visible N"):
// a hidden node's retest period and the shortest requery period of a node in view (0: the defaults).
inline std::atomic<unsigned> tuned_interval{0},tuned_visible{0};
// Small distant objects: with the forced view test of DRAW DISTANCE (stage culling off), a node more
// than 150 units away whose bounding sphere spans less than a size in pixels of a 1080-line screen is
// not drawn. The Switch and the Vita only, no option row (r4dius 2026-11-22, after the comparison page):
// transparent course scenery under 12 px, no fade-in (it cost the whole gain), vehicles untouched.
// Other platforms: off. Diagnostic menu SMALL FAR OBJECTS rows; "diag tiny-cull N" (scenery),
// "diag tiny-cull-vehicles N", "diag tiny-cull-mask N"; 0: off.
#if defined(__SWITCH__)||defined(OR2_VITA)||defined(__vita__)
inline std::atomic<float> tiny_cull_px{12.0f},tiny_cull_vehicle_px{8.0f};
#else
inline std::atomic<float> tiny_cull_px{0.0f},tiny_cull_vehicle_px{0.0f};
#endif
// The kinds of object it applies to (bits, "diag tiny-cull-mask N"): the drawer of an object names
// its kind for the walk (TinyKindScope), the walk adds whether the node is in the alpha queue.
enum TinyKind : unsigned {
    TinySceneryOpaque=1u,TinySceneryAlpha=2u,   // course scenery (race_area 44DF80 lists)
    TinyVehicles=4u,                            // player, rival and traffic cars (vehicle display)
    TinyAnimated=8u,                            // AUTOSCENE / robot / variant owners (people, flags, props)
    TinyOther=16u,                              // any other object
    TinyAll=31u,
};
inline std::atomic<unsigned> tiny_cull_mask{TinySceneryAlpha};   // vehicles untouched (r4dius 2026-11-22)
inline thread_local unsigned tiny_kind=TinyOther;   // TinySceneryOpaque stands for both scenery bits
struct TinyKindScope{
    unsigned previous;
    explicit TinyKindScope(unsigned kind):previous(tiny_kind){tiny_kind=kind;}
    ~TinyKindScope(){tiny_kind=previous;}
    TinyKindScope(const TinyKindScope&)=delete;TinyKindScope& operator=(const TinyKindScope&)=delete;
};
// A car's size for the test (vehicles only when their bit is set): its parts (wheels, lights: nodes and
// objects of their own) go together at the size of the whole car, never part by part.
constexpr float TinyVehicleRadius=2.5f;
// Whether a node of view-space centre z (negative ahead) and radius r is under the size.
inline bool tiny(float z,float r,float tan_half_height,bool alpha){
    if(!(z<-150.0f)||tan_half_height<=0.0f)return false;
    const unsigned kind=tiny_kind==TinySceneryOpaque&&alpha?TinySceneryAlpha:tiny_kind;
    if(!(tiny_cull_mask.load(std::memory_order_relaxed)&kind))return false;
    const float px=(kind==TinyVehicles?tiny_cull_vehicle_px:tiny_cull_px).load(std::memory_order_relaxed);
    if(px<=0.0f)return false;
    return (kind==TinyVehicles?TinyVehicleRadius:r)/(-z*tan_half_height)*540.0f<px;
}
bool enabled();
// race_area 44DF80: `list` (an extended node list, node_lists.hpp) of `section`, and the nodes of the
// current and behind sections' lists (mask[node]!=0). needed: whether the mask must be (re)made.
// part: the object's section table (the mask is kept per part and section).
bool list_needed(std::uint32_t list,std::uint32_t part,std::uint32_t section);
void protect_list(std::uint32_t list,std::uint32_t part,std::uint32_t section,std::vector<std::uint8_t>&& mask);
// 405360 replayed (race_area_runtime): the walked object's list (0: the whole object, every node a
// candidate); frame = the game's frame count.
void object_begin(PcSceneServices& d,const PcRenderView& view,std::uint32_t list,std::uint32_t frame,bool offscreen);
void object_end();
// 405360's list loops: the listed root about to be walked (its whole subtree follows it).
void root(std::int32_t node);
// The walk, for a node about to be queued (centre in view space, radius of the view test):
// true when it is dropped; queued: it was queued.
bool skip(std::uint32_t resource,std::uint32_t node,const float* centre,float radius);
void queued(std::uint32_t resource,std::uint32_t node);
// A flush (the stage objects go to the alpha queue, flushed with the layer): a query around the
// draw of a node the main pass queued, when the flush draws to the back buffer (main: -1 until the
// flush's first such node, then whether it does); 0: none. Ended after the draw.
std::uint32_t draw_begin(PcSceneServices& d,std::uint32_t resource,std::uint32_t node,int& main);
void draw_end(PcSceneServices& d,std::uint32_t query);
// Development counters (frame log): nodes dropped, queries issued since the last call.
void stats_take(std::uint32_t& skipped,std::uint32_t& queries);
}
