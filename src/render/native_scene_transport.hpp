#pragma once
// Port: the device side of the direct native scene API (platform/pc_native_submission.hpp scene_*),
// shared by the Vulkan device (PC, PS5) and the Switch device. It runs where the device draws (the
// render thread behind a relay: render/native_scene_relay.hpp). Per draw, the qualified common
// evaluator (platform/pc_native_scene_draw.hpp) gives the native values; accepted instances never
// enter the compatibility D3D9 entry points and never change the compatibility logical state: the
// device's logical arrays are swapped with the backend-owned native image for one batch and swapped
// back after it. The capture-era course API (register_owner / reserve / commit) is refused here.
//
// A commit that returns true owns the complete result: every condition that could stop a draw is
// checked at registration (immutable geometry and programs, native_scene_check) or before the first
// draw (native_scene_ready, owners, overrides). A failure after the first draw is fatal.
//
// Device hooks (members this transport is a friend of):
//   bool native_scene_enabled()const          capability gate (a test switch until qualification)
//   bool native_scene_live(std::uint32_t)     the handle names a live device object
//   bool native_scene_check(vs, declaration, indices, vertex buffers, frames, stride, base, vertices, start, count)
//                                             registration: this draw takes the device's native draw path
//   bool native_scene_ready()                 commit: the current targets allow native draws
//   void add_ref / release(std::uint32_t)     reference counting (release retires through fences)
//   std::uint32_t colour_target_, depth_target_
//   void native_scene_swapped()               after each swap (physical binding caches dropped)
//   void native_scene_draw(base, vertices, start, count)   one strip draw with the current arrays
//   bool native_scene_skip()const             negative-control test switch (draws omitted)
// pc_native_scene_draw.hpp relies on these being included first (its host fixture includes them).
#include "platform/pc_render_state.hpp"
#include "platform/pc_vertex_shader_setup.hpp"
#include "platform/pc_native_scene_draw.hpp"
#include "platform/pc_d3d9_state.hpp"
#include "system/port_fault.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

namespace outrun::render {
// Diagnostics of a device transport, reached by the relays after a drain (render thread idle).
// Live device transports register here (no RTTI on the consoles); a relay prints them after a drain.
struct NativeSceneDeviceReport {
    virtual void native_scene_report(std::FILE*)=0;
protected:
    ~NativeSceneDeviceReport()=default;
};
inline std::vector<NativeSceneDeviceReport*>& native_scene_device_reports(){static std::vector<NativeSceneDeviceReport*> live;return live;}
inline void native_scene_report_devices(std::FILE* out){for(auto* r:native_scene_device_reports())r->native_scene_report(out);}
template<class Device>
class NativeSceneDeviceTransport final:public platform::native_course_api::Transport,public NativeSceneDeviceReport {
    using Refusal=platform::native_course_api::Refusal;
    // Optional hook: unchanged devices keep the default null discovery.
    template<class T>static auto pass_transport(T& device,int)noexcept
        ->decltype(device.native_scene_pass_transport()) {return device.native_scene_pass_transport();}
    template<class T>static platform::native_pass_api::PassTransport* pass_transport(T&,long)noexcept{return nullptr;}
    template<class T>static auto pass_report(T& device,std::FILE* out,int)
        ->decltype(device.native_scene_pass_report(out),void()) {device.native_scene_pass_report(out);}
    template<class T>static void pass_report(T&,std::FILE*,long){}
public:
    explicit NativeSceneDeviceTransport(Device& device):device_(&device){native_scene_device_reports().push_back(this);}
    // The device is going away: publications may still retire through this transport later, so the
    // object outlives the device (the device leaves it allocated) and refuses everything.
    // The device's thread has stopped (destruction, after the relay drained): its prepared inverse cache goes too.
    void detach()noexcept{
        device_=nullptr;pending_=false;image_valid_=false;platform::pc_scene_draw_release(native_);
        auto& live=native_scene_device_reports();live.erase(std::remove(live.begin(),live.end(),static_cast<NativeSceneDeviceReport*>(this)),live.end());
    }
    void native_scene_report(std::FILE* out)override{
        if(device_)pass_report(*device_,out,0);
        platform::pc_scene_draw_inverse_report(out,native_);
        std::fprintf(out,"[native scene device] registrations=%llu refused_meshes=%llu reservations=%llu refused_reservations=%llu commits=%llu refused_commits=%llu instances=%llu draws=%llu\n",
            (unsigned long long)stats_.registrations,(unsigned long long)stats_.refused_meshes,(unsigned long long)stats_.reservations,
            (unsigned long long)stats_.refused_reservations,(unsigned long long)stats_.commits,(unsigned long long)stats_.refused_commits,
            (unsigned long long)stats_.instances,(unsigned long long)stats_.draws);
    }
    struct Stats {std::uint64_t registrations{},refused_registrations{},refused_meshes{},retirements{},reservations{},refused_reservations{},
        commits{},refused_commits{},instances{},draws{};};
    const Stats& stats()const noexcept{return stats_;}

    platform::native_pass_api::PassTransport* native_pass_transport()noexcept override{
        return device_?pass_transport(*device_,0):nullptr;
    }
    std::uint32_t capabilities()const noexcept override{return 0u;}
    Refusal register_owner(std::shared_ptr<const platform::PcNativeCourseBank>,
        const std::vector<platform::native_course_api::MaterialProgram>&,platform::native_course_api::Registration&)override{return Refusal::UnsupportedProgram;}
    Refusal reserve(platform::native_course_api::Owner,const platform::native_course_api::Context&,
        std::uint32_t,platform::native_course_api::Ticket&)noexcept override{return Refusal::UnsupportedPass;}
    bool commit(platform::native_course_api::Ticket,const platform::native_course_api::Instance*,std::uint32_t)noexcept override{return false;}
    void cancel(platform::native_course_api::Ticket)noexcept override{}
    void retire(platform::native_course_api::Owner)override{}

    std::uint32_t scene_capabilities()const noexcept override{
        namespace nca=platform::native_course_api;
        return device_&&device_->native_scene_enabled()?(nca::SceneOpaque|nca::SceneAlpha|nca::SceneAnimated|nca::SceneTextureOverrides):0u;
    }
    Refusal register_scene_owner(std::shared_ptr<const platform::PcNativeCourseBank> bank,
            const std::vector<platform::native_course_api::SceneTexture>& textures,
            const std::vector<platform::native_course_api::SceneMaterial>& materials,
            platform::native_course_api::Registration& registration)override{
        if(!device_||!bank){++stats_.refused_registrations;return Refusal::UnsupportedResources;}
        auto record=std::make_unique<Record>();record->source=bank;record->textures=textures;record->materials=materials;
        try{record->programs.reset(*bank,record->textures,record->materials);}
        catch(const std::exception&){++stats_.refused_registrations;return Refusal::UnsupportedProgram;}
        const auto& objects=bank->objects;const auto& material_of=record->programs.material_of;
        auto live=[&](std::uint32_t h){return h&&device_->native_scene_live(h);};
        registration.mesh_status.assign(objects.size(),{});
        for(std::size_t o=0;o<objects.size();++o){
            const auto& object=objects[o];
            registration.mesh_status[o].assign(object.meshes.size(),{Refusal::UnsupportedProgram,Refusal::UnsupportedProgram});
            for(std::size_t mesh=0;mesh<object.meshes.size();++mesh)for(unsigned pass=0;pass<2u;++pass){
                const auto& source=object.meshes[mesh];
                if(!source.valid||source.draws[pass].empty()||pass!=record->programs.pass)continue;
                auto status=Refusal::None;
                for(const auto& p:source.primitives)if(p.frames<1u||p.frames>4u){status=Refusal::UnsupportedResources;break;}
                for(const auto& d:source.draws[pass]){
                    if(status!=Refusal::None)break;
                    bool buffers=d.frames>=1u&&d.frames<=4u&&d.stride&&live(d.index_buffer)&&d.geometry.range.count;
                    for(std::uint32_t f=0;buffers&&f<d.frames;++f)buffers=live(d.vertex_buffers[f]);
                    if(!buffers){status=Refusal::UnsupportedResources;break;}
                    const auto index=d.material<material_of[o].size()?material_of[o][d.material]:platform::PcSceneNone;
                    if(index==platform::PcSceneNone){status=Refusal::UnsupportedProgram;break;}
                    const auto& m=materials[index];
                    if(!live(m.source_vertex_shader)||!live(m.source_declaration)||!live(m.source_pixel_shader)){status=Refusal::UnsupportedProgram;break;}
                    // The device's native draw path, checked once for this immutable geometry and program.
                    if(!device_->native_scene_check(m.source_vertex_shader,m.source_declaration,d.index_buffer,d.vertex_buffers,d.frames,d.stride,
                        std::int32_t(d.geometry.draw.base_vertex),d.geometry.vertices,d.geometry.range.start,d.geometry.range.count)){status=Refusal::UnsupportedResources;break;}
                }
                registration.mesh_status[o][mesh][pass]=status;
                if(status!=Refusal::None){++stats_.refused_meshes;continue;}
                for(const auto& d:source.draws[pass]){
                    for(std::uint32_t f=0;f<d.frames;++f)record->held.push_back(d.vertex_buffers[f]);
                    record->held.push_back(d.index_buffer);
                }
                for(const auto& p:source.primitives)for(std::uint32_t f=0;f<p.frames;++f)if(live(p.vertex_buffers[f]))record->held.push_back(p.vertex_buffers[f]);
            }
        }
        for(const auto& t:textures)if(live(t.handle))record->held.push_back(t.handle);
        for(const auto& m:materials)for(const auto h:{m.source_vertex_shader,m.source_declaration,m.source_pixel_shader})if(live(h))record->held.push_back(h);
        std::sort(record->held.begin(),record->held.end());record->held.erase(std::unique(record->held.begin(),record->held.end()),record->held.end());
        std::uint32_t slot=0;while(slot<owners_.size()&&owners_[slot])++slot;
        // Owner IDs are never reused: a wrapped generation refuses rather than aliasing an old owner.
        if(slot>=4096u||!next_generation_){++stats_.refused_registrations;registration.mesh_status.clear();return Refusal::Capacity;}
        if(slot==owners_.size())owners_.emplace_back();
        record->generation=next_generation_++;
        // The evaluator's prepared inverse cache (fallible: a failure keeps its exact raw inverses).
        (void)platform::pc_scene_draw_prepare(native_);
        for(const auto h:record->held)device_->add_ref(h);
        registration.owner={reinterpret_cast<std::uintptr_t>(this),slot,record->generation};
        owners_[slot]=std::move(record);++stats_.registrations;
        return Refusal::None;
    }
    void retire_scene(platform::native_course_api::Owner owner)override{
        if(!owner_live(owner))return;
        if(pending_&&ticket_.slot==owner.slot)pending_=false;
        // The device's frame slots / fenced retirement keep the GPU objects until their last use.
        if(device_)for(const auto h:owners_[owner.slot]->held)device_->release(h);
        owners_[owner.slot].reset();++stats_.retirements;
    }
    Refusal reserve_scene(platform::native_course_api::Owner owner,const platform::native_course_api::SceneInputs& inputs,
            const platform::native_course_api::ScenePass& pass,std::uint32_t maximum,platform::native_course_api::Ticket& ticket)noexcept override{
        auto refuse=[&](Refusal why){++stats_.refused_reservations;pending_=false;return why;};
        if(!device_||!owner_live(owner))return refuse(Refusal::StaleOwner);
        if(pass.pass>1u||pass.pass!=owners_[owner.slot]->programs.pass||
           pass.render_target!=device_->colour_target_||pass.depth_target!=device_->depth_target_)return refuse(Refusal::UnsupportedPass);
        if(!maximum||maximum>65536u)return refuse(Refusal::Capacity);
        const bool cont=pass.history_mode==platform::native_course_api::SceneHistoryMode::Continue;
        // Continue only extends this image's own history; anything else is a seed, never a stale image.
        if(cont&&(!image_valid_||pass.history_scope!=scope_))return refuse(Refusal::UnsupportedPass);
        if(!cont){
            auto& d=*device_;
            // The words the evaluator does not name stay those of the compatibility state at this seed.
            image_.render=d.render;image_.textures=d.textures;image_.sampler=d.sampler;
            image_.vs_constants=d.vs_constants;image_.ps_constants=d.ps_constants;
            image_.vertex_shader=d.vertex_shader;image_.pixel_shader=d.pixel_shader;image_.declaration=d.declaration;
            image_.indices=d.indices;image_.streams=d.streams;image_.vs_dirty_lo=0u;image_.vs_dirty_hi=256u;
            native_.vs=d.vs_constants;native_.ps=d.ps_constants;native_.render=d.render;
            for(unsigned k=0;k<4u;++k){native_.textures[k]=d.textures[k];native_.samplers[k]=d.sampler[k];}
            native_.vertex_shader=d.vertex_shader;native_.pixel_shader=d.pixel_shader;native_.declaration=d.declaration;native_.indices=d.indices;
            for(unsigned k=0;k<2u;++k){native_.stream[k]=d.streams[k].buffer;native_.stride[k]=d.streams[k].stride;}
            scope_=pass.history_scope;image_valid_=true;
        }
        platform::pc_scene_draw_begin(native_,history_,inputs,pass);
        inputs_=inputs;pass_=pass;pending_=true;ticket_={owner.slot,owner.generation};pending_limit_=maximum;ticket=ticket_;
        ++stats_.reservations;return Refusal::None;
    }
    bool commit_scene(platform::native_course_api::Ticket ticket,const platform::native_course_api::SceneInstance* instances,std::uint32_t count)noexcept override{
        namespace nca=platform::native_course_api;
        auto refuse=[&]{++stats_.refused_commits;pending_=false;image_valid_=false;return false;};
        if(!device_||!pending_||ticket.slot!=ticket_.slot||ticket.generation!=ticket_.generation||count>pending_limit_||(count&&!instances))return refuse();
        if(!owner_live({reinterpret_cast<std::uintptr_t>(this),ticket.slot,ticket.generation})||!device_->native_scene_ready())return refuse();
        const auto& owner=*owners_[ticket.slot];const auto pass=pass_.pass;
        // Everything the evaluator or the draw could stop on, before the first draw.
        for(std::uint32_t i=0;i<count;++i){const auto& in=instances[i];
            if(in.object>=owner.source->objects.size()||in.mesh>=owner.source->objects[in.object].meshes.size())return refuse();
            if(in.flags&~nca::SceneKeepWorld)return refuse();   // the qualified evaluator domain
            const auto& mesh=owner.source->objects[in.object].meshes[in.mesh];
            if(!mesh.valid)return refuse();
            for(const auto& d:mesh.draws[pass]){
                const auto index=d.material<owner.programs.material_of[in.object].size()?owner.programs.material_of[in.object][d.material]:platform::PcSceneNone;
                if(index==platform::PcSceneNone)return refuse();
            }
            for(std::uint32_t k=0;k<in.override_count;++k){const auto& o=in.overrides[k];
                if(o.stage>=3u||(o.texture.slot!=platform::PcSceneNone&&(!owner_live(o.texture.owner)||o.texture.slot>=owners_[o.texture.owner.slot]->textures.size())))return refuse();}
        }
        pending_=false;
        auto& d=*device_;
        const auto swap=[&]{
            std::swap(d.render,image_.render);std::swap(d.textures,image_.textures);std::swap(d.sampler,image_.sampler);
            std::swap(d.vs_constants,image_.vs_constants);std::swap(d.ps_constants,image_.ps_constants);
            std::swap(d.vs_dirty_lo,image_.vs_dirty_lo);std::swap(d.vs_dirty_hi,image_.vs_dirty_hi);
            std::swap(d.vertex_shader,image_.vertex_shader);std::swap(d.pixel_shader,image_.pixel_shader);
            std::swap(d.declaration,image_.declaration);std::swap(d.indices,image_.indices);std::swap(d.streams,image_.streams);
            d.native_scene_swapped();
        };
        const platform::PcSceneTextureResolver resolver=[this](const nca::SceneTextureRef& reference,std::uint32_t& handle){
            if(!owner_live(reference.owner))return false;
            const auto& t=owners_[reference.owner.slot]->textures;if(reference.slot>=t.size())return false;
            handle=t[reference.slot].handle;return true;
        };
        swap();   // the device's arrays are the native image until the swap back
        const bool skip=d.native_scene_skip();
        try{
            for(std::uint32_t i=0;i<count;++i){const auto& in=instances[i];
                const auto& mesh=owner.source->objects[in.object].meshes[in.mesh];
                platform::pc_scene_draw_instance(native_,history_,inputs_,owner.programs,in,resolver);
                for(unsigned p=0;p<mesh.primitives.size();++p){
                    platform::pc_scene_draw_primitive(native_,history_,owner.programs,in,p);
                    const auto& primitive=mesh.primitives[p];
                    for(unsigned k=0;k<primitive.draw_count[pass];++k){
                        platform::pc_scene_draw_step(native_,history_,inputs_,owner.programs,in,p,k);
                        apply(d);
                        const auto& draw=mesh.draws[pass][primitive.first_draw[pass]+k];
                        if(!skip)d.native_scene_draw(std::int32_t(draw.geometry.draw.base_vertex),draw.geometry.vertices,draw.geometry.range.start,draw.geometry.range.count);
                        platform::pc_scene_draw_uploads_consumed(native_);
                        ++stats_.draws;
                    }
                }
            }
        }catch(...){
            // Unreachable after the preflight above; an accepted batch cannot be completed partially.
            std::fprintf(stderr,"[native scene] fatal: accepted batch failed after emission: %s\n",platform::port_fault_current_what());
            std::fflush(stderr);std::abort();
        }
        swap();
        stats_.instances+=count;++stats_.commits;return true;
    }
    void cancel_scene(platform::native_course_api::Ticket)noexcept override{pending_=false;}
private:
    struct Record {
        std::uint32_t generation{};
        std::shared_ptr<const platform::PcNativeCourseBank> source;
        std::vector<platform::native_course_api::SceneTexture> textures;
        std::vector<platform::native_course_api::SceneMaterial> materials;
        platform::PcSceneDrawPrograms programs;   // points into the two vectors above (kept with the record)
        std::vector<std::uint32_t> held;          // handles referenced until retirement
    };
    // The evaluator's dirty values into the device arrays (they hold the native image during a batch).
    // Optional backend-owned policy; unsupported devices retain untracked copies.
    template<class T>static auto epoch_enabled(T& d,int)->decltype(bool(d.native_scene_pixel_epoch_enabled()),d.native_scene_pixel_inputs_changed(false),bool{}){
        return d.native_scene_pixel_epoch_enabled();
    }
    template<class T>static bool epoch_enabled(T&,long){return false;}
    template<class T>static auto notify_epoch(T& d,bool changed,int)->decltype(d.native_scene_pixel_inputs_changed(changed),void()){
        d.native_scene_pixel_inputs_changed(changed);
    }
    template<class T>static void notify_epoch(T&,bool,long){}
    void apply(Device& d){
        if(epoch_enabled(d,0))apply_image<true>(d);
        else apply_image<false>(d);
    }
    template<bool Track>void apply_image(Device& d){
        namespace d3=platform::d3d9;
        // Track-only local: untracked copies never read or initialize pixel dirtiness.
        [[maybe_unused]] bool changed;
        if constexpr(Track){changed=native_.ps_dirty_mask!=0u;}
        if(native_.vs_dirty_hi>native_.vs_dirty_lo){
            std::copy(native_.vs.begin()+native_.vs_dirty_lo,native_.vs.begin()+native_.vs_dirty_hi,d.vs_constants.begin()+native_.vs_dirty_lo);
            d.vs_dirty_lo=std::min(d.vs_dirty_lo,native_.vs_dirty_lo);d.vs_dirty_hi=std::max(d.vs_dirty_hi,native_.vs_dirty_hi);
        }
        for(unsigned k=0;k<8u;++k)if(native_.ps_dirty_mask&(1u<<k))d.ps_constants[k]=native_.ps[k];
        static constexpr unsigned words[]{d3::RS_ZENABLE,d3::RS_ZWRITEENABLE,d3::RS_ZFUNC,d3::RS_STENCILENABLE,185u,57u,58u,59u,56u,53u,54u,55u,
            189u,186u,187u,188u,d3::RS_SLOPESCALEDEPTHBIAS,d3::RS_FILLMODE,d3::RS_ALPHABLENDENABLE,d3::RS_ALPHATESTENABLE,d3::RS_ALPHAFUNC,
            d3::RS_SEPARATEALPHABLENDENABLE,d3::RS_SRCBLENDALPHA,d3::RS_DESTBLENDALPHA,d3::RS_BLENDOPALPHA,193u,d3::RS_COLORWRITEENABLE,
            d3::RS_ALPHAREF,d3::RS_FOGTABLEMODE,d3::RS_FOGCOLOR,d3::RS_FOGSTART,d3::RS_FOGEND,d3::RS_FOGDENSITY,d3::RS_SPECULARENABLE,
            d3::RS_CULLMODE,d3::RS_FOGENABLE,d3::RS_SRCBLEND,d3::RS_DESTBLEND,d3::RS_BLENDOP,d3::RS_DEPTHBIAS};
        for(const auto w:words){
            if constexpr(Track){changed=changed||d.render[w]!=native_.render[w];}
            d.render[w]=native_.render[w];
        }
        for(unsigned k=0;k<4u;++k){
            if constexpr(Track){changed=changed||d.textures[k]!=native_.textures[k];changed=changed||d.sampler[k]!=native_.samplers[k];}
            d.textures[k]=native_.textures[k];d.sampler[k]=native_.samplers[k];
        }
        d.vertex_shader=native_.vertex_shader;d.declaration=native_.declaration;d.pixel_shader=native_.pixel_shader;d.indices=native_.indices;
        for(unsigned k=0;k<2u;++k){d.streams[k].buffer=native_.stream[k];d.streams[k].offset=0u;d.streams[k].stride=native_.stride[k];}
        if constexpr(Track){notify_epoch(d,changed,0);}
    }
    bool owner_live(platform::native_course_api::Owner owner)const noexcept{
        return owner.device_namespace==reinterpret_cast<std::uintptr_t>(this)&&owner.slot<owners_.size()&&
            owners_[owner.slot]&&owners_[owner.slot]->generation==owner.generation;
    }
    Device* device_;
    std::vector<std::unique_ptr<Record>> owners_;
    std::uint32_t next_generation_{1};
    // The pending reservation and the native continuation (kept across Continue reservations of one scope).
    bool pending_{};platform::native_course_api::Ticket ticket_{};std::uint32_t pending_limit_{};
    platform::native_course_api::SceneInputs inputs_{};platform::native_course_api::ScenePass pass_{};
    // image_: the device-shaped arrays swapped in for a batch; native_ + history_: the evaluator's state.
    struct Image {
        std::array<std::uint32_t,256> render{};std::array<std::uint32_t,16> textures{};
        std::array<std::array<std::uint32_t,14>,16> sampler{};
        std::array<std::array<float,4>,256> vs_constants{};std::uint32_t vs_dirty_lo{0u},vs_dirty_hi{256u};
        std::array<std::array<float,4>,8> ps_constants{};
        std::uint32_t vertex_shader{},pixel_shader{},declaration{},indices{};
        std::array<platform::PcD3D9StateDevice::Stream,4> streams{};
    } image_;
    platform::PcSceneDrawImage native_{};platform::native_course_api::SceneHistory history_{};
    std::uint64_t scope_{};bool image_valid_{};
    Stats stats_{};
};
}
