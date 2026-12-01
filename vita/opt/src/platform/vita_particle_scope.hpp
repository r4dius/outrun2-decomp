#pragma once
// Only GPU-facing state crosses the worker boundary. Particle memory, callbacks
// and geometry generation stay on the producer; UP draws already copy vertices.
#include "platform/race_particles.hpp"
#include "platform/pc_d3d9.hpp"
#include "platform/render_worker.hpp"
#include <array>
#include <memory>
#include <stdexcept>
namespace outrun::platform {
class VitaParticleScope {
    struct Saved {
        std::array<std::uint32_t,19> states{};
        std::array<std::uint32_t,4> textures{};
    };
    inline static thread_local VitaParticleScope* current_{};
    VitaParticleScope* previous_;
    PcParticleDevice* particle_;
    PcD3D9Device* ordered_;
    std::shared_ptr<Saved> saved_;
    void restore(){
        auto saved=std::move(saved_);auto* device=ordered_;
        render_worker_submit([device,saved]{
            for(unsigned k=0;k<19;++k)device->set_render_state(ParticleSavedStates41b5c0[k][0],saved->states[k]);
            for(unsigned k=0;k<4;++k){device->set_texture(k,saved->textures[k]);if(saved->textures[k])device->release(saved->textures[k]);}
        });
    }
public:
    VitaParticleScope(PcParticleDevice& particle,PcD3D9Device& ordered)
        :previous_(current_),particle_(&particle),ordered_(&ordered){current_=this;}
    VitaParticleScope(const VitaParticleScope&)=delete;
    VitaParticleScope& operator=(const VitaParticleScope&)=delete;
    ~VitaParticleScope(){
        // Also release retained textures if geometry generation throws. The
        // queued closure owns its snapshot after this producer scope disappears.
        if(saved_)try{restore();}catch(...){}
        current_=previous_;
    }
    static bool save(PcParticleDevice& particle){
        auto* self=current_;
        if(!self||self->particle_!=&particle||!render_worker_running()||render_worker_thread())return false;
        if(self->saved_)throw std::logic_error("nested particle state save");
        auto saved=std::make_shared<Saved>();auto* device=self->ordered_;
        render_worker_submit([device,saved]{
            for(unsigned k=0;k<19;++k)saved->states[k]=device->get_render_state(ParticleSavedStates41b5c0[k][0]);
            // GetTexture owns an AddRef, balanced by the ordered restore.
            for(unsigned k=0;k<4;++k)saved->textures[k]=device->get_texture(k);
        });
        self->saved_=std::move(saved);return true;
    }
    static bool restore(PcParticleDevice& particle){
        auto* self=current_;
        if(!self||self->particle_!=&particle||!self->saved_)return false;
        self->restore();return true;
    }
};
}
