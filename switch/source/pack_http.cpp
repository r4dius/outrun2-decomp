// Port (enhancements/pack_download.hpp): DOWNLOAD PACK's HTTPS transfers through the console's
// own ssl service (libnx: system certificates, host name checked) over a BSD socket, with the
// shared HTTP client (enhancements/pack_http_client.hpp).
#include "pack_http.hpp"
#include "enhancements/pack_http_client.hpp"
#include <switch.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
#include <mutex>
#include <string>

namespace outrun::switch_runtime {
namespace {
std::mutex g_ssl_mutex;int g_ssl_state=0;   // 0 untried, 1 up, -1 failed
bool ssl_ready(std::string& error){
    auto& m=g_ssl_mutex;auto& state=g_ssl_state;
    std::lock_guard<std::mutex> g(m);
    if(!state)state=R_SUCCEEDED(sslInitialize(3))?1:-1;
    if(state<0)error="ssl service unavailable";
    return state>0;
}
struct Stream final:enhancements::PackTlsStream {
    SslContext context{};SslConnection connection{};bool has_context{},has_connection{};int socket_fd=-1;
    ~Stream() override{
        if(has_connection){
            const int fd=socketSslConnectionGetSocketDescriptor(&connection);
            sslConnectionClose(&connection);
            if(fd>=0)close(fd);
        }
        if(has_context)sslContextClose(&context);
        if(socket_fd>=0)close(socket_fd);
    }
    bool write(const void* data,std::size_t size) override{
        const auto* p=static_cast<const std::uint8_t*>(data);
        while(size){u32 n=0;if(R_FAILED(sslConnectionWrite(&connection,p,u32(size),&n))||!n)return false;p+=n;size-=n;}
        return true;
    }
    long read(void* data,std::size_t size) override{
        // A failed read is the end: the peer closes the connection after the body (Connection: close);
        // a body cut short is caught by its length (pack_http_client.cpp).
        u32 n=0;if(R_FAILED(sslConnectionRead(&connection,data,u32(size),&n)))return 0;
        return long(n);
    }
};
std::unique_ptr<enhancements::PackTlsStream> connect(const std::string& host,unsigned port,std::string& error){
    if(!ssl_ready(error))return nullptr;
    addrinfo hints{};hints.ai_family=AF_INET;hints.ai_socktype=SOCK_STREAM;addrinfo* found=nullptr;
    if(getaddrinfo(host.c_str(),std::to_string(port).c_str(),&hints,&found)||!found){error="cannot find "+host+" (no network?)";return nullptr;}
    auto s=std::make_unique<Stream>();
    for(auto* a=found;a;a=a->ai_next){
        const int fd=socket(a->ai_family,a->ai_socktype,a->ai_protocol);if(fd<0)continue;
        if(::connect(fd,a->ai_addr,a->ai_addrlen)==0){s->socket_fd=fd;break;}
        close(fd);
    }
    freeaddrinfo(found);
    if(s->socket_fd<0){error="cannot connect to "+host;return nullptr;}
    if(R_FAILED(sslCreateContext(&s->context,SslVersion_Auto))){error="ssl context failed";return nullptr;}
    s->has_context=true;
    if(R_FAILED(sslContextCreateConnection(&s->context,&s->connection))){error="ssl connection failed";return nullptr;}
    s->has_connection=true;
    // The socket now belongs to the ssl service (closed with the connection).
    const int fd=s->socket_fd;s->socket_fd=-1;
    if(socketSslConnectionSetSocketDescriptor(&s->connection,fd)<0&&errno!=ENOENT){close(fd);error="ssl socket failed";return nullptr;}
    if(R_FAILED(sslConnectionSetHostName(&s->connection,host.c_str(),u32(host.size())))||
       R_FAILED(sslConnectionSetVerifyOption(&s->connection,SslVerifyOption_PeerCa|SslVerifyOption_HostName|SslVerifyOption_DateCheck))){
        error="ssl setup failed";return nullptr;}
    if(const Result r=sslConnectionDoHandshake(&s->connection,nullptr,nullptr,nullptr,0);R_FAILED(r)){
        char t[64];std::snprintf(t,sizeof t,"TLS handshake with %s failed (%04u-%04u)",host.c_str(),2000u+R_MODULE(r),R_DESCRIPTION(r));
        error=t;return nullptr;}
    return s;
}
bool get(const std::string& url,const enhancements::PackHttpSink& sink,std::string& error){
    return enhancements::pack_http_client_get(&connect,url,sink,error);
}
}
void pack_http_install(){enhancements::pack_download_set_http(&get);}
// The game is quitting: the ssl session closed (see switch_network_shutdown).
void pack_http_shutdown(){std::lock_guard<std::mutex> g(g_ssl_mutex);if(g_ssl_state>0){sslExit();g_ssl_state=0;}}
}
