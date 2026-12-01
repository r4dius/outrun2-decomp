#pragma once
#include "platform/psp_stage_data.hpp"
#include <functional>

namespace outrun::driving {class Bytes;}
namespace outrun::platform {
struct PcFlushContext;struct PcRenderContext;struct PcRenderQueue;
namespace psp {
enum class ReadResult {unhandled,ready,failed};
bool configure(const std::string& data_root,const std::string& user_root,bool gxm,std::string& message);
ReadResult read_asset(const std::string& relative,bool inflated,std::vector<std::uint8_t>& bytes,std::string& error);
struct Frame {
    Matrix view,projection,texture_projection;
    std::array<float,4> ambient{},light_colour{},light_direction{},fog_colour{},fog{};
    std::uint32_t colour_write{15},z_write{1},frame{},layer{};
};
struct Submission {
    std::shared_ptr<const Model> model;
    std::shared_ptr<const Frame> frame;
    Matrix world;
    std::uint32_t object{},node{},mesh{},pass{},flags{};float opacity{1.f};
};
using Sink=std::function<void(std::vector<Submission>)>;
void set_sink(Sink sink);
bool backend_ready();
constexpr std::uint32_t NativeEntry=0x80000000u;
// Uses the existing queues solely for ordering with PC cars/effects. Native entries bypass
// PC PMT parsing, shader/material reconstruction and the generic node walker.
void queue_object(PcRenderContext&,const Model&,std::uint32_t resource,std::uint32_t object,
                  driving::Bytes node_list,int opaque,int mirror,float opacity=1.f);
class FlushBatch {
public:
    explicit FlushBatch(PcFlushContext& c):c_(c){}
    bool add(PcRenderQueue&,const std::array<std::uint32_t,15>& entry,unsigned pass);
    void flush();
private:
    PcFlushContext& c_;std::shared_ptr<Frame> frame_;std::vector<Submission> submissions_;unsigned pass_{~0u};
};
struct Statistics {std::uint64_t batches{},nodes{},ticks{},images{};};
Statistics statistics();
void note_ticks(unsigned ticks);
void note_image();
}
}
