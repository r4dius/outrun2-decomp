#pragma once
#include <array>
#include <cstdint>
namespace outrun::switch_runtime {
// D3DSAMP 1..10 are precisely the states this backend implements. In
// particular MAXANISOTROPY belongs to descriptor identity, not the stage that
// happened to create the descriptor first.
using SwitchSamplerKey=std::array<std::uint32_t,10>;
template<class States> SwitchSamplerKey switch_sampler_key(const States& states){
    return {states[1],states[2],states[3],states[4],states[5],states[6],states[7],states[8],states[9],states[10]};
}
}
