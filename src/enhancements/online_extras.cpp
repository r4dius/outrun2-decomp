#include "enhancements/online_extras.hpp"
#include "enhancements/tweaks.hpp"
#include "platform/pc_network.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <random>
#include <set>
#include <thread>
namespace outrun::enhancements {
namespace online_detail {
std::string json_escape(const std::string& s){
    std::string o;
    for(const unsigned char c:s){
        if(c=='"'||c=='\\'){o+='\\';o+=char(c);}
        else if(c<0x20u){char t[8];std::snprintf(t,sizeof t,"\\u%04x",c);o+=t;}
        else o+=char(c);
    }
    return o;
}
namespace {
// A small JSON reader: enough for the server's flat objects and arrays of objects.
struct Reader {
    const std::string& s;std::size_t i{};
    void ws(){while(i<s.size()&&(s[i]==' '||s[i]=='\t'||s[i]=='\r'||s[i]=='\n'))++i;}
    bool string(std::string& out){
        ws();if(i>=s.size()||s[i]!='"')return false;
        ++i;out.clear();
        while(i<s.size()&&s[i]!='"'){
            char c=s[i++];
            if(c=='\\'&&i<s.size()){
                c=s[i++];
                if(c=='n')c='\n';else if(c=='t')c='\t';else if(c=='r')c='\r';else if(c=='b')c='\b';else if(c=='f')c='\f';
                else if(c=='u'){unsigned v=0;for(int k=0;k<4&&i<s.size();++k,++i)v=v*16u+unsigned(std::isxdigit(static_cast<unsigned char>(s[i]))?(s[i]<='9'?s[i]-'0':(s[i]|0x20)-'a'+10):0);
                    if(v<0x80u)c=char(v);else{out+=v<0x800u?char(0xc0u|(v>>6)):char(0xe0u|(v>>12));if(v>=0x800u)out+=char(0x80u|((v>>6)&0x3fu));c=char(0x80u|(v&0x3fu));}}
            }
            out+=c;
        }
        if(i>=s.size())return false;
        ++i;return true;
    }
    // Skips any value; `text` gets a string's text, "true" / "false" for a literal.
    bool value(std::string* text=nullptr){
        ws();if(i>=s.size())return false;
        const char c=s[i];
        if(c=='"'){std::string t;if(!string(t))return false;if(text)*text=t;return true;}
        if(c=='{'||c=='['){
            const char close=c=='{'?'}':']';++i;ws();
            if(i<s.size()&&s[i]==close){++i;return true;}
            for(;;){
                if(close=='}'){std::string k;if(!string(k))return false;ws();if(i>=s.size()||s[i]!=':')return false;++i;}
                if(!value())return false;
                ws();if(i>=s.size())return false;
                if(s[i]==','){++i;continue;}
                if(s[i]==close){++i;return true;}
                return false;
            }
        }
        const std::size_t b=i;
        while(i<s.size()&&s[i]!=','&&s[i]!='}'&&s[i]!=']'&&s[i]!=' '&&s[i]!='\r'&&s[i]!='\n'&&s[i]!='\t')++i;
        if(text)*text=s.substr(b,i-b);
        return i>b;
    }
    // In an object at i: positions i on the value of `key` (true), or past the object (false).
    bool member(const std::string& key){
        ws();if(i>=s.size()||s[i]!='{')return false;
        ++i;
        for(;;){
            ws();if(i<s.size()&&s[i]=='}'){++i;return false;}
            std::string k;if(!string(k))return false;
            ws();if(i>=s.size()||s[i]!=':')return false;
            ++i;
            if(k==key)return true;
            if(!value())return false;
            ws();if(i<s.size()&&s[i]==','){++i;continue;}
            if(i<s.size()&&s[i]=='}'){++i;return false;}
            return false;
        }
    }
};
// Each object of the top-level array member `array`: its member `key` as text ("" when missing).
std::vector<std::string> array_members(const std::string& json,const std::string& array,const std::string& key){
    std::vector<std::string> out;
    Reader r{json};
    if(!r.member(array))return out;
    r.ws();if(r.i>=json.size()||json[r.i]!='[')return out;
    ++r.i;
    for(;;){
        r.ws();if(r.i>=json.size()||json[r.i]==']')break;
        const std::size_t start=r.i;
        std::string text;
        Reader m{json,start};
        if(m.member(key))m.value(&text);
        out.push_back(text);
        r.i=start;if(!r.value())break;
        r.ws();if(r.i<json.size()&&json[r.i]==','){++r.i;continue;}
        break;
    }
    return out;
}
}
std::vector<std::string> json_array_strings(const std::string& json,const std::string& array,const std::string& key){
    return array_members(json,array,key);
}
std::vector<bool> json_array_bools(const std::string& json,const std::string& array,const std::string& key){
    std::vector<bool> out;for(const auto& v:array_members(json,array,key))out.push_back(v=="true");
    return out;
}
std::string json_string(const std::string& json,const std::string& key){
    Reader r{json};std::string text;
    if(r.member(key))r.value(&text);
    return text;
}
std::string base64(const std::uint8_t* d,std::size_t n){
    static const char* t="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string o;
    for(std::size_t i=0;i<n;i+=3){
        const std::uint32_t v=(std::uint32_t(d[i])<<16)|(i+1<n?std::uint32_t(d[i+1])<<8:0u)|(i+2<n?d[i+2]:0u);
        o+=t[(v>>18)&63u];o+=t[(v>>12)&63u];o+=i+1<n?t[(v>>6)&63u]:'=';o+=i+2<n?t[v&63u]:'=';
    }
    return o;
}
std::string http_dechunk(const std::string& b){
    std::string o;std::size_t i=0;
    while(i<b.size()){
        const std::size_t eol=b.find("\r\n",i);if(eol==std::string::npos)break;
        const unsigned long n=std::strtoul(b.substr(i,eol-i).c_str(),nullptr,16);
        if(!n||eol+2+n>b.size())break;
        o.append(b,eol+2,n);i=eol+2+n+2;
    }
    return o;
}
namespace {
std::string lower(std::string s){for(auto& c:s)c=char(std::tolower(static_cast<unsigned char>(c)));return s;}
// The text of the first <tag>...</tag> at or after from (empty when missing).
std::string tag_text(const std::string& xml,const std::string& tag,std::size_t from=0,std::size_t to=std::string::npos){
    const std::size_t a=xml.find("<"+tag+">",from);
    if(a==std::string::npos||a>=to)return {};
    const std::size_t b=xml.find("</"+tag+">",a);
    if(b==std::string::npos||b>to)return {};
    return xml.substr(a+tag.size()+2,b-a-tag.size()-2);
}
}
bool upnp_control_url(const std::string& xml,const std::string& base_in,std::string& url,std::string& service){
    std::string base=tag_text(xml,"URLBase");if(base.empty())base=base_in;
    while(!base.empty()&&base.back()=='/')base.pop_back();
    for(std::size_t at=0;(at=xml.find("<service>",at))!=std::string::npos;++at){
        const std::size_t end=xml.find("</service>",at);
        const std::string type=tag_text(xml,"serviceType",at,end);
        if(type.find(":WANIPConnection:")==std::string::npos&&type.find(":WANPPPConnection:")==std::string::npos)continue;
        std::string control=tag_text(xml,"controlURL",at,end);
        if(control.empty())continue;
        if(control.rfind("http://",0)!=0)control=base+(control[0]=='/'?"":"/")+control;
        url=control;service=type;return true;
    }
    return false;
}
std::string ssdp_location(const std::string& a){
    const std::string l=lower(a);
    const std::size_t p=l.find("\nlocation:");
    if(p==std::string::npos)return {};
    std::size_t b=p+10;while(b<a.size()&&a[b]==' ')++b;
    const std::size_t e=a.find_first_of("\r\n",b);
    return a.substr(b,e==std::string::npos?std::string::npos:e-b);
}
}
#if OR2_ENHANCEMENTS
using namespace online_detail;
namespace {
using Clock=std::chrono::steady_clock;
double now_s(){return std::chrono::duration<double>(Clock::now().time_since_epoch()).count();}
void sleep_ms(int ms){std::this_thread::sleep_for(std::chrono::milliseconds(ms));}
std::uint16_t net16(std::uint16_t v){return std::uint16_t((v>>8)|(v<<8));}
std::string ip_text(std::uint32_t a){char t[20];std::snprintf(t,sizeof t,"%u.%u.%u.%u",a&255u,(a>>8)&255u,(a>>16)&255u,a>>24);return t;}
std::uint32_t ip_parse(const std::string& s){unsigned a,b,c,d;return std::sscanf(s.c_str(),"%u.%u.%u.%u",&a,&b,&c,&d)==4?a|(b<<8)|(c<<16)|(d<<24):0u;}

std::atomic<bool> g_upnp{true},g_notify{true},g_chat{false};
constexpr std::uint16_t Ports[]{41455,41456,41457};
constexpr double LineSeconds=6.0,ChatHistorySeconds=600.0;
constexpr std::uint32_t ChatColour=0xffeef3f9,ServerColour=0xffffc15c,NoticeColour=0xff51d6e8;

struct Shared {
    std::mutex m;
    std::string server,name;bool signed_in{};
    std::deque<std::pair<OnlineLine,double>> lines;   // the line and the time it came
    std::deque<std::string> outgoing;
    std::string upnp_status{"off"};int lobbies{-1};bool chat_connected{};
};
Shared& shared(){static Shared s;return s;}
void add_line(const std::string& text,std::uint32_t colour){
    auto& s=shared();std::lock_guard<std::mutex> l(s.m);
    s.lines.push_back({{text,colour,0.0},now_s()});
    while(s.lines.size()>100u)s.lines.pop_front();
}

// Blocking helpers over the non-blocking platform sockets, with timeouts.
struct Net {
    const platform::PcNetworkPlatform* p{};
    std::atomic<bool>* stop{};
    bool stopping()const{return stop&&stop->load();}
    int connect(const std::string& host,std::uint16_t port,int timeout_ms){
        if(!p||!p->resolve||!p->open_tcp||!p->connect||!p->poll)return -1;
        std::uint32_t address=ip_parse(host);
        if(!address){const auto list=p->resolve(host);if(list.empty())return -1;address=list[0];}
        const int s=p->open_tcp();if(s<0)return -1;
        int r=p->connect(s,address,net16(port));
        for(int waited=0;r==1&&waited<timeout_ms&&!stopping();waited+=10){
            const int f=p->poll(s);
            if(f&4){r=-1;break;}
            if(f&2){r=0;break;}
            sleep_ms(10);
        }
        if(r!=0){p->close(s);return -1;}
        return s;
    }
    bool send_all(int s,const std::string& d,int timeout_ms=5000){
        std::size_t done=0;int waited=0;
        while(done<d.size()){
            const int n=p->send(s,reinterpret_cast<const std::uint8_t*>(d.data()+done),std::uint32_t(d.size()-done));
            if(n>0){done+=std::size_t(n);continue;}
            if(n!=-2||waited>=timeout_ms||stopping())return false;
            sleep_ms(5);waited+=5;
        }
        return true;
    }
    // Bytes appended to out; 0 the peer closed; -1 an error; -2 nothing within timeout_ms.
    int receive(int s,std::string& out,int timeout_ms){
        std::uint8_t b[4096];
        for(int waited=0;;waited+=5){
            const int n=p->receive(s,b,sizeof b);
            if(n>0){out.append(reinterpret_cast<const char*>(b),std::size_t(n));return n;}
            if(n==0)return 0;
            if(n!=-2)return -1;
            if(waited>=timeout_ms||stopping())return -2;
            sleep_ms(5);
        }
    }
    void close(int s){if(s>=0&&p&&p->close)p->close(s);}
};

struct Url {std::string host,path{"/"};std::uint16_t port{80};};
// The server's web port (game list, chat): 80; a local server ("localhost") 4444. OR2_ONLINE_EXTRAS_PORT
// (host check, the local test server work/decomp/online_server) overrides it.
std::uint16_t extras_port(const std::string& server){
    static const char* env=std::getenv("OR2_ONLINE_EXTRAS_PORT");
    if(env&&*env)return std::uint16_t(std::strtoul(env,nullptr,10));
    return server=="localhost"?4444:80;
}
bool parse_url(const std::string& u,Url& out){
    if(u.rfind("http://",0)!=0)return false;
    const std::size_t h=7,slash=u.find('/',h);
    std::string hp=u.substr(h,slash==std::string::npos?std::string::npos:slash-h);
    out.path=slash==std::string::npos?"/":u.substr(slash);
    const std::size_t colon=hp.find(':');
    if(colon!=std::string::npos){out.port=std::uint16_t(std::strtoul(hp.c_str()+colon+1,nullptr,10));hp.resize(colon);}
    out.host=hp;return !hp.empty();
}
// One HTTP/1.1 request (Connection: close): the status code (0 on failure) and the body.
int http(Net& n,const std::string& method,const Url& u,const std::string& headers,const std::string& body,std::string& out,int timeout_ms=6000){
    out.clear();
    const int s=n.connect(u.host,u.port,timeout_ms);if(s<0)return 0;
    std::string req=method+" "+u.path+" HTTP/1.1\r\nHost: "+u.host+(u.port!=80?":"+std::to_string(u.port):"")+
        "\r\nConnection: close\r\nUser-Agent: OutRun2006\r\n"+headers;
    if(!body.empty()||method=="POST")req+="Content-Length: "+std::to_string(body.size())+"\r\n";
    req+="\r\n"+body;
    if(!n.send_all(s,req)){n.close(s);return 0;}
    std::string raw;
    for(int waited=0;waited<timeout_ms;){
        const int r=n.receive(s,raw,100);
        if(r==0||r==-1)break;
        if(r==-2)waited+=100;
        if(n.stopping())break;
    }
    n.close(s);
    const std::size_t head=raw.find("\r\n\r\n");
    if(raw.rfind("HTTP/",0)!=0||head==std::string::npos)return 0;
    const int code=std::atoi(raw.c_str()+raw.find(' ')+1);
    out=raw.substr(head+4);
    if(lower(raw.substr(0,head)).find("transfer-encoding: chunked")!=std::string::npos)out=http_dechunk(out);
    return code;
}

// ---- UPnP --------------------------------------------------------------------------------
struct Gateway {std::string control,service;std::uint32_t local{};};
bool upnp_discover(Net& n,Gateway& g){
    const auto& p=*n.p;
    if(!p.open_udp||!p.send_to||!p.receive_from)return false;
    const int s=p.open_udp(0,false);if(s<0)return false;
    const std::uint32_t multicast=239u|(255u<<8)|(255u<<16)|(250u<<24);
    std::string location;std::uint32_t from=0;
    for(const char* target:{"urn:schemas-upnp-org:device:InternetGatewayDevice:1","urn:schemas-upnp-org:device:InternetGatewayDevice:2"}){
        const std::string q=std::string("M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nMAN: \"ssdp:discover\"\r\nMX: 2\r\nST: ")+target+"\r\n\r\n";
        p.send_to(s,reinterpret_cast<const std::uint8_t*>(q.data()),std::uint32_t(q.size()),multicast,net16(1900));
        for(int waited=0;waited<2500&&location.empty()&&!n.stopping();waited+=20){
            std::uint8_t b[2048];std::uint32_t a=0;std::uint16_t port=0;
            const int r=p.receive_from(s,b,sizeof b-1,a,port);
            if(r>0){location=ssdp_location(std::string(reinterpret_cast<const char*>(b),std::size_t(r)));from=a;continue;}
            sleep_ms(20);
        }
        if(!location.empty())break;
    }
    p.close(s);
    Url u;if(location.empty()||!parse_url(location,u))return false;
    std::string xml;
    if(http(n,"GET",u,"",{},xml)!=200)return false;
    if(!upnp_control_url(xml,"http://"+u.host+":"+std::to_string(u.port),g.control,g.service))return false;
    // This machine's address on the router's network.
    const std::uint32_t router=ip_parse(u.host)?ip_parse(u.host):from;
    if(p.interfaces)for(const auto& i:p.interfaces())
        if(i.address&&((i.address^router)&i.netmask)==0u){g.local=i.address;break;}
    if(!g.local&&p.interfaces){const auto list=p.interfaces();if(!list.empty())g.local=list[0].address;}
    return g.local!=0u;
}
bool soap(Net& n,const Gateway& g,const std::string& action,const std::string& args,int timeout_ms=6000){
    Url u;if(!parse_url(g.control,u))return false;
    const std::string body="<?xml version=\"1.0\"?>\r\n<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
        "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><u:"+action+" xmlns:u=\""+g.service+"\">"+args+
        "</u:"+action+"></s:Body></s:Envelope>\r\n";
    std::string out;
    return http(n,"POST",u,"Content-Type: text/xml; charset=\"utf-8\"\r\nSOAPAction: \""+g.service+"#"+action+"\"\r\n",body,out,timeout_ms)==200;
}
bool upnp_map(Net& n,const Gateway& g){
    bool all=true;
    for(const auto port:Ports)for(const char* proto:{"TCP","UDP"}){
        const std::string ps=std::to_string(port);
        all&=soap(n,g,"AddPortMapping","<NewRemoteHost></NewRemoteHost><NewExternalPort>"+ps+"</NewExternalPort><NewProtocol>"+proto+
            "</NewProtocol><NewInternalPort>"+ps+"</NewInternalPort><NewInternalClient>"+ip_text(g.local)+"</NewInternalClient>"
            "<NewEnabled>1</NewEnabled><NewPortMappingDescription>OutRun2006</NewPortMappingDescription><NewLeaseDuration>0</NewLeaseDuration>");
    }
    return all;
}
void upnp_unmap(Net& n,const Gateway& g){
    for(const auto port:Ports)for(const char* proto:{"TCP","UDP"})
        soap(n,g,"DeletePortMapping","<NewRemoteHost></NewRemoteHost><NewExternalPort>"+std::to_string(port)+"</NewExternalPort><NewProtocol>"+proto+"</NewProtocol>",1500);   // short: also run at exit
}

// ---- the chat websocket (RFC 6455, client frames masked) ------------------------------------
struct Chat {
    int s{-1};std::string rx;bool json{};std::mt19937 rng{std::random_device{}()};
    bool open(Net& n,const std::string& server){
        Url u;u.host=server;u.path="/ws";
        u.port=extras_port(server);
        s=n.connect(u.host,u.port,6000);if(s<0)return false;
        std::uint8_t key[16];for(auto& k:key)k=std::uint8_t(rng());
        const std::string req="GET "+u.path+" HTTP/1.1\r\nHost: "+u.host+"\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: "+
            base64(key,16)+"\r\nSec-WebSocket-Version: 13\r\nUser-Agent: OutRun2006\r\n\r\n";
        if(!n.send_all(s,req)){close(n);return false;}
        rx.clear();
        for(int waited=0;rx.find("\r\n\r\n")==std::string::npos;waited+=100){
            const int r=n.receive(s,rx,100);
            if(r==0||r==-1||waited>=6000){close(n);return false;}
        }
        const std::size_t head=rx.find("\r\n\r\n");
        if(rx.rfind("HTTP/1.1 101",0)!=0){close(n);return false;}
        rx.erase(0,head+4);json=false;
        return send(n,1,"//IDENT v1 OutRun2006 port");
    }
    bool send(Net& n,unsigned opcode,const std::string& d){
        std::string f;f+=char(0x80u|opcode);
        if(d.size()<126u)f+=char(0x80u|d.size());
        else{f+=char(0x80u|126u);f+=char(d.size()>>8);f+=char(d.size()&255u);}
        std::uint8_t mask[4];for(auto& m:mask)m=std::uint8_t(rng());
        f.append(reinterpret_cast<const char*>(mask),4);
        for(std::size_t i=0;i<d.size();++i)f+=char(std::uint8_t(d[i])^mask[i&3u]);
        return n.send_all(s,f);
    }
    // The next complete text message in rx (false when none yet); pings answered, close frames end it.
    bool next(Net& n,std::string& msg,bool& closed){
        for(;;){
            if(rx.size()<2)return false;
            const std::uint8_t b0=std::uint8_t(rx[0]),b1=std::uint8_t(rx[1]);
            std::size_t len=b1&0x7fu,at=2;
            if(len==126u){if(rx.size()<4)return false;len=(std::size_t(std::uint8_t(rx[2]))<<8)|std::uint8_t(rx[3]);at=4;}
            else if(len==127u){if(rx.size()<10)return false;len=0;for(int k=0;k<8;++k)len=(len<<8)|std::uint8_t(rx[2+k]);at=10;}
            if(b1&0x80u)at+=4;   // a masked server frame: not expected, skipped as data
            if(rx.size()<at+len)return false;
            const std::string data=rx.substr(at,len);rx.erase(0,at+len);
            const unsigned op=b0&0x0fu;
            if(op==8u){closed=true;return false;}
            if(op==9u){send(n,10,data);continue;}
            if(op==1u||op==0u){msg=data;return true;}
        }
    }
    void close(Net& n){n.close(s);s=-1;}
};
void chat_message(Chat& c,const std::string& m){
    if(!c.json){
        if(m.rfind("//IDENT",0)==0){c.json=true;return;}
        if(m.rfind("//",0)==0)return;
        add_line(m,ServerColour);return;
    }
    const std::string type=json_string(m,"Type"),user=json_string(m,"UserName"),room=json_string(m,"Room"),text=json_string(m,"Message");
    if(!room.empty())return;                       // lobby rooms: not shown yet
    if(type=="Server"){if(text.rfind("//",0)!=0)add_line(text,ServerColour);return;}
    if(!user.empty()||!text.empty())add_line(user+": "+text,ChatColour);
}

// ---- the worker -----------------------------------------------------------------------------
struct Worker {
    std::thread t;std::atomic<bool> stop{false};platform::PcNetworkPlatform platform;bool started{};   // its own copy of the sockets' functions
    void run(){
        const auto* p=&platform;Net n{p,&stop};Gateway gw;bool mapped=false;double upnp_retry=0,poll_at=0,chat_retry=0;
        Chat chat;std::set<std::string> hosts;bool first_list=true;
        while(!stop){
            std::string server,name;bool signed_in;
            {auto& s=shared();std::lock_guard<std::mutex> l(s.m);server=s.server;name=s.name;signed_in=s.signed_in;}
            const double now=now_s();
            const bool online=!server.empty()&&signed_in;
            // UPnP: forwarded while on and online; removed otherwise.
            if(g_upnp&&online&&!mapped&&now>=upnp_retry){
                gw={};
                const bool found=upnp_discover(n,gw);
                mapped=found&&upnp_map(n,gw);
                {auto& s=shared();std::lock_guard<std::mutex> l(s.m);s.upnp_status=mapped?"forwarded":found?"refused":"no router";}
                upnp_retry=now+(mapped?0.0:120.0);
            }
            if(mapped&&(!g_upnp||!online)){upnp_unmap(n,gw);mapped=false;upnp_retry=0;
                auto& s=shared();std::lock_guard<std::mutex> l(s.m);s.upnp_status="off";}
            // The game list.
            if(g_notify&&online&&now>=poll_at){
                poll_at=now+30.0;
                Url u;u.host=server;u.path="/servers.json";u.port=extras_port(server);
                std::string body;
                if(http(n,"GET",u,"",{},body)==200){
                    const auto names=json_array_strings(body,"Servers","HostName");
                    const auto reach=json_array_bools(body,"Servers","Reachable");
                    std::set<std::string> now_hosts;int count=0;
                    for(std::size_t i=0;i<names.size();++i)if(i<reach.size()&&reach[i]){++count;now_hosts.insert(names[i]);}
                    if(!first_list)for(const auto& h:now_hosts)
                        if(!hosts.count(h)&&!h.empty()&&h.compare(0,16,name,0,16)!=0)add_line(h+" started hosting a lobby!",NoticeColour);
                    hosts=now_hosts;first_list=false;
                    auto& s=shared();std::lock_guard<std::mutex> l(s.m);s.lobbies=count;
                }
            }
            if(!g_notify||!online){first_list=true;hosts.clear();}
            // The chat room.
            const bool want_chat=g_chat&&online;
            if(want_chat&&chat.s<0&&now>=chat_retry){
                if(!chat.open(n,server))chat_retry=now+15.0;
                auto& s=shared();std::lock_guard<std::mutex> l(s.m);s.chat_connected=chat.s>=0;
            }
            if(!want_chat&&chat.s>=0){chat.close(n);auto& s=shared();std::lock_guard<std::mutex> l(s.m);s.chat_connected=false;}
            if(chat.s>=0){
                std::deque<std::string> out;
                {auto& s=shared();std::lock_guard<std::mutex> l(s.m);out.swap(s.outgoing);}
                bool ok=true;
                for(const auto& m:out){
                    const std::string j=chat.json?"{\"Type\":\"User\",\"UserName\":\""+json_escape(name)+"\",\"Room\":\"\",\"Message\":\""+json_escape(m)+"\"}":m;
                    ok&=chat.send(n,1,j);
                }
                const int r=n.receive(chat.s,chat.rx,0);
                bool closed=r==0||r==-1||!ok;std::string msg;
                while(chat.next(n,msg,closed))chat_message(chat,msg);
                if(closed){chat.close(n);chat_retry=now+15.0;auto& s=shared();std::lock_guard<std::mutex> l(s.m);s.chat_connected=false;}
            }
            sleep_ms(50);
        }
        if(chat.s>=0)chat.close(n);
        if(mapped){Net last{p,nullptr};upnp_unmap(last,gw);}   // at exit: not cut short by the stop flag
    }
} g_worker;
}
bool online_upnp(){return g_upnp;}
bool server_notifications(){return g_notify;}
bool online_chat(){return g_chat;}
void online_extras_tick(const platform::PcNetworkPlatform& p,const std::string& server,const std::string& name,bool signed_in){
    g_upnp=tweak_on(Tweak::Upnp);g_notify=tweak_on(Tweak::ServerNotifications);g_chat=tweak_on(Tweak::OnlineChat);   // the menu rows, live
    {auto& s=shared();std::lock_guard<std::mutex> l(s.m);s.server=server;s.name=name;s.signed_in=signed_in;}
    // Started at the first sign-in only: signed out, nothing of it is useful (no UPnP, no chat,
    // no lobby notices to show), so a player who never signs in runs no network thread.
    if(!g_worker.started&&!server.empty()&&signed_in&&p.open_tcp){
        g_worker.started=true;g_worker.stop=false;g_worker.platform=p;
        g_worker.t=std::thread([]{g_worker.run();});
        // Stopped and joined at exit: every port's exit path calls online_extras_shutdown
        // (runtime close_frontend); this is the safety net for an exit that skips it, since a
        // joinable std::thread destroyed with the statics calls std::terminate. Registered after
        // shared() exists, so it runs before shared() is destroyed.
        static const bool at_exit=(std::atexit([]{online_extras_shutdown();}),true);(void)at_exit;
    }
}
namespace {
// The chat box (main thread): the draft and the on-screen keyboard's cell. The keyboard's rows;
// the last row's keys are words.
constexpr const char* KeyRows[]{"ABCDEFGHIJKLM","NOPQRSTUVWXYZ","abcdefghijklm","nopqrstuvwxyz","0123456789.,!","?'-:;()+=/@#*"};
constexpr const char* KeyWords[]{"SPACE","DEL","SEND","CLOSE"};
constexpr int KeyRowCount=6,KeyColumns=13,WordCount=4;
constexpr std::size_t DraftMax=120;
struct ChatBox {bool open{};std::string draft;int row{},column{};std::array<std::uint8_t,256> keys{};} g_box;
void box_send(){
    if(!g_box.draft.empty())online_chat_send(g_box.draft);
    g_box.draft.clear();
}
// A DirectInput key's character (US layout), 0 for none.
char dik_char(unsigned k,bool shift){
    static const char* row1="1234567890-=",*row1s="!@#$%^&*()_+";
    if(k>=0x02u&&k<=0x0du)return (shift?row1s:row1)[k-0x02u];
    static const char* q="qwertyuiop[]",*a="asdfghjkl;'",*z="zxcvbnm,./";
    static const char* qs="QWERTYUIOP{}",*as="ASDFGHJKL:\"",*zs="ZXCVBNM<>?";
    if(k>=0x10u&&k<=0x1bu)return (shift?qs:q)[k-0x10u];
    if(k>=0x1eu&&k<=0x28u)return (shift?as:a)[k-0x1eu];
    if(k>=0x2cu&&k<=0x35u)return (shift?zs:z)[k-0x2cu];
    if(k==0x39u)return ' ';
    return 0;
}
}
bool online_chat_box_open(){return g_box.open;}
bool online_chat_input(bool online_screen,const OnlineChatPad& pad,const std::uint8_t* dik){
    auto& b=g_box;
    std::array<std::uint8_t,256> keys{};if(dik)std::copy(dik,dik+256,keys.begin());
    const auto held_before=b.keys;b.keys=keys;
    if(!g_chat||!online_screen){b.open=false;return false;}
    auto pressed=[&](unsigned k){return (keys[k]&0x80u)&&!(held_before[k]&0x80u);};
    if(!b.open){
        if(pad.toggle||pressed(0x15u)){b.open=true;b.row=b.column=0;return true;}   // the pad's toggle or the Y key (OutRun2006Tweaks' chat key)
        return false;
    }
    // The PC keyboard: typed characters, Backspace, Enter sends, Esc closes.
    const bool shift=(keys[0x2a]&0x80u)||(keys[0x36]&0x80u);
    for(unsigned k=0;k<256u;++k){
        if(!pressed(k))continue;
        if(k==0x01u){b.open=false;return true;}
        if(k==0x0eu){if(!b.draft.empty())b.draft.pop_back();continue;}
        if(k==0x1cu||k==0x9cu){box_send();continue;}
        if(const char ch=dik_char(k,shift);ch&&b.draft.size()<DraftMax)b.draft+=ch;
    }
    // The pad.
    if(pad.toggle){b.open=false;return true;}
    const int rows=KeyRowCount+1;
    if(pad.up)b.row=(b.row+rows-1)%rows;
    if(pad.down)b.row=(b.row+1)%rows;
    const int columns=b.row<KeyRowCount?KeyColumns:WordCount;
    if(b.row==KeyRowCount&&b.column>=WordCount)b.column=WordCount-1;
    if(pad.left)b.column=(b.column+columns-1)%columns;
    if(pad.right)b.column=(b.column+1)%columns;
    if(pad.erase){if(!b.draft.empty())b.draft.pop_back();else b.open=false;}
    if(pad.send)box_send();
    if(pad.type){
        if(b.row<KeyRowCount){if(b.draft.size()<DraftMax)b.draft+=KeyRows[b.row][b.column];}
        else if(b.column==0){if(b.draft.size()<DraftMax)b.draft+=' ';}
        else if(b.column==1){if(!b.draft.empty())b.draft.pop_back();}
        else if(b.column==2)box_send();
        else b.open=false;
    }
    return true;
}
std::vector<OnlineLine> online_extras_panel(){
    std::vector<OnlineLine> out;
    const bool open=g_box.open;
    {
        auto& s=shared();std::lock_guard<std::mutex> l(s.m);
        const double now=now_s();
        for(const auto& [line,t]:s.lines){
            const double age=now-t;
            if(age<LineSeconds||(open&&age<ChatHistorySeconds)){out.push_back(line);out.back().age=age;}
        }
        if(open&&out.size()>8u)out.erase(out.begin(),out.end()-8);
        if(open&&!s.chat_connected)out.push_back({"(chat: connecting...)",0xff93a5ba,0.0});
    }
    if(!open)return out;
    out.push_back({"> "+g_box.draft+"_",0xffffffff,0.0});
    for(int r=0;r<KeyRowCount;++r){
        std::string row;
        for(int c=0;c<KeyColumns;++c){
            const bool on=r==g_box.row&&c==g_box.column;
            if(on)row+='\x01';row+=KeyRows[r][c];if(on)row+='\x01';row+=' ';
        }
        out.push_back({row,r==g_box.row?0xffeef3f9:0xff93a5ba,0.0});   // the cell: highlighted (0x01)
    }
    std::string words;
    for(int c=0;c<WordCount;++c){
        const bool on=g_box.row==KeyRowCount&&c==g_box.column;
        if(on)words+='\x01';words+=KeyWords[c];if(on)words+='\x01';words+="  ";
    }
    out.push_back({words,g_box.row==KeyRowCount?0xffeef3f9:0xff93a5ba,0.0});
    out.push_back({"A type  B erase  START send  L close",0xff93a5ba,0.0});
    return out;
}
void online_chat_send(const std::string& text){
    if(!g_chat||text.empty())return;
    auto& s=shared();std::lock_guard<std::mutex> l(s.m);
    if(s.chat_connected&&s.outgoing.size()<16u)s.outgoing.push_back(text.substr(0,200));
}
std::string online_upnp_status(){auto& s=shared();std::lock_guard<std::mutex> l(s.m);return s.upnp_status;}
int online_lobby_count(){auto& s=shared();std::lock_guard<std::mutex> l(s.m);return s.lobbies;}
bool online_chat_connected(){auto& s=shared();std::lock_guard<std::mutex> l(s.m);return s.chat_connected;}
void online_extras_shutdown(){
    if(!g_worker.started)return;
    g_worker.stop=true;
    if(g_worker.t.joinable())g_worker.t.join();
    g_worker.started=false;
}
#endif
}
