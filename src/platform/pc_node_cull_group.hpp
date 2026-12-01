#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <limits>

namespace outrun::platform {
// Bounds of node centres only. The separately supplied maximum node radius
// retains the original visibility test's scale and plane convention.
struct PcNodeCullBox {
    std::array<double,3> lower{},upper{};
};
// Enclose the original affine point transform, including its intermediate
// binary32 rounding in every supported CPU profile. Projective matrices and
// extreme/nonfinite inputs retain the individual node tests.
inline bool pc_node_cull_affine(PcNodeCullBox& box,const float* matrix){
    for(unsigned i=0;i<16;++i)if(!std::isfinite(matrix[i])||std::fabs(matrix[i])>1e6f)return false;
    if(matrix[3]!=0.f||matrix[7]!=0.f||matrix[11]!=0.f||matrix[15]!=1.f)return false;
    for(unsigned i=0;i<3;++i)if(!std::isfinite(box.lower[i])||!std::isfinite(box.upper[i])||box.lower[i]>box.upper[i]||
        std::fabs(box.lower[i])>1e20||std::fabs(box.upper[i])>1e20)return false;
    PcNodeCullBox result;
    constexpr double Guard=64.0*std::numeric_limits<float>::epsilon();
    for(unsigned output=0;output<3;++output){
        double lower=matrix[12+output],upper=lower,magnitude=std::fabs(lower);
        for(unsigned input=0;input<3;++input){
            const double a=box.lower[input]*matrix[input*4+output],b=box.upper[input]*matrix[input*4+output];
            lower+=std::min(a,b);upper+=std::max(a,b);magnitude+=std::max(std::fabs(a),std::fabs(b));
        }
        // Four products and three additions have gamma(7) < 8*epsilon for
        // normal binary32 operands. This wider bound also covers alternate
        // association, the double endpoint arithmetic and subnormal results.
        const double error=magnitude*Guard+1e-30;
        result.lower[output]=lower-error;result.upper[output]=upper+error;
        if(!std::isfinite(result.lower[output])||!std::isfinite(result.upper[output])||
           std::fabs(result.lower[output])>1e20||std::fabs(result.upper[output])>1e20)return false;
    }
    box=result;return true;
}
inline unsigned pc_node_cull_outside(const PcNodeCullBox& box,float radius,const std::array<std::array<float,4>,4>& planes){
    if(!std::isfinite(radius)||radius<0.f)return 0;
    for(unsigned i=0;i<3;++i)if(!std::isfinite(box.lower[i])||!std::isfinite(box.upper[i])||box.lower[i]>box.upper[i])return 0;
    for(const auto& plane:planes)for(float value:plane)if(!std::isfinite(value)||std::fabs(value)>1e6f)return 0;
    constexpr double Guard=64.0*std::numeric_limits<float>::epsilon();
    if(box.lower[2]>double(radius)+(std::max(std::fabs(box.lower[2]),std::fabs(box.upper[2]))+radius)*Guard+1e-30)return 1;
    auto lower_dot=[&](unsigned plane,unsigned axis){
        const double a=planes[plane][axis],b=planes[plane][2];
        const double lo_a=a*(a>=0?box.lower[axis]:box.upper[axis]),lo_b=b*(b>=0?box.lower[2]:box.upper[2]);
        const double magnitude=std::fabs(a)*std::max(std::fabs(box.lower[axis]),std::fabs(box.upper[axis]))+
            std::fabs(b)*std::max(std::fabs(box.lower[2]),std::fabs(box.upper[2]));
        return lo_a+lo_b-magnitude*Guard-1e-30;
    };
    if(lower_dot(1,0)>radius)return 2;
    if(lower_dot(0,0)>radius)return 3;
    if(lower_dot(2,1)>radius)return 4;
    if(lower_dot(3,1)>radius)return 5;
    return 0;
}
}
