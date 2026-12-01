#pragma once
// Port: the whole-pass native renderer's Switch (deko3d) endpoint, the counterpart of Codex's
// render/vulkan/vk_native_pass_backend (same hook set, work/switch-native-pass/PLAN.md).
// Admission (register/retain/prepare) is source-only and runs before a pass is accepted; emission
// (enter/emit/leave) runs on the render thread and only binds prepared records and draws.
#include "platform/pc_native_pass_endpoint.hpp"
#include "render/native_pass_transport.hpp"
#include "switch_native_pass_uniforms.hpp"
#include <cstdio>
#include <memory>

namespace outrun::switch_runtime {
class SwitchD3D9Device;
class SwitchNativePassBackend final {
    struct Impl;
    std::unique_ptr<Impl> impl_;
public:
    struct ResourceScope;
    struct LeaseState;
    struct Lease {
        std::shared_ptr<LeaseState> state;
        Lease()=default;
        Lease(const Lease&)=delete;
        Lease& operator=(const Lease&)=delete;
        Lease(Lease&&)noexcept=default;
        Lease& operator=(Lease&&)noexcept=default;
    };
    struct Stats {
        std::uint64_t registrations{},catalog_registrations{},retirements{},prepared{},refused{},
            raster_hits{},raster_misses{},unknown_resources{},upload_bytes{},uniform_calls{},uniform_skips{},
            source_steps{},draws{},entered{},left{},relay_waits{},buffer_invalidations{},shader_hits{},shader_misses{};
    };
    explicit SwitchNativePassBackend(SwitchD3D9Device&);
    ~SwitchNativePassBackend();
    SwitchNativePassBackend(const SwitchNativePassBackend&)=delete;
    SwitchNativePassBackend& operator=(const SwitchNativePassBackend&)=delete;
    unsigned capabilities()const noexcept;
    std::uint64_t publication_epoch()const noexcept;
    bool install_scheduler(platform::native_pass_api::Scheduler)noexcept;
    void source_buffer_will_change(std::uint32_t)noexcept;
    bool invalidate_source_buffer(std::uint32_t)noexcept; // true: revoked a live registration
    void source_writes_closed()noexcept; // producer only, after final known close
    void resources_changed()noexcept;
    void begin_frame();
    void end_frame()noexcept;
    void detach()noexcept;
    void report(std::FILE*)const noexcept;
    Stats stats()const noexcept;
    platform::native_course_api::Refusal register_owner(std::shared_ptr<const platform::PcNativeCourseBank>,
        const std::vector<platform::native_course_api::SceneTexture>&,
        const std::vector<platform::native_course_api::SceneMaterial>&,
        const std::vector<platform::PcPassProgramDescriptor>&,platform::native_course_api::Registration&,
        std::vector<platform::PcPassProgramRef>&);
    platform::native_course_api::Refusal register_catalog(const std::vector<platform::PcPassProgramDescriptor>&,
        const std::vector<std::vector<std::uint32_t>>&,const std::vector<std::uint32_t>&,platform::native_course_api::Registration&,
        std::vector<platform::PcPassProgramRef>&);
    void retire_owner(platform::native_course_api::Owner);
    platform::native_course_api::Refusal retain_pass(const platform::PcNativePassJournal&,
        const std::vector<std::shared_ptr<const platform::PcNativePassOwnerRecord>>&,
        std::shared_ptr<const ResourceScope>,Lease&,std::shared_ptr<const ResourceScope>&,
        std::shared_ptr<const std::vector<platform::PcPassPublishedProgram>>&);
    platform::native_course_api::Refusal prepare_draw(Lease&,const platform::PcNativePassPreparedDrawView&);
    platform::native_course_api::Refusal seal_pass(Lease&)noexcept;
    void release(Lease&)noexcept;
    void enter(Lease&,const platform::native_pass_api::Begin&);
    void emit(Lease&,const platform::PcNativePassDrawView&);
    void leave(Lease&);
    bool submit(void(*)(void*),void*)noexcept;
    void drain();
};

class SwitchNativePassHolder final {
    SwitchNativePassBackend backend_;
    platform::PcNativePassEndpoint<SwitchNativePassBackend> endpoint_;
public:
    render::NativePassTransport<platform::PcNativePassEndpoint<SwitchNativePassBackend>> transport;
    explicit SwitchNativePassHolder(SwitchD3D9Device& device):backend_(device),endpoint_(backend_),transport(endpoint_){}
    void begin_frame(){backend_.begin_frame();}
    void end_frame()noexcept{backend_.end_frame();}
    void source_buffer_will_change(std::uint32_t handle)noexcept{backend_.source_buffer_will_change(handle);}
    bool invalidate_source_buffer(std::uint32_t handle)noexcept{return backend_.invalidate_source_buffer(handle);}
    void source_writes_closed()noexcept{backend_.source_writes_closed();}
    void resources_changed()noexcept{backend_.resources_changed();}
    void detach()noexcept{transport.detach();}
    void report(std::FILE* output)const noexcept{backend_.report(output);if(output)endpoint_.report_compact(output);}
};
}
