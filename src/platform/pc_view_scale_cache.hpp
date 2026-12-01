#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
namespace outrun::platform {
inline float pc_view_radius_scale(const float* matrix){
    auto dot=[&](unsigned i,unsigned j){return matrix[i*4]*matrix[j*4]+
        matrix[i*4+1]*matrix[j*4+1]+matrix[i*4+2]*matrix[j*4+2];};
    const float l0=dot(0,0),l1=dot(1,1),l2=dot(2,2);
    const float e=1e-4f*std::max(l0,std::max(l1,l2));
    const bool orthogonal=std::fabs(dot(0,1))<=e&&std::fabs(dot(0,2))<=e&&std::fabs(dot(1,2))<=e;
    return std::sqrt(orthogonal?std::max(l0,std::max(l1,l2)):l0+l1+l2);
}
// Conservative sphere scaling depends on the matrix's linear part, which is
// shared by many nodes of an object. Translation does not change the radius.
class PcViewScaleCache {
public:
    float get(const void* bytes){
        if(valid_&&std::memcmp(matrix_.data(),bytes,sizeof matrix_)==0)return scale_;
        std::memcpy(matrix_.data(),bytes,sizeof matrix_);valid_=true;
        scale_=pc_view_radius_scale(matrix_.data());
        return scale_;
    }
private:
    std::array<float,12> matrix_{};
    float scale_{};bool valid_{};
};
}
