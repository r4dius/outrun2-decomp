#pragma once
// Port enhancement: a small HTTP/1.1 GET (enhancements/pack_download.hpp's PackHttpGet) over a
// platform's TLS connection, for the consoles whose system library gives TLS but no HTTP client
// (the Switch's ssl service). Redirects (301/302/303/307/308, up to 10), chunked or sized bodies.
#include "enhancements/pack_download.hpp"
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace outrun::enhancements {
// One TLS connection, closed when destroyed. read: bytes read, 0 at the end, <0 on error.
struct PackTlsStream {
    virtual ~PackTlsStream()=default;
    virtual bool write(const void* data,std::size_t size)=0;
    virtual long read(void* data,std::size_t size)=0;
};
// A connection to host:port with its certificate checked against the system's; null and `error`.
using PackTlsConnect=std::unique_ptr<PackTlsStream>(*)(const std::string& host,unsigned port,std::string& error);
bool pack_http_client_get(PackTlsConnect connect,const std::string& url,const PackHttpSink& sink,std::string& error);
}
