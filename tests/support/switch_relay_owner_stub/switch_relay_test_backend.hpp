#pragma once
// Only the native dependencies are substituted. The test compiles the actual
// Switch relay owner and uses real buffer write counters and index proof cache.
#include "platform/pc_soft_d3d9.hpp"
#include "platform/pc_surface_index_validation_cache.hpp"
#include "switch_native_course.hpp"
#include <map>
#include <vector>
namespace outrun::switch_runtime {
inline thread_local bool g_pc_device_worker=false;
inline std::atomic<bool> g_bloom_fusion_frame{false};   // (switch_d3d9.hpp: the bloom composite in the FXAA pass)
inline std::atomic<std::uint64_t> g_pc_device_worker_ticks{};
class SwitchD3D9Device:public platform::PcSoftD3D9Device {
public:
    SwitchD3D9Device():PcSoftD3D9Device(8,8){}
    std::uint32_t next_handle()const{return handles_.load()+1u;}
    static bool prepare_texture_file(const platform::PcTextureFileRequest&,platform::PcDdsTexture&,std::string&){return false;}
    std::uint32_t create_texture_prepared(const platform::PcDdsTexture&,bool){return 0;}
    std::uint8_t* lock(std::uint32_t h,std::uint32_t off,std::uint32_t size,std::uint32_t flags)override{
        auto* p=PcSoftD3D9Device::lock(h,off,size,flags);if(p){cache.invalidate(h);++locks;}return p;
    }
    void unlock(std::uint32_t h)override{cache.invalidate(h);PcSoftD3D9Device::unlock(h);++unlocks;}
    void release(std::uint32_t h)override{const auto* o=object(h);if(o&&o->kind==1u&&o->refs==1u)cache.invalidate(h);PcSoftD3D9Device::release(h);}
    bool try_draw_surface_batch(const platform::PcSurfaceBatch& b)override{++attempts;return validate(b)&&accept_native;}
    std::uint32_t draw_indexed_primitive(std::uint32_t,std::int32_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t)override{++reference_draws;return 0;}
    bool validate(const platform::PcSurfaceBatch& b){const auto* o=object(b.index_buffer);return o&&o->kind==1u&&cache.validate(b,o->bytes.data(),std::uint32_t(o->bytes.size()),adopt_epoch_,!o->buffer_locked);}
    std::uint32_t writes(std::uint32_t h)const{const auto* o=object(h);return o?o->buffer_locked:0;}
    const std::uint8_t* bytes(std::uint32_t h)const{const auto* o=object(h);return o?o->bytes.data():nullptr;}
    platform::PcSurfaceIndexValidationCache cache;
    // Native course submission (switch_native_course.hpp): recorded, so a test can check what the
    // relay transport copied, referenced and retired.
    using NativeCourseProgram=switch_runtime::NativeCourseProgram;using NativeCourseDraw=switch_runtime::NativeCourseDraw;
    using NativeCourseOwner=switch_runtime::NativeCourseOwner;using NativeCourseConstants=switch_runtime::NativeCourseConstants;
    using NativeCourseInstance=switch_runtime::NativeCourseInstance;using NativeCourseBatch=switch_runtime::NativeCourseBatch;
    using NativeCourseRange=switch_runtime::NativeCourseRange;using NativeCourseDrawInputs=switch_runtime::NativeCourseDrawInputs;
    static constexpr std::uint32_t BackBuffer=0xb0000001u,DepthBuffer=0xb0000002u;
    static constexpr std::uint32_t QueryBase=0xb1000000u,MaxQueries=4096u;static constexpr unsigned QuerySlots=4u;   // (switch_d3d9.hpp)
    bool native_course_register(std::uint32_t slot,std::uint32_t generation,NativeCourseOwner owner){
        if(!accept_native_course)return false;
        for(const auto h:owner.held)add_ref(h);
        owner.generation=generation;owner.live=true;native_course_owners[slot]=std::move(owner);return true;}
    void native_course_execute(const NativeCourseBatch& batch){native_course_batches.push_back(batch);}
    void native_course_retire(std::uint32_t slot){
        const auto it=native_course_owners.find(slot);if(it==native_course_owners.end())return;
        for(const auto h:it->second.held)release(h);
        native_course_owners.erase(it);++native_course_retired;}
    platform::native_course_api::Transport* native_scene_transport(){return nullptr;}   // no direct scene in this stub
    std::map<std::uint32_t,NativeCourseOwner> native_course_owners;
    std::vector<NativeCourseBatch> native_course_batches;
    unsigned native_course_retired{};bool accept_native_course{true};
    unsigned references(std::uint32_t h)const{const auto* o=object(h);return o?o->refs:0u;}
    unsigned locks{},unlocks{},attempts{},reference_draws{};bool accept_native{true};
};
}
