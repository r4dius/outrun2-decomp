#pragma once
// Port enhancement stable_draw_sort (tweaks.hpp): the blended draws 405830 flushes, ordered by
// their key (node centre depth minus node radius, computed by the hook in pc_scene_renderer)
// ascending as 4499E0 does, equal keys in queue order, NaN keys last.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace outrun::enhancements {
// The caller can retain the key array between flushes. Keep the library's
// adaptive stable sort: a custom allocation-free merge was slower in dense scenes.
inline void stable_draw_order_reuse(std::vector<std::uint32_t>& order,std::vector<float>& keys){
    for(auto& k:keys)if(std::isnan(k))k=INFINITY;
    std::stable_sort(order.begin(),order.end(),[&](std::uint32_t a,std::uint32_t b){return keys[a]<keys[b];});
}
inline void stable_draw_order(std::vector<std::uint32_t>& order,std::vector<float> keys){
    stable_draw_order_reuse(order,keys);
}
}
