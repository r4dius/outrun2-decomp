#include "platform/pc_view_scale_cache.hpp"
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <random>
#include <vector>
using Matrix=std::array<float,16>;
namespace {
float reference(const Matrix& m){
    float a[3][3];for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)a[i][j]=m[i*4+j];
    auto dot=[&](unsigned i,unsigned j){return a[i][0]*a[j][0]+a[i][1]*a[j][1]+a[i][2]*a[j][2];};
    const float l0=dot(0,0),l1=dot(1,1),l2=dot(2,2);
    const float e=1e-4f*std::max(l0,std::max(l1,l2));
    const bool orthogonal=std::fabs(dot(0,1))<=e&&std::fabs(dot(0,2))<=e&&std::fabs(dot(1,2))<=e;
    return std::sqrt(orthogonal?std::max(l0,std::max(l1,l2)):l0+l1+l2);
}
float cached(outrun::platform::PcViewScaleCache& cache,const Matrix& m){return cache.get(m.data());}
float uncached(outrun::platform::PcViewScaleCache&,const Matrix& m){return reference(m);}
}
int main(){
    std::mt19937 random(0x50435653);std::vector<Matrix> matrices(4096);
    for(unsigned n=0;n<matrices.size();++n){
        auto& m=matrices[n];for(auto& v:m)v=float(int(random()%8193)-4096)/1024.f;
        if(n%3u==0u){m={};m[0]=float(random()%4096)/1024.f;m[5]=float(random()%4096)/1024.f;m[10]=float(random()%4096)/1024.f;m[15]=1;}
    }
    Matrix edge{};edge[15]=1;matrices.push_back(edge);
    for(const float x:{-0.f,1e-30f,1e30f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()}){
        edge[0]=x;edge[5]=edge[10]=1;matrices.push_back(edge);
    }
    outrun::platform::PcViewScaleCache cache;unsigned checks=0;
    for(auto m:matrices){
        const float expected=reference(m);
        for(unsigned repeat=0;repeat<32;++repeat){
            m[12]+=1.f; // translation must not change a sphere's radius
            const float actual=cache.get(m.data());
            if(std::memcmp(&expected,&actual,4)){std::fprintf(stderr,"FAIL: radius scale differs at check %u\n",checks);return 1;}
            ++checks;
        }
    }
    // A kernel comparison only. Its time is not a full game or Switch result.
    volatile float sum=0;
    // Both paths use an indirect volatile call. Otherwise the compiler may
    // hoist the pure reference out of the repeated-node loop, unlike the game.
    float (*volatile call)(outrun::platform::PcViewScaleCache&,const Matrix&)=uncached;
    auto start=std::chrono::steady_clock::now();
    for(unsigned loop=0;loop<8;++loop)for(unsigned n=0;n<4096;++n)for(unsigned repeat=0;repeat<32;++repeat)sum+=call(cache,matrices[n]);
    auto middle=std::chrono::steady_clock::now();
    call=cached;
    for(unsigned loop=0;loop<8;++loop)for(unsigned n=0;n<4096;++n)for(unsigned repeat=0;repeat<32;++repeat)sum+=call(cache,matrices[n]);
    auto end=std::chrono::steady_clock::now();
    std::printf("View scale: %u bit-exact checks; kernel reference %.3f ms, cached %.3f ms; checksum %.1f\n",checks,
        std::chrono::duration<double,std::milli>(middle-start).count(),std::chrono::duration<double,std::milli>(end-middle).count(),double(sum));
    return 0;
}
