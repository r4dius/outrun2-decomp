#include "driving/pc_x87_golden.hpp"
#include "driving/pc_x87.hpp"
#include "recomp/x86rt.hpp"
#include <cstdio>
#include <cstring>
namespace outrun::driving {
const char* const X87GoldenNames[X87GoldenOpCount]={"add","sub","mul","div","sqrt","sin","cos","atan2","prem","acos"};
// Operands as the game loads them (FLD m32): quiet NaNs with payloads and both signs, an sNaN,
// infinities, zeros, float denormals, values whose results are float denormals.
const std::uint32_t X87GoldenInputs[]={
    0x7fc00000u,0x7fc12345u,0xffc54321u,0x7f812345u,0x7f800000u,0xff800000u,0x00000000u,0x80000000u,
    0x3f800000u,0xbf800000u,0x3fc00000u,0x40400000u,0x00000001u,0x007fffffu,0x80000003u,0x00800000u,
    0x7f7fffffu,0x3f7fffffu,0xbe99999au,0x3a83126fu,0xffc12345u,0x7fc54321u,0x3f000000u,0x00400000u};
const std::size_t X87GoldenInputCount=sizeof X87GoldenInputs/sizeof X87GoldenInputs[0];
namespace {
using Row=X87GoldenRow;
#include "driving/pc_x87_golden.inc"
float flt(std::uint32_t b){float f;std::memcpy(&f,&b,4);return f;}
X87 model(int op,std::uint32_t ab,std::uint32_t bb){
    const X87 a(flt(ab)),b(flt(bb));
    switch(op){
    case X87GoldenAdd:return a+b;case X87GoldenSub:return a-b;case X87GoldenMul:return a*b;case X87GoldenDiv:return a/b;
    case X87GoldenSqrt:return x87_sqrt(a);case X87GoldenSin:return x87_sin(a);case X87GoldenCos:return x87_cos(a);
    case X87GoldenAtan2:return x87_atan2(a,b);   // FPATAN: atan(ST1 / ST0) with ST1 = a, ST0 = b
    case X87GoldenPrem:{or2x86::Fpu f;f.push(b.v);f.push(a.v);f.prem(false);return X87(f.st(0));}   // ST0 = a, ST1 = b
    case X87GoldenAcos:return x87_crt_acos_582300(flt(ab));
    }
    return X87(0.0f);
}
}
X87GoldenResult x87_golden_check(){
    const X87Precision saved=x87_precision();x87_precision()=X87Precision::Single24;
    X87GoldenResult r;
    for(const auto& g:Golden){
        const X87 v=model(g.op,g.a,g.b);++r.total;
        std::uint64_t d;const double dv=double(v.v);std::memcpy(&d,&dv,8);
        std::uint32_t f;const float fv=float(v.v);std::memcpy(&f,&fv,4);
        // floats as stored (the fast model is float-exact); the double image only for NaNs (sign, payload)
        const bool nan=(g.d&0x7ff0000000000000ull)==0x7ff0000000000000ull&&(g.d&0x000fffffffffffffull);
        if(f!=g.f||(nan&&d!=g.d)){
            if(r.first_failure.empty()){char t[160];std::snprintf(t,sizeof t,"%s(%08X,%08X): model %016llX %08X, x87 %016llX %08X",
                X87GoldenNames[g.op],g.a,g.b,(unsigned long long)d,f,(unsigned long long)g.d,g.f);r.first_failure=t;}
        }else ++r.ok;
    }
    x87_precision()=saved;
    return r;
}
std::string x87_golden_summary(const X87GoldenResult& r){
    std::string s="x87 golden: "+std::to_string(r.ok)+"/"+std::to_string(r.total)+" ok";
    if(!r.first_failure.empty())s+=" (first: "+r.first_failure+")";
    return s;
}
}
