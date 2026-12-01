// Port (enhancements/pack_download.hpp): DOWNLOAD PACK's HTTPS transfers through the console's
// own HTTP library (SceHttp over SceSsl: system certificates, redirects followed by the library).
#include "pack_http.hpp"
#include "enhancements/pack_download.hpp"
#include <psp2/net/http.h>
#include <psp2/net/net.h>
#include <psp2/net/netctl.h>
#include <psp2/sysmodule.h>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <string>
#include <vector>

extern "C" int sceSslInit(unsigned pool_size);

namespace outrun::vita_runtime {
namespace {
std::string code(const char* what,int r){char t[64];std::snprintf(t,sizeof t,"%s failed (0x%08X)",what,unsigned(r));return t;}
// The modules and libraries, set up at the first download and kept (the SDK samples' sizes).
bool ready(std::string& error){
    static std::mutex m;static int state=0;static std::string failed;   // 0 untried, 1 up, -1 failed
    std::lock_guard<std::mutex> g(m);
    if(state){if(state<0)error=failed;return state>0;}
    state=-1;
    for(const auto module:{SCE_SYSMODULE_NET,SCE_SYSMODULE_SSL,SCE_SYSMODULE_HTTPS})
        if(const int r=sceSysmoduleLoadModule(module);r<0){error=failed=code("module",r);return false;}
    if(sceNetShowNetstat()<0){   // the network library not up yet
        static constexpr int PoolSize=1<<20;static void* pool=std::malloc(PoolSize);
        SceNetInitParam p{};p.memory=pool;p.size=PoolSize;p.flags=0;
        if(const int r=sceNetInit(&p);r<0){error=failed=code("sceNetInit",r);return false;}
    }
    sceNetCtlInit();   // already up for the LAN layer: its error is ignored
    if(const int r=sceSslInit(300*1024);r<0){error=failed=code("sceSslInit",r);return false;}
    if(const int r=sceHttpInit(1<<20);r<0){error=failed=code("sceHttpInit",r);return false;}
    state=1;return true;
}
bool get(const std::string& url,const enhancements::PackHttpSink& sink,std::string& error){
    if(!ready(error))return false;
    const int tmpl=sceHttpCreateTemplate("OutRun2006-port",SCE_HTTP_VERSION_1_1,SCE_TRUE);
    if(tmpl<0){error=code("template",tmpl);return false;}
    sceHttpSetAutoRedirect(tmpl,1);
    const int conn=sceHttpCreateConnectionWithURL(tmpl,url.c_str(),SCE_TRUE);
    if(conn<0){sceHttpDeleteTemplate(tmpl);error=code("connection",conn);return false;}
    const int req=sceHttpCreateRequestWithURL(conn,SCE_HTTP_METHOD_GET,url.c_str(),0);
    struct Close { int t,c,r;~Close(){if(r>=0)sceHttpDeleteRequest(r);sceHttpDeleteConnection(c);sceHttpDeleteTemplate(t);} } close{tmpl,conn,req};
    if(req<0){error=code("request",req);return false;}
    if(const int r=sceHttpSendRequest(req,nullptr,0);r<0){error=code("download (no network?)",r);return false;}
    int status=0;sceHttpGetStatusCode(req,&status);
    if(status!=200){error="HTTP "+std::to_string(status);return false;}
    unsigned long long length=0;const std::uint64_t total=sceHttpGetResponseContentLength(req,&length)>=0?length:0;
    std::vector<std::uint8_t> buffer(1u<<16);std::uint64_t got=0;
    for(;;){
        const int n=sceHttpReadData(req,buffer.data(),unsigned(buffer.size()));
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
