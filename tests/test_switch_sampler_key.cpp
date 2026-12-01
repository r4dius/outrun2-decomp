#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../switch/source/switch_sampler_key.hpp"
#include <algorithm>
#include <cassert>
int main(){
    using namespace outrun::switch_runtime;
    std::array<std::uint32_t,14> raw{};
    for(unsigned i=1;i<=10;++i)raw[i]=i;
    const auto original=switch_sampler_key(raw);
    for(unsigned i=1;i<=10;++i){auto changed=raw;++changed[i];assert(switch_sampler_key(changed)!=original);}
    for(unsigned i:{0u,11u,12u,13u}){auto changed=raw;++changed[i];assert(switch_sampler_key(changed)==original);}
    auto low=raw,high=raw;low[6]=high[6]=3u;low[10]=1;high[10]=16;
    const auto a=switch_sampler_key(low),b=switch_sampler_key(high);
    // This equality reproduced the former nine-word cache collision. The new
    // key separates both descriptor lookup and per-stage fast-path memoization.
    assert(std::equal(a.begin(),a.begin()+9,b.begin()));assert(a!=b&&a[9]==1u&&b[9]==16u);
}
