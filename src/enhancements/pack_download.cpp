#include "enhancements/pack_download.hpp"
#include "enhancements/texture_packs.hpp"   // texture_packs_names / texture_packs_refresh_names
#include "enhancements/tweaks.hpp"          // tweaks_options_path
#include "enhancements/video.hpp"           // write_options: hd_pack
#include "enhancements/arcade_models.hpp"   // arcade_apply_worker_setup
#include <chrono>
#include <algorithm>
#include <atomic>
#include <deque>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <functional>
#include <fstream>
#include <iterator>
#include <mutex>
#include <thread>
#include <zlib.h>
#if !defined(_WIN32)
#include <fcntl.h>
#include <unistd.h>
#endif

namespace outrun::enhancements {
namespace {
namespace fs=std::filesystem;
std::string trim(const std::string& s){
    const auto a=s.find_first_not_of(" \t\r\n");if(a==std::string::npos)return {};
    return s.substr(a,s.find_last_not_of(" \t\r\n")-a+1);
}
std::string lower(std::string s){for(auto& c:s)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return s;}
std::uint32_t le16(const std::uint8_t* p){return std::uint32_t(p[0])|std::uint32_t(p[1])<<8;}
std::uint32_t le32(const std::uint8_t* p){return le16(p)|le16(p+2)<<16;}
// A file read and written in large blocks: read(2) / pread / write(2) where there are; not stdio,
// whose unbuffered FreeBSD-style streams (the PS5's libc) make a system call per byte (texture_packs.cpp
// read_whole_file: 8 MiB took 19.6 s; HD GUI's unpack took over 10 minutes, r4dius 2026-11-05).
struct RawFile {
#if defined(_WIN32)
    std::FILE* f{};
    bool open_read(const std::string& p){f=std::fopen(p.c_str(),"rb");return f;}
    bool open_write(const std::string& p){f=std::fopen(p.c_str(),"wb");if(f)std::setvbuf(f,nullptr,_IOFBF,1u<<20);return f;}
    bool read_at(std::uint64_t at,void* out,std::size_t n){
        if(_fseeki64(f,std::int64_t(at),SEEK_SET))return false;
        for(std::size_t done=0;done<n;){const auto got=std::fread(static_cast<std::uint8_t*>(out)+done,1,std::min<std::size_t>(n-done,8u<<20),f);
            if(!got)return false;done+=got;}
        return true;}
    bool write(const void* p,std::size_t n){return std::fwrite(p,1,n,f)==n;}
    ~RawFile(){if(f)std::fclose(f);}
#else
    int fd=-1;
    bool open_read(const std::string& p){fd=::open(p.c_str(),O_RDONLY);return fd>=0;}
    bool open_write(const std::string& p){fd=::open(p.c_str(),O_WRONLY|O_CREAT|O_TRUNC,0644);return fd>=0;}
    bool read_at(std::uint64_t at,void* out,std::size_t n){
        for(std::size_t done=0;done<n;){const auto got=::pread(fd,static_cast<std::uint8_t*>(out)+done,std::min<std::size_t>(n-done,8u<<20),off_t(at+done));
            if(got<=0)return false;done+=std::size_t(got);}
        return true;}
    bool write(const void* p,std::size_t n){
        for(std::size_t done=0;done<n;){const auto put=::write(fd,static_cast<const std::uint8_t*>(p)+done,std::min<std::size_t>(n-done,8u<<20));
            if(put<=0)return false;done+=std::size_t(put);}
        return true;}
    ~RawFile(){if(fd>=0)::close(fd);}
#endif
};
// A zip entry's name as a path inside the pack: '/' separators, nothing outside the folder.
bool safe_name(std::string& n){
    std::replace(n.begin(),n.end(),'\\','/');
    if(n.empty()||n[0]=='/'||n.find(':')!=std::string::npos)return false;
    std::size_t p=0;
    while(p<=n.size()){const auto e=std::min(n.find('/',p),n.size());if(n.compare(p,e-p,"..")==0&&e-p==2)return false;p=e+1;}
    return true;
}
}

bool pack_zip_list(const std::string& zip,std::vector<PackZipEntry>& entries,std::string& error){
    entries.clear();
    RawFile f;if(!f.open_read(zip)){error="cannot open "+zip;return false;}
    std::error_code ec;const auto size=fs::file_size(zip,ec);
    if(ec||size<22){error="not a zip file";return false;}
    // The end of central directory record, within the last 64 KiB (its comment).
    const std::size_t tail=std::size_t(std::min<std::uint64_t>(size,65557));
    std::vector<std::uint8_t> t(tail);
    if(!f.read_at(size-tail,t.data(),tail)){error="cannot read "+zip;return false;}
    std::size_t eocd=std::string::npos;
    for(std::size_t i=tail-22;i+1>0;--i)if(le32(&t[i])==0x06054b50u){eocd=i;break;}
    if(eocd==std::string::npos){error="not a zip file (7z / rar are not supported)";return false;}
    const std::uint32_t count=le16(&t[eocd+10]),cd_size=le32(&t[eocd+12]),cd_at=le32(&t[eocd+16]);
    if(count==0xffffu||cd_at==0xffffffffu){error="zip64 is not supported";return false;}
    std::vector<std::uint8_t> cd(cd_size);
    if(!f.read_at(cd_at,cd.data(),cd.size())){error="damaged zip";return false;}
    for(std::size_t p=0,i=0;i<count;++i){
        if(p+46>cd.size()||le32(&cd[p])!=0x02014b50u){error="damaged zip";return false;}
        PackZipEntry e;e.method=le16(&cd[p+10]);e.crc=le32(&cd[p+16]);e.packed=le32(&cd[p+20]);e.size=le32(&cd[p+24]);
        const std::size_t n=le16(&cd[p+28]),x=le16(&cd[p+30]),c=le16(&cd[p+32]);e.local=le32(&cd[p+42]);
        if(p+46+n>cd.size()){error="damaged zip";return false;}
        e.name.assign(reinterpret_cast<const char*>(&cd[p+46]),n);
        if(!safe_name(e.name)){error="unsafe name in the zip: "+e.name;return false;}
        p+=46+n+x+c;
        if(e.name.back()=='/')continue;
        if(e.method!=0&&e.method!=8){error="unsupported compression in "+e.name;return false;}
        entries.push_back(std::move(e));
    }
    return true;
}
std::vector<std::uint8_t> pack_zip_read(const std::string& zip,const PackZipEntry& e){
    std::vector<std::uint8_t> in,out;
    RawFile f;std::uint8_t h[30];
    if(!f.open_read(zip)||!f.read_at(e.local,h,30)||le32(h)!=0x04034b50u)return {};
    in.resize(e.packed);
    if(e.packed&&!f.read_at(std::uint64_t(e.local)+30+le16(h+26)+le16(h+28),in.data(),in.size()))return {};
    if(e.method==0)out.swap(in);
    else{
        out.resize(e.size);
        z_stream z{};if(inflateInit2(&z,-MAX_WBITS)!=Z_OK)return {};
        z.next_in=in.data();z.avail_in=uInt(in.size());z.next_out=out.data();z.avail_out=uInt(out.size());
        const int status=inflate(&z,Z_FINISH);const auto made=z.total_out;inflateEnd(&z);
        if(status!=Z_STREAM_END||made!=e.size)return {};
    }
    if(out.size()!=e.size||std::uint32_t(crc32(0,out.data(),uInt(out.size())))!=e.crc)return {};
    return out;
}
bool pack_unzip(const std::string& zip,const std::string& dir,std::string& error,const std::function<void(std::size_t,std::size_t)>& progress){
    std::vector<PackZipEntry> entries;
    if(!pack_zip_list(zip,entries,error))return false;
    std::string top=pack_zip_top(entries);
    std::uint64_t total=0,done=0;for(const auto& e:entries)total+=e.size;
    std::error_code ec;
    for(const auto& e:entries){
        const auto out=pack_zip_read(zip,e);
        if(out.size()!=e.size){error="damaged data in "+e.name;return false;}
        const std::string path=dir+"/"+e.name.substr(top.size());
        fs::create_directories(fs::path(path).parent_path(),ec);
        {RawFile o;if(!o.open_write(path)||!o.write(out.data(),out.size())){error="cannot write "+path+" (disk full?)";return false;}}
        done+=e.size;if(progress)progress(std::size_t(done>>10),std::size_t(total>>10));
    }
    return true;
}
std::string pack_zip_top(const std::vector<PackZipEntry>& entries){
    // One folder holding everything ("My Pack/textures/load/..."): taken off, but textures/ and
    // load/ themselves (texture_packs.hpp finds those).
    std::string top;
    for(const auto& e:entries){
        const auto s=e.name.find('/');const std::string first=s==std::string::npos?std::string():e.name.substr(0,s+1);
        if(&e==&entries.front())top=first;else if(first!=top){top.clear();break;}
    }
    if(lower(top)=="textures/"||lower(top)=="load/")top.clear();
    return top;
}

bool pack_same(const std::string& a,const std::string& b){
    const auto base=[](const std::string& n){auto l=lower(n);if(const auto by=l.find(" by ");by!=std::string::npos)l.resize(by);return l;};
    return base(a)==base(b);
}
std::vector<PackListEntry> pack_list_parse(const std::string& text){
    std::vector<PackListEntry> out;std::size_t p=0;
    while(p<text.size()){
        auto e=text.find('\n',p);if(e==std::string::npos)e=text.size();
        const auto line=trim(text.substr(p,e-p));p=e+1;
        if(line.empty()||line[0]=='#')continue;
        const auto eq=line.find('=');if(eq==std::string::npos)continue;
        PackListEntry entry{trim(line.substr(0,eq)),trim(line.substr(eq+1))};
        const auto& n=entry.name;
        if(n.empty()||n=="."||n==".."||lower(n)=="off"||lower(n)=="load"||n.find_first_of("/\\:")!=std::string::npos||entry.url.empty())continue;
        out.push_back(std::move(entry));
    }
    return out;
}
const char* pack_list_default(){
    return "# HD packs offered by ENHANCEMENTS > GRAPHICS > HD PACK (\"<name> (download)\"), each downloaded\n"
           "# into packs/<name>/ and then chosen. One \"name = url\" line each: an https link to a .zip, or\n"
           "# github:owner/repo for the first .zip of that repository's latest release.\n"
           "# The packs of the OutRun2006Tweaks texture pack thread (github.com/emoose/OutRun2006Tweaks/issues/20).\n"
           "# Each one replaces the same menu / HUD textures in its own style: HD PACK uses one at a time.\n"
           "HD GUI by envido32 = github:envido32/OR2006Sprites\n"
           "Sprite Fixes by thegreatprophetzarquon = https://gamebanana.com/dl/1415609\n";
}

#if OR2_ENHANCEMENTS
namespace {
PackHttpGet g_http{};
std::string home(){
    const auto& options=tweaks_options_path();const auto slash=options.find_last_of("/\\");
    return slash==std::string::npos?std::string("."):options.substr(0,slash);
}
std::vector<PackListEntry> g_list;bool g_listed{};
// The transfer's state, shared with its thread.
struct Download {
    std::mutex m;std::thread worker;
    bool busy{},done{},ok{};
    std::string name,error;
    std::atomic<std::uint64_t> got{0},total{0};
    bool unpacking{};
};
Download& download(){static auto* d=new Download;return *d;}   // never destroyed: the worker may still run at exit
std::string g_result;   // "Download failed" for the last one, until the next step on the row
void load_list(){
    if(g_listed)return;
    g_listed=true;
    const std::string path=home()+"/hd_packs.txt";
    std::string text;
    {std::ifstream in(path,std::ios::binary);if(in)text.assign(std::istreambuf_iterator<char>(in),{});}
    if(text.empty()){
        text=pack_list_default();
        std::ofstream o(path,std::ios::binary|std::ios::trunc);o<<text;
    }
    g_list=pack_list_parse(text);
}
std::vector<const PackListEntry*> missing(){
    load_list();
    std::vector<const PackListEntry*> out;const auto& have=texture_packs_names();
    for(const auto& e:g_list)
        if(std::none_of(have.begin(),have.end(),[&](const std::string& h){return pack_same(h,e.name);}))out.push_back(&e);
    return out;
}
bool get_text(const std::string& url,std::string& out,std::string& error){
    out.clear();
    return g_http(url,[&](const std::uint8_t* d,std::size_t n,std::uint64_t){out.append(reinterpret_cast<const char*>(d),n);return out.size()<(8u<<20);},error);
}
// github:owner/repo: the latest release's first .zip asset.
bool resolve(std::string& url,std::string& error){
    if(url.rfind("github:",0)!=0)return true;
    std::string body;
    if(!get_text("https://api.github.com/repos/"+url.substr(7)+"/releases/latest",body,error))return false;
    static constexpr const char Key[]="\"browser_download_url\"";
    for(std::size_t p=body.find(Key);p!=std::string::npos;p=body.find(Key,p+1)){
        const auto a=body.find('"',body.find(':',p+sizeof Key-1)+1);if(a==std::string::npos)break;
        const auto b=body.find('"',a+1);if(b==std::string::npos)break;
        const auto link=body.substr(a+1,b-a-1);
        if(link.size()>4&&lower(link.substr(link.size()-4))==".zip"){url=link;return true;}
    }
    error="no .zip in the latest release";return false;
}
void run(Download& d,std::string name,std::string url){
    const std::string packs=home()+"/packs",zip=packs+"/"+name+".tmp.zip",final_zip=packs+"/"+name+".zip";
    std::string error;bool ok=false;std::error_code ec;
    arcade_apply_worker_setup();   // the platform's background priority / core (the arcade worker's): no stutter in the game
    const auto t0=std::chrono::steady_clock::now();
    fs::create_directories(packs,ec);
    if(resolve(url,error)){
        if(RawFile f;!f.open_write(zip))error="cannot write "+zip;
        else{   // closed at this block's end: written out before it is checked
            bool written=true;std::vector<std::uint8_t> block;block.reserve(4u<<20);   // written in 4 MiB blocks
            ok=g_http(url,[&](const std::uint8_t* p,std::size_t n,std::uint64_t total){
                d.total=total;block.insert(block.end(),p,p+n);d.got+=n;
                if(block.size()>=(4u<<20)){if(!f.write(block.data(),block.size())){written=false;return false;}block.clear();}
                return true;},error);
            if(ok&&!block.empty()&&!f.write(block.data(),block.size()))written=false;
            if(!written){ok=false;error="cannot write "+zip+" (disk full?)";}
        }
        if(ok){   // the pack is the zip itself (texture_packs.hpp reads its entries): checked, then named
            std::fprintf(stderr,"[pack_download] %s: %llu KiB downloaded in %.1f s\n",name.c_str(),(unsigned long long)(d.got.load()>>10),
                std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count());
            std::vector<PackZipEntry> entries;
            ok=pack_zip_list(zip,entries,error);
            if(ok){fs::rename(zip,final_zip,ec);if(ec){ok=false;error="cannot rename "+zip+": "+ec.message();}}
        }
    }
    if(!ok)fs::remove(zip,ec);
    std::fprintf(stderr,"[pack_download] %s: %s\n",name.c_str(),ok?"installed":error.c_str());
    std::lock_guard<std::mutex> g(d.m);d.done=true;d.ok=ok;d.error=error;
}
}
void pack_download_set_http(PackHttpGet get){g_http=get;}
std::vector<std::string> pack_download_missing(){
    std::vector<std::string> v;
    if(g_http)for(const auto* e:missing())v.push_back(e->name);
    return v;
}
std::vector<std::string> pack_download_listed(){
    load_list();
    std::vector<std::string> v;for(const auto& e:g_list)v.push_back(e.name);
    return v;
}
std::string pack_download_status(){
    auto& d=download();std::lock_guard<std::mutex> g(d.m);
    if(!d.busy)return g_result;
    if(d.unpacking){const auto total=d.total.load();return d.name+" Unpacking"+(total?" "+std::to_string(unsigned(d.got.load()*100/total))+"%":std::string());}
    const auto total=d.total.load(),got=d.got.load();
    if(!got)return d.name+" Connecting";
    return d.name+" "+(total?std::to_string(unsigned(got*100/total))+"%":std::to_string(unsigned(got>>20))+" MB");
}
bool pack_download_busy(){auto& d=download();std::lock_guard<std::mutex> g(d.m);return d.busy;}
void pack_download_clear_result(){g_result.clear();}
namespace { std::deque<std::string> g_queue; }   // packs asked for during a download, in order (game thread)
bool pack_download_queued(const std::string& name){return std::find(g_queue.begin(),g_queue.end(),name)!=g_queue.end();}
bool pack_download_start(const std::string& name){
    auto& d=download();
    if(!g_http)return false;
    load_list();
    const auto it=std::find_if(g_list.begin(),g_list.end(),[&](const PackListEntry& e){return e.name==name;});
    if(it==g_list.end())return false;
    {std::lock_guard<std::mutex> g(d.m);
     if(d.busy){   // one at a time: the others wait their turn (pack_download_poll)
         if(d.name==name||pack_download_queued(name))return false;
         g_queue.push_back(name);return true;}}
    g_result.clear();
    if(d.worker.joinable())d.worker.join();
    {std::lock_guard<std::mutex> g(d.m);d.busy=true;d.done=d.ok=d.unpacking=false;d.name=it->name;d.error.clear();}
    d.got=0;d.total=0;
    d.worker=std::thread([&d,name=it->name,url=it->url]{run(d,name,url);});
    return true;
}
namespace {
std::uint32_t g_icon_tokens[3]{};
// Coverage of a pixel by a thick segment (distance from its centre).
float segment(float px,float py,float ax,float ay,float bx,float by,float half){
    const float dx=bx-ax,dy=by-ay,t=std::clamp(((px-ax)*dx+(py-ay)*dy)/(dx*dx+dy*dy),0.f,1.f);
    const float ex=px-(ax+t*dx),ey=py-(ay+t*dy);
    return ex*ex+ey*ey<=half*half?1.f:0.f;
}
bool inside_triangle(float px,float py,float ax,float ay,float bx,float by,float cx,float cy){
    const auto side=[&](float x0,float y0,float x1,float y1){return (px-x1)*(y0-y1)-(x0-x1)*(py-y1);};
    const float d1=side(ax,ay,bx,by),d2=side(bx,by,cx,cy),d3=side(cx,cy,ax,ay);
    return !((d1<0||d2<0||d3<0)&&(d1>0||d2>0||d3>0));
}
}
std::vector<std::uint8_t> pack_icon_dds(int icon){
    if(icon!=1&&icon!=2)return {};
    constexpr std::uint32_t N=32,S=4;   // 4x4 samples a pixel
    std::vector<std::uint8_t> d(128+N*N*4,0);
    const auto put=[&](std::size_t at,std::uint32_t v){std::memcpy(d.data()+at,&v,4);};
    std::memcpy(d.data(),"DDS ",4);put(4,124);put(8,0x100f);put(12,N);put(16,N);put(20,N*4);
    put(76,32);put(80,0x41);put(88,32);put(92,0x00ff0000u);put(96,0x0000ff00u);put(100,0x000000ffu);put(104,0xff000000u);put(108,0x1000);
    for(std::uint32_t y=0;y<N;++y)for(std::uint32_t x=0;x<N;++x){
        float cover=0;
        for(std::uint32_t sy=0;sy<S;++sy)for(std::uint32_t sx=0;sx<S;++sx){
            const float px=float(x)+(float(sx)+.5f)/S,py=float(y)+(float(sy)+.5f)/S;
            float in=0;
            // Both inked from texel row 4 to 27: a text row's height at the window's scale (settings_rows.cpp).
            if(icon==1)in=std::max(segment(px,py,5,16.6f,12,24.6f,2.4f),segment(px,py,12,24.6f,27,6.4f,2.4f));
            else in=std::max(segment(px,py,16,6.4f,16,18,2.4f),inside_triangle(px,py,7,15,25,15,16,27)?1.f:0.f);   // the check's stroke
            cover+=in;
        }
        const auto a=std::uint8_t(cover*255.f/float(S*S)+.5f);
        const std::size_t at=128+(std::size_t(N-1-y)*N+x)*4;   // the PC's row order: the bottom row first
        d[at]=d[at+1]=d[at+2]=255;d[at+3]=a;
    }
    return d;
}
void set_pack_icon_token(int icon,std::uint32_t token){if(icon==1||icon==2)g_icon_tokens[icon]=token;}
std::uint32_t pack_icon_token(int icon){return icon==1||icon==2?g_icon_tokens[icon]:0;}
void pack_download_poll(){
    auto& d=download();std::string name;
    {std::lock_guard<std::mutex> g(d.m);if(!d.busy||!d.done)return;d.busy=false;g_result=d.ok?std::string():"Download failed";name=d.name;}
    d.worker.join();
    if(d.ok)texture_packs_refresh_names();   // HD PACK lists it
    while(!g_queue.empty()){   // the next one asked for
        const auto next=g_queue.front();g_queue.pop_front();
        if(pack_download_start(next))return;
    }
    if(!d.ok)return;
    // The last download of the queue is taken at once (one switch, not one per pack).
    texture_packs_select(name);
    if(const auto& options=tweaks_options_path();!options.empty())write_options(options,{{"hd_pack",name}});
}
#endif
}
