#include "gxm_psp.hpp"
#if OR2_VITA_OPT
#include "gxm_context.hpp"
#include "gl_display.hpp"
#include "system/perf.hpp"
#include <algorithm>
#include <cstring>
#include <map>
#include <stdexcept>
#include <tuple>
namespace outrun::vita_runtime {
namespace {
namespace psp=platform::psp;
void check(int result,const char* what){if(result<0)throw std::runtime_error(std::string("GXM PSP: ")+what+" ("+std::to_string(result)+")");}
unsigned spread(unsigned v){v&=65535;v=(v|v<<8)&0x00ff00ff;v=(v|v<<4)&0x0f0f0f0f;v=(v|v<<2)&0x33333333;return(v|v<<1)&0x55555555;}
void* alloc(std::size_t n,std::size_t a,bool video){auto* p=gxm::allocate(n,a,video);if(!p)throw std::runtime_error("GXM PSP: GPU memory exhausted");return p;}
struct Image {
    SceGxmTexture texture{};void* pixels{};void* palette{};unsigned levels{};
    Image()=default;Image(const Image&)=delete;Image& operator=(const Image&)=delete;
    Image(Image&& b)noexcept:texture(b.texture),pixels(b.pixels),palette(b.palette),levels(b.levels){b.pixels=b.palette=nullptr;}
    Image& operator=(Image&& b)noexcept{if(this!=&b){gxm::release_later(pixels);gxm::release_later(palette);texture=b.texture;pixels=b.pixels;palette=b.palette;levels=b.levels;b.pixels=b.palette=nullptr;}return *this;}
    ~Image(){gxm::release_later(pixels);gxm::release_later(palette);}
};
Image image(const psp::Texture& t){
    Image out;unsigned max_levels=1;for(auto n=std::min(t.width,t.height);n>1;n>>=1)++max_levels;
    out.levels=std::min(unsigned(t.levels.size()),max_levels);std::size_t bytes=0;
    for(unsigned i=0;i<out.levels;++i)bytes+=(std::size_t(t.levels[i].width)*t.levels[i].height*t.bits+7)/8;
    out.pixels=alloc(std::max<std::size_t>(bytes,64),SCE_GXM_TEXTURE_ALIGNMENT,true);std::memset(out.pixels,0,std::max<std::size_t>(bytes,64));
    out.palette=alloc(1024,64,true);std::memset(out.palette,0,1024);std::memcpy(out.palette,t.palette.data(),t.palette.size()*4);
    auto* dest=static_cast<std::uint8_t*>(out.pixels);
    for(unsigned l=0;l<out.levels;++l){const auto& level=t.levels[l];const unsigned side=std::min(level.width,level.height),mask=side-1,row=(level.width*t.bits+7)/8;
        for(unsigned y=0;y<level.height;++y)for(unsigned x=0;x<level.width;++x){
            const auto index=((spread(x&mask)<<1)|spread(y&mask))+(x/side+y/side)*side*side;
            if(t.bits==8)dest[index]=level.indices[std::size_t(y)*row+x];
            else{const auto v=(level.indices[std::size_t(y)*row+x/2]>>((x&1)*4))&15;dest[index/2]|=std::uint8_t(v<<((index&1)*4));}
        }dest+=(std::size_t(level.width)*level.height*t.bits+7)/8;
    }
    check(sceGxmTextureInitSwizzled(&out.texture,out.pixels,t.bits==4?SCE_GXM_TEXTURE_FORMAT_P4_ABGR:SCE_GXM_TEXTURE_FORMAT_P8_ABGR,t.width,t.height,out.levels),"palette texture init");
    check(sceGxmTextureSetPalette(&out.texture,out.palette),"palette address");return out;
}
// The GE's factors refer to the opposite colour for source/destination slots.
unsigned factor(unsigned v,bool source,unsigned fixed){
    switch(v){case 0:return source?SCE_GXM_BLEND_FACTOR_DST_COLOR:SCE_GXM_BLEND_FACTOR_SRC_COLOR;
    case 1:return source?SCE_GXM_BLEND_FACTOR_ONE_MINUS_DST_COLOR:SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
    case 2:return SCE_GXM_BLEND_FACTOR_SRC_ALPHA;case 3:return SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    case 4:return SCE_GXM_BLEND_FACTOR_DST_ALPHA;case 5:return SCE_GXM_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
    case 10:if(fixed==0)return SCE_GXM_BLEND_FACTOR_ZERO;if(fixed==0xffffff)return SCE_GXM_BLEND_FACTOR_ONE;
        throw std::runtime_error("GXM PSP: non-uniform fixed blend colour unsupported");
    default:throw std::runtime_error("GXM PSP: doubled alpha blend factor unsupported");}
}
unsigned blend_op(unsigned v){switch(v){case 0:return SCE_GXM_BLEND_FUNC_ADD;case 1:return SCE_GXM_BLEND_FUNC_SUBTRACT;case 2:return SCE_GXM_BLEND_FUNC_REVERSE_SUBTRACT;case 3:return SCE_GXM_BLEND_FUNC_MIN;case 4:return SCE_GXM_BLEND_FUNC_MAX;default:throw std::runtime_error("GXM PSP: absolute difference blend unsupported");}}
SceGxmDepthFunc depth(unsigned v){
    // PSP's viewport reverses depth (near = 65535, far = 0). These vertices use
    // the PC projection and share its depth buffer with the cars (near = 0).
    const SceGxmDepthFunc funcs[]{SCE_GXM_DEPTH_FUNC_NEVER,SCE_GXM_DEPTH_FUNC_ALWAYS,SCE_GXM_DEPTH_FUNC_EQUAL,SCE_GXM_DEPTH_FUNC_NOT_EQUAL,SCE_GXM_DEPTH_FUNC_GREATER,SCE_GXM_DEPTH_FUNC_GREATER_EQUAL,SCE_GXM_DEPTH_FUNC_LESS,SCE_GXM_DEPTH_FUNC_LESS_EQUAL};return funcs[v&7];
}
std::string vertex_source(const psp::Layout& l){
    std::string s="uniform float4 V[21];\nvoid main(float3 position";
    if(l.normal_type)s+=",float3 normal";if(l.uv_type)s+=",float2 uv";if(l.colour_type)s+=l.colour_type==7?",float4 colour":",float colour";
    s+=",out float4 o_position:POSITION,out float4 o_colour:COLOR0,out float3 o_uv:TEXCOORD0,out float o_fog:TEXCOORD1){\n";
    s+="float4 p=position.x*V[0]+position.y*V[1]+position.z*V[2]+V[3];o_fog=p.w;\n";
    s+="o_position=float4(p.x+V[18].x*p.w,-p.y+V[18].y*p.w,p.z+V[18].w*p.w,p.w);\n";
    s+=l.normal_type?"float3 n=normal*V[20].x; n=normalize(n.x*V[4].xyz+n.y*V[5].xyz+n.z*V[6].xyz);\n":"float3 n=float3(0,1,0);\n";
    s+="o_colour=float4(saturate(V[12].rgb+V[13].rgb*V[14].rgb*max(0.0,-dot(n,V[15].xyz))+V[19].rgb),V[13].a);\n";
    if(l.colour_type==7)s+="o_colour*=colour;\n";
    else if(l.colour_type){
        const unsigned r=l.colour_type==4?31: l.colour_type==5?31:15,g=l.colour_type==4?63:l.colour_type==5?31:15,b=l.colour_type==6?15:31;
        s+="float4 vc=float4(fmod(colour,"+std::to_string(r+1)+".0)/"+std::to_string(r)+".0,fmod(floor(colour/"+std::to_string(r+1)+".0),"+std::to_string(g+1)+".0)/"+std::to_string(g)+".0,fmod(floor(colour/"+std::to_string((r+1)*(g+1))+".0),"+std::to_string(b+1)+".0)/"+std::to_string(b)+".0,1.0);\n";
        if(l.colour_type==5)s+="vc.a=floor(colour/32768.0);\n";if(l.colour_type==6)s+="vc.a=floor(colour/4096.0)/15.0;\n";s+="o_colour*=vc;\n";
    }
    const std::string uv=l.uv_type?"uv":"float2(0.0,0.0)";
    s+="if(V[20].y>0.5){o_uv=(position.x*V[8]+position.y*V[9]+position.z*V[10]+V[11]).xyz;}else{o_uv=float3("+uv+"*V[16].xy+V[16].zw,1.0);}\n}\n";return s;
}
std::string fragment_source(unsigned alpha){
    std::string source=R"CG(
uniform sampler2D image;
uniform float4 F[5];
float4 main(float4 colour:COLOR0,float3 uv:TEXCOORD0,float fog:TEXCOORD1):COLOR{
    float4 t=tex2D(image,uv.xy/uv.z);float4 c=colour;
    if(F[0].x>0.5){
        if(F[0].y<0.5)c.rgb*=t.rgb;
        else if(F[0].y<1.5)c.rgb=lerp(c.rgb,t.rgb,t.a);
        else if(F[0].y<2.5)c.rgb=c.rgb*(1.0-t.rgb)+F[4].rgb*t.rgb;
        else if(F[0].y<3.5)c.rgb=t.rgb;
        else c.rgb+=t.rgb;
        if(F[0].z>0.5){if(F[0].y<0.5||F[0].y>3.5)c.a*=t.a;else if(F[0].y>2.5)c.a=t.a;}
        c.rgb*=F[0].w;
    }
    c.a*=F[1].w;
    float a=floor(saturate(c.a)*255.0+0.5),ref=F[1].y;
    ALPHA_TEST
    float f=saturate((F[2].y-fog)/max(0.00001,F[2].y-F[2].x));
    c.rgb=lerp(c.rgb,lerp(F[3].rgb,c.rgb,f),F[2].w);
    return saturate(c);
}
)CG";
    // Specialize the GE test instead of a chain of uniform-dependent discards.
    // This also avoids predicate-chain translation defects in Vita3K's USSE backend.
    const char* tests[]{"discard;","","if(a!=ref)discard;","if(a==ref)discard;",
        "if(a>=ref)discard;","if(a>ref)discard;","if(a<=ref)discard;","if(a<ref)discard;"};
    const auto at=source.find("ALPHA_TEST");source.replace(at,10,tests[alpha&7]);return source;
}
}
struct GxmPspRenderer::Impl {
    struct Program {gxm::Program vertex,fragment;SceGxmVertexProgram* vp{};const SceGxmProgramParameter *v{},*f{};int sampler{};std::map<std::tuple<unsigned,unsigned,unsigned,unsigned>,SceGxmFragmentProgram*> blends;};
    struct Bank {std::shared_ptr<const psp::Model> model;void* vertices{};std::vector<Image> textures;~Bank(){gxm::release_later(vertices);}};
    std::map<const psp::Model*,std::unique_ptr<Bank>> banks;
    std::map<std::uint64_t,Program> programs;std::map<unsigned,gxm::Program> fragments;std::uint16_t* indices{};Image white;
    Impl(){
        indices=static_cast<std::uint16_t*>(alloc(65536*2,16,false));for(unsigned i=0;i<65536;++i)indices[i]=std::uint16_t(i);
        psp::Texture t;t.width=t.height=8;t.bits=8;t.palette.resize(256,0xffffffff);t.levels.push_back({8,8,std::vector<std::uint8_t>(64)});white=image(t);
    }
    ~Impl(){for(auto& [key,p]:programs){for(auto& [b,fp]:p.blends)sceGxmShaderPatcherReleaseFragmentProgram(gxm::patcher(),fp);if(p.vp)sceGxmShaderPatcherReleaseVertexProgram(gxm::patcher(),p.vp);}gxm::release_later(indices);}
    Bank& bank(std::shared_ptr<const psp::Model> model){
        if(auto i=banks.find(model.get());i!=banks.end())return *i->second;
        auto b=std::make_unique<Bank>();b->model=model;b->vertices=alloc(model->vertices.size(),16,false);std::memcpy(b->vertices,model->vertices.data(),model->vertices.size());
        b->textures.reserve(model->textures.size());for(auto& t:model->textures)b->textures.push_back(image(t));
        auto& result=*b;banks.emplace(model.get(),std::move(b));return result;
    }
    Program& program(const psp::Layout& l,unsigned alpha){
        const auto key=std::uint64_t(l.type)|(std::uint64_t(alpha)<<32);
        if(auto i=programs.find(key);i!=programs.end())return i->second;
        if(l.morph_count>1)throw std::runtime_error("GXM PSP: morph shader unsupported");
        Program p;std::string error;if(!gxm::program(vertex_source(l),false,p.vertex,error))throw std::runtime_error("GXM PSP vertex: "+error);
        auto fragment=fragments.find(alpha);if(fragment==fragments.end()){
            gxm::Program compiled;if(!gxm::program(fragment_source(alpha),true,compiled,error))throw std::runtime_error("GXM PSP fragment: "+error);
            fragment=fragments.emplace(alpha,compiled).first;
        }p.fragment=fragment->second;
        auto resource=[&](const char* n){auto* a=gxm::parameter(p.vertex.gxp,n);if(!a)throw std::runtime_error(std::string("GXM PSP attribute ")+n);return std::uint16_t(sceGxmProgramParameterGetResourceIndex(a));};
        auto format=[](unsigned type,bool normal){return type==3?SCE_GXM_ATTRIBUTE_FORMAT_F32:type==2?(normal?SCE_GXM_ATTRIBUTE_FORMAT_S16N:SCE_GXM_ATTRIBUTE_FORMAT_U16N):(normal?SCE_GXM_ATTRIBUTE_FORMAT_S8N:SCE_GXM_ATTRIBUTE_FORMAT_U8N);};
        SceGxmVertexAttribute attrs[4]{};unsigned n=0;
        attrs[n++]={0,l.position,format(l.position_type,true),3,resource("position")};
        if(l.normal_type)attrs[n++]={0,l.normal,format(l.normal_type,true),3,resource("normal")};
        if(l.uv_type)attrs[n++]={0,l.uv,format(l.uv_type,false),2,resource("uv")};
        if(l.colour_type)attrs[n++]={0,l.colour,l.colour_type==7?SCE_GXM_ATTRIBUTE_FORMAT_U8N:SCE_GXM_ATTRIBUTE_FORMAT_U16,std::uint8_t(l.colour_type==7?4:1),resource("colour")};
        const SceGxmVertexStream stream{l.stride,SCE_GXM_INDEX_SOURCE_INDEX_16BIT};check(sceGxmShaderPatcherCreateVertexProgram(gxm::patcher(),p.vertex.id,attrs,n,&stream,1,&p.vp),"native vertex patch");
        p.v=gxm::parameter(p.vertex.gxp,"V");p.f=gxm::parameter(p.fragment.gxp,"F");auto* sampler=gxm::parameter(p.fragment.gxp,"image");p.sampler=int(sceGxmProgramParameterGetResourceIndex(sampler));
        return programs.emplace(key,std::move(p)).first->second;
    }
    void draw(const psp::Submission& s,unsigned width,unsigned height,float bias){
        auto& b=bank(s.model);const auto& object=s.model->objects.at(s.object);const auto& mesh=object.meshes.at(s.mesh);
        const auto& f=*s.frame;const auto wvp=psp::multiply(psp::multiply(s.world,f.view),f.projection);
        for(auto id:mesh.draws[s.pass]){const auto& d=s.model->draws[id];const auto& m=s.model->materials[d.material];
            if(m.alpha_enabled&&(m.alpha_test&7u)==0u)continue;
            auto& p=program(d.layout,m.alpha_enabled?m.alpha_test&7u:1u);
            const auto mask=f.colour_write;const bool fade=s.opacity<0.99999f&&!m.blended,blended=m.blended||fade;
            const auto operation=fade?0x32u:m.blend;
            const auto blendkey=std::make_tuple(unsigned(blended),operation,mask,unsigned(m.alpha_mask));auto it=p.blends.find(blendkey);
            if(it==p.blends.end()){
                SceGxmBlendInfo blend{};blend.colorMask=((mask&1)?SCE_GXM_COLOR_MASK_R:0)|((mask&2)?SCE_GXM_COLOR_MASK_G:0)|((mask&4)?SCE_GXM_COLOR_MASK_B:0)|((mask&8)?SCE_GXM_COLOR_MASK_A:0);
                blend.colorFunc=blended?blend_op((operation>>8)&7):SCE_GXM_BLEND_FUNC_NONE;blend.alphaFunc=SCE_GXM_BLEND_FUNC_NONE;
                blend.colorSrc=blended?factor(operation&15,true,m.blend_src_fix):SCE_GXM_BLEND_FACTOR_ONE;
                blend.colorDst=blended?factor((operation>>4)&15,false,m.blend_dst_fix):SCE_GXM_BLEND_FACTOR_ZERO;
                blend.alphaSrc=SCE_GXM_BLEND_FACTOR_ONE;blend.alphaDst=SCE_GXM_BLEND_FACTOR_ZERO;
                SceGxmFragmentProgram* fp=nullptr;check(sceGxmShaderPatcherCreateFragmentProgram(gxm::patcher(),p.fragment.id,SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,SCE_GXM_MULTISAMPLE_NONE,&blend,p.vertex.gxp,&fp),"native fragment patch");it=p.blends.emplace(blendkey,fp).first;
            }
            auto* c=gxm::context();sceGxmSetVertexProgram(c,p.vp);sceGxmSetFragmentProgram(c,it->second);
            const auto df=m.depth_enabled?depth(m.depth_test):SCE_GXM_DEPTH_FUNC_ALWAYS;sceGxmSetFrontDepthFunc(c,df);sceGxmSetBackDepthFunc(c,df);
            const auto write=f.z_write&&!m.depth_mask?SCE_GXM_DEPTH_WRITE_ENABLED:SCE_GXM_DEPTH_WRITE_DISABLED;sceGxmSetFrontDepthWriteEnable(c,write);sceGxmSetBackDepthWriteEnable(c,write);
            // The shared viewport is flipped vertically; preserve the D3D/GE face convention.
            sceGxmSetCullMode(c,m.cull_enabled?((m.front_face^unsigned(s.flags&1))?SCE_GXM_CULL_CCW:SCE_GXM_CULL_CW):SCE_GXM_CULL_NONE);
            float v[21][4]{};std::memcpy(v,wvp.data(),64);std::memcpy(v+4,s.world.data(),64);
            const auto projection=m.runtime_projection?psp::multiply(psp::multiply(s.world,f.view),f.texture_projection):m.texture_matrix;std::memcpy(v+8,projection.data(),64);
            for(unsigned k=0;k<4;++k){v[12][k]=f.ambient[k]*m.ambient[k];v[13][k]=m.diffuse[k];v[14][k]=f.light_colour[k];v[15][k]=f.light_direction[k];v[19][k]=m.emissive[k];}
            const float correction=d.layout.uv_type==1?255.f/128.f:d.layout.uv_type==2?65535.f/32768.f:1.f;
            v[16][0]=m.uv[0]*correction;v[16][1]=m.uv[1]*correction;v[16][2]=m.uv[2];v[16][3]=m.uv[3];
            v[18][0]=1.f/width;v[18][1]=1.f/height;v[18][3]=bias;v[20][0]=m.reverse_normals?-1.f:1.f;v[20][1]=float((m.texture_mapping&3)==1);
            void* buffer=nullptr;check(sceGxmReserveVertexDefaultUniformBuffer(c,&buffer),"vertex uniforms");check(sceGxmSetUniformDataF(buffer,p.v,0,84,&v[0][0]),"vertex uniform write");
            float frag[5][4]{};frag[0][0]=m.textured?1.f:0.f;frag[0][1]=float(m.texture_function&7);frag[0][2]=float((m.texture_function>>8)&1);frag[0][3]=(m.texture_function&65536)?2.f:1.f;
            frag[1][0]=m.alpha_enabled?float(m.alpha_test&7):1.f;frag[1][1]=float((m.alpha_test>>8)&255);frag[1][3]=s.opacity;
            std::memcpy(frag+2,f.fog.data(),16);std::memcpy(frag+3,f.fog_colour.data(),16);for(unsigned k=0;k<3;++k)frag[4][k]=float((m.environment_colour>>(k*8))&255)/255.f;
            check(sceGxmReserveFragmentDefaultUniformBuffer(c,&buffer),"fragment uniforms");check(sceGxmSetUniformDataF(buffer,p.f,0,20,&frag[0][0]),"fragment uniform write");
            const auto& img=m.textured&&m.texture>=0?b.textures.at(unsigned(m.texture)):white;auto texture=img.texture;
            sceGxmTextureSetUAddrMode(&texture,(m.texture_wrap&1)?SCE_GXM_TEXTURE_ADDR_CLAMP:SCE_GXM_TEXTURE_ADDR_REPEAT);sceGxmTextureSetVAddrMode(&texture,(m.texture_wrap&256)?SCE_GXM_TEXTURE_ADDR_CLAMP:SCE_GXM_TEXTURE_ADDR_REPEAT);
            sceGxmTextureSetMinFilter(&texture,(m.texture_filter&1)?SCE_GXM_TEXTURE_FILTER_LINEAR:SCE_GXM_TEXTURE_FILTER_POINT);sceGxmTextureSetMagFilter(&texture,(m.texture_filter&256)?SCE_GXM_TEXTURE_FILTER_LINEAR:SCE_GXM_TEXTURE_FILTER_POINT);
            sceGxmTextureSetMipFilter(&texture,img.levels>1&&(m.texture_filter&4)?SCE_GXM_TEXTURE_MIP_FILTER_ENABLED:SCE_GXM_TEXTURE_MIP_FILTER_DISABLED);
            check(sceGxmSetFragmentTexture(c,unsigned(p.sampler),&texture),"native texture bind");check(sceGxmSetVertexStream(c,0,static_cast<const std::uint8_t*>(b.vertices)+d.vertex_offset),"native vertex bind");
            const auto primitive=d.primitive==3?SCE_GXM_PRIMITIVE_TRIANGLES:d.primitive==4?SCE_GXM_PRIMITIVE_TRIANGLE_STRIP:SCE_GXM_PRIMITIVE_TRIANGLE_FAN;
            check(sceGxmDraw(c,primitive,SCE_GXM_INDEX_FORMAT_U16,indices,d.vertices),"native draw");
        }
    }
};
GxmPspRenderer::GxmPspRenderer():impl_(std::make_unique<Impl>()){}
GxmPspRenderer::~GxmPspRenderer()=default;
void GxmPspRenderer::draw(const std::vector<psp::Submission>& batch,unsigned w,unsigned h,float bias){OR2_PERF_ZONE("PSP native GXM batch");for(const auto& s:batch)impl_->draw(s,w,h,bias);}
}
#endif
