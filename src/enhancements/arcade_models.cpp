#include "enhancements/arcade_models.hpp"
#include "system/crc32_ieee.hpp"
#include "system/race_load_guard.hpp"
#include <atomic>
#include <chrono>
#include <cmath>
#include "enhancements/tweaks.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <initializer_list>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <mutex>
#include <set>
#include <string_view>
#include <thread>
#include <zlib.h>

namespace outrun::enhancements {
namespace {
std::uint32_t le32(const std::uint8_t* p){return std::uint32_t(p[0])|std::uint32_t(p[1])<<8|std::uint32_t(p[2])<<16|std::uint32_t(p[3])<<24;}
void put32(std::vector<std::uint8_t>& b,std::size_t at,std::uint32_t v){std::memcpy(b.data()+at,&v,4);}
std::vector<std::uint8_t> read_file(const std::string& path){
    // One read (an istreambuf_iterator copy goes a byte at a time; texture_packs.cpp read_whole_file).
    std::vector<std::uint8_t> bytes;
    std::ifstream in(path,std::ios::binary|std::ios::ate);if(!in)return bytes;
    const auto size=in.tellg();if(size<=0)return bytes;
    bytes.resize(std::size_t(size));in.seekg(0);
    if(!in.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size())))bytes.clear();
    return bytes;
}
std::uint32_t dxt_level_bytes(unsigned format,std::uint32_t w,std::uint32_t h){
    return std::max(1u,(w+3)/4)*std::max(1u,(h+3)/4)*(format==0x0cu?8u:16u);
}
// Xbox swizzled texel order (x then y bits interleaved, the longer side's extra bits last).
std::uint32_t swizzled(std::uint32_t x,std::uint32_t y,std::uint32_t w,std::uint32_t h){
    std::uint32_t out=0,bit=1;
    for(std::uint32_t mx=1,my=1;mx<w||my<h;){
        if(mx<w){if(x&mx)out|=bit;bit<<=1;mx<<=1;}
        if(my<h){if(y&my)out|=bit;bit<<=1;my<<=1;}
    }
    return out;
}
// Appends `n` bytes aligned to `align` (zero padding), returns their offset (arcade_model.py put).
std::size_t put(std::vector<std::uint8_t>& b,const std::uint8_t* data,std::size_t n,std::size_t align=4){
    while(b.size()%align)b.push_back(0);
    const auto at=b.size();
    if(data)b.insert(b.end(),data,data+n);else b.resize(b.size()+n,0);
    return at;
}
constexpr std::uint32_t D3DFVF_NORMAL=0x10,D3DFVF_DIFFUSE=0x40,D3DFVF_SPECULAR=0x80;
std::uint32_t position_bytes(std::uint32_t fvf){
    switch(fvf&0xeu){case 0x4:case 0x6:return 16;case 0x8:return 20;case 0xa:return 24;case 0xc:return 28;case 0xe:return 32;default:return 12;}
}
std::uint32_t fvf_stride(std::uint32_t fvf,bool packed,std::uint32_t arcade_stride){
    if(!fvf)return packed?arcade_stride:arcade_stride+8;
    std::uint32_t n=position_bytes(fvf);
    if(fvf&D3DFVF_NORMAL)n+=packed?4:12;
    if(fvf&D3DFVF_DIFFUSE)n+=4;
    if(fvf&D3DFVF_SPECULAR)n+=4;
    return n+8*((fvf>>8)&15u);
}
}

std::vector<std::uint8_t> arcade_xmt_member(const std::vector<std::uint8_t>& f,const char* want){
    std::size_t at=0;
    while(at+18<=f.size()){
        std::size_t i=at;
        while(i+3<=f.size()&&!(f[i]==0x1f&&f[i+1]==0x8b&&f[i+2]==8))++i;
        if(i+18>f.size())break;
        const unsigned flags=f[i+3];std::size_t j=i+10;std::string name;
        if(flags&4u){if(j+2>f.size())break;j+=2+(f[j]|f[j+1]<<8);}
        if(flags&8u){while(j<f.size()&&f[j])name+=char(f[j++]);++j;}
        if(flags&16u){while(j<f.size()&&f[j])++j;++j;}
        if(flags&2u)j+=2;
        if(j>=f.size())break;
        z_stream z{};if(inflateInit2(&z,-MAX_WBITS)!=Z_OK)break;
        z.next_in=const_cast<Bytef*>(f.data()+j);z.avail_in=uInt(f.size()-j);
        std::vector<std::uint8_t> out;int rc=Z_OK;
        const bool keep=!want||name==want;
        std::vector<std::uint8_t> chunk(65536);
        while(rc==Z_OK){
            z.next_out=chunk.data();z.avail_out=uInt(chunk.size());rc=inflate(&z,Z_NO_FLUSH);
            if(keep)out.insert(out.end(),chunk.begin(),chunk.end()-std::ptrdiff_t(z.avail_out));
        }
        const std::size_t used=z.total_in;inflateEnd(&z);
        if(rc!=Z_STREAM_END)break;
        if(keep)return out;
        at=j+used+8;   // CRC32 + ISIZE
    }
    return {};
}

std::vector<std::uint8_t> arcade_xpr_dds(const std::vector<std::uint8_t>& t,unsigned index){
    if(t.size()<0x2c||std::memcmp(t.data()+0x20,"XPR0",4)||index>=le32(t.data()+4))return {};
    const std::size_t rec=0x2cu+std::size_t(index)*0x14u;if(rec+0x10>t.size())return {};
    const std::size_t base=0x20u+le32(t.data()+0x28),off=le32(t.data()+rec+4);
    const std::uint32_t fmt=le32(t.data()+rec+0xc),format=(fmt>>8)&0xffu,levels=std::max(1u,(fmt>>16)&15u);
    const std::uint32_t w=1u<<((fmt>>20)&15u),h=1u<<((fmt>>24)&15u);
    // format bit 2: a cube map, six faces one after the other, each with its mip chain, every face
    // starting on 128 bytes (DDSCAPS2_CUBEMAP and its six faces in the DDS)
    const bool cube=(fmt&4u)!=0;const unsigned faces=cube?6u:1u;
    std::vector<std::uint8_t> d(128,0);
    const auto set=[&](std::size_t o,std::uint32_t v){put32(d,o,v);};
    std::memcpy(d.data(),"DDS ",4);set(4,124);set(12,h);set(16,w);set(28,levels);set(76,32);
    set(108,(levels>1?0x401008u:0x1000u)|(cube?8u:0u));if(cube)set(112,0xfe00u);
    if(const char* fourcc=format==0x0cu?"DXT1":format==0x0eu?"DXT3":format==0x0fu?"DXT5":nullptr){
        std::size_t bytes=0;{std::uint32_t lw=w,lh=h;for(unsigned l=0;l<levels;++l){bytes+=dxt_level_bytes(format,lw,lh);lw=std::max(1u,lw/2);lh=std::max(1u,lh/2);}}
        const std::size_t stride=(bytes+127)&~std::size_t(127);
        set(8,levels>1?0x2100fu:0x81007u);set(20,dxt_level_bytes(format,w,h));set(80,4);std::memcpy(d.data()+84,fourcc,4);
        for(unsigned face=0;face<faces;++face){
            const std::size_t at=base+off+face*stride;if(at+bytes>t.size())return {};
            d.insert(d.end(),t.begin()+std::ptrdiff_t(at),t.begin()+std::ptrdiff_t(at+bytes));
        }
        return d;
    }
    const unsigned bpp=format==0x06u||format==0x07u?4u:format==0x04u?2u:0u;
    if(!bpp)return {};
    set(8,levels>1?0x2100fu:0x100fu);set(20,w*4);set(80,0x41);set(88,32);set(92,0xff0000u);set(96,0xff00u);set(100,0xffu);set(104,0xff000000u);
    std::size_t face_at=base+off;
    for(unsigned face=0;face<faces;++face){
        std::size_t at=face_at;std::uint32_t lw=w,lh=h;
        for(unsigned l=0;l<levels;++l){
            const std::size_t n=std::size_t(lw)*lh;if(at+n*bpp>t.size())return {};
            const std::size_t level=d.size();d.resize(level+n*4);
            for(std::uint32_t y=0;y<lh;++y)for(std::uint32_t x=0;x<lw;++x){
                const std::uint8_t* s=t.data()+at+std::size_t(swizzled(x,y,lw,lh))*bpp;std::uint8_t* o=d.data()+level+(std::size_t(y)*lw+x)*4;
                if(bpp==4){std::memcpy(o,s,4);if(format==0x07u)o[3]=255;}
                else{const unsigned v=s[0]|s[1]<<8;o[0]=std::uint8_t((v&15u)*17u);o[1]=std::uint8_t(((v>>4)&15u)*17u);o[2]=std::uint8_t(((v>>8)&15u)*17u);o[3]=std::uint8_t(((v>>12)&15u)*17u);}
            }
            at+=n*bpp;lw=std::max(1u,lw/2);lh=std::max(1u,lh/2);
        }
        face_at+=(at-face_at+127)&~std::size_t(127);
    }
    return d;
}

namespace {
std::string lower(std::string s){for(auto& c:s)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return s;}
// tools/arcade/arcade_model_table.py: how each PC file is built from the arcade one. "a,b,...": the
// arcade file, its textures in the PC's order (texture slot -> arcade index); "m:objects;textures":
// merged with the PC file, per PC object the arcade object (-1: the PC's own), per PC texture slot the
// arcade texture (-1: the PC's own; -(k+2): the PC's own, also for the arcade objects that name arcade
// texture k); "...|j=k": arcade object j drawn from the PC's object k, with the PC's section lists
// (tools/arcade/arcade_model_pc_objects.txt). The game reaches objects and textures by index (placement
// files, effects, car parts; car colours and texture animations key textures by index).
struct ModelEntry{const char* path;const char* text;};
constexpr ModelEntry ModelTable[]{
#include "enhancements/arcade_model_table.inc"
};
const ModelEntry* model_entry(const std::string& relative){
    auto name=lower(relative);for(auto& c:name)if(c=='\\')c='/';
    for(const auto& e:ModelTable)if(name==e.path)return &e;
    return nullptr;
}
std::vector<std::int32_t> numbers(const char*& c){
    std::vector<std::int32_t> out;
    while(*c&&*c!=';'&&*c!='|'){out.push_back(std::int32_t(std::strtol(c,const_cast<char**>(&c),10)));if(*c==',')++c;}
    return out;
}
struct Plan{bool merge{};std::vector<std::int32_t> order,objects,textures;std::map<std::uint32_t,std::uint32_t> pc_objects;
    std::map<std::uint32_t,std::set<std::uint32_t>> pc_only;};   // "j=k/t+t": only the nodes drawing those texture slots
Plan plan_of(const char* text){
    Plan p;
    if(text[0]=='m'&&text[1]==':'){p.merge=true;text+=2;p.objects=numbers(text);if(*text==';')++text;p.textures=numbers(text);}
    else{
        p.order=numbers(text);
        if(*text=='|')for(++text;*text;){   // j=k,...
            const auto j=std::strtoul(text,const_cast<char**>(&text),10);if(*text!='=')break;++text;
            p.pc_objects[std::uint32_t(j)]=std::uint32_t(std::strtoul(text,const_cast<char**>(&text),10));
            if(*text=='/')do{++text;p.pc_only[std::uint32_t(j)].insert(std::uint32_t(std::strtoul(text,const_cast<char**>(&text),10)));}while(*text=='+');
            if(*text==',')++text;else break;
        }
    }
    return p;
}
// A zlib stream (the PC's *.sz files), inflated; empty when damaged.
std::vector<std::uint8_t> inflate_all(const std::vector<std::uint8_t>& in){
    z_stream z{};if(in.empty()||inflateInit(&z)!=Z_OK)return {};
    z.next_in=const_cast<Bytef*>(in.data());z.avail_in=uInt(in.size());
    std::vector<std::uint8_t> out,chunk(1u<<20);int rc=Z_OK;
    while(rc==Z_OK){z.next_out=chunk.data();z.avail_out=uInt(chunk.size());rc=inflate(&z,Z_NO_FLUSH);out.insert(out.end(),chunk.begin(),chunk.end()-std::ptrdiff_t(z.avail_out));}
    inflateEnd(&z);
    if(rc!=Z_STREAM_END)out.clear();
    return out;
}
// The PC *_pmt.sz content from an arcade *_xmt.gz (tools/arcade/arcade_model.py convert): the arcade
// file with its textures in `p.order` (empty: the arcade's), or merged with the PC file `pc` (inflated).
// The car lighting (tweak car_lighting): per material of an arcade object whose PC object at this place has
// a material with the same textures, both records, the arcade's and the PC's (its colour index into the PC
// colours copied after the arcade ones), at the end of the video section: {system offset, arcade record,
// PC record} each, then {count, start, 'OR2L'} (pc_pmt_loader pmt_car_lighting copies one or the other).
// (x, y, z, radius) of the nodes of the tree from node 0 (child +20, sibling +24) of a node table, by x
// (arcade_model.py node_spheres).
using Sphere=std::array<double,4>;
static std::vector<Sphere> node_spheres(const std::uint8_t* buf,std::size_t size,std::size_t nodes){
    std::vector<Sphere> v;std::vector<std::uint32_t> stack{0};std::set<std::uint32_t> seen;
    while(!stack.empty()){
        const std::uint32_t k=stack.back();stack.pop_back();
        if(k>=65536u||!seen.insert(k).second)continue;
        const std::size_t at=nodes+std::size_t(k)*0x38u;if(at+0x38u>size)continue;
        Sphere c{};for(int i=0;i<4;++i){float f;std::memcpy(&f,buf+at+4+4*i,4);c[i]=double(f);}
        v.push_back(c);
        for(const unsigned off:{0x24u,0x20u}){const std::int32_t x=std::int32_t(le32(buf+at+off));if(x>=0)stack.push_back(std::uint32_t(x));}
    }
    std::sort(v.begin(),v.end());return v;
}
// The part of the spheres p with one in q: centre and radius within 1% of the radius + 0.05
// (arcade_model.py sphere_share).
static double sphere_share(const std::vector<Sphere>& p,const std::vector<Sphere>& q){
    if(p.empty())return 0;
    std::size_t hit=0;
    for(const auto& c:p){
        const double tol=0.01*c[3]+0.05;
        auto it=std::lower_bound(q.begin(),q.end(),c[0]-tol,[](const Sphere& e,double x){return e[0]<x;});
        for(;it!=q.end()&&(*it)[0]<=c[0]+tol;++it){
            const auto& e=*it;
            if(std::sqrt((c[0]-e[0])*(c[0]-e[0])+(c[1]-e[1])*(c[1]-e[1])+(c[2]-e[2])*(c[2]-e[2]))<=tol&&std::fabs(c[3]-e[3])<=tol){++hit;break;}
        }
    }
    return double(hit)/double(p.size());
}
struct LightingEntry{std::uint32_t at;std::array<std::uint8_t,0x58> arcade,pc;};
struct CourseVertexStream{
    std::size_t offset=0,count=0,stride=0;
    std::uint32_t fvf=0;
};
class CourseVertices{
public:
    explicit CourseVertices(const std::vector<std::uint8_t>& data){
        if(data.size()<16)return;
        sys_=le32(data.data()+8);vid_=le32(data.data()+12);
        if(16ull+sys_+vid_>data.size()||sys_<0x90u)return;
        bytes_=data.data()+16;
        if(u(4)<2u)return;
        const auto info=u(Object+0x18);
        if(info+0x28ull>sys_)return;
        count_=u(info+0x24);
        if(count_>32u)count_=0;
    }
    std::size_t count()const{return count_;}
    bool arcade()const{return u(Object)==ArcadeObjectLightingTag;}
    CourseVertexStream stream(std::size_t g)const{
        if(g>=count_)return {};
        const std::size_t group=std::size_t(u(Object+0x30))+g*0x2cu;
        const std::size_t slot=std::size_t(u(Object+8))+g*16u;
        if(group+0x2cu>sys_||slot+16u>sys_)return {};
        const auto rec=u(slot);
        if(rec+8ull>sys_)return {};
        const std::size_t start=u(rec+4),bytes=u(group+28),stride=u(group+36);
        const auto fvf=u(group+32);
        if(start+bytes>vid_||stride<12u||stride>256u||bytes%stride||(fvf&0xeu)!=2u)return {};
        return {16u+sys_+start,bytes/stride,stride,fvf};
    }
private:
    static constexpr std::size_t Object=0x18u+0x3cu;
    std::uint32_t u(std::size_t at)const{return bytes_&&at+4u<=sys_?le32(bytes_+at):0u;}
    const std::uint8_t* bytes_=nullptr;
    std::size_t sys_=0,vid_=0,count_=0;
};
// The outgoing Palm wall has a collapsed top corner in the cabinet model
// and in the PC time-trial bank used by the first C2C race.
bool repair_palm_wall_corner(std::vector<std::uint8_t>& data){
    const CourseVertices vertices(data);
    const bool arcade=vertices.arcade();
    const auto stream=vertices.stream(arcade?2u:3u);
    if(stream.fvf!=0x212u||stream.stride!=40u)return false;
    std::vector<std::size_t> matches;
    for(std::size_t i=0;i<stream.count;++i){
        const auto at=stream.offset+i*stream.stride;
        float xyz[3],v;
        std::memcpy(xyz,data.data()+at,12);
        std::memcpy(&v,data.data()+at+28u,4);
        if(std::fabs(xyz[0]+575.726013f)<.001f&&std::fabs(xyz[1]-19.989429f)<.001f&&
           std::fabs(xyz[2]+1654.70105f)<.001f&&std::fabs(v-.909091f)<.00001f)matches.push_back(at+4u);
    }
    if(matches.size()!=(arcade?4u:2u))return false;
    constexpr float height=20.90723f;
    for(const auto at:matches)std::memcpy(data.data()+at,&height,4);
    return true;
}
// Alpine arcade course object 1, node 6, material 21: repeat the slope
// horizontally around the pale rock's original U. Its sampler already wraps.
void repair_alpine_slope_texture(std::vector<std::uint8_t>& data){
    const CourseVertices vertices(data);
    const auto stream=vertices.stream(1u);
    constexpr std::size_t first=1456u,count=36u,u_offset=24u;
    if(!vertices.arcade()||stream.fvf!=0x212u||stream.stride!=40u||stream.count<first+count)return;
    auto* slope=data.data()+stream.offset+first*stream.stride;
    // Match the original vertex slice before using its fixed layout.
    if(system::crc32_ieee(slope,std::size_t(count)*stream.stride)!=0x3b836dfbu)return;
    constexpr double rock_u=0.588238627307;
    for(std::size_t i=0;i<count;++i){
        auto* address=slope+i*stream.stride+u_offset;
        float u;
        std::memcpy(&u,address,sizeof u);
        u=static_cast<float>(2.0*u-rock_u);
        std::memcpy(address,&u,sizeof u);
    }
}
using Position=std::array<float,3>;
Position course_position(const std::vector<std::uint8_t>& data,std::size_t offset){
    Position p;std::memcpy(p.data(),data.data()+offset,sizeof p);return p;
}
// The higher terrain edge is straight here. Move the lone low vertex onto it
// without moving either end of the seam or changing the UVs.
bool repair_bay_terrain_seam(std::vector<std::uint8_t>& data){
    const CourseVertices vertices(data);
    const auto s=vertices.stream(vertices.arcade()?1u:2u);
    constexpr Position old{1399.291015625f,-53.355369567871094f,-2797.8359375f};
    constexpr Position a{1370.4129638671875f,-47.06264114379883f,-2765.31005859375f};
    constexpr Position b{1421.10498046875f,-54.57707977294922f,-2828.133056640625f};
    std::size_t match=0;
    for(std::size_t i=0;i<s.count;++i){
        const auto at=s.offset+i*s.stride;
        if(course_position(data,at)!=old)continue;
        if(match)return false;
        match=at;
    }
    if(!match)return false;
    Position p;
    float num=0.f,den=0.f;
    for(std::size_t k=0;k<3;++k){const float d=b[k]-a[k];num+=(old[k]-a[k])*d;den+=d*d;}
    for(std::size_t k=0;k<3;++k)p[k]=a[k]+(b[k]-a[k])*(num/den);
    std::memcpy(data.data()+match,p.data(),sizeof p);
    return true;
}
// The two verge lips of PALM_T are higher than the connector. Add a short
// ramp to each existing grass strip, keeping both original meshes intact.
bool repair_palm_trial_verges(std::vector<std::uint8_t>& data){
    const CourseVertices vertices(data);
    const auto stream=vertices.stream(3u);
    if(vertices.arcade()||stream.count!=11431u||stream.stride!=40u||stream.fvf!=0x212u)return false;
    const std::size_t sys_size=le32(data.data()+8),video_size=le32(data.data()+12);
    if(16u+sys_size+video_size!=data.size())return false;
    const auto* sys=data.data()+16u;
    const auto u=[&](std::size_t at){return at+4u<=sys_size?le32(sys+at):0u;};
    constexpr std::size_t object=0x54u;
    const std::size_t group=std::size_t(u(object+0x30u))+3u*0x2cu;
    const std::size_t vb_slot=std::size_t(u(object+8u))+3u*16u;
    const std::size_t ib_slot=std::size_t(u(object+4u))+3u*4u;
    const std::size_t vb_record=u(vb_slot),ib_record=u(ib_slot);
    const std::size_t ib_start=u(ib_record+4u),ib_bytes=u(group+0x18u);
    const std::size_t draws=u(object+0x28u),ranges=u(object+0x2cu),materials=u(object+0x34u);
    if(!vb_record||!ib_record||u(group)!=1u||ib_bytes!=36620u||ib_start+ib_bytes>sys_size||
       !draws||ranges<=draws||ranges>sys_size||!materials||u(materials+20u*0x58u+0x18u)!=72u)return false;

    struct Surface{
        std::uint32_t draw,base,material,texture;
    };
    struct Verge{
        Surface grass,curb;
        std::uint32_t grass_inner,grass_outer,curb_outer,curb_top,curb_face_top,curb_face_foot;
        float inner_x,outer_x,curb_x;
    };
    constexpr Verge verges[]{
        {{81u,7802u,20u,72u},{82u,7987u,24u,73u},7804u,7803u,8198u,8199u,7988u,7989u,-14.20861f,-21.39678f,-13.90861f},
        {{98u,9935u,20u,72u},{100u,10933u,24u,73u},9937u,9938u,11192u,11191u,10935u,10934u,14.29061f,21.47210f,13.99060f},
    };
    struct RangeUpdate{std::size_t offset;std::uint32_t start,count;};
    std::vector<RangeUpdate> updates;
    updates.reserve(2u*std::size(verges));
    const auto* vertex_begin=data.data()+stream.offset;
    std::vector<std::uint8_t> vb(vertex_begin,vertex_begin+stream.count*stream.stride);
    std::vector<std::uint8_t> ib(sys+ib_start,sys+ib_start+ib_bytes);
    const auto index=[&](std::uint16_t i){
        ib.push_back(std::uint8_t(i));
        ib.push_back(std::uint8_t(i>>8));
    };
    using GrassVertex=std::array<float,10>;
    const auto vertex=[&](std::size_t i){
        GrassVertex point;
        std::memcpy(point.data(),vertex_begin+i*stream.stride,sizeof point);
        return point;
    };
    const auto at_approach=[](GrassVertex point,float height,float z){
        const float run=z-point[2];
        point[6]-=run/16.f;           // stock grass and curb repeat every 16 units
        point[9]-=run*.0003451f;      // extend the light map as well
        point[1]=height;
        point[2]=z;
        return point;
    };
    const auto slope_to=[&](GrassVertex top,float height){
        // A 45-degree incline has the same longitudinal run as its rise.
        return at_approach(top,height,top[2]+(top[1]-height));
    };
    const auto anchor=[](const GrassVertex& p,float x,float y){
        return std::fabs(p[0]-x)<.001f&&std::fabs(p[1]-y)<.001f&&std::fabs(p[2])<.002f;
    };
    const auto append_strips=[&](const Surface& surface,const auto&... strips){
        const std::size_t draw=draws+surface.draw*0x20u,range=ranges+surface.draw*16u;
        if(draw+0x20u>ranges||range+16u>sys_size||u(range)!=6u||
           u(draw)!=surface.base||u(draw+4u)!=surface.material||u(draw+8u)!=surface.draw||
           u(materials+surface.material*0x58u+0x18u)!=surface.texture)return false;
        for(std::size_t other=draws;other+0x20u<=ranges;other+=0x20u)
            if(other!=draw&&u(other+8u)==surface.draw)return false;
        const std::size_t first=u(range+4u),old_indices=std::size_t(u(range+8u))+2u;
        if(old_indices<3u||first+old_indices>ib_bytes/2u)return false;
        const auto* source=sys+ib_start+first*2u;
        const std::size_t new_start=ib.size()/2u;
        ib.insert(ib.end(),source,source+old_indices*2u);

        const auto append_strip=[&](const auto& strip){
            // Bridge with degenerate triangles. Each strip starts on even
            // parity so its outward winding is independent of the prior strip.
            const bool odd=(ib.size()/2u-new_start)%2u!=0;
            const auto last=std::uint16_t(ib[ib.size()-2u]|std::uint16_t(ib.back())<<8);
            const auto first_new=std::uint16_t(vb.size()/stream.stride-surface.base);
            index(last);
            index(first_new);
            if(odd)index(first_new);
            for(const auto& point:strip){
                index(std::uint16_t(vb.size()/stream.stride-surface.base));
                const auto* bytes=reinterpret_cast<const std::uint8_t*>(point.data());
                vb.insert(vb.end(),bytes,bytes+sizeof point);
            }
        };
        (append_strip(strips),...);
        updates.push_back({range,std::uint32_t(new_start),std::uint32_t(ib.size()/2u-new_start-2u)});
        return true;
    };
    for(const auto& verge:verges){
        const auto inner=vertex(verge.grass_inner),outer=vertex(verge.grass_outer);
        const auto curb_outer=vertex(verge.curb_outer),curb_top=vertex(verge.curb_top);
        const auto face_top=vertex(verge.curb_face_top),face_foot=vertex(verge.curb_face_foot);
        if(!anchor(inner,verge.inner_x,.25f)||!anchor(outer,verge.outer_x,.25f)||
           !anchor(curb_outer,verge.inner_x,.25f)||!anchor(curb_top,verge.curb_x,.25f)||
           !anchor(face_top,verge.curb_x,.25f)||!anchor(face_foot,verge.curb_x,0.f))return false;
        const bool positive=verge.inner_x>0.f;
        const float sign=positive?1.f:-1.f;
        const auto wind=[&](GrassVertex a,GrassVertex b,GrassVertex c,GrassVertex d){
            return positive?std::array{a,b,c,d}:std::array{b,a,d,c};
        };

        const std::array<float,4> across{inner[0],sign*17.97f,sign*18.03f,outer[0]};
        std::array<GrassVertex,8> ramp{};
        for(std::size_t column=0;column<across.size();++column){
            const float t=(across[column]-inner[0])/(outer[0]-inner[0]);
            GrassVertex top;
            for(std::size_t k=0;k<top.size();++k)top[k]=inner[k]+(outer[k]-inner[k])*t;
            auto bottom=slope_to(top,column<2u?.001f:.201f);
            if(column==3u)bottom[0]=sign*20.995f;
            ramp[2u*column+(positive?0u:1u)]=top;
            ramp[2u*column+(positive?1u:0u)]=bottom;
        }
        // Close the outer edge down to the connector's raised shoulder.
        auto outer_top=ramp[positive?6u:7u],outer_toe=ramp[positive?7u:6u];
        outer_top[3]=outer_toe[3]=sign;
        outer_top[4]=outer_toe[4]=0.f;
        outer_top[5]=outer_toe[5]=0.f;
        auto outer_foot=outer_top,outer_toe_foot=outer_toe;
        outer_foot[1]=outer_toe_foot[1]=.199f;
        const auto shoulder_face=wind(outer_foot,outer_top,outer_toe_foot,outer_toe);
        if(!append_strips(verge.grass,ramp,shoulder_face))return false;

        // Carry both faces of the road-side curb up to its original end.
        const auto curb_cap=wind(curb_top,slope_to(curb_top,.001f),
                                 curb_outer,slope_to(curb_outer,.001f));
        const auto curb_toe=slope_to(face_top,.001f);
        const auto curb_face=wind(face_top,face_foot,curb_toe,
                                  at_approach(face_foot,0.f,curb_toe[2]));
        if(!append_strips(verge.curb,curb_cap,curb_face))return false;
    }

    // Append replacement buffers rather than shifting the other PMT offsets.
    const std::size_t new_sys_size=(sys_size+ib.size()+15u)&~std::size_t(15u);
    std::vector<std::uint8_t> fixed;
    fixed.reserve(16u+new_sys_size+video_size+vb.size());
    fixed.insert(fixed.end(),data.begin(),data.begin()+16u+sys_size);
    fixed.insert(fixed.end(),ib.begin(),ib.end());
    fixed.resize(16u+new_sys_size);
    fixed.insert(fixed.end(),data.begin()+16u+sys_size,data.end());
    fixed.insert(fixed.end(),vb.begin(),vb.end());
    put32(fixed,8u,std::uint32_t(new_sys_size));
    put32(fixed,12u,std::uint32_t(video_size+vb.size()));
    put32(fixed,16u+ib_record+4u,std::uint32_t(sys_size));
    put32(fixed,16u+vb_record+4u,std::uint32_t(video_size));
    put32(fixed,16u+group+0x18u,std::uint32_t(ib.size()));
    put32(fixed,16u+group+0x1cu,std::uint32_t(vb.size()));
    for(const auto& range:updates){
        put32(fixed,16u+range.offset+4u,range.start);
        put32(fixed,16u+range.offset+8u,range.count);
    }
    data.swap(fixed);
    return true;
}
bool restore_newy_pc_foliage_visibility(std::vector<std::uint8_t>& data){
    if(data.size()!=7226768u||system::crc32_ieee(data.data(),data.size())!=0xd884a66eu)return false;
    constexpr std::size_t object=16u+0x18u+5u*0x3cu;
    const std::size_t materials=16u+le32(data.data()+object+0x34u);
    // The original links a 44-byte declaration for these 36-byte canopy draws.
    // Keep its bare trees while allowing exact layouts for every other PC material.
    for(const auto material:{4u,5u,6u})
        put32(data,materials+material*0x58u+0x50u,PcHiddenFoliageTag);
    return true;
}
bool repair_pc_course_model(const std::string& relative,const std::string& pc_path,std::vector<std::uint8_t>& out){
    auto path=lower(relative);std::replace(path.begin(),path.end(),'\\','/');
    const bool pc_foliage=path=="stage/newy/cs_cs_newy_pmt.sz";
    if(!pc_foliage&&!tweak_on(Tweak::CourseGeometryFixes))return false;
    using Repair=bool(*)(std::vector<std::uint8_t>&);
    Repair repair=pc_foliage?restore_newy_pc_foliage_visibility:nullptr;
    if(path=="stage/palm_t/cs_cs_palm_t_pmt.sz")repair=+[](std::vector<std::uint8_t>& data){
        const bool verges=repair_palm_trial_verges(data);
        const bool wall=repair_palm_wall_corner(data);
        return verges||wall;
    };
    if(path=="stage/sanf/cs_cs_sanf_pmt.sz")repair=repair_bay_terrain_seam;
    if(!repair)return false;
    auto data=inflate_all(read_file(pc_path));
    if(!repair(data))return false;
    out=std::move(data);
    return true;
}
// Lindbergh's material path leaves the scene fog active for the distant
// SANF ships. The same material flag disables fog in the PC renderer.
void restore_bay_ship_fog(std::vector<std::uint8_t>& data){
    if(data.size()<16)return;
    const std::size_t sysz=le32(data.data()+8);
    if(sysz>data.size()-16u)return;
    const auto u=[&](std::size_t at){return at+4u<=sysz?le32(data.data()+16u+at):0u;};
    constexpr std::size_t object=0x18u+4u*0x3cu;
    if(u(4)<5u||u(object)!=ArcadeObjectLightingTag)return;
    const std::size_t info=u(object+0x18),materials=u(object+0x34);
    if(!info||info+0x30u>sysz||u(info+0x2cu)!=40u||!materials||materials+40u*0x58u>sysz)return;
    constexpr std::uint32_t NoFog=0x10u;
    if(u(materials+4u)!=0x5410u||u(materials+0x18u)!=61u)return;
    put32(data,16u+materials+4u,0x5410u&~NoFog);
}
// Two Jungle crowns have an accidental black vertex tint, unlike their PC
// counterparts without a diffuse stream. Keep their arcade geometry and artwork.
// The pinned layout has exactly 336 black vertices, used only by material 34.
void repair_jungle_foliage(std::vector<std::uint8_t>& data){
    if(data.size()<16)return;
    const std::size_t sysz=le32(data.data()+8),vidz=le32(data.data()+12);
    if(16ull+sysz+vidz>data.size())return;
    const auto u=[&](std::size_t at){return at+4<=sysz?le32(data.data()+16+at):0u;};
    constexpr std::size_t obj=0x18u+3u*0x3cu;
    if(u(4)<4u||u(obj)!=ArcadeObjectLightingTag)return;
    const std::size_t group=u(obj+0x30u)+3u*0x2cu,mats=u(obj+0x34u),slots=u(obj+8u);
    if(group+44u>sysz||mats+35u*88u>sysz||slots+64u>sysz)return;
    if(u(mats+34u*88u+24u)!=35u||u(mats+34u*88u+44u)!=29u||
       u(group+32u)!=0x252u||u(group+36u)!=44u||u(group+28u)!=33171u*44u)return;
    const std::size_t record=u(slots+48u);
    if(record+8u>sysz)return;
    const std::size_t off=u(record+4u),bytes=u(group+28u);
    if(off+bytes>vidz)return;
    std::vector<std::size_t> matches;
    for(std::size_t k=0;k<bytes;k+=44u){
        const auto at=16u+sysz+off+k+24u;
        if(le32(data.data()+at)==0xff000000u)matches.push_back(at);
    }
    if(matches.size()!=336u)return;
    for(const auto at:matches)put32(data,at,0xffffffffu);
}
// These warning faces retain their PC meshes so the PC placement lists and
// texture animations still address the right objects. Their lighting comes
// from the corresponding arcade artwork, even for a retained PC texture.
std::vector<std::uint32_t> warning_sign_slots(std::string_view name){
    if(name=="obj_course_obj_cs_alpi_pmt.sz")return {14,15,16,24,25,26};
    if(name=="obj_course_obj_cs_cast_pmt.sz")return {15,16,17,20,21,22};
    if(name=="obj_course_obj_cs_clou_pmt.sz")return {12,13};
    if(name=="obj_course_obj_cs_dese_pmt.sz")return {16,17,18,19,20,21};
    if(name=="obj_course_obj_cs_fore_pmt.sz")return {12,13,14,16,17,18};
    if(name=="obj_course_obj_cs_ghos_pmt.sz")return {12,13,15,16,17};
    if(name=="obj_course_obj_cs_indu_pmt.sz")return {16,17,18};
    if(name=="obj_course_obj_cs_lake_pmt.sz")return {11,12,15,16};
    if(name=="obj_course_obj_cs_palm_pmt.sz")return {11,12};
    if(name=="obj_course_obj_cs_snow_pmt.sz")return {12,13,14,15,16,17};
    if(name=="obj_course_obj_cs_tuli_pmt.sz")return {14,15,16};
    return {};
}

bool convert_model_members(const std::vector<std::uint8_t>& a,const std::vector<std::uint8_t>& tex,const Plan& p,
                           const std::vector<std::uint8_t>& pc,std::vector<std::uint8_t>& out,bool lighting,std::string_view name){
    if(a.size()<12||tex.size()<0x2c||std::memcmp(tex.data()+0x20,"XPR0",4))return false;
    const auto u=[&](std::size_t o)->std::uint32_t{return o+4<=a.size()?le32(a.data()+o):0u;};
    const std::uint32_t narc=u(4),arcade_ntex=le32(tex.data()+4);
    if(narc>4096||arcade_ntex>4096)return false;
    std::vector<std::size_t> blocks;for(std::uint32_t i=0;i<narc;++i)blocks.push_back(u(u(8)+i*4u));
    std::map<std::uint32_t,std::size_t> warning_colours;
    for(const auto slot:warning_sign_slots(name)){
        // Lake's low-resolution SLOW DOWN face keeps the PC image but
        // uses the same arcade lighting as its high-resolution counterpart.
        const auto source_slot=name=="obj_course_obj_cs_lake_pmt.sz"&&slot==16u?12u:slot;
        if(slot>=p.textures.size()||source_slot>=p.textures.size())continue;
        const auto mapped=p.textures[source_slot];
        // The retained Tulip SLOW DOWN strip uses the arcade lighting of slot 16.
        const auto texture=name=="obj_course_obj_cs_tuli_pmt.sz"&&slot==15u?16u:
            std::uint32_t(mapped<=-2?-mapped-2:mapped);
        if(texture>=arcade_ntex)continue;
        std::size_t colour=0;
        bool ambiguous=false;
        for(const auto ob:blocks){
            const auto materials=ob+u(ob+0x1c),colours=ob+u(ob+0x20);
            const auto count=u(ob+0x2c),colour_count=u(ob+0x30);
            if(materials+std::size_t(count)*0x58u>a.size()||colours+std::size_t(colour_count)*0x48u>a.size())continue;
            for(std::uint32_t k=0;k<count;++k){
                const auto m=materials+k*0x58u;
                if(u(m+4)!=0x5400u||u(m+8)!=0xa2400u||u(m+0x18)!=texture||
                   u(m+0x2c)!=~0u||u(m+0x40)!=~0u)continue;
                const auto ci=u(m);
                if(ci>=colour_count)continue;
                const auto candidate=colours+ci*0x48u;
                if(colour&&std::memcmp(a.data()+colour+0x10,a.data()+candidate+0x10,12))ambiguous=true;
                if(colour&&std::memcmp(a.data()+colour+0x30,a.data()+candidate+0x30,12))ambiguous=true;
                colour=candidate;
            }
        }
        if(colour&&!ambiguous)warning_colours.emplace(slot,colour);
    }
    struct Pick{bool arcade;std::size_t at;};   // arcade object block / texture index, or the PC's index
    std::vector<Pick> objs,slots;
    std::vector<std::pair<std::size_t,std::uint32_t>> alias;   // arcade texture -> PC slot standing for it
    const std::uint8_t *ps=nullptr,*pv=nullptr;std::size_t psz=0,pvz=0,precs=0;std::uint32_t ptex=0;
    auto pc_records=[&](std::uint32_t pobj_expected,bool check_objects)->bool{   // the PC file's sections and texture records
        if(pc.size()<16)return false;
        const std::uint32_t pobj=le32(pc.data());ptex=le32(pc.data()+4);psz=le32(pc.data()+8);pvz=le32(pc.data()+12);
        if(16+psz+pvz>pc.size()||(check_objects&&pobj!=pobj_expected))return false;
        ps=pc.data()+16;pv=ps+psz;precs=0x18u+std::size_t(pobj)*0x3cu+std::size_t(ptex)*4u+4u+0xcu;
        return precs+std::size_t(ptex)*0x14u<=psz;
    };
    if(!p.merge){
        // (an arcade object of p.pc_objects: the PC's object it names, from the PC file)
        for(std::uint32_t i=0;i<narc;++i){const auto it=p.pc_objects.find(i);
            objs.push_back(it==p.pc_objects.end()?Pick{true,blocks[i]}:Pick{false,it->second});}
        if(p.order.empty())for(std::uint32_t k=0;k<arcade_ntex;++k)slots.push_back({true,k});
        // -1 keeps the PC texture in this slot. -(k+2) also maps arcade texture k to that slot.
        const bool pc_picks=std::any_of(p.order.begin(),p.order.end(),[](std::int32_t k){return k<0;});
        if((pc_picks||!p.pc_objects.empty())&&!pc_records(0,false))return false;
        if(!pc_picks&&p.pc_objects.empty()&&!p.order.empty()&&!pc_records(0,false))ptex=0;   // no PC file: no PC pictures
        // past the arcade's objects: PC objects added after them, in order (r4dius 2026-10-24: Metropolis's
        // fireworks, PC object 10, which the arcade file has not)
        for(const auto& [j,k]:p.pc_objects){
            if(k>=le32(pc.data()))return false;
            if(j>=narc){if(j!=objs.size())return false;objs.push_back({false,k});}
        }
        for(const auto k:p.order){
            const auto q=std::uint32_t(slots.size());
            if(k<0){
                if(q>=ptex)return false;
                if(k<=-2){
                    const auto a=std::size_t(-k-2);
                    if(a>=arcade_ntex)return false;
                    alias.push_back({a,q});
                }
                slots.push_back({false,q});
                continue;
            }
            if(k<0||std::uint32_t(k)>=arcade_ntex)return false;slots.push_back({true,std::size_t(k)});}
    }else{
        if(pc.size()<16)return false;
        const std::uint32_t pobj=le32(pc.data());ptex=le32(pc.data()+4);psz=le32(pc.data()+8);pvz=le32(pc.data()+12);
        if(16+psz+pvz>pc.size()||p.objects.size()!=pobj||p.textures.size()!=ptex)return false;
        ps=pc.data()+16;pv=ps+psz;precs=0x18u+std::size_t(pobj)*0x3cu+std::size_t(ptex)*4u+4u+0xcu;
        if(precs+std::size_t(ptex)*0x14u>psz)return false;
        for(std::uint32_t i=0;i<pobj;++i){const auto j=p.objects[i];
            if(j>=0&&std::uint32_t(j)>=narc)return false;
            objs.push_back(j>=0?Pick{true,blocks[std::size_t(j)]}:Pick{false,i});}
        std::vector<bool> slotted(arcade_ntex,false);
        for(std::uint32_t q=0;q<ptex;++q){const auto k=p.textures[q];
            if(k>=0&&std::uint32_t(k)>=arcade_ntex)return false;
            if(k>=0)slotted[std::size_t(k)]=true;
            if(k<=-2){const auto a=std::size_t(-k-2);if(a>=arcade_ntex)return false;slotted[a]=true;alias.push_back({a,q});}
            slots.push_back(k>=0?Pick{true,std::size_t(k)}:Pick{false,q});}
        // the arcade textures the taken objects' materials name and no slot has, in index order
        std::vector<bool> named(arcade_ntex,false);
        for(const auto& o:objs)if(o.arcade){
            const std::uint32_t nm=u(o.at+11*4),mats=u(o.at+7*4);
            for(std::uint32_t mk=0;mk<nm;++mk)for(const std::size_t f:{0x18u,0x2cu,0x40u,0x54u}){
                const auto t=u(o.at+mats+std::size_t(mk)*0x58u+f);if(t<arcade_ntex)named[t]=true;}
        }
        for(std::uint32_t k=0;k<arcade_ntex;++k)if(named[k]&&!slotted[k])slots.push_back({true,k});
    }
    std::vector<std::uint32_t> slot(arcade_ntex,~0u);
    for(std::uint32_t n=0;n<slots.size();++n)if(slots[n].arcade&&slot[slots[n].at]==~0u)slot[slots[n].at]=n;
    for(const auto& [a,q]:alias)if(slot[a]==~0u)slot[a]=q;
    const std::uint32_t nobj=std::uint32_t(objs.size()),ntex=std::uint32_t(slots.size());
    std::vector<std::uint8_t> sys,vid;
    const std::uint32_t head[6]{0,nobj,ntex,0,0,0};put(sys,reinterpret_cast<const std::uint8_t*>(head),24);
    const auto obj_at=put(sys,nullptr,0x3cu*nobj);
    put(sys,nullptr,ntex*4u+4u);
    const std::uint32_t xh[3]{0x30525058u,0,0xcu+ntex*0x14u};const auto xpr=put(sys,reinterpret_cast<const std::uint8_t*>(xh),12);
    // The bump maps: layer 0 of an arcade material in mode 5 (408F90: flags >> 19 & 0xF, the environment
    // reflection bumped by stage 0). The arcade stores their V offset (green) the other way: G' = 254 - G
    // turns it into the PC's (every water bump map the PC has is the arcade's so, exactly; r4dius
    // 2026-10-22: the water animation looked broken with the arcade pictures).
    std::vector<bool> bump(arcade_ntex,false);
    for(const auto& o:objs)if(o.arcade){
        const std::uint32_t nm=u(o.at+11*4),mats=u(o.at+7*4);
        for(std::uint32_t mk=0;mk<nm;++mk){const std::size_t m=o.at+mats+std::size_t(mk)*0x58u;
            const auto t=u(m+0x18);if(((u(m+4)>>19)&0xfu)==5u&&t<arcade_ntex)bump[t]=true;}
    }
    std::vector<std::array<std::uint32_t,5>> recs;
    for(std::uint32_t n=0;n<slots.size();++n){const auto& s=slots[n];
        if(s.arcade){
            auto dds=arcade_xpr_dds(tex,unsigned(s.at));if(dds.empty())return false;
            if(bump[s.at]&&le32(dds.data()+0x54)==0u&&le32(dds.data()+0x58)==32u)   // uncompressed 32-bit (B, G, R, A)
                for(std::size_t k=0x80u+1u;k<dds.size();k+=4u)dds[k]=std::uint8_t(dds[k]>254u?0u:254u-dds[k]);
            // 'OR2A' in the DDS header's reserved words (+0x20): an arcade texture, loaded with its whole
            // mip chain (pc_pmt_loader; the PC's own keep the EXE's 4 levels)
            std::memcpy(dds.data()+0x20,"OR2A",4);
            const auto off=put(vid,dds.data(),dds.size(),128);
            // standing for a PC slot (a course section's slot in the PC's order, a merged file's slot):
            // that slot's PC picture after it, 'OR2P' {offset, size} in the next reserved words, taken
            // with TEXTURES PC (r4dius 2026-10-22: arcade models kept the arcade pictures)
            if(ps&&n<ptex&&(p.merge?p.textures[n]>=0:n<p.order.size()&&p.order[n]>=0)){
                const std::uint8_t* r=ps+precs+n*0x14u;const std::uint32_t poff=le32(r+4),psize=le32(r+16);
                if(std::size_t(poff)+psize+0x80u>pvz)return false;
                const auto alt=put(vid,pv+poff,psize+0x80u,128);
                std::memcpy(vid.data()+off+0x24,"OR2P",4);put32(vid,off+0x28,std::uint32_t(alt));put32(vid,off+0x2c,psize+0x80u);
            }
            recs.push_back({0x40001u,std::uint32_t(off),0u,le32(tex.data()+0x2c+s.at*0x14+0xc),std::uint32_t(dds.size()-0x80)});
        }else{
            const std::uint8_t* r=ps+precs+s.at*0x14u;const std::uint32_t off=le32(r+4),size=le32(r+16);
            if(std::size_t(off)+size+0x80u>pvz)return false;
            recs.push_back({le32(r),std::uint32_t(put(vid,pv+off,size+0x80u,128)),le32(r+8),le32(r+12),size});
        }
    }
    for(const auto& r:recs)put(sys,reinterpret_cast<const std::uint8_t*>(r.data()),20);
    put32(sys,xpr+4,0xcu+ntex*0x14u+std::uint32_t(vid.size()));
    if(p.merge||std::any_of(objs.begin(),objs.end(),[](const Pick& o){return !o.arcade;})){
        // the PC's records, index data and vertex buffer slots after the texture records, moved as one
        // block (delta keeps their 16-byte alignment); the PC objects kept point into it
        const std::size_t tail=precs+std::size_t(ptex)*0x14u;
        while((std::int64_t(sys.size())-std::int64_t(tail))%16)sys.push_back(0);
        const std::uint32_t delta=std::uint32_t(std::int64_t(sys.size())-std::int64_t(tail));
        sys.insert(sys.end(),ps+tail,ps+psz);
        std::set<std::size_t> moved;std::map<std::pair<std::uint32_t,std::uint32_t>,std::uint32_t> vmap;
        bool ok=true;
        const auto get=[&](std::size_t at)->std::uint32_t{if(at+4>sys.size()){ok=false;return 0;}return le32(sys.data()+at);};
        const auto move=[&](std::size_t at)->std::uint32_t{
            if(at+4>sys.size()){ok=false;return 0;}
            if(moved.insert(at).second)if(const auto v=le32(sys.data()+at))put32(sys,at,v+delta);
            return le32(sys.data()+at);};
        for(std::uint32_t i=0;i<nobj&&ok;++i){
            if(objs[i].arcade)continue;
            std::array<std::uint32_t,15> rec{};
            for(unsigned k=0;k<15;++k){const auto v=le32(ps+0x18+objs[i].at*0x3cu+k*4u);rec[k]=k&&v?v+delta:v;}
            std::memcpy(sys.data()+obj_at+i*0x3cu,rec.data(),0x3c);
            for(unsigned n=0;n<9;++n)move(rec[6]+n*4u);
            const std::int32_t ngroups=std::int32_t(get(rec[6]+0x24u));
            for(std::int32_t g=0;g<ngroups&&ok;++g){
                const std::size_t group=rec[12]+std::size_t(g)*0x2cu;
                const std::int32_t frames=std::int32_t(get(group));
                for(std::int32_t f=0;f<4;++f){
                    const auto s=move(rec[2]+std::size_t(g*4+f)*4u);
                    if(f<frames&&s&&moved.insert(std::size_t(s)+4).second){
                        const auto src=get(std::size_t(s)+4),n=get(group+0x1c);
                        if(std::size_t(src)+n>pvz){ok=false;break;}
                        auto it=vmap.find({src,n});
                        if(it==vmap.end())it=vmap.emplace(std::make_pair(src,n),std::uint32_t(put(vid,pv+src,n,16))).first;
                        put32(sys,std::size_t(s)+4,it->second);
                    }
                }
                if(const auto s=move(rec[1]+std::size_t(g)*4u))move(std::size_t(s)+4);
            }
            if(!ok||warning_colours.empty())continue;
            const auto count=get(rec[6]+0x2cu),colour_count=get(rec[6]+0x30u);
            const std::size_t materials_end=rec[13]+std::size_t(count)*0x58u;
            const std::size_t colours_end=rec[14]+std::size_t(colour_count)*0x48u;
            if(materials_end>sys.size()||colours_end>sys.size())return false;
            std::vector<std::uint8_t> materials,colours;
            for(std::uint32_t k=0;k<count;++k){
                const auto m=rec[13]+k*0x58u;
                if(get(m+4)!=0x5400u||get(m+0x2c)!=~0u||get(m+0x40)!=~0u)continue;
                const auto source=warning_colours.find(get(m+0x18));
                const auto ci=get(m);
                if(source==warning_colours.end()||ci>=colour_count)continue;
                const auto old=rec[14]+ci*0x48u;
                const auto authored=a.data()+source->second;
                if(colours.empty()){
                    materials.assign(sys.data()+rec[13],sys.data()+materials_end);
                    colours.assign(sys.data()+rec[14],sys.data()+colours_end);
                }
                put32(materials,m-rec[13],std::uint32_t(colours.size()/0x48u));
                put32(materials,m-rec[13]+0x50u,ArcadeMaterialLightingTag);
                const auto next=put(colours,sys.data()+old,0x48u);
                std::memcpy(colours.data()+next+0x10,authored+0x10,12);
                std::memcpy(colours.data()+next+0x30,authored+0x30,12);
            }
            if(!colours.empty()){
                const auto mat_at=put(sys,materials.data(),materials.size(),4);
                const auto col_at=put(sys,colours.data(),colours.size(),4);
                put32(sys,obj_at+i*0x3cu+0x34u,std::uint32_t(mat_at));
                put32(sys,obj_at+i*0x3cu+0x38u,std::uint32_t(col_at));
                put32(sys,rec[6]+0x30u,std::uint32_t(colours.size()/0x48u));
            }
        }
        if(!ok)return false;
    }
    std::vector<std::size_t> infos(nobj,0);for(std::uint32_t i=0;i<nobj;++i)if(objs[i].arcade)infos[i]=put(sys,nullptr,0x3c);
    struct Job{bool vertices;std::size_t rec;std::vector<std::uint8_t> data;};std::vector<Job> jobs;
    std::vector<LightingEntry> lights;
    // The PC object at the place of each arcade object, for the rules below that copy a PC object's
    // values: the PC object holding the most of the arcade object's node spheres, half of them at least,
    // one to one, else the one of its index. A course section keeps the arcade's object order, which is not always
    // the PC's (r4dius 2026-10-24, San Francisco: arcade 4 is PC 3 ... 12 is 9; the PC road's colour
    // exposure went to other objects, the road without its glow and signs and houses glowing).
    std::vector<std::uint32_t> pc_place(nobj);for(std::uint32_t i=0;i<nobj;++i)pc_place[i]=i;
    if(!p.merge&&ps){
        const std::uint32_t pcount=le32(ps+4);std::vector<std::vector<Sphere>> psph;
        for(std::uint32_t q=0;q<pcount;++q){const std::size_t r=0x18u+std::size_t(q)*0x3cu+0x1cu;psph.push_back(r+4<=psz?node_spheres(ps,psz,le32(ps+r)):std::vector<Sphere>{});}
        for(std::uint32_t i=0;i<nobj;++i){
            if(!objs[i].arcade)continue;
            const auto asph=node_spheres(a.data(),a.size(),objs[i].at+u(objs[i].at));
            double best=0;std::int32_t q=-1;
            for(std::uint32_t k=0;k<pcount;++k){const double x=sphere_share(asph,psph[k]);if(x>best){best=x;q=std::int32_t(k);}}
            if(q>=0&&best>=0.5)pc_place[i]=std::uint32_t(q);
        }
        // one to one only: a PC object several arcade objects pick (a car's parts and LODs share their
        // nodes) leaves them all at their index
        std::map<std::uint32_t,std::uint32_t> picks;for(std::uint32_t i=0;i<nobj;++i)if(pc_place[i]!=i)++picks[pc_place[i]];
        for(std::uint32_t i=0;i<nobj;++i)if(pc_place[i]!=i&&picks[pc_place[i]]>1)pc_place[i]=i;
    }
    struct Sph{double x,y,z,r;std::uint32_t flags;};std::vector<Sph> pc_nodes;   // every PC node, for the LOD nodes' radius below
    for(std::uint32_t i=0;i<nobj;++i){
        if(!objs[i].arcade)continue;
        const std::size_t ob=objs[i].at;if(ob+0x34>a.size())return false;
        std::array<std::uint32_t,13> info{};for(unsigned k=0;k<13;++k)info[k]=u(ob+k*4u);
        const std::uint32_t ngroups=info[9],nmat=info[11],ncol=info[12];
        std::array<unsigned,9> order{0,1,2,3,4,5,6,7,8};
        std::stable_sort(order.begin(),order.end(),[&](unsigned x,unsigned y){return info[x]<info[y];});
        std::array<std::uint32_t,9> ends{},now{};
        for(unsigned j=0;j<9;++j)ends[order[j]]=j+1<9?info[order[j+1]]:info[order[j]]+ncol*0x48u;
        for(unsigned k=0;k<9;++k){
            if(ends[k]<info[k]||ob+ends[k]>a.size())return false;
            now[k]=std::uint32_t(put(sys,a.data()+ob+info[k],ends[k]-info[k]));
        }
        // (car lighting) the PC object's colours right after the arcade ones (colours come last above)
        std::uint32_t pc_colour_base=~0u;const std::uint8_t* pcobj=nullptr;
        if(lighting&&ps&&i<le32(pc.data())){
            pcobj=ps+0x18u+std::size_t(i)*0x3cu;
            const std::uint32_t pinfo=le32(pcobj+0x18),pcols=le32(pcobj+0x38);
            const std::uint32_t pn=std::size_t(pinfo)+0x34u<=psz?le32(ps+pinfo+0x30):0u;
            if(pn&&std::size_t(pcols)+std::size_t(pn)*0x48u<=psz){
                while((sys.size()-now[8])%0x48u)sys.push_back(0);
                pc_colour_base=std::uint32_t((sys.size()-now[8])/0x48u);
                put(sys,ps+pcols,std::size_t(pn)*0x48u);
            }
        }
        // material texture indices (layers +0x18 / +0x2C / +0x40, environment +0x54) to the new slots
        for(std::uint32_t mk=0;mk<nmat;++mk)for(const std::size_t f:{0x18u,0x2cu,0x40u,0x54u}){
            const std::size_t at=now[7]+std::size_t(mk)*0x58u+f;if(at+4>sys.size())return false;
            const std::uint32_t t=le32(sys.data()+at);
            if(t<arcade_ntex&&slot[t]!=~0u)put32(sys,at,slot[t]);
        }
        // Preserve the arcade's authored sampler bias on every layer, including
        // secondary light maps. Flattening -2/-3 to zero changes distant road
        // detail and spreads the light-map transitions across building trims.
        // The colours' exposure (+0x44, 410DD0: the glow alpha with sky_glow) the PC object at this place
        // sets where the arcade object left every one at 0 (r4dius 2026-10-22: the Golden Gate road glowed):
        // the same record with as many colours, else the PC's single value, else the record of the
        // same content.
        if(!lighting&&ps&&pc_place[i]<le32(pc.data())&&ncol){
            const auto exposure_at=[&](std::size_t k){return now[8]+k*0x48u+0x44u;};
            bool zero=true;for(std::uint32_t k=0;k<ncol;++k)if(le32(sys.data()+exposure_at(k))!=0u)zero=false;
            const std::uint8_t* prec=ps+0x18u+std::size_t(pc_place[i])*0x3cu;
            const std::uint32_t pinfo=le32(prec+0x18),pcols=le32(prec+0x38);
            const std::uint32_t pn=std::size_t(pinfo)+0x34u<=psz?le32(ps+pinfo+0x30):0u;
            if(zero&&pn&&std::size_t(pcols)+std::size_t(pn)*0x48u<=psz){
                const auto pexp=[&](std::uint32_t q){return le32(ps+pcols+std::size_t(q)*0x48u+0x44u);};
                bool uniform=true;for(std::uint32_t q=1;q<pn;++q)if(pexp(q)!=pexp(0))uniform=false;
                for(std::uint32_t k=0;k<ncol;++k){
                    std::uint32_t v=0;bool have=false;
                    if(pn==ncol){v=pexp(k);have=true;}
                    else if(uniform){v=pexp(0);have=true;}
                    else for(std::uint32_t q=0;q<pn;++q){
                        if(std::memcmp(ps+pcols+std::size_t(q)*0x48u,sys.data()+now[8]+std::size_t(k)*0x48u,0x44)!=0)continue;
                        if(!have){v=pexp(q);have=true;}else if(pexp(q)!=v){have=false;break;}
                    }
                    if(have)put32(sys,exposure_at(k),v);
                }
            }
        }
        // A colour record the PC object at this place has with the same content (its first 0x44 bytes) and
        // one exposure: the PC's exposure (r4dius 2026-10-24, Yosemite: the SLOW DOWN sign, -1 in the arcade
        // file where the PC's same colour has 0, came out dark); not for the cars (car lighting).
        if(!lighting&&ps&&pc_place[i]<le32(pc.data())&&ncol){
            const std::uint8_t* prec=ps+0x18u+std::size_t(pc_place[i])*0x3cu;
            const std::uint32_t pinfo=le32(prec+0x18),pcols=le32(prec+0x38);
            const std::uint32_t pn=std::size_t(pinfo)+0x34u<=psz?le32(ps+pinfo+0x30):0u;
            if(pn&&std::size_t(pcols)+std::size_t(pn)*0x48u<=psz){
                std::map<std::vector<std::uint8_t>,std::set<std::uint32_t>> same;
                for(std::uint32_t q=0;q<pn;++q){const std::uint8_t* r=ps+pcols+q*0x48u;same[std::vector<std::uint8_t>(r,r+0x44)].insert(le32(r+0x44));}
                for(std::uint32_t k=0;k<ncol;++k){
                    const std::uint8_t* r=sys.data()+now[8]+k*0x48u;
                    const auto it=same.find(std::vector<std::uint8_t>(r,r+0x44));
                    if(it!=same.end()&&it->second.size()==1u)put32(sys,now[8]+k*0x48u+0x44,*it->second.begin());
                }
            }
        }
        // The colours' diffuse alpha (+0x0C: the sky's glow strength with sky_glow) of a merged object whose
        // PC object sets one value below 1 to every colour and the arcade 1 (0.99 .. 1) to all of its own: the
        // PC's (r4dius 2026-10-24, Alaska: every course's sky is 0.25 on the PC, 1 in the arcade files, so
        // the sun and the sky burnt white with the glow four times as strong).
        if(p.merge&&ps&&i<le32(pc.data())&&ncol){
            const std::uint8_t* prec=ps+0x18u+std::size_t(i)*0x3cu;
            const std::uint32_t pinfo=le32(prec+0x18),pcols=le32(prec+0x38);
            const std::uint32_t pn=std::size_t(pinfo)+0x34u<=psz?le32(ps+pinfo+0x30):0u;
            if(pn&&std::size_t(pcols)+std::size_t(pn)*0x48u<=psz){
                bool uniform=true;for(std::uint32_t q=1;q<pn;++q)if(std::memcmp(ps+pcols+q*0x48u+0xc,ps+pcols+0xc,4)!=0)uniform=false;
                float v;std::memcpy(&v,ps+pcols+0xc,4);
                bool ones=true;for(std::uint32_t k=0;k<ncol;++k){float x;std::memcpy(&x,sys.data()+now[8]+k*0x48u+0xc,4);if(!(x>=0.98f))ones=false;}
                if(uniform&&v<0.98f&&ones){
                    // Keep the exposure adjustment for the scene and preserve the
                    // authored diffuse alpha for sky draws into the reflection cube.
                    const auto authored=put(sys,nullptr,std::size_t(ncol)*4u);
                    put32(sys,infos[i]+0x34u,ArcadeDiffuseAlphaInfoTag);
                    put32(sys,infos[i]+0x38u,std::uint32_t(authored));
                    for(std::uint32_t k=0;k<ncol;++k){
                        const auto alpha=now[8]+k*0x48u+0xcu;
                        put32(sys,authored+k*4u,le32(sys.data()+alpha));
                        std::memcpy(sys.data()+alpha,ps+pcols+0xc,4);
                    }
                }
            }
        }
        // The bounding sphere (node +04 centre, +10 radius: 405830's sort depth, 404B00's culling) of the
        // blended-pass nodes the arcade splits a PC node into: where the PC object at this place draws a
        // material from one node (blended, no matrix, no LOD) and the arcade from several, those take the
        // PC node's sphere, so they sort as one, behind the sea as on the PC (r4dius 2026-10-22: the start
        // bay's painted reflection panel, 44 nodes near the surface, was drawn over the water in pieces).
        if(ps&&pc_place[i]<le32(pc.data())){
            const std::uint8_t* prec=ps+0x18u+std::size_t(pc_place[i])*0x3cu;
            const std::uint32_t pnodes=le32(prec+0x1c),pmeshes=le32(prec+0x20),pprims=le32(prec+0x24),pdraws=le32(prec+0x28);
            // the one material a node's meshes draw: ~0u none, ~1u several or out of range
            const auto node_material=[](const std::uint8_t* base,std::size_t size,std::size_t n,std::uint32_t meshes,std::uint32_t prims,std::uint32_t draws){
                std::uint32_t m=~0u;
                for(unsigned l=0;l<4;++l){
                    const std::int32_t mi=std::int32_t(le32(base+n+0x28+l*4u));if(mi<0)continue;
                    const std::size_t me=meshes+std::size_t(mi)*8u;if(me+8u>size)return ~1u;
                    const std::uint32_t fp=le32(base+me);const std::int32_t np=std::int32_t(le32(base+me+4));
                    for(std::int32_t q=0;q<np;++q){
                        const std::size_t pr=prims+(std::size_t(fp)+std::size_t(q))*0x14u;if(pr+0x14u>size)return ~1u;
                        for(unsigned pass=0;pass<2;++pass){
                            const std::uint32_t d0=le32(base+pr+4+pass*4u);const std::int32_t c=std::int32_t(le32(base+pr+12+pass*4u));
                            for(std::int32_t r=0;r<c;++r){
                                const std::size_t dr=draws+(std::size_t(d0)+std::size_t(r))*0x20u;if(dr+8u>size)return ~1u;
                                const std::uint32_t mat=le32(base+dr+4);if(m==~0u)m=mat;else if(m!=mat)return ~1u;
                            }
                        }
                    }
                }
                return m;
            };
            // the nodes of the tree from node 0 (child +20, sibling +24) drawn in the blended pass, without
            // matrix or LOD, by the material they draw
            const auto blended=[&](const std::uint8_t* base,std::size_t size,std::uint32_t nodes,std::uint32_t meshes,std::uint32_t prims,std::uint32_t draws){
                std::map<std::uint32_t,std::vector<std::size_t>> out;
                std::vector<std::uint32_t> stack{0};std::vector<bool> seen;
                while(!stack.empty()){
                    const std::uint32_t k=stack.back();stack.pop_back();
                    if(k>=65536u)continue;if(k>=seen.size())seen.resize(k+1u,false);if(seen[k])continue;seen[k]=true;
                    const std::size_t n=nodes+std::size_t(k)*0x38u;if(n+0x38u>size)continue;
                    for(const unsigned off:{0x24u,0x20u}){const std::int32_t c=std::int32_t(le32(base+n+off));if(c>=0)stack.push_back(std::uint32_t(c));}
                    const std::uint32_t fl=le32(base+n);
                    if(!(fl&2u)||(fl&0x10u)||std::int32_t(le32(base+n+0x1c))>=0)continue;
                    const std::uint32_t m=node_material(base,size,n,meshes,prims,draws);
                    if(m<~1u)out[m].push_back(n);
                }
                return out;
            };
            const auto pcn=blended(ps,psz,pnodes,pmeshes,pprims,pdraws);
            const auto arn=blended(sys.data(),sys.size(),now[0],now[2],now[3],now[4]);
            for(const auto& [m,list]:arn){
                const auto it=pcn.find(m);
                if(list.size()<2u||it==pcn.end()||it->second.size()!=1u)continue;
                // (the same material: its texture the same slot as the PC's)
                const std::uint32_t pmats=le32(prec+0x34),pinfo=le32(prec+0x18);
                if(std::size_t(pinfo)+0x34u>psz||m>=le32(ps+pinfo+0x2c)||m>=nmat||std::size_t(pmats)+(m+1u)*0x58u>psz)continue;
                if(le32(ps+pmats+m*0x58u+0x18)!=le32(sys.data()+now[7]+m*0x58u+0x18))continue;
                for(const auto n:list)std::memcpy(sys.data()+n+4,ps+it->second[0]+4,16);
            }
        }
        // The radius (+10: 404B00's size on screen, so the LOD and the smallest drawn) of the LOD nodes
        // (flag 0x10) the arcade gives one by one to what the PC puts under one LOD node: an arcade LOD node
        // with no PC node at its sphere (centre and radius within 1% of the radius + 0.05), inside exactly
        // one PC LOD node more than twice as large (5% slack), takes that node's radius, so it changes
        // detail where the PC's does (r4dius 2026-10-24: Alpine's sheep, each with its own 1 m LOD node,
        // the PC's flock one of 52 m, went to their low detail near the road).
        if(ps){
            // the nodes of the tree from node 0 (child +20, sibling +24) of a node table
            const auto tree=[](const std::uint8_t* buf,std::size_t size,std::size_t nodes){
                std::vector<std::uint32_t> out,stack{0};std::set<std::uint32_t> seen;
                while(!stack.empty()){
                    const std::uint32_t k=stack.back();stack.pop_back();
                    if(k>=65536u||!seen.insert(k).second)continue;
                    const std::size_t at=nodes+std::size_t(k)*0x38u;if(at+0x38u>size)continue;
                    out.push_back(k);
                    for(const unsigned off:{0x24u,0x20u}){const std::int32_t c=std::int32_t(le32(buf+at+off));if(c>=0)stack.push_back(std::uint32_t(c));}
                }
                return out;};
            const auto sphere=[](const std::uint8_t* n){
                Sph s{};float f[4];std::memcpy(f,n+4,16);s.x=f[0];s.y=f[1];s.z=f[2];s.r=f[3];s.flags=le32(n);return s;};
            if(pc_nodes.empty())
                for(std::uint32_t q=0;q<le32(ps+4);++q){
                    if(0x18u+std::size_t(q)*0x3cu+0x20u>psz)break;
                    const std::size_t base=le32(ps+0x18u+std::size_t(q)*0x3cu+0x1cu);
                    for(const auto k:tree(ps,psz,base))pc_nodes.push_back(sphere(ps+base+std::size_t(k)*0x38u));
                }
            const auto dist=[](const Sph& a,const Sph& b){return std::sqrt((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)+(a.z-b.z)*(a.z-b.z));};
            for(const auto k:tree(sys.data(),sys.size(),now[0])){
                const std::size_t n=now[0]+std::size_t(k)*0x38u;
                if(!(le32(sys.data()+n)&0x10u))continue;
                const Sph c=sphere(sys.data()+n);const double tol=0.01*c.r+0.05;
                if(std::any_of(pc_nodes.begin(),pc_nodes.end(),[&](const Sph& p){return dist(c,p)<=tol&&std::fabs(c.r-p.r)<=tol;}))continue;
                const Sph* group=nullptr;std::size_t groups=0;
                for(const auto& p:pc_nodes)if((p.flags&0x10u)&&p.r>2*c.r&&dist(c,p)+c.r<=1.05*p.r){group=&p;++groups;}
                if(groups==1){const float r=float(group->r);std::memcpy(sys.data()+n+0x10,&r,4);}
            }
        }
        // The mip filter (layer flags bits 19-20, 409430: D3DSAMP_MIPFILTER) of a layer the PC object at
        // this place samples with mipmaps where the arcade layer has none, or linear ones where the arcade's
        // are point, the same material and texture (r4dius 2026-10-22: the painted reflections in the water
        // broke into flickering blocks; the arcade's own pictures carry their whole mip chain. 2026-10-24: New
        // York's crossing showed square blocks with the arcade's point mipmaps).
        if(ps&&pc_place[i]<le32(pc.data())&&nmat){
            const std::uint8_t* prec=ps+0x18u+std::size_t(pc_place[i])*0x3cu;
            const std::uint32_t pinfo=le32(prec+0x18),pmats=le32(prec+0x34);
            const std::uint32_t pm=std::size_t(pinfo)+0x34u<=psz?le32(ps+pinfo+0x2c):0u;
            if(std::size_t(pmats)+std::size_t(pm)*0x58u<=psz)
                for(std::uint32_t mk=0;mk<nmat&&mk<pm;++mk)for(unsigned l=0;l<3;++l){
                    const std::size_t at=now[7]+std::size_t(mk)*0x58u+8u+l*0x14u;
                    const std::uint8_t* pl=ps+pmats+std::size_t(mk)*0x58u+8u+l*0x14u;
                    const std::uint32_t f=le32(sys.data()+at),pf=le32(pl);
                    if(le32(sys.data()+at+0x10)!=le32(pl+0x10)||le32(pl+0x10)>=ptex)continue;
                    if(((f>>19)&3u)<((pf>>19)&3u))put32(sys,at,(f&~0x180000u)|(pf&0x180000u));
                }
        }
        // (car lighting) each material's PC record: the PC material with the same textures (layers, environment),
        // the one with the same flags first; its colour index into the PC colours, the layers' LOD bias as above
        if(pc_colour_base!=~0u){
            const std::uint32_t pinfo=le32(pcobj+0x18),pmats=le32(pcobj+0x34);
            const std::uint32_t pm=std::size_t(pinfo)+0x34u<=psz?le32(ps+pinfo+0x2c):0u;
            if(std::size_t(pmats)+std::size_t(pm)*0x58u<=psz)
                for(std::uint32_t mk=0;mk<nmat;++mk){
                    const std::size_t at=now[7]+std::size_t(mk)*0x58u;
                    std::int64_t best=-1;
                    for(std::uint32_t q=0;q<pm;++q){
                        const std::uint8_t* m=ps+pmats+std::size_t(q)*0x58u;
                        bool same=true;for(const std::size_t f:{0x18u,0x2cu,0x40u,0x54u})if(le32(m+f)!=le32(sys.data()+at+f))same=false;
                        if(!same)continue;
                        if(best<0)best=q;
                        if(le32(m+4)==le32(sys.data()+at+4)){best=q;break;}
                    }
                    if(best<0)continue;
                    LightingEntry e{std::uint32_t(at),{},{}};
                    std::memcpy(e.arcade.data(),sys.data()+at,0x58);
                    std::memcpy(e.pc.data(),ps+pmats+std::size_t(best)*0x58u,0x58);
                    // (the PC colour where the arcade's own one has the same content)
                    const std::uint32_t pci=le32(e.pc.data()),aci=le32(e.arcade.data());
                    const std::uint32_t pcols=le32(pcobj+0x38);
                    const bool same_colour=aci<ncol&&pci<le32(ps+pinfo+0x30)&&std::memcmp(ps+pcols+std::size_t(pci)*0x48u,sys.data()+now[8]+std::size_t(aci)*0x48u,0x48)==0;
                    const std::uint32_t ci=same_colour?aci:pc_colour_base+pci;std::memcpy(e.pc.data(),&ci,4);
                    for(unsigned l=0;l<3;++l)std::memcpy(e.pc.data()+8+l*0x14u+8,e.arcade.data()+8+l*0x14u+8,4);
                    if(e.pc!=e.arcade)lights.push_back(e);
                }
        }
        // Keep the authored arcade normals. A PC-position/mean-normal match is
        // not a lighting oracle: its material may use the opposite direction.
        const auto vb_slots=put(sys,nullptr,16u*ngroups),ib_slots=put(sys,nullptr,4u*ngroups);
        const auto shader=put(sys,nullptr,0x18u*ngroups*nmat);
        std::vector<std::size_t> group_job(ngroups,SIZE_MAX);
        for(std::uint32_t g=0;g<ngroups;++g){
            const std::size_t gr=ob+info[6]+g*0x2cu;if(gr+0x2c>a.size())return false;
            const std::int32_t s=std::int32_t(u(gr));const std::uint32_t streams=s>1?std::uint32_t(s):1u;
            const std::uint32_t ioff=u(gr+4),ib=u(gr+0x18),vb=u(gr+0x1c),fvf=u(gr+0x20),stride=u(gr+0x24);
            const std::uint32_t pc_stride=fvf_stride(fvf,false,stride),no=fvf?position_bytes(fvf):12u;
            const bool normal=(fvf&D3DFVF_NORMAL)||!fvf;
            if(fvf_stride(fvf,true,stride)!=stride||streams>4)return false;
            const std::uint32_t nv=stride?vb/stride:0;std::size_t stream_bytes=0;
            for(unsigned k=0;k<4;++k){
                const std::uint32_t z3[3]{0,0,0};const auto rec=put(sys,reinterpret_cast<const std::uint8_t*>(z3),12);
                put32(sys,vb_slots+(g*4+k)*4,std::uint32_t(rec));
                if(k>=streams)continue;
                const std::size_t voff=ob+u(gr+8+k*4);if(voff+std::size_t(nv)*stride>a.size())return false;
                std::vector<std::uint8_t> v;v.reserve(std::size_t(nv)*pc_stride);
                for(std::uint32_t n=0;n<nv;++n){
                    const std::uint8_t* src=a.data()+voff+std::size_t(n)*stride;
                    if(!normal){v.insert(v.end(),src,src+stride);continue;}
                    v.insert(v.end(),src,src+no);
                    const std::uint32_t p=le32(src+no);
                    std::int32_t x=std::int32_t(p&0x7ffu),y=std::int32_t((p>>11)&0x7ffu),z=std::int32_t((p>>22)&0x3ffu);
                    if(x&0x400)x-=0x800;if(y&0x400)y-=0x800;if(z&0x200)z-=0x400;
                    float f[3]{float(double(x)/1023.0),float(double(y)/1023.0),float(double(z)/511.0)};
                    const auto* fb=reinterpret_cast<const std::uint8_t*>(f);v.insert(v.end(),fb,fb+12);
                    v.insert(v.end(),src+no+4,src+stride);
                    // The custom declaration (FVF 0, 52 bytes: position, normal, UV, 8 bytes, a vector): the
                    // arcade stores binormal B. Type 1 uses the PC tangent B x N; the dedicated arcade
                    // type-3 water shader consumes the raw basis, as the original GPU does.
                    if(!fvf&&pc_stride==52u){
                        float b[3];std::memcpy(b,v.data()+v.size()-12,12);
                        const float t[3]{b[1]*f[2]-b[2]*f[1],b[2]*f[0]-b[0]*f[2],b[0]*f[1]-b[1]*f[0]};
                        if(u(gr+0x28u)!=3u)std::memcpy(v.data()+v.size()-12,t,12);
                        // Type 3 uses declaration 625BE0: UV0 at 24, raw arcade basis at 32, UV1 at 44.
                        // The arcade places UV1 before its binormal. Type 1 keeps that order.
                        if(u(gr+0x28u)==3u){
                            std::uint8_t uv1[8];auto* vertex=v.data()+v.size()-52u;
                            float basis[3];std::memcpy(basis,vertex+40u,12);
                            std::memcpy(uv1,vertex+32u,8);std::memcpy(vertex+32u,basis,12);std::memcpy(vertex+44u,uv1,8);
                        }
                    }
                }
                stream_bytes=v.size();jobs.push_back({true,rec,std::move(v)});
            }
            const std::uint32_t z3[3]{0,0,0};const auto rec=put(sys,reinterpret_cast<const std::uint8_t*>(z3),12);
            put32(sys,ib_slots+g*4,std::uint32_t(rec));
            if(ob+ioff+ib>a.size())return false;
            group_job[g]=jobs.size();
            jobs.push_back({false,rec,std::vector<std::uint8_t>(a.begin()+std::ptrdiff_t(ob+ioff),a.begin()+std::ptrdiff_t(ob+ioff+ib))});
            const std::size_t pg=now[6]+g*0x2cu;
            for(unsigned k=1;k<=5;++k)put32(sys,pg+k*4,0);
            put32(sys,pg+0x1c,std::uint32_t(stream_bytes));put32(sys,pg+0x24,pc_stride);
        }
        // Ranges the PC draws as strips: the arcade's lists (5) / quad lists (8) become strips appended
        // to their group's index data (primitives 0x14: group, first draw[2], draws[2]; draws: range +8).
        {
            const std::uint32_t nprims=info[4]>info[3]?(info[4]-info[3])/0x14u:0u;
            std::vector<bool> done;
            for(std::uint32_t pk=0;pk<nprims;++pk){
                const std::size_t pr=now[3]+pk*0x14u;
                const std::uint32_t g=le32(sys.data()+pr);
                if(g>=ngroups||group_job[g]==SIZE_MAX)continue;
                for(unsigned pass=0;pass<2;++pass){
                    const std::uint32_t first=le32(sys.data()+pr+4+pass*4),n=le32(sys.data()+pr+12+pass*4);
                    for(std::uint32_t dk=first;dk<first+n;++dk){
                        const std::size_t dr=now[4]+std::size_t(dk)*0x20u+8;if(dr+4>sys.size())return false;
                        const std::uint32_t rg=le32(sys.data()+dr);
                        if(rg<done.size()&&done[rg])continue;
                        if(rg>=done.size())done.resize(rg+1,false);
                        done[rg]=true;
                        const std::size_t rr=now[5]+std::size_t(rg)*16u;if(rr+12>sys.size())return false;
                        const std::uint32_t kind=le32(sys.data()+rr),st=le32(sys.data()+rr+4),cnt=le32(sys.data()+rr+8);
                        if(kind==6)continue;
                        auto& data=jobs[group_job[g]].data;
                        const std::size_t n_idx=kind==5?std::size_t(cnt)*3:std::size_t(cnt)*4;
                        if((std::size_t(st)+n_idx)*2>data.size())return false;
                        const auto at=[&](std::size_t k){return std::uint16_t(data[(st+k)*2]|data[(st+k)*2+1]<<8);};
                        std::vector<std::uint16_t> strip;
                        const auto piece=[&](std::initializer_list<std::uint16_t> p){
                            if(!strip.empty()){const auto last=strip.back();strip.push_back(last);strip.push_back(*p.begin());if(strip.size()%2)strip.push_back(*p.begin());}
                            strip.insert(strip.end(),p.begin(),p.end());};
                        if(kind==5)for(std::size_t k=0;k+2<n_idx;k+=3)piece({at(k),at(k+1),at(k+2)});
                        else for(std::size_t k=0;k+3<n_idx;k+=4)piece({at(k+1),at(k+2),at(k),at(k+3)});
                        const std::uint32_t start=std::uint32_t(data.size()/2);
                        for(const auto v:strip){data.push_back(std::uint8_t(v));data.push_back(std::uint8_t(v>>8));}
                        put32(sys,rr,6);put32(sys,rr+4,start);put32(sys,rr+8,strip.size()>2?std::uint32_t(strip.size()-2):0u);
                    }
                }
            }
            for(std::uint32_t g=0;g<ngroups;++g)if(group_job[g]!=SIZE_MAX)put32(sys,now[6]+g*0x2cu+0x18,std::uint32_t(jobs[group_job[g]].data.size()));
        }
        for(unsigned k=0;k<9;++k)put32(sys,infos[i]+k*4,now[k]);
        put32(sys,infos[i]+36,ngroups);put32(sys,infos[i]+40,info[10]);put32(sys,infos[i]+44,nmat);put32(sys,infos[i]+48,ncol);
        const std::uint32_t o[15]{ArcadeObjectLightingTag,std::uint32_t(ib_slots),std::uint32_t(vb_slots),std::uint32_t(shader),now[1],std::uint32_t(infos[i]),std::uint32_t(infos[i]),
                                  now[0],now[2],now[3],now[4],now[5],now[6],now[7],now[8]};
        std::memcpy(sys.data()+obj_at+i*0x3cu,o,sizeof o);
    }
    for(auto& j:jobs)if(!j.vertices)put32(sys,j.rec+4,std::uint32_t(put(sys,j.data.data(),j.data.size())));
    for(auto& j:jobs)if(j.vertices)put32(sys,j.rec+4,std::uint32_t(put(vid,j.data.data(),j.data.size(),16)));
    if(!lights.empty()){   // (car lighting) the table, at the end of the video section
        while(vid.size()%4)vid.push_back(0);
        const std::uint32_t start=std::uint32_t(vid.size());
        for(const auto& e:lights){const std::size_t o=vid.size();vid.resize(o+4);put32(vid,o,e.at);
            vid.insert(vid.end(),e.arcade.begin(),e.arcade.end());vid.insert(vid.end(),e.pc.begin(),e.pc.end());}
        const std::size_t o=vid.size();vid.resize(o+12);put32(vid,o,std::uint32_t(lights.size()));put32(vid,o+4,start);std::memcpy(vid.data()+o+8,"OR2L",4);
    }
    while(sys.size()%16)sys.push_back(0);
    out.resize(16);put32(out,0,nobj);put32(out,4,ntex);put32(out,8,std::uint32_t(sys.size()));put32(out,12,std::uint32_t(vid.size()));
    out.insert(out.end(),sys.begin(),sys.end());out.insert(out.end(),vid.begin(),vid.end());
    return true;
}
bool convert_model(const std::vector<std::uint8_t>& file,const Plan& p,const std::vector<std::uint8_t>& pc,
                   std::vector<std::uint8_t>& out,bool lighting,std::string_view name){
    return convert_model_members(arcade_xmt_member(file,"mdl.bin"),arcade_xmt_member(file,"tex.bin"),p,pc,out,lighting,name);
}
}
bool arcade_model_from_members(const std::vector<std::uint8_t>& mdl,const std::vector<std::uint8_t>& tex,std::vector<std::uint8_t>& out){
    return convert_model_members(mdl,tex,Plan{},{},out,false,{});
}

// A course section list file with its node lists in the PC's form. Both: a 0x30-byte header (two zeros,
// one offset per object table), then per object a table of one offset per course segment (relative to
// the table) and the lists. The PC's lists are u16 node indices ending with FFFF (405360's lists,
// race_area_runtime.cpp); the arcade's are u32 ending with FFFFFFFF, which the PC reads as index, 0,
// index, 0 ...: the object's root node in every list, so the whole object, its distant copies and
// alternatives were drawn over the course (r4dius 2026-10-23: Palm Beach's city low-poly and blurred).
// Data already in u16 or not understood comes back as it is (tools/arcade/arcade_model.py lists16). The
// tables of the objects in `hidden` list nothing (hidden_objects); an object of `pc_tables` (the PC object
// drawn in its place: the model entry's "|j=k") takes the PC's lists, with as many segments; the nodes of
// `drop` ({object: nodes}) leave that object's lists.
using SectionTables=std::vector<std::vector<std::vector<std::uint16_t>>>;   // per object, per segment
static std::vector<std::uint8_t> section_lists_u16(std::vector<std::uint8_t> data,const std::set<std::uint32_t>& hidden,
                                                   const std::map<std::uint32_t,std::vector<std::vector<std::uint16_t>>>& pc_tables,
                                                   const std::map<std::uint32_t,std::set<std::uint32_t>>& drop){
    const auto u=[&](std::size_t o){return le32(data.data()+o);};
    if(data.size()<12)return data;
    const std::uint32_t first=u(8);
    if(first<12||first>data.size()||(first-8)%4)return data;
    const std::uint32_t n=(first-8)/4;
    std::vector<std::uint32_t> offs(n);for(std::uint32_t k=0;k<n;++k){offs[k]=u(8+4*k);if(offs[k]>data.size()||(k&&offs[k]<offs[k-1]))return data;}
    // PC objects drawn after the arcade's ones (objects n, n + 1 ...: the model entry's "|j=k" past them)
    std::vector<std::uint32_t> extra;
    for(const auto& [k,l]:pc_tables)if(k>=n)extra.push_back(k);
    for(std::size_t i=0;i<extra.size();++i)if(extra[i]!=n+i){extra.clear();break;}
    std::vector<std::uint8_t> out(data.begin(),data.begin()+8);out.resize(8+4*(n+extra.size()),0);std::vector<std::uint32_t> now;
    for(std::uint32_t k=0;k<n;++k){
        const std::size_t t=offs[k],end=k+1<n?offs[k+1]:data.size();
        if(t+4>end)return data;
        const std::uint32_t segs=u(t)/4;if(std::size_t(segs)*4>end-t)return data;
        while(out.size()%4)out.push_back(0);
        now.push_back(std::uint32_t(out.size()));
        std::vector<std::uint8_t> body;std::map<std::uint32_t,std::uint32_t> at;std::vector<std::uint32_t> rel;
        if(hidden.count(k)){
            for(std::uint32_t j=0;j<segs;++j){const std::size_t o=out.size();out.resize(o+4);put32(out,o,segs*4u);}
            out.push_back(0xff);out.push_back(0xff);continue;
        }
        if(const auto pt=pc_tables.find(k);pt!=pc_tables.end()&&pt->second.size()==segs){
            std::map<std::vector<std::uint16_t>,std::uint32_t> lists;
            for(const auto& l:pt->second){
                auto it=lists.find(l);
                if(it==lists.end()){
                    it=lists.emplace(l,segs*4u+std::uint32_t(body.size())).first;
                    for(const auto v:l){body.push_back(std::uint8_t(v));body.push_back(std::uint8_t(v>>8));}
                    body.push_back(0xff);body.push_back(0xff);
                }
                rel.push_back(it->second);
            }
            for(const auto r:rel){const std::size_t o=out.size();out.resize(o+4);put32(out,o,r);}
            out.insert(out.end(),body.begin(),body.end());
            continue;
        }
        for(std::uint32_t j=0;j<segs;++j){
            const std::uint32_t e=u(t+4*j);
            auto it=at.find(e);
            if(it==at.end()){
                std::size_t q=t+e;std::vector<std::uint16_t> vals;
                for(;;){
                    if(q+4>end)return data;
                    const std::uint32_t x=u(q);q+=4;
                    if(x==0xffffffffu)break;
                    if(x>=0xffffu)return data;
                    if(const auto dk=drop.find(k);dk==drop.end()||!dk->second.count(x))vals.push_back(std::uint16_t(x));
                }
                vals.push_back(0xffffu);
                it=at.emplace(e,segs*4u+std::uint32_t(body.size())).first;
                for(const auto v:vals){body.push_back(std::uint8_t(v));body.push_back(std::uint8_t(v>>8));}
            }
            rel.push_back(it->second);
        }
        for(const auto r:rel){const std::size_t o=out.size();out.resize(o+4);put32(out,o,r);}
        out.insert(out.end(),body.begin(),body.end());
    }
    for(const auto k:extra){
        while(out.size()%4)out.push_back(0);
        now.push_back(std::uint32_t(out.size()));
        const auto& per=pc_tables.at(k);const std::uint32_t segs=std::uint32_t(per.size());
        std::vector<std::uint8_t> body;std::vector<std::uint32_t> rel;std::map<std::vector<std::uint16_t>,std::uint32_t> lists;
        for(const auto& l:per){
            auto it=lists.find(l);
            if(it==lists.end()){
                it=lists.emplace(l,segs*4u+std::uint32_t(body.size())).first;
                for(const auto v:l){body.push_back(std::uint8_t(v));body.push_back(std::uint8_t(v>>8));}
                body.push_back(0xff);body.push_back(0xff);
            }
            rel.push_back(it->second);
        }
        for(const auto r:rel){const std::size_t o=out.size();out.resize(o+4);put32(out,o,r);}
        out.insert(out.end(),body.begin(),body.end());
    }
    for(std::uint32_t k=0;k<now.size();++k)put32(out,8+4*k,now[k]);
    return out;
}
// The leaf nodes (no child) of the tree from node 0 whose mesh 0 draws only texture slots of `slots` (layer
// 0's texture of each draw's material; slot_of maps a file's texture index to its slot): arcade_model.py
// leaf_nodes_drawing.
static std::set<std::uint32_t> leaf_nodes_drawing(const std::uint8_t* buf,std::size_t size,std::size_t nodes,std::size_t meshes,
    std::size_t prims,std::size_t draws,std::size_t mats,const std::set<std::uint32_t>& slots,const std::function<std::int64_t(std::uint32_t)>& slot_of){
    const auto u=[&](std::size_t o)->std::uint32_t{return o+4<=size?le32(buf+o):0u;};
    std::set<std::uint32_t> out,seen;std::vector<std::uint32_t> stack{0};
    while(!stack.empty()){
        const std::uint32_t k=stack.back();stack.pop_back();
        if(k>=65536u||!seen.insert(k).second)continue;
        const std::size_t n=nodes+std::size_t(k)*0x38u;if(n+0x38u>size)continue;
        const std::int32_t ch=std::int32_t(u(n+0x20)),sb=std::int32_t(u(n+0x24)),m=std::int32_t(u(n+0x28));
        if(sb>=0)stack.push_back(std::uint32_t(sb));
        if(ch>=0)stack.push_back(std::uint32_t(ch));
        if(ch>=0||m<0)continue;
        const std::uint32_t fp=u(meshes+std::size_t(m)*8u);const std::int32_t np=std::int32_t(u(meshes+std::size_t(m)*8u+4));
        bool any=false,only=true;
        for(std::int32_t q=0;q<np;++q){
            const std::size_t pr=prims+(std::size_t(fp)+std::size_t(q))*0x14u;
            for(unsigned pass=0;pass<2;++pass){
                const std::uint32_t first=u(pr+4+pass*4),cnt=u(pr+12+pass*4);if(cnt>=0x10000u)continue;
                for(std::uint32_t dk=first;dk<first+cnt;++dk){
                    const std::int64_t t=slot_of(u(mats+std::size_t(u(draws+std::size_t(dk)*0x20u+4))*0x58u+0x18));
                    any=true;if(t<0||!slots.count(std::uint32_t(t)))only=false;
                }
            }
        }
        if(any&&only)out.insert(k);
    }
    return out;
}
// The u16 node lists of a PC section list file (without its size word), per object, per segment;
// empty when not understood (arcade_model.py section_tables).
static SectionTables pc_section_tables(const std::vector<std::uint8_t>& d){
    const auto u=[&](std::size_t o){return le32(d.data()+o);};
    if(d.size()<12)return {};
    const std::uint32_t first=u(8);
    if(first<12||first>d.size()||(first-8)%4)return {};
    SectionTables out;
    for(std::uint32_t k=0;k<(first-8)/4;++k){
        const std::size_t t=u(8+4*k);if(t+4>d.size())return {};
        std::vector<std::vector<std::uint16_t>> per;
        for(std::uint32_t j=0;j<u(t)/4;++j){
            if(t+4*j+4>d.size())return {};
            std::size_t q=t+u(t+4*j);std::vector<std::uint16_t> l;
            for(;;){
                if(q+2>d.size())return {};
                const std::uint16_t x=std::uint16_t(d[q]|d[q+1]<<8);q+=2;
                if(x==0xffffu)break;
                l.push_back(x);
            }
            per.push_back(std::move(l));
        }
        out.push_back(std::move(per));
    }
    return out;
}
// The arcade objects the PC never draws: a PC object whose section table lists nothing in every segment
// (r4dius 2026-10-23: Palm Beach's low-detail city blocks over the city, the PC's object 8 / the arcade's
// 3), matched by its root node (centre, radius) to exactly one arcade object, no listed PC object sharing
// it. Without an exact match, by all its nodes: the arcade object holding the most of the PC object's node
// spheres (centre and radius within 1% of the radius + 0.05), at least 90% of them, where no listed PC
// object has a larger share of its own in that arcade object (r4dius 2026-10-24: Deep Lake's bridge, the
// PC's object 8 / the arcade's 1, moved by 0.5: a second rail and parapet over the bridge's own, the arch's
// shadow on the road covered. Palm Beach's PC objects 4 and 9 are two variants sharing 55-76% with arcade 5
// and 6: those stay, arcade 5 holds the start's palm trees).
// arcade_model.py hidden_objects. a: the arcade mdl.bin; pmt: the PC model file; bin: the PC section lists
// without their size word.
static std::set<std::uint32_t> hidden_objects(const std::vector<std::uint8_t>& a,const std::vector<std::uint8_t>& pmt,const std::vector<std::uint8_t>& bin){
    std::set<std::uint32_t> out;
    using Root=std::array<std::uint8_t,20>;   // flags, centre, radius
    const auto ua=[&](std::size_t o)->std::uint32_t{return o+4<=a.size()?le32(a.data()+o):0u;};
    std::vector<Root> ar,pr;std::vector<std::size_t> anodes,pnodes;
    for(std::uint32_t i=0;i<ua(4);++i){const std::size_t b=ua(ua(8)+i*4u),r=b+ua(b);if(r+20>a.size())return out;
        Root x{};std::memcpy(x.data(),a.data()+r,20);ar.push_back(x);anodes.push_back(r);}
    if(pmt.size()<16)return out;
    const std::size_t sysz=le32(pmt.data()+8);if(16+sysz>pmt.size())return out;
    const std::uint8_t* s=pmt.data()+16;
    for(std::uint32_t i=0;i<le32(s+4);++i){const std::size_t o=0x18u+std::size_t(i)*0x3cu;if(o+0x20>sysz)return out;
        const std::size_t r=std::size_t(le32(s+o+0x1c));if(r+20>sysz)return out;
        Root x{};std::memcpy(x.data(),s+r,20);pr.push_back(x);pnodes.push_back(r);}
    const auto same=[](const Root& p,const Root& q){return std::memcmp(p.data()+4,q.data()+4,16)==0;};
    std::map<std::uint32_t,std::vector<Sphere>> psph,asph;
    const auto pc_sph=[&](std::uint32_t k)->const std::vector<Sphere>&{auto it=psph.find(k);if(it==psph.end())it=psph.emplace(k,node_spheres(s,sysz,pnodes[k])).first;return it->second;};
    const auto ar_sph=[&](std::uint32_t j)->const std::vector<Sphere>&{auto it=asph.find(j);if(it==asph.end())it=asph.emplace(j,node_spheres(a.data(),a.size(),anodes[j])).first;return it->second;};
    if(bin.size()<12)return out;
    const auto ud=[&](std::size_t o)->std::uint32_t{return o+4<=bin.size()?le32(bin.data()+o):0u;};
    const std::uint32_t first=ud(8);if(first<12||(first-8)%4)return out;
    const std::uint32_t n=(first-8)/4;
    const auto never=[&](std::uint32_t k){
        const std::size_t t=ud(8+4*k);const std::uint32_t segs=ud(t)/4;if(!segs)return false;
        for(std::uint32_t j=0;j<segs;++j){const std::size_t q=t+ud(t+4*j);if(q+2>bin.size()||bin[q]!=0xff||bin[q+1]!=0xff)return false;}
        return true;};
    const std::uint32_t m=std::min<std::uint32_t>(n,std::uint32_t(pr.size()));
    for(std::uint32_t k=0;k<m;++k){
        if(!never(k))continue;
        std::vector<std::uint32_t> match;for(std::uint32_t j=0;j<ar.size();++j)if(same(ar[j],pr[k]))match.push_back(j);
        bool shared=false;for(std::uint32_t q=0;q<m;++q)if(q!=k&&same(pr[q],pr[k])&&!never(q))shared=true;
        if(match.size()==1&&!shared){out.insert(match[0]);continue;}
        if(!match.empty())continue;
        double best=0;std::int32_t j=-1;
        for(std::uint32_t i=0;i<ar.size();++i){const double x=sphere_share(pc_sph(k),ar_sph(i));if(x>best){best=x;j=std::int32_t(i);}}
        if(j<0||best<0.9)continue;
        bool taken=false;
        for(std::uint32_t q=0;q<m&&!taken;++q)if(q!=k&&!never(q)&&sphere_share(pc_sph(q),ar_sph(std::uint32_t(j)))>best)taken=true;
        if(!taken)out.insert(std::uint32_t(j));
    }
    return out;
}
std::vector<std::uint8_t> arcade_headlight_mask(const std::string& arcade_data){
    if(arcade_data.empty())return {};
    const auto raw=arcade_xmt_member(read_file(arcade_data+"/spr_etc_xst.gz"),nullptr);
    if(raw.size()<12u)return {};
    const auto offset=le32(raw.data()+4),count=le32(raw.data()+8);
    if(offset>raw.size()||raw.size()-offset<12u||count!=8u||
        std::memcmp(raw.data()+offset,"XPR0",4)!=0)return {};
    // Adapt the sprite archive's XPR header to the model texture decoder.
    std::vector<std::uint8_t> wrapped(32u);
    put32(wrapped,4,count);
    wrapped.insert(wrapped.end(),raw.begin()+offset,raw.end());
    return arcade_xpr_dds(wrapped,5u);
}
bool arcade_model_file(const std::string& dir,const std::string& relative,const std::string& pc_path,std::vector<std::uint8_t>& out){
    const auto* entry=model_entry(relative);if(!entry)return false;
    auto name=lower(relative);if(const auto s=name.find_last_of("/\\");s!=std::string::npos)name.erase(0,s+1);
    const auto ends=[&](const char* x){const std::size_t n=std::strlen(x);return name.size()>n&&name.compare(name.size()-n,n,x)==0;};
    if(ends("_pmt.sz")){
        const auto file=read_file(dir+"/"+name.substr(0,name.size()-7)+"_xmt.gz");
        if(file.empty())return false;
        const auto plan=plan_of(entry->text);
        const bool pc_picks=std::any_of(plan.order.begin(),plan.order.end(),[](std::int32_t k){return k<0;});
        // (a course section in the PC's texture order reads the PC file too, when there is one: its
        // slots' PC pictures go with the arcade ones, convert_model)
        const auto pc=plan.merge||pc_picks||(!plan.order.empty()&&!pc_path.empty())?inflate_all(read_file(pc_path)):std::vector<std::uint8_t>{};
        if((plan.merge||pc_picks)&&pc.empty())return false;
        // the cars carry their PC lighting too (tweak car_lighting)
        const auto folder=lower(relative);const bool cars=folder.compare(0,5,"cars/")==0||folder.compare(0,5,"cars\\")==0;
        if(!convert_model(file,plan,pc,out,cars,name))return false;
        if(tweak_on(Tweak::CourseGeometryFixes)){
            if(name=="cs_cs_palm_pmt.sz")repair_palm_wall_corner(out);
            if(name=="cs_cs_sanf_pmt.sz")repair_bay_terrain_seam(out);
        }
        if(name=="cs_cs_alpi_pmt.sz"&&tweak_on(Tweak::CourseTextureFixes))repair_alpine_slope_texture(out);
        if(name=="cs_cs_sanf_pmt.sz")restore_bay_ship_fog(out);
        if(name=="cs_cs_amaz_pmt.sz")repair_jungle_foliage(out);
        return true;
    }
    if(ends("_bin.sz")&&name.compare(0,3,"cs_")==0){   // course / environment / backdrop section lists
        std::set<std::uint32_t> hidden;
        std::map<std::uint32_t,std::vector<std::vector<std::uint16_t>>> tables;   // the PC objects drawn in place of arcade ones
        std::map<std::uint32_t,std::set<std::uint32_t>> drop;   // arcade nodes the PC's take the place of
        if(!pc_path.empty()){   // the PC's section lists and its model file beside them (any case)
            const std::filesystem::path pb(pc_path);std::string want=lower(pb.filename().string());want.replace(want.size()-7,7,"_pmt.sz");
            std::error_code ec;std::string pmt;
            for(const auto& e:std::filesystem::directory_iterator(pb.parent_path(),ec))if(lower(e.path().filename().string())==want){pmt=e.path().string();break;}
            const auto xmt=read_file(dir+"/"+name.substr(0,name.size()-7)+"_xmt.gz");
            auto pcbin=inflate_all(read_file(pc_path));
            if(pcbin.size()>4){
                pcbin.erase(pcbin.begin(),pcbin.begin()+4);
                if(!pmt.empty()&&!xmt.empty())hidden=hidden_objects(arcade_xmt_member(xmt,"mdl.bin"),inflate_all(read_file(pmt)),pcbin);
                // the model entry's "|j=k": arcade object j drawn from the PC's object k, with the PC's lists
                std::string rel=lower(relative);rel.replace(rel.size()-7,7,"_pmt.sz");
                if(const auto* me=model_entry(rel)){
                    const auto mp=plan_of(me->text);const auto pt=pc_section_tables(pcbin);
                    if(!mp.merge&&!pt.empty())for(const auto& [j,k]:mp.pc_objects)if(k<pt.size())tables[j]=pt[k];
                    // "j=k/t+t": retain only the PC object's leaf nodes drawing
                    // those texture slots and remove their arcade counterparts.
                    const auto pcm=mp.pc_only.empty()||pmt.empty()?std::vector<std::uint8_t>{}:inflate_all(read_file(pmt));
                    const auto mdl=mp.pc_only.empty()||xmt.empty()?std::vector<std::uint8_t>{}:arcade_xmt_member(xmt,"mdl.bin");
                    for(const auto& [j,slots]:mp.pc_only){
                        const auto pk=mp.pc_objects.find(j);
                        if(pk==mp.pc_objects.end()||!tables.count(j)||pcm.size()<16||mdl.size()<12)continue;
                        const std::uint32_t k=pk->second;const std::size_t sysz=le32(pcm.data()+8);
                        if(16+sysz>pcm.size())continue;
                        const std::uint8_t* s=pcm.data()+16;const std::size_t rec=0x18u+std::size_t(k)*0x3cu;
                        if(rec+0x3cu>sysz)continue;
                        const auto keep=leaf_nodes_drawing(s,sysz,le32(s+rec+0x1c),le32(s+rec+0x20),le32(s+rec+0x24),le32(s+rec+0x28),le32(s+rec+0x34),
                                                           slots,[](std::uint32_t t){return std::int64_t(t);});
                        for(auto& l:tables[j]){std::vector<std::uint16_t> f;for(const auto x:l)if(keep.count(x))f.push_back(x);l.swap(f);}
                        if(k<le32(mdl.data()+4)){
                            const std::size_t ob=le32(mdl.data()+le32(mdl.data()+8)+std::size_t(k)*4u);if(ob+0x34u>mdl.size())continue;
                            std::array<std::uint32_t,13> info{};for(unsigned q=0;q<13;++q)info[q]=le32(mdl.data()+ob+q*4u);
                            std::map<std::uint32_t,std::uint32_t> slot;   // arcade texture -> its slot (the first one)
                            for(std::size_t q=mp.order.size();q-->0;)if(mp.order[q]>=0)slot[std::uint32_t(mp.order[q])]=std::uint32_t(q);
                            drop[k]=leaf_nodes_drawing(mdl.data(),mdl.size(),ob+info[0],ob+info[2],ob+info[3],ob+info[4],ob+info[7],slots,
                                [&](std::uint32_t t)->std::int64_t{const auto it=slot.find(t);return it==slot.end()?-1:std::int64_t(it->second);});
                        }
                    }
                }
            }
        }
        for(const auto& [j,l]:tables)hidden.erase(j);
        // Palm's authored arcade lists use city group 3. Its unused PC counterpart (object 8)
        // is not an arcade visibility oracle: hiding the whole group removes the hillside city.
        if(name=="cs_cs_palm_bin.sz")hidden.erase(3u);

        const auto data=section_lists_u16(arcade_xmt_member(read_file(dir+"/"+name.substr(0,name.size()-7)+"_bin.gz"),nullptr),hidden,tables,drop);
        if(data.empty())return false;
        out.resize(4);put32(out,0,std::uint32_t(data.size()));out.insert(out.end(),data.begin(),data.end());
        return true;
    }
    return false;
}

// The PC car file `pc` (inflated) with the arcade's lighting as a car lighting table (tweak car_lighting_pc
// off with the PC models): per PC material, the material of the converted arcade file `conv` (arcade_model_file)
// at the same object with the same textures (layers, environment), the one with the same flags first, with the
// PC's layer LOD bias; its colour the PC colour of the same content, else a copy of the arcade's appended to the
// object's colours (the object's colour array moved to the end of the system section, PC colours first). The
// table {system offset, arcade record, PC record} each, then {count, start, 'OR2L'}, at the end of the video
// section, as convert_model's (pc_pmt_loader pmt_car_lighting). False: no material changes.
static bool pc_arcade_lighting(const std::vector<std::uint8_t>& pc,const std::vector<std::uint8_t>& conv,std::vector<std::uint8_t>& out){
    if(pc.size()<16||conv.size()<16)return false;
    const std::uint32_t pobj=le32(pc.data()),psz=le32(pc.data()+8),pvz=le32(pc.data()+12);
    const std::uint32_t cobj=le32(conv.data()),csz=le32(conv.data()+8);
    if(16ull+psz+pvz>pc.size()||16ull+csz>conv.size())return false;
    std::vector<std::uint8_t> sys(pc.begin()+16,pc.begin()+16+psz),vid(pc.begin()+16+psz,pc.begin()+16+psz+pvz);
    const std::uint8_t* cs=conv.data()+16;
    std::vector<LightingEntry> lights;
    for(std::uint32_t i=0;i<pobj&&i<cobj;++i){
        const std::size_t po=0x18u+std::size_t(i)*0x3cu,co=0x18u+std::size_t(i)*0x3cu;
        if(po+0x3cu>psz||co+0x3cu>csz)break;
        const std::uint32_t pinfo=le32(sys.data()+po+0x18),pmats=le32(sys.data()+po+0x34),pcols=le32(sys.data()+po+0x38);
        const std::uint32_t cinfo=le32(cs+co+0x18),cmats=le32(cs+co+0x34),ccols=le32(cs+co+0x38);
        if(std::size_t(pinfo)+0x34u>psz||std::size_t(cinfo)+0x34u>csz)continue;
        const std::uint32_t pm=le32(sys.data()+pinfo+0x2c),pn=le32(sys.data()+pinfo+0x30),cm=le32(cs+cinfo+0x2c),cn=le32(cs+cinfo+0x30);
        if(std::size_t(pmats)+std::size_t(pm)*0x58u>psz||std::size_t(pcols)+std::size_t(pn)*0x48u>psz||
           std::size_t(cmats)+std::size_t(cm)*0x58u>csz||std::size_t(ccols)+std::size_t(cn)*0x48u>csz)continue;
        std::vector<std::array<std::uint8_t,0x48>> added;   // arcade colours the PC object has not
        std::vector<LightingEntry> object;
        for(std::uint32_t q=0;q<pm;++q){
            const std::size_t at=std::size_t(pmats)+std::size_t(q)*0x58u;
            std::int64_t best=-1;
            for(std::uint32_t k=0;k<cm;++k){
                const std::uint8_t* m=cs+cmats+std::size_t(k)*0x58u;
                bool same=true;for(const std::size_t f:{0x18u,0x2cu,0x40u,0x54u})if(le32(m+f)!=le32(sys.data()+at+f))same=false;
                if(!same)continue;
                if(best<0)best=k;
                if(le32(m+4)==le32(sys.data()+at+4)){best=k;break;}
            }
            if(best<0)continue;
            LightingEntry e{std::uint32_t(at),{},{}};
            std::memcpy(e.arcade.data(),cs+cmats+std::size_t(best)*0x58u,0x58);
            std::memcpy(e.pc.data(),sys.data()+at,0x58);
            for(unsigned l=0;l<3;++l)std::memcpy(e.arcade.data()+8+l*0x14u+8,e.pc.data()+8+l*0x14u+8,4);
            const std::uint32_t aci=le32(e.arcade.data());
            std::uint32_t ci=le32(e.pc.data());
            if(aci<cn){
                std::array<std::uint8_t,0x48> c{};std::memcpy(c.data(),cs+ccols+std::size_t(aci)*0x48u,0x48);
                std::int64_t found=-1;
                for(std::uint32_t k=0;k<pn&&found<0;++k)if(std::memcmp(sys.data()+pcols+std::size_t(k)*0x48u,c.data(),0x48)==0)found=k;
                for(std::size_t k=0;k<added.size()&&found<0;++k)if(added[k]==c)found=std::int64_t(pn+k);
                if(found<0){found=std::int64_t(pn+added.size());added.push_back(c);}
                ci=std::uint32_t(found);
            }
            std::memcpy(e.arcade.data(),&ci,4);
            if(e.arcade!=e.pc)object.push_back(e);
        }
        if(object.empty())continue;
        if(!added.empty()){   // the object's colours moved to the end, the arcade ones after the PC's
            while(sys.size()%16)sys.push_back(0);
            const std::size_t now=sys.size();
            const std::vector<std::uint8_t> colours(sys.begin()+pcols,sys.begin()+pcols+std::size_t(pn)*0x48u);   // a copy: insert may move sys
            sys.insert(sys.end(),colours.begin(),colours.end());
            for(const auto& c:added)sys.insert(sys.end(),c.begin(),c.end());
            put32(sys,po+0x38,std::uint32_t(now));put32(sys,pinfo+0x30,pn+std::uint32_t(added.size()));
        }
        lights.insert(lights.end(),object.begin(),object.end());
    }
    if(lights.empty())return false;
    while(sys.size()%16)sys.push_back(0);
    while(vid.size()%4)vid.push_back(0);
    const std::uint32_t start=std::uint32_t(vid.size());
    for(const auto& e:lights){const std::size_t o=vid.size();vid.resize(o+4);put32(vid,o,e.at);
        vid.insert(vid.end(),e.arcade.begin(),e.arcade.end());vid.insert(vid.end(),e.pc.begin(),e.pc.end());}
    const std::size_t o=vid.size();vid.resize(o+12);put32(vid,o,std::uint32_t(lights.size()));put32(vid,o+4,start);std::memcpy(vid.data()+o+8,"OR2L",4);
    out.assign(pc.begin(),pc.begin()+16);put32(out,8,std::uint32_t(sys.size()));put32(out,12,std::uint32_t(vid.size()));
    out.insert(out.end(),sys.begin(),sys.end());out.insert(out.end(),vid.begin(),vid.end());
    return true;
}
bool arcade_pc_lighting_file(const std::string& dir,const std::string& relative,const std::string& pc_path,std::vector<std::uint8_t>& out){
    const auto folder=lower(relative);
    if(!(folder.compare(0,5,"cars/")==0||folder.compare(0,5,"cars\\")==0)||folder.size()<7||folder.compare(folder.size()-7,7,"_pmt.sz")!=0)return false;
    std::vector<std::uint8_t> conv;
    if(!arcade_model_file(dir,relative,pc_path,conv))return false;
    return pc_arcade_lighting(inflate_all(read_file(pc_path)),conv,out);
}

// The arcade's car lighting built into the game (car_lighting_table.inc, tools/arcade/car_lighting_table.py):
// per PC car file, its size and CRC-32 and the table that rebuilds pc_arcade_lighting's file from it.
namespace {
struct CarLightingFile {const char* name;std::uint32_t size,crc;const std::uint8_t* data;std::size_t bytes;};
#include "enhancements/car_lighting_table.inc"
const CarLightingFile* car_lighting_entry(const std::string& relative){
    auto name=lower(relative);for(auto& c:name)if(c=='\\')c='/';
    for(const auto& f:CarLightingFiles)if(name==f.name)return &f;
    return nullptr;
}
// car_lighting_table.py apply: u32 objects, then per object u32 index, u32 added colours, the colours
// (0x48 each), u32 materials, per material u32 system offset and the 0x58-byte arcade record.
bool car_lighting_apply(const std::vector<std::uint8_t>& pc,const std::uint8_t* t,std::size_t tn,std::vector<std::uint8_t>& out){
    if(pc.size()<16||tn<4)return false;
    const std::uint32_t psz=le32(pc.data()+8),pvz=le32(pc.data()+12);
    if(16ull+psz+pvz>pc.size())return false;
    std::vector<std::uint8_t> sys(pc.begin()+16,pc.begin()+16+psz),vid(pc.begin()+16+psz,pc.begin()+16+psz+pvz);
    struct Light {std::uint32_t at;const std::uint8_t* arcade;std::array<std::uint8_t,0x58> pc;};
    std::vector<Light> lights;
    std::size_t o=4;
    const auto have=[&](std::size_t n){return o+n<=tn;};
    for(std::uint32_t k=0,objects=le32(t);k<objects;++k){
        if(!have(8))return false;
        const std::uint32_t i=le32(t+o),na=le32(t+o+4);o+=8;
        if(!have(std::size_t(na)*0x48u+4u))return false;
        const std::uint8_t* added=t+o;o+=std::size_t(na)*0x48u;
        const std::uint32_t nm=le32(t+o);o+=4;
        const std::size_t po=0x18u+std::size_t(i)*0x3cu;
        if(po+0x3cu>sys.size())return false;
        const std::uint32_t pinfo=le32(sys.data()+po+0x18),pcols=le32(sys.data()+po+0x38);
        if(std::size_t(pinfo)+0x34u>sys.size())return false;
        const std::uint32_t pn=le32(sys.data()+pinfo+0x30);
        for(std::uint32_t m=0;m<nm;++m){
            if(!have(0x5cu))return false;
            Light l{le32(t+o),t+o+4,{}};
            if(std::size_t(l.at)+0x58u>sys.size())return false;
            std::memcpy(l.pc.data(),sys.data()+l.at,0x58);
            lights.push_back(l);o+=0x5cu;
        }
        if(na){   // the object's colours moved to the end, the arcade ones after the PC's
            if(std::size_t(pcols)+std::size_t(pn)*0x48u>sys.size())return false;
            while(sys.size()%16)sys.push_back(0);
            const std::size_t now=sys.size();
            const std::vector<std::uint8_t> colours(sys.begin()+pcols,sys.begin()+pcols+std::size_t(pn)*0x48u);
            sys.insert(sys.end(),colours.begin(),colours.end());
            sys.insert(sys.end(),added,added+std::size_t(na)*0x48u);
            put32(sys,po+0x38,std::uint32_t(now));put32(sys,pinfo+0x30,pn+na);
        }
    }
    if(o!=tn||lights.empty())return false;
    while(sys.size()%16)sys.push_back(0);
    while(vid.size()%4)vid.push_back(0);
    const std::uint32_t start=std::uint32_t(vid.size());
    for(const auto& l:lights){const std::size_t at=vid.size();vid.resize(at+4);put32(vid,at,l.at);
        vid.insert(vid.end(),l.arcade,l.arcade+0x58);vid.insert(vid.end(),l.pc.begin(),l.pc.end());}
    const std::size_t end=vid.size();vid.resize(end+12);put32(vid,end,std::uint32_t(lights.size()));put32(vid,end+4,start);std::memcpy(vid.data()+end+8,"OR2L",4);
    out.assign(pc.begin(),pc.begin()+16);put32(out,8,std::uint32_t(sys.size()));put32(out,12,std::uint32_t(vid.size()));
    out.insert(out.end(),sys.begin(),sys.end());out.insert(out.end(),vid.begin(),vid.end());
    return true;
}
}
bool car_lighting_builtin_file(const std::string& relative,const std::string& pc_path,std::vector<std::uint8_t>& out){
    const auto* f=car_lighting_entry(relative);
    if(!f)return false;
    const auto pc=inflate_all(read_file(pc_path));
    if(pc.size()!=f->size||system::crc32_ieee(pc.data(),pc.size())!=f->crc){
        static std::once_flag logged;
        std::call_once(logged,[&]{std::fprintf(stderr,"[car lighting] %s differs from the PC game the table was made from: its own lighting\n",relative.c_str());});
        return false;
    }
    return car_lighting_apply(pc,f->data,f->bytes,out);
}
bool car_lighting_builtin(){return std::size(CarLightingFiles)>0;}
std::string arcade_find_data(const std::string& arcade){
    std::error_code ec;
    // arcade/data first (the arcade's own data folder, or2g/disk0/Jennifer/data, copied in whole),
    // then the files directly in arcade/, then deeper copies of the arcade's tree.
    for(const char* sub:{"/data","","/Jennifer/data","/disk0/Jennifer/data","/or2g/disk0/Jennifer/data"})
        if(std::filesystem::is_regular_file(arcade+sub+"/cs_cs_palm_xmt.gz",ec))return arcade+sub;
    return {};
}
#if OR2_ENHANCEMENTS
namespace {std::string g_extra_arcade,g_first_arcade;}
void arcade_set_extra_folder(const std::string& arcade){g_extra_arcade=arcade;}
const std::string& arcade_extra_folder(){return g_extra_arcade;}
void arcade_set_first_folder(const std::string& arcade){g_first_arcade=arcade;}
const std::string& arcade_first_folder(){return g_first_arcade;}
const std::string& arcade_data_dir(){
    static std::string dir;static std::once_flag once;
    // Not settled before tweaks_load gives the options path: an earlier read (the retail read-ahead's
    // file key) latched "./arcade" of the launcher's working folder, so the Windows game started from
    // another folder never found the arcade data next to its options (MODELS arcade drew the PC models).
    static const std::string unsettled;
    if(tweaks_options_path().empty()&&g_first_arcade.empty())return unsettled;
    std::call_once(once,[]{
        const auto& options=tweaks_options_path();const auto slash=options.find_last_of("/\\");
        const std::string base=slash==std::string::npos?std::string("."):options.substr(0,slash);
        if(!g_first_arcade.empty())dir=arcade_find_data(g_first_arcade);
        if(dir.empty())dir=arcade_find_data(base+"/arcade");
        if(dir.empty()&&!g_extra_arcade.empty())dir=arcade_find_data(g_extra_arcade);
    });
    return dir;
}
namespace {std::atomic<unsigned> g_models_generation{0};}
unsigned arcade_models_generation(){return g_models_generation.load();}
void arcade_models_changed(){g_models_generation.fetch_add(1);}
int arcade_model_kind(const std::string& relative){
    const auto* entry=model_entry(relative);if(!entry)return 0;
    if(entry->text[0]=='m'&&entry->text[1]==':')return 1;
    auto name=lower(relative);if(const auto s=name.find_last_of("/\\");s!=std::string::npos)name.erase(0,s+1);
    return name.compare(0,3,"cs_")==0?3:2;
}
bool arcade_models_read(const std::string& relative,const std::string& pc_path,std::vector<std::uint8_t>& inflated){
    const platform::RaceSyncLoad guard("arcade_model",relative);   // system/race_load_guard.hpp (game thread only)
    const bool data=!arcade_data_dir().empty();
    // The PC models with CAR LIGHTING arcade: a PC car file with the arcade lighting table (r4dius 2026-11-01),
    // from the table built into the game (r4dius 2026-11-02: no arcade data needed, no conversion), else
    // converted from the player's arcade data.
    if(!data||!tweak_on(Tweak::ArcadeModels)){
        if(repair_pc_course_model(relative,pc_path,inflated))return true;
#ifdef OR2_VITA
        if(tweak_on(Tweak::CarLightingPc))return false;   // the Vita: no conversion for the PC lighting (a change applies at the next load)
#endif
        if(car_lighting_builtin_file(relative,pc_path,inflated)){
            if(data)arcade_prefetch_textures(relative,inflated,false);
            return true;
        }
        inflated.clear();
        if(!data)return false;
        if(!arcade_pc_lighting_file(arcade_data_dir(),relative,pc_path,inflated)){inflated.clear();return false;}
        arcade_prefetch_textures(relative,inflated,false);   // as the PC file read would (retail_asset_store)
        return true;
    }
    // Port diagnostic: OR2_ARCADE_MODELS_ONLY=part,part: only the files whose name holds one of them.
    if(static const char* only=std::getenv("OR2_ARCADE_MODELS_ONLY");only){
        const auto name=lower(relative);bool hit=false;
        for(std::string list=only;!list.empty();){
            const auto c=list.find(',');const auto part=lower(list.substr(0,c));
            if(!part.empty()&&name.find(part)!=std::string::npos)hit=true;
            list=c==std::string::npos?std::string():list.substr(c+1);
        }
        if(!hit)return repair_pc_course_model(relative,pc_path,inflated);
    }
    const auto t0_=std::chrono::steady_clock::now();
    if(!arcade_model_file(arcade_data_dir(),relative,pc_path,inflated)){
        inflated.clear();
        return repair_pc_course_model(relative,pc_path,inflated);
    }
    if(static const bool timing=std::getenv("OR2_ARCADE_TIMING")!=nullptr;timing)
        std::fprintf(stderr,"[arcade_timing] model %s %.2f ms thread %zx\n",relative.c_str(),std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0_).count(),
            std::hash<std::thread::id>{}(std::this_thread::get_id())&0xffffu);
    return true;
}
#endif
}
