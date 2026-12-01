#pragma once
// Port: the direct native scene API (platform/pc_native_submission.hpp scene_*) across a render-thread
// relay: the PC relay (d3d9_relay.hpp, Vulkan on PC and PS5) and the Switch relay
// (switch/source/switch_d3d9_relay.hpp). The game thread only validates and copies the instance
// inputs; the device's transport (native_scene_transport.hpp) evaluates and draws them on the render
// thread, in packet order with the ordinary calls around them. Registration and retirement drain
// the relay and run the device transport directly while the render thread is idle. Everything the
// device transport could refuse is checked here first, so an accepted batch is never dropped.
//
// Relay hooks (members this class is a friend of):
//   platform::native_course_api::Transport* scene_device_transport()   the device's transport or null
//   void drain()                       wait until the render thread has replayed everything
//   void scene_flush()                 pending uniform/state batches out, so packet order holds
//   void enqueue_raw(void (*)(void*), void*)   one ordered call packet
//   std::uint32_t colour_target_, depth_target_   the relay's target words
#include "platform/pc_native_submission.hpp"
#include "platform/pc_native_pass.hpp"
#include "render/native_pass_relay.hpp"
#include <exception>
#include <atomic>
#include <stdexcept>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <memory>
#include <unordered_map>
#include <vector>

namespace outrun::render {
template<class Relay>
class NativeSceneRelay {
    using Refusal=platform::native_course_api::Refusal;
public:
    explicit NativeSceneRelay(Relay& relay):r_(&relay){}
    void detach()noexcept{detach_pass();r_=nullptr;owners_.clear();pending_=nullptr;}   // the relay is going away
    void device_changed()noexcept{detach_pass();owners_.clear();pending_=nullptr;}      // a graphics API switch: old owners are gone
    platform::native_pass_api::PassTransport* native_pass_transport()noexcept{
        if(!r_)return nullptr;
        if(pass_)return pass_;
        auto* device=inner();auto* candidate=device?device->native_pass_transport():nullptr;
        if(!candidate)return nullptr;
        platform::native_pass_api::Scheduler scheduler{r_,&pass_submit,&pass_drain,&pass_can_prepare};
        if(!candidate->install_scheduler(scheduler))return nullptr;
        pass_=candidate;return pass_;
    }
    void source_buffer_will_change(std::uint32_t handle)noexcept{
        // Mutation cannot discover/install a pass interface after publication.
        if(pass_)pass_->source_buffer_will_change(handle);
    }
    struct Stats {std::uint64_t commits{},instances{},refused{},render_failures{};};
    const Stats& stats()const noexcept{return stats_;}

    std::uint32_t scene_capabilities()const noexcept{const auto* d=inner();return d?d->scene_capabilities():0u;}
    Refusal register_scene_owner(std::shared_ptr<const platform::PcNativeCourseBank> bank,
            const std::vector<platform::native_course_api::SceneTexture>& textures,
            const std::vector<platform::native_course_api::SceneMaterial>& materials,platform::native_course_api::Registration& registration){
        auto* device=inner();if(!device||!bank)return Refusal::UnsupportedResources;
        r_->drain();   // the render thread is idle: the device transport registers directly
        const auto result=device->register_scene_owner(bank,textures,materials,registration);
        if(result!=Refusal::None)return result;
        Known k;k.owner=registration.owner;k.textures=textures.size();
        k.admitted.resize(registration.mesh_status.size());
        for(std::size_t o=0;o<registration.mesh_status.size();++o){
            k.admitted[o].resize(registration.mesh_status[o].size());
            for(std::size_t m=0;m<registration.mesh_status[o].size();++m)for(unsigned p=0;p<2u;++p)
                k.admitted[o][m][p]=registration.mesh_status[o][m][p]==Refusal::None;
        }
        owners_[key(k.owner)]=std::move(k);
        return Refusal::None;
    }
    void retire_scene(platform::native_course_api::Owner owner){
        const auto it=owners_.find(key(owner));
        if(it==owners_.end()||it->second.owner.device_namespace!=owner.device_namespace)return;
        owners_.erase(it);
        if(pending_&&pending_->owner.slot==owner.slot)pending_=nullptr;
        if(auto* device=inner()){r_->drain();device->retire_scene(owner);}
    }
    Refusal reserve_scene(platform::native_course_api::Owner owner,const platform::native_course_api::SceneInputs& inputs,
            const platform::native_course_api::ScenePass& pass,std::uint32_t maximum,platform::native_course_api::Ticket& ticket)noexcept{
        if(!inner()||!known(owner))return Refusal::StaleOwner;
        // The device transport compares the targets at its packet: the relay's are the same words.
        if(pass.pass>1u||pass.render_target!=r_->colour_target_||pass.depth_target!=r_->depth_target_)return Refusal::UnsupportedPass;
        if(!maximum||maximum>65536u)return Refusal::Capacity;
        // A pooled batch the render thread has finished with keeps its capacity: after warm-up a
        // reservation copies the inputs into it without any allocation.
        Batch* batch=nullptr;
        for(std::size_t k=0;k<pool_.size()&&!batch;++k){   // round robin: the oldest batch is the likeliest done
            auto& candidate=pool_[(next_+k)%pool_.size()];
            if(!candidate->busy.load(std::memory_order_acquire)){batch=candidate.get();next_=(next_+k+1u)%pool_.size();}
        }
        if(!batch){try{pool_.push_back(std::make_unique<Batch>());}catch(...){return Refusal::OutOfMemory;}batch=pool_.back().get();}
        batch->owner=owner;batch->inputs=inputs;batch->pass=pass;batch->instances.clear();batch->overrides.clear();
        batch->relay=r_;batch->stats=&stats_;pending_=batch;
        pending_limit_=maximum;ticket_={owner.slot,owner.generation};ticket=ticket_;
        return Refusal::None;
    }
    bool commit_scene(platform::native_course_api::Ticket ticket,const platform::native_course_api::SceneInstance* instances,std::uint32_t count)noexcept{
        auto refuse=[&]{++stats_.refused;pending_=nullptr;return false;};
        if(!pending_||!r_||ticket.slot!=ticket_.slot||ticket.generation!=ticket_.generation||count>pending_limit_||(count&&!instances))return refuse();
        const auto* owner=known(pending_->owner);if(!owner)return refuse();
        const auto pass=pending_->pass.pass;
        std::size_t overrides=0;
        for(std::uint32_t i=0;i<count;++i){const auto& in=instances[i];
            if(in.object>=owner->admitted.size()||in.mesh>=owner->admitted[in.object].size()||!owner->admitted[in.object][in.mesh][pass])return refuse();
            if(in.override_count&&!in.overrides)return refuse();
            for(std::uint32_t k=0;k<in.override_count;++k){const auto& o=in.overrides[k];
                if(o.stage>=3u)return refuse();
                if(o.texture.slot!=~0u){const auto* target=known(o.texture.owner);if(!target||o.texture.slot>=target->textures)return refuse();}
            }
            overrides+=in.override_count;
        }
        try{
            auto& b=*pending_;b.instances.reserve(count);b.overrides.reserve(overrides);
            for(std::uint32_t i=0;i<count;++i){
                b.instances.push_back(instances[i]);auto& copy=b.instances.back();
                // Capacity reserved above: the copied array does not move.
                if(copy.override_count){const auto at=b.overrides.size();
                    b.overrides.insert(b.overrides.end(),instances[i].overrides,instances[i].overrides+copy.override_count);
                    copy.overrides=b.overrides.data()+at;}
            }
        }catch(...){return refuse();}
        auto* batch=pending_;pending_=nullptr;
        r_->scene_flush();
        batch->busy.store(true,std::memory_order_relaxed);
        try{
            r_->enqueue_raw(&NativeSceneRelay::replay,batch);   // one raw call packet, no allocation
        }catch(...){batch->busy.store(false,std::memory_order_relaxed);return false;}   // nothing queued: the caller draws the ordinary way
        ++stats_.commits;stats_.instances+=count;return true;
    }
    void cancel_scene(platform::native_course_api::Ticket)noexcept{pending_=nullptr;}
private:
    platform::native_pass_api::PassTransport* pass_{};
    static bool pass_submit(void* context,void(*execute)(void*),void* packet)noexcept{
        auto& relay=*static_cast<Relay*>(context);
        try{relay.scene_flush();}catch(...){return false;}
        // publish may have made the callback visible before its wake lock throws.
        // Such a failure cannot become false/refusal and replay the source pass.
        try{relay.enqueue_raw(execute,packet);}catch(...){std::terminate();}
        return true;
    }
    static void pass_drain(void* context){
        NativePassRelaySchedule<Relay>(*static_cast<Relay*>(context)).drain();
    }
    template<class T>static auto relay_can_prepare(T& relay,int)noexcept
        ->decltype(relay.scene_can_prepare()){return relay.scene_can_prepare();}
    template<class T>static bool relay_can_prepare(T&,long)noexcept{return false;}
    static bool pass_can_prepare(void* context)noexcept{
        // Existing relays without a producer query ledger compile unchanged
        // and cannot accept native passes until their owner adds that proof.
        return relay_can_prepare(*static_cast<Relay*>(context),0);
    }
    void detach_pass()noexcept{
        if(!pass_)return;
        // Matching-context null callbacks are the V1.1 permanent detach marker.
        if(!pass_->install_scheduler({r_,nullptr,nullptr}))std::terminate();
        pass_=nullptr;
    }
    struct Batch {
        platform::native_course_api::Owner owner;
        platform::native_course_api::SceneInputs inputs;platform::native_course_api::ScenePass pass;
        std::vector<platform::native_course_api::SceneInstance> instances;
        std::vector<platform::native_course_api::SceneMaterialOverride> overrides;   // instances point into it
        Relay* relay{};Stats* stats{};
        std::atomic<bool> busy{false};   // queued, until the render thread has replayed it
    };
    struct Known {platform::native_course_api::Owner owner;std::vector<std::vector<std::array<bool,2>>> admitted;std::size_t textures{};};
    // Render thread: the device transport draws the batch, then the batch is free for reuse.
    static void replay(void* argument){
        auto* batch=static_cast<Batch*>(argument);
        auto* device=batch->relay->scene_device_transport();
        platform::native_course_api::Ticket t;
        const bool drawn=device&&device->reserve_scene(batch->owner,batch->inputs,batch->pass,std::uint32_t(batch->instances.size()),t)==Refusal::None&&
            device->commit_scene(t,batch->instances.data(),std::uint32_t(batch->instances.size()));
        batch->busy.store(false,std::memory_order_release);
        // The game thread already omitted these draws: a refusal here would drop accepted work. It is a
        // replay failure, the relay's fatal path (rethrown to the game thread at its next wait).
        if(!drawn){++batch->stats->render_failures;throw std::runtime_error("native scene relay: the device refused an accepted batch");}
    }
    static std::uint64_t key(platform::native_course_api::Owner o){return (std::uint64_t(o.slot)<<32)|o.generation;}
    platform::native_course_api::Transport* inner()const noexcept{return r_?r_->scene_device_transport():nullptr;}
    const Known* known(platform::native_course_api::Owner owner)const noexcept{
        const auto it=owners_.find(key(owner));
        return it!=owners_.end()&&it->second.owner.device_namespace==owner.device_namespace?&it->second:nullptr;
    }
    Relay* r_;
    std::unordered_map<std::uint64_t,Known> owners_;
    std::vector<std::unique_ptr<Batch>> pool_;Batch* pending_{};std::size_t next_{};std::uint32_t pending_limit_{};
    platform::native_course_api::Ticket ticket_{};
    Stats stats_{};
};
// A transport that is only the scene relay (the PC relay; the Switch relay adds its scene_* to its
// capture-era transport instead).
template<class Relay>
class NativeSceneRelayTransport final:public platform::native_course_api::Transport {
    using Refusal=platform::native_course_api::Refusal;
public:
    explicit NativeSceneRelayTransport(Relay& relay):scene(relay){}
    NativeSceneRelay<Relay> scene;
    platform::native_pass_api::PassTransport* native_pass_transport()noexcept override{
        return scene.native_pass_transport();
    }
    std::uint32_t capabilities()const noexcept override{return 0u;}
    Refusal register_owner(std::shared_ptr<const platform::PcNativeCourseBank>,
        const std::vector<platform::native_course_api::MaterialProgram>&,platform::native_course_api::Registration&)override{return Refusal::UnsupportedProgram;}
    Refusal reserve(platform::native_course_api::Owner,const platform::native_course_api::Context&,
        std::uint32_t,platform::native_course_api::Ticket&)noexcept override{return Refusal::UnsupportedPass;}
    bool commit(platform::native_course_api::Ticket,const platform::native_course_api::Instance*,std::uint32_t)noexcept override{return false;}
    void cancel(platform::native_course_api::Ticket)noexcept override{}
    void retire(platform::native_course_api::Owner)override{}
    std::uint32_t scene_capabilities()const noexcept override{return scene.scene_capabilities();}
    Refusal register_scene_owner(std::shared_ptr<const platform::PcNativeCourseBank> b,const std::vector<platform::native_course_api::SceneTexture>& t,
        const std::vector<platform::native_course_api::SceneMaterial>& m,platform::native_course_api::Registration& r)override{return scene.register_scene_owner(std::move(b),t,m,r);}
    Refusal reserve_scene(platform::native_course_api::Owner o,const platform::native_course_api::SceneInputs& i,const platform::native_course_api::ScenePass& p,
        std::uint32_t n,platform::native_course_api::Ticket& t)noexcept override{return scene.reserve_scene(o,i,p,n,t);}
    bool commit_scene(platform::native_course_api::Ticket t,const platform::native_course_api::SceneInstance* i,std::uint32_t n)noexcept override{return scene.commit_scene(t,i,n);}
    void cancel_scene(platform::native_course_api::Ticket t)noexcept override{scene.cancel_scene(t);}
    void retire_scene(platform::native_course_api::Owner o)override{scene.retire_scene(o);}
};
}
