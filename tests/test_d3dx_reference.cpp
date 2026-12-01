// Accelerated reference-profile arithmetic against the preserved scalar steps.
#include "driving/pc_d3dx_reference.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <stdexcept>

namespace ref=outrun::driving::d3dx_reference;
namespace {
unsigned checks;
template<std::size_t N> void same(const std::array<float,N>& a,const std::array<float,N>& b){
    ++checks;if(std::memcmp(a.data(),b.data(),sizeof(a)))throw std::runtime_error("Reference-profile arithmetic changed bits");
}
void compare(const ref::Vec& v,const ref::Matrix& a,const ref::Matrix& b){
    same(ref::multiply(a,b),ref::multiply_exact(a,b));
    same(ref::normal(v,a),ref::normal_exact(v,a));
    same(ref::coord(v,a),ref::coord_exact(v,a));
    same(ref::normalize(v),ref::normalize_exact(v));
}
// The previous matrix fast path, retained here only to measure this change.
ref::Matrix scalar_multiply(const ref::Matrix& a,const ref::Matrix& b){
    if(ref::any_nan(a.data(),16)||ref::any_nan(b.data(),16))return ref::multiply_exact(a,b);
    ref::Matrix out{};
    for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c){
        const float p0=a[r*4]*b[c],p1=a[r*4+1]*b[4+c],p2=a[r*4+2]*b[8+c],p3=a[r*4+3]*b[12+c];
        if(r==0||r==3){const float s01=p0+p1,s23=p2+p3;out[r*4+c]=s01+s23;}
        else{const float s01=p0+p1,s012=s01+p2;out[r*4+c]=s012+p3;}
    }
    if(ref::any_nan(out.data(),16))return ref::multiply_exact(a,b);
    return out;
}
struct Input {ref::Vec v;ref::Matrix a,b;};
std::array<Input,256> inputs;
volatile float sink;
template<class Body> double measure(Body body,unsigned repeats){
    const auto start=std::chrono::steady_clock::now();float sum=0;
    for(unsigned i=0;i<repeats;++i)for(const auto& in:inputs)sum+=body(in);
    sink=sum;return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
}
}
int main(){try{
    std::mt19937 rng(0x416060u);
    for(auto& in:inputs){
        for(auto* m:{&in.a,&in.b})for(auto& f:*m)f=float(int(rng()%200001)-100000)/1024.f;
        for(auto& f:in.v)f=float(int(rng()%20001)-10000)/1024.f;
        compare(in.v,in.a,in.b);
    }
    // Arbitrary IEEE words cover infinities, denormals, signed zero and NaN payloads.
    for(unsigned i=0;i<100000;++i){
        ref::Matrix a,b;ref::Vec v;
        for(auto* m:{&a,&b})for(auto& f:*m)f=ref::scalar(rng());
        for(auto& f:v)f=ref::scalar(rng());
        compare(v,a,b);
    }
    constexpr std::uint32_t edges[]{0u,0x80000000u,1u,0x80000001u,0x007fffffu,0x00800000u,0x3f800000u,0xbf800000u,
        0x7f7fffffu,0xff7fffffu,0x7f800000u,0xff800000u,0x7fc12345u,0xffc54321u,0x7f812345u};
    for(auto x:edges)for(auto y:edges)for(auto z:edges){
        const ref::Vec v{ref::scalar(x),ref::scalar(y),ref::scalar(z)};
        ref::Matrix a{},b{};for(unsigned k=0;k<16;++k){a[k]=v[k%3];b[k]=v[(k+1)%3];}
        compare(v,a,b);
    }
    if(const char* env=std::getenv("OR2_BENCH_D3DX")){
        const auto n=unsigned(std::max(1,std::atoi(env)));
        const auto old=[](const Input& in){return scalar_multiply(in.a,in.b)[5]+ref::normal_exact(in.v,in.a)[1]+ref::normalize_exact(in.v)[2];};
        const auto fast=[](const Input& in){return ref::multiply(in.a,in.b)[5]+ref::normal(in.v,in.a)[1]+ref::normalize(in.v)[2];};
        measure(old,10);measure(fast,10);
        std::printf("Host arithmetic benchmark (%u sets): previous %.3f ms, accelerated %.3f ms\n",n*256,measure(old,n),measure(fast,n));
    }
    std::printf("D3DX reference arithmetic: %u bit-exact comparisons passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}}
