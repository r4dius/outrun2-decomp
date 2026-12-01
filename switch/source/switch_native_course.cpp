// Port: native course submission, Switch device side (platform/pc_native_submission.hpp).
// The relay's transport (switch_d3d9_relay.cpp) registers prepared bank records here while the
// render thread is idle, and queues committed batches as ordered relay calls. A batch draws
// every instance's prepared draws with this device's own draw path, then restores the logical
// D3D9 state it changed and drops the physical bindings, so nothing outside sees a difference.
#ifdef __SWITCH__
#include "switch_d3d9.hpp"
#include "switch_native_course_replay.hpp"
#include <cstdlib>
#include <cstring>

namespace outrun::switch_runtime {
bool SwitchD3D9Device::native_course_register(std::uint32_t slot,std::uint32_t generation,NativeCourseOwner owner){
    if(slot>=4096u)return false;
    for(const auto h:owner.held)if(!object(h)||!object(h)->kind)return false;
    // The slot exists before any reference is taken: a failed allocation leaves nothing referenced.
    try{if(native_course_owners_.size()<=slot)native_course_owners_.resize(slot+1u);}catch(...){return false;}
    for(const auto h:owner.held)add_ref(h);
    owner.generation=generation;owner.live=true;
    native_course_owners_[slot]=std::move(owner);
    return true;
}

void SwitchD3D9Device::native_course_retire(std::uint32_t slot){
    if(slot>=native_course_owners_.size())return;
    auto& owner=native_course_owners_[slot];
    // Fenced retirement: release() queues the handles; their memory comes back only when the
    // frames that drew them have passed (retire_resources / reap_resources).
    for(const auto h:owner.held)release(h);
    owner=NativeCourseOwner{};
}

platform::native_course_api::Transport* SwitchD3D9Device::native_scene_transport(){
    if(requires_native_renderer())return nullptr;
    if(!scene_transport_)scene_transport_=new render::NativeSceneDeviceTransport<SwitchD3D9Device>(*this);
    return scene_transport_;
}
bool SwitchD3D9Device::native_scene_enabled(){
    static const bool on=[]{const char* v=std::getenv("OR2_NATIVE_SCENE");return v&&*v&&*v!='0';}();return on;}
bool SwitchD3D9Device::native_scene_skip(){
    static const bool on=[]{const char* v=std::getenv("OR2_NATIVE_SCENE_SKIP");return v&&*v&&*v!='0';}();return on;}
// One native scene draw with this device's own draw path. The pixel uniforms are pushed again (their
// skip memo is keyed by setter generations, and the native image writes its words directly).
void SwitchD3D9Device::native_scene_draw(std::int32_t base,std::uint32_t vertices,std::uint32_t start,std::uint32_t count){
    ++pixel_gen_;(void)draw_indexed_primitive(5u,base,0u,vertices,start,count);++native_scene_draws_;
}
bool SwitchD3D9Device::native_scene_check(std::uint32_t vs,std::uint32_t declaration_handle,std::uint32_t index_buffer,
        const std::array<std::uint32_t,4>& vertex_buffers,std::uint32_t frames,std::uint32_t stride,std::int32_t base,
        std::uint32_t,std::uint32_t,std::uint32_t count){
    auto* v=object(vs);auto* decl=object(declaration_handle);auto* ib=object(index_buffer);
    // kind 3: KVs (switch_d3d9.cpp)
    if(!v||v->kind!=3u||!decl||!ib||!count||!stride||base<0||frames<1u||frames>4u)return false;
    for(std::uint32_t f=0;f<frames;++f)if(!object(vertex_buffers[f]))return false;
    for(const auto& e:decl->elements){
        if(e.stream==platform::PcDeclEndStream)break;
        if(e.stream>1u||(e.stream==1u&&frames==1u))return false;   // stream 1 only as the animated pair
    }
    return true;
}
void SwitchD3D9Device::native_course_execute(const NativeCourseBatch& batch){
    if(batch.slot>=native_course_owners_.size())return;
    const auto& owner=native_course_owners_[batch.slot];
    if(!owner.live||owner.generation!=batch.generation||batch.pass>1u)return;
    native_course_draws_+=native_course_replay(*this,owner,batch,[this]{++pixel_gen_;invalidate_bound();});
    ++native_course_batches_;
}
}
#endif
