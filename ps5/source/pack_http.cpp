// Port (enhancements/pack_download.hpp): DOWNLOAD PACK's HTTPS transfers through the console's
// own HTTP library (libSceHttp2 on the PS5, libSceHttp on the PS4: system certificates,
// redirects followed by the library).
#include "pack_http.hpp"
#include "enhancements/pack_download.hpp"
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <string>
#include <vector>

#if !defined(OR2_PS5_HOST_TEST)   // the host build: no transfers (DOWNLOAD PACK reads "Not Available")
extern "C" {
int sceNetInit();
int sceNetPoolCreate(const char*,int,int);
int sceSslInit(std::size_t);
#if defined(OR2_PS4)
int sceHttpInit(int,int,std::size_t);
int sceHttpCreateTemplate(int,const char*,int,int);
int sceHttpDeleteTemplate(int);
int sceHttpCreateConnectionWithURL(int,const char*,bool);
int sceHttpDeleteConnection(int);
int sceHttpCreateRequestWithURL(int,int,const char*,std::uint64_t);
int sceHttpDeleteRequest(int);
int sceHttpSendRequest(int,const void*,std::size_t);
int sceHttpGetStatusCode(int,int*);
int sceHttpGetResponseContentLength(int,int*,std::size_t*);
int sceHttpReadData(int,void*,std::uint32_t);
int sceHttpSetAutoRedirect(int,int);
#else
int sceHttp2Init(int,int,std::size_t,int);
int sceHttp2CreateTemplate(int,const char*,int,int);
int sceHttp2DeleteTemplate(int);
int sceHttp2CreateRequestWithURL(int,const char*,const char*,std::uint64_t);
int sceHttp2DeleteRequest(int);
int sceHttp2SendRequest(int,const void*,std::size_t);
int sceHttp2GetStatusCode(int,int*);
int sceHttp2GetResponseContentLength(int,int*,std::uint64_t*);
int sceHttp2ReadData(int,void*,std::size_t);
int sceHttp2SetAutoRedirect(int,int);
#endif
}

namespace outrun::ps5 {
namespace {
std::string code(const char* what,int r){char t[64];std::snprintf(t,sizeof t,"%s failed (0x%08X)",what,unsigned(r));return t;}
// The libraries' context, made at the first download and kept (the samples' sizes).
int context(std::string& error){
    static std::mutex m;static int http=-1;static std::string failed;
    std::lock_guard<std::mutex> g(m);
    if(http>=0)return http;
    if(!failed.empty()){error=failed;return -1;}
    sceNetInit();   // already up for the LAN layer: its error is ignored
    const int pool=sceNetPoolCreate("or2_pack_http",32*1024,0);
    if(pool<0){error=failed=code("sceNetPoolCreate",pool);return -1;}
    const int ssl=sceSslInit(256*1024);
    if(ssl<0){error=failed=code("sceSslInit",ssl);return -1;}
#if defined(OR2_PS4)
    http=sceHttpInit(pool,ssl,256*1024);
#else
    http=sceHttp2Init(pool,ssl,256*1024,1);
#endif
    if(http<0){error=failed=code("HTTP init",http);http=-1;}
    return http;
}
bool get(const std::string& url,const enhancements::PackHttpSink& sink,std::string& error){
    const int http=context(error);if(http<0)return false;
#if defined(OR2_PS4)
    const int tmpl=sceHttpCreateTemplate(http,"OutRun2006-port",2,1);   // HTTP/1.1, auto proxy
    if(tmpl<0){error=code("template",tmpl);return false;}
    sceHttpSetAutoRedirect(tmpl,1);
    const int conn=sceHttpCreateConnectionWithURL(tmpl,url.c_str(),true);
    if(conn<0){sceHttpDeleteTemplate(tmpl);error=code("connection",conn);return false;}
    const int req=sceHttpCreateRequestWithURL(conn,0,url.c_str(),0);   // 0: GET
    struct Close { int t,c,r;~Close(){if(r>=0)sceHttpDeleteRequest(r);sceHttpDeleteConnection(c);sceHttpDeleteTemplate(t);} } close{tmpl,conn,req};
    if(req<0){error=code("request",req);return false;}
    if(const int r=sceHttpSendRequest(req,nullptr,0);r<0){error=code("download (no network?)",r);return false;}
    int status=0;sceHttpGetStatusCode(req,&status);
    int known=0;std::size_t length=0;const std::uint64_t total=sceHttpGetResponseContentLength(req,&known,&length)>=0&&known==0?length:0;   // result 0: a Content-Length
    const auto read=[&](void* p,std::size_t n){return sceHttpReadData(req,p,std::uint32_t(n));};
#else
    const int tmpl=sceHttp2CreateTemplate(http,"OutRun2006-port",3,1);   // as the SDK's http2_get sample
    if(tmpl<0){error=code("template",tmpl);return false;}
    sceHttp2SetAutoRedirect(tmpl,1);
    const int req=sceHttp2CreateRequestWithURL(tmpl,"GET",url.c_str(),0);
    struct Close { int t,r;~Close(){if(r>=0)sceHttp2DeleteRequest(r);sceHttp2DeleteTemplate(t);} } close{tmpl,req};
    if(req<0){error=code("request",req);return false;}
    if(const int r=sceHttp2SendRequest(req,nullptr,0);r<0){error=code("download (no network?)",r);return false;}
    int status=0;sceHttp2GetStatusCode(req,&status);
    int known=0;std::uint64_t length=0;const std::uint64_t total=sceHttp2GetResponseContentLength(req,&known,&length)>=0&&known==0?length:0;   // result 0: a Content-Length
    const auto read=[&](void* p,std::size_t n){return sceHttp2ReadData(req,p,n);};
#endif
    if(status!=200){error="HTTP "+std::to_string(status);return false;}
    std::vector<std::uint8_t> buffer(1u<<20);std::uint64_t got=0;   // 1 MiB reads: fewer library calls per pack
    for(;;){
        const int n=read(buffer.data(),buffer.size());
        if(n<0){error=code("download",n);return false;}
        if(n==0)break;
        got+=std::uint64_t(n);
        if(!sink(buffer.data(),std::size_t(n),total)){error="stopped";return false;}
    }
    if(total&&got!=total){error="download cut short";return false;}
    return true;
}
}
void pack_http_install(){enhancements::pack_download_set_http(&get);}
}
#else
namespace outrun::ps5 { void pack_http_install(){} }
#endif
