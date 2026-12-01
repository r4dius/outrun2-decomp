// Real PMT inspection, resource loading and PSP table integration, without an emulator.
#include "platform/vita_actor_pack.hpp"
#include "platform/pc_pmt_loader.hpp"
#include "platform/pc_d3d9_state.hpp"
#include "platform/pc_dds.hpp"
#include "platform/race_area.hpp"
#include "system/exe_image.hpp"
#include "pc_pmt.hpp"
#include <filesystem>
#include <algorithm>
#include <fstream>
#include <iterator>
#include <cstdio>
#include <zlib.h>
using namespace outrun;using namespace platform;
namespace fs=std::filesystem;
namespace {
unsigned checks{};
void need(bool b,const std::string& why){++checks;if(!b)throw std::runtime_error(why);}
std::vector<std::uint8_t> read(const fs::path& p){std::ifstream f(p,std::ios::binary);need(bool(f),p.string());return {std::istreambuf_iterator<char>(f),{}};}
std::vector<std::uint8_t> inflate(const fs::path& p){auto b=read(p);std::vector<std::uint8_t> out(32*1024*1024);uLongf n=out.size();need(uncompress(out.data(),&n,b.data(),b.size())==Z_OK,"inflate "+p.string());out.resize(n);return out;}
unsigned u(const std::vector<std::uint8_t>& b,std::size_t at){need(at+4<=b.size(),"test metadata read");unsigned v;std::memcpy(&v,b.data()+at,4);return v;}
struct Device:PcD3D9StateDevice {
    unsigned next=1,shaders{},textures{},buffers{};std::map<unsigned,std::vector<std::uint8_t>> data;
    unsigned create_vertex_buffer(unsigned n,unsigned,unsigned,unsigned)override{need(n!=0,"zero VB");++buffers;const auto h=next++;data[h].resize(n);return h;}
    unsigned create_index_buffer(unsigned n,unsigned,unsigned,unsigned)override{need(n!=0,"zero IB");++buffers;const auto h=next++;data[h].resize(n);return h;}
    std::uint8_t* lock(unsigned h,unsigned at,unsigned n,unsigned)override{auto& b=data.at(h);need(at+n<=b.size(),"buffer lock bounds");return b.data()+at;}
    void unlock(unsigned)override{}
    unsigned create_vertex_declaration(const PcVertexElement* e)override{unsigned i=0;for(;i<65&&e[i].stream!=0xff;++i)need(e[i].stream<=1,"declaration stream");need(i<65,"declaration end");return next++;}
    unsigned create_vertex_shader(const unsigned* p)override{need(p[0]==0xfffe0101u,"VS1.1 header");unsigned n=1;while(n<8192&&p[n]!=0xffff)++n;need(n<8192,"shader terminator");++shaders;return next++;}
    unsigned create_texture_from_file(const PcTextureFileRequest& q)override{PcDdsTexture t;std::string error;need(pc_d3dx_texture_from_file(q,t,error),error);need(t.width&&t.height&&!t.faces.empty(),"texture dimensions");if(!q.cube)need(t.format==PcDdsTexture::Format::bc1||t.format==PcDdsTexture::Format::bc3,"PSP texture expanded to RGBA by missing mip levels");else for(unsigned f=0;f<t.faces.size();++f)for(unsigned l=0;l<t.faces[f].size();++l){const auto rgba=pc_dds_rgba(t,f,l);need(std::all_of(rgba.begin(),rgba.end(),[](auto b){return b==0;}),"placeholder reflection adds grey to vehicle paint");}++textures;return next++;}
    unsigned create_pixel_shader(const unsigned*)override{return next++;}
    unsigned get_declaration(unsigned,PcVertexElement*)override{return 0;}
    void release(unsigned h)override{data.erase(h);}
    unsigned draw_indexed_primitive(unsigned,int,unsigned,unsigned,unsigned,unsigned)override{return 0;}
};
struct Asset{unsigned category,resource,cube,slot;std::string path;};
}
int main(int argc,char** argv){try{
    need(argc==4,"usage: actor_pack_check PACK PC.EXE NEW_SCRATCH");
    auto pack=fs::absolute(argv[1]),scratch=fs::absolute(argv[3]);need(!fs::exists(scratch),"scratch must be new");fs::create_directories(scratch/"game");fs::create_directories(scratch/"user");
    auto root=scratch/"game",home=scratch/"user";fs::create_directory_symlink(pack,root/"psp_actors");
    auto exe=read(argv[2]);std::vector<std::uint8_t> image(ExeImageSize);std::string error;
    // The local FXT executable has a different PE image size. Its original data
    // sections still contain the retail tables used by the pack builder. Map
    // those sections explicitly for this data-only host fixture, without
    // weakening the distributed runtime's executable verification.
    const auto pe=u(exe,60),count=u(exe,pe+4)>>16,opt=u(exe,pe+20)&65535u;
    need(u(exe,pe+52)==ExeImageBase,"PC table fixture image base");
    for(unsigned i=0;i<count;++i){const auto s=pe+24+opt+i*40,va=u(exe,s+12),size=u(exe,s+16),source=u(exe,s+20);
        if(va>=image.size())continue;const auto n=std::min<std::size_t>(size,image.size()-va);need(source+n<=exe.size(),"PC table fixture section");std::memcpy(image.data()+va,exe.data()+source,n);}
    exe_image_install(std::move(image));
    auto md=read(pack/"metadata.bin");const auto na=u(md,12),ng=u(md,16),nh=u(md,20),nc=u(md,24);
    auto at=28+30*296+44*4+ng;std::vector<std::pair<unsigned,unsigned>> hands;
    for(unsigned i=0;i<nh;++i){hands.push_back({u(md,at),u(md,at+4)});at+=8;}
    struct C{unsigned li,key;std::vector<unsigned> alt;};std::vector<C> colours;
    for(unsigned i=0;i<nc;++i){C c{u(md,at),u(md,at+4),{}};const auto n=u(md,at+8);at+=12;for(unsigned j=0;j<n;++j){c.alt.push_back(u(md,at));at+=4;}colours.push_back(std::move(c));}
    std::vector<Asset> assets;
    for(unsigned i=0;i<na;++i){Asset a{u(md,at),u(md,at+4),u(md,at+8),u(md,at+12),{}};const auto n=u(md,at+16);at+=20;need(at+n<=md.size(),"asset name bounds");a.path.assign(reinterpret_cast<char*>(md.data()+at),n);at=(at+n+3)&~3u;assets.push_back(a);}
    need(at==md.size(),"metadata framing");
    // Run from a different directory; every runtime route must use its explicit roots.
    fs::current_path(home);need(vita_actor_configure(root.string(),home.string(),error),error);
    std::map<unsigned,unsigned> counts;std::map<unsigned,std::vector<std::uint8_t>> systems;std::map<std::string,unsigned> resources;
    unsigned models=0,vertices=0,loaded_textures=0,loaded_shaders=0;
    for(const auto& a:assets){
        need(vita_actor_path(root.string(),a.path)==(root/"psp_actors"/a.path).string(),"PSP actor path");
        if(!a.resource)continue;
        auto bytes=inflate(pack/a.path);const auto ss=u(bytes,8);
        auto inspected=assets::inspect_pc_pmt(assets::ByteView(bytes));need(inspected.objects.size()==u(bytes,0),"real PMT parser object count");
        counts[a.resource]=u(bytes,0);systems[a.resource]={bytes.begin()+16,bytes.begin()+16+ss};resources[a.path]=a.resource;
        PcPmtResources r;r.system=systems[a.resource];r.video=bytes.data()+16+ss;r.video_size=u(bytes,12);
        Device device;PcShaderCache cache;PcShaderGlobals globals;PcPmtLoadCursor cursor;
        pmt_objects_begin_42e490(r,cursor);while(!pmt_objects_step_42e4f0(r,cursor,device,cache,globals)){}
        pmt_textures_begin_42e850(r,cursor);while(!pmt_textures_step_42e8c0(r,cursor,device)){}
        need(device.textures==u(bytes,4),"real PMT loader texture count");
        for(const auto& o:inspected.objects)for(const auto& f:o.formats){need(f.streams>=1&&f.streams<=4,"morph stream count");vertices+=f.vertex_bytes/f.stride;}
        loaded_textures+=device.textures;loaded_shaders+=device.shaders;++models;
    }
    auto valid_handle=[&](unsigned h){if(h==0xffffffffu)return;if(auto i=counts.find(h>>16);i!=counts.end())need((h&65535)<i->second,"PSP draw handle outside bank "+std::to_string(h));};
    PcRaceMemory m;vita_actor_car_tables(m);
    for(unsigned i=0;i<44;++i){
        const auto list=m.u32(0x650500+i*68);
        for(unsigned lod=0;lod<5;++lod){const auto link=m.u32(list+lod*4);if(!link)continue;const auto d=m.u32(link),d2=m.u32(link+4);const bool near=lod<=1;
            for(unsigned f=0;f<32;f+=4)valid_handle(m.u32(d+f));
            if(near){for(unsigned f:{0x38u,0x48u,0x58u,0x68u,0x78u,0x88u,0x98u})valid_handle(m.u32(d+f));
                if(const auto p=m.u32(d+0x9c))for(unsigned j=0;;j+=16){const auto h=m.u32(p+j);if(h==0xffffffffu)break;valid_handle(h);}}
            if(d2){for(unsigned f=0;f<36;f+=4)valid_handle(m.u32(d2+f));if(near){for(unsigned f:{0x24u,0x34u,0x44u,0x54u,0x64u})valid_handle(m.u32(d2+f));}}
        }
    }
    for(unsigned i=0;i<30;++i){auto* original=exe_image_bytes(0x5b0cb8+i*296,296);const auto* selected=vita_actor_player_layout(i,original);need(selected!=original,"PSP player layout selection");
        for(unsigned off:{0u,4u,8u,12u,16u,20u,24u,0x28u,0x38u,0x48u,0x60u,0x64u,0x7cu,0x80u,0x84u,0x88u,0xa8u,0xc8u,0xe8u}){unsigned h;std::memcpy(&h,selected+off,4);valid_handle(h);}}
    for(auto [old,h]:hands){need(vita_actor_hand(old)==h,"hand semantic remap");valid_handle(h);}
    // PSP character descriptors must travel with their PMTs: their rigid part
    // indices, inverse bind matrices and skin palette ordering differ from PC.
    unsigned character_sets=0,skin_parts=0;
    for(unsigned ci=0;ci<20;++ci){const auto record=0x654860u+ci*16,ptr=exe_image_u32(record),res=exe_image_u32(record+8);std::string name;
        for(unsigned j=0;j<512;++j){char c=char(*exe_image_bytes(ptr+j,1));if(!c)break;if(c=='\\')c='/';if(c>='A'&&c<='Z')c+=32;name+=c;}
        while(!name.empty()&&name.front()=='/')name.erase(name.begin());
        const auto routed=vita_actor_path(root.string(),name);if(routed.empty())continue;
        need(counts.count(res)!=0,"PSP descriptor selected with PC-only geometry");auto b=read(routed);driving::Bytes chr(b.data(),b.size());auto& sys=systems.at(res);driving::Bytes bank(sys.data(),sys.size());
        const auto rigid=unsigned(std::uint16_t(chr.i16(2))),skin=unsigned(std::uint16_t(chr.i16(4))),bone_count=unsigned(std::uint16_t(chr.i16(6)));chr.check(chr.u32(24),bone_count*64);
        for(unsigned j=0;j<rigid;++j)valid_handle((res<<16)|(chr.u32(chr.u32(8)+j*8+4)&65535));
        for(unsigned j=0;j<skin;++j){const auto a=chr.u32(12)+j*20,part=chr.u32(a+16)&65535,palette=unsigned(std::uint16_t(chr.i16(a+2)));need(palette>=1&&palette<=4,"skin palette limit");valid_handle((res<<16)|part);
            const auto object=24+part*60,info=bank.u32(object+24),groups=bank.u32(info+36);
            for(unsigned g=0;g<groups;++g){const auto fvf=bank.u32(bank.u32(object+48)+g*44+32);const auto matrices=(fvf&14)==2?1u:(fvf&14)/2-1;need(matrices==palette,"PSP skin palette mismatch resource="+std::to_string(res)+" part="+std::to_string(part)+" fvf="+std::to_string(fvf)+" palette="+std::to_string(palette));}++skin_parts;}
        ++character_sets;
    }
    for(const auto& c:colours)for(unsigned i=0;i<c.alt.size();++i){unsigned alt=0;bool handled=false;need(vita_actor_colour(c.li,c.key,i,alt,handled)&&handled&&alt==c.alt[i],"PSP authored colour mapping");}
    // All sixteen category combinations must route matching models and draw tables.
    for(unsigned mask=0;mask<16;++mask){std::ofstream out(home/"vita-actors.ini");unsigned bit=1;for(auto key:{"player","rivals","traffic","characters"}){out<<key<<'='<<((mask&bit)?"psp":"pc")<<'\n';bit*=2;}out.close();m.clear();need(vita_actor_configure(root.string(),home.string(),error),error);
        for(const auto& a:assets)need(vita_actor_path(root.string(),a.path).empty()==((mask&a.category)==0),"mixed category path selection");
        auto* original=exe_image_bytes(0x5b0cb8,296);need((vita_actor_player_layout(0,original)!=original)==bool(mask&1),"mixed player layout selection");
        vita_actor_car_tables(m);need(m.mapped(0x57000000,4)==bool(mask&6),"mixed rival/traffic descriptor mapping");}
    fs::create_directory(scratch/"broken");fs::create_directory(scratch/"broken/psp_actors");fs::copy_file(pack/"metadata.bin",scratch/"broken/psp_actors/metadata.bin");fs::remove(home/"vita-actors.ini");
    need(!vita_actor_configure((scratch/"broken").string(),home.string(),error),"incomplete pack accepted");need(vita_actor_path(root.string(),assets[0].path).empty(),"incomplete pack did not reset routing");
    std::printf("PASS %u checks: %u models, %u vertices, %u textures, %u linked vertex shaders; %u character sets/%u skin parts; PSP LOD/part handles; hands/colours; sixteen mixed configurations; relocated paths; incomplete-pack fallback.\n",checks,models,vertices,loaded_textures,loaded_shaders,character_sets,skin_parts);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL %s\n",e.what());return 1;}}
