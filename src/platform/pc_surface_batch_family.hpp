#pragma once
#include "platform/pc_d3d9.hpp"
#include "platform/pc_shader_programs.hpp"
#include <algorithm>
#include <array>

namespace outrun::platform {
// Exact created-program/input family retained by the original scene-state
// trace. Token hashes are diagnostic identities, never transport authorization.
inline constexpr std::array<std::uint32_t,8> SurfaceVertexBlobs{3u,14u,44u,2u,13u,15u,43u,26u};
inline constexpr std::array<std::uint32_t,4> SurfacePixelBlobs{2u,45u,37u,43u};
// C12 is the port's appended vertex-fog input, absent from the retail tokens.
inline constexpr std::array<unsigned,7> SurfaceSharedVertexRegisters{0u,12u,16u,20u,21u,26u,27u};
inline bool pc_surface_batch_vertex_family_supported(const PcShaderProgram& vertex,const std::vector<PcVertexElement>& declaration){
    if(vertex.version!=0xfffe0101u||vertex.blobs.size()!=SurfaceVertexBlobs.size()||
       !std::equal(vertex.blobs.begin(),vertex.blobs.end(),SurfaceVertexBlobs.begin()))return false;
    static constexpr PcShaderProgram::Input expected_inputs[]{{0,0,0},{0,1,13},{3,0,3},{3,1,14},
                                                              {10,0,5},{10,1,15},{5,0,7},{5,4,11}};
    static constexpr PcVertexElement expected_declaration[]{{0,0,2,0,0,0},{0,12,2,0,3,0},
        {0,24,4,0,10,0},{0,28,1,0,5,0},{1,0,2,0,0,1},{1,12,2,0,3,1},{1,24,4,0,10,1},{1,28,1,0,5,4}};
    if(vertex.inputs.size()!=std::size(expected_inputs))return false;
    for(const auto& expected:expected_inputs){unsigned count=0;
        for(const auto& actual:vertex.inputs)count+=actual.usage==expected.usage&&actual.usage_index==expected.usage_index&&actual.reg==expected.reg;
        if(count!=1u)return false;
    }
    std::size_t count=0;
    for(const auto& actual:declaration){
        if(actual.stream==PcDeclEndStream)break;
        if(count>=std::size(expected_declaration))return false;
        const auto& expected=expected_declaration[count++];
        if(actual.stream!=expected.stream||actual.offset!=expected.offset||actual.type!=expected.type||actual.method!=expected.method||
           actual.usage!=expected.usage||actual.usage_index!=expected.usage_index)return false;
    }
    return count==std::size(expected_declaration);
}
inline bool pc_surface_batch_family_supported(const PcShaderProgram& vertex,const PcShaderProgram& pixel,
                                              const std::vector<PcVertexElement>& declaration){
    return pixel.version==0xffff0104u&&pixel.blobs.size()==SurfacePixelBlobs.size()&&
        std::equal(pixel.blobs.begin(),pixel.blobs.end(),SurfacePixelBlobs.begin())&&
        pc_surface_batch_vertex_family_supported(vertex,declaration);
}
}
