#pragma once
namespace outrun::platform {
inline int performance_vehicle_lod(int original,bool force_detail,bool detail_available,
                                   bool original_available,float view_depth,float detail_distance){
    if(!force_detail||!detail_available)return original;
    if(detail_distance>0.f&&view_depth<-detail_distance&&original>=0&&original<=4&&original_available)return original;
    return 0;
}
}
