// Port (enhancements/pack_download.hpp): DOWNLOAD PACK's HTTPS transfers through NSURLSession
// (the system's TLS and proxy settings; redirects followed by the session).
#include "pack_http.hpp"
#include "enhancements/pack_download.hpp"
#import <Foundation/Foundation.h>
#include <string>

@interface OR2PackHttpDelegate : NSObject <NSURLSessionDataDelegate>
@property(nonatomic) const outrun::enhancements::PackHttpSink* sink;
@property(nonatomic) dispatch_semaphore_t done;
@property(nonatomic) long status;
@property(nonatomic) std::uint64_t total;
@property(nonatomic) std::uint64_t got;
@property(nonatomic) BOOL stopped;
@property(nonatomic,copy) NSString* error;
@end
@implementation OR2PackHttpDelegate
- (void)URLSession:(NSURLSession*)session dataTask:(NSURLSessionDataTask*)task didReceiveResponse:(NSURLResponse*)response
 completionHandler:(void(^)(NSURLSessionResponseDisposition))handler {
    (void)session;(void)task;
    _status=[response isKindOfClass:[NSHTTPURLResponse class]]?long([(NSHTTPURLResponse*)response statusCode]):0;
    _total=response.expectedContentLength>0?std::uint64_t(response.expectedContentLength):0;
    handler(_status==200?NSURLSessionResponseAllow:NSURLSessionResponseCancel);
}
- (void)URLSession:(NSURLSession*)session dataTask:(NSURLSessionDataTask*)task didReceiveData:(NSData*)data {
    (void)session;
    [data enumerateByteRangesUsingBlock:^(const void* bytes,NSRange range,BOOL* stop){
        if(self->_stopped){*stop=YES;return;}
        self->_got+=range.length;
        if(!(*self->_sink)(static_cast<const std::uint8_t*>(bytes),range.length,self->_total)){self->_stopped=YES;*stop=YES;}
    }];
    if(_stopped)[task cancel];
}
- (void)URLSession:(NSURLSession*)session task:(NSURLSessionTask*)task didCompleteWithError:(NSError*)error {
    (void)session;(void)task;
    if(error)_error=error.localizedDescription;
    dispatch_semaphore_signal(_done);
}
@end

namespace outrun::mac_runtime {
namespace {
bool get(const std::string& url,const enhancements::PackHttpSink& sink,std::string& error){
    @autoreleasepool {
        NSURL* u=[NSURL URLWithString:[NSString stringWithUTF8String:url.c_str()]];
        if(!u||![u.scheme isEqualToString:@"https"]){error="not an https link";return false;}
        OR2PackHttpDelegate* d=[OR2PackHttpDelegate new];
        d.sink=&sink;d.done=dispatch_semaphore_create(0);
        NSURLSessionConfiguration* c=[NSURLSessionConfiguration ephemeralSessionConfiguration];
        c.timeoutIntervalForRequest=60;
        c.HTTPAdditionalHeaders=@{@"User-Agent":@"OutRun2006-port"};
        NSURLSession* s=[NSURLSession sessionWithConfiguration:c delegate:d delegateQueue:nil];
        [[s dataTaskWithURL:u] resume];
        dispatch_semaphore_wait(d.done,DISPATCH_TIME_FOREVER);
        [s finishTasksAndInvalidate];   // the session keeps its delegate until then
        if(d.stopped){error="stopped";return false;}
        if(d.status!=200){error=d.status?"HTTP "+std::to_string(d.status):std::string(d.error?d.error.UTF8String:"no answer");return false;}
        if(d.error){error=d.error.UTF8String;return false;}
        if(d.total&&d.got!=d.total){error="download cut short";return false;}
        return true;
    }
}
}
void pack_http_install(){enhancements::pack_download_set_http(&get);}
}
