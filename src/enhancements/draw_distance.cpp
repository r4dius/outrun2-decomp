#include "enhancements/draw_distance.hpp"
#include "enhancements/node_lists.hpp"
#include "enhancements/arcade_models.hpp"   // arcade_models_generation: the section lists MODELS swaps
#include "enhancements/tweaks.hpp"
#include "system/dev_hooks.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <vector>
#include <map>
#include <set>

namespace outrun::enhancements {
namespace {
struct Exclusion { std::uint8_t stage,object; std::uint16_t node; };
// OutRun2006Tweaks.lods.ini at 08e5efb (MIT, see the header): [Stage s] object = nodes.
constexpr Exclusion Exclusions[]={
    {0,1,0xd}, {0,1,0xe}, {0,1,0xf}, {3,1,0x1}, {3,1,0xd}, {3,1,0x22}, {4,1,0x8}, {4,6,0x1e},
    {5,1,0x2}, {5,1,0x3}, {10,1,0x1f}, {13,6,0x4}, {18,1,0x1f}, {18,3,0x1}, {18,3,0x3}, {18,3,0x10},
    {18,3,0x11}, {18,3,0x1f}, {18,3,0x21}, {18,3,0x4e}, {18,3,0x50}, {19,1,0x1}, {19,1,0x8},
    {19,1,0x9}, {19,1,0xc}, {19,1,0xd}, {19,1,0xe}, {19,1,0xf}, {19,1,0x10}, {19,1,0x11},
    {19,1,0x12}, {19,1,0x13}, {19,1,0x15}, {19,1,0x16}, {22,3,0xf}, {24,1,0x0}, {24,1,0x2},
    {24,1,0x3}, {24,1,0xe}, {25,1,0x34}, {25,2,0x2b8}, {25,2,0x2b9}, {25,2,0x2bb}, {25,2,0x2bc},
    {25,2,0x2be}, {25,2,0x2d9}, {25,2,0x2db}, {25,3,0x2}, {25,3,0x5}, {25,4,0x24}, {26,1,0x25},
    {26,2,0x1f0}, {26,5,0xbb}, {27,1,0x18}, {27,3,0xb}, {27,4,0x109}, {27,4,0x10a}, {27,4,0x10b},
    {27,4,0x10c}, {27,4,0x10d}, {27,4,0x10e}, {27,4,0x10f}, {27,4,0x110}, {27,4,0x111},
    {27,4,0x112}, {27,4,0x113}, {27,4,0x114}, {27,4,0x117}, {27,4,0x11b}, {27,4,0x129},
    {27,4,0x130}, {27,4,0x131}, {27,4,0x132}, {27,4,0x133}, {27,4,0x134}, {27,4,0x136},
    {27,4,0x137}, {27,4,0x138}, {27,4,0x139}, {27,4,0x13a}, {27,4,0x13b}, {27,4,0x1a8}, {28,5,0x0}, {29,1,0x3c}, {30,2,0x3c},
    {31,1,0x7}, {31,1,0xc}, {33,1,0x0}, {33,2,0xd}, {33,3,0x63}, {33,3,0x66}, {34,1,0x7},
    {34,1,0x9}, {36,1,0x8}, {43,1,0x14}, {43,7,0x2}, {43,7,0x13}, {43,7,0x14}, {43,7,0x15},
    {43,7,0xe}, {43,7,0xf}, {45,1,0x27}, {52,1,0x5e}, {53,1,0x1}, {53,1,0x18}, {53,1,0x19},
    {53,1,0x1a}, {53,1,0x1d}, {53,1,0x1f}, {53,1,0x29}, {53,1,0x44}, {53,1,0x47}, {53,3,0x5},
    {53,3,0x6}, {53,3,0x70}, {53,3,0x12e}, {53,3,0x12f}, {53,3,0x137}, {53,3,0x142}, {53,3,0x147},
    {53,3,0x156}, {53,3,0x157}, {53,3,0x161}, {53,4,0x42}, {53,4,0x47}, {53,4,0x48}, {53,4,0x4a},
    {53,4,0x4c}, {53,4,0x52}, {53,4,0x55}, {53,4,0x57}, {53,4,0x59}, {53,4,0x5a}, {53,4,0x5b},
    {53,4,0x5c}, {53,4,0x5d}, {53,4,0x62}, {53,4,0x64}, {53,4,0x65}, {53,4,0x66}, {53,4,0x68},
    {53,4,0x6b}, {53,4,0x6c}, {53,4,0x93}, {53,4,0xc5}, {53,4,0xc7}, {53,5,0x3}, {53,5,0x5},
    {53,5,0x6}, {53,5,0x7}, {53,5,0x8}, {53,7,0xf}, {53,7,0x12}, {53,8,0x0}, {53,8,0x1}, {54,1,0x9},
    {54,1,0xc}, {55,1,0x33}, {55,2,0x4f}, {55,2,0x50}, {55,2,0x55}, {55,2,0xd1}, {55,2,0xd2},
    {55,2,0xd7}, {55,2,0x2a3}, {55,2,0x30e}, {55,2,0x313}, {55,2,0x315}, {55,2,0x316}, {55,2,0x317},
    {55,2,0x318}, {55,2,0x31a}, {55,2,0x31b}, {55,2,0x32f}, {56,5,0x5a}, {56,5,0x5b}, {56,5,0x5c},
    {56,5,0x5d}, {56,5,0x5e}, {56,5,0x5f}, {56,5,0x60}, {56,5,0x61}, {56,5,0x62}, {56,5,0x63},
    {56,5,0x64}, {56,5,0x65}, {56,5,0x87}, {56,5,0x88}, {56,5,0x89}, {56,5,0x98}, {56,5,0xa3},
    {56,5,0xba}, {56,5,0xfb}, {56,5,0x104}, {56,5,0x105}, {56,5,0x106}, {56,5,0x107}, {56,5,0x108},
    {56,5,0x109}, {56,5,0x10a}, {56,5,0x10b}, {56,5,0x10c}, {56,5,0x10d}, {56,5,0x112},
    {56,5,0x134}, {56,5,0x13b}, {57,1,0x19}, {57,1,0x23}, {58,1,0x1}, {58,1,0x4}, {58,1,0xc},
    {58,2,0x78}, {58,2,0x81}, {58,2,0x83}, {58,2,0x99}, {58,2,0xb0}, {58,2,0xb1}, {58,5,0x0},
    {60,1,0x5}, {60,1,0x6}, {65,1,0x27},
};
constexpr std::uint32_t GrandCanyon=20;
const auto& exclusion_keys(bool arcade=false){
    // Build once, with no allocation. Most objects have zero or one exclusion;
    // each node must not scan every stage's list on every displayed frame.
    static const auto keys=[]{
        std::array<std::uint32_t,sizeof(Exclusions)/sizeof(Exclusions[0])> values{};
        for(std::size_t i=0;i<values.size();++i){const auto& e=Exclusions[i];values[i]=(std::uint32_t(e.stage)<<24)|(std::uint32_t(e.object)<<16)|e.node;}
        std::sort(values.begin(),values.end());return values;
    }();
    struct Remap {std::uint16_t stage,object,pc,arcade;};
    static constexpr Remap remaps[]={
#include "enhancements/arcade_lod_nodes.inc"
    };
    static const std::vector<std::uint32_t> pc_keys(keys.begin(),keys.end());
    static const auto arcade_keys=[]{
        std::vector<std::uint32_t> out;
        for(auto key:keys){
            const auto original=key;
            for(const auto& r:remaps)if(original==((std::uint32_t(r.stage)<<24)|(std::uint32_t(r.object)<<16)|r.pc)){
                key=(original&0xffff0000u)|r.arcade;break;
            }
            out.push_back(key);
        }
        for(const auto& r:remaps)if(r.pc==0xffffu)out.push_back((std::uint32_t(r.stage)<<24)|(std::uint32_t(r.object)<<16)|r.arcade);
        std::sort(out.begin(),out.end());out.erase(std::unique(out.begin(),out.end()),out.end());return out;
    }();
    return arcade?arcade_keys:pc_keys;
}
}
std::uint32_t scenery_behind_sections(){
    if(!tweak_on(Tweak::SceneryBehindFix))return 0u;
    // 8: a C2C race at DRAW DISTANCE Normal draws the same images with 8, 16 or 32 sections behind
    // (Windows D3D11 replay, 2026-11-05); 4 still lost a few frames of scenery.
    constexpr std::uint32_t Sections=8u;
    if constexpr(!platform::ReleaseBuild){   // A/B: OR2_SCENERY_BEHIND=N sections (development builds)
        static const std::uint32_t n=[Sections]{const char* e=std::getenv("OR2_SCENERY_BEHIND");return e?std::uint32_t(std::strtoul(e,nullptr,10)):Sections;}();
        return std::min(n,64u);
    }
    return Sections;
}
bool draw_distance_excluded(std::uint32_t stage,std::uint32_t object,std::uint32_t node,bool arcade){
    if(stage>0xffu||object>0xffu||node>0xffffu)return false;
    const auto& keys=exclusion_keys(arcade);
    return std::binary_search(keys.begin(),keys.end(),(stage<<24)|(object<<16)|node);
}
const std::vector<std::uint32_t>& draw_distance_arcade_alternatives(std::uint32_t stage,
    const std::vector<std::uint32_t>& extended,const std::vector<std::uint32_t>& authored,
    const DrawDistanceReader& reader){
    struct Pair {std::uint16_t stage,first_object,first_node,second_object,second_node;};
    static constexpr Pair pairs[]{
#include "enhancements/arcade_visibility_pairs.inc"
    };
    static const bool reference=platform::DevSwitches&&std::getenv("OR2_ARCADE_ALTERNATIVES_REFERENCE")!=nullptr;
    if(reference)return extended;
    if(!reader.arcade_models||extended.size()!=authored.size())return extended;
    const auto first=std::lower_bound(std::begin(pairs),std::end(pairs),stage,
        [](const Pair& p,std::uint32_t s){return p.stage<s;});
    const auto last=std::upper_bound(first,std::end(pairs),stage,
        [](std::uint32_t s,const Pair& p){return s<p.stage;});
    if(first==last)return extended;
    struct Cache {std::uint32_t stage{};std::uint64_t revision{};
        std::vector<std::uint32_t> input,authored,output;};
    static Cache cache;
    if(reader.section_list_revision&&cache.stage==stage&&cache.revision==reader.section_list_revision&&
       cache.input==extended&&cache.authored==authored&&
       std::all_of(cache.output.begin(),cache.output.end(),[](auto address){return node_list_find(address)!=nullptr;}))return cache.output;

    std::vector<std::vector<std::uint16_t>> selected;
    for(const auto address:extended){
        const auto* nodes=node_list_find(address);if(!nodes)return extended;
        selected.push_back(*nodes);
    }
    auto present=[&](std::uint32_t object,std::uint16_t node){
        return object<selected.size()&&std::find(selected[object].begin(),selected[object].end(),node)!=selected[object].end();};
    auto current=[&](std::uint32_t object,std::uint16_t node){
        if(object>=authored.size())return false;
        for(auto address=authored[object];;address+=2u){
            const auto n=reader.u16(address);if(n==0xffffu)return false;if(n==node)return true;
        }
    };
    // A current-section node always wins over a neighboring section's copy.
    // Otherwise keep a stable representation; never extend both members of
    // an authored alternative pair into the same picture.
    std::map<std::uint32_t,std::vector<std::uint32_t>> conflicts;
    std::set<std::uint32_t> kept;
    for(auto p=first;p!=last;++p){
        if(!present(p->first_object,p->first_node)||!present(p->second_object,p->second_node))continue;
        const auto a=(std::uint32_t(p->first_object)<<16)|p->first_node;
        const auto b=(std::uint32_t(p->second_object)<<16)|p->second_node;
        conflicts[a].push_back(b);conflicts[b].push_back(a);
        if(current(p->first_object,p->first_node))kept.insert(a);
        if(current(p->second_object,p->second_node))kept.insert(b);
    }
    std::set<std::uint32_t> removed;
    for(const auto& [node,others]:conflicts){
        if(kept.count(node))continue;
        if(std::any_of(others.begin(),others.end(),[&](auto other){return kept.count(other)!=0;}))removed.insert(node);
        else kept.insert(node);
    }
    auto result=extended;
    for(std::size_t object=0;object<selected.size();++object){
        auto& nodes=selected[object];
        const auto end=std::remove_if(nodes.begin(),nodes.end(),[&](auto n){return removed.count((std::uint32_t(object)<<16)|n)!=0;});
        if(end==nodes.end())continue;
        nodes.erase(end,nodes.end());result[object]=node_list_add(nodes.data(),nodes.size());
    }
    cache={stage,reader.section_list_revision,extended,authored,std::move(result)};return cache.output;
}
std::array<std::uint32_t,2> draw_distance_palm_buildings(std::array<std::uint32_t,2> extended,
    std::uint32_t authored_proxies,const DrawDistanceReader& reader){
    // In the cabinet's forward Palm bank, object 3's 32 atlas facades have
    // these matching detailed nodes in object 2. Their original section
    // lists never select both. With extended visibility, use the detailed node wherever either
    // version is visible so the facade cannot change with the car's section.
    // The unextended profile retains the cabinet's authored proxy schedule.
    constexpr std::array<std::uint16_t,32> detail_for_proxy{
        126,127,124,121,118,120,123,122,125,171,157,163,170,156,114,119,
        115,116,117,111,112,113,164,172,160,158,159,165,173,135,136,152};
    struct Cached {
        std::array<std::uint32_t,2> inputs{},outputs{};
        std::uint32_t authored{};
        std::uint64_t revision{};
        bool full_detail{};
    };
    static Cached cached;
    static const bool reference=platform::DevSwitches&&std::getenv("OR2_ARCADE_ALTERNATIVES_REFERENCE")!=nullptr;
    const bool full_detail=reference?tweak_draw_distance()==1024u:tweak_draw_distance()!=0u;
    if(reader.section_list_revision&&cached.revision==reader.section_list_revision&&
       cached.inputs==extended&&cached.authored==authored_proxies&&cached.full_detail==full_detail&&
       node_list_find(cached.outputs[0])&&node_list_find(cached.outputs[1]))return cached.outputs;

    const auto* detail=node_list_find(extended[0]);
    const auto* proxies=node_list_find(extended[1]);
    if(!detail||!proxies)return extended;
    std::array<bool,detail_for_proxy.size()> authored{};
    if(!full_detail){
        for(auto address=authored_proxies;;address+=2u){
            const auto node=reader.u16(address);
            if(node==0xffffu)break;
            if(node<authored.size())authored[node]=true;
        }
    }
    // Copy both inputs before adding to the ring, which can reuse either slot.
    auto selected_detail=*detail;
    auto selected_proxies=*proxies;
    for(std::size_t proxy=0;proxy<detail_for_proxy.size();++proxy){
        const auto distant=std::find(selected_proxies.begin(),selected_proxies.end(),std::uint16_t(proxy));
        if(distant==selected_proxies.end())continue;
        const auto detailed=std::find(selected_detail.begin(),selected_detail.end(),detail_for_proxy[proxy]);
        if(full_detail){
            if(detailed==selected_detail.end())selected_detail.insert(selected_detail.end()-1,detail_for_proxy[proxy]);
            selected_proxies.erase(distant);
        }else if(detailed!=selected_detail.end()){
            if(authored[proxy])selected_detail.erase(detailed);
            else selected_proxies.erase(distant);
        }
    }
    cached={extended,{
        node_list_add(selected_detail.data(),selected_detail.size()),
        node_list_add(selected_proxies.data(),selected_proxies.size())},authored_proxies,reader.section_list_revision,full_detail};
    return cached.outputs;
}
bool restore_palm_trial_shore(std::uint32_t section){
    // The forward PALM terrain lists both sides of the far shore at 288-423.
    // PALM_T drops the matching nodes after 249, before the road loops back
    // across the bay. The end of this window is after the shore leaves view.
    return section>=288u&&section<=423u&&tweak_on(Tweak::CourseGeometryFixes);
}
namespace {
struct LeadIn {std::uint16_t resource,object,node,first,last;};
constexpr LeadIn LeadIns[]{
#include "enhancements/variant_visibility.inc"
};
// Expand the authored intervals into ordered, immutable section rows at compile time.
constexpr auto lead_in_bounds(){
    struct Bounds {
        std::size_t resources{},objects{},nodes{};
    } result;
    for(const auto& entry:LeadIns){
        result.resources=std::max(result.resources,std::size_t(entry.resource)+1u);
        result.objects=std::max(result.objects,std::size_t(entry.object)+1u);
        result.nodes+=entry.last-entry.first+1u;
    }
    return result;
}
constexpr auto LeadInBounds=lead_in_bounds();

constexpr auto lead_in_layout(){
    struct Group {std::uint32_t first{},sections{};};
    struct Layout {
        Group groups[LeadInBounds.resources][LeadInBounds.objects]{};
        bool resources[LeadInBounds.resources]{};
        std::size_t rows{};
    } result;
    for(const auto& entry:LeadIns){
        auto& group=result.groups[entry.resource][entry.object];
        group.sections=std::max(group.sections,std::uint32_t(entry.last)+1u);
        result.resources[entry.resource]=true;
    }
    for(auto& resource:result.groups)
        for(auto& group:resource){
            group.first=std::uint32_t(result.rows);
            result.rows+=group.sections;
        }
    return result;
}
constexpr auto LeadInLayout=lead_in_layout();

constexpr auto lead_in_table(){
    struct Table {
        std::uint32_t offsets[LeadInLayout.rows+1u]{};
        std::uint16_t nodes[LeadInBounds.nodes]{};
    } result;
    for(const auto& entry:LeadIns){
        const auto first=LeadInLayout.groups[entry.resource][entry.object].first;
        for(std::uint32_t section=entry.first;section<=entry.last;++section)
            ++result.offsets[first+section+1u];
    }
    std::uint32_t next[LeadInLayout.rows]{};
    for(std::size_t row=0;row<LeadInLayout.rows;++row){
        next[row]=result.offsets[row];
        result.offsets[row+1u]+=result.offsets[row];
    }
    for(const auto& entry:LeadIns){
        const auto first=LeadInLayout.groups[entry.resource][entry.object].first;
        for(std::uint32_t section=entry.first;section<=entry.last;++section)
            result.nodes[next[first+section]++]=entry.node;
    }
    return result;
}
constexpr auto LeadInTable=lead_in_table();

#if OR2_GAMEPLAY_DIAGNOSTICS
const std::vector<std::vector<std::uint16_t>>* lead_in_rows(std::uint32_t resource,std::uint32_t object){
    static const auto rows=[resource]{
        const auto start=std::chrono::steady_clock::now();
        std::map<std::uint32_t,std::vector<std::vector<std::uint16_t>>> out;
        for(const auto& e:LeadIns){
            auto& sections=out[(std::uint32_t(e.resource)<<16)|e.object];
            if(sections.size()<=e.last)sections.resize(std::size_t(e.last)+1u);
            for(std::uint32_t s=e.first;s<=e.last;++s)sections[s].push_back(e.node);
        }
        std::fprintf(stderr,"[variant lead-ins] legacy table resource=%u init=%.3f ms\n",resource,
            std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
        return out;}();
    if(resource>0xffffu||object>0xffffu)return nullptr;
    const auto it=rows.find((resource<<16)|object);
    return it==rows.end()?nullptr:&it->second;
}
#endif
}
bool variant_lead_ins(std::uint32_t resource){
    if(resource>0xffffu||!tweak_on(Tweak::CourseGeometryFixes))return false;
    if(resource==0xfu&&rendering_arcade_models())return false;   // PALM: the arcade bank and its own lists
#if OR2_GAMEPLAY_DIAGNOSTICS
    if(OR2_ENV_ON("OR2_VARIANT_VISIBILITY_REFERENCE"))
        return std::any_of(std::begin(LeadIns),std::end(LeadIns),[&](const LeadIn& e){return e.resource==resource;});
#endif
    return resource<LeadInBounds.resources&&LeadInLayout.resources[resource];
}
void variant_lead_in_nodes(std::uint32_t resource,std::uint32_t object,std::uint32_t section,const std::function<void(std::uint16_t)>& add){
#if OR2_GAMEPLAY_DIAGNOSTICS
    if(OR2_ENV_ON("OR2_VARIANT_VISIBILITY_REFERENCE")){
        const auto* rows=lead_in_rows(resource,object);
        if(rows&&section<rows->size())for(const auto node:(*rows)[section])add(node);
        return;
    }
#endif
    if(resource>=LeadInBounds.resources||object>=LeadInBounds.objects)return;
    const auto& group=LeadInLayout.groups[resource][object];
    if(section>=group.sections)return;
    const auto row=group.first+section;
    for(auto i=LeadInTable.offsets[row];i<LeadInTable.offsets[row+1u];++i)add(LeadInTable.nodes[i]);
}
std::uint32_t draw_distance_nodes(std::uint32_t behind,std::uint32_t stage,std::uint32_t object,std::uint32_t part,std::uint32_t section,
    std::uint32_t section_count,const DrawDistanceReader& r,std::uint32_t authored_prefix,bool palm_trial_shore,std::uint32_t variant_resource){
    // The Cloudy Highland and Lost City cloud banks follow their authored
    // section schedules. Extending them reveals cards through hills or
    // over the starting sky, independently of the visible terrain range.
    if((stage==5u&&object==2u)||(stage==23u&&object==10u))return part+r.u32(part+section*4u);
    std::uint32_t far=tweak_draw_distance();
    if(stage==GrandCanyon&&section<30u)far=std::min(far,80u);
    // A new race can reuse every virtual address from the previous one.
    // The loader's revision identifies the bytes in those windows and lets
    // a section reuse its union across frames while the source remains live.
    struct Cached {
        std::uint32_t behind,stage,object,part,section,count,far,generation,address,authored_prefix;
        float span{};
        std::vector<std::uint16_t> nodes;
        bool arcade{};
        bool palm_trial_shore{};
        std::uint32_t variant_resource{};
        std::uint64_t revision{};
        // Max revisits hundreds of immutable lists as the car advances. Decode
        // each list once per loaded source instead of remapping every node.
        std::vector<std::vector<std::uint16_t>> decoded;
        std::vector<bool> decoded_ready;
        std::uint64_t decoded_revision{};
        unsigned decoded_generation{};
    };
    static std::vector<Cached> cache;
    const unsigned generation=arcade_models_generation();
    Cached* slot=nullptr;
    for(auto& c:cache)if(c.behind==behind&&c.stage==stage&&c.object==object&&c.part==part&&c.count==section_count&&
        c.arcade==r.arcade_models&&c.authored_prefix==authored_prefix&&c.palm_trial_shore==palm_trial_shore&&
        c.variant_resource==variant_resource){slot=&c;break;}
    static const bool uncached=std::getenv("OR2_DRAW_DISTANCE_UNCACHED")!=nullptr;   // A/B: made every frame
    const float span=g_draw_distance_span.load(std::memory_order_relaxed);
    if(slot&&!uncached&&r.section_list_revision&&slot->revision==r.section_list_revision&&
       slot->section==section&&slot->far==far&&slot->generation==generation&&slot->span==span){
        if(const auto* kept=node_list_find(slot->address);kept&&kept->size()>=slot->nodes.size())return slot->address;
        return slot->address=node_list_add(slot->nodes.data(),slot->nodes.size());   // the ring replaced it: stored again
    }
    if(!slot){if(cache.size()>=256u)cache.clear();cache.push_back({behind,stage,object,part,section,section_count,far,generation,0u,authored_prefix,span,{},r.arcade_models,palm_trial_shore,variant_resource});slot=&cache.back();}
    const bool keep_decoded=far>=512u&&r.section_list_revision&&section_count<=4096u;
    if(keep_decoded&&(slot->decoded_revision!=r.section_list_revision||slot->decoded_generation!=generation)){
        slot->decoded.clear();slot->decoded.resize(section_count);
        slot->decoded_ready.assign(section_count,false);
        slot->decoded_revision=r.section_list_revision;slot->decoded_generation=generation;
    }
    const auto& keys=exclusion_keys(r.arcade_models);
    const auto prefix=(stage<<24)|(object<<16);
    const bool valid=stage<=0xffu&&object<=0xffu;
    const auto first=valid?std::lower_bound(keys.begin(),keys.end(),prefix):keys.end();
    const auto last=valid?std::upper_bound(first,keys.end(),prefix|0xffffu):keys.end();
    static std::vector<std::uint8_t> seen;static std::vector<std::uint16_t> out;
    std::fill(seen.begin(),seen.end(),std::uint8_t(0));out.clear();
    // Visibility span: per node, the offset ahead it first appears at and the sections holding it.
    static std::vector<std::uint16_t> first_ahead,hits;
    if(span>0.0f){first_ahead.assign(seen.size(),0);hits.assign(seen.size(),0);}
    // The current section first (its nodes are never excluded), then `behind` sections behind the car
    // (OutRun2006Tweaks' DrawDistanceBehind), then the ones ahead. A node an exclusion
    // drops from another section must not be marked seen before the current section keeps it.
    std::vector<std::int64_t> order{0};
    for(std::uint32_t b=1;b<=behind;++b)order.push_back(-std::int64_t(b));
    for(std::uint32_t a=1;a<=far;++a)order.push_back(std::int64_t(a));
    for(const std::int64_t o:order){
        if(std::int64_t(section)+o<0)continue;
        const std::uint32_t off=o<0?1u:std::uint32_t(o);              // a section behind is never the current one
        const std::uint32_t s=std::uint32_t(std::int64_t(section)+o);
        if(o>0&&s+1u>=section_count)break;                           // the stage's last section
        const bool cached_row=keep_decoded&&s<slot->decoded.size();
        auto consume=[&](std::uint16_t node){
            if(off!=0u&&node<authored_prefix)return;
            if(node>=seen.size())seen.resize(std::size_t(node)+1u,0);
            if(span>0.0f&&node>=hits.size()){first_ahead.resize(seen.size(),0);hits.resize(seen.size(),0);}
            if(seen[node]){if(span>0.0f&&o>0&&first_ahead[node]&&hits[node]<0xffffu)++hits[node];return;}
            seen[node]=1;
            if(span>0.0f&&o>0){first_ahead[node]=std::uint16_t(o);hits[node]=1;}
            if(off==0u||!std::binary_search(first,last,prefix|node))out.push_back(node);
        };
        // A PC-only Palm Beach variant's lead-ins (variant_lead_ins) belong to the section's own list.
        if(variant_resource)variant_lead_in_nodes(variant_resource,object,s,consume);
        if(cached_row&&slot->decoded_ready[s]){
            for(const auto node:slot->decoded[s])consume(node);
            continue;
        }
        if(cached_row)slot->decoded[s].clear();
        const std::uint8_t* run=nullptr;std::size_t left=0;   // the readable piece at `a` (span)
        for(std::uint32_t a=part+r.u32(part+s*4u);;a+=2u){
            if(left<2u&&r.span){left=0;run=r.span(a,left);if(!run)left=0;}
            std::uint16_t node;
            if(left>=2u){std::memcpy(&node,run,2);run+=2;left-=2u;}else node=r.u16(a);
            if(node==0xffffu)break;
            if(cached_row)slot->decoded[s].push_back(node);
            consume(node);
        }
        if(cached_row)slot->decoded_ready[s]=true;
    }
    if(span>0.0f)out.erase(std::remove_if(out.begin(),out.end(),[&](std::uint16_t node){
        return node<first_ahead.size()&&first_ahead[node]&&float(hits[node])*span<float(first_ahead[node]);}),out.end());
    if(palm_trial_shore){
        constexpr std::uint16_t shore[]{0,24,25};
        for(const auto node:shore)
            if(node>=seen.size()||!seen[node])out.push_back(node);
    }
    slot->section=section;slot->far=far;slot->generation=generation;slot->span=span;
    slot->revision=r.section_list_revision;slot->nodes=out;
    return slot->address=node_list_add(out.data(),out.size());
}
}
