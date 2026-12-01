#pragma once
// The typed renderer on a Vulkan port's renderer (Linux, PS5, ...): creates the typed backend beside the compatibility
// device, connects its hooks (in-order posting through the traversal worker and the render-thread relay, the device's
// back buffer) and publishes it for the common producers (render/typed_backend.hpp). One copy for every port.
#include "render/d3d9_relay.hpp"
#include "render/typed_backend.hpp"
#include "render/typed_policy.hpp"
#include "render/vulkan/vk_d3d9.hpp"
#include "render/vulkan/vk_typed.hpp"
#include "platform/render_worker.hpp"
#include <cstdio>
#include <exception>
#include <memory>

namespace outrun::render::vulkan {
class TypedHost {
public:
    // relay / in_scene / pipelined: the port renderer's own members (the relay replays the device's work while a scene
    // or a pipelined frame tail is recorded; otherwise the device runs on the calling thread).
    TypedHost(Context& context,VulkanD3D9Device& device,std::unique_ptr<D3D9Relay>* relay,const bool* in_scene,const bool* pipelined)
        :context_(context),device_(device),relay_(relay),in_scene_(in_scene),pipelined_(pipelined){
        try{
            resources_=std::make_unique<TypedResources>(context);
            // The context is the device's: producer-side resource creation waits for the relay to be idle (as the
            // imports below), never touching it while the render thread replays.
            resources_->set_context_guard([this]{if(relay_&&*relay_)(*relay_)->drain();});
            TypedFrame::Hooks hooks;hooks.owner=this;
            // In order with every other device command: through the traversal worker when it runs and the caller is
            // not it, then the relay's in-order call while it replays, else at once on the device's thread.
            hooks.post=[](void* owner,void (*fn)(void*),void* argument){
                platform::render_worker_submit([owner,fn,argument]{
                    auto& self=*static_cast<TypedHost*>(owner);
                    auto* relay=self.relay_?self.relay_->get():nullptr;
                    if(relay&&((self.in_scene_&&*self.in_scene_)||(self.pipelined_&&*self.pipelined_)))relay->enqueue_raw(fn,argument);
                    else fn(argument);});};
            hooks.back_buffer=[](void* owner,TypedFrame::BackBuffer& b)->bool{
                auto& self=*static_cast<TypedHost*>(owner);
                if(!self.device_.typed_back_buffer(b.target,b.resolve_target,b.pc_width,b.pc_height)||!b.target.colour)return false;
                b.x=0.f;b.y=0.f;b.width=float(b.target.colour->width);b.height=float(b.target.colour->height);
                b.ui_rect=self.device_.typed_ui_rect();b.ui_full=self.device_.typed_ui_full();return true;};
            frame_=std::make_unique<TypedFrame>(context,*resources_,hooks);
            render::typed::publish_backend(resources_.get(),frame_.get(),"vulkan",{
                this,[](void* owner,std::uint32_t handle)->typed::ImportedTexture{
                    auto& self=*static_cast<TypedHost*>(owner);
                    try{
                        if(self.relay_&&*self.relay_)(*self.relay_)->drain();
                        if(const auto* file=self.device_.deferred_native_texture(handle)){
                            const auto loaded=platform::pc_load_native_file_texture(*self.resources_,*file);
                            if(!loaded.handle.valid())return {};
                            try{
                                const auto record=self.resources_->texture(loaded.handle);
                                if(record&&self.device_.attach_native_texture(handle,record->image))return loaded;
                            }catch(...){self.resources_->release(loaded.handle);throw;}
                            self.resources_->release(loaded.handle);
                            return {};
                        }
                        auto image=self.device_.typed_sampled_image(handle);
                        if(!image)return {};
                        typed::ImportedTexture imported;
                        imported.width=image->width;
                        imported.height=image->height;
                        imported.faces=image->layers;
                        imported.handle=self.resources_->retain_sampled_image(std::move(image));
                        return imported;
                    }catch(const std::exception& e){
                        std::fprintf(stderr,"[vk typed] texture import: %s\n",e.what());
                        return {};
                    }
                }},{
                // The target import: a device texture (the car reflection cube) and a depth surface, shared images.
                this,[](void* owner,std::uint32_t colour,std::uint32_t depth)->typed::ImportedTarget{
                    auto& self=*static_cast<TypedHost*>(owner);
                    try{
                        if(self.relay_&&*self.relay_)(*self.relay_)->drain();
                        auto image=self.device_.typed_sampled_image(colour);
                        if(!image)return {};
                        auto z=depth?self.device_.typed_depth_image(depth):vulkan::Texture{};
                        if(depth&&!z)return {};
                        typed::ImportedTarget imported;
                        imported.width=image->width;imported.height=image->height;imported.faces=image->layers;
                        imported.handle=self.resources_->retain_target(std::move(image),std::move(z));
                        return imported;
                    }catch(const std::exception& e){
                        std::fprintf(stderr,"[vk typed] target import: %s\n",e.what());
                        return {};
                    }
                }},{
                this,[](void* owner,typed::TargetHandle handle)->typed::ReflectionAliases{
                    auto& self=*static_cast<TypedHost*>(owner);
                    try{
                        if(self.relay_&&*self.relay_)(*self.relay_)->drain();
                        const auto target=self.resources_->target(handle);
                        if(!target||target->back_buffer||!target->colour||!target->depth)return {};
                        return self.device_.retain_reflection_images(target->colour->image,target->depth->image);
                    }catch(const std::exception& e){
                        std::fprintf(stderr,"[vk typed] reflection export: %s\n",e.what());
                        return {};
                    }
                }});
        }catch(const std::exception& e){
            std::fprintf(stderr,"[vk typed] not available: %s\n",e.what());frame_.reset();resources_.reset();
        }
    }
    TypedHost(const TypedHost&)=delete;TypedHost& operator=(const TypedHost&)=delete;
    // Before the relay and the device go: producers stop, the relay drains, the GPU finishes reading.
    void shutdown(){
        if(!frame_)return;
        render::typed::withdraw_backend();
        platform::render_worker_fence();
        if(relay_&&*relay_)(*relay_)->drain();
        context_.finish();
        const auto s=frame_->stats();
        std::fprintf(stdout,"[vk typed frame] passes=%llu submissions=%llu draws=%llu refused=%llu dropped=%llu pipelines=%llu\n",
            (unsigned long long)s.passes,(unsigned long long)s.submissions,(unsigned long long)s.draws,(unsigned long long)s.refused,
            (unsigned long long)s.dropped,(unsigned long long)s.pipelines);
        if(s.pipeline_searches||s.pipeline_reuses)
            std::fprintf(stdout,"[vk typed pipelines] searches=%llu reuses=%llu\n",
                (unsigned long long)s.pipeline_searches,(unsigned long long)s.pipeline_reuses);
        frame_.reset();resources_.reset();
    }
    ~TypedHost(){shutdown();}
    bool ready()const{return bool(frame_);}
private:
    Context& context_;VulkanD3D9Device& device_;
    std::unique_ptr<D3D9Relay>* relay_;const bool* in_scene_;const bool* pipelined_;
    std::unique_ptr<TypedResources> resources_;std::unique_ptr<TypedFrame> frame_;
};
}
