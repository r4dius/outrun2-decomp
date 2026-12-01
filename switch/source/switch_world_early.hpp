#pragma once
// Lazy diagnostic-only module owner. The ordinary path never opens its files.
#if defined(__SWITCH__) && OR2_GAMEPLAY_DIAGNOSTICS
#include <deko3d.h>
#include <array>
#include <cstdint>
#include <string>
namespace outrun::switch_runtime {
class SwitchWorldEarly {
public:
    SwitchWorldEarly()=default;
    SwitchWorldEarly(const SwitchWorldEarly&)=delete;
    SwitchWorldEarly& operator=(const SwitchWorldEarly&)=delete;
    // Both modules and source identities are committed together. Failure is
    // latched until shutdown; it never turns an ordinary draw into an error.
    bool initialize(DkDevice,const std::array<const DkShader*,2>& sources,
                    const std::array<const char*,2>& paths,std::string& error)noexcept;
    const DkShader* select(const DkShader* original)const noexcept;
    // A null queue is allowed only after the enclosing owner has waited idle.
    void shutdown(DkQueue queue);
    bool attempted()const noexcept{return attempted_;}
    bool ready()const noexcept{return code_!=nullptr;}
    std::uint64_t reserved_bytes()const noexcept{return code_?dkMemBlockGetSize(code_):0u;}
private:
    DkMemBlock code_{};
    std::array<DkShader,2> shaders_{};
    std::array<const DkShader*,2> sources_{};
    bool attempted_{};
};
}
#endif
