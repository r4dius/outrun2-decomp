// test_online_extras: the pure parts of online_extras (enhancements/online_extras.hpp): the JSON
// reads of the server's game list and chat messages, base64 (the websocket key), HTTP chunked
// bodies, and the UPnP gateway's control URL and SSDP location.
#include "enhancements/online_extras.hpp"
#include <cstdio>
#include <string>
using namespace outrun::enhancements::online_detail;
namespace {
int failures=0;
void check(bool ok,const char* what){if(!ok){++failures;std::printf("FAIL: %s\n",what);}}
}
int main(){
    const std::string list=R"({"Servers":[{"HostName":"racer","Platform":"PC","Reachable":true},)"
                           R"({"HostName":"other \"x\"","Platform":"PC","Reachable":false,"Extra":[1,2,{"a":null}]},{"Platform":"PC"}],"Count":3})";
    const auto names=json_array_strings(list,"Servers","HostName");
    check(names.size()==3&&names[0]=="racer"&&names[1]=="other \"x\""&&names[2].empty(),"servers.json host names");
    const auto reach=json_array_bools(list,"Servers","Reachable");
    check(reach.size()==3&&reach[0]&&!reach[1]&&!reach[2],"servers.json reachable flags");
    check(json_array_strings(list,"Missing","HostName").empty(),"a missing array");
    const std::string msg=R"({"Type":"User","UserName":"bob","Room":"","Message":"hi é \\ \/ \n"})";
    check(json_string(msg,"Type")=="User"&&json_string(msg,"UserName")=="bob"&&json_string(msg,"Room").empty(),"chat message members");
    check(json_string(msg,"Message")=="hi \xc3\xa9 \\ / \n","chat message escapes");
    check(json_escape("a\"b\\c\n")=="a\\\"b\\\\c\\u000a","json_escape");
    const std::uint8_t key[16]{0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,0x10};
    check(base64(key,16)=="AQIDBAUGBwgJCgsMDQ4PEA==","base64 of 16 bytes");
    check(base64(reinterpret_cast<const std::uint8_t*>("Ma"),2)=="TWE=","base64 padding");
    check(http_dechunk("4\r\nWiki\r\n5\r\npedia\r\n0\r\n\r\n")=="Wikipedia","chunked body");
    const std::string xml="<root><device><serviceList><service><serviceType>urn:schemas-upnp-org:service:Layer3Forwarding:1</serviceType>"
        "<controlURL>/l3f</controlURL></service><service><serviceType>urn:schemas-upnp-org:service:WANIPConnection:1</serviceType>"
        "<controlURL>/ctl/IPConn</controlURL></service></serviceList></device></root>";
    std::string url,service;
    check(upnp_control_url(xml,"http://192.168.1.1:5000",url,service)&&url=="http://192.168.1.1:5000/ctl/IPConn"&&
          service=="urn:schemas-upnp-org:service:WANIPConnection:1","IGD control URL");
    check(!upnp_control_url("<root/>","http://x",url,service),"no WAN connection service");
    check(ssdp_location("HTTP/1.1 200 OK\r\nCACHE-CONTROL: max-age=120\r\nLocation: http://192.168.1.1:5000/rootDesc.xml\r\nST: x\r\n\r\n")==
          "http://192.168.1.1:5000/rootDesc.xml","SSDP location");
    if(!failures)std::printf("online_extras: ok\n");
    return failures?1:0;
}
