// pack_bc: an HD texture pack's zip with its uncompressed DDS pictures made DXT1 / DXT5, once on a PC
// (enhancements/bc_encode.hpp: the same encoder the game uses for its cache/pack_bc). The game then
// reads the smaller pictures directly: no cache on the console, a quarter of the data (an eighth
// for a picture without transparency) to read and send to the GPU.
//   pack_bc "HD GUI by envido32.zip"            -> "HD GUI by envido32 BC.zip" beside it
//   pack_bc in.zip out.zip
// Other files, and pictures already DXT or of another format, are copied as they are.
#include "enhancements/bc_encode.hpp"
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include <zlib.h>
#include "enhancements/bc_encode.inc"

namespace {
using outrun::enhancements::dds_encode_bc;
std::uint16_t r16(const std::uint8_t* p){return std::uint16_t(p[0]|(p[1]<<8));}
std::uint32_t r32(const std::uint8_t* p){std::uint32_t v;std::memcpy(&v,p,4);return v;}
void w16(std::vector<std::uint8_t>& o,std::uint32_t v){o.push_back(std::uint8_t(v));o.push_back(std::uint8_t(v>>8));}
void w32(std::vector<std::uint8_t>& o,std::uint32_t v){for(int k=0;k<4;++k)o.push_back(std::uint8_t(v>>(8*k)));}
struct Entry {
    std::string name;std::uint16_t method{},time{},date{};std::uint32_t crc{},csize{},usize{},local{};
    std::vector<std::uint8_t> out;std::uint32_t out_crc{},out_usize{};std::uint16_t out_method{};bool encoded{};
};
bool inflate_raw(const std::uint8_t* in,std::size_t n,std::vector<std::uint8_t>& out){
    z_stream s{};if(inflateInit2(&s,-15)!=Z_OK)return false;
    s.next_in=const_cast<Bytef*>(in);s.avail_in=uInt(n);s.next_out=out.data();s.avail_out=uInt(out.size());
    const int r=inflate(&s,Z_FINISH);inflateEnd(&s);return r==Z_STREAM_END&&s.total_out==out.size();
}
std::vector<std::uint8_t> deflate_raw(const std::vector<std::uint8_t>& in){
    z_stream s{};deflateInit2(&s,6,Z_DEFLATED,-15,8,Z_DEFAULT_STRATEGY);
    std::vector<std::uint8_t> out(deflateBound(&s,uLong(in.size())));
    s.next_in=const_cast<Bytef*>(in.data());s.avail_in=uInt(in.size());s.next_out=out.data();s.avail_out=uInt(out.size());
    deflate(&s,Z_FINISH);out.resize(s.total_out);deflateEnd(&s);return out;
}
// A DDS of 32-bit texels whose channels are whole bytes (the HD GUI Pack's A8B8G8R8), made the
// A8R8G8B8 the encoder takes (B, G, R, A bytes); false for anything else.
bool to_a8r8g8b8(std::vector<std::uint8_t>& d){
    if(d.size()<128||std::memcmp(d.data(),"DDS ",4)||(r32(d.data()+80)&4u)||r32(d.data()+88)!=32u)return false;
    if(r32(d.data()+112)&0x200u)return false;
    auto byte_of=[](std::uint32_t m)->int{for(int k=0;k<4;++k)if(m==(0xffu<<(8*k)))return k;return -1;};
    const int rb=byte_of(r32(d.data()+92)),gb=byte_of(r32(d.data()+96)),bb=byte_of(r32(d.data()+100));
    const std::uint32_t am=r32(d.data()+104);const int ab=am?byte_of(am):-1;
    if(rb<0||gb<0||bb<0||(am&&ab<0))return false;
    for(std::size_t i=128;i+4<=d.size();i+=4){std::uint8_t* t=d.data()+i;
        const std::uint8_t r=t[rb],g=t[gb],b=t[bb],a=ab>=0?t[ab]:std::uint8_t(255);t[0]=b;t[1]=g;t[2]=r;t[3]=a;}
    const std::uint32_t pf[6]{0x41,0,32,0xff0000u,0xff00u,0xffu};std::memcpy(d.data()+80,pf,sizeof pf);
    const std::uint32_t a=0xff000000u;std::memcpy(d.data()+104,&a,4);
    return true;
}
}
int main(int argc,char** argv){
    if(argc<2){std::fprintf(stderr,"usage: pack_bc <pack.zip> [out.zip]\n");return 2;}
    const std::string in=argv[1];
    std::string out=argc>2?argv[2]:in;
    if(argc<=2){const auto dot=out.size()>4&&(out.substr(out.size()-4)==".zip"||out.substr(out.size()-4)==".ZIP")?out.size()-4:out.size();out=out.substr(0,dot)+" BC.zip";}
    std::FILE* f=std::fopen(in.c_str(),"rb");if(!f){std::fprintf(stderr,"cannot open %s\n",in.c_str());return 1;}
    std::fseek(f,0,SEEK_END);const long size=std::ftell(f);std::fseek(f,0,SEEK_SET);
    std::vector<std::uint8_t> zip(std::size_t(size>0?size:0));
    if(std::fread(zip.data(),1,zip.size(),f)!=zip.size()){std::fclose(f);std::fprintf(stderr,"cannot read %s\n",in.c_str());return 1;}
    std::fclose(f);
    // the central directory, from the end record
    std::size_t eocd=std::string::npos;
    for(std::size_t i=zip.size()>=22?zip.size()-22:0;;--i){if(r32(zip.data()+i)==0x06054b50u){eocd=i;break;}if(i==0||zip.size()-i>70000)break;}
    if(eocd==std::string::npos){std::fprintf(stderr,"%s: not a zip\n",in.c_str());return 1;}
    const std::uint16_t count=r16(zip.data()+eocd+10);std::size_t at=r32(zip.data()+eocd+16);
    std::vector<Entry> entries;
    for(unsigned k=0;k<count;++k){
        if(at+46>zip.size()||r32(zip.data()+at)!=0x02014b50u){std::fprintf(stderr,"bad central directory\n");return 1;}
        const std::uint8_t* c=zip.data()+at;Entry e;
        e.method=r16(c+10);e.time=r16(c+12);e.date=r16(c+14);e.crc=r32(c+16);e.csize=r32(c+20);e.usize=r32(c+24);
        const std::uint16_t nl=r16(c+28),xl=r16(c+30),cl=r16(c+32);e.local=r32(c+42);
        e.name.assign(reinterpret_cast<const char*>(c+46),nl);at+=46u+nl+xl+cl;
        if(e.csize==0xffffffffu||e.usize==0xffffffffu||e.local==0xffffffffu){std::fprintf(stderr,"zip64 entries are not handled\n");return 1;}
        entries.push_back(std::move(e));
    }
    std::atomic<std::size_t> next{0},done{0},encoded{0};std::mutex print;
    auto work=[&]{
        for(std::size_t i;(i=next++)<entries.size();){
            auto& e=entries[i];
            const std::uint8_t* l=zip.data()+e.local;
            const std::uint8_t* data=l+30+r16(l+26)+r16(l+28);
            std::string lname=e.name;for(auto& ch:lname)if(ch>='A'&&ch<='Z')ch=char(ch-'A'+'a');
            const bool dds=lname.size()>4&&lname.substr(lname.size()-4)==".dds";
            std::vector<std::uint8_t> raw;
            if(dds&&(e.method==0u||e.method==8u)){
                raw.resize(e.usize);
                if(e.method==0u)std::memcpy(raw.data(),data,e.usize);else if(!inflate_raw(data,e.csize,raw))raw.clear();
            }
            if(!raw.empty()&&to_a8r8g8b8(raw)&&dds_encode_bc(raw)){
                e.out=deflate_raw(raw);e.out_crc=std::uint32_t(crc32(0,raw.data(),uInt(raw.size())));e.out_usize=std::uint32_t(raw.size());e.out_method=8;e.encoded=true;++encoded;
            }else{   // as it is
                e.out.assign(data,data+e.csize);e.out_crc=e.crc;e.out_usize=e.usize;e.out_method=e.method;
            }
            const auto n=++done;
            if(n%16u==0u||n==entries.size()){std::lock_guard<std::mutex> g(print);std::printf("\r%zu / %zu files",n,entries.size());std::fflush(stdout);}
        }
    };
    std::vector<std::thread> threads;
    for(unsigned t=0;t<std::max(1u,std::thread::hardware_concurrency());++t)threads.emplace_back(work);
    for(auto& t:threads)t.join();
    std::printf("\n");
    std::vector<std::uint8_t> central;
    std::FILE* o=std::fopen(out.c_str(),"wb");if(!o){std::fprintf(stderr,"cannot write %s\n",out.c_str());return 1;}
    std::uint64_t offset=0;
    for(auto& e:entries){
        std::vector<std::uint8_t> h;
        w32(h,0x04034b50u);w16(h,20);w16(h,0);w16(h,e.out_method);w16(h,e.time);w16(h,e.date);
        w32(h,e.out_crc);w32(h,std::uint32_t(e.out.size()));w32(h,e.out_usize);w16(h,std::uint32_t(e.name.size()));w16(h,0);
        h.insert(h.end(),e.name.begin(),e.name.end());
        if(offset+h.size()+e.out.size()>0xffffffffull){std::fclose(o);std::fprintf(stderr,"output over 4 GB\n");return 1;}
        w32(central,0x02014b50u);w16(central,20);w16(central,20);w16(central,0);w16(central,e.out_method);w16(central,e.time);w16(central,e.date);
        w32(central,e.out_crc);w32(central,std::uint32_t(e.out.size()));w32(central,e.out_usize);w16(central,std::uint32_t(e.name.size()));
        w16(central,0);w16(central,0);w16(central,0);w16(central,0);w32(central,e.name.back()=='/'?0x10u:0u);w32(central,std::uint32_t(offset));
        central.insert(central.end(),e.name.begin(),e.name.end());
        std::fwrite(h.data(),1,h.size(),o);std::fwrite(e.out.data(),1,e.out.size(),o);
        offset+=h.size()+e.out.size();
        std::vector<std::uint8_t>().swap(e.out);
    }
    std::vector<std::uint8_t> end;
    w32(end,0x06054b50u);w16(end,0);w16(end,0);w16(end,std::uint32_t(entries.size()));w16(end,std::uint32_t(entries.size()));
    w32(end,std::uint32_t(central.size()));w32(end,std::uint32_t(offset));w16(end,0);
    std::fwrite(central.data(),1,central.size(),o);std::fwrite(end.data(),1,end.size(),o);
    const bool ok=std::fclose(o)==0;
    std::printf("%s: %zu pictures made DXT, %zu files in all, %.1f MB -> %.1f MB\n",out.c_str(),encoded.load(),entries.size(),
        double(zip.size())/1e6,double(offset+central.size()+end.size())/1e6);
    return ok?0:1;
}
