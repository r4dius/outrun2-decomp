#pragma once
#include "platform/pc_surface_batch.hpp"
#include "platform/pc_surface_strip_bridge_table.hpp"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <vector>

namespace outrun::platform {
namespace surface_strip_detail {
struct BridgePath {std::array<std::uint16_t,5> words{};unsigned count{};bool valid{};};
inline std::array<BridgePath,2> lookup_bridges(std::uint16_t a,std::uint16_t b,unsigned parity,
                                            const std::array<std::uint16_t,3>& target){
    std::array<BridgePath,2> result{};
    if(a==b||parity>1u)return result;
    std::array<std::uint16_t,5> alphabet{a,b,target[0],target[1],target[2]};
    std::sort(alphabet.begin(),alphabet.end());
    const auto size=unsigned(std::unique(alphabet.begin(),alphabet.end())-alphabet.begin());
    auto rank=[&](auto word){return unsigned(std::find(alphabet.begin(),alphabet.begin()+size,word)-alphabet.begin());};
    const auto code=rank(a)+5u*rank(b)+25u*rank(target[0])+125u*rank(target[1])+625u*rank(target[2]);
    if(code>=BridgePatternIndex.size())return result;
    const auto pattern=BridgePatternIndex[code];if(pattern>=300u)return result;
    const auto& row=BridgePaths[pattern*2u+parity];
    for(unsigned end=0;end<2u;++end){
        const auto& path=row[end];if(path.count>5u)return {};
        auto& out=result[end];out.count=path.count;out.valid=path.count!=0u;
        for(unsigned i=0;i<path.count;++i){if(path.words[i]>=size)return {};out.words[i]=alphabet[path.words[i]];}
    }
    return result;
}
}
// Optional, bank-owned preparation. No source vertex/index buffer is changed.
// Every nondegenerate oriented vertex tuple remains in its original order.
// Native submission proves that independently against the live original IB.
class PcSurfaceCompactStrip {
    using Word=std::uint16_t;
    struct Triangle {std::array<Word,3> v;};
    using Path=surface_strip_detail::BridgePath;
    struct Tail {Word a{},b{};unsigned parity{};};
    static constexpr Word Restart=0xffffu;
    static constexpr unsigned MaxWords=PcSurfaceBatch::MaxVertices*4u;
    const std::uint8_t* source_{};
    std::size_t source_bytes_{};
    PcSurfaceRange range_{};
    std::uint32_t vertices_{};
    std::vector<Word> words_;

    static bool same_range(const PcSurfaceRange& a,const PcSurfaceRange& b){
        return a.base_vertex==b.base_vertex&&a.vertices==b.vertices&&a.start==b.start&&a.primitives==b.primitives;
    }
    static std::array<Path,2> bridges(Tail initial,const Triangle& target){
        return surface_strip_detail::lookup_bridges(initial.a,initial.b,initial.parity,target.v);
    }
    static Path restart_path(const Triangle& triangle,unsigned parity,bool first){
        Path p;p.valid=true;if(!first)p.words[p.count++]=Restart;
        if(parity){p.words[p.count++]=triangle.v[1];p.words[p.count++]=triangle.v[1];p.words[p.count++]=triangle.v[0];}
        else{p.words[p.count++]=triangle.v[0];p.words[p.count++]=triangle.v[1];}
        p.words[p.count++]=triangle.v[2];return p;
    }
    static bool lex_candidate(const std::vector<Word>& prefix,const Path& path,const std::vector<Word>& old){
        for(std::size_t i=0;i<prefix.size()+path.count;++i){
            const auto value=i<prefix.size()?prefix[i]:path.words[i-prefix.size()];
            if(value!=old[i])return value<old[i];
        }
        return false;
    }
public:
    static constexpr std::uint16_t RestartWord=Restart;
    bool initialize(const std::uint8_t* source,std::size_t bytes,const PcSurfaceRange& range,std::uint32_t vertices){
        const auto count=std::uint64_t(range.primitives)+2u;
        if(!source||range.base_vertex<0||!range.vertices||!range.primitives||!vertices||vertices>PcSurfaceBatch::MaxVertices||
           std::uint64_t(range.base_vertex)+range.vertices>vertices||count>MaxWords||
           (std::uint64_t(range.start)+count)>bytes/2u)return false;
        try{
            std::vector<Triangle> triangles;triangles.reserve(std::size_t(count)-2u);
            Word a=0,b=0;
            for(unsigned index=0;index<count;++index){
                Word c;std::memcpy(&c,source+(std::uint64_t(range.start)+index)*2u,2u);
                if(c>=range.vertices||std::uint64_t(range.base_vertex)+c>=vertices)return false;
                if(index>=2u&&a!=b&&a!=c&&b!=c)
                    triangles.push_back({((index-2u)&1u)?std::array<Word,3>{b,a,c}:std::array<Word,3>{a,b,c}});
                a=b;b=c;
            }
            if(triangles.empty())return false;
            std::array<std::vector<Word>,2> current,next;std::array<bool,2> valid{};
            for(auto* buffers:{&current,&next})for(auto& buffer:*buffers)buffer.reserve(std::size_t(count));
            const std::vector<Word> empty;
            for(std::size_t i=0;i<triangles.size();++i){
                std::array<bool,2> next_valid{};for(auto& buffer:next)buffer.clear();
                auto update=[&](unsigned destination,const std::vector<Word>& prefix,const Path& path){
                    if(!path.valid||prefix.size()+path.count>count)return;
                    auto& output=next[destination];const auto length=prefix.size()+path.count;
                    if(!next_valid[destination]||length<output.size()||(length==output.size()&&lex_candidate(prefix,path,output))){
                        output.assign(prefix.begin(),prefix.end());output.insert(output.end(),path.words.begin(),path.words.begin()+path.count);
                        next_valid[destination]=true;
                    }
                };
                for(unsigned parity=0;parity<2u;++parity){
                    const auto restart=restart_path(triangles[i],parity,i==0u);
                    if(!i)update(parity,empty,restart);
                    else for(unsigned previous=0;previous<2u;++previous)if(valid[previous])update(parity,current[previous],restart);
                }
                if(i)for(unsigned previous=0;previous<2u;++previous)if(valid[previous]){
                    const auto& t=triangles[i-1u].v;
                    const Tail tail=previous?Tail{t[0],t[2],0u}:Tail{t[1],t[2],1u};
                    const auto paths=bridges(tail,triangles[i]);
                    for(unsigned destination=0;destination<2u;++destination)update(destination,current[previous],paths[destination]);
                }
                current.swap(next);valid=next_valid;
            }
            unsigned best=valid[0]?0u:1u;
            if(!valid[best])return false;
            if(valid[1u-best]&&(current[1u-best].size()<current[best].size()||
                (current[1u-best].size()==current[best].size()&&current[1u-best]<current[best])))best=1u-best;
            if(current[best].size()>=count)return false;
            words_.swap(current[best]);source_=source;source_bytes_=bytes;range_=range;vertices_=vertices;return true;
        }catch(const std::bad_alloc&){return false;}
    }
    bool matches(const std::uint8_t* source,std::size_t bytes,const PcSurfaceRange& range,std::uint32_t vertices)const{
        return !words_.empty()&&source_==source&&source_bytes_==bytes&&vertices_==vertices&&same_range(range_,range);
    }
    const std::uint16_t* data()const{return words_.data();}
    std::size_t size()const{return words_.size();}
};
}
