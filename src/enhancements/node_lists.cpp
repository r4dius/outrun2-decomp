#include "enhancements/node_lists.hpp"
#include <array>

namespace outrun::enhancements {
namespace {
struct Ring {
    std::array<std::vector<std::uint16_t>,NodeListRingSize> lists;
    std::array<std::uint32_t,NodeListRingSize> serials{};
    std::uint32_t next=0;
};
Ring& ring(){static Ring r;return r;}
constexpr std::uint32_t SerialSpan=~NodeListBase+1u;     // addresses NodeListBase..FFFFFFFF
}
std::uint32_t node_list_add(const std::uint16_t* nodes,std::size_t count){
    auto& r=ring();
    const std::uint32_t serial=r.next;r.next=(r.next+1u)%SerialSpan;
    const std::size_t slot=serial%NodeListRingSize;
    auto& l=r.lists[slot];
    l.assign(nodes,nodes+count);
    if(l.empty()||l.back()!=0xffffu)l.push_back(0xffffu);
    r.serials[slot]=serial;
    return NodeListBase+serial;
}
const std::vector<std::uint16_t>* node_list_find(std::uint32_t address){
    if(!is_node_list_address(address))return nullptr;
    auto& r=ring();
    const std::uint32_t serial=address-NodeListBase;
    const std::size_t slot=serial%NodeListRingSize;
    if(r.serials[slot]!=serial||r.lists[slot].empty())return nullptr;
    return &r.lists[slot];
}
}
