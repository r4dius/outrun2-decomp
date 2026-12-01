#include "switch_world_early.hpp"
#if defined(__SWITCH__) && OR2_GAMEPLAY_DIAGNOSTICS
#include "platform/pc_world_readonly_early.hpp"
#include <cstdio>
#include <cstring>
#include <new>
#include <vector>
namespace outrun::switch_runtime {
namespace {
bool read_module(const char* path,std::vector<std::uint8_t>& bytes,std::string& error){
    if(!path){error="world early shader path";return false;}
    std::FILE* file=std::fopen(path,"rb");
    if(!file){error="world early shader missing";return false;}
    if(std::fseek(file,0,SEEK_END)){std::fclose(file);error="world early shader seek";return false;}
    const auto size=std::ftell(file);std::rewind(file);
    if(size<88||size>65536){std::fclose(file);error="world early shader size";return false;}
    try{bytes.resize(std::size_t(size));}catch(...){std::fclose(file);throw;}
    const bool read=std::fread(bytes.data(),1,bytes.size(),file)==bytes.size();std::fclose(file);
    if(!read||!platform::pc_world_early_module_valid(bytes.data(),bytes.size())){error="world early shader module";return false;}
    return true;
}
}
bool SwitchWorldEarly::initialize(DkDevice device,const std::array<const DkShader*,2>& sources,
                                  const std::array<const char*,2>& paths,std::string& error)noexcept{
    if(ready())return true;
    if(attempted_)return false;
    attempted_=true;
    DkMemBlock pending{};
    try{
        if(!sources[0]||!sources[1]||sources[0]==sources[1]){error="world early source identity";return false;}
        std::array<std::vector<std::uint8_t>,2> bytes;
        if(!read_module(paths[0],bytes[0],error)||!read_module(paths[1],bytes[1],error))return false;
        const auto at=(std::uint32_t(bytes[0].size())+DK_SHADER_CODE_ALIGNMENT-1u)&~(DK_SHADER_CODE_ALIGNMENT-1u);
        const auto end=at+std::uint32_t(bytes[1].size())+DK_SHADER_CODE_UNUSABLE_SIZE;
        const auto size=(end+DK_MEMBLOCK_ALIGNMENT-1u)&~(DK_MEMBLOCK_ALIGNMENT-1u);
        DkMemBlockMaker maker;dkMemBlockMakerDefaults(&maker,device,size);
        maker.flags=DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached|DkMemBlockFlags_Code;
        pending=dkMemBlockCreate(&maker);
        if(!pending){error="world early code allocation";return false;}
        auto* cpu=static_cast<std::uint8_t*>(dkMemBlockGetCpuAddr(pending));
        std::memcpy(cpu,bytes[0].data(),bytes[0].size());std::memcpy(cpu+at,bytes[1].data(),bytes[1].size());
        std::array<DkShader,2> shaders{};DkShaderMaker shader;
        dkShaderMakerDefaults(&shader,pending,0);dkShaderInitialize(&shaders[0],&shader);
        dkShaderMakerDefaults(&shader,pending,at);dkShaderInitialize(&shaders[1],&shader);
        sources_=sources;shaders_=shaders;code_=pending;return true;
    }catch(...){
        if(pending)dkMemBlockDestroy(pending);
        // Error text is optional: even its allocation must not break fallback.
        try{error="world early optional allocation";}catch(...){}
        return false;
    }
}
const DkShader* SwitchWorldEarly::select(const DkShader* original)const noexcept{
    if(code_&&original)for(unsigned i=0;i<sources_.size();++i)if(sources_[i]==original)return &shaders_[i];
    return original;
}
void SwitchWorldEarly::shutdown(DkQueue queue){
    sources_={};shaders_={};attempted_=false;
    if(code_&&queue)dkQueueWaitIdle(queue);
    if(code_)dkMemBlockDestroy(code_);
    code_=nullptr;
}
}
#endif
