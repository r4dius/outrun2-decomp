#include "platform/native_runtime.hpp"
#include <cstdio>
#include <memory>
using namespace outrun::platform;

int main(){
    auto runtime=std::make_unique<NativeRuntimeContext>();
    auto&state=runtime->event_function36;
    const auto before=state.object;
    if(state.frontend_effect||runtime->pc_sound.ready)return 2;
    unsigned cases=0,unhandled=0,wrong_result=0;
    for(const std::uint32_t command:{0u,1u,0x40u,0x8001u}){
        std::uint32_t eax=0x12345678;
        const bool handled=native_frontend_owner_call(*runtime,0x4249f0,0,&command,1,eax);
        unhandled+=!handled;wrong_result+=eax!=0x80004005u;++cases;
    }
    const bool changed=state.object!=before||state.frontend_effect||state.frontend_effect_user||runtime->pc_sound.ready;
    std::uint32_t invalid_eax=0x12345678;
    const bool accepted_invalid=native_frontend_owner_call(*runtime,0x4249f0,0,nullptr,0,invalid_eax);
    std::printf("cases=%u unhandled=%u wrong_HRESULT=%u state_changed=%u invalid_accepted=%u\n",cases,unhandled,wrong_result,unsigned(changed),unsigned(accepted_invalid));
    return unhandled||wrong_result||changed||accepted_invalid?1:0;
}
