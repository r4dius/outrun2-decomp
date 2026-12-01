#include "platform/bulk_native.hpp"
#include "platform/frontend_text.hpp"
#include <cstdio>
#include <cstring>
#include <stdexcept>
using namespace outrun::platform;
namespace {
unsigned checks{},calls{};
void check(bool v,const char* why){++checks;if(!v)throw std::runtime_error(why);}
std::int16_t wrap(int v){auto bits=std::uint16_t(v);std::int16_t result;std::memcpy(&result,&bits,2);return result;}
}
int main(){try{
    constexpr std::uint32_t Text=0x18001000;
    const char* values[]{"OR2C2C","AV AVA  W","Hello\nWorld",""};
    const float scales[]{0.5f,1.f,1.25f,2.f};
    for(unsigned flags=0;flags<32;++flags)for(unsigned variant=0;variant<16;++variant){
        FrontendFont font;font.width=10;font.height=16;font.first=32;font.spacing_x=variant&4?1.75f:0.f;font.metrics.resize(96);
        for(unsigned i=0;i<font.metrics.size();++i)font.metrics[i]={0,std::int8_t(5+i%7)};
        FrontendTextStyle style;style.flags=0x100|flags;style.scale_x=scales[variant%4];
        const auto* text=values[(variant/4)%4];std::array<std::uint8_t,4096> globals{};std::array<std::uint8_t,4096> constants{};
        outrun::driving::Bytes g(globals.data(),globals.size()),data(constants.data(),constants.size());
        const int x=variant&8?32760:-32760,y=variant&8?-32760:32760;
        g.put16(0xbb8,std::uint16_t(x));g.put16(0xbba,std::uint16_t(y));g.put16(0xbbe,font.height);g.put8(0xbd8,std::uint8_t(flags));data.putf(0x1b8,-0.5f);
        PcRaceMemory memory;memory.map(0x956000,globals.data(),globals.size());memory.map_const(0x628000,constants.data(),constants.size());memory.map_const(Text,reinterpret_cast<const std::uint8_t*>(text),std::strlen(text)+1);
        outrun::driving::PcMatrixStack matrices{outrun::driving::Bytes(nullptr,0)};
        PcRaceContext c{memory,matrices,[&](const PcRaceCall& k)->std::uint32_t{
            check(k.pc==0x42c480&&k.argc==1&&k.args[0]==0x3e99999a,"alignment calls the width leaf with its original stack operand");
            check(k.eax==Text,"alignment forwards the EAX text operand");++calls;
            return std::uint32_t(frontend_text_width_42c480(font,style,text));
        }};
        PcRaceCall k{};k.pc=0x42c390;k.eax=Text;std::uint32_t eax{};check(bulk_native_call(c,BulkEnv{},k,eax),"native alignment caller exists");
        const int width=frontend_text_width_42c480(font,style,text);
        check(g.i16(0xbb8)==wrap(x-((flags&1)?0:(flags&4)?width/2:width)),"nested width controls complete right/centre alignment with16-bit wrap");
        check(g.i16(0xbba)==wrap(y+((flags&8)?-8:(flags&16)?-16:0)),"vertical flag precedence and16-bit wrap match the original caller");
    }
    check(calls==256,"left alignment skips the width call;all other cases invoke it once");
    std::printf("bulk text caller: %u checks passed\n",checks);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"bulk text caller: %s\n",e.what());return 1;}}
