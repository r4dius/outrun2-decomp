
#include "platform/native_runtime.hpp"
#include "platform/pc_network.hpp"
#include "support/bulk_network_lookup_fixture.hpp"
#include "support/bulk_network_lookup_expected.hpp"
#include <cstdio>
#include <memory>
using namespace outrun::platform;
std::uint64_t digest(const std::vector<unsigned char>&b){std::uint64_t h=14695981039346656037ull;for(auto v:b)h=(h^v)*1099511628211ull;return h;}
int main(){try{PcNetworkPlatform platform;int socket=100;platform.open_udp=[&](std::uint16_t,bool){return socket++;};platform.close=[](int){};platform.interfaces=[](){return std::vector<PcNetworkInterface>{};};platform.receive_from=[](int,std::uint8_t*,unsigned,std::uint32_t&,std::uint16_t&){return 0;};platform.send_to=[](int,const std::uint8_t*,unsigned n,std::uint32_t,std::uint16_t){return int(n);};native_network_set_platform(platform);auto runtime=std::make_unique<NativeRuntimeContext>();if(!native_network_tick_454670(*runtime))throw std::runtime_error("network startup");unsigned index=0,checks=0,failed_returns=0,failed_memory=0;for(auto j:LookupFixture::jobs()){LookupFixture::Fixture f(j);for(unsigned step=0;step<2;++step){unsigned calls=0;auto ret=f.invoke(*runtime,calls);const auto&e=LookupExpected::Rows[index++];failed_returns+=ret!=e.result;failed_memory+=digest(f.snapshot())!=e.digest;checks+=2;}}if(index!=1536)throw std::runtime_error("regression inventory");std::printf("cases=768 roots=%u checks=%u failed_returns=%u failed_memory=%u\n",index,checks,failed_returns,failed_memory);runtime.reset();native_network_set_platform({});return failed_returns||failed_memory?1:0;}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 2;}}
