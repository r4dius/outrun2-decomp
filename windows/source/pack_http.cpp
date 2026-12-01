// Port (enhancements/pack_download.hpp): DOWNLOAD PACK's HTTPS transfers through WinHTTP (the
// system's TLS and proxy settings; redirects followed by WinHTTP).
#include "pack_http.hpp"
#include "enhancements/pack_download.hpp"
#include <windows.h>
#include <winhttp.h>
#include <string>
#include <vector>

namespace outrun::windows_runtime {
namespace {
std::wstring widen(const std::string& s){
    if(s.empty())return {};
    const int n=MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),nullptr,0);
    std::wstring w(std::size_t(n),L'\0');MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),w.data(),n);
    return w;
}
struct Handle { HINTERNET h{};~Handle(){if(h)WinHttpCloseHandle(h);} };
std::string last_error(const char* what){return std::string(what)+" failed ("+std::to_string(GetLastError())+")";}
bool get(const std::string& url,const enhancements::PackHttpSink& sink,std::string& error){
    const auto wurl=widen(url);
    URL_COMPONENTS u{};u.dwStructSize=sizeof u;u.dwHostNameLength=u.dwUrlPathLength=u.dwExtraInfoLength=DWORD(-1);
    if(!WinHttpCrackUrl(wurl.c_str(),0,0,&u)||u.nScheme!=INTERNET_SCHEME_HTTPS){error="not an https link";return false;}
    const std::wstring host(u.lpszHostName,u.dwHostNameLength),path=std::wstring(u.lpszUrlPath,u.dwUrlPathLength)+std::wstring(u.lpszExtraInfo,u.dwExtraInfoLength);
    Handle session{WinHttpOpen(L"OutRun2006-port",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0)};
    if(!session.h)session.h=WinHttpOpen(L"OutRun2006-port",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0);   // before Windows 8.1
    if(!session.h){error=last_error("WinHttpOpen");return false;}
    WinHttpSetTimeouts(session.h,15000,15000,15000,60000);
    Handle connect{WinHttpConnect(session.h,host.c_str(),u.nPort,0)};
    if(!connect.h){error=last_error("connect");return false;}
    Handle request{WinHttpOpenRequest(connect.h,L"GET",path.c_str(),nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE)};
    if(!request.h){error=last_error("request");return false;}
    if(!WinHttpSendRequest(request.h,WINHTTP_NO_ADDITIONAL_HEADERS,0,WINHTTP_NO_REQUEST_DATA,0,0,0)||!WinHttpReceiveResponse(request.h,nullptr)){
        error=last_error("download");return false;}
    DWORD status=0,size=sizeof status;
    WinHttpQueryHeaders(request.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,WINHTTP_HEADER_NAME_BY_INDEX,&status,&size,WINHTTP_NO_HEADER_INDEX);
    if(status!=200){error="HTTP "+std::to_string(status);return false;}
    std::uint64_t total=0;
    {wchar_t text[32]{};DWORD n=sizeof text;
     if(WinHttpQueryHeaders(request.h,WINHTTP_QUERY_CONTENT_LENGTH,WINHTTP_HEADER_NAME_BY_INDEX,text,&n,WINHTTP_NO_HEADER_INDEX))total=_wcstoui64(text,nullptr,10);}
    std::vector<std::uint8_t> buffer(1u<<18);std::uint64_t got=0;
    for(;;){
        DWORD n=0;
        if(!WinHttpReadData(request.h,buffer.data(),DWORD(buffer.size()),&n)){error=last_error("download");return false;}
        if(n==0)break;
        got+=n;
        if(!sink(buffer.data(),n,total)){error="stopped";return false;}
    }
    if(total&&got!=total){error="download cut short";return false;}
    return true;
}
}
void pack_http_install(){enhancements::pack_download_set_http(&get);}
}
