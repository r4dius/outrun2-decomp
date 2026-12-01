#pragma once
// Conservative screen coverage for traffic stencil cleanup. The original
// six-vertex strip and its bottom-of-screen alpha fade are preserved.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
namespace outrun::platform {
struct ShadowScreenVertex {float x,y,z,rhw;std::uint32_t colour;};
static_assert(sizeof(ShadowScreenVertex)==20);
struct ShadowFadeStrip {std::array<ShadowScreenVertex,10> vertices{};unsigned count{};};
// View-space metres: preserve close shadows, fade distant ones and issue no
// volume work once their final alpha reaches zero. This is independent of
// the forced vehicle model LOD and the scenery draw distance setting.
inline unsigned traffic_shadow_alpha(float view_depth,float range=60.f){
    const float distance=std::fabs(view_depth);
    if(!std::isfinite(distance)||!std::isfinite(range)||range<=0.f||distance>=range)return 0;
    const float start=range*.5f;
    if(distance<=start)return 0x5f;
    const float t=(distance-start)/start;
    return unsigned((1.f-t*t*(3.f-2.f*t))*95.f+.5f);
}
inline void traffic_shadow_alpha(ShadowScreenVertex* vertices,std::size_t count,unsigned alpha){
    alpha=std::min(alpha,95u);
    for(std::size_t i=0;i<count;++i){auto& c=vertices[i].colour;c=(c&0xffffffu)|((((c>>24)*alpha+47u)/95u)<<24);}
}
inline double traffic_shadow_area(const ShadowScreenVertex* vertices,std::size_t count){
    double area=0;
    for(std::size_t i=2;i<count;++i){const auto& a=vertices[i-2];const auto& b=vertices[i-1];const auto& c=vertices[i];
        area+=.5*std::fabs(double(b.x-a.x)*(c.y-a.y)-double(b.y-a.y)*(c.x-a.x));}
    return area;
}

inline bool traffic_shadow_crop(const void* positions,std::size_t count,
    const std::array<float,16>& matrix,const std::uint32_t viewport[6],
    std::array<ShadowScreenVertex,6>& quad,ShadowFadeStrip* split=nullptr){
    if(split)split->count=0;
    if(!count)return false;
    double left=std::numeric_limits<double>::infinity(),top=left,right=-left,bottom=-left;
    const auto* bytes=static_cast<const std::uint8_t*>(positions);
    auto transform=[&](std::size_t i){
        float p[3];std::memcpy(p,bytes+i*12,12);std::array<double,4> clip;
        for(unsigned k=0;k<4;++k)clip[k]=double(p[0])*matrix[k]+double(p[1])*matrix[4+k]+double(p[2])*matrix[8+k]+matrix[12+k];
        return clip;
    };
    auto project=[&](const std::array<double,4>& clip){
        if(!(clip[3]>1e-5)||!std::isfinite(clip[3]))return false;
        const double x=viewport[0]+(clip[0]/clip[3]+1)*viewport[2]*.5;
        const double y=viewport[1]+(1-clip[1]/clip[3])*viewport[3]*.5;
        if(!std::isfinite(x)||!std::isfinite(y))return false;
        left=std::min(left,x);right=std::max(right,x);top=std::min(top,y);bottom=std::max(bottom,y);return true;
    };
    if(count%3u==0){
        // Clip the volume's triangles at the camera near plane before the
        // perspective divide. Nearby cars otherwise force full-screen cleanup
        // just because one extruded vertex lies behind the eye.
        for(std::size_t i=0;i<count;i+=3){
            const std::array<double,4> triangle[]{transform(i),transform(i+1),transform(i+2)};
            for(unsigned k=0;k<3;++k){
                const auto& a=triangle[k];const auto& b=triangle[(k+1)%3];
                if(a[2]>=0&&!project(a))return true;
                if((a[2]>=0)!=(b[2]>=0)){
                    const double t=a[2]/(a[2]-b[2]);std::array<double,4> cut;
                    for(unsigned n=0;n<4;++n)cut[n]=a[n]+t*(b[n]-a[n]);
                    if(!project(cut))return true;
                }
            }
        }
    }else for(std::size_t i=0;i<count;++i)if(!project(transform(i)))return true;
    // Cover pixel centres, MSAA samples and the D3D half-pixel correction.
    left=std::max(double(quad[0].x),std::floor(left)-2);
    right=std::min(double(quad[1].x),std::ceil(right)+2);
    top=std::max(double(quad[0].y),std::floor(top)-2);
    bottom=std::min(double(quad[4].y),std::ceil(bottom)+2);
    if(left>=right||top>=bottom)return false;
    const float fade=quad[2].y,last=quad[4].y;
    // Keep the fade's original triangles: changing their diagonal can alter
    // UNORM blending by 1 LSB. Degenerate connectors join a bounded upper
    // rectangle to the original narrow bottom band in a single draw.
    if(bottom>fade){
        if(!split)return true;
        const auto original=quad;
        for(unsigned i=0;i<4;++i){quad[i].x=float(i&1?right:left);quad[i].y=i<2?std::min(float(top),fade):fade;}
        split->vertices={quad[0],quad[1],quad[2],quad[3],quad[3],original[2],original[2],original[3],original[4],original[5]};
        split->count=10;return true;
    }
    const float rows[]{std::min(float(top),fade),std::min(float(bottom),fade),bottom>fade?last:std::min(float(bottom),fade)};
    for(unsigned i=0;i<6;++i){quad[i].x=float(i&1?right:left);quad[i].y=rows[i/2];}
    return true;
}
}
