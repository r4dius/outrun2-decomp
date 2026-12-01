// Draw-state variants of the specialised shaders (tools/generate_pc_spec_shaders.py, one per state
// of the draw catalogue, all loaded with the device): pixel programs with the alpha-test function,
// fog mode and stage texture kinds fixed, vertex programs writing only what their pixel shader
// reads, and the fixed-function cascade under a vertex shader with its stage states fixed. A state
// without a variant keeps the generic specialised shader (the same output: work/switch/shadertest).
#include "switch_d3d9.hpp"
#include "platform/pc_ffp_alpha_test.hpp"
#ifdef __SWITCH__
#include <cstring>
#include <algorithm>
#include <set>
#include <tuple>
namespace outrun::switch_runtime {
using namespace outrun::platform;
namespace {
enum Kind : std::uint32_t { KBuffer=1,KDecl,KVs,KPs,KTexture,KSurface };   // SwitchD3D9Device objects (switch_d3d9.cpp)
// {type, spec, a, b, path}: 0 a pixel program's sampled stages (a) and the inputs its generic /
// no-discard shaders read (b: generic | no-discard << 16); 1 a pixel variant for the state key a
// reading b; 2 a vertex variant writing only the outputs b; 3 constant vertex material flags b.
struct SpecVariantEntry { std::uint32_t type,spec,a,b;const char* path; };
const SpecVariantEntry SpecVariantTable[]={
#include "pc_spec_variants.inc"
};
struct FfpVariantEntry { std::uint32_t reads,count;std::uint32_t key[48];const char* path; };
const FfpVariantEntry FfpVariantTable[]={
#include "pc_ffp_variants.inc"
};
const FfpVariantEntry FfpUpVariantTable[]={
#include "pc_ffp_up_variants.inc"
};
const FfpVariantEntry FfpHotVariantTable[]={
#include "pc_ffp_hot_variants.inc"
};
const FfpVariantEntry FfpHotUpVariantTable[]={
#include "pc_ffp_hot_up_variants.inc"
};
}
void SwitchD3D9Device::spec_variant_paths(std::vector<const char*>& paths)const{
    for(const auto& e:SpecVariantTable)if(e.path)paths.push_back(e.path);
    for(const auto& e:FfpVariantTable)paths.push_back(e.path);
    for(const auto& e:FfpUpVariantTable)paths.push_back(e.path);
    for(const auto& e:FfpHotVariantTable)paths.push_back(e.path);
    for(const auto& e:FfpHotUpVariantTable)paths.push_back(e.path);
}
bool SwitchD3D9Device::load_spec_variants(std::string& error){
    for(const auto& e:SpecVariantTable){
        if(e.spec>=spec_.size())continue;
        auto& s=spec_[e.spec];
        if(e.type==0u){s.sampled=std::uint8_t(e.a);s.reads=std::uint16_t(e.b);s.reads_nd=std::uint16_t(e.b>>16);continue;}
        if(e.type==3u){s.material_flags=e.b;continue;}
        s.variants.push_back({e.type==1u?e.a:e.b,std::uint16_t(e.b),{}});
        const int usage=e.type==1u?pixel_uniform_slot(e.spec,e.a):-1;
        s.variants.back().usage_slot=usage>=0?std::uint16_t(usage):PixelUniformUnknown;
        if(!load_shader(s.variants.back().shader,e.path,error,usage))return false;
    }
    for(const auto& e:FfpVariantTable){
        ffp_variants_.push_back({std::vector<std::uint32_t>(e.key,e.key+e.count),std::uint16_t(e.reads),{}});
        if(!load_shader(ffp_variants_.back().shader,e.path,error))return false;
    }
    for(const auto& e:FfpUpVariantTable){
        ffp_up_variants_.push_back({std::vector<std::uint32_t>(e.key,e.key+e.count),std::uint16_t(e.reads),{}});
        if(!load_shader(ffp_up_variants_.back().shader,e.path,error))return false;
    }
    for(const auto& e:FfpHotVariantTable){
        ffp_hot_variants_.push_back({std::vector<std::uint32_t>(e.key,e.key+e.count),std::uint16_t(e.reads),{}});
        if(!load_shader(ffp_hot_variants_.back().shader,e.path,error))return false;
    }
    for(const auto& e:FfpHotUpVariantTable){
        ffp_hot_up_variants_.push_back({std::vector<std::uint32_t>(e.key,e.key+e.count),std::uint16_t(e.reads),{}});
        if(!load_shader(ffp_hot_up_variants_.back().shader,e.path,error))return false;
    }
    // Build lookup order once. Stable ordering preserves the first authored
    // variant if a catalogue contains duplicate keys.
    for(auto& s:spec_)std::stable_sort(s.variants.begin(),s.variants.end(),[](const auto& a,const auto& b){return a.key<b.key;});
    const auto less=[](const FfpVariant& a,const FfpVariant& b){
        return a.key.size()!=b.key.size()?a.key.size()<b.key.size():std::memcmp(a.key.data(),b.key.data(),a.key.size()*sizeof(std::uint32_t))<0;
    };
    std::stable_sort(ffp_variants_.begin(),ffp_variants_.end(),less);
    std::stable_sort(ffp_up_variants_.begin(),ffp_up_variants_.end(),less);
    return true;
}
// The state key of a pixel variant: alpha function (0 when the test cannot discard), fog mode
// (push_ps_fixed's fog_params.x), cube stages among those the program samples.
std::uint32_t SwitchD3D9Device::pixel_state_key(const Spec& s,bool tested){
    const std::uint32_t af=tested?render[d3d9::RS_ALPHAFUNC]:0u;
    const std::uint32_t fog=render[d3d9::RS_FOGENABLE]?(render[d3d9::RS_FOGTABLEMODE]?render[d3d9::RS_FOGTABLEMODE]:4u):0u;
    std::uint32_t cubes=0;
    for(unsigned k=0;k<4;++k)if(s.sampled>>k&1u){auto* t=object(textures[k]);if(t&&t->kind==KTexture&&t->cube)cubes|=1u<<k;}
    std::uint32_t key=(af&15u)|(fog>15u?15u:fog)<<4|cubes<<8;
    // The arcade marker outputs are constants of the vertex program, not properties
    // to rediscover for every covered pixel. Unrecognised programs retain the generic shader.
    auto* v=object(vertex_shader);
    if(v&&v->kind==KVs&&v->spec>=0&&vs_constants[0][3]==1.f){
        const auto flags=spec_[std::size_t(v->spec)].material_flags;
        if(flags!=~0u)key|=0x8000u|flags<<12;
    }
    if(g_gpu_phases&&colour_target_==BackBuffer&&!ui_layer_){
        static std::set<std::tuple<int,unsigned,std::uint32_t>> seen;
        const auto entry=std::make_tuple(v?v->spec:-1,unsigned(s.blobs.empty()?0:s.blobs.front()),key);
        if(seen.size()<120&&seen.insert(entry).second){
            std::printf("[material variant] vs=%d c0w=%g flags=%x key=%x hit=%u ps=",
                v?v->spec:-1,double(vs_constants[0][3]),v&&v->spec>=0?spec_[std::size_t(v->spec)].material_flags:~0u,key,s.variant(key)?1u:0u);
            for(auto b:s.blobs)std::printf("%u,",b);std::printf("\n");
        }
    }
    return key;
}
const SwitchD3D9Device::Spec::Variant* SwitchD3D9Device::Spec::variant(std::uint32_t key)const{
    const auto at=std::lower_bound(variants.begin(),variants.end(),key,[](const Variant& v,std::uint32_t k){return v.key<k;});
    return at!=variants.end()&&at->key==key?&*at:nullptr;
}
// The vertex program writing what the pixel shader reads (the generic one writes everything).
const DkShader* SwitchD3D9Device::spec_vertex_shader(const Spec& s,std::uint16_t reads)const{
    if(reads!=AllReads)if(const auto* v=s.variant(reads))return &v->shader;
    return &s.shader;
}
// SetPixelShader(NULL) under a vertex shader: the cascade variant of the stage states, if any.
unsigned SwitchD3D9Device::ffp_key(std::uint32_t key[48]){
    unsigned n=0;
    for(unsigned s=0;s<4;++s){
        const auto& t=stage[s];
        if(t[1]<=1u){key[n++]=t[1];break;}
        auto* tx=object(textures[s]);const std::uint32_t kind=tx&&tx->kind==KTexture?(tx->cube?2u:1u):0u;
        const std::uint32_t w[11]{t[1],t[2],t[3],t[4],t[5],t[6],t[26],t[27],t[28],t[11]&3u,kind};
        std::memcpy(key+n,w,sizeof w);n+=11u;
    }
    const std::uint32_t af=render[d3d9::RS_ALPHATESTENABLE]&&render[d3d9::RS_ALPHAFUNC]!=8u?render[d3d9::RS_ALPHAFUNC]:0u;
    key[n++]=render[d3d9::RS_SPECULARENABLE]?1u:0u;key[n++]=af;
    key[n++]=render[d3d9::RS_FOGENABLE]?(render[d3d9::RS_FOGTABLEMODE]?render[d3d9::RS_FOGTABLEMODE]:4u):0u;
    return n;
}
const DkShader* SwitchD3D9Device::ffp_hot_shader(bool up,const std::uint32_t* key,unsigned count,std::uint16_t* reads){
    // Only the alpha-function word may differ. The caller has proved that
    // the live alpha test cannot reject; every colour/fog/stage word matches.
    for(const auto& variant:up?ffp_hot_up_variants_:ffp_hot_variants_){
        if(variant.key.size()!=count||variant.key.back()!=key[count-1]||
           std::memcmp(variant.key.data(),key,(count-2)*sizeof key[0]))continue;
        if(reads)*reads=variant.reads;
        if(g_gpu_phases){++ffp_draws_[0];++ffp_draws_[3];}
        return &variant.shader;
    }
    return nullptr;
}
const DkShader* SwitchD3D9Device::ffp_vsin_shader(std::uint16_t& reads,bool* stages_live){
    if(stages_live)*stages_live=true;
    reads=AllReads;
    const bool early=g_pc_ffp_early&&diag_mode==0u&&
        !ffp_alpha_test_can_reject(render[d3d9::RS_ALPHATESTENABLE]!=0u,render[d3d9::RS_ALPHAFUNC],render[d3d9::RS_ALPHAREF]);
    const auto fallback=[&]()->const DkShader*{if(g_gpu_phases)++ffp_draws_[early?2u:1u];return early?&ffp_vsin_fs_nd_:&ffp_vsin_fs_;};
    if(ffp_variants_.empty()||diag_mode!=0u)return fallback();
    std::uint32_t key[48];const unsigned n=ffp_key(key);
    if(g_pc_ffp_hot&&early)if(const auto* hot=ffp_hot_shader(false,key,n,&reads)){
        if(stages_live)*stages_live=false;return hot;
    }
    const auto at=std::lower_bound(ffp_variants_.begin(),ffp_variants_.end(),n,[&](const FfpVariant& v,unsigned size){
        return v.key.size()!=size?v.key.size()<size:std::memcmp(v.key.data(),key,size*sizeof key[0])<0;
    });
    if(at!=ffp_variants_.end()&&at->key.size()==n&&!std::memcmp(at->key.data(),key,n*sizeof key[0])){if(g_gpu_phases)++ffp_draws_[0];reads=at->reads;return &at->shader;}
    trace_ffp_fallback(false,key,n);
    return fallback();
}
// DrawPrimitiveUP without shaders: the cascade variant of the stage state, if any.
const DkShader* SwitchD3D9Device::ffp_up_shader(bool* stages_live){
    if(stages_live)*stages_live=true;
    const bool early=g_pc_ffp_early&&diag_mode==0u&&
        !ffp_alpha_test_can_reject(render[d3d9::RS_ALPHATESTENABLE]!=0u,render[d3d9::RS_ALPHAFUNC],render[d3d9::RS_ALPHAREF]);
    const auto fallback=[&]()->const DkShader*{if(g_gpu_phases)++ffp_draws_[early?2u:1u];return early?&ffp_fs_nd_:&ffp_fs_;};
    if(ffp_up_variants_.empty()||diag_mode!=0u)return fallback();
    std::uint32_t key[48];const unsigned n=ffp_key(key);
    if(g_pc_ffp_hot&&early){
        if(const auto* hot=ffp_hot_shader(true,key,n,nullptr)){
            if(stages_live)*stages_live=false;return hot;
        }
        // These two untextured EXP2 states share an optional program. Keep the
        // existing MSAA/per-sample/early-test path unchanged on multisampled
        // targets. A failed lazy load leaves the ordinary lookup/fallback live.
        if(n==47u&&key[46]==2u)if(const auto* observed=ffp_observed_up_.select(device_,key,n,
            render[d3d9::RS_ALPHATESTENABLE]!=0u,render[d3d9::RS_ALPHAFUNC],render[d3d9::RS_ALPHAREF],
            colour_target_!=BackBuffer||fb_ms_==DkMsMode_1x)){
            if(stages_live)*stages_live=false;
            if(g_gpu_phases){++ffp_draws_[0];++ffp_draws_[3];}
            return observed;
        }
    }
    const auto at=std::lower_bound(ffp_up_variants_.begin(),ffp_up_variants_.end(),n,[&](const FfpVariant& v,unsigned size){
        return v.key.size()!=size?v.key.size()<size:std::memcmp(v.key.data(),key,size*sizeof key[0])<0;
    });
    if(at!=ffp_up_variants_.end()&&at->key.size()==n&&!std::memcmp(at->key.data(),key,n*sizeof key[0])){if(g_gpu_phases)++ffp_draws_[0];return &at->shader;}
    trace_ffp_fallback(true,key,n);
    return fallback();
}
void SwitchD3D9Device::trace_ffp_fallback(bool up,const std::uint32_t* key,unsigned count){
    if(!g_gpu_phases)return;
    // One line per distinct missing state; no per-draw vector allocation.
    std::uint64_t hash=14695981039346656037ull;
    for(unsigned i=0;i<count;++i){hash^=key[i];hash*=1099511628211ull;}
    hash^=std::uint64_t(up)|(std::uint64_t(ui_layer_)<<1)|(std::uint64_t(render[52]!=0u)<<2);
    static std::set<std::uint64_t> seen;
    if(seen.size()>=64u||!seen.insert(hash).second)return;
    std::printf("[ffp fallback] path=%s ui=%u stencil=%u alpha-ref=%u key=",up?"UP":"VS",unsigned(ui_layer_),unsigned(render[52]!=0u),render[d3d9::RS_ALPHAREF]&255u);
    for(unsigned i=0;i<count;++i)std::printf("%s%u",i?",":"",key[i]);
    std::printf("\n");
}
}
#endif
