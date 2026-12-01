// Port (enhancements/pack_download.hpp): DOWNLOAD PACK's HTTPS transfers through
// Windows.Web.Http (the UWP package's internetClient capability; redirects followed by the client).
// The download thread waits on each operation (.get(): never the UI thread).
#include "pack_http.hpp"
#include "enhancements/pack_download.hpp"
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.Web.Http.h>
#include <winrt/Windows.Web.Http.Headers.h>
#include <string>

namespace outrun::xbox_runtime {
namespace {
namespace http=winrt::Windows::Web::Http;
namespace streams=winrt::Windows::Storage::Streams;
bool get(const std::string& url,const enhancements::PackHttpSink& sink,std::string& error){
    try{
        winrt::init_apartment(winrt::apartment_type::multi_threaded);   // this thread's own (the download thread)
    }catch(const winrt::hresult_error&){}   // already initialised
    try{
        const winrt::Windows::Foundation::Uri uri{winrt::to_hstring(url)};
        if(uri.SchemeName()!=L"https"){error="not an https link";return false;}
        http::HttpClient client;
        client.DefaultRequestHeaders().UserAgent().TryParseAdd(L"OutRun2006-port");
        auto response=client.GetAsync(uri,http::HttpCompletionOption::ResponseHeadersRead).get();
        const auto status=int(response.StatusCode());
        if(status!=200){error="HTTP "+std::to_string(status);return false;}
        std::uint64_t total=0;
        if(const auto length=response.Content().Headers().ContentLength())total=length.Value();
        auto input=response.Content().ReadAsInputStreamAsync().get();
        streams::Buffer buffer{1u<<18};std::uint64_t got=0;
        for(;;){
            auto read=input.ReadAsync(buffer,buffer.Capacity(),streams::InputStreamOptions::Partial).get();
            const auto n=read.Length();if(n==0)break;
            got+=n;
            if(!sink(read.data(),n,total)){error="stopped";return false;}
        }
        if(total&&got!=total){error="download cut short";return false;}
        return true;
    }catch(const winrt::hresult_error& e){
        error=winrt::to_string(e.message());return false;
    }
}
}
void pack_http_install(){enhancements::pack_download_set_http(&get);}
}
