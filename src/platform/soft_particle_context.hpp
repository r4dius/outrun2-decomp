#pragma once
// Explicit draw context for soft smoke/dust only. A backend may render it into
// a smaller target; sharp particles, world materials and UI never inherit it.
// Relays copy the flag into each packet, so recording and replay stay independent.
namespace outrun::platform {
inline thread_local bool g_pc_soft_particles=false;
class SoftParticleScope {
public:
    explicit SoftParticleScope(bool on):saved_(g_pc_soft_particles){g_pc_soft_particles=on;}
    ~SoftParticleScope(){g_pc_soft_particles=saved_;}
    SoftParticleScope(const SoftParticleScope&)=delete;
    SoftParticleScope& operator=(const SoftParticleScope&)=delete;
private:
    bool saved_;
};
}
