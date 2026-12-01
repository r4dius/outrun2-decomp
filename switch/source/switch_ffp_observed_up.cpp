#include "switch_ffp_observed_up.hpp"
#ifdef __SWITCH__
#include "platform/pc_ffp_alpha_test.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <vector>
namespace outrun::switch_runtime {
namespace {
constexpr std::array<std::array<std::uint32_t,47>,2> States{{
#include "pc_ffp_observed_up_states.inc"
}};
struct File {
    std::FILE* value{};
    ~File(){if(value)std::fclose(value);}
};
}
bool switch_ffp_observed_up_matches(const std::uint32_t* key,unsigned count,bool alpha_enabled,
                                  std::uint32_t alpha_function,std::uint32_t alpha_reference,
                                  bool single_sample)noexcept{
    if(!single_sample||!key||count!=47u||key[46]!=2u)return false;
    const auto expected_alpha=alpha_enabled&&alpha_function!=8u?alpha_function:0u;
    if(key[45]!=expected_alpha||platform::ffp_alpha_test_can_reject(alpha_enabled,alpha_function,alpha_reference))return false;
    // Only the alpha-function word may differ after the live rejection proof.
    for(const auto& state:States)if(!std::memcmp(state.data(),key,45u*sizeof key[0]))return true;
    return false;
}
bool switch_ffp_observed_up_module_valid(const std::uint8_t* bytes,std::size_t size)noexcept{
    if(!bytes||size<88u||size>65536u)return false;
    const auto word=[&](unsigned at){std::uint32_t value;std::memcpy(&value,bytes+at,4);return value;};
    const auto control=word(8),code=word(12),program=word(16);
    if(word(0)!=0x48534b44u||word(4)!=24u||word(20)!=1u||program!=24u||
       control<88u||(control&255u)||!code||(code&255u)||std::uint64_t(control)+code!=size)return false;
    if(word(program)!=1u||word(program+4)>=code||(word(program+4)&7u)||!word(program+8)||word(program+8)>255u)return false;
    if(word(program+12)>code||word(program+16)>code-word(program+12))return false;
    // Fragment, ordinary pixel frequency, no depth/sample-mask or forced-early
    // export. The source generator separately rejects fragment side effects.
    return bytes[program+25]==0u&&bytes[program+26]==0u&&bytes[program+27]==0u;
}
bool SwitchFfpObservedUp::initialize(DkDevice device,const char* path)noexcept{
    if(ready())return true;
    if(attempted_)return false;
    attempted_=true;
    DkMemBlock pending{};
    try{
        if(!path)return false;
        File file{std::fopen(path,"rb")};
        if(!file.value||std::fseek(file.value,0,SEEK_END))return false;
        const auto length=std::ftell(file.value);std::rewind(file.value);
        if(length<88||length>65536)return false;
        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(length));
        if(std::fread(bytes.data(),1,bytes.size(),file.value)!=bytes.size()||
           !switch_ffp_observed_up_module_valid(bytes.data(),bytes.size()))return false;
        const auto size=(std::uint32_t(bytes.size())+DK_SHADER_CODE_UNUSABLE_SIZE+DK_MEMBLOCK_ALIGNMENT-1u)&~(DK_MEMBLOCK_ALIGNMENT-1u);
        DkMemBlockMaker maker;dkMemBlockMakerDefaults(&maker,device,size);
        maker.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached|DkMemBlockFlags_Code;
        pending=dkMemBlockCreate(&maker);
        if(!pending)return false;
        std::memcpy(dkMemBlockGetCpuAddr(pending),bytes.data(),bytes.size());
        DkShader shader{};DkShaderMaker descriptor;dkShaderMakerDefaults(&descriptor,pending,0);dkShaderInitialize(&shader,&descriptor);
        shader_=shader;code_=pending;return true;
    }catch(...){
        if(pending)dkMemBlockDestroy(pending);
        return false;
    }
}
const DkShader* SwitchFfpObservedUp::select(DkDevice device,const std::uint32_t* key,unsigned count,bool alpha_enabled,
                                          std::uint32_t alpha_function,std::uint32_t alpha_reference,bool single_sample)noexcept{
    if(!switch_ffp_observed_up_matches(key,count,alpha_enabled,alpha_function,alpha_reference,single_sample))return nullptr;
    if(!ready()&&!attempted_)initialize(device,"romfs:/shaders/pc_ffp_observed_up_fsh.dksh");
    return ready()?&shader_:nullptr;
}
void SwitchFfpObservedUp::shutdown(DkQueue queue){
    if(code_&&queue)dkQueueWaitIdle(queue);
    if(code_)dkMemBlockDestroy(code_);
    code_=nullptr;shader_={};attempted_=false;
}
}
#endif
