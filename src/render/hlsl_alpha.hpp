#pragma once
// The pixel shaders' alpha test fixed per draw state (D3D11 / D3D12 devices): the translated uber
// epilogue tests D3DRS_ALPHAFUNC from a uniform and can always discard, so the GPU tests and writes
// depth after the shader for every draw that binds it, opaque ones too. A variant per state:
// AlphaOff (the test off or ALWAYS: no discard, early depth), or one comparison function (2..7).
// Each computes what the generic shader computes in that state.
#include <stdexcept>
#include <cstring>
#include <string>

namespace outrun::render {
constexpr unsigned AlphaGeneric=15u,AlphaOff=0u;
// The variant key of a draw: AlphaOff when nothing can discard, else its D3DCMPFUNC.
inline unsigned alpha_variant_key(bool test_enabled,unsigned func){
    if(!test_enabled||func==8u)return AlphaOff;
    return func>=1u&&func<=7u?func:AlphaGeneric;
}
inline std::string alpha_variant_source(std::string source,unsigned key){
    if(key==AlphaGeneric)return source;
    // "    if(alpha_test.x!=0.0[&&alpha_test.w!=1.0]){float a=EXPR;float ref=alpha_test.y;int f=int(alpha_test.z);\n
    //      bool passed=...;\n        if(!passed)discard;}\n"
    const auto begin=source.find("    if(alpha_test.x!=0.0");
    const std::string tail="if(!passed)discard;}\n";
    const auto end=begin==std::string::npos?begin:source.find(tail,begin);
    const auto a0=begin==std::string::npos?begin:source.find("float a=",begin);
    const auto a1=a0==std::string::npos?a0:source.find(";float ref=alpha_test.y;",a0);
    if(begin==std::string::npos||end==std::string::npos||a1==std::string::npos||a1>end)throw std::runtime_error("HLSL alpha test block not found");
    std::string body;
    if(key!=AlphaOff){
        static const char* const cmp[8]{"false","false","a<ref","a==ref","a<=ref","a>ref","a!=ref","a>=ref"};
        body="    {"+source.substr(a0,a1-a0)+";float ref=alpha_test.y;if(!("+cmp[key]+"))discard;}\n";
    }
    source.replace(begin,end+tail.size()-begin,body);
    return source;
}
// The rest of a draw's fixed state in the same variant (StateFixed set; key bits 4..6 the fog mode as
// PsFixed's fog_params.x, 0 off; bits 8..13 the stages whose texture is a cube): the fog cascade reduced to
// that mode, the stage kinds constant and the console diagnostics left out (alpha_test.w: the PC
// devices never set it). Without them the uniform branches stay in every pixel the program shades.
constexpr unsigned StateFogShift=4u,StateCubeShift=8u,StateFixed=1u<<14;
inline unsigned state_variant_key(unsigned alpha,unsigned fog,unsigned cubes){
    return fog>7u?alpha:StateFixed|alpha|fog<<StateFogShift|(cubes&63u)<<StateCubeShift;   // alpha AlphaGeneric: the test stays dynamic
}
// The stages a program's blobs sample (the uber source's f<blob> functions: sample_stage / sample_bump /
// sample_vspec with a constant stage): only their kinds go into the key, so a stale texture left in
// another stage does not make one more variant.
template<class Blobs> unsigned sampled_stages(const std::string& source,const Blobs& blobs){
    unsigned mask=0;
    for(const auto blob:blobs){
        const auto at=source.find("void f"+std::to_string(blob)+"(){");if(at==std::string::npos)return 63u;
        const auto end=source.find("\n}\n",at);
        for(const char* call:{"sample_stage(","sample_bump(","sample_vspec("})
            for(auto k=source.find(call,at);k<end;k=source.find(call,k+1)){
                const char c=source[k+std::strlen(call)];
                if(c>='0'&&c<='5')mask|=1u<<(c-'0');else return 63u;   // not a constant stage: every kind
            }
    }
    return mask;
}
inline std::string state_variant_source(std::string source,unsigned key){
    if(!(key&StateFixed))return alpha_variant_source(std::move(source),key);   // the alpha test only (or generic)
    source=alpha_variant_source(std::move(source),key&15u);
    for(std::size_t at;(at=source.find("    if(alpha_test.w"))!=std::string::npos;){
        const auto end=source.find("return;}\n",at);if(end==std::string::npos)throw std::runtime_error("HLSL diagnostic line not found");
        source.erase(at,end+9-at);
    }
    const auto begin=source.find("    if(fog_params.x!=0.0){");
    const auto last=begin==std::string::npos?begin:source.find("else if(mode==6)c.a*=f;}",begin);
    const auto end=last==std::string::npos?last:source.find('\n',last);
    if(end==std::string::npos)throw std::runtime_error("HLSL fog block not found");
    const unsigned fog=key>>StateFogShift&7u;
    if(!fog)source.erase(begin,end+1-begin);
    else{std::string block=source.substr(begin,end+1-begin);
        const std::string test="if(fog_params.x!=0.0)",mode="int mode=int(fog_params.x);";
        const auto t=block.find(test),m=block.find(mode);if(t==std::string::npos||m==std::string::npos)throw std::runtime_error("HLSL fog block layout");
        block.replace(m,mode.size(),"const int mode="+std::to_string(fog)+";");block.replace(t,test.size(),"if(true)");
        source.replace(begin,end+1-begin,block);}
    for(unsigned s=0;s<6;++s){
        const std::string kind="stage_kind["+std::to_string(s/4)+"]["+std::to_string(s%4)+"]==1";
        for(std::size_t at;(at=source.find(kind))!=std::string::npos;)source.replace(at,kind.size(),key>>(StateCubeShift+s)&1u?"true":"false");
    }
    return source;
}
}
