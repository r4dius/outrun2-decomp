#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace outrun::enhancements {
// Original arcade LensFlare_Disp: fixed 800x480 coverage reference,
// GetVisibilityTestResult / 12000, saturated at 1 (PC adapts toward 0.22).
constexpr float ArcadeSunEdge=550.f,ArcadeSunFadeWidth=450.f;
constexpr float ArcadeSunVerticalEdge=440.f,ArcadeSunVerticalFadeWidth=340.f;
inline float arcade_sun_edge_alpha(float x,float y){
    const float sx=std::abs(x),sy=std::abs(y);
    const float horizontal=sx<=100.f?0.99f:std::max(0.f,(ArcadeSunEdge-sx)/ArcadeSunFadeWidth);
    return sy<=100.f?horizontal:horizontal*std::max(0.f,(ArcadeSunVerticalEdge-sy)/ArcadeSunVerticalFadeWidth);
}
inline float arcade_sun_visibility(std::uint32_t pixels,std::uint32_t width,std::uint32_t height){
    if(!width||!height)return 0.f;
    return float(std::clamp(double(pixels)*(800.0*480.0)/(double(width)*height*12000.0),0.0,1.0));
}
}
