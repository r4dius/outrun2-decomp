// Independent equations of the original bound ps_glow_extract program.
#include "platform/pc_shader_programs.hpp"
#include "platform/pc_vertex_shader_setup.hpp"
#include "enhancements/arcade_glow.hpp"
#include "enhancements/sun_profile.hpp"
#include "enhancements/sky_glow.hpp"
#include "enhancements/tweaks.hpp"
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <exception>
#include <fstream>
#include <iterator>
using namespace outrun::platform;
using namespace outrun::platform::pc_shader;
int main(int argc,char** argv){try{
    const bool before=argc>1&&std::string(argv[1])=="--pc-before";
    {
        using namespace outrun::enhancements;
        const bool models=tweak_on(Tweak::ArcadeModels);
        const auto saved=glow_quality();
        struct Case {unsigned width,height;SkyGlowTarget high,very_high;};
        for(const auto& test:{Case{1280,720,{320,180},{640,360}},
                              Case{1920,1080,{480,270},{960,540}},
                              Case{3840,2160,{960,540},{1920,1080}}})
            for(bool arcade:{false,true})for(auto quality:{GlowQuality::Low,GlowQuality::Medium,GlowQuality::High,GlowQuality::VeryHigh}){
                set_tweak(Tweak::ArcadeModels,arcade);
                const auto target=sky_glow_target_for_extent(test.width,test.height,quality);
                const auto expected=quality==GlowQuality::Low?SkyGlowTarget{200,120}:
                    quality==GlowQuality::Medium?SkyGlowTarget{400,240}:
                    quality==GlowQuality::High?test.high:test.very_high;
                if(target.width!=expected.width||target.height!=expected.height)
                    throw std::runtime_error("Common bloom quality must follow output resolution in either model profile");
            }
        for(auto quality:{GlowQuality::Low,GlowQuality::Medium,GlowQuality::High,GlowQuality::VeryHigh,GlowQuality::High}){
            set_glow_quality(quality);const auto target=sky_glow_target();
            if(sky_glow_target_stale())throw std::runtime_error("New bloom targets remain stale");
            const auto next=quality==GlowQuality::Low?GlowQuality::High:GlowQuality::Low;
            set_glow_quality(next);
            if(!sky_glow_target_stale())throw std::runtime_error("Live quality changes must rebuild the bloom targets and reduction path");
            const auto reduce=sky_glow_reduce(target);
            if(reduce.width!=target.width*2||reduce.height!=target.height*2)
                throw std::runtime_error("Filtered bloom reduction must use the correct intermediate extent");
        }
        set_tweak(Tweak::ArcadeModels,models);set_glow_quality(saved);
    }
    const auto tokens=pc_shader_tokens(before?0x622348u:0x7f000120u);PcShaderProgram program;
    if(!pc_shader_split(tokens.data(),program))return 2;
    std::mt19937 rng(0x381);unsigned checks=0;
    auto random=[&]{return float(rng()%10000u)/10000.f;};
    for(unsigned i=0;i<4096;++i){
        V4 image{random(),random(),random(),random()};
        std::array<V4,8> c{};c[0]={random(),random(),random(),1};c[1]={random(),random(),random(),1};c[2]={random()*.25f,random()*.25f,random()*.25f,0};
        PsSampling io;io.sample=[&](int,const V4&){return image;};Ps11State actual;actual.io=&io;actual.PC=c.data();pc_shader_run_ps11(program,actual);
        float direction=0;for(unsigned j=0;j<3;++j)direction+=(image.w*(2*image[j]-1)-(2*c[0][j]-1))*(2*c[1][j]-1);
        const bool selected=direction*2>=0;
        for(unsigned j=0;j<4;++j){
            const float expected=j==3?(selected?1.f:0.f):(selected?image[j]:0.f)-(1-std::clamp((image.w-c[2][j])*4,0.f,1.f));
            ++checks;if(std::fabs(actual.R[0][j]-expected)>2e-6f){std::fprintf(stderr,"FAIL arcade bright-pass case %u channel %u: %.9g vs %.9g\n",i,j,actual.R[0][j],expected);return 1;}
        }
    }
    std::printf("arcade_glow: %u independent original-equation component checks\n",checks);
    for(unsigned scale:{1u,2u,3u,4u})for(unsigned pixels=0;pixels<=24000;pixels+=137){
        const auto value=outrun::enhancements::arcade_sun_visibility(pixels*scale*scale,800*scale,480*scale);
        if(std::fabs(value-std::min(float(pixels)/12000.f,1.f))>1e-6f)throw std::runtime_error("Arcade sun coverage changes with render resolution");
    }
    // Independent original opaque-HDR equation. PC/Tweaks retains its
    // continuous multiply; arcade performs the threshold before exposure.
    for(bool ps14:{false,true})for(bool arcade:{false,true}){
        std::vector<std::uint32_t> code{ps14?0xffff0104u:0xffff0101u};
        outrun::enhancements::sky_glow_exposure_fragment(code,ps14,arcade);code.push_back(0xffffu);
        PcShaderProgram hdr;if(!pc_shader_split(code.data(),hdr)||!hdr.exposure_alpha)
            throw std::runtime_error("HDR fragment must split and retain exposure metadata");
        for(float alpha:{0.f,.1f,.499999f,.5f,.500001f,.75f,1.f})for(float exposure:{0.f,1.f/255.f,95.f/255.f,254.f/255.f,1.f}){
            std::array<V4,8> c{};c[7].w=exposure;
            const V4 input{.13f,.27f,.83f,alpha};V4 actual{};
            if(ps14){Ps14State state;state.PC=c.data();state.R[4]=input;pc_shader_run_ps14(hdr,state);actual=state.R[4];}
            else{Ps11State state;state.PC=c.data();state.R[0]=input;pc_shader_run_ps11(hdr,state);actual=state.R[0];}
            const float expected=arcade?(alpha>=.5f?exposure:0.f):alpha*exposure;
            if(actual.x!=input.x||actual.y!=input.y||actual.z!=input.z||std::abs(actual.w-expected)>1e-7f)
                throw std::runtime_error("Opaque HDR must preserve RGB and match original alpha");
        }
    }
    if(outrun::enhancements::arcade_sun_visibility(12000,0,0)!=0)throw std::runtime_error("Invalid sun viewport");
    if(argc>1&&!before){
        std::ifstream input(argv[1],std::ios::binary);
        const std::vector<unsigned char> elf{std::istreambuf_iterator<char>(input),{}};
        auto word=[&](std::size_t off,unsigned n=4){if(off+n>elf.size())throw std::runtime_error("Original ELF truncated");unsigned v=0;for(unsigned i=0;i<n;++i)v|=unsigned(elf[off+i])<<(8*i);return v;};
        if(word(0)!=0x464c457fu)throw std::runtime_error("Expected original arcade ELF");
        unsigned base=0;const auto ph=word(28),size=word(42,2),count=word(44,2);
        for(unsigned i=0;i<count;++i){const auto p=ph+i*size,v=word(p+8);if(word(p)==1&&v<=0x81e0d80u&&0x81e0d80u+2040<=v+word(p+16))base=word(p+4)+0x81e0d80u-v;}
        if(!base)throw std::runtime_error("Original glow table is absent");
        auto original_word=[&](unsigned va){for(unsigned i=0;i<count;++i){const auto p=ph+i*size,v=word(p+8);if(word(p)==1&&v<=va&&va+4<=v+word(p+16))return word(word(p+4)+va-v);}throw std::runtime_error("Missing original sun constant");};
        if(original_word(0x81cb898)!=0x43480000u||original_word(0x81c4430)!=0x42f00000u)throw std::runtime_error("Original arcade glow axis denominators changed");
        if(original_word(0x81e066c)!=0x463b8000u||original_word(0x81e0658)!=0x44098000u||original_word(0x81e0668)!=0x43e10000u)throw std::runtime_error("Original arcade sun constants changed");
        auto original_float=[&](unsigned va){const auto bits=original_word(va);float value;std::memcpy(&value,&bits,sizeof value);return value;};
        // Independent psInitPixelShader evidence: DIVSS by 255, write
        // btofTbl[index], and loop only while the incremented index <= 254.
        if(original_float(0x81aa1fcu)!=255.f||original_word(0x80e445fu)!=0x085a8de0u||
           original_word(0x80e4468u)!=254u||(original_word(0x80e446cu)&0xffffu)!=0xd076u)
            throw std::runtime_error("Original packed-constant table bounds or normalization changed");
        const float vertical_edge=original_float(0x81e0660),vertical_width=original_float(0x81dfa70);
        const float horizontal_edge=original_float(0x81e0658),horizontal_width=original_float(0x81e0668);
        unsigned edge_checks=0;
        for(float x:{-549.f,-325.f,-101.f,-100.f,0.f,100.f,101.f,325.f,549.f})
            for(float y:{-439.f,-270.f,-101.f,-100.f,0.f,100.f,101.f,270.f,439.f}){
                const float horizontal=std::abs(x)<=100.f?.99f:(horizontal_edge-std::abs(x))/horizontal_width;
                const float expected=std::abs(y)<=100.f?horizontal:(vertical_edge-std::abs(y))/vertical_width*horizontal;
                const float actual=outrun::enhancements::arcade_sun_edge_alpha(x,y);
                if(std::abs(actual-expected)>1e-6f)throw std::runtime_error("Arcade sun edge alpha differs from LensFlare_Disp");
                ++edge_checks;
            }
        std::printf("arcade_glow: %u independent original sun edge checks\n",edge_checks);
        unsigned changed=0;
        for(unsigned course=0;course<30;++course){std::array<unsigned,17> p{};
            for(unsigned j=0;j<17;++j)p[j]=pc_shader_data_u32(0x622528u+course*68+j*4);
            const auto before=p;outrun::enhancements::arcade_glow_parameters(course,p);
            for(unsigned j=0;j<17;++j){if(p[j]!=word(base+course*68+j*4))throw std::runtime_error("Arcade course glow record differs from the owned original");changed+=p[j]!=before[j];}
        }
        std::printf("arcade_glow: 510 original course-parameter words matched; %u deliberate PC/arcade differences\n",changed);
    }
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}
}
