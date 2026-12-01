// Port (enhancements/pack_download.hpp): DOWNLOAD PACK's HTTPS transfers through the system's
// libcurl, loaded when the first one starts (no build dependency: without it a download fails
// with "libcurl not found").
#include "pack_http.hpp"
#include "enhancements/pack_download.hpp"
#include <dlfcn.h>
#include <cstdint>
#include <string>

namespace outrun::linux_runtime {
namespace {
// The few libcurl entry points used (curl/curl.h's values, stable since libcurl 7).
using CURL=void;
constexpr int CURLOPT_URL=10002,CURLOPT_FOLLOWLOCATION=52,CURLOPT_WRITEFUNCTION=20011,CURLOPT_WRITEDATA=10001,
              CURLOPT_USERAGENT=10018,CURLOPT_FAILONERROR=45,CURLOPT_CONNECTTIMEOUT=78,CURLOPT_LOW_SPEED_LIMIT=19,
              CURLOPT_LOW_SPEED_TIME=20,CURLOPT_NOSIGNAL=99,CURLOPT_MAXREDIRS=68;
constexpr int CURLINFO_RESPONSE_CODE=0x200002,CURLINFO_CONTENT_LENGTH_DOWNLOAD_T=0x600000+15;
struct Curl {
    void* lib{};
    CURL* (*easy_init)(){};
    int (*easy_setopt)(CURL*,int,...){};
    int (*easy_perform)(CURL*){};
    int (*easy_getinfo)(CURL*,int,...){};
    void (*easy_cleanup)(CURL*){};
    const char* (*easy_strerror)(int){};
    bool load(){
        if(lib)return true;
        for(const char* n:{"libcurl.so.4","libcurl-gnutls.so.4","libcurl.so"})if((lib=dlopen(n,RTLD_NOW|RTLD_LOCAL)))break;
        if(!lib)return false;
        easy_init=reinterpret_cast<decltype(easy_init)>(dlsym(lib,"curl_easy_init"));
        easy_setopt=reinterpret_cast<decltype(easy_setopt)>(dlsym(lib,"curl_easy_setopt"));
        easy_perform=reinterpret_cast<decltype(easy_perform)>(dlsym(lib,"curl_easy_perform"));
        easy_getinfo=reinterpret_cast<decltype(easy_getinfo)>(dlsym(lib,"curl_easy_getinfo"));
        easy_cleanup=reinterpret_cast<decltype(easy_cleanup)>(dlsym(lib,"curl_easy_cleanup"));
        easy_strerror=reinterpret_cast<decltype(easy_strerror)>(dlsym(lib,"curl_easy_strerror"));
        if(easy_init&&easy_setopt&&easy_perform&&easy_getinfo&&easy_cleanup&&easy_strerror)return true;
        dlclose(lib);lib=nullptr;return false;
    }
};
Curl& curl(){static Curl c;return c;}
struct Transfer { CURL* handle;const enhancements::PackHttpSink* sink;std::int64_t total{-1};bool stopped{}; };
std::size_t write(char* data,std::size_t size,std::size_t n,void* user){
    auto& t=*static_cast<Transfer*>(user);auto& c=curl();
    if(t.total<0){std::int64_t length=-1;c.easy_getinfo(t.handle,CURLINFO_CONTENT_LENGTH_DOWNLOAD_T,&length);t.total=length>0?length:0;}
    if(!(*t.sink)(reinterpret_cast<const std::uint8_t*>(data),size*n,std::uint64_t(t.total))){t.stopped=true;return 0;}
    return size*n;
}
bool get(const std::string& url,const enhancements::PackHttpSink& sink,std::string& error){
    auto& c=curl();
    if(!c.load()){error="libcurl not found";return false;}
    CURL* h=c.easy_init();if(!h){error="curl_easy_init failed";return false;}
    Transfer t{h,&sink};
    c.easy_setopt(h,CURLOPT_URL,url.c_str());
    c.easy_setopt(h,CURLOPT_FOLLOWLOCATION,1L);c.easy_setopt(h,CURLOPT_MAXREDIRS,10L);
    c.easy_setopt(h,CURLOPT_FAILONERROR,1L);c.easy_setopt(h,CURLOPT_NOSIGNAL,1L);
    c.easy_setopt(h,CURLOPT_USERAGENT,"OutRun2006-port");
    c.easy_setopt(h,CURLOPT_CONNECTTIMEOUT,15L);c.easy_setopt(h,CURLOPT_LOW_SPEED_LIMIT,1L);c.easy_setopt(h,CURLOPT_LOW_SPEED_TIME,60L);
    c.easy_setopt(h,CURLOPT_WRITEFUNCTION,&write);c.easy_setopt(h,CURLOPT_WRITEDATA,&t);
    const int r=c.easy_perform(h);
    long status=0;c.easy_getinfo(h,CURLINFO_RESPONSE_CODE,&status);
    c.easy_cleanup(h);
    if(t.stopped){error="stopped";return false;}
    if(r!=0){error=status>=400?"HTTP "+std::to_string(status):std::string(c.easy_strerror(r));return false;}
    if(status!=200){error="HTTP "+std::to_string(status);return false;}
    return true;
}
}
void pack_http_install(){enhancements::pack_download_set_http(&get);}
}
