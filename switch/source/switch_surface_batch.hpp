#pragma once
// GPU storage used only by the opt-in ordered surface batch. The caller owns
// compatibility proofs and keeps the source objects alive through its fence.
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include "platform/pc_surface_batch.hpp"
#ifdef __SWITCH__
#include <deko3d.h>

namespace outrun::switch_runtime {
using SwitchSurfaceRecord=platform::PcSurfaceRecord;
static_assert(sizeof(SwitchSurfaceRecord)==112u);
static_assert(offsetof(SwitchSurfaceRecord,wvp)==0u&&offsetof(SwitchSurfaceRecord,blend)==64u&&
              offsetof(SwitchSurfaceRecord,light_direction)==80u&&offsetof(SwitchSurfaceRecord,frame0)==96u);

class SwitchSurfaceBatch {
public:
    static constexpr unsigned Slots=3u;
    static constexpr std::uint32_t SlotBytes=1u<<20;
    struct Buffer {DkGpuAddr address{};std::uint32_t size{};};
    struct Upload {
        DkGpuAddr indices{},records{};
        std::uint32_t index_count{},record_count{};
    };
    // Lazy: the default game path never calls this and owns no batch blocks.
    bool initialize(DkDevice device,const char* vertex_path,const char* pixel_path,std::string& error,const char* pixel_nd_path=nullptr);
    void shutdown(DkQueue queue);
    // The owner must wait the corresponding frame fence before this reset.
    void begin_frame(unsigned completed_slot);
    // On failure no commands are recorded and no ring space is consumed.
    bool upload(const std::uint32_t* indices,std::uint32_t index_count,
                const SwitchSurfaceRecord* records,std::uint32_t record_count,Upload& result);
    // Records only the custom bindings/draw. Restores primitive restart to off;
    // the owner invalidates its ordinary binding cache after this call.
    void record(DkCmdBuf cmd,const Upload& upload,const std::array<Buffer,4>& frames,
                const std::array<DkResHandle,2>& textures,bool no_discard=false)const;
    bool ready()const{return code_&&ring_;}
    std::uint32_t used()const{return used_;}
    std::uint64_t reserved_bytes()const;
private:
    DkMemBlock code_{},ring_{};
    DkShader vertex_{},pixel_{},pixel_nd_{};
    unsigned slot_{};
    std::uint32_t used_{};
};
}
#endif
