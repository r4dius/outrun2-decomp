#ifdef NDEBUG
#undef NDEBUG
#endif
#include "platform/pc_surface_batch_family.hpp"
#include <cassert>
int main(){
    using namespace outrun::platform;
    PcShaderProgram vertex,pixel;vertex.version=0xfffe0101u;pixel.version=0xffff0104u;
    // Independent values from the retained exact created-program scene trace.
    vertex.blobs={3,14,44,2,13,15,43,26};pixel.blobs={2,45,37,43};
    vertex.inputs={{0,0,0},{0,1,13},{3,0,3},{3,1,14},{10,0,5},{10,1,15},{5,0,7},{5,4,11}};
    std::vector<PcVertexElement> declaration{{0,0,2,0,0,0},{0,12,2,0,3,0},{0,24,4,0,10,0},{0,28,1,0,5,0},
        {1,0,2,0,0,1},{1,12,2,0,3,1},{1,24,4,0,10,1},{1,28,1,0,5,4}};
    auto valid=[&]{return pc_surface_batch_family_supported(vertex,pixel,declaration);};assert(valid());
    const auto v=vertex,p=pixel;const auto d=declaration;
    for(auto* program:{&vertex,&pixel}){
        program->version^=1u;assert(!valid());program->version^=1u;
        for(auto& blob:program->blobs){blob^=1u;assert(!valid());blob^=1u;}
        program->blobs.push_back(0);assert(!valid());program->blobs.pop_back();
    }
    for(auto& input:vertex.inputs){
        input.reg^=1;assert(!valid());input.reg^=1;
        input.usage^=1;assert(!valid());input.usage^=1;
        input.usage_index^=1;assert(!valid());input.usage_index^=1;
    }
    vertex.inputs[5].reg=10;assert(!valid());vertex=v;
    std::reverse(vertex.inputs.begin(),vertex.inputs.end());assert(valid());vertex=v;
    for(auto& element:declaration){
        element.stream^=1;assert(!valid());element.stream^=1;
        element.offset^=4;assert(!valid());element.offset^=4;
        element.type^=1;assert(!valid());element.type^=1;
        element.method^=1;assert(!valid());element.method^=1;
        element.usage^=1;assert(!valid());element.usage^=1;
        element.usage_index^=1;assert(!valid());element.usage_index^=1;
    }
    declaration.push_back({PcDeclEndStream,0,0,0,0,0});assert(valid());declaration=d;
    declaration.push_back({0,0,2,0,0,0});assert(!valid());declaration=d;
    declaration.pop_back();assert(!valid());declaration=d;assert(valid());
}
