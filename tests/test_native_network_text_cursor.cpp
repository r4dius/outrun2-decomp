#include "platform/native_runtime.hpp"
#include "platform/pc_network.hpp"
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>
using namespace outrun::platform;

// Font9 EXE766618/766798: O=(0,8), n=(0,6), u=(0,7), i=(0,2),
// kerning On/Ou/ui=1, spacing=2. Original42CDD0 confirms these commands
// and the final cursor for empty, left, newline, right and centre cases.
int main(int argc,char**argv){try{
    if(argc!=2)throw std::runtime_error("expected font pack path");
    FrontendFontPack fonts;std::string error;
    if(!load_frontend_font_pack(argv[1],fonts,&error))throw std::runtime_error(error);
    PcNetworkPlatform platform;int socket=100;
    platform.open_udp=[&](std::uint16_t,bool){return socket++;};
    platform.close=[](int){};platform.interfaces=[](){return std::vector<PcNetworkInterface>{};};
    platform.receive_from=[](int,std::uint8_t*,unsigned,std::uint32_t&,std::uint16_t&){return 0;};
    platform.send_to=[](int,const std::uint8_t*,unsigned n,std::uint32_t,std::uint16_t){return int(n);};
    native_network_set_platform(platform);
    auto runtime=std::make_unique<NativeRuntimeContext>();
    if(!native_network_tick_454670(*runtime))throw std::runtime_error("network startup");
    auto&state=runtime->event_function36;state.frontend_fonts=&fonts;
    auto call=[&](std::uint32_t pc,std::initializer_list<std::uint32_t>args){
        std::uint32_t eax=0;
        if(!native_frontend_owner_call(*runtime,pc,0,args.begin(),args.size(),eax))throw std::runtime_error("text call failed");
    };
    constexpr std::uint32_t Format=0x84b3d0,Text=0x84b400;
    native_network_put_string(Format,"%s");
    unsigned cases=0,cursor_failures=0,glyph_failures=0,style_failures=0;
    for(unsigned language=0;language<2;++language){
        const std::string label=language?"Oui":"On";const int width=language?23:19;
        for(unsigned job=0;job<5;++job){
            const std::string text=job==0?"":job==2?label+"\n"+label:label;
            const unsigned flags=job==0||job==4?4:job==3?0:1;
            const int shift=job==3?width:job==4?width/2:0;
            const int expected_x=job?320-shift+width:320,expected_y=job==2?248:231;
            native_network_put_string(Text,text.c_str());state.network_widgets.glyphs_.clear();
            call(0x42ca60,{9});call(0x42cca0,{0xff3f474a});call(0x42ccb0,{10});
            call(0x42c360,{flags});call(0x42cc00,{320,231});call(0x42cdd0,{Format,Text});
            const auto&w=state.network_widgets;
            cursor_failures+=w.cursor.origin_x!=320||w.cursor.x!=expected_x||w.cursor.y!=expected_y;
            style_failures+=w.style.flags!=1||w.style.mode!=10||w.style.color!=0xff3f474a;
            const unsigned count=job?(language?3:2)*(job==2?2:1):0;
            bool bad=w.glyphs().size()!=count;
            for(unsigned i=0;i<w.glyphs().size()&&i<count;++i){
                const unsigned per_line=language?3:2,column=i%per_line,line=i/per_line;
                const unsigned c=std::uint8_t(label[column]),j=c-32;
                const int x=320-shift+(column==0?0:column==1?9:17),y=231+int(line)*17;
                const auto&g=w.glyphs()[i];
                bad|=g.token!=9||g.left!=int(j%16)*17||g.top!=int(j/16)*17||g.right!=int(j%16+1)*17||g.bottom!=int(j/16+1)*17||g.scale_x!=1||g.scale_y!=1||g.x!=x||g.y!=y||g.color!=0xff3f474a||g.mode!=10;
            }
            glyph_failures+=bad;++cases;
        }
    }
    runtime.reset();native_network_set_platform({});
    std::printf("cases=%u cursor_failures=%u glyph_failures=%u style_failures=%u\n",cases,cursor_failures,glyph_failures,style_failures);
    return cursor_failures||glyph_failures||style_failures?1:0;
}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 2;}}
