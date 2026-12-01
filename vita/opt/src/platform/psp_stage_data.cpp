#include "platform/psp_stage_data.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <map>
#include <stdexcept>
#include <tuple>

namespace outrun::platform::psp {
namespace {
constexpr std::size_t Limit=64u*1024u*1024u;
std::uint32_t word(const std::uint8_t* p){return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);}
struct View {
    const std::vector<std::uint8_t>& b;
    void check(std::uint64_t at,std::uint64_t n)const{if(at>b.size()||n>b.size()-at)throw std::runtime_error("PSP asset offset outside file: "+std::to_string(at)+" + "+std::to_string(n)+" / "+std::to_string(b.size()));}
    std::uint32_t u(std::uint64_t at)const{check(at,4);return word(b.data()+std::size_t(at));}
    float f(std::uint64_t at)const{auto w=u(at);float f;std::memcpy(&f,&w,4);if(!std::isfinite(f))throw std::runtime_error("PSP asset nonfinite coordinate");return f;}
    std::uint32_t p(std::uint64_t at)const{return u(16+at);}
};
void error_to(std::string& e,const std::exception& x){e=x.what();}
std::uint32_t rgba(unsigned format,std::uint32_t v){
    auto expand=[](unsigned x,unsigned max){return (x*255u)/max;};
    if(format==3)return v;
    if(format==0)return expand(v&31,31)|(expand((v>>5)&63,63)<<8)|(expand((v>>11)&31,31)<<16)|0xff000000u;
    if(format==1)return expand(v&31,31)|(expand((v>>5)&31,31)<<8)|(expand((v>>10)&31,31)<<16)|((v&0x8000)?0xff000000u:0u);
    return (v&15)*17|(((v>>4)&15)*17<<8)|(((v>>8)&15)*17<<16)|(((v>>12)&15)*17<<24);
}
float ge_float(std::uint32_t x){x<<=8;float f;std::memcpy(&f,&x,4);return f;}
std::array<float,4> colour(std::uint32_t v,float alpha=0){return {float(v&255)/127.f,float((v>>8)&255)/127.f,float((v>>16)&255)/127.f,alpha};}
}
Archive::~Archive(){if(file_)std::fclose(file_);}
std::uint32_t Archive::hash_path(const std::string& relative){
    std::string s="\\";for(unsigned char c:relative){if(c=='/'||c=='\\'){if(s.back()!='\\')s+='\\';}else s+=char(c>='a'&&c<='z'?c-32:c);}
    std::uint32_t h=0;for(auto it=s.rbegin();it!=s.rend();++it)h=h*131u+std::uint8_t(*it);return h;
}
bool Archive::open(const std::string& path,std::string& error){
    std::lock_guard<std::mutex> lock(mutex_);error.clear();
    if(file_){std::fclose(file_);file_=nullptr;}entries_.clear();
    auto* f=std::fopen(path.c_str(),"rb");if(!f){error="cannot open PSP archive: "+path;return false;}
    try{
        if(std::fseek(f,0,SEEK_END))throw std::runtime_error("cannot size PSP archive");
        const long length=std::ftell(f);if(length<16)throw std::runtime_error("PSP archive truncated");std::rewind(f);
        std::uint8_t h[16];if(std::fread(h,1,16,f)!=16)throw std::runtime_error("PSP archive header read failed");
        const auto n=word(h);if(!n||n>65536||word(h+4)!=n||word(h+8)!=n||word(h+12)!=n||16ull+n*16ull>std::uint64_t(length))throw std::runtime_error("PSP archive invalid table");
        std::vector<Entry> entries;entries.reserve(n);
        for(unsigned i=0;i<n;++i){
            std::uint8_t e[16];if(std::fread(e,1,16,f)!=16)throw std::runtime_error("PSP archive table read failed");
            Entry x{word(e),word(e+4),word(e+8)};
            if(word(e+12)!=x.size||x.size>Limit||x.offset<16+n*16u||std::uint64_t(x.offset)+x.size>std::uint64_t(length)||(!entries.empty()&&entries.back().hash>=x.hash))throw std::runtime_error("PSP archive entry outside bounds or unordered");
            entries.push_back(x);
        }
        entries_=std::move(entries);file_=f;return true;
    }catch(const std::exception& e){std::fclose(f);error_to(error,e);return false;}
}
bool Archive::contains(const std::string& path)const{
    const auto h=hash_path(path);const auto it=std::lower_bound(entries_.begin(),entries_.end(),h,[](const Entry& e,std::uint32_t v){return e.hash<v;});return it!=entries_.end()&&it->hash==h;
}
bool Archive::read(const std::string& path,std::vector<std::uint8_t>& out,std::string& error){
    std::lock_guard<std::mutex> lock(mutex_);error.clear();out.clear();const auto h=hash_path(path);
    auto it=std::lower_bound(entries_.begin(),entries_.end(),h,[](const Entry& e,std::uint32_t v){return e.hash<v;});
    if(!file_||it==entries_.end()||it->hash!=h){error="PSP archive entry missing: "+path;return false;}
    out.resize(it->size);
    if(std::fseek(file_,long(it->offset),SEEK_SET)||std::fread(out.data(),1,out.size(),file_)!=out.size()){out.clear();error="PSP archive entry read failed";return false;}return true;
}
Layout vertex_layout(std::uint32_t t){
    if(t&0x800000u)throw std::runtime_error("PSP through vertices unsupported in stage model");
    if(t&0x1e00u)throw std::runtime_error("PSP indexed or weighted stage vertices unsupported: "+std::to_string(t));
    Layout l;l.type=t;l.uv_type=t&3;l.colour_type=(t>>2)&7;l.normal_type=(t>>5)&3;l.position_type=(t>>7)&3;
    unsigned off=0,alignment=1;
    auto take=[&](std::uint16_t& dest,unsigned count,unsigned size){if(!size)return;alignment=std::max(alignment,size);off=(off+size-1)&~(size-1);dest=std::uint16_t(off);off+=count*size;};
    auto size=[](unsigned type){return type==1?1u:type==2?2u:type==3?4u:0u;};
    take(l.uv,2,size(l.uv_type));
    if(l.colour_type&&l.colour_type<4)throw std::runtime_error("PSP invalid vertex colour format");
    take(l.colour,1,l.colour_type==7?4u:l.colour_type?2u:0u);
    take(l.normal,3,size(l.normal_type));take(l.position,3,size(l.position_type));
    if(!l.position_type)throw std::runtime_error("PSP vertex without position");
    l.morph_count=std::uint8_t(((t>>18)&7)+1);
    l.stride=std::uint16_t(((off+alignment-1)&~(alignment-1))*l.morph_count);return l;
}
bool is_pmt(const std::vector<std::uint8_t>& b){
    if(b.size()<16)return false;
    const auto n=word(b.data());
    return (n&0x80000000u)&&(n&0x7fffffffu)>0&&(n&0x7fffffffu)<=256&&word(b.data()+8)>=56u*(n&0x7fffffffu)&&std::uint64_t(word(b.data()+8))+word(b.data()+12)+16u==b.size();
}
std::shared_ptr<Model> parse_pmt(const std::vector<std::uint8_t>& bytes,std::string& error){
    error.clear();try{
        if(!is_pmt(bytes))throw std::runtime_error("not an original PSP PMT");
        View v{bytes};const unsigned count=v.u(0)&0x7fffffff;v.check(16,count*56u);
        auto m=std::make_shared<Model>();m->source_bytes=bytes.size();m->objects.resize(count);
        const auto texbase=16u+v.u(8);
        std::map<std::vector<std::uint32_t>,std::uint32_t> texture_keys;
        std::map<std::tuple<unsigned,unsigned,unsigned>,unsigned> geometry;
        auto texture=[&](const std::array<std::uint32_t,256>& s)->int{
            const unsigned levels=std::min(8u,((s[0xc2]>>16)&7)+1u);
            std::vector<std::uint32_t> key;for(unsigned c:{0xc2,0xc3,0xb0,0xb1,0xc4,0xc5})key.push_back(s[c]);for(unsigned l=0;l<levels;++l){key.push_back(s[0xa0+l]);key.push_back(s[0xa8+l]);key.push_back(s[0xb8+l]);}
            if(auto it=texture_keys.find(key);it!=texture_keys.end())return int(it->second);
            const unsigned fmt=s[0xc3]&15;if(fmt!=4&&fmt!=5)throw std::runtime_error("PSP stage texture is not P4/P8");
            Texture t;t.bits=fmt==4?4u:8u;t.width=1u<<(s[0xb8]&15);t.height=1u<<((s[0xb8]>>8)&15);
            if(t.width>4096||t.height>4096)throw std::runtime_error("PSP texture dimensions too large");
            const unsigned cl=s[0xc5],pf=cl&3,es=pf==3?4u:2u,shift=(cl>>2)&31,mask=(cl>>8)&255,start=(cl>>16)&31;
            const unsigned pal=texbase+(((s[0xb1]>>16)&15)<<24|s[0xb0]);
            const unsigned np=std::min(256u,s[0xc4]*(pf==3?8u:16u));v.check(pal,np*es);
            t.palette.resize(1u<<t.bits);
            for(unsigned i=0;i<t.palette.size();++i){const unsigned pi=((i>>shift)&mask)|(start<<4);if(pi>=np)throw std::runtime_error("PSP CLUT index outside palette");
                const unsigned at=pal+pi*es;const auto c=es==4?v.u(at):unsigned(bytes[at])|(unsigned(bytes[at+1])<<8);t.palette[i]=rgba(pf,c);}
            for(unsigned l=0;l<levels;++l){
                const unsigned w=1u<<(s[0xb8+l]&15),h=1u<<((s[0xb8+l]>>8)&15),pitch=(s[0xa8+l]&0xffff)*t.bits/8;
                const unsigned row=(w*t.bits+7)/8,addr=texbase+(((s[0xa8+l]>>16)&15)<<24|s[0xa0+l]);
                const bool swizzled=(s[0xc2]&1)!=0;
                if(w>4096||h>4096||pitch<row||!pitch||(swizzled&&pitch%16))throw std::runtime_error("PSP texture mip layout invalid");
                // Tiny final mips need not retain the unused rows of the last swizzle tile.
                const std::size_t last=swizzled?((std::size_t((h-1)/8)*(pitch/16)+(row-1)/16)*128+((h-1)%8)*16+(row-1)%16):std::size_t(h-1)*pitch+row-1;
                v.check(addr,last+1);TextureLevel level{w,h,std::vector<std::uint8_t>(std::size_t(row)*h)};
                for(unsigned y=0;y<h;++y)for(unsigned x=0;x<row;++x){
                    const std::size_t pos=swizzled?((std::size_t(y/8)*(pitch/16)+x/16)*128+(y%8)*16+x%16):std::size_t(y)*pitch+x;
                    level.indices[std::size_t(y)*row+x]=bytes[addr+pos];}
                m->texture_bytes+=level.indices.size();t.levels.push_back(std::move(level));
            }
            m->texture_bytes+=t.palette.size()*4;const auto index=unsigned(m->textures.size());m->textures.push_back(std::move(t));texture_keys.emplace(std::move(key),index);return int(index);
        };
        for(unsigned oi=0;oi<count;++oi){
            auto& o=m->objects[oi];std::array<std::uint32_t,14> h;for(unsigned j=0;j<14;++j)h[j]=v.p(oi*56+j*4);
            if(h[0]>100000||h[2]>100000||h[10]>65536||h[12]>65536)throw std::runtime_error("PSP model counts exceed limits");
            if(h[0])v.check(16ull+h[1],h[0]*56ull);
            if(h[2])v.check(16ull+h[3],h[2]*16ull);
            if(h[12])v.check(16ull+h[13],h[12]*64ull);
            o.nodes.resize(h[0]);o.meshes.resize(h[2]);o.matrices.resize(h[12]);
            for(unsigned i=0;i<h[12];++i)for(unsigned k=0;k<16;++k)o.matrices[i][k]=v.f(16ull+h[13]+i*64+k*4);
            for(unsigned i=0;i<h[0];++i){auto& n=o.nodes[i];const unsigned at=16+h[1]+i*56;n.flags=v.u(at);for(unsigned k=0;k<3;++k)n.centre[k]=v.f(at+4+k*4);n.radius=v.f(at+16);n.lod_bias=std::int32_t(v.u(at+20));n.animation=v.u(at+24);n.matrix=std::int32_t(v.u(at+28));n.child=std::int32_t(v.u(at+32));n.sibling=std::int32_t(v.u(at+36));
                if(n.radius<0||n.matrix< -1||n.matrix>=int(h[12])||n.child< -1||n.child>=int(h[0])||n.sibling< -1||n.sibling>=int(h[0]))throw std::runtime_error("PSP node index outside object");
                for(unsigned k=0;k<4;++k){n.mesh[k]=std::int32_t(v.u(at+40+k*4));if(n.mesh[k]< -1||n.mesh[k]>=int(h[2]))throw std::runtime_error("PSP node mesh outside object");}if(n.flags&32)++m->animated_nodes;
            }
            struct State {std::array<std::uint32_t,256> s{};unsigned vaddr{},vtype{};Material material;};
            for(unsigned mi=0;mi<h[2];++mi)for(unsigned pass=0;pass<2;++pass){
                if(!v.p(h[3]+mi*16+pass*4))continue;
                State state;state.s[0xc5]=0xff00;state.material.texture_function=0;state.material.depth_test=7;
                // The PSP engine enables ordinary alpha blending around list 1. Lists may
                // override ABE/ALPHA locally (the road's lighting passes do), or inherit it.
                state.material.blended=pass!=0;state.material.blend=0x32;
                std::vector<unsigned> active;
                auto walk=[&](auto&& self,unsigned pc,unsigned depth)->void{
                    if(depth>16||std::find(active.begin(),active.end(),pc)!=active.end())throw std::runtime_error("PSP cyclic/nested GE list");
                    active.push_back(pc);unsigned matrix_index=0;
                    for(unsigned k=0;k<8192;++k,pc+=4){const auto w=v.p(pc);const unsigned c=w>>24,a=w&0xffffff;
                        if(c==11){active.pop_back();return;}
                        if(c==10){
                            // 0/1/2 are runtime-patched external lists, not offsets into the PMT
                            // object table. In particular CALL(0) must never walk file metadata.
                            if(a<=2){m->external_calls|=1u<<a;if(a==2)state.material.runtime_projection=true;}
                            else if(a%4==0&&16ull+a+4<=bytes.size())self(self,a,depth+1);
                            else throw std::runtime_error("PSP external GE call "+std::to_string(a)+" at "+std::to_string(pc));
                            continue;
                        }
                        state.s[c]=a;auto& mat=state.material;
                        if(c==1)state.vaddr=a;
                        else if(c==0x12)state.vtype=a;
                        else if(c==7){if(a!=8)throw std::runtime_error("PSP bounding box is not eight vertices");++m->bbox_commands;}
                        else if(c==0x48)mat.uv[0]=ge_float(a);else if(c==0x49)mat.uv[1]=ge_float(a);else if(c==0x4a)mat.uv[2]=ge_float(a);else if(c==0x4b)mat.uv[3]=ge_float(a);
                        else if(c==0x40)matrix_index=a;
                        else if(c==0x41){if(matrix_index<12){const unsigned row=matrix_index/3,col=matrix_index%3;mat.texture_matrix[row*4+col]=ge_float(a);}++matrix_index;}
                        else if(c==0x51)mat.reverse_normals=a!=0;
                        else if(c==0x54)mat.emissive=colour(a);else if(c==0x55)mat.ambient=colour(a);else if(c==0x56)mat.diffuse=colour(a,mat.diffuse[3]);else if(c==0x58)mat.diffuse[3]=float(a&255)/255.f;
                        else if(c==0x1e)mat.textured=a!=0;else if(c==0x21)mat.blended=a!=0;else if(c==0x22)mat.alpha_enabled=a!=0;else if(c==0x23)mat.depth_enabled=a!=0;else if(c==0x1d)mat.cull_enabled=a!=0;else if(c==0x9b)mat.front_face=a&1;
                        else if(c==0xc0)mat.texture_mapping=a;else if(c==0xc6)mat.texture_filter=a;else if(c==0xc7)mat.texture_wrap=a;else if(c==0xc9)mat.texture_function=a;else if(c==0xca)mat.environment_colour=a;
                        else if(c==0xdb)mat.alpha_test=a;else if(c==0xde)mat.depth_test=a;else if(c==0xdf)mat.blend=a;else if(c==0xe0)mat.blend_src_fix=a;else if(c==0xe1)mat.blend_dst_fix=a;else if(c==0xe7)mat.depth_mask=a!=0;else if(c==0xe8)mat.colour_mask=a;else if(c==0xe9)mat.alpha_mask=a;
                        else if(c==4){
                            Draw dr;dr.primitive=(a>>16)&7;dr.vertices=a&65535;if(!dr.vertices)continue;
                            if(dr.primitive!=3&&dr.primitive!=4&&dr.primitive!=5)throw std::runtime_error("PSP stage primitive is not triangles/strip/fan");
                            dr.layout=vertex_layout(state.vtype);if(dr.layout.morph_count>1)++m->morph_draws;
                            const std::size_t size=std::size_t(dr.vertices)*dr.layout.stride;v.check(16ull+state.vaddr,size);
                            const auto key=std::make_tuple(state.vaddr,state.vtype,dr.vertices);
                            if(auto it=geometry.find(key);it!=geometry.end())dr.vertex_offset=it->second;
                            else{while(m->vertices.size()%16)m->vertices.push_back(0);dr.vertex_offset=unsigned(m->vertices.size());m->vertices.insert(m->vertices.end(),bytes.begin()+16+state.vaddr,bytes.begin()+16+state.vaddr+std::ptrdiff_t(size));geometry[key]=dr.vertex_offset;}
                            mat.texture=mat.textured?texture(state.s):-1;
                            dr.material=unsigned(m->materials.size());m->materials.push_back(mat);if(mat.runtime_projection)++m->runtime_projections;
                            const unsigned id=unsigned(m->draws.size());m->draws.push_back(dr);o.meshes[mi].draws[pass].push_back(id);
                        }
                    }
                    throw std::runtime_error("PSP GE list without RET");
                };
                walk(walk,v.p(h[3]+mi*16+8+pass*4)&~1u,0);
            }
        }
        m->packed_vertex_bytes=m->vertices.size();return m;
    }catch(const std::exception& e){error_to(error,e);return {};}
}
bool section_owner_image(const std::vector<std::uint8_t>& raw,std::vector<std::uint8_t>& out,std::string& error){
    error.clear();out.clear();try{
        View v{raw};v.check(0,32);if(raw.size()>Limit)throw std::runtime_error("PSP section file too large");
        const auto first=v.u(8);if(first<12||first%4||first>raw.size())throw std::runtime_error("PSP section header size");
        const auto tables=first/4-2;if(tables>1024)throw std::runtime_error("PSP section table count exceeds limit");
        for(unsigned k=0;k<tables;++k){const auto table=v.u(8+k*4);if(!table)continue;const auto bytes=v.u(table);if(bytes%4||!bytes)throw std::runtime_error("PSP section table alignment");v.check(table,bytes);
            for(unsigned j=0;j<bytes/4;++j){const auto rel=v.u(table+j*4);if(rel<bytes||(rel&1))throw std::runtime_error("PSP section list offset invalid");std::size_t at=std::size_t(table)+rel;
                for(unsigned n=0;;++n,at+=2){v.check(at,2);if((unsigned(raw[at])|(unsigned(raw[at+1])<<8))==65535)break;if(n>65535)throw std::runtime_error("PSP section list unterminated");}}
        }
        const auto size=std::uint32_t(raw.size());out.resize(raw.size()+4);for(unsigned k=0;k<4;++k)out[k]=std::uint8_t(size>>(8*k));std::copy(raw.begin(),raw.end(),out.begin()+4);return true;
    }catch(const std::exception& e){error_to(error,e);return false;}
}
Matrix multiply(const Matrix& a,const Matrix& b){Matrix r{};for(unsigned i=0;i<4;++i)for(unsigned j=0;j<4;++j)for(unsigned k=0;k<4;++k)r[i*4+j]+=a[i*4+k]*b[k*4+j];return r;}
}
