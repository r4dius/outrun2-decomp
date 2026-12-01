// Link real course draw pairs, including PC/arcade vertex formats sharing a shader.
#include "enhancements/arcade_models.hpp"
#include "platform/pc_pmt_loader.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/retail_asset_store.hpp"
#include "system/exe_image.hpp"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <stdexcept>
using Bytes=std::vector<std::uint8_t>;
static unsigned checks,draws,files,peak,arcade_draws,pc_legacy_skips;
static void check(bool ok,const char* message){++checks;if(!ok)throw std::runtime_error(message);}
static Bytes read(const std::string& path){std::ifstream f(path,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){try{
    using namespace outrun::platform;
    check(argc==3,"Provide owned PC and arcade asset roots");
    check(exe_image_loaded(),"Owned executable shader tables are loaded");
    for(const auto* code:{"palm","lake","alpi","cast","fore","dese","clou","indu","snow","ghos","tuli","metr","ruin","impe","cape",
                         "beac","sanf","yose","niag","sequ","gran","mach","lasv","alas","amaz","east","maya","prin","flor","newy"}){
        PcSoftD3D9Device device(8,8);device.count_only=true;PcShaderCache cache{};
        for(bool arcade:{false,true})for(const auto* part:{"cs_cs","cs_env"}){
            const auto relative=std::string("stage/")+code+"/"+part+"_"+code+"_pmt.sz";
            Bytes file;
            if(arcade)check(outrun::enhancements::arcade_model_file(argv[2],relative,std::string(argv[1])+"/"+relative,file),"Convert actual arcade course bank");
            else check(retail_asset_inflate_sz(read(std::string(argv[1])+"/"+relative),file),"Inflate actual PC course bank");
            outrun::driving::Bytes header(file.data(),file.size());const auto system_size=header.u32(8);
            PcPmtResources bank;bank.system.assign(file.begin()+16,file.begin()+16+system_size);
            bank.video=file.data()+16+system_size;bank.video_size=file.size()-16-system_size;
            PcPmtLoadCursor cursor{};pmt_objects_begin_42e490(bank,cursor);
            while(!pmt_objects_step_42e4f0(bank,cursor,device,cache,{})){}
            auto data=bank.view();
            for(unsigned object=0;object<bank.object_count_0c;++object){
                const auto o=24+object*60,info=data.u32(o+24),prims=data.u32(o+36),draw_table=data.u32(o+40);
                const auto groups=data.u32(o+48),materials=data.u32(info+44),shader_records=data.u32(o+12);
                for(unsigned at=prims;at+20<=draw_table;at+=20){
                    const auto group=data.u32(at),stride=data.u32(groups+group*44+36);
                    for(unsigned pass=0;pass<2;++pass)for(unsigned k=0;k<data.u32(at+12+pass*4);++k){
                        const auto draw=draw_table+(data.u32(at+4+pass*4)+k)*32,material=data.u32(draw+4);
                        const auto declaration=data.u32(shader_records+(group*materials+material)*24+4);
                        PcVertexDeclaration elements{};const auto n=device.get_declaration(declaration,elements.data());
                        check(n>=2&&n<=elements.size(),"Real course draw has a valid declaration");
                        const auto& last=elements[n-2];const unsigned sizes[]{4,8,12,16,4};
                        const auto size=last.offset+(last.type<5?sizes[last.type]:0);
                        if(stride!=size&&arcade)std::fprintf(stderr,"%s %s %s object=%u group=%u material=%u stride=%u declaration=%u\n",
                            code,part,arcade?"arcade":"PC",object,group,material,stride,size);
                        if(arcade){check(stride==size,"Converted arcade draw would be silently skipped by 404700");++arcade_draws;}
                        else pc_legacy_skips+=stride!=size;
                        ++draws;
                    }
                }
            }
            ++files;peak=std::max(peak,cache.count);pmt_objects_release(bank,device);
        }
        check(device.errors.empty(),"Real course linking has no device errors");shader_cache_release_40f650(cache,device);
    }
    check(files==120&&draws>10000,"All thirty courses and both environment banks are nonempty");
    std::printf("arcade_shader_layouts: %u checks; %u actual draws; %u banks; peak %u cache entries; arcade draws %u; PC legacy skips %u (reported, not arcade validation)\n",checks,draws,files,peak,arcade_draws,pc_legacy_skips);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Layout regression: %s\n",e.what());return 1;}}
