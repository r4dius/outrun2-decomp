// BSD socket platform for the LAN layer (network_bsd.hpp): any system with
// BSD sockets; interface discovery and the host test LAN where getifaddrs and
// Unix sockets exist (Linux, macOS). The PS4 (OpenOrbis) asks NetCtl for its
// address: its musl getifaddrs speaks Linux netlink, which the console lacks.
#include "system/network_bsd.hpp"
#if __has_include(<sys/socket.h>)
#define OR2_NET_BSD 1
#endif
#if defined(OR2_NET_BSD)&&__has_include(<ifaddrs.h>)&&!defined(OR2_PS4)
#define OR2_NET_VLAN 1
#include <ifaddrs.h>
#include <net/if.h>
#include <dirent.h>
#include <sys/un.h>
#include <cstdio>
#include <ctime>
#include <cstdlib>
#include <cstring>
#include <string>
#endif
#if !defined(OR2_NET_BSD)&&defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <vector>
#pragma comment(lib,"ws2_32.lib")
#endif
#if defined(OR2_NET_BSD)
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#endif
#if defined(OR2_PS4)
#include <orbis/NetCtl.h>
#endif
namespace outrun::platform {
#if defined(OR2_NET_BSD)
namespace {
std::vector<PcNetworkInterface> interfaces(){
    std::vector<PcNetworkInterface> out;
#if defined(OR2_NET_VLAN)
    ifaddrs* list=nullptr;
    if(getifaddrs(&list)!=0)return out;
    for(auto* i=list;i;i=i->ifa_next){
        if(!i->ifa_addr||i->ifa_addr->sa_family!=AF_INET||!(i->ifa_flags&IFF_UP)||(i->ifa_flags&IFF_LOOPBACK))continue;
        const auto address=reinterpret_cast<sockaddr_in*>(i->ifa_addr)->sin_addr.s_addr;
        const auto mask=i->ifa_netmask?reinterpret_cast<sockaddr_in*>(i->ifa_netmask)->sin_addr.s_addr:htonl(0xffffff00u);
        out.push_back({address,(address&mask)|~mask,mask});
    }
    freeifaddrs(list);
#elif defined(OR2_PS4)
    static const bool ready=sceNetCtlInit()>=0;
    OrbisNetCtlInfo ip{},mask{};in_addr address{},netmask{};
    if(ready&&sceNetCtlGetInfo(ORBIS_NET_CTL_INFO_IP_ADDRESS,&ip)>=0&&sceNetCtlGetInfo(ORBIS_NET_CTL_INFO_NETMASK,&mask)>=0&&
       inet_pton(AF_INET,ip.ip_address,&address)==1&&inet_pton(AF_INET,mask.netmask,&netmask)==1&&address.s_addr!=0)
        out.push_back({address.s_addr,(address.s_addr&netmask.s_addr)|~netmask.s_addr,netmask.s_addr});
#endif
    return out;
}
// TCP and name lookup (the online services), non-blocking.
void add_tcp(PcNetworkPlatform& p){
    p.resolve=[](const std::string& name){
        std::vector<std::uint32_t> out;
        addrinfo hints{};hints.ai_family=AF_INET;hints.ai_socktype=SOCK_STREAM;
        addrinfo* list=nullptr;
        if(getaddrinfo(name.c_str(),nullptr,&hints,&list)!=0)return out;
        for(auto* i=list;i;i=i->ai_next)if(i->ai_family==AF_INET)out.push_back(reinterpret_cast<sockaddr_in*>(i->ai_addr)->sin_addr.s_addr);
        freeaddrinfo(list);
        return out;};
    p.open_tcp=[]()->int{
        const int fd=socket(AF_INET,SOCK_STREAM,0);if(fd<0)return -1;
        const int flags=fcntl(fd,F_GETFL,0);(void)fcntl(fd,F_SETFL,(flags<0?0:flags)|O_NONBLOCK);
        return fd;};
    p.connect=[](int fd,std::uint32_t address,std::uint16_t port)->int{
        sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=port;a.sin_addr.s_addr=address;
        if(::connect(fd,reinterpret_cast<sockaddr*>(&a),sizeof a)==0)return 0;
        return errno==EINPROGRESS||errno==EWOULDBLOCK||errno==EAGAIN||errno==EALREADY?1:(errno==EISCONN?0:-1);};
    p.send=[](int fd,const std::uint8_t* data,std::uint32_t size)->int{
#if defined(MSG_NOSIGNAL)
        const auto n=::send(fd,data,size,MSG_NOSIGNAL);
#else
        const auto n=::send(fd,data,size,0);
#endif
        if(n<0)return errno==EWOULDBLOCK||errno==EAGAIN||errno==ENOTCONN?-2:-1;
        return int(n);};
    p.receive=[](int fd,std::uint8_t* data,std::uint32_t size)->int{
        const auto n=::recv(fd,data,size,0);
        if(n<0)return errno==EWOULDBLOCK||errno==EAGAIN||errno==ENOTCONN?-2:-1;
        return int(n);};
    p.poll=[](int fd)->int{
        pollfd q{};q.fd=fd;q.events=POLLIN|POLLOUT;
        if(::poll(&q,1,0)<0)return -1;
        // Winsock select: a failed connection is in the except set only (not writable).
        if(q.revents&(POLLOUT|POLLERR|POLLNVAL)){int e=0;socklen_t len=sizeof e;
            if((q.revents&POLLNVAL)||getsockopt(fd,SOL_SOCKET,SO_ERROR,&e,&len)<0||e)return 4;}
        int r=0;
        if(q.revents&(POLLIN|POLLHUP))r|=1;
        if(q.revents&POLLOUT)r|=2;
        return r;};
}
}
#if defined(OR2_NET_VLAN)
// Host test LAN (OR2_NET_VLAN=<directory>:<a.b.c.d>): every instance on the machine
// is one address of a /24; a UDP port is a Unix datagram socket <directory>/<ip>:<port>;
// a datagram to x.y.z.255 goes to every other instance's socket on that port.
PcNetworkPlatform vlan_platform(const std::string& spec){
    const auto colon=spec.rfind(':');
    const std::string dir=spec.substr(0,colon),ip=spec.substr(colon+1);
    in_addr own{};inet_pton(AF_INET,ip.c_str(),&own);
    const std::uint32_t self=own.s_addr,mask=htonl(0xffffff00u);
    auto path=[dir](std::uint32_t address,std::uint16_t port){
        in_addr a{};a.s_addr=address;char text[INET_ADDRSTRLEN]{};inet_ntop(AF_INET,&a,text,sizeof text);
        return dir+"/"+text+":"+std::to_string(port);};
    PcNetworkPlatform p;
    p.open_udp=[self,path](std::uint16_t port,bool)->int{
        const int fd=socket(AF_UNIX,SOCK_DGRAM,0);if(fd<0)return -1;
        sockaddr_un a{};a.sun_family=AF_UNIX;const auto name=path(self,port);
        if(name.size()>=sizeof a.sun_path){close(fd);return -1;}
        std::strcpy(a.sun_path,name.c_str());unlink(a.sun_path);
        if(bind(fd,reinterpret_cast<sockaddr*>(&a),sizeof a)<0){close(fd);return -1;}
        const int flags=fcntl(fd,F_GETFL,0);(void)fcntl(fd,F_SETFL,(flags<0?0:flags)|O_NONBLOCK);
        return fd;};
    p.close=[](int fd){if(fd>=0)close(fd);};
    p.send_to=[self,mask,dir,path](int fd,const std::uint8_t* data,std::uint32_t size,std::uint32_t address,std::uint16_t port)->int{
        const std::uint16_t host_port=ntohs(port);
        auto one=[&](const std::string& name){
            sockaddr_un a{};a.sun_family=AF_UNIX;if(name.size()>=sizeof a.sun_path)return;
            std::strcpy(a.sun_path,name.c_str());
            const auto sent=sendto(fd,data,size,0,reinterpret_cast<sockaddr*>(&a),sizeof a);
            if(std::getenv("OR2_NET_TRACE"))std::fprintf(stderr,"[vlan] %s: %d (errno %d) t=%ld\n",name.c_str(),int(sent),sent<0?errno:0,long(std::time(nullptr)));};
        if(address==0xffffffffu||address==((self&mask)|~mask)){
            const std::string suffix=":"+std::to_string(host_port);
            if(DIR* d=opendir(dir.c_str())){
                while(dirent* e=readdir(d)){
                    const std::string n=e->d_name;
                    if(n.size()<=suffix.size()||n.compare(n.size()-suffix.size(),suffix.size(),suffix)!=0)continue;
                    const std::string full=dir+"/"+n;
                    if(full!=path(self,host_port))one(full);
                }
                closedir(d);
            }
        }else one(path(address,host_port));
        return int(size);};
    p.receive_from=[](int fd,std::uint8_t* data,std::uint32_t size,std::uint32_t& address,std::uint16_t& port)->int{
        sockaddr_un a{};socklen_t len=sizeof a;
        const auto n=recvfrom(fd,data,size,0,reinterpret_cast<sockaddr*>(&a),&len);
        if(std::getenv("OR2_NET_TRACE")){static unsigned calls=0;
            if(n>=0||++calls%30u==1u)std::fprintf(stderr,"[vlan] recv fd %d: %d (errno %d, size %u) t=%ld\n",fd,int(n),n<0?errno:0,size,long(std::time(nullptr)));}
        if(n<0)return errno==EWOULDBLOCK||errno==EAGAIN?0:-1;
        const std::string name=a.sun_path;const auto slash=name.rfind('/'),colon=name.rfind(':');
        in_addr from{};
        if(slash!=std::string::npos&&colon!=std::string::npos&&colon>slash){
            inet_pton(AF_INET,name.substr(slash+1,colon-slash-1).c_str(),&from);
            port=htons(std::uint16_t(std::atoi(name.c_str()+colon+1)));
        }
        address=from.s_addr;
        return int(n);};
    p.interfaces=[self,mask]{return std::vector<PcNetworkInterface>{{self,(self&mask)|~mask,mask}};};
    add_tcp(p);   // the online services use the real network
    return p;
}
#endif
PcNetworkPlatform pc_network_bsd_platform(){
#if defined(OR2_NET_VLAN)
    if(const char* spec=std::getenv("OR2_NET_VLAN");spec&&std::strchr(spec,':'))return vlan_platform(spec);
#endif
    PcNetworkPlatform p;
    p.open_udp=[](std::uint16_t port,bool broadcast)->int{
        const int fd=socket(AF_INET,SOCK_DGRAM,0);
        if(fd<0)return -1;
        const int one=1;
        (void)setsockopt(fd,SOL_SOCKET,SO_REUSEADDR,&one,sizeof one);
        if(broadcast)(void)setsockopt(fd,SOL_SOCKET,SO_BROADCAST,&one,sizeof one);
        sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(port);a.sin_addr.s_addr=htonl(INADDR_ANY);
        if(bind(fd,reinterpret_cast<sockaddr*>(&a),sizeof a)<0){close(fd);return -1;}
        const int flags=fcntl(fd,F_GETFL,0);
        (void)fcntl(fd,F_SETFL,(flags<0?0:flags)|O_NONBLOCK);
        return fd;};
    p.close=[](int fd){if(fd>=0)close(fd);};
    p.send_to=[](int fd,const std::uint8_t* data,std::uint32_t size,std::uint32_t address,std::uint16_t port)->int{
        sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=port;a.sin_addr.s_addr=address;
        const auto n=sendto(fd,data,size,0,reinterpret_cast<sockaddr*>(&a),sizeof a);
        return n<0?-1:int(n);};
    p.receive_from=[](int fd,std::uint8_t* data,std::uint32_t size,std::uint32_t& address,std::uint16_t& port)->int{
        sockaddr_in a{};socklen_t len=sizeof a;
        const auto n=recvfrom(fd,data,size,0,reinterpret_cast<sockaddr*>(&a),&len);
        if(n<0)return errno==EWOULDBLOCK||errno==EAGAIN?0:-1;
        address=a.sin_addr.s_addr;port=a.sin_port;
        return n==0?0:int(n);};
    p.interfaces=interfaces;
    add_tcp(p);
    return p;
}
#elif defined(_WIN32)
// Windows: the same platform over Winsock 2 (UDP for the LAN layer, TCP / name lookup for the
// online services), sockets non-blocking (FIONBIO).
PcNetworkPlatform pc_network_bsd_platform(){
    static const bool started=[]{WSADATA d;return WSAStartup(MAKEWORD(2,2),&d)==0;}();
    if(!started)return {};
    auto would_block=[]{const int e=WSAGetLastError();return e==WSAEWOULDBLOCK||e==WSAEINPROGRESS||e==WSAENOTCONN;};
    auto nonblocking=[](SOCKET fd){u_long one=1;(void)ioctlsocket(fd,FIONBIO,&one);};
    PcNetworkPlatform p;
    p.open_udp=[nonblocking](std::uint16_t port,bool broadcast)->int{
        const SOCKET fd=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
        if(fd==INVALID_SOCKET)return -1;
        const BOOL one=TRUE;
        (void)setsockopt(fd,SOL_SOCKET,SO_REUSEADDR,reinterpret_cast<const char*>(&one),sizeof one);
        if(broadcast)(void)setsockopt(fd,SOL_SOCKET,SO_BROADCAST,reinterpret_cast<const char*>(&one),sizeof one);
        sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(port);a.sin_addr.s_addr=htonl(INADDR_ANY);
        if(bind(fd,reinterpret_cast<sockaddr*>(&a),sizeof a)!=0){closesocket(fd);return -1;}
        nonblocking(fd);
        return int(fd);};
    p.close=[](int fd){if(fd>=0)closesocket(SOCKET(fd));};
    p.send_to=[](int fd,const std::uint8_t* data,std::uint32_t size,std::uint32_t address,std::uint16_t port)->int{
        sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=port;a.sin_addr.s_addr=address;
        const int n=sendto(SOCKET(fd),reinterpret_cast<const char*>(data),int(size),0,reinterpret_cast<sockaddr*>(&a),sizeof a);
        return n<0?-1:n;};
    p.receive_from=[would_block](int fd,std::uint8_t* data,std::uint32_t size,std::uint32_t& address,std::uint16_t& port)->int{
        sockaddr_in a{};int len=sizeof a;
        const int n=recvfrom(SOCKET(fd),reinterpret_cast<char*>(data),int(size),0,reinterpret_cast<sockaddr*>(&a),&len);
        if(n<0)return would_block()||WSAGetLastError()==WSAECONNRESET?0:-1;
        address=a.sin_addr.s_addr;port=a.sin_port;
        return n;};
    p.interfaces=[]{
        std::vector<PcNetworkInterface> out;
        INTERFACE_INFO list[16];DWORD bytes=0;
        const SOCKET s=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);if(s==INVALID_SOCKET)return out;
        if(WSAIoctl(s,SIO_GET_INTERFACE_LIST,nullptr,0,list,sizeof list,&bytes,nullptr,nullptr)==0)
            for(DWORD i=0;i<bytes/sizeof(INTERFACE_INFO);++i){
                const auto& e=list[i];if(!(e.iiFlags&IFF_UP)||(e.iiFlags&IFF_LOOPBACK))continue;
                const auto address=e.iiAddress.AddressIn.sin_addr.s_addr,mask=e.iiNetmask.AddressIn.sin_addr.s_addr;
                out.push_back({address,(address&mask)|~mask,mask});}
        closesocket(s);
        return out;};
    p.resolve=[](const std::string& name){
        std::vector<std::uint32_t> out;
        addrinfo hints{};hints.ai_family=AF_INET;hints.ai_socktype=SOCK_STREAM;
        addrinfo* list=nullptr;
        if(getaddrinfo(name.c_str(),nullptr,&hints,&list)!=0)return out;
        for(auto* i=list;i;i=i->ai_next)if(i->ai_family==AF_INET)out.push_back(reinterpret_cast<sockaddr_in*>(i->ai_addr)->sin_addr.s_addr);
        freeaddrinfo(list);
        return out;};
    p.open_tcp=[nonblocking]()->int{
        const SOCKET fd=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);if(fd==INVALID_SOCKET)return -1;
        nonblocking(fd);return int(fd);};
    p.connect=[](int fd,std::uint32_t address,std::uint16_t port)->int{
        sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=port;a.sin_addr.s_addr=address;
        if(::connect(SOCKET(fd),reinterpret_cast<sockaddr*>(&a),sizeof a)==0)return 0;
        const int e=WSAGetLastError();
        return e==WSAEWOULDBLOCK||e==WSAEINPROGRESS||e==WSAEALREADY?1:(e==WSAEISCONN?0:-1);};
    p.send=[would_block](int fd,const std::uint8_t* data,std::uint32_t size)->int{
        const int n=::send(SOCKET(fd),reinterpret_cast<const char*>(data),int(size),0);
        return n<0?(would_block()?-2:-1):n;};
    p.receive=[would_block](int fd,std::uint8_t* data,std::uint32_t size)->int{
        const int n=::recv(SOCKET(fd),reinterpret_cast<char*>(data),int(size),0);
        return n<0?(would_block()?-2:-1):n;};
    p.poll=[](int fd)->int{
        WSAPOLLFD q{};q.fd=SOCKET(fd);q.events=POLLRDNORM|POLLWRNORM;
        if(WSAPoll(&q,1,0)<0)return -1;
        if(q.revents&(POLLERR|POLLNVAL))return 4;   // a failed connection: the except set only
        int r=0;
        if(q.revents&(POLLRDNORM|POLLHUP))r|=1;
        if(q.revents&POLLWRNORM)r|=2;
        return r;};
    return p;
}
#else
PcNetworkPlatform pc_network_bsd_platform(){return {};}
#endif
}
