#pragma once
// Test-only D3D9 sprite trace normalization. Only unused trailing FVF UVs
// may differ. All other calls, draw data and consumed vertex fields stay exact.
#include <array>
#include <cstdint>
#include <stdexcept>
#include <vector>
namespace sprite_trace {
using Trace=std::vector<std::vector<std::uint32_t>>;
inline Trace effective(const Trace& in){
    std::array<unsigned,16> op{},uv{};std::array<bool,16> known{};
    for(unsigned i=0;i<16;++i){uv[i]=i;known[i]=true;op[i]=i?1:4;}
    unsigned fvf{};Trace out;
    for(const auto& c:in){
        if(c.empty())throw std::runtime_error("empty sprite command");
        if(c[0]==89){if(c.size()!=2)throw std::runtime_error("bad FVF command");fvf=c[1];continue;}
        if(c[0]==67&&c.size()==4&&c[1]<16){
            if(c[2]==1){op[c[1]]=c[3];known[c[1]]=true;}
            if(c[2]==11)uv[c[1]]=c[3];
        }
        if(c[0]==83){
            if(c.size()<4||(fvf&255)!=0x44||(fvf&0xffff0000))throw std::runtime_error("unsupported sprite layout");
            unsigned consumed=0;
            for(unsigned st=0;st<16;++st){
                if(!known[st])throw std::runtime_error("unknown active texture stage");
                if(op[st]==1)break;
                if(uv[st]>=8)throw std::runtime_error("unsupported sprite UV source");
                if(uv[st]+1>consumed)consumed=uv[st]+1;
            }
            const unsigned available=(fvf>>8)&15;
            if(consumed>available||c[3]<20+consumed*8)throw std::runtime_error("draw lacks consumed UV coordinates");
            if(c.size()!=4+std::size_t(c[2]+2)*c[3]/4)throw std::runtime_error("truncated sprite vertices");
            out.push_back({89,(fvf&255)|(consumed<<8)});
        }
        out.push_back(c);
    }
    return out;
}
}
