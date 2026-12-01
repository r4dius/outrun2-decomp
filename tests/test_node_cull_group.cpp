// A cluster rejection must imply every original node fails its view test.
#include "platform/pc_node_cull_group.hpp"
#include "platform/pc_view_scale_cache.hpp"
#include "driving/pc_matrix_stack.hpp"
#include "driving/pc_d3dx.hpp"
#include "driving/pc_x87.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
using namespace outrun;
namespace {
unsigned checks,rejected;
void check(bool value,const char* message){++checks;if(!value){std::fprintf(stderr,"node cull group: %s\n",message);std::exit(1);}}
using Matrix=std::array<float,16>;
using Point=driving::CourseProbe;
Point transform(const Matrix& matrix,Point point){return driving::pc_transform_point(driving::Bytes(const_cast<float*>(matrix.data()),64),point);}
bool outside(Point point,float radius,const std::array<std::array<float,4>,4>& p){
    using X=driving::X87Render;
    return X(point.z)-radius>X(0.f)||X(p[1][2])*point.z+X(p[1][0])*point.x>radius||
        X(p[0][2])*point.z+X(p[0][0])*point.x>radius||X(p[2][1])*point.y+X(p[2][2])*point.z>radius||
        X(p[3][1])*point.y+X(p[3][2])*point.z>radius;
}
}
int main(){
    const auto saved=driving::x87_precision();const auto saved_profile=driving::pc_d3dx_cpu_profile();std::mt19937 random(0x43554c4cu);
    auto number=[&](float extent){return (float(int(random()%20001)-10000)/10000.f)*extent;};
    for(auto profile:{driving::PcD3dxCpuProfile::GenericX87,driving::PcD3dxCpuProfile::ReferenceSse})for(auto precision:{driving::X87Precision::Single24,driving::X87Precision::Double53,driving::X87Precision::Extended64}){
        driving::pc_d3dx_select_cpu_profile(profile);
        driving::x87_precision()=precision;
        for(unsigned iteration=0;iteration<16000;++iteration){
            Matrix world{},view{};world[15]=view[15]=1;
            for(unsigned row=0;row<3;++row)for(unsigned column=0;column<3;++column){world[row*4+column]=number(3.f);view[row*4+column]=number(2.f);}
            for(unsigned i=0;i<3;++i){world[12+i]=number(10000.f);view[12+i]=number(10000.f);}
            const float extent=iteration%3?number(100.f):number(3000.f);
            std::array<Point,16> points;platform::PcNodeCullBox box;box.lower.fill(1e30);box.upper.fill(-1e30);
            std::array<float,16> radii;float maximum=0;
            for(unsigned i=0;i<16;++i){
                points[i]={extent+number(20.f),extent+number(20.f),extent+number(20.f)};
                const float values[]{points[i].x,points[i].y,points[i].z};
                for(unsigned k=0;k<3;++k){box.lower[k]=std::min(box.lower[k],double(values[k]));box.upper[k]=std::max(box.upper[k],double(values[k]));}
                radii[i]=std::fabs(number(30.f));maximum=std::max(maximum,radii[i]);
            }
            check(platform::pc_node_cull_affine(box,world.data())&&platform::pc_node_cull_affine(box,view.data()),"Ordinary affine transform rejected");
            const float scale=platform::pc_view_radius_scale(world.data());const float radius=maximum*scale*1.0001f;
            std::array<std::array<float,4>,4> planes{{{1.f,0,1.f,0},{-1.f,0,1.f,0},{0,1.f,1.f,0},{0,-1.f,1.f,0}}};
            if(iteration%7==0)for(auto& p:planes)for(auto& value:p)value*=.2f+std::fabs(number(3.f));
            if(platform::pc_node_cull_outside(box,radius,planes)){
                ++rejected;for(unsigned i=0;i<16;++i)check(outside(transform(view,transform(world,points[i])),radii[i]*scale*1.0001f,planes),"Cluster discarded a node accepted by the original view test");
            }
            for(const auto point:points){const auto transformed=transform(view,transform(world,point));const float values[]{transformed.x,transformed.y,transformed.z};
                for(unsigned i=0;i<3;++i)check(values[i]>=box.lower[i]&&values[i]<=box.upper[i],"Affine interval misses a real transformed centre");}
        }
    }
    Matrix unsupported{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};platform::PcNodeCullBox box{{-1,-1,-1},{1,1,1}};
    unsupported[3]=.01f;check(!platform::pc_node_cull_affine(box,unsupported.data()),"Projective matrix accepted");
    unsupported[3]=0;unsupported[0]=std::numeric_limits<float>::quiet_NaN();check(!platform::pc_node_cull_affine(box,unsupported.data()),"NaN matrix accepted");
    driving::x87_precision()=saved;driving::pc_d3dx_select_cpu_profile(saved_profile);check(rejected>10000,"No meaningful rejection coverage");
    std::printf("node cull group: %u checks, %u conservative cluster rejections\n",checks,rejected);return 0;
}
