// PRIVATE explicit specialized native VS ABI. Ordinary Spec modules are untouched.
#include "switch_d3d9.hpp"
#ifdef __SWITCH__
#include <algorithm>
#include <tuple>
namespace outrun::switch_runtime {
namespace {struct Entry {std::uint32_t spec,reads;const char* path;};const Entry modules[]{
#include "pc_native_vs96_modules.inc"
};}
void SwitchD3D9Device::native_vs96_paths(std::vector<const char*>& paths)const{
    for(const auto& e:modules)paths.push_back(e.path);
}
bool SwitchD3D9Device::load_native_vs96(std::string& error){
    native_vs96_modules_.reserve(std::size(modules));
    for(const auto& e:modules){
        if(e.spec>=spec_.size()||spec_[e.spec].kind!=0u){error="native VS96 module source identity";return false;}
        NativeVs96Module m;m.spec=e.spec;m.reads=std::uint16_t(e.reads);
        if(!load_shader(m.shader,e.path,error))return false;
        native_vs96_modules_.push_back(m);
    }
    std::stable_sort(native_vs96_modules_.begin(),native_vs96_modules_.end(),[](const auto& a,const auto& b){return std::tie(a.spec,a.reads)<std::tie(b.spec,b.reads);});
    return true;
}
const DkShader* SwitchD3D9Device::native_vs96_shader(std::int32_t spec,std::uint16_t reads)const noexcept{
    if(!native_vs96_||spec<0)return nullptr;
    const auto find=[&](std::uint16_t mask)->const DkShader*{
        const auto key=std::make_pair(std::uint32_t(spec),mask);
        const auto it=std::lower_bound(native_vs96_modules_.begin(),native_vs96_modules_.end(),key,[](const auto& a,const auto& b){return std::make_pair(a.spec,a.reads)<b;});
        return it!=native_vs96_modules_.end()&&it->spec==key.first&&it->reads==key.second?&it->shader:nullptr;
    };
    if(reads!=AllReads)if(const auto* selected=find(reads))return selected;
    return find(AllReads); // exact same output-mask fallback as ordinary spec_vertex_shader
}
}
#endif
