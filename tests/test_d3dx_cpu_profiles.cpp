// Golden outputs from the owned D3DX29 CPU bodies, independent of this implementation.
#include "driving/pc_d3dx.hpp"
#include "driving/pc_matrix_stack.hpp"
#include <array>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>
using namespace outrun::driving;
namespace {
unsigned checks;
void check(bool value){++checks;if(!value)throw std::runtime_error("D3DX CPU profile regression");}
template<std::size_t N> std::array<float,N> floats(const std::array<std::uint32_t,N>& b){
    std::array<float,N> f{};std::memcpy(f.data(),b.data(),N*4);return f;
}
template<std::size_t N> void same(const std::array<float,N>& f,const std::array<std::uint32_t,N>& b){check(std::memcmp(f.data(),b.data(),N*4)==0);}
}
int main(){try{
    check(pc_d3dx_cpu_profile()==PcD3dxCpuProfile::GenericX87);
    const PcMatrix16 identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    same(pc_d3dx_vec3_transform_coord({1,-2,3},identity),std::array<std::uint32_t,3>{0x3f800000u,0xc0000000u,0x40400000u});
    same(pc_d3dx_vec3_normalize({0x1p-24f,0,0}),std::array<std::uint32_t,3>{0x3f800000u,0,0});
    pc_d3dx_select_cpu_profile(PcD3dxCpuProfile::ReferenceSse);
    check(pc_d3dx_cpu_profile()==PcD3dxCpuProfile::ReferenceSse);
    same(pc_d3dx_vec3_transform_coord({1,-2,3},identity),std::array<std::uint32_t,3>{0x3f7fffffu,0xbfffffffu,0x403fffffu});
    const auto tiny=floats<3>({0x0cc46616u,0x2651eae8u,0x112cf761u});
    same(pc_d3dx_vec3_normalize(tiny),std::array<std::uint32_t,3>{0,0,0});
    same(pc_d3dx_vec3_normalize({0x1p-24f,0,0}),std::array<std::uint32_t,3>{0,0,0});
    const auto a=floats<16>({0xc24b4e00u,0xc0a26000u,0x42933080u,0x422cbc00u,0x4188e600u,0xc1e61a00u,0x4264f700u,0x42c5c400u,0x42b6a600u,0x3fa3e000u,0x42b52900u,0xc1c45200u,0xc233aa00u,0x42a1ae80u,0xc220d300u,0x428d4180u});
    const auto b=floats<16>({0x42baef00u,0xc2a4b900u,0x40e4f000u,0x4000a000u,0x41fafa00u,0xc1c34600u,0xbfe84000u,0xc257b700u,0xc28a1800u,0xc2d64000u,0x42dad400u,0x42df2800u,0x42ca7680u,0x41a54a00u,0x42b64680u,0x4271ca00u});
    const auto v=floats<3>({0x42cd3780u,0xc2886280u,0xc252ab00u});
    same(pc_d3dx_matrix_multiply(a,b),std::array<std::uint32_t,16>{0xc5af9d93u,0xc5279a50u,0x4635c621u,0x462bc58eu,0x45d3167bu,0xc595e205u,0x4671663eu,0x4659f65cu,0xc3228c40u,0xc68ac680u,0x460214ffu,0x4608877fu,0x46011f6eu,0x45ea234au,0x44c43780u,0xc591d61au});
    same(pc_d3dx_vec3_transform_normal(v,b),std::array<std::uint32_t,3>{0x462d3e89u,0xc48f0fc0u,0xc599457fu});
    auto backing=b;PcMatrixStack stack{Bytes(backing.data(),64),0,0,1};
    auto p=pc_matrix_vector(stack,{v[0],v[1],v[2]});
    same(std::array<float,3>{p.x,p.y,p.z},std::array<std::uint32_t,3>{0x462d3e89u,0xc48f0fc0u,0xc599457fu});
    backing=identity;p=pc_transform_point(Bytes(backing.data(),64),{1,-2,3});
    same(std::array<float,3>{p.x,p.y,p.z},std::array<std::uint32_t,3>{0x3f7fffffu,0xbfffffffu,0x403fffffu});
    p=pc_normalize_vector_40ef00({tiny[0],tiny[1],tiny[2]});
    same(std::array<float,3>{p.x,p.y,p.z},std::array<std::uint32_t,3>{0,0,0});
    pc_d3dx_select_cpu_profile(PcD3dxCpuProfile::GenericX87);
    same(pc_d3dx_vec3_transform_coord({1,-2,3},identity),std::array<std::uint32_t,3>{0x3f800000u,0xc0000000u,0x40400000u});
    std::cout<<"D3DX CPU profiles: "<<checks<<" checks\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
