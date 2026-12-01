#pragma once
#include "render/fixed_transforms.hpp"
#include "platform/pc_effect_lighting.hpp"
// Direct3D 9 pipeline state as the PC device keeps it (Get* returns what was
// Set, starting from the documented D3D9 defaults), shared by the device
// backends (software reference renderer, deko3d).
#include "platform/pc_d3d9.hpp"
#include "platform/pc_render_selectors.hpp"
#include "platform/port_bench.hpp"
#include <array>
#include <cstdio>
#include <algorithm>
#include <string>
#include <map>
#include <cmath>
#include <stdexcept>
#include <vector>
#include <cstring>
namespace outrun::platform {
// State tracking part of a device: every Get/Set of the interface.
class PcD3D9StateDevice:public PcD3D9Device {
public:
    void diagnostic_draw_bindings(){
        if constexpr(gameplay_diag::Built){
            if(!gameplay_diag::track_resources.load()||gameplay_diag::draw_depth!=1||gameplay_diag::replay_depth||!gameplay_diag::race_mode(gameplay_diag::mode.load()))return;
            std::array<std::uint32_t,24> handles{};unsigned n=0;
            for(auto handle:textures)handles[n++]=handle;
            for(const auto& stream:streams)handles[n++]=stream.buffer;
            handles[n++]=indices;handles[n++]=declaration;handles[n++]=vertex_shader;handles[n++]=pixel_shader;
            std::sort(handles.begin(),handles.end());
            auto& use=gameplay_diag::resource_bindings();std::uint32_t previous=0;
            for(auto handle:handles)if(handle&&handle!=previous){++use[handle];previous=handle;}
        }
    }

    const PcD3D9StateDevice* state_mirror()const override{return this;}
    PcD3D9StateDevice(){reset_state();}
    void reset_state(){
        render.fill(0);
        auto rs=[&](std::uint32_t s,std::uint32_t v){render[s]=v;};
        using namespace d3d9;
        rs(RS_ZENABLE,1);rs(RS_FILLMODE,3);rs(RS_SHADEMODE,2);rs(RS_ZWRITEENABLE,1);rs(RS_LASTPIXEL,1);
        rs(RS_SRCBLEND,2);rs(RS_DESTBLEND,1);rs(RS_CULLMODE,CULL_CCW);rs(RS_ZFUNC,CMP_LESSEQUAL);rs(RS_ALPHAFUNC,CMP_ALWAYS);
        rs(RS_FOGEND,u(1.f));rs(RS_FOGDENSITY,u(1.f));rs(RS_TEXTUREFACTOR,0xffffffffu);rs(RS_CLIPPING,1);rs(RS_LIGHTING,1);
        rs(RS_COLORVERTEX,1);rs(RS_LOCALVIEWER,1);rs(RS_COLORWRITEENABLE,0xf);rs(RS_BLENDOP,1);
        rs(RS_SRCBLENDALPHA,2);rs(RS_DESTBLENDALPHA,1);rs(RS_BLENDOPALPHA,1);rs(193,0xffffffffu);   // BLENDFACTOR
        rs(58,0xffffffffu);/*STENCILMASK*/rs(59,0xffffffffu);/*STENCILWRITEMASK*/rs(56,CMP_ALWAYS);/*STENCILFUNC*/
        rs(53,1);rs(54,1);rs(55,1); // STENCILFAIL/ZFAIL/PASS = KEEP
        rs(190,0xf);rs(191,0xf);rs(192,0xf);rs(193,0xffffffffu); // COLORWRITEENABLE1..3, BLENDFACTOR
        rs(145,1);rs(146,2);                                    // DIFFUSE/SPECULARMATERIALSOURCE = COLOR1/COLOR2
        lights={};light_on.fill(0);material.fill(0.f);vertex_lighting_={};
        for(auto& light:vertex_lighting_.lights)light.kind=render::typed::LightKind::Point;
        for(auto& s:sampler){s.fill(0);s[SAMP_ADDRESSU]=1;s[SAMP_ADDRESSV]=1;s[SAMP_ADDRESSW]=1;
            s[SAMP_MAGFILTER]=1;s[SAMP_MINFILTER]=1;s[SAMP_MAXANISOTROPY]=1;}
        for(unsigned k=0;k<stage.size();++k){stage[k].fill(0);stage[k][1]=k==0?4:1;stage[k][4]=k==0?4:1;stage[k][11]=k;
            stage[k][2]=2;stage[k][3]=1;stage[k][5]=2;stage[k][6]=1;} // COLOROP/ARG1/ARG2, ALPHAOP/ARG1/ARG2, TEXCOORDINDEX
        textures.fill(0);streams={};indices=0;declaration=0;vertex_shader=0;pixel_shader=0;
        for(auto& c:vs_constants)c.fill(0.f);for(auto& c:ps_constants)c.fill(0.f);
        vs_dirty_lo=0u;vs_dirty_hi=256u;
    }
    std::uint32_t get_render_state(std::uint32_t s)override{return s<render.size()?render[s]:0u;}
    void set_render_state(std::uint32_t s,std::uint32_t v)override{if(s<render.size())render[s]=v;}
    std::uint32_t get_texture(std::uint32_t s)override{if(s>=textures.size())return 0;if(textures[s])add_ref(textures[s]);return textures[s];}
    void set_texture(std::uint32_t s,std::uint32_t t)override{if(s<textures.size())textures[s]=pc_texture_redirect(t);}
    std::uint32_t get_texture_stage_state(std::uint32_t s,std::uint32_t t)override{return s<stage.size()&&t<stage[0].size()?stage[s][t]:0u;}
    void set_texture_stage_state(std::uint32_t s,std::uint32_t t,std::uint32_t v)override{if(s<stage.size()&&t<stage[0].size())stage[s][t]=v;}
    std::uint32_t get_sampler_state(std::uint32_t s,std::uint32_t t)override{return s<sampler.size()&&t<sampler[0].size()?sampler[s][t]:0u;}
    void set_sampler_state(std::uint32_t s,std::uint32_t t,std::uint32_t v)override{if(s<sampler.size()&&t<sampler[0].size())sampler[s][t]=v;}
    void set_vertex_declaration(std::uint32_t d)override{declaration=d;}
    void set_vertex_shader(std::uint32_t s)override{vertex_shader=s;}
    void set_pixel_shader(std::uint32_t s)override{pixel_shader=s;}
    void set_stream_source(std::uint32_t s,std::uint32_t b,std::uint32_t o,std::uint32_t st)override{if(s<streams.size())streams[s]={b,o,st};}
    void set_indices(std::uint32_t b)override{indices=b;}
    void set_vertex_shader_constant_f(std::uint32_t start,const float* d,std::uint32_t n)override{
        // Port: only registers whose value changes widen the upload range (xbox_lighting sets the same
        // light colours for every material).
        for(std::uint32_t k=0;k<n&&start+k<vs_constants.size();++k){
            if(!g_bench_legacy&&!std::memcmp(vs_constants[start+k].data(),d+k*4,16))continue;
            std::memcpy(vs_constants[start+k].data(),d+k*4,16);
            vs_dirty_lo=std::min(vs_dirty_lo,start+k);vs_dirty_hi=std::max(vs_dirty_hi,start+k+1u);}}
    void set_pixel_shader_constant_f(std::uint32_t start,const float* d,std::uint32_t n)override{
        for(std::uint32_t k=0;k<n&&start+k<ps_constants.size();++k)std::memcpy(ps_constants[start+k].data(),d+k*4,16);}
    // Compatibility queries keep the original words. The vertex evaluator
    // consumes the same typed lights and material as the native effects.
    void set_light(std::uint32_t i,const std::uint32_t* words)override{
        if(i>=lights.size())return;
        std::copy_n(words,26,lights[i].begin());
        vertex_lighting_.lights[i]=pc_effect_light(words,light_on[i]!=0u);
    }
    void light_enable(std::uint32_t i,std::uint32_t on)override{
        if(i>=light_on.size())return;
        light_on[i]=on;
        vertex_lighting_.lights[i].enabled=on!=0u;
    }
    void set_material(const float values[17])override{
        std::copy_n(values,17,material.begin());
        vertex_lighting_.material=pc_effect_material(values);
    }
    std::array<std::array<std::uint32_t,26>,8> lights{};
    std::array<std::uint32_t,8> light_on{};
    std::array<float,17> material{};

    void ffp_light(const float pos[3],const float normal[3],const float* vertex_diffuse,const float* vertex_specular,
                   float diffuse_out[4],float specular_out[4])const{
        vertex_lighting_.shade(transform_view,render::multiply_row_matrices(transform_world,transform_view),
                               pc_effect_lighting_options(render),pos,normal,vertex_diffuse,vertex_specular,diffuse_out,specular_out);
    }
private:
    render::VertexLighting vertex_lighting_;
public:
    // DrawIndexedPrimitiveUP by expansion: the indexed vertices are lit
    // when D3DRS_LIGHTING is enabled, using a zero normal if absent, then
    // drawn without lighting through draw_primitive_up (lists and strips).
    void draw_indexed_primitive_up(std::uint32_t type,std::uint32_t,std::uint32_t,std::uint32_t count,const void* indices,
        std::uint32_t index_format,const void* data,std::uint32_t stride)override{
        if(!count||!indices||!data)return;
        std::size_t total=0;
        switch(type){case 4:total=std::size_t(count)*3;break;case 5:case 6:total=std::size_t(count)+2;break;
            default:throw std::runtime_error("DrawIndexedPrimitiveUP: unsupported primitive type");}
        const std::uint32_t fvf=fvf_;
        if((fvf&0x400eu)!=0x002u)throw std::runtime_error("DrawIndexedPrimitiveUP: only the XYZ fixed-function FVFs are supported");
        const bool has_normal=(fvf&0x010u)!=0u,lit=!vertex_shader&&render[d3d9::RS_LIGHTING]!=0u;
        std::size_t off=12;const std::size_t normal_at=has_normal?off:0;if(has_normal)off+=12;if(fvf&0x020u)off+=4;
        const std::size_t diffuse_at=off;if(fvf&0x040u)off+=4;
        const std::size_t specular_at=off;if(fvf&0x080u)off+=4;
        const std::size_t tex_bytes=stride>off?stride-off:0;
        const std::uint32_t out_fvf=(fvf&~0x030u)|0x0c0u;          // no normal / psize, diffuse + specular present
        const std::size_t out_stride=12+8+tex_bytes;
        std::vector<std::uint8_t> out(total*out_stride);
        const auto* v=static_cast<const std::uint8_t*>(data);
        auto rd=[](const std::uint8_t* q){float x;std::memcpy(&x,q,4);return x;};
        auto colour=[](const std::uint8_t* q,float c[4]){c[0]=q[2]/255.f;c[1]=q[1]/255.f;c[2]=q[0]/255.f;c[3]=q[3]/255.f;};
        auto pack=[](const float c[4]){auto b=[](float x){x=x<0.f?0.f:x>1.f?1.f:x;return std::uint32_t(x*255.f+0.5f);};
            return (b(c[3])<<24)|(b(c[0])<<16)|(b(c[1])<<8)|b(c[2]);};
        for(std::size_t i=0;i<total;++i){
            const std::uint32_t index=index_format==0x66u?static_cast<const std::uint32_t*>(indices)[i]:static_cast<const std::uint16_t*>(indices)[i];
            const std::uint8_t* q=v+std::size_t(index)*stride;
            std::uint8_t* o=out.data()+i*out_stride;
            std::memcpy(o,q,12);
            float d[4]{1,1,1,1},s[4]{0,0,0,1};
            if(fvf&0x040u)colour(q+diffuse_at,d);
            if(fvf&0x080u)colour(q+specular_at,s);
            if(lit){
                const float pos[3]{rd(q),rd(q+4),rd(q+8)},nrm[3]{has_normal?rd(q+normal_at):0.f,
                    has_normal?rd(q+normal_at+4):0.f,has_normal?rd(q+normal_at+8):0.f};
                float ld[4],ls[4];ffp_light(pos,nrm,(fvf&0x040u)?d:nullptr,(fvf&0x080u)?s:nullptr,ld,ls);
                std::memcpy(d,ld,sizeof d);std::memcpy(s,ls,sizeof s);
            }
            const std::uint32_t dc=pack(d),sc=pack(s);
            std::memcpy(o+12,&dc,4);std::memcpy(o+16,&sc,4);
            std::memcpy(o+20,q+off,tex_bytes);
        }
        const std::uint32_t saved=fvf_;
        set_fvf(out_fvf);
        const std::uint32_t lighting=render[d3d9::RS_LIGHTING];
        render[d3d9::RS_LIGHTING]=0;
        draw_primitive_up(type,count,out.data(),std::uint32_t(out_stride));
        render[d3d9::RS_LIGHTING]=lighting;
        set_fvf(saved);
    }
    PcD3D9PipelineBindings pipeline_bindings()const override{return {vertex_shader,pixel_shader,declaration,fvf_};}
    void set_fvf(std::uint32_t v)override{fvf_=v;}
    std::uint32_t fvf_{};
    // Diagnostics: DrawIndexedPrimitive primitive counts per render-state
    // combination (cull, z enable/write/func, alpha test func/ref, blend
    // src/dst, colour write, stencil).
    // Keyed by the raw state words (formatted only in the summary); the
    // previous draw's entry is reused while the state does not change.
    using DipKey=std::array<std::uint32_t,12>;
    struct DipMemo {
        DipKey key{};
        std::uint64_t* count{};
        DipMemo()=default;
        // A cached node belongs to one census. State snapshots retain the
        // counts through the map copy, never a pointer into another map.
        DipMemo(const DipMemo&)noexcept{}
        DipMemo& operator=(const DipMemo&)noexcept{reset();return *this;}
        DipMemo(DipMemo&& other)noexcept{other.reset();}
        DipMemo& operator=(DipMemo&& other)noexcept{reset();other.reset();return *this;}
        void reset()noexcept{count=nullptr;}
    };
    // Reset the memo before map assignment, including an allocation failure.
    DipMemo dip_memo_;
    std::map<DipKey,std::uint64_t> dip_states;
    void note_dip_state(std::uint32_t prims){
        const DipKey k{render[22],render[7],render[14],render[23],render[15],render[25],render[24]&0xffu,render[27],render[19],render[20],render[168],render[52]};
        if(!dip_memo_.count||k!=dip_memo_.key){auto* next=&dip_states[k];dip_memo_.key=k;dip_memo_.count=next;}
        *dip_memo_.count+=prims;}
    std::string dip_state_summary(unsigned top=10)const{
        std::vector<std::pair<std::uint64_t,std::string>> v;
        for(const auto& [k,n]:dip_states){char t[96];
            std::snprintf(t,sizeof t,"cull%u z%u%u f%u at%u/%u/%02x bl%u:%u/%u cw%x st%u",k[0],k[1],k[2],k[3],k[4],k[5],k[6],k[7],k[8],k[9],k[10],k[11]);
            v.push_back({n,t});}
        std::sort(v.begin(),v.end(),[](const auto& a,const auto& b){return a.first>b.first;});
        std::string out;for(unsigned i=0;i<v.size()&&i<top;++i)out+=" {"+v[i].second+" p="+std::to_string(v[i].first)+"}";
        return out;}
    // Reference counting of textures handed out by GetTexture.
    void add_ref(std::uint32_t)override{}
    struct Stream { std::uint32_t buffer{},offset{},stride{}; };
    std::array<std::uint32_t,256> render{};
    std::array<std::array<std::uint32_t,14>,16> sampler{};
    std::array<std::array<std::uint32_t,33>,8> stage{};
    // Fixed-function transforms (SetTransform): world, view, projection.
    std::array<float,16> transform_world{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1},transform_view=transform_world,transform_proj=transform_world;
    void set_transform(std::uint32_t state,const float m[16])override{
        auto* t=state==0x100u?&transform_world:state==2u?&transform_view:state==3u?&transform_proj:nullptr;
        if(t)for(unsigned k=0;k<16;++k)(*t)[k]=m[k];}
    // world * view * projection (row vectors), the fixed-function vertex transform.
    std::array<float,16> transform_wvp()const{
        return render::multiply_row_matrices(render::multiply_row_matrices(transform_world,transform_view),transform_proj);
    }
    std::array<std::uint32_t,16> textures{};
    std::array<Stream,4> streams{};
    std::uint32_t indices{},declaration{},vertex_shader{},pixel_shader{};
    std::array<std::array<float,4>,256> vs_constants{};
    // Registers [lo, hi) set since the backend last uploaded them.
    std::uint32_t vs_dirty_lo{0u},vs_dirty_hi{256u};
    std::array<std::array<float,4>,8> ps_constants{};
};
}
