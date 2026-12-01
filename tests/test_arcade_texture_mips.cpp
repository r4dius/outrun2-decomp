#include "platform/pc_pmt_loader.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "enhancements/texture_packs.hpp"
#include <cstdio>
#include <cstdlib>
using namespace outrun;
static unsigned checks;
static void check(bool ok,const char* text){++checks;if(!ok){std::fprintf(stderr,"FAIL: %s\n",text);std::exit(1);}}
static std::vector<std::uint8_t> dds(unsigned levels=10){
    std::size_t size=128;for(unsigned level=0,w=512;level<levels;++level,w/=2)size+=std::max(1u,(w+3)/4)*std::max(1u,(w+3)/4)*8;
    std::vector<std::uint8_t> out(size);driving::Bytes b(out.data(),out.size());
    b.put32(0,0x20534444);b.put32(4,124);b.put32(8,0xa1007);b.put32(12,512);b.put32(16,512);b.put32(20,512*512/2);
    b.put32(28,levels);b.put32(76,32);b.put32(80,4);b.put32(84,0x31545844);b.put32(108,0x401008);return out;
}
int main(){
    auto arcade=dds(),pc=dds();const auto pc_offset=std::uint32_t(arcade.size());
    driving::Bytes tag(arcade.data(),arcade.size());tag.put32(0x20,0x4132524f);tag.put32(0x24,0x5032524f);
    tag.put32(0x28,pc_offset);tag.put32(0x2c,std::uint32_t(pc.size()));
    std::vector<std::uint8_t> video=arcade;video.insert(video.end(),pc.begin(),pc.end());
    platform::PcPmtResources bank;bank.system.resize(32);bank.video=video.data();bank.video_size=video.size();
    bank.texture_records_04=0;bank.view().put32(4,0);bank.view().put32(16,std::uint32_t(arcade.size()-128));
    platform::PcSoftD3D9Device device(8,8);unsigned w=0,h=0;
    for(int mode:{1,0,1,0}){
        enhancements::texture_packs_choose_arcade(mode);
        const auto texture=platform::pmt_texture_create(bank,0,device);
        check(texture!=0,"Create a mixed-bank texture through the real loader");
        check(device.texture_level_size(texture,3,w,h)&&w==64&&h==64,"Both versions retain their first four levels");
        check(device.texture_level_size(texture,9,w,h)==bool(mode),"Only the arcade picture retains the authored tail to 1x1");
        if(mode)check(w==1&&h==1,"The complete arcade chain reaches the original final mip");
        else check(!device.texture_level_size(texture,4,w,h),"The PC fallback retains the EXE's four-level behavior");
        device.release(texture);
    }
    // A deliberately partial arcade chain must not acquire invented tail levels.
    auto partial=dds(7);driving::Bytes partial_tag(partial.data(),partial.size());partial_tag.put32(0x20,0x4132524f);
    bank.video=partial.data();bank.video_size=partial.size();bank.view().put32(16,std::uint32_t(partial.size()-128));
    enhancements::texture_packs_choose_arcade(1);
    const auto texture=platform::pmt_texture_create(bank,0,device);
    check(texture!=0,"Load an authored partial arcade chain");
    check(device.texture_level_size(texture,6,w,h)&&w==8&&h==8,"Keep its actual final authored level");
    check(!device.texture_level_size(texture,7,w,h),"Do not generate levels absent from the original arcade texture");
    device.release(texture);
    enhancements::texture_packs_choose_arcade(-1);
    check(device.errors.empty(),"Repeated PC/arcade switches do not introduce device errors");
    std::printf("arcade texture mips: %u checks\n",checks);return 0;
}
