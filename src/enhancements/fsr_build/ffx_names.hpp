#pragma once
// FidelityFX names must use the compiler's wchar_t width, independently of
// the platform C runtime's wide-string ABI or locale. Keep shader reflection
// and the SDK's resource tables in the same representation.
#include <cstddef>
#include <cstdint>
namespace or2_ffx {
inline int compare(const wchar_t* a,const wchar_t* b){
    while(*a&&*a==*b){++a;++b;}return *a==*b?0:(*a<*b?-1:1);
}
inline int copy(wchar_t* out,std::size_t count,const wchar_t* in){
    if(!out||!in||!count)return 22;
    std::size_t n=0;while(in[n])++n;
    if(n>=count){out[0]=0;return 34;}
    for(std::size_t i=0;i<=n;++i)out[i]=in[i];return 0;
}
inline bool from_utf8(const char* in,wchar_t* out,std::size_t count){
    if(!out||!count)return false;out[0]=0;if(!in)return false;
    std::size_t n=0;
    while(*in){
        auto first=static_cast<unsigned char>(*in++);std::uint32_t cp=first,min=0;unsigned extra=0;
        if(first>=0xc2&&first<=0xdf){cp=first&31;min=0x80;extra=1;}
        else if(first>=0xe0&&first<=0xef){cp=first&15;min=0x800;extra=2;}
        else if(first>=0xf0&&first<=0xf4){cp=first&7;min=0x10000;extra=3;}
        else if(first>=0x80){out[0]=0;return false;}
        for(unsigned i=0;i<extra;++i){auto c=static_cast<unsigned char>(*in);
            if((c&0xc0)!=0x80){out[0]=0;return false;}++in;cp=(cp<<6)|(c&63);}
        if(cp<min||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff)){out[0]=0;return false;}
        const auto units=sizeof(wchar_t)==2&&cp>0xffff?2u:1u;
        if(n+units>=count){out[0]=0;return false;}
        if(units==2){cp-=0x10000;out[n++]=wchar_t(0xd800+(cp>>10));out[n++]=wchar_t(0xdc00+(cp&1023));}
        else out[n++]=wchar_t(cp);
    }
    out[n]=0;return true;
}
inline bool to_utf8(const wchar_t* in,char* out,std::size_t count){
    if(!out||!count)return false;out[0]=0;if(!in)return false;
    std::size_t n=0;
    while(*in){
        std::uint32_t cp=std::uint32_t(*in++);
        if(sizeof(wchar_t)==2&&cp>=0xd800&&cp<=0xdbff){auto low=std::uint32_t(*in);
            if(low<0xdc00||low>0xdfff){out[0]=0;return false;}++in;cp=0x10000+((cp-0xd800)<<10)+(low-0xdc00);}
        if(cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff)){out[0]=0;return false;}
        const unsigned bytes=cp<0x80?1:cp<0x800?2:cp<0x10000?3:4;
        if(n+bytes>=count){out[0]=0;return false;}
        if(bytes==1)out[n++]=char(cp);
        else {out[n++]=char((bytes==2?0xc0:bytes==3?0xe0:0xf0)|(cp>>(6*(bytes-1))));
            for(unsigned i=bytes-1;i>0;--i)out[n++]=char(0x80|((cp>>(6*(i-1)))&63));}
    }
    out[n]=0;return true;
}
} // namespace or2_ffx
