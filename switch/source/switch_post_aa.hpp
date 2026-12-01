#pragma once
#include <deko3d.h>
#include <cstdint>

namespace outrun::switch_runtime {
// Experimental spatial AA resources. Shaders live in the renderer's existing
// code block. Working images/lists exist only while the selected trial needs them.
struct SwitchPostAa {
    DkShader smaa[3]{},cmaa[4]{}; // edge/weights/blend; edge/args/shapes/apply
    DkShader copy{};
    unsigned available{};       // bit 0 SMAA, bit 1 CMAA2
    unsigned mode{},width{},height{};
    DkMemBlock images{},data{};
    DkImage scene{},edges{},weights{},area{},search{},heads{};
    std::uint32_t data_bytes{},image_bytes{},candidate_offset{},location_offset{},item_offset{},control_offset{},indirect_offset{};
    std::uint32_t candidate_bytes{},location_bytes{},item_bytes{};
    bool lookup_upload_pending{};
    bool prepare(DkDevice,DkQueue,unsigned selected,unsigned w,unsigned h);
    void release(DkQueue);
    void record(DkCmdBuf,const DkShader& vertex,const DkImage& source,const DkImage& target,
        const DkImageRect& source_rect,const DkImageRect& target_rect);
};
}
