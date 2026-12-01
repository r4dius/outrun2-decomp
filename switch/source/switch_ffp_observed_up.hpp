#pragma once
// Optional UP-only specialization. Missing code never affects device startup.
#ifdef __SWITCH__
#include <deko3d.h>
#include <cstddef>
#include <cstdint>
namespace outrun::switch_runtime {
bool switch_ffp_observed_up_matches(const std::uint32_t* key,unsigned count,bool alpha_enabled,
                                  std::uint32_t alpha_function,std::uint32_t alpha_reference,
                                  bool single_sample)noexcept;
bool switch_ffp_observed_up_module_valid(const std::uint8_t* bytes,std::size_t size)noexcept;
class SwitchFfpObservedUp {
public:
    SwitchFfpObservedUp()=default;
    SwitchFfpObservedUp(const SwitchFfpObservedUp&)=delete;
    SwitchFfpObservedUp& operator=(const SwitchFfpObservedUp&)=delete;
    // Call only after the normal hot lookup declined. The live alpha state is
    // rechecked here; an enabled GEQUAL test with a nonzero reference refuses.
    const DkShader* select(DkDevice,const std::uint32_t* key,unsigned count,bool alpha_enabled,
                           std::uint32_t alpha_function,std::uint32_t alpha_reference,
                           bool single_sample)noexcept;
    bool initialize(DkDevice,const char* path)noexcept;
    // A null queue requires the enclosing device to have waited idle already.
    void shutdown(DkQueue);
    bool attempted()const noexcept{return attempted_;}
    bool ready()const noexcept{return code_!=nullptr;}
    std::uint64_t reserved_bytes()const noexcept{return code_?dkMemBlockGetSize(code_):0u;}
private:
    DkMemBlock code_{};
    DkShader shader_{};
    bool attempted_{};
};
}
#endif
