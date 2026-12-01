#pragma once
// Port enhancement draw_distance (tweaks.hpp): DispStage (44DF80) draws each stage object with the
// node list of the car's track section only ([part + section*4]), so scenery appears late. With
// draw_distance = N the list is the union of the lists of that section and the next N (each node
// once), minus the nodes OutRun2006Tweaks v0.6.1 found to be LOD models or far track pieces when
// drawn early (its OutRun2006Tweaks.lods.ini, commit 08e5efb,
// https://github.com/emoose/OutRun2006Tweaks, Copyright (c) 2023 emoose, MIT licence: see
// THIRD_PARTY_NOTICES.md); the car's own section keeps every node. Grand Canyon (stage 20) stops
// at 80 sections while the car is before section 30 (track pieces above the start), as Tweaks.
#include "enhancements/config.hpp"
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

namespace outrun::enhancements {
struct DrawDistanceReader {
    std::function<std::uint32_t(std::uint32_t)> u32;
    std::function<std::uint16_t(std::uint32_t)> u16;
    // Optional: the host bytes from `a` and how many of them can be read in one piece (0 / nullptr:
    // read with u16). The node lists are read through it a page at a time instead of per node.
    std::function<const std::uint8_t*(std::uint32_t a,std::size_t& available)> span;
    bool arcade_models{};   // node indices of the converted arcade course model
    std::uint64_t section_list_revision{}; // zero when the caller cannot identify the loaded data
};
// The merged node list's address (node_lists.hpp) for `object` of `stage` ([7D2E8C]) at
// `section`, from the object's section table `part`. Nodes below
// `authored_prefix` keep the current section's visibility only. The PALM_T
// shore repair belongs to the current section, after merging its neighbors.
// `variant_resource`: the course bank's resource when variant_lead_ins(resource) applies, else 0;
// its lead-in nodes count as authored nodes of their sections.
std::uint32_t draw_distance_nodes(std::uint32_t behind,std::uint32_t stage,std::uint32_t object,std::uint32_t part,std::uint32_t section,
    std::uint32_t section_count,const DrawDistanceReader&,std::uint32_t authored_prefix=0,bool palm_trial_shore=false,
    std::uint32_t variant_resource=0);
bool restore_palm_trial_shore(std::uint32_t section);
// Port fix (COURSE GEOMETRY FIXES): the first C2C race ends on PALM_T (stage 60; PALM_BT, 62, is its
// twin), which exists in the PC data only and keeps the PC model and lists with MODELS arcade, while
// the first race of C2C level 2 starts on PALM, replaced by the arcade bank and its lists. The arcade
// lists show the buildings much earlier: the houses in front of the marina popped in close in race 1
// (r4dius 2026-11-22), and in race 4 with MODELS PC (PC PALM has the same lists). variant_visibility.inc
// (tools/arcade/variant_visibility.py) gives the PC nodes the sections before their own list runs
// where the arcade Palm Beach lists their counterparts: PALM_T and PALM_BT always, PALM with MODELS
// PC only. Keeping only the last 24 of those sections still showed them late (r4dius 2026-11-23).
// True when the bank `resource` (the stage descriptor's resource word) has lead-ins and they apply.
bool variant_lead_ins(std::uint32_t resource);
// Calls `add` for each lead-in node of `object` at `section`.
void variant_lead_in_nodes(std::uint32_t resource,std::uint32_t object,std::uint32_t section,const std::function<void(std::uint16_t)>& add);
// Visibility span (trial): a node another section's list adds is kept only when the lists hold it
// over at least first_offset / span sections from where it first appears (0: every node kept). A
// section's list holds what is visible from that section, so a node only the lists of a few
// sections far ahead hold is local scenery there, hidden from the car (behind a hill or a building),
// while a landmark seen from far is in the lists of a long stretch of road.
// 0.25 (2026-11-21, PC census of the C2C start and first hill at DRAW DISTANCE 128): 463 and 801
// fewer draws; no draw over 99 pixels lost, 2 of 10-99 pixels at the start, 113 of 1-9 on the hill.
inline std::atomic<float> g_draw_distance_span{0.25f};
// Extended visibility must not select two authored alternatives at once.
// Resolve all objects together, preserving the current section's selection.
const std::vector<std::uint32_t>& draw_distance_arcade_alternatives(std::uint32_t stage,
    const std::vector<std::uint32_t>& extended,const std::vector<std::uint32_t>& authored,
    const DrawDistanceReader&);
// Resolve the two extended Palm Beach Arcade building lists together.
std::array<std::uint32_t,2> draw_distance_palm_buildings(std::array<std::uint32_t,2> extended,
    std::uint32_t authored_proxies,const DrawDistanceReader&);
// A node the exclusion table leaves out past the car's section.
bool draw_distance_excluded(std::uint32_t stage,std::uint32_t object,std::uint32_t node,bool arcade_models=false);
// Port fix scenery_behind_fix (tweaks.hpp): the `behind` count draw_distance_nodes takes, 0 when off.
// A section's list holds the nodes seen from that section looking ahead, so the scenery beside the
// road (a cliff, a building) leaves the list the frame the car enters the next section while the
// camera, behind the car, still has it on screen: it vanished from one frame to the next, on every
// course and at every DRAW DISTANCE (the next sections' lists do not hold it either). The lists of
// the sections just behind keep it until it is out of view; with the PC's culling (DRAW DISTANCE
// Off .. Far) 404B00 still drops their nodes behind the camera.
std::uint32_t scenery_behind_sections();
#if !OR2_ENHANCEMENTS
inline std::uint32_t scenery_behind_sections(){return 0u;}
inline std::uint32_t draw_distance_nodes(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,const DrawDistanceReader&,std::uint32_t=0,bool=false,std::uint32_t=0){return 0u;}
inline bool restore_palm_trial_shore(std::uint32_t){return false;}
inline bool variant_lead_ins(std::uint32_t){return false;}
inline void variant_lead_in_nodes(std::uint32_t,std::uint32_t,std::uint32_t,const std::function<void(std::uint16_t)>&){}
inline const std::vector<std::uint32_t>& draw_distance_arcade_alternatives(std::uint32_t,
    const std::vector<std::uint32_t>& extended,const std::vector<std::uint32_t>&,const DrawDistanceReader&){return extended;}
inline std::array<std::uint32_t,2> draw_distance_palm_buildings(std::array<std::uint32_t,2> extended,
    std::uint32_t,const DrawDistanceReader&){return extended;}
inline bool draw_distance_excluded(std::uint32_t,std::uint32_t,std::uint32_t,bool){return false;}
#endif
}
