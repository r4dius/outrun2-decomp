// Frozen pre-table encoder oracle. Only its class name/access are changed.
// Original source SHA256: 2a0ea05ed9cffd56e88e557d85a049c2a1f447da3b568634a7ffffb4a1b03fea
#pragma once
#include "platform/pc_surface_batch.hpp"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <vector>

namespace outrun::platform {
// Optional, bank-owned preparation. No source vertex/index buffer is changed.
// Every nondegenerate oriented vertex tuple remains in its original order.
// Native submission proves that independently against the live original IB.
class PcSurfaceCompactStripReference {
public:
    using Word=std::uint16_t;
    struct Triangle {std::array<Word,3> v;};
    struct Path {std::array<Word,5> words{};unsigned count{};bool valid{};};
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
    static bool before(const Path& a,const Path& b){
        return !b.valid||a.count<b.count||(a.count==b.count&&
            std::lexicographical_compare(a.words.begin(),a.words.begin()+a.count,b.words.begin(),b.words.begin()+b.count));
    }
    static std::array<Path,2> bridges(Tail initial,const Triangle& target){
        std::array<Word,5> alphabet{initial.a,initial.b,target.v[0],target.v[1],target.v[2]};
        std::sort(alphabet.begin(),alphabet.end());
        const auto size=unsigned(std::unique(alphabet.begin(),alphabet.end())-alphabet.begin());
        auto state_index=[&](Tail tail){
            const auto a=unsigned(std::find(alphabet.begin(),alphabet.begin()+size,tail.a)-alphabet.begin());
            const auto b=unsigned(std::find(alphabet.begin(),alphabet.begin()+size,tail.b)-alphabet.begin());
            return (a*5u+b)*2u+tail.parity;
        };
        struct Node {Tail tail;Path path;};
        std::array<Node,50> pending{};std::array<bool,50> visited{};std::array<Path,2> result{};
        unsigned front=0,end=1;pending[0].tail=initial;visited[state_index(initial)]=true;
        while(front<end){
            const auto node=pending[front++];if(node.path.count==5u)continue;
            for(unsigned i=0;i<size;++i){
                const auto c=alphabet[i];auto path=node.path;path.words[path.count++]=c;path.valid=true;
                const Tail next{node.tail.b,c,1u-node.tail.parity};
                const bool degenerate=node.tail.a==node.tail.b||node.tail.a==c||node.tail.b==c;
                if(!degenerate){
                    const std::array<Word,3> emitted=node.tail.parity?
                        std::array<Word,3>{node.tail.b,node.tail.a,c}:std::array<Word,3>{node.tail.a,node.tail.b,c};
                    if(emitted==target.v&&before(path,result[node.tail.parity]))result[node.tail.parity]=path;
                    continue;
                }
                const auto index=state_index(next);
                if(!visited[index]){visited[index]=true;if(end<pending.size())pending[end++]={next,path};}
            }
        }
        return result;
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
