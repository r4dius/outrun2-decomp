// test_network_tcp: the online layer's TCP and name lookup on the host platform sockets
// (system/network_bsd.cpp, used by the Winsock bridge's connect / send / recv / select /
// gethostbyname): "localhost" resolves, a non-blocking connect to a local listener completes
// (select's write set), bytes go both ways, a refused connection lands in the except set, and
// the online_server option maps the Demonware names only.
#include "system/network_bsd.hpp"
#include <cstdio>
#include <cstring>
#include <string>
#if __has_include(<sys/socket.h>)
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#define OR2_TEST_TCP 1
#endif
using namespace outrun::platform;
namespace {
int failures=0;
void check(bool ok,const char* what){if(!ok){++failures;std::printf("FAIL: %s\n",what);}}
#if defined(OR2_TEST_TCP)
int wait_for(PcNetworkPlatform& p,int fd,int bits){
    for(int i=0;i<2000;++i){const int r=p.poll(fd);if(r<0||(r&bits))return r;usleep(1000);}
    return 0;
}
#endif
}
int main(){
    // online_server: the Demonware names go to the replacement server, nothing else.
    native_network_set_online_server("");
    check(native_network_host_name("auth.outrun2.mmp.demonware.net")=="auth.outrun2.mmp.demonware.net","off keeps the original name");
    native_network_set_online_server("clarissa.port0.org");
    check(native_network_host_name("auth.outrun2.mmp.demonware.net")=="clarissa.port0.org","auth name replaced");
    check(native_network_host_name("lsg.outrun2.mmp.demonware.net")=="clarissa.port0.org","lobby name replaced");
    check(native_network_host_name("outrun2.stun.eu.demonware.net")=="clarissa.port0.org","stun name replaced");
    check(native_network_host_name("example.org")=="example.org","other names untouched");
    native_network_set_online_server("");
#if defined(OR2_TEST_TCP)
    PcNetworkPlatform p=pc_network_bsd_platform();
    check(p.resolve&&p.open_tcp&&p.connect&&p.send&&p.receive&&p.poll,"TCP functions present");
    if(failures){std::printf("%d failures\n",failures);return 1;}
    const auto local=p.resolve("localhost");
    check(!local.empty()&&local[0]==htonl(INADDR_LOOPBACK),"localhost resolves to 127.0.0.1");
    check(p.resolve("no-such-host.invalid").empty(),"an unknown name resolves to nothing");
    // a listener on an ephemeral loopback port
    const int listener=socket(AF_INET,SOCK_STREAM,0);
    sockaddr_in a{};a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);a.sin_port=0;
    check(bind(listener,reinterpret_cast<sockaddr*>(&a),sizeof a)==0&&listen(listener,1)==0,"listener");
    socklen_t len=sizeof a;getsockname(listener,reinterpret_cast<sockaddr*>(&a),&len);
    const int fd=p.open_tcp();
    check(fd>=0,"open_tcp");
    const int c=p.connect(fd,htonl(INADDR_LOOPBACK),a.sin_port);
    check(c==0||c==1,"connect started");
    check((wait_for(p,fd,2)&2)!=0,"connected: writable");
    const int peer=accept(listener,nullptr,nullptr);
    check(peer>=0,"accepted");
    std::uint8_t buf[16]{};
    check(p.receive(fd,buf,sizeof buf)==-2,"nothing to read: would block");
    check(p.send(fd,reinterpret_cast<const std::uint8_t*>("ping"),4)==4,"send");
    char got[8]{};check(recv(peer,got,sizeof got,0)==4&&std::memcmp(got,"ping",4)==0,"peer got the bytes");
    check(send(peer,"pong!",5,0)==5,"peer sends");
    check((wait_for(p,fd,1)&1)!=0,"readable");
    check(p.receive(fd,buf,sizeof buf)==5&&std::memcmp(buf,"pong!",5)==0,"receive");
    close(peer);
    check((wait_for(p,fd,1)&1)!=0&&p.receive(fd,buf,sizeof buf)==0,"peer closed: receive 0");
    p.close(fd);
    // a refused connection: the listener is closed, so the port refuses
    close(listener);
    const int fd2=p.open_tcp();
    const int c2=p.connect(fd2,htonl(INADDR_LOOPBACK),a.sin_port);
    check(c2==-1||(c2==1&&(wait_for(p,fd2,4)&4)!=0),"refused: failed or in the except set");
    p.close(fd2);
#endif
    if(failures){std::printf("%d failures\n",failures);return 1;}
    std::printf("network TCP / name lookup / online_server checks passed\n");
    return 0;
}
