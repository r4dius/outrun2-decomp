#include "enhancements/pack_http_client.hpp"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace outrun::enhancements {
namespace {
std::string lower(std::string s){for(auto& c:s)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return s;}
struct Url { std::string host,path;unsigned port{443}; };
bool parse(const std::string& url,Url& u){
    if(lower(url.substr(0,8))!="https://")return false;
    const std::string rest=url.substr(8);const auto slash=rest.find_first_of("/?");
    std::string host=rest.substr(0,slash);u.path=slash==std::string::npos?"/":rest.substr(slash);
    if(u.path[0]=='?')u.path="/"+u.path;
    if(const auto colon=host.rfind(':');colon!=std::string::npos){u.port=unsigned(std::atoi(host.c_str()+colon+1));host.resize(colon);}
    if(host.empty()||!u.port)return false;
    u.host=host;return true;
}
// The response, read through a small buffer.
struct Reader {
    PackTlsStream& s;std::vector<char> buf=std::vector<char>(1u<<16);std::size_t at{},end{};bool failed{};
    bool fill(){if(at<end)return true;const long n=s.read(buf.data(),buf.size());if(n<0)failed=true;at=0;end=n>0?std::size_t(n):0;return end>0;}
    bool line(std::string& out){
        out.clear();
        for(;;){
            if(!fill())return false;
            const auto* nl=static_cast<const char*>(std::memchr(buf.data()+at,'\n',end-at));
            const std::size_t stop=nl?std::size_t(nl-buf.data()):end;
            out.append(buf.data()+at,stop-at);at=stop;
            if(nl){++at;if(!out.empty()&&out.back()=='\r')out.pop_back();return true;}
            if(out.size()>16384)return false;
        }
    }
    // Up to `limit` body bytes to the sink (limit ~0: to the end of the connection).
    bool body(std::uint64_t limit,std::uint64_t total,const PackHttpSink& sink,bool& stopped){
        while(limit){
            if(!fill())return limit==~std::uint64_t(0)&&!failed;
            const std::size_t n=std::size_t(std::min<std::uint64_t>(limit,end-at));
            if(!sink(reinterpret_cast<const std::uint8_t*>(buf.data()+at),n,total)){stopped=true;return false;}
            at+=n;if(limit!=~std::uint64_t(0))limit-=n;
        }
        return true;
    }
};
}
bool pack_http_client_get(PackTlsConnect connect,const std::string& first,const PackHttpSink& sink,std::string& error){
    std::string url=first;
    for(int hop=0;hop<10;++hop){
        Url u;if(!parse(url,u)){error="not an https link: "+url;return false;}
        auto s=connect(u.host,u.port,error);if(!s)return false;
        const std::string request="GET "+u.path+" HTTP/1.1\r\nHost: "+u.host+(u.port!=443?":"+std::to_string(u.port):"")+
            "\r\nUser-Agent: OutRun2006-port\r\nAccept: */*\r\nConnection: close\r\n\r\n";
        if(!s->write(request.data(),request.size())){error="cannot send the request";return false;}
        Reader r{*s};std::string line;
        if(!r.line(line)||line.rfind("HTTP/1.",0)!=0||line.size()<12){error="no answer from "+u.host;return false;}
        const int status=std::atoi(line.c_str()+9);
        std::string location;std::uint64_t length=~std::uint64_t(0);bool chunked=false;
        for(;;){
            if(!r.line(line)){error="answer cut short";return false;}
            if(line.empty())break;
            const auto colon=line.find(':');if(colon==std::string::npos)continue;
            const auto key=lower(line.substr(0,colon));auto value=line.substr(colon+1);
            value.erase(0,value.find_first_not_of(" \t"));
            if(key=="location")location=value;
            else if(key=="content-length")length=std::strtoull(value.c_str(),nullptr,10);
            else if(key=="transfer-encoding"&&lower(value).find("chunked")!=std::string::npos)chunked=true;
        }
        if(status==301||status==302||status==303||status==307||status==308){
            if(location.empty()){error="redirect without a location";return false;}
            if(location[0]=='/')location="https://"+u.host+(u.port!=443?":"+std::to_string(u.port):"")+location;
            url=location;continue;
        }
        if(status!=200){error="HTTP "+std::to_string(status);return false;}
        bool stopped=false;
        if(chunked){
            for(;;){
                if(!r.line(line)){error="download cut short";return false;}
                const auto size=std::strtoull(line.c_str(),nullptr,16);
                if(!size)return true;
                if(!r.body(size,0,sink,stopped)){error=stopped?"stopped":"download cut short";return false;}
                if(!r.line(line)){error="download cut short";return false;}   // the chunk's CRLF
            }
        }
        const std::uint64_t total=length==~std::uint64_t(0)?0:length;
        if(!r.body(length,total,sink,stopped)){error=stopped?"stopped":"download cut short";return false;}
        return true;
    }
    error="too many redirects";return false;
}
}
