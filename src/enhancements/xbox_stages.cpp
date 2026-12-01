#include "enhancements/xbox_stages.hpp"
#if OR2_ENHANCEMENTS
#include "enhancements/arcade_models.hpp"
#include "enhancements/tweaks.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <mutex>
#include <zlib.h>

namespace outrun::enhancements {
namespace {
using Bytes=std::vector<std::uint8_t>;
std::uint32_t le32(const std::uint8_t* p){return std::uint32_t(p[0])|std::uint32_t(p[1])<<8|std::uint32_t(p[2])<<16|std::uint32_t(p[3])<<24;}
std::uint32_t u32(const Bytes& b,std::size_t o){return o+4<=b.size()?le32(b.data()+o):0u;}
void put32(Bytes& b,std::size_t at,std::uint32_t v){std::memcpy(b.data()+at,&v,4);}
void append32(Bytes& b,std::uint32_t v){const auto at=b.size();b.resize(at+4);put32(b,at,v);}
void pad(Bytes& b,std::size_t a){while(b.size()%a)b.push_back(0);}
std::string lower(std::string s){for(auto& c:s)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return s;}

constexpr const char* SectionCodes[XboxSectionCount]{"6A","6B","6C","6D","7A","7B","7C"};
// CscData.bin entry of each section (the disc's order: 1A..5E, 5F..5J, 6A..7C, then the reverse ones).
constexpr std::uint32_t DescriptorEntry[XboxSectionCount]{20,21,22,23,24,25,26};

// Inflate a disc file: "or2 <size> " + gzip, or zlib; empty when damaged.
Bytes inflate_disc(const Bytes& in){
    if(in.empty())return {};
    std::size_t start=0;int bits=MAX_WBITS;
    if(in.size()>4&&std::memcmp(in.data(),"or2 ",4)==0){
        const auto* sp=static_cast<const std::uint8_t*>(std::memchr(in.data()+4,' ',in.size()-4));
        if(!sp)return {};
        start=std::size_t(sp-in.data())+1;bits=16+MAX_WBITS;
    }else if(in[0]!=0x78)return in;   // stored as it is (CscData.bin, *.tgt)
    z_stream z{};if(inflateInit2(&z,bits)!=Z_OK)return {};
    z.next_in=const_cast<Bytef*>(in.data()+start);z.avail_in=uInt(in.size()-start);
    Bytes out,chunk(1u<<20);int rc=Z_OK;
    while(rc==Z_OK){z.next_out=chunk.data();z.avail_out=uInt(chunk.size());rc=inflate(&z,Z_NO_FLUSH);
        if(out.size()+chunk.size()-z.avail_out>(256u<<20)){rc=Z_MEM_ERROR;break;}
        out.insert(out.end(),chunk.begin(),chunk.end()-std::ptrdiff_t(z.avail_out));}
    inflateEnd(&z);
    if(rc!=Z_STREAM_END)out.clear();
    return out;
}

// The disc image's directory: name (lower case) -> (offset, size).
struct Disc{std::string path;std::map<std::string,std::pair<std::uint64_t,std::uint32_t>> files;bool ok{};};
std::string g_data_root;
constexpr std::uint64_t CvmBase=0x1800u;
bool read_at(std::FILE* f,std::uint64_t at,void* data,std::size_t n){
#ifdef _WIN32
    if(_fseeki64(f,std::int64_t(at),SEEK_SET)!=0)return false;
#else
    if(fseeko(f,off_t(at),SEEK_SET)!=0)return false;
#endif
    return std::fread(data,1,n,f)==n;
}
void read_directory(std::FILE* f,std::uint32_t lba,std::uint32_t size,Disc& d,int depth){
    if(depth>8||size>(16u<<20))return;
    Bytes dir(size);if(!read_at(f,CvmBase+std::uint64_t(lba)*2048u,dir.data(),size))return;
    for(std::size_t i=0;i<dir.size();){
        const std::uint8_t len=dir[i];
        if(len==0){i=(i/2048+1)*2048;continue;}
        if(i+len>dir.size()||len<34)break;
        const auto* r=dir.data()+i;i+=len;
        const std::uint32_t elba=le32(r+2),esz=le32(r+10);const std::uint8_t flags=r[25],nl=r[32];
        if(33u+nl>len)continue;
        std::string name(reinterpret_cast<const char*>(r+33),nl);
        if(nl==1&&(name[0]==0||name[0]==1))continue;
        if(const auto semi=name.find(';');semi!=std::string::npos)name.erase(semi);
        if(flags&2)read_directory(f,elba,esz,d,depth+1);
        else d.files[lower(name)]={CvmBase+std::uint64_t(elba)*2048u,esz};
    }
}
Disc& disc(){
    static Disc d;static std::once_flag once;
    std::call_once(once,[]{
        std::vector<std::filesystem::path> folders;
        const auto& options=tweaks_options_path();
        if(!options.empty())folders.push_back(std::filesystem::path(options).parent_path()/"xbox");
        if(!g_data_root.empty())folders.push_back(std::filesystem::path(g_data_root)/"xbox");
        std::error_code ec;std::string path;
        for(const auto& folder:folders){
            for(const auto& e:std::filesystem::directory_iterator(folder,ec))
                if(e.is_regular_file(ec)&&lower(e.path().filename().string())=="data2.cvm"){path=e.path().string();break;}
            if(!path.empty())break;
        }
        if(path.empty())return;
        std::FILE* f=std::fopen(path.c_str(),"rb");if(!f)return;
        std::uint8_t head[4]{},pvd[2048]{};
        if(read_at(f,0,head,4)&&std::memcmp(head,"CVMH",4)==0&&read_at(f,CvmBase+16u*2048u,pvd,sizeof pvd)&&
           pvd[0]==1&&std::memcmp(pvd+1,"CD001",5)==0)
            read_directory(f,le32(pvd+156+2),le32(pvd+156+10),d,0);
        std::fclose(f);
        // the bonus stages are what this file is needed for
        d.ok=d.files.count("cs_cs_6a_smt.gz")&&d.files.count("cs_cs_7a_smt.gz")&&d.files.count("cscdata.bin");
        if(d.ok)d.path=path;
        else std::fprintf(stderr,"[xbox stages] %s is not the OutRun 2 data2.cvm\n",path.c_str());
    });
    return d;
}

// Bounding sphere of a draw (the arcade's draw record +0x10): the box centre, the farthest vertex.
struct Sphere{float x{},y{},z{},r{};};
std::uint32_t range_indices(std::uint32_t kind,std::uint32_t count){return kind==6u?count+2u:(kind==4u||kind==5u)?count*3u:count*4u;}
// Sampler words of a material (+0x08 / +0x1C / +0x30 / +0x44): the later layout has two more bits
// below the filters; an unused layer gets the default 0x22400.
std::uint32_t sampler(std::uint32_t v){return v==0u?0x22400u:(v&0xF000000Fu)|((v&0x0FFFFFF0u)>>2);}
}

void xbox_stages_set_data_root(const std::string& root){g_data_root=root;}
const char* xbox_section_code(int s){return s>=0&&s<XboxSectionCount?SectionCodes[s]:"";}
const std::string& xbox_cvm_path(){return disc().path;}

bool xbox_disc_file(const std::string& name,std::vector<std::uint8_t>& out){
    out.clear();
    auto& d=disc();if(!d.ok)return false;
    const auto it=d.files.find(lower(name));if(it==d.files.end())return false;
    if(it->second.second>(256u<<20))return false;
    Bytes raw(it->second.second);
    std::FILE* f=std::fopen(d.path.c_str(),"rb");if(!f)return false;
    const bool ok=raw.empty()||read_at(f,it->second.first,raw.data(),raw.size());
    std::fclose(f);if(!ok)return false;
    out=inflate_disc(raw);
    return !out.empty();
}

bool xbox_collision_to_pc(const std::vector<std::uint8_t>& a,std::vector<std::uint8_t>& out){
    out.clear();
    if(a.size()<0x40||std::memcmp(a.data(),"COLI0105",8))return false;
    const std::uint32_t polys=u32(a,8),cells=u32(a,12);
    std::uint32_t o[9];for(int i=0;i<8;++i)o[i]=u32(a,16+4*i);o[8]=std::uint32_t(a.size());
    for(int i=0;i<8;++i)if(o[i]>o[i+1]||o[i+1]>a.size())return false;
    if(std::uint64_t(polys)*0x50u>o[4]-o[3])return false;
    Bytes body;std::uint32_t offs[9];
    const auto section=[&](int k,const std::uint8_t* p,std::size_t n){pad(body,0x20);offs[k]=0x40u+std::uint32_t(body.size());body.insert(body.end(),p,p+n);};
    for(int k=0;k<3;++k)section(k,a.data()+o[k],o[k+1]-o[k]);
    Bytes p64(std::size_t(polys)*0x40u),ext(std::size_t(polys)*4u);
    for(std::uint32_t k=0;k<polys;++k){
        const auto* r=a.data()+o[3]+std::size_t(k)*0x50u;
        std::memcpy(p64.data()+std::size_t(k)*0x40u,r,0x40);
        for(int j=0;j<4;++j){float f;std::memcpy(&f,r+0x40+4*j,4);
            const int v=int(f*255.0f);ext[std::size_t(k)*4u+std::size_t(j)]=std::uint8_t(std::clamp(v,0,255));}
    }
    section(3,p64.data(),p64.size());
    for(int k=4;k<8;++k)section(k,a.data()+o[k],o[k+1]-o[k]);
    section(8,ext.data(),ext.size());pad(body,0x20);
    Bytes file(0x40,0);std::memcpy(file.data(),"COLI0200",8);put32(file,8,polys);put32(file,12,cells);
    for(int k=0;k<9;++k)put32(file,16+4*k,offs[k]);
    std::memcpy(file.data()+0x34,"NEW COLL FMT",12);
    file.insert(file.end(),body.begin(),body.end());
    out.resize(4);put32(out,0,std::uint32_t(file.size()));out.insert(out.end(),file.begin(),file.end());
    return true;
}

bool xbox_model_to_arcade(const std::vector<std::uint8_t>& x,std::vector<std::uint8_t>& mdl,std::vector<std::uint8_t>& tex){
    mdl.clear();tex.clear();
    if(x.size()<16)return false;
    const std::uint32_t no=u32(x,0),nt=u32(x,4),ss=u32(x,8),vs=u32(x,12);
    if(no>4096u||nt>4096u||16ull+ss+vs>x.size())return false;
    const Bytes s(x.begin()+16,x.begin()+16+ss),v(x.begin()+16+ss,x.begin()+16+ss+vs);
    std::vector<Bytes> blocks;
    for(std::uint32_t q=0;q<no;++q){
        const std::size_t rec=0x18u+std::size_t(q)*0x3cu;if(rec+0x3cu>s.size())return false;
        const std::uint32_t ib_slots=u32(s,rec+4),vb_slots=u32(s,rec+8),xi=u32(s,rec+0x14);
        if(std::size_t(xi)+0x30u>s.size())return false;
        std::uint32_t off[9];for(int k=0;k<9;++k)off[k]=u32(s,xi+4u*k);
        const std::uint32_t ng=u32(s,xi+0x24),nm=u32(s,xi+0x28),nc=u32(s,xi+0x2c);
        for(int k=0;k<8;++k)if(off[k]>off[k+1])return false;
        const auto at=[&](std::uint32_t o){return std::size_t(xi)+o;};
        if(at(off[8])+std::size_t(nc)*0x44u>s.size()||at(off[6])+std::size_t(ng)*0x2cu>s.size()||at(off[7])+std::size_t(nm)*0x58u>s.size())return false;
        const std::uint32_t nd=(off[5]-off[4])/16u;
        // the groups' index and vertex data
        struct Src{const std::uint8_t* idx;std::size_t ni;std::vector<std::pair<const std::uint8_t*,std::size_t>> vtx;std::uint32_t stride;};
        std::vector<Src> groups(ng);
        for(std::uint32_t g=0;g<ng;++g){
            const auto gr=at(off[6])+std::size_t(g)*0x2cu;
            const std::uint32_t frames=std::clamp<std::uint32_t>(u32(s,gr),1u,4u),ib=u32(s,gr+0x18),vb=u32(s,gr+0x1c);
            const std::uint32_t isrc=u32(s,u32(s,ib_slots+g*4u)+4u);
            if(std::size_t(isrc)+ib>s.size())return false;
            groups[g]={s.data()+isrc,ib,{},u32(s,gr+0x24)};
            for(std::uint32_t f=0;f<frames;++f){
                const std::uint32_t vsrc=u32(s,u32(s,vb_slots+(g*4u+f)*4u)+4u);
                if(std::size_t(vsrc)+vb>v.size())return false;
                groups[g].vtx.push_back({v.data()+vsrc,vb});
            }
        }
        // draws: 16 bytes -> 32 with the bounding sphere of the vertices they draw
        std::vector<Sphere> spheres(nd);std::vector<bool> seen(nd,false);
        for(std::uint32_t p=0;p<(off[4]-off[3])/0x14u;++p){
            const auto pr=at(off[3])+std::size_t(p)*0x14u;
            const std::uint32_t g=u32(s,pr);if(g>=ng)continue;
            const auto& src=groups[g];if(!src.stride||src.vtx.empty())continue;
            const std::uint32_t firsts[2]{u32(s,pr+4),u32(s,pr+8)},counts[2]{u32(s,pr+12),u32(s,pr+16)};
            for(int h=0;h<2;++h){
                if(counts[h]>=0x10000u)continue;
                for(std::uint32_t dk=firsts[h];dk<firsts[h]+counts[h]&&dk<nd;++dk){
                    if(seen[dk])continue;
                    const auto dr=at(off[4])+std::size_t(dk)*16u;
                    const std::uint32_t base=u32(s,dr),rg=u32(s,dr+8);
                    const auto rr=at(off[5])+std::size_t(rg)*16u;if(rr+16u>s.size())continue;
                    const std::uint32_t kind=u32(s,rr),s0=u32(s,rr+4),k=range_indices(kind,u32(s,rr+8));
                    if((std::size_t(s0)+k)*2u>src.ni)continue;
                    std::vector<std::array<float,3>> pts;
                    for(std::uint32_t i=0;i<k;++i){
                        std::uint16_t ix;std::memcpy(&ix,src.idx+(std::size_t(s0)+i)*2u,2);
                        const std::size_t vo=(std::size_t(base)+ix)*src.stride;
                        if(vo+12u>src.vtx[0].second)continue;
                        std::array<float,3> pt;std::memcpy(pt.data(),src.vtx[0].first+vo,12);pts.push_back(pt);
                    }
                    if(pts.empty())continue;
                    std::array<float,3> lo=pts[0],hi=pts[0];
                    for(const auto& pt:pts)for(int j=0;j<3;++j){lo[j]=std::min(lo[j],pt[j]);hi[j]=std::max(hi[j],pt[j]);}
                    Sphere sp{(lo[0]+hi[0])*0.5f,(lo[1]+hi[1])*0.5f,(lo[2]+hi[2])*0.5f,0.0f};
                    for(const auto& pt:pts){const float dx=pt[0]-sp.x,dy=pt[1]-sp.y,dz=pt[2]-sp.z;sp.r=std::max(sp.r,std::sqrt(dx*dx+dy*dy+dz*dz));}
                    spheres[dk]=sp;seen[dk]=true;
                }
            }
        }
        // the block: info (13 words), the records in their order, then index and vertex data
        Bytes blk(0x34,0);std::uint32_t nw[9];
        const auto add=[&](int k,const std::uint8_t* p,std::size_t n){pad(blk,4);nw[k]=std::uint32_t(blk.size());blk.insert(blk.end(),p,p+n);};
        for(int k=0;k<4;++k)add(k,s.data()+at(off[k]),off[k+1]-off[k]);
        {Bytes d;d.reserve(std::size_t(nd)*32u);
         for(std::uint32_t dk=0;dk<nd;++dk){const auto* r=s.data()+at(off[4])+std::size_t(dk)*16u;d.insert(d.end(),r,r+16);
             const auto at2=d.size();d.resize(at2+16);std::memcpy(d.data()+at2,&spheres[dk],16);}
         add(4,d.data(),d.size());}
        add(5,s.data()+at(off[5]),off[6]-off[5]);
        add(6,s.data()+at(off[6]),std::size_t(ng)*0x2cu);
        add(7,s.data()+at(off[7]),std::size_t(nm)*0x58u);
        for(std::uint32_t m=0;m<nm;++m)for(const std::size_t f:{0x08u,0x1cu,0x30u,0x44u}){
            const auto o=nw[7]+std::size_t(m)*0x58u+f;put32(blk,o,sampler(u32(blk,o)));}
        {Bytes c;for(std::uint32_t k=0;k<nc;++k){const auto* r=s.data()+at(off[8])+std::size_t(k)*0x44u;c.insert(c.end(),r,r+0x44);append32(c,0u);}
         add(8,c.data(),c.size());}
        for(int k=0;k<9;++k)put32(blk,4u*k,nw[k]);
        put32(blk,0x24,ng);put32(blk,0x28,nd);put32(blk,0x2c,nm);put32(blk,0x30,nc);
        for(std::uint32_t g=0;g<ng;++g){
            pad(blk,16);const auto io=std::uint32_t(blk.size());blk.insert(blk.end(),groups[g].idx,groups[g].idx+groups[g].ni);
            const auto gr=nw[6]+std::size_t(g)*0x2cu;put32(blk,gr+4,io);
            for(std::uint32_t f=0;f<4u;++f){
                std::uint32_t vo=0;
                if(f<groups[g].vtx.size()){pad(blk,16);vo=std::uint32_t(blk.size());blk.insert(blk.end(),groups[g].vtx[f].first,groups[g].vtx[f].first+groups[g].vtx[f].second);}
                put32(blk,nw[6]+std::size_t(g)*0x2cu+8u+4u*f,vo);
            }
        }
        blocks.push_back(std::move(blk));
    }
    mdl.assign(16+4*std::size_t(no),0);put32(mdl,4,no);put32(mdl,8,0x10u);
    for(std::uint32_t q=0;q<no;++q){pad(mdl,16);put32(mdl,0x10u+4u*q,std::uint32_t(mdl.size()));mdl.insert(mdl.end(),blocks[q].begin(),blocks[q].end());}
    put32(mdl,12,std::uint32_t(mdl.size()));
    // tex.bin: {0, count, 0x20}, the XPR0 bundle at +0x20 (header in the system section, data at the
    // start of the video section)
    const std::size_t xp=0x18u+std::size_t(no)*0x3cu+std::size_t(nt)*4u+4u;
    if(xp+12u>s.size()||std::memcmp(s.data()+xp,"XPR0",4))return false;
    const std::uint32_t total=u32(s,xp+4),hs=u32(s,xp+8);
    if(hs<12u||hs>total||xp+hs>s.size()||total-hs>v.size())return false;
    tex.assign(0x20,0);put32(tex,4,nt);put32(tex,8,0x20u);
    tex.insert(tex.end(),s.begin()+std::ptrdiff_t(xp),s.begin()+std::ptrdiff_t(xp+hs));
    tex.insert(tex.end(),v.begin(),v.begin()+std::ptrdiff_t(total-hs));
    return true;
}

bool xbox_stage_descriptor(int section,std::vector<std::uint8_t>& entry){
    entry.clear();
    if(section<0||section>=XboxSectionCount)return false;
    Bytes csc;if(!xbox_disc_file("CSCDATA.BIN",csc)||csc.size()<0x10)return false;
    const std::uint32_t first=u32(csc,0),count=u32(csc,4);
    if(first!=0x10u||count<=DescriptorEntry[section]||0x10u+4ull*count>csc.size())return false;
    const std::uint32_t at=u32(csc,0x10u+4u*DescriptorEntry[section]);
    const std::uint32_t end=DescriptorEntry[section]+1u<count?u32(csc,0x10u+4u*(DescriptorEntry[section]+1u)):std::uint32_t(csc.size());
    if(at>=end||end>csc.size())return false;
    entry.assign(csc.begin()+at,csc.begin()+end);
    return true;
}

bool xbox_stage_file(int section,XboxStageFile kind,std::vector<std::uint8_t>& out){
    out.clear();
    if(section<0||section>=XboxSectionCount||!xbox_stages_available())return false;
    const std::string c=SectionCodes[section],lc=lower(c);
    Bytes raw;
    const auto sized=[&](const std::string& name){
        if(!xbox_disc_file(name,raw))return false;
        out.resize(4);put32(out,0,std::uint32_t(raw.size()));out.insert(out.end(),raw.begin(),raw.end());return true;};
    const auto model=[&](const std::string& name){
        Bytes smt,mdl,tex;
        if(!xbox_disc_file(name,smt)||!xbox_model_to_arcade(smt,mdl,tex))return false;
        return arcade_model_from_members(mdl,tex,out);};
    switch(kind){
    case XboxStageFile::Collision:return xbox_disc_file("COLI_CS_"+c+"_BIN.GZ",raw)&&xbox_collision_to_pc(raw,out);
    case XboxStageFile::Sections:return xbox_disc_file("CS_CS_"+c+"_SIN.GZ",out);
    case XboxStageFile::EnvironmentSections:return xbox_disc_file("CS_ENV_"+c+"_SIN.GZ",out);
    case XboxStageFile::Fog:return sized("SCN_ENV_FOG_"+c+"_BIN.GZ");
    case XboxStageFile::Sun:return sized("SCN_ENV_SUN_"+c+"_BIN.GZ");
    case XboxStageFile::Spline:return sized("MAYA_SPL_"+c+"_BIN.GZ");
    case XboxStageFile::CourseModel:return model("CS_CS_"+c+"_SMT.GZ");
    case XboxStageFile::EnvironmentModel:return model("CS_ENV_"+c+"_SMT.GZ");
    case XboxStageFile::ObjectModel:return model("OBJ_COURSE_OBJ_CS_"+c+"_SMT.GZ");
    case XboxStageFile::SkyModel:return model("OBJ_COURSE_OBJ_SKY_"+c+"_SMT.GZ");
    }
    return false;
}

namespace {
constexpr const char* JunctionCodes[XboxJunctionCount]{"1N","1Q"};
constexpr std::uint32_t JunctionEntry[XboxJunctionCount]{22,27};   // CscData.bin's second table (+08 offsets, +0C count)
}
bool xbox_junction_file(int junction,XboxJunctionFile kind,std::vector<std::uint8_t>& out){
    out.clear();
    if(junction<0||junction>=XboxJunctionCount||!xbox_stages_available())return false;
    const std::string c=JunctionCodes[junction];
    Bytes raw;
    if(kind==XboxJunctionFile::Collision)return xbox_disc_file("COLI_BK_"+c+"_BIN.GZ",raw)&&xbox_collision_to_pc(raw,out);
    Bytes mdl,tex;
    return xbox_disc_file("CS_BK_"+c+"_SMT.GZ",raw)&&xbox_model_to_arcade(raw,mdl,tex)&&arcade_model_from_members(mdl,tex,out);
}
bool xbox_junction_end(int junction,float (&end)[6],std::uint32_t& length){
    if(junction<0||junction>=XboxJunctionCount)return false;
    Bytes csc;if(!xbox_disc_file("CSCDATA.BIN",csc)||csc.size()<0x10)return false;
    const std::uint32_t table=u32(csc,8),count=u32(csc,12),e=JunctionEntry[junction];
    if(count<=e||table+4ull*count>csc.size())return false;
    const std::uint32_t at=u32(csc,table+4u*e);
    if(std::uint64_t(at)+0xF4u>csc.size())return false;
    std::memcpy(end,csc.data()+at+0xC4u,sizeof end);
    length=u32(csc,at+0xC0u)&0xFFFFu;
    for(const float v:end)if(!std::isfinite(v))return false;
    return true;
}

namespace {
std::atomic<int> g_course_choice{-1};
}
int xbox_course_choice(){return g_course_choice;}
void set_xbox_course_choice(int course){g_course_choice=course==0||course==1?course:-1;}

namespace {
std::atomic<std::uint32_t> g_goal_token{0};
struct JunctionToken{std::atomic<std::uint32_t> token{0};float end[6]{};};
JunctionToken g_junction_tokens[XboxJunctionCount];
}
void xbox_goal_set_token(std::uint32_t token){g_goal_token=token;}
bool xbox_goal_token(std::uint32_t token){return token&&token==g_goal_token.load();}
void xbox_junction_set_token(int junction,std::uint32_t token,const float (&end)[6]){
    if(junction<0||junction>=XboxJunctionCount)return;
    auto& j=g_junction_tokens[junction];j.token=0;   // set and read on the game thread; the end before its token
    std::memcpy(j.end,end,sizeof end);j.token=token;
}
const float* xbox_junction_end_of(std::uint32_t token){
    if(!token)return nullptr;
    for(const auto& j:g_junction_tokens)if(j.token==token)return j.end;
    return nullptr;
}

bool xbox_stage_host_descriptor(int section,const std::uint8_t (&host)[0x98],std::uint32_t route_va,
                                std::vector<std::uint8_t>& descriptor,std::vector<std::uint8_t>& route){
    descriptor.clear();route.clear();
    Bytes x;if(!xbox_stage_descriptor(section,x)||x.size()<0xF4u)return false;
    Bytes d(host,host+0x98);
    for(std::size_t o:{0x14u,0x18u,0x1Cu})put32(d,o,u32(x,o));
    if(!u32(x,0x30))put32(d,0x30,0u);
    if(!u32(x,0x34))put32(d,0x34,0u);
    put32(d,0x3C,u32(x,0x44));put32(d,0x40,u32(x,0x48));
    put32(d,0x5C,u32(x,0x6C));
    put32(d,0x70,0u);put32(d,0x74,route_va);put32(d,0x78,0u);
    const std::uint32_t length=u32(x,0xC0)&0xFFFFu;put32(d,0x7C,length<<16|length);
    for(std::size_t o=0x80;o<0x98;o+=4)put32(d,o,u32(x,o+0x5C));
    // The route table: {u16, u16, f32, u32} entries up to the 0xFFFF one, kept as {u16, u16}.
    for(std::size_t at=u32(x,0xB8);;at+=12){
        if(!at||at+12>x.size()){route.clear();return false;}
        route.insert(route.end(),x.begin()+std::ptrdiff_t(at),x.begin()+std::ptrdiff_t(at+4));
        if(x[at]==0xFF&&x[at+1]==0xFF)break;
    }
    descriptor=std::move(d);
    return true;
}

namespace {
struct Redirect{
    struct Folder{std::string folder,name;int section;};
    struct File{std::string path;int junction,kind;};
    std::mutex m;std::vector<Folder> folders;std::vector<File> exact;std::uint32_t generation=0;
    std::map<std::pair<int,int>,Bytes> files;   // (section, kind): converted once (the SMT models take a while)
};
Redirect& redirect(){static Redirect r;return r;}
// The kind of a host folder's file from its name, -1 for the others.
int redirect_kind(const std::string& file,const std::string& f){
    const struct{const char* prefix;const char* suffix;XboxStageFile kind;}names[]{
        {"coli_cs_","_bin.sz",XboxStageFile::Collision},{"cs_cs_","_bin.sz",XboxStageFile::Sections},
        {"cs_env_","_bin.sz",XboxStageFile::EnvironmentSections},{"scn_env_fog_","_bin.sz",XboxStageFile::Fog},
        {"scn_env_sun_","_bin.sz",XboxStageFile::Sun},{"maya_spl_","_bin.sz",XboxStageFile::Spline},
        {"cs_cs_","_pmt.sz",XboxStageFile::CourseModel},{"cs_env_","_pmt.sz",XboxStageFile::EnvironmentModel},
        {"obj_course_obj_cs_","_pmt.sz",XboxStageFile::ObjectModel},{"obj_course_obj_sky_","_pmt.sz",XboxStageFile::SkyModel}};
    for(const auto& n:names)if(file==std::string(n.prefix)+f+n.suffix)return int(n.kind);
    return -1;
}
std::string slashed(std::string s){for(auto& c:s)if(c=='\\')c='/';while(!s.empty()&&s.front()=='/')s.erase(s.begin());return lower(s);}
}

void xbox_stage_redirect_add(const std::string& folder,int section){
    auto f=slashed(folder);if(!f.empty()&&f.back()!='/')f+='/';
    auto name=f.empty()?f:f.substr(0,f.size()-1);if(const auto s=name.find_last_of('/');s!=std::string::npos)name.erase(0,s+1);
    auto& r=redirect();std::lock_guard<std::mutex> g(r.m);
    if(section>=0&&section<XboxSectionCount&&!name.empty())r.folders.push_back({f,name,section});
    ++r.generation;
}
void xbox_stage_redirect_file(const std::string& relative,int junction,XboxJunctionFile kind){
    auto p=slashed(relative);
    auto& r=redirect();std::lock_guard<std::mutex> g(r.m);
    if(junction>=0&&junction<XboxJunctionCount&&!p.empty())r.exact.push_back({p,junction,int(kind)});
    ++r.generation;
}
void xbox_stage_redirect_clear(){auto& r=redirect();std::lock_guard<std::mutex> g(r.m);r.folders.clear();r.exact.clear();r.files.clear();++r.generation;}
std::uint32_t xbox_stage_redirect_generation(){auto& r=redirect();std::lock_guard<std::mutex> g(r.m);return r.generation;}
bool xbox_stage_redirect_folder(const std::string& relative,const std::string& folder){
    const auto f=slashed(folder),p=slashed(relative);
    return !f.empty()&&p.compare(0,f.size(),f)==0;
}
bool xbox_stage_redirect_read(const std::string& relative,std::vector<std::uint8_t>& inflated){
    auto& r=redirect();int section=-1,kind=-1;std::uint32_t generation;
    {std::lock_guard<std::mutex> g(r.m);
     if(r.folders.empty()&&r.exact.empty())return false;
     const auto p=slashed(relative);
     for(const auto& f:r.exact)if(p==f.path){kind=f.kind;section=XboxSectionCount+f.junction;break;}   // memo key past the sections
     if(kind<0)for(const auto& f:r.folders)
         if(p.size()>f.folder.size()&&p.compare(0,f.folder.size(),f.folder)==0&&p.find('/',f.folder.size())==std::string::npos){
             kind=redirect_kind(p.substr(f.folder.size()),f.name);section=f.section;break;}
     if(kind<0)return false;
     if(const auto it=r.files.find({section,kind});it!=r.files.end()){if(it->second.empty())return false;inflated=it->second;return true;}
     generation=r.generation;}
    Bytes out;   // outside the lock: models take a while
    const bool ok=section>=XboxSectionCount?xbox_junction_file(section-XboxSectionCount,XboxJunctionFile(kind),out):
                                            xbox_stage_file(section,XboxStageFile(kind),out);
    {std::lock_guard<std::mutex> g(r.m);
     if(r.generation==generation)r.files[{section,kind}]=ok?out:Bytes{};}   // none: the host's own file (an object model)
    if(!ok)return false;
    inflated=std::move(out);return true;
}
}

#endif // OR2_ENHANCEMENTS
