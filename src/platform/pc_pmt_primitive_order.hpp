#pragma once
#include "driving/pc_d3dx.hpp"
#include "driving/pc_x87.hpp"
#include "platform/pc_pmt_records.hpp"
#include <algorithm>
#include <optional>

namespace outrun::platform::pmt_records {

inline constexpr std::size_t SortedPrimitiveCapacity = 129u;
struct PmtSortBytes {const std::uint8_t* data{};std::size_t size{};};

// 405F00 accumulates the vertices in the authored range order. The y and z
// sums and their reciprocal have explicit float stores in the source.
inline std::optional<driving::PcVec3> pmt_sorted_draw_centre(
        PmtSortBytes system, PmtSortBytes video, const PmtObject& object,
        const PmtGroup& group, const PmtDraw& draw){
    using X = driving::X87Render;
    const auto ranges = std::int32_t(draw.unknown[0]);
    if(ranges<=0) return std::nullopt;
    const u32 stride=group.stride;
    const u32 vertices=draw.base_vertex*stride+group.unknown04[1]+object.unknown14;
    const u32 indices=group.unknown04[0]+object.unknown14;
    const auto raw=[&](u32 offset, std::size_t bytes)->const std::uint8_t*{
        if(std::size_t(offset)+bytes<=system.size) return system.data+offset;
        if(offset>=system.size && std::size_t(offset-system.size)+bytes<=video.size)
            return video.data+(offset-system.size);
        return nullptr;
    };
    const auto scalar=[&](u32 offset){
        float value=0.f;
        if(const auto* data=raw(offset,sizeof(value))) std::memcpy(&value,data,sizeof(value));
        return value;
    };
    const auto index=[&](u32 offset){
        std::uint16_t value=0u;
        if(const auto* data=raw(offset,sizeof(value))) std::memcpy(&value,data,sizeof(value));
        return u32(value);
    };
    X sum_x(0.f),sum_y(0.f),sum_z(0.f);
    u32 count=0u;
    const auto add=[&](u32 vertex){
        const u32 address=vertices+vertex*stride;
        sum_x+=X(scalar(address));
        sum_y+=X(scalar(address+4u));
        sum_z+=X(scalar(address+8u));
    };
    for(std::int32_t i=0;i<ranges;++i){
        const auto range=pmt<PmtRange>(system.data,system.size,object.ranges+(draw.range+u32(i))*sizeof(PmtRange));
        u32 offset=indices+range.start*2u;
        switch(range.type){
        case 4u: case 8u: {
            const u32 corners=range.type==4u?3u:4u;
            count+=range.count*corners;
            for(u32 primitive=0;primitive<range.count;++primitive)
                for(u32 corner=0;corner<corners;++corner,offset+=2u) add(index(offset));
            break;
        }
        case 5u: case 9u: {
            const u32 corners=range.type==5u?3u:4u;
            const u32 step=range.type==5u?2u:4u;
            count+=range.count*corners;
            for(u32 primitive=0;primitive<range.count;++primitive,offset+=step){
                const u32 first=index(offset);
                for(u32 corner=0;corner<corners;++corner) add(first+corner);
            }
            break;
        }
        case 6u: {
            add(index(offset));
            ++count;
            if(!range.count) break;
            const u32 first=index(offset+2u);
            count+=range.count*2u;
            for(u32 primitive=0;primitive<range.count;++primitive){
                add(first);
                add(first+1u);
            }
            break;
        }
        default: break;
        }
    }
    if(!count) return std::nullopt;
    const X reciprocal=X(1.f)/X(std::int32_t(count));
    const X rounded(driving::x87_float(reciprocal));
    return driving::PcVec3{driving::x87_float(reciprocal*sum_x),
        driving::x87_float(rounded*X(driving::x87_float(sum_y))),
        driving::x87_float(rounded*X(driving::x87_float(sum_z)))};
}

// 4499E0 also defines the order of equal depths. A stable sort changes that
// order and therefore changes the blend result.
template<class Item> void pmt_sort_draw_depth(Item* items, std::size_t count){
    const auto sort=[&](auto&& self, std::int32_t lo, std::int32_t hi)->void{
        while(lo<hi){
            const float pivot=items[(lo+hi)/2].z;
            std::int32_t i=lo,j=hi;
            for(;;){
                while(pivot>items[i].z) ++i;
                while(items[j].z>pivot) --j;
                if(i>=j) break;
                std::swap(items[i],items[j]);
                ++i;
                --j;
            }
            self(self,lo,i-1);
            lo=j+1;
        }
    };
    if(count>1u) sort(sort,0,std::int32_t(count)-1);
}
}
