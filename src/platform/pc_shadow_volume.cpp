#include "platform/pc_scene_services.hpp"
#include "platform/pc_effect_pipeline.hpp"
#include "platform/pc_render_texture_state.hpp"
#include "platform/pc_render_raster.hpp"
#include "platform/pc_render_viewport.hpp"
#include "platform/pc_shadow_volume.hpp"
#include "render/typed_policy.hpp"
#include "platform/pc_render_flush.hpp"
#include "platform/pc_shadow_coverage.hpp"
#include "platform/pc_shadow_math.hpp"
#include "platform/render_worker.hpp"
#include "system/dev_hooks.hpp"
#include "system/port_fault.hpp"
#include "system/perf.hpp"
#include "platform/embedded_vehicle_draw_data.hpp"
#include "driving/pc_d3dx.hpp"
#include "driving/pc_x87.hpp"
#include "render/typed_backend.hpp"
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <stdexcept>
#include <unordered_map>
#include <vector>
namespace outrun::platform {
namespace {
using driving::X87;
using driving::x87_float;
constexpr std::uint32_t EdgeSize=0x24u;
// Source geometry is borrowed only while a primitive group's edges or volume
// vertices are computed. Retained shadow records contain indices and values,
// never the mapped buffer pointer.
struct ShadowBufferRead {
    PcShadowServices& services;
    std::uint32_t buffer{};
    const std::uint8_t* data{};
    bool mapped{};
    ShadowBufferRead(PcShadowServices& s,std::uint32_t object,std::uint32_t group,bool indices,std::uint32_t& size)
        :services(s){
        if(s.geometry){
            const auto source=s.geometry(object,group,indices);
            data=source.data;
            size=source.size;
            return;
        }
        const auto field=object+(indices?4u:8u);
        const auto slot=s.m.u32(field)+s.reloc(field)+group*(indices?4u:16u);
        buffer=s.m.u32(slot);
        const auto view=s.d.buffer_read_view(buffer);
        if(view.data&&view.size){data=view.data;size=view.size;return;}
        data=s.lock(buffer,indices?0u:0x10u,size);mapped=data!=nullptr;
    }
    ShadowBufferRead(const ShadowBufferRead&)=delete;
    ShadowBufferRead& operator=(const ShadowBufferRead&)=delete;
    void close(){
        if(!mapped)return;
        mapped=false;data=nullptr;
        services.d.unlock(buffer);
    }
    ~ShadowBufferRead(){
        // Normal completion closes explicitly so an unlock failure is reported
        // by with_shadow. During unwinding preserve the original failure.
        try{close();}catch(...){OR2_PORT_FAULT();}
    }
};
// 5B2F68[model] -> 0x128-byte layout (5B0CB8..): +08 / +10 shadow model IDs.
std::uint32_t layout_word(std::int32_t model,std::uint32_t offset){
    if(model<0||model>=30)throw std::out_of_range("46BA20 model outside 5B2F68's thirty layouts");
    std::uint32_t v;std::memcpy(&v,EmbeddedVehicleLayouts+std::size_t(model)*0x128u+offset,4);return v;
}
// 77FF30..77FF8F (.data, never written): the six darkening vertices (x, y, z, rhw).
constexpr std::uint32_t Quad77ff30[6][4]={{0,0,0,0x3f800000u},{0x44200000u,0,0,0x3f800000u},{0,0x43dc0000u,0,0x3f800000u},
    {0x44200000u,0x43dc0000u,0,0x3f800000u},{0,0x43f00000u,0,0x3f800000u},{0x44200000u,0x43f00000u,0,0x3f800000u}};
struct Model {
    PcShadowServices& s;
    std::uint32_t p(std::uint32_t field)const{return s.m.u32(field)+s.reloc(field);}
    std::uint32_t u(std::uint32_t a)const{return s.m.u32(a);}
};
// 421680(edges, V, i0, i1, normal) with EAX = count, EDX = first edge of the group.
std::uint32_t add_edge_421680(PcRaceMemory& m,std::uint32_t count,std::uint32_t start,std::uint32_t edges,const std::uint8_t* v,
    std::uint32_t i0,std::uint32_t i1,const float n[3]){
    auto same=[&](std::uint32_t a,std::uint32_t b){return std::memcmp(v+std::size_t(a)*4u,v+std::size_t(b)*4u,12)==0;};
    auto put_normal=[&](std::uint32_t at){for(unsigned k=0;k<3;++k)m.putf(at+k*4,n[k]);};
    for(std::uint32_t e=start;e<count;++e){
        const std::uint32_t r=edges+e*EdgeSize;
        if(!same(m.u32(r),i1))continue;
        if(!same(m.u32(r+4),i0))continue;
        const std::int8_t faces=std::int8_t(m.u8(r+0x20));
        if(std::int32_t(faces)+1>1)break;                       // a third face: new edge
        m.put8(r+0x20,std::uint8_t(faces+1));
        put_normal(r+0x14);return count;
    }
    const std::uint32_t r=edges+count*EdgeSize;
    m.put32(r,i0);m.put8(r+0x20,0);m.put32(r+4,i1);put_normal(r+8);
    return count+1u;
}
// Port: 421680 with the scan replaced by a lookup, same records (traffic shadow volumes built in a
// race: 4 to 7 ms on the Switch's game thread for one car model, the C2C stutters, 2026-11-22).
// 421680 stops at the first edge of the group (scan order) whose ends match (i1, i0) by position:
// it takes its second face, or (already two) a new edge is added. Edges are only appended, so that
// first edge never changes: the map keeps, by the positions of (first end, second end), the lowest
// edge index added with them.
struct EdgeKey {
    std::array<std::uint8_t,24> b;
    bool operator==(const EdgeKey& o)const{return b==o.b;}
};
struct EdgeKeyHash {
    std::size_t operator()(const EdgeKey& k)const{std::uint64_t h=1469598103934665603ull;for(const auto c:k.b){h^=c;h*=1099511628211ull;}return std::size_t(h);}
};
using EdgeIndex=std::unordered_map<EdgeKey,std::uint32_t,EdgeKeyHash>;
EdgeKey edge_key(const std::uint8_t* v,std::uint32_t a,std::uint32_t b){
    EdgeKey k;std::memcpy(k.b.data(),v+std::size_t(a)*4u,12);std::memcpy(k.b.data()+12,v+std::size_t(b)*4u,12);return k;}
std::uint32_t add_edge_indexed(PcRaceMemory& m,EdgeIndex& index,std::uint32_t count,std::uint32_t edges,const std::uint8_t* v,
    std::uint32_t i0,std::uint32_t i1,const float n[3]){
    auto put_normal=[&](std::uint32_t at){for(unsigned k=0;k<3;++k)m.putf(at+k*4,n[k]);};
    if(const auto found=index.find(edge_key(v,i1,i0));found!=index.end()){
        const std::uint32_t r=edges+found->second*EdgeSize;
        const std::int8_t faces=std::int8_t(m.u8(r+0x20));
        if(std::int32_t(faces)+1<=1){m.put8(r+0x20,std::uint8_t(faces+1));put_normal(r+0x14);return count;}
    }
    const std::uint32_t r=edges+count*EdgeSize;
    m.put32(r,i0);m.put8(r+0x20,0);m.put32(r+4,i1);put_normal(r+8);
    index.emplace(edge_key(v,i0,i1),count);   // kept if an earlier edge has these ends
    return count+1u;
}
// The retail traffic casters have open, planar wheel/chassis and tank ends.
// Z-fail requires a closed caster: omitting its unlit boundary leaves an open
// volume and can cancel most of a truck's shadow. Add the missing adjacent
// face normals once, without changing the visible model or adding per-frame
// triangles. The silhouette fan then closes the resulting volume normally.
void seal_shadow_boundaries(PcRaceMemory& m,std::uint32_t edges,std::uint32_t start,std::uint32_t count,const std::uint8_t* vb){
    std::vector<std::uint32_t> boundary;
    for(auto i=start;i<count;++i)if(!m.u8(edges+i*EdgeSize+0x20))boundary.push_back(i);
    auto vertex=[&](std::uint32_t edge,unsigned end){
        std::array<float,3> p;std::memcpy(p.data(),vb+std::size_t(m.u32(edges+edge*EdgeSize+end*4))*4,12);return p;};
    std::vector<bool> visited(boundary.size());
    for(std::size_t first=0;first<boundary.size();++first){
        if(visited[first])continue;
        std::vector<std::size_t> loop;auto next=first;bool closed=false;
        for(std::size_t step=0;step<boundary.size();++step){
            if(visited[next])break;
            visited[next]=true;loop.push_back(next);
            const auto end=vertex(boundary[next],1);std::size_t match=boundary.size();unsigned matches=0;
            for(std::size_t i=0;i<boundary.size();++i)if(vertex(boundary[i],0)==end){match=i;++matches;}
            if(matches!=1)break;
            if(match==first){closed=true;break;}
            next=match;
        }
        if(!closed||loop.size()<3)continue;
        std::array<double,3> normal{};const auto origin=vertex(boundary[first],0);
        double extent=0;
        for(const auto i:loop){const auto a=vertex(boundary[i],0),b=vertex(boundary[i],1);
            for(unsigned k=0;k<3;++k){
                const auto j=(k+1)%3,l=(k+2)%3;
                normal[k]-=double(a[j]-origin[j])*(b[l]-origin[l])-double(a[l]-origin[l])*(b[j]-origin[j]);
                extent=std::max(extent,std::fabs(double(a[k])-origin[k]));
            }
        }
        const double length=std::sqrt(normal[0]*normal[0]+normal[1]*normal[1]+normal[2]*normal[2]);
        if(!(length>1e-12))continue;
        for(auto& v:normal)v/=length;
        bool planar=true;
        for(const auto i:loop){const auto a=vertex(boundary[i],0);double distance=0;
            for(unsigned k=0;k<3;++k)distance+=(double(a[k])-origin[k])*normal[k];
            if(std::fabs(distance)>std::max(1e-5,extent*1e-5))planar=false;
        }
        if(!planar)continue;
        for(const auto i:loop){const auto at=edges+boundary[i]*EdgeSize;
            for(unsigned k=0;k<3;++k)m.putf(at+0x14+k*4,float(normal[k]));
            m.put8(at+0x20,1);
        }
    }
}
}
std::uint32_t shadow_build_420e50(PcShadowServices& s,std::uint32_t id,std::uint32_t object,std::uint32_t kind,bool closed){
    auto& m=s.m;const Model mo{s};
    std::uint32_t o=0;
    if(id!=0xffffffffu){
        std::uint32_t count=0,table=0;
        if(s.bank(id>>16,count,table)&&(id&0xffffu)<count)o=table+(id&0xffffu)*0x3cu;
    }
    m.put32(object+0x1c,o);
    if(!o)return 1;
    // Sizes from the first draw of each primitive record of the object's group.
    const std::uint32_t n=m.u32(mo.p(o+0x1c)+0x28);
    const std::uint32_t entry=mo.p(o+0x20)+n*8u;
    const std::uint32_t first=m.u32(entry);
    const std::int32_t prims=m.i32(entry+4);
    std::uint32_t edges=0,vertices=0;
    for(std::int32_t k=0;k<prims;++k){
        const std::uint32_t prim=mo.p(o+0x24)+(first+std::uint32_t(k))*0x14u;
        const std::uint32_t draw=mo.p(o+0x28)+m.u32(prim+4)*0x20u;
        std::uint32_t range=mo.p(o+0x2c)+m.u32(draw+8)*0x10u;
        for(std::int32_t r=0;r<m.i32(draw+0xc);++r,range+=0x10u){
            if(m.u32(range)==6u)m.put32(range,5u);
            const std::uint32_t t=m.u32(range);
            const std::uint32_t mult=(t==4u||t==5u)?3u:0u;
            const std::uint32_t c=m.u32(range+8)*mult;
            edges+=c;vertices+=c*4u;
        }
    }
    const std::uint32_t edge_bytes=((edges*9u)*4u+0x1fu)&~0x1fu;
    const std::uint32_t range_bytes=(std::uint32_t(prims)*8u+0x1fu)&~0x1fu;
    const std::uint32_t vertex_bytes=(vertices*(closed?24u:12u)+0x1fu)&~0x1fu;
    const std::uint32_t total=vertex_bytes+range_bytes+edge_bytes;
    m.put32(object+8,kind);m.put32(object+4,0);
    const std::uint32_t block=s.malloc(total+8u);
    const std::uint32_t tail=block+total;
    m.put32(tail,block);m.put32(tail+4,0);
    m.put32(object+0x98,tail);
    if(m.u32(tail)==0u)return 0x8876017cu;
    m.put32(object+0xc,block);
    m.put32(object+0x14,block+edge_bytes);
    m.put32(object+0x10,block+edge_bytes+range_bytes);
    for(unsigned q=0;q<6;++q){
        const std::uint32_t v=object+0x20+q*0x14u;
        for(unsigned k=0;k<4;++k)m.put32(v+k*4,Quad77ff30[q][k]);
        m.put32(v+0x10,q<4?0x5f000000u:0u);
        m.putf(v,x87_float(X87(s.screen_740c94)*X87(m.f32(v))));
        m.putf(v+4,x87_float(X87(s.screen_740c98)*X87(m.f32(v+4))));
    }
    shadow_edges_4211f0(s,object,closed);
    return 0;
}
void shadow_edges_4211f0(PcShadowServices& s,std::uint32_t object,bool closed){
    auto& m=s.m;const Model mo{s};
    const std::uint32_t o=m.u32(object+0x1c),edges=m.u32(object+0xc);
    const std::uint32_t n=m.u32(mo.p(o+0x1c)+0x28);
    const std::uint32_t entry=mo.p(o+0x20)+n*8u;
    const std::int32_t prims=m.i32(entry+4);
    std::uint32_t prim=mo.p(o+0x24)+m.u32(entry)*0x14u;
    std::uint32_t count=0;
    for(std::int32_t k=0;k<prims;++k,prim+=0x14u){
        const std::uint32_t g=m.u32(prim);
        const std::uint32_t group=mo.p(o+0x30)+g*0x2cu;
        std::uint32_t ib_size=0,vb_size=0;
        ShadowBufferRead ib_read(s,o,g,true,ib_size);
        ShadowBufferRead vb_read(s,o,g,false,vb_size);
        const std::uint8_t* ib=ib_read.data;
        const std::uint8_t* vb=vb_read.data;
        if(!ib||!vb)throw std::runtime_error("4211F0: shadow model buffer not lockable");
        const std::uint32_t stride=m.u32(group+0x24)>>2;
        const std::uint32_t start=count;
        EdgeIndex edge_index;   // this group's edges (add_edge_indexed)
        // OR2_SHADOW_EDGE_SCAN=1 (development A/B): the original scan.
        static const bool scan=OR2_ENV_ON("OR2_SHADOW_EDGE_SCAN");
        auto add=[&](std::uint32_t cnt,const std::uint8_t* V,std::uint32_t a,std::uint32_t b,const float nrm[3]){
            return scan?add_edge_421680(m,cnt,start,edges,V,a,b,nrm):add_edge_indexed(m,edge_index,cnt,edges,V,a,b,nrm);};
        auto index=[&](std::uint32_t i)->std::uint32_t{
            if(std::size_t(i)*2u+2u>ib_size)throw std::out_of_range("4211F0 index outside the index buffer");
            std::uint16_t x;std::memcpy(&x,ib+std::size_t(i)*2u,2);return x;};
        auto vertex=[&](std::uint32_t f)->const float*{
            if(std::size_t(f)*4u+12u>vb_size)throw std::out_of_range("4211F0 vertex outside the vertex buffer");
            return reinterpret_cast<const float*>(vb+std::size_t(f)*4u);};
        auto rd=[&](std::uint32_t f,unsigned c){float x;std::memcpy(&x,vertex(f)+c,4);return x;};
        // Face normal of (v0, v1, v2) as 4211F0 computes it (d1 = v2 - v1, d2 = v0 - v1).
        auto face=[&](std::uint32_t a,std::uint32_t b,std::uint32_t c,float nrm[3]){
            const X87 d1x=X87(rd(c,0))-X87(rd(b,0)),d1y=X87(rd(c,1))-X87(rd(b,1)),d1z=X87(rd(c,2))-X87(rd(b,2));
            const float d2x=x87_float(X87(rd(a,0))-X87(rd(b,0))),d2y=x87_float(X87(rd(a,1))-X87(rd(b,1)));
            const X87 d2z=X87(rd(a,2))-X87(rd(b,2));
            const float nx=x87_float(d2z*d1y-d1z*X87(d2y));
            const float ny=x87_float(d1z*X87(d2x)-d2z*d1x);
            const float nz=x87_float(d1x*X87(d2y)-X87(d2x)*d1y);
            const auto u=driving::pc_d3dx_vec3_normalize({nx,ny,nz});
            nrm[0]=u[0];nrm[1]=u[1];nrm[2]=u[2];
        };
        const std::int32_t draws=m.i32(prim+0xc);
        std::uint32_t draw=mo.p(o+0x28)+m.u32(prim+4)*0x20u;
        for(std::int32_t dk=0;dk<draws;++dk,draw+=0x20u){
            const std::uint32_t base=m.u32(draw);
            std::uint32_t range=mo.p(o+0x2c)+m.u32(draw+8)*0x10u;
            for(std::int32_t r=0;r<m.i32(draw+0xc);++r,range+=0x10u){
                const std::uint32_t type=m.u32(range);
                if(type==5u){
                    const std::uint32_t begin=m.u32(range+4)+base,end=m.u32(range+8)+begin;
                    std::uint32_t parity=0;
                    for(std::uint32_t i=begin;i<end;++i,++parity){
                        const std::uint32_t v0=(index(i)+base)*stride;
                        std::uint32_t v1,v2;
                        if(parity&1u){v1=index(i+2);v2=index(i+1);}else{v1=index(i+1);v2=index(i+2);}
                        v1=(v1+base)*stride;v2=(v2+base)*stride;
                        if(v0==v1||v1==v2||v2==v0)continue;
                        float nrm[3];face(v0,v1,v2,nrm);
                        const std::uint8_t* V=vb;
                        count=add(count,V,v0,v1,nrm);
                        count=add(count,V,v1,v2,nrm);
                        count=add(count,V,v2,v0,nrm);
                    }
                }else if(type==4u){
                    const std::uint32_t begin=m.u32(range+4)+base,end=begin+m.u32(range+8)*3u;
                    for(std::uint32_t i=begin;i<end;i+=3){
                        const std::uint32_t v2=(index(i+2)+base)*stride,v1=(index(i+1)+base)*stride,v0=(index(i)+base)*stride;
                        float nrm[3];face(v0,v1,v2,nrm);
                        count=add(count,vb,v0,v1,nrm);
                        count=add(count,vb,v1,v2,nrm);
                        count=add(count,vb,v2,v0,nrm);
                    }
                }
            }
        }
        const std::uint32_t out=m.u32(object+0x14)+std::uint32_t(k)*8u;
        m.put32(out,start);m.put32(out+4,count);
        if(closed&&!OR2_ENV_ON("OR2_TRAFFIC_SHADOW_OPEN_MESH"))seal_shadow_boundaries(m,edges,start,count,vb);
        vb_read.close();ib_read.close();
    }
}
namespace {
// Edge record of 4211F0 (0x24): two vertex float indices, the normals of
// its one or two faces, and the face count minus one.
#if defined(__GNUC__)||defined(__clang__)
#define OR2_SHADOW_RECORD struct __attribute__((may_alias))
#else
#define OR2_SHADOW_RECORD struct   // MSVC: no type-based alias optimisation
#endif
OR2_SHADOW_RECORD ShadowEdge {
    std::uint32_t vertex[2];     // +00 float index in the vertex buffer
    float normal[2][3];          // +08 first face, +14 second face
    std::int8_t faces;           // +20 0: one face, 1: two faces
    std::uint8_t pad[3];
};
static_assert(sizeof(ShadowEdge)==EdgeSize);
}
// 421850(vertices) (EAX = the edge, EDX = the light, ECX = the output): the edge's face +8 (and
// +14 for a two-face edge) against the light (n . light < 0: dark); a one-face edge with a lit
// face, or a two-face edge whose faces disagree, writes the quad extruded away from the light
// (six vertices; the far ends minus the light vector), wound by which face is lit. True when
// written. (Vertex indices past the locked buffer are refused: the EXE would read past it.)
static bool shadow_edge_421850(const ShadowEdge& edge,const float light[3],const std::uint8_t* vb,std::uint32_t size,PcRaceMemory& m,std::uint32_t out,bool closed,bool single24){
    auto lit=[&](const float nrm[3]){return shadow_face_lit(nrm,light,single24);};
    const bool front=lit(edge.normal[0]);
    bool reversed=false;
    if(edge.faces==0){if(!front)return false;}
    else{
        const bool back=lit(edge.normal[1]);
        if(front==back)return false;     // both lit or both dark: not on the silhouette
        reversed=back;
    }
    auto vertex=[&](std::uint32_t f,float r[3]){
        if(std::size_t(f)*4u+12u>size)throw std::out_of_range("421850 vertex outside the vertex buffer");
        std::memcpy(r,vb+std::size_t(f)*4u,12);};
    float a[3],b[3];vertex(edge.vertex[0],a);vertex(edge.vertex[1],b);
    float al[3],bl[3];
    for(unsigned c=0;c<3;++c){al[c]=shadow_extrude(a[c],light[c],single24);bl[c]=shadow_extrude(b[c],light[c],single24);}
    auto* v=reinterpret_cast<float*>(m.at(out,closed?0x90u:0x48u,true));
    auto put=[&](unsigned slot,const float p[3]){std::memcpy(v+slot*3u,p,12);};
    if(!reversed){put(0,a);put(1,b);put(2,al);put(3,b);put(4,bl);put(5,al);}
    else{put(0,b);put(1,a);put(2,bl);put(3,bl);put(4,a);put(5,al);}
    if(closed){
        // The silhouette edges form loops. Fan each loop to the model origin
        // and its extruded copy to close both ends for the depth-fail test.
        const float origin[3]{},far_origin[3]{-light[0],-light[1],-light[2]};
        put(6,reversed?a:b);put(7,reversed?b:a);put(8,origin);
        put(9,reversed?bl:al);put(10,reversed?al:bl);put(11,far_origin);
    }
    return true;
}
// 421740: the silhouette edges for the light (model space): an edge whose
// one face is lit, or whose two faces disagree, becomes a quad extruded
// away from the light (six vertices, two triangles, wound by which face is
// lit); the count goes to object +18.
void shadow_silhouette_421740(PcShadowServices& s,std::uint32_t object,const float light[3],bool closed){
    OR2_PERF_ZONE("shadow silhouette");
    auto& m=s.m;const Model mo{s};
    const bool single24=driving::x87_precision()==driving::X87Precision::Single24&&!OR2_ENV_ON("OR2_SHADOW_REFERENCE_MATH");
    const std::uint32_t o=m.u32(object+0x1c);
    const std::uint32_t n=m.u32(mo.p(o+0x1c)+0x28);
    const std::uint32_t entry=mo.p(o+0x20)+n*8u;
    std::uint32_t prim=mo.p(o+0x24)+m.u32(entry)*0x14u;
    std::uint32_t out=m.u32(object+0x10),ranges=m.u32(object+0x14);
    const std::uint32_t edges=m.u32(object+0xc);
    std::uint32_t total=0;
    const std::int32_t prims=m.i32(entry+4);
    for(std::int32_t k=0;k<prims;++k,prim+=0x14u,ranges+=8u){
        std::uint32_t size=0;
        ShadowBufferRead vb_read(s,o,m.u32(prim),false,size);
        const std::uint8_t* vb=vb_read.data;
        if(!vb)throw std::runtime_error("421740: shadow model vertex buffer not lockable");
        std::uint32_t range[2];std::memcpy(range,m.at(ranges,8),8);   // first edge, end
        for(std::uint32_t e=range[0];e<range[1];++e){
            const auto& edge=*reinterpret_cast<const ShadowEdge*>(m.at(edges+e*EdgeSize,EdgeSize));
            if(shadow_edge_421850(edge,light,vb,size,m,out,closed,single24)){
                out+=closed?0x90u:0x48u;total+=closed?8u:4u;
            }
        }
        vb_read.close();
    }
    m.put32(object+0x18,total);
}
void shadow_alloc_46ba20(PcShadowServices& s,std::uint32_t car){
    auto& m=s.m;
    const std::int32_t model=std::int8_t(m.u8(car+0x11));
    for(const std::uint32_t slot:{0u,8u}){
        const std::uint32_t id=layout_word(model,slot==0u?8u:0x10u);
        if(id==0xffffffffu)continue;
        const std::uint32_t block=s.malloc(0xa8u);
        const std::uint32_t tail=block+0xa0u;
        m.put32(tail,block);m.put32(tail+4,0);
        m.put32(car+0x2b8+slot,tail);
        const std::uint32_t object=m.u32(tail);
        m.put32(car+0x2bc+slot,object);
        (void)shadow_build_420e50(s,id,object,3);
    }
}
void shadow_free_46bb20(PcShadowServices& s,std::uint32_t car){
    auto& m=s.m;
    const std::int32_t model=std::int8_t(m.u8(car+0x11));
    for(const std::uint32_t slot:{0u,8u}){
        if(layout_word(model,slot==0u?8u:0x10u)==0xffffffffu)continue;
        const std::uint32_t object=m.u32(car+0x2bc+slot);
        s.free_tail(object+0x98u);                                   // 4211D0
        s.free_tail(car+0x2b8+slot);
        m.put32(car+0x2bc+slot,0);
    }
}
namespace {
struct States {
    PcSceneServices& d;
    void rs(std::uint32_t k,std::uint32_t v){if(pc_get_render_state(d,k)!=v)pc_set_render_state(d,k,v);}
    void tss(std::uint32_t st,std::uint32_t k,std::uint32_t v){if(pc_get_texture_stage_state(d,st,k)!=v)pc_set_texture_stage_state(d,st,k,v);}
};
void save_textures(PcShadowFrame& f,PcSceneServices& d){for(std::uint32_t k=0;k<4;++k)f.saved_955a30[k]=pc_get_texture(d,k);}
void restore_textures(PcShadowFrame& f,PcSceneServices& d){
    for(std::uint32_t k=0;k<4;++k){
        const std::uint32_t t=f.saved_955a30[k];
        pc_set_texture(d,k,t);
        if(t){pc_release_texture_reference(d,t);f.saved_955a30[k]=0;}
    }
}
std::array<float,16> shadow_projection_matrix(PcShadowFrame& f){
    auto vp=render_state::load(f.fl.g.transform().view_projection);
    if(render_worker_running()&&!render_worker_thread()){
        const auto& mirror=render_worker_view_mirror();std::array<float,16> view,projection;
        std::memcpy(view.data(),mirror.words.data(),64);std::memcpy(projection.data(),mirror.words.data()+16,64);
        vp=driving::render_math::matrix_multiply(view,projection);
    }
    std::array<float,16> world;const auto current=f.matrices.current();
    for(unsigned k=0;k<16;++k)world[k]=current.f32(k*4);
    return driving::render_math::matrix_multiply(world,vp);
}
// Typed shadows (render/typed_renderer.hpp, the renderer that replaces the D3D9 route; OR2_TYPED_SHADOWS=1 while it is
// qualified): the same volumes and resolve quad, as one typed pass each, with the D3D9 states of this file turned into
// precompiled materials. The device's own state calls stay (the code after relies on the states they leave); only the
// draws go to the typed frame. Without a typed backend the D3D9 draws run; a refusal is reported and draws nothing.
namespace typed_shadow {
namespace t=render::typed;
enum class Volume:unsigned {IncrementCcw,DecrementCw,TrafficTwoSided,TrafficCcw,TrafficCw,Count};
struct Materials {
    t::Resources* owner{};bool failed{};
    std::array<t::MaterialHandle,unsigned(Volume::Count)> volume{};t::MaterialHandle darken_keep,darken_zero;
};
bool requested(){static const bool on=render::typed::family_requested("OR2_TYPED_SHADOWS");return on;}
// The effects' native programs (tools/generate_switch_typed_shaders.py effect_programs): ProgramKind::Shadow with a
// fixed vertex function naming the effect (1 shadow volume, 2 screen colour quad).
t::MaterialDesc effect(std::uint8_t id){
    t::MaterialDesc d;d.program=t::ProgramKind::Shadow;
    d.model_function.vertex.family=t::AuthoredVertexFamily::Fixed;d.model_function.vertex.function=id;return d;
}
const Materials* materials(t::Resources& r){
    static Materials m;
    if(m.owner==&r)return m.failed?nullptr:&m;
    m=Materials{};m.owner=&r;
    // 421A90: ZWRITE off, colour writes off, stencil on (ALWAYS, ref 1, masks FF), FAIL/ZFAIL keep; the depth test kept.
    t::VertexLayout xyz;xyz.count=1;xyz.elements[0]={t::VertexSemantic::Position,t::VertexComponent::Float,0,0,3,0};xyz.strides[0]=12u;
    auto volume=[&](t::Cull cull,t::StencilFace front,t::StencilFace back){
        auto d=effect(1);d.layout=xyz;auto& q=d.raster;
        q.cull=cull;q.depth_test=true;q.depth_write=false;q.depth_comparison=t::Compare::LessEqual;q.colour_write=0;
        q.stencil=true;q.stencil_reference=1;q.stencil_read_mask=q.stencil_write_mask=0xffu;q.front=front;q.back=back;
        return r.create_material(d);
    };
    using O=t::StencilOperation;
    const t::StencilFace incr{t::Compare::Always,O::Keep,O::Keep,O::IncrementClamp},decr{t::Compare::Always,O::Keep,O::Keep,O::DecrementClamp};
    const t::StencilFace zincr{t::Compare::Always,O::Keep,O::IncrementWrap,O::Keep},zdecr{t::Compare::Always,O::Keep,O::DecrementWrap,O::Keep};
    m.volume[unsigned(Volume::IncrementCcw)]=volume(t::Cull::CounterClockwise,incr,incr);
    m.volume[unsigned(Volume::DecrementCw)]=volume(t::Cull::Clockwise,decr,decr);
    m.volume[unsigned(Volume::TrafficTwoSided)]=volume(t::Cull::None,zincr,zdecr);
    m.volume[unsigned(Volume::TrafficCcw)]=volume(t::Cull::CounterClockwise,zincr,zincr);
    m.volume[unsigned(Volume::TrafficCw)]=volume(t::Cull::Clockwise,zdecr,zdecr);
    // 4220F0: XYZRHW | DIFFUSE, depth off, alpha blend SRCALPHA / INVSRCALPHA, stencil LESS ref 0 (where a volume counted),
    // pass KEEP, or ZERO when the owner clears its counter (traffic, clear_stencil).
    t::VertexLayout screen;screen.count=2;
    screen.elements[0]={t::VertexSemantic::ScreenPosition,t::VertexComponent::Float,0,0,4,0};
    screen.elements[1]={t::VertexSemantic::Colour,t::VertexComponent::ColourBgra8,0,0,4,16};
    screen.strides[0]=std::uint32_t(sizeof(render::NativeSpriteVertex));
    auto darken=[&](O pass){
        auto d=effect(2);d.layout=screen;auto& q=d.raster;
        q.cull=t::Cull::CounterClockwise;q.depth_test=false;q.depth_write=false;
        q.blend=true;q.source_blend=t::BlendFactor::SourceAlpha;q.destination_blend=t::BlendFactor::InverseSourceAlpha;
        q.stencil=true;q.stencil_reference=0;q.stencil_read_mask=q.stencil_write_mask=0xffu;
        q.front=q.back={t::Compare::Less,O::Keep,O::Keep,pass};
        return r.create_material(d);
    };
    m.darken_keep=darken(O::Keep);m.darken_zero=darken(O::Zero);
    for(const auto& h:m.volume)if(!h.valid())m.failed=true;
    if(!m.darken_keep.valid()||!m.darken_zero.valid())m.failed=true;
    if(m.failed)std::fprintf(stderr,"[typed shadows] effect materials refused: shadows not drawn\n");
    return m.failed?nullptr:&m;
}
void refused(const char* what,t::SubmitResult r){
    static unsigned told=0;
    if(++told<=8u)std::fprintf(stderr,"[typed shadows] %s refused (status %u, element %u)\n",what,unsigned(r.status),unsigned(r.element));
}
// The scene's back buffer (colour, depth / stencil) under the current viewport.
t::PassDesc back_buffer_pass(t::Resources& r,PcSceneServices& d){
    t::PassDesc p;p.colour.target=p.depth.target=r.back_buffer();
    t::set_pass_viewport(p,pc_render_viewport(d));
    return p;
}
// The typed backend when typed shadows are requested and published (else the D3D9 draws run).
struct Session { t::Resources* resources{};t::Frame* frame{};const Materials* materials{};bool active{}; };
Session session(){
    Session s;if(!requested())return s;
    auto& b=render::typed::backend();s.resources=b.resources.load(std::memory_order_acquire);s.frame=b.frame.load(std::memory_order_acquire);
    if(!s.resources||!s.frame)return s;
    s.active=true;s.materials=materials(*s.resources);   // null: refused, reported, nothing drawn
    return s;
}
template<class Submission>
void submit(const Session& ts,PcSceneServices& d,PcFlushContext& flush,const char* what,Submission&& submission){
    const auto failed=[&]{if(flush.typed_destination_failed)*flush.typed_destination_failed=true;};
    if(!ts.materials){failed();return;}
    const auto pass=flush.typed_destination?*flush.typed_destination:back_buffer_pass(*ts.resources,d);
    if(const auto r=ts.frame->begin_pass(pass,t::PassBlock{});!r){refused(what,r);failed();return;}
    const auto recorded=submission(*ts.frame);
    const auto ended=ts.frame->end_pass();
    if(auto* clear=flush.typed_pending_clear;clear&&pass.clear_colour){
        if(recorded||ended)clear->consume();
        if(recorded&&ended)clear->merged_with_draw=true;
    }
    if(!recorded){refused(what,recorded);failed();}
    else if(!ended){refused(what,ended);failed();}
}
// The volume: XYZ triangles through the EXE's vertex program 623E38 (clip = transpose(world x view x projection),
// the matrix 410F90 slot 6 and the flush upload to c64..67), one draw per D3D9 draw of 421A90.
void volume(const Session& ts,PcSceneServices& d,PcFlushContext& flush,const std::uint8_t* data,std::uint32_t triangles,const std::array<float,16>& world_view_projection,
            const Volume* kinds,unsigned kind_count){
    submit(ts,d,flush,"shadow volume",[&](t::Frame& frame){
        auto shadows=std::make_shared<t::ShadowSubmission>();
        t::TransformRecord transform;transform.clip=driving::pc_d3dx_matrix_transpose(world_view_projection);
        shadows->transforms.push_back(transform);
        const std::size_t count=std::size_t(triangles)*3u;
        static_assert(sizeof(t::ShadowVertex)==12u,"XYZ vertex");
        if(reinterpret_cast<std::uintptr_t>(data)%alignof(t::ShadowVertex)==0u){   // copied once, without zero-filling first
            const auto* in=reinterpret_cast<const t::ShadowVertex*>(data);shadows->vertices.assign(in,in+count);
        }else{shadows->vertices.resize(count);std::memcpy(shadows->vertices.data(),data,count*12u);}
        shadows->draws.reserve(kind_count);
        for(unsigned k=0;k<kind_count;++k)shadows->draws.push_back({ts.materials->volume[unsigned(kinds[k])],0u,triangles*3u,0u});
        return frame.submit_shadows(std::move(shadows));
    });
}
// The resolve quad: the screen strip (x, y, z, rhw, colour) where a volume left a count.
void darken(const Session& ts,PcSceneServices& d,PcFlushContext& flush,const std::uint8_t* strip,std::uint32_t vertices,bool zero){
    submit(ts,d,flush,"shadow resolve",[&](t::Frame& frame){
        auto quads=std::make_shared<t::SpriteSubmission>();quads->family=t::Family::Shadows;
        quads->vertices.resize(vertices);
        for(std::uint32_t k=0;k<vertices;++k){
            ShadowScreenVertex v;std::memcpy(&v,strip+std::size_t(k)*sizeof v,sizeof v);
            auto& o=quads->vertices[k];o.position={v.x,v.y,v.z,v.rhw};o.colour=v.colour;
        }
        t::SpriteDraw draw;draw.material=zero?ts.materials->darken_zero:ts.materials->darken_keep;
        draw.topology=t::Topology::TriangleStrip;draw.first_vertex=0;draw.vertex_count=vertices;draw.uv_count=1;
        quads->draws.push_back(draw);
        return frame.submit_sprites(std::move(quads));
    });
}
}
// 421A90.
void volume_421a90(PcShadowServices& s,PcShadowFrame& f,std::uint32_t object){
    OR2_PERF_ZONE("shadow volume submission");
    auto& m=s.m;auto& d=s.d;States st{d};
    const std::int32_t count=m.i32(object+0x18);
    if(count<=0)return;
    render_reset_states_408880(f.fl,f.layer_7d25f0);
    st.rs(0x0e,0);st.rs(0x34,1);st.rs(0x09,1);st.rs(0x38,8);st.rs(0x36,1);st.rs(0x35,1);st.rs(0x39,1);st.rs(0x3a,0xff);st.rs(0x3b,0xff);
    st.rs(0x0f,0);st.rs(0xa8,0);st.rs(0x13,2);st.rs(0x14,1);
    for(std::uint32_t k=0;k<4;++k){
        pc_set_texture(d,k,0);
        st.tss(k,3,1);st.tss(k,1,3);st.tss(k,6,1);st.tss(k,4,3);st.tss(k,0x1c,1);
    }
    pc_set_effect_pixel_shader(d,0);pc_set_effect_fvf(d,2);
    {std::array<float,16> w{};const auto cur=f.matrices.current();for(unsigned k=0;k<16;++k)w[k]=cur.f32(k*4);
     render_set_matrix_410f90(f.fl,w,6);}                        // 95D9E0 = current, 411060
    pc_set_effect_vertex_shader(d,f.vertex_shader_955a40);
    const std::uint32_t triangles=std::uint32_t(count/2);
    const std::uint8_t* data=m.at(m.u32(object+0x10),std::size_t(triangles)*3u*12u);
    // Typed shadows: these draws become one typed pass at the end (the state calls stay for the code after).
    auto ts=typed_shadow::session();
    const bool compatibility_reference=!render::typed::native_renderer_required&&f.traffic&&OR2_ENV_ON("OR2_TRAFFIC_SHADOW_PASS_REFERENCE");
    if(compatibility_reference)ts.active=false;
    std::array<typed_shadow::Volume,2> typed_draws{};unsigned typed_count=0;   // at most two draws per volume
    auto draw=[&](typed_shadow::Volume kind){
        if(ts.active)typed_draws[typed_count++]=kind;
        else if constexpr(!render::typed::native_renderer_required)d.draw_primitive_up(4,triangles,data,0xc);
    };
    if(f.traffic){
        // volume_421a90 leaves STENCILPASS=ZERO for the original resolve.
        // An articulated vehicle starts another volume before resolving:
        // retaining ZERO here erases the cab wherever the trailer passes
        // the depth test, and performs unnecessary stencil writes there.
        if(!compatibility_reference)st.rs(0x37,1);
        // Nonzero winding unions overlapping body/wheel volumes. Parity
        // cancelled their intersections and punched holes through the shadow.
        // Each vehicle resolves and clears its counter before the next owner.
        if(d.two_sided_stencil_supported()){
            // The wrapping z-fail counter is order-independent. Both face
            // operations can share one geometry upload and one volume draw.
            st.rs(0x16,1);st.rs(185,1);st.rs(0x36,7);
            st.rs(186,1);st.rs(187,8);st.rs(188,1);st.rs(189,8);
            draw(typed_shadow::Volume::TrafficTwoSided);
            st.rs(185,0);
        }else{
            st.rs(0x16,3);st.rs(0x36,7);
            draw(typed_shadow::Volume::TrafficCcw);
            st.rs(0x16,2);st.rs(0x36,8);
            draw(typed_shadow::Volume::TrafficCw);
        }
        st.rs(0x36,1);st.rs(0x3a,0xff);st.rs(0x3b,0xff);
    }else{
        st.rs(0x16,3);st.rs(0x37,4);
        draw(typed_shadow::Volume::IncrementCcw);
        st.rs(0x16,2);st.rs(0x37,5);
        draw(typed_shadow::Volume::DecrementCw);
    }
    if(ts.active)typed_shadow::volume(ts,d,f.fl,data,triangles,shadow_projection_matrix(f),typed_draws.data(),typed_count);
    d.set_stream_source(0,0,0,0);
    st.rs(0x09,2);st.rs(0x0e,1);st.rs(0xa8,0xf);st.rs(0x0f,1);st.rs(0x16,2);st.rs(0x34,1);st.rs(0x38,8);st.rs(0x37,2);
    f.fl.g.w(0x89ede0)=0;f.fl.g.w(0x89ede8)=0;
}
// 4220F0.
void darken_4220f0(PcShadowServices& s,PcShadowFrame& f,std::uint32_t object){
    OR2_PERF_ZONE("shadow resolve submission");
    if(!object)return;
    auto& d=s.d;States st{d};
    st.rs(0x07,0);st.rs(0x34,1);st.rs(0x1b,1);st.rs(0x18,0);st.rs(0x13,5);st.rs(0x14,6);st.rs(0x16,3);
    // The resolve strip has diffuse colour/alpha and no texture coordinates.
    // Its fade comes only from the vertices. End the cascade after that
    // input so the previous material cannot redirect or replace it.
    st.tss(0,2,0);st.tss(0,1,2);st.tss(0,5,0);st.tss(0,4,2);st.tss(0,28,1);
    st.tss(1,1,1);
    st.rs(0x39,0);st.rs(0x38,2);st.rs(0x37,1);
    if(f.traffic||f.clear_stencil)st.rs(0x37,2);
    pc_set_effect_fvf(d,0x44);
    const auto* strip=s.m.at(object+0x20,6u*0x14u);
    std::array<ShadowScreenVertex,6> cropped;
    ShadowFadeStrip split;
    bool visible=true;
    if(f.traffic&&!OR2_ENV_ON("OR2_TRAFFIC_SHADOW_CROP_OFF")){
        std::memcpy(cropped.data(),strip,sizeof cropped);
        const auto matrix=shadow_projection_matrix(f);
        std::uint32_t viewport[6];pc_get_viewport_words(d,viewport);
        const auto vertices=std::size_t(s.m.u32(object+0x18)/2u)*3u;
        visible=traffic_shadow_crop(s.m.at(s.m.u32(object+0x10),vertices*12u),vertices,matrix,viewport,cropped,&split);
        if(OR2_ENV_ON("OR2_TRAFFIC_SHADOW_CROP_TRACE")){
            static std::uint64_t calls=0,bounded=0;static double full_area=0,crop_area=0;
            std::array<ShadowScreenVertex,6> saved;std::memcpy(saved.data(),strip,sizeof saved);
            const auto* original=saved.data();
            full_area+=double(original[1].x-original[0].x)*(original[4].y-original[0].y);
            if(visible)crop_area+=traffic_shadow_area(split.count?split.vertices.data():cropped.data(),split.count?split.count:6u);
            if(!visible||cropped[0].x!=original[0].x||cropped[0].y!=original[0].y||cropped[1].x!=original[1].x||cropped[4].y!=original[4].y)++bounded;
            if(++calls%256u==0||OR2_ENV_ON("OR2_TRAFFIC_SHADOW_CROP_TRACE_ALL"))std::fprintf(stdout,"[traffic-shadow-crop] draws=%llu bounded=%llu cleanup-area=%.4f%% alpha=%u\n",
                static_cast<unsigned long long>(calls),static_cast<unsigned long long>(bounded),full_area?100.0*crop_area/full_area:0.0,f.traffic_alpha);
        }
        strip=reinterpret_cast<const std::uint8_t*>(split.count?split.vertices.data():cropped.data());
    }
    if(visible&&f.traffic&&f.traffic_alpha<0x5fu){
        if(strip==s.m.at(object+0x20,6u*0x14u)){
            std::memcpy(cropped.data(),strip,sizeof cropped);
            strip=reinterpret_cast<const std::uint8_t*>(cropped.data());
        }
        traffic_shadow_alpha(split.count?split.vertices.data():cropped.data(),split.count?split.count:6u,f.traffic_alpha);
    }
    if(visible){
        if(const auto ts=typed_shadow::session();ts.active)typed_shadow::darken(ts,d,f.fl,strip,split.count?split.count:6u,f.traffic||f.clear_stencil);
        else if constexpr(!render::typed::native_renderer_required)d.draw_primitive_up(5,split.count?split.count-2u:4u,strip,0x14);
    }
    if(f.traffic){st.rs(0x3a,0xff);st.rs(0x3b,0xff);}
    st.rs(0x07,1);st.rs(0x34,0);st.rs(0x38,8);st.rs(0x37,1);st.rs(0x1b,0);st.rs(0x16,2);
    f.fl.g.w(0x89ede0)=0;f.fl.g.w(0x89ede8)=0;
}
}
void shadow_draw_422550(PcShadowServices& s,PcShadowFrame& f,std::uint32_t object,std::uint32_t light){
    auto& m=s.m;auto& ms=f.matrices;
    if(m.u32(object+0x1c)==0u)return;
    const float k=-25.f;                                             // 6282D0
    const X87 lx=X87(m.f32(light))*X87(k);
    const float ly=x87_float(X87(m.f32(light+4))*X87(k));
    const X87 lz=X87(m.f32(light+8))*X87(k);
    // Inline push: depth + 1; the next slot is a copy of the current one when
    // it exists (else the current slot is overwritten below).
    ++ms.depth;
    std::ptrdiff_t slot=ms.current_offset;
    if(ms.depth<ms.capacity){
        const auto cur=ms.current();
        for(unsigned q=0;q<64;++q)ms.storage.put8(std::size_t(slot+64+q),cur.u8(q));
        slot+=64;ms.current_offset=slot;
    }
    // 40A100: the 3x3 of the current matrix into a zeroed local, copied to the slot.
    std::array<std::uint8_t,64> local{};
    {const auto cur=ms.current();for(unsigned q:{0u,1u,2u,4u,5u,6u,8u,9u,10u}){const std::uint32_t w=cur.u32(q*4);std::memcpy(local.data()+q*4,&w,4);}}
    // The words 40A100 does not write (+0C/+1C/+2C/+30..+3C) are set to 0; the
    // stack slot receives the whole local matrix.
    for(unsigned q=0;q<64;++q)ms.storage.put8(std::size_t(slot+q),local[q]);
    const auto M=ms.storage.sub(std::size_t(slot),64);
    const X87 r0=(lz*X87(M.f32(8))+X87(ly)*X87(M.f32(4)))+lx*X87(M.f32(0));
    --ms.depth;
    const float x0=x87_float(r0);
    const float y0=x87_float((lz*X87(M.f32(0x18))+lx*X87(M.f32(0x10)))+X87(ly)*X87(M.f32(0x14)));
    const float z0=x87_float((lz*X87(M.f32(0x28))+lx*X87(M.f32(0x20)))+X87(ly)*X87(M.f32(0x24)));
    if(ms.depth>=0){slot-=64;ms.current_offset=slot;}
    const float l[3]{x0,y0,z0};
    shadow_silhouette_421740(s,object,l,f.traffic);
    save_textures(f,s.d);
    s.d.set_stream_source(0,0,0,0);s.d.set_stream_source(1,0,0,0);
    volume_421a90(s,f,object);
    restore_textures(f,s.d);
    render_reset_states_408880(f.fl,f.layer_7d25f0);
    const std::uint32_t frame=m.u32(object+4)+1u;
    m.put32(object+4,std::int32_t(frame)<m.i32(object+8)?frame:0u);
}
void shadow_darken_422740(PcShadowServices& s,PcShadowFrame& f,std::uint32_t object){
    save_textures(f,s.d);
    darken_4220f0(s,f,object);
    restore_textures(f,s.d);
    render_reset_states_408880(f.fl,f.layer_7d25f0);
}
}
