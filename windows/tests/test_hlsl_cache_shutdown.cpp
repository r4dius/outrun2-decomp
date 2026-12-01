// Exit with an active compiler and queued jobs. The cache must join its owned
// thread before destroying the job queue and bytecode maps (no game needed).
#include "render/hlsl_cache.hpp"
#include <chrono>
#include <cstdlib>
#include <string>
#include <thread>
int main(){
    _putenv_s("OR2_HLSL_CACHE","");
    using namespace outrun::render::hlsl_cache;
    for(unsigned n=0;n<64;++n){
        auto source="// shutdown job "+std::to_string(n)+"\nfloat4 main(float4 p:POSITION):SV_Position{"
            "for(int k=0;k<128;++k)p=sin(p)+0.1;return p;}";
        prefetch(source,"shutdown","main","vs_4_1",D3DCOMPILE_OPTIMIZATION_LEVEL3);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    return stats().prefetched==64?0:1;
}
