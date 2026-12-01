#pragma once
#include "render/typed_renderer.hpp"

namespace outrun::render {
// World vertices use row vectors. The original CPU vertex path accumulates
// from zero for each component, in this order.
inline typed::Matrix multiply_row_matrices(const typed::Matrix& left,const typed::Matrix& right) {
    typed::Matrix result{};
    for(unsigned row=0;row<4;++row){
        for(unsigned column=0;column<4;++column){
            float value=0.f;
            for(unsigned k=0;k<4;++k)value+=left[row*4+k]*right[k*4+column];
            result[row*4+column]=value;
        }
    }
    return result;
}

struct FixedTransforms {
    static constexpr typed::Matrix Identity{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    typed::Matrix world=Identity;
    typed::Matrix view=Identity;
    typed::Matrix projection=Identity;
};
}
