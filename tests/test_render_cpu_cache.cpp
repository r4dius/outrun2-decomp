#include "platform/pc_render_cpu_cache.hpp"
#include "platform/pc_node_matrix_cache.hpp"
#include "platform/pc_vertex_constant_usage.hpp"
#include <cstdio>
#include <random>
#include <limits>
#include <stdexcept>

using namespace outrun;
namespace {unsigned checks;void check(bool ok){++checks;if(!ok)throw std::runtime_error("CPU cache differs from arithmetic reference");}}
int main(){try{
    {
        using platform::pc_object_constant_usage;
        const std::uint32_t unlit[]{0xfffe0101,1,0xc00f0000,0x90e40000,0xffff};
        const std::uint32_t eye[]{0xfffe0101,1,0xc00f0000,0xa0e40011,0xffff};
        const std::uint32_t relative[]{0xfffe0101,1,0xc00f0000,0xa0e42000,0xffff};
        const std::uint32_t matrix[]{0xfffe0101,20,0xc00f0000,0x90e40000,0xa0e40023,0xffff};
        const std::uint32_t comment[]{0xfffe0101,0x0001fffe,0xa0e40011,1,0xc00f0000,0x90e40000,0xffff};
        check(pc_object_constant_usage(unlit,std::size(unlit))==0);
        check(pc_object_constant_usage(eye,std::size(eye))==1);
        check(pc_object_constant_usage(relative,std::size(relative))==0xff);
        check(pc_object_constant_usage(matrix,std::size(matrix))==6);
        check(pc_object_constant_usage(comment,std::size(comment))==0);
        check(pc_object_constant_usage(eye,std::size(eye)-1)==0xff);
        check(pc_object_constant_usage(nullptr,0)==0xff);
    }
    platform::PcWorldInverseCache inverse;platform::PcColourByteCache colours;
    platform::PcNodeMatrixCache nodes;
    std::mt19937 random(0x43505530);
    const auto saved_precision=driving::x87_precision();const auto saved_profile=driving::pc_d3dx_cpu_profile();
    for(auto precision:{driving::X87Precision::Single24,driving::X87Precision::Double53,driving::X87Precision::Extended64}){
        driving::x87_precision()=precision;
        for(float scale:{1.f/255.f,1.f/256.f,0.f,-1.f}){
            const auto& table=colours.values(scale);
            for(unsigned byte=0;byte<256;++byte){
                const float expected=driving::x87_float(driving::X87Render(int(byte))*driving::X87Render(scale));
                check(std::memcmp(&table[byte],&expected,4)==0);
            }
        }
        for(auto profile:{driving::PcD3dxCpuProfile::GenericX87,driving::PcD3dxCpuProfile::ReferenceSse}){
            driving::pc_d3dx_select_cpu_profile(profile);
            for(unsigned n=0;n<4096;++n){
                driving::PcMatrix16 matrix{};
                for(auto& value:matrix)value=float(int(random()%2049)-1024)/128.f;
                if(n%7u==0u)matrix={};
                driving::PcMatrix16 parent{};for(auto& value:parent)value=float(int(random()%2049)-1024)/128.f;
                // Deliberate slot collisions, repeated keys, mutable local/root
                // transforms, precision and profile changes must remain exact.
                const auto product=driving::pc_d3dx_matrix_multiply(matrix,parent);
                const auto environment=platform::PcNodeMatrixCache::environment();
                for(unsigned repeat=0;repeat<2;++repeat)
                    check(std::memcmp(nodes.multiply(n%23,matrix,parent,environment).data(),product.data(),64)==0);
                driving::PcMatrix16 expected{},actual{};expected.fill(9.25f);actual=expected;
                const bool ok=driving::render_math::matrix_inverse(expected,matrix);
                check(inverse.inverse(actual,matrix)==ok);check(std::memcmp(actual.data(),expected.data(),64)==0);
                actual.fill(9.25f);check(inverse.inverse(actual,matrix)==ok);check(std::memcmp(actual.data(),expected.data(),64)==0);
            }
        }
    }
    check(nodes.hits>0&&nodes.misses>0);
    driving::PcMatrix16 special{};special[0]=-0.f;special[1]=std::numeric_limits<float>::infinity();
    special[2]=std::numeric_limits<float>::quiet_NaN();
    const auto special_product=driving::pc_d3dx_matrix_multiply(special,special);
    for(unsigned n=0;n<2;++n)check(std::memcmp(nodes.multiply(0,special,special,platform::PcNodeMatrixCache::environment()).data(),special_product.data(),64)==0);
    // Reuse exactly the same key across precision changes; no stale inverse.
    driving::PcMatrix16 matrix{1.3f,.2f,.1f,0,.4f,2.1f,.3f,0,.2f,.5f,3.7f,0,10,-20,30,1};
    for(auto precision:{driving::X87Precision::Single24,driving::X87Precision::Extended64,driving::X87Precision::Double53}){
        driving::x87_precision()=precision;driving::PcMatrix16 expected{},actual{};
        check(driving::render_math::matrix_inverse(expected,matrix)==inverse.inverse(actual,matrix));
        check(std::memcmp(expected.data(),actual.data(),64)==0);
    }
    driving::x87_precision()=saved_precision;driving::pc_d3dx_select_cpu_profile(saved_profile);
    std::printf("CPU caches: %u bit-exact checks, hits/misses/collisions, singular outputs and math modes\n",checks);
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}}
