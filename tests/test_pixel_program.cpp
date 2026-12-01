#include "platform/pc_pixel_program.hpp"
#include "platform/pc_pixel_block_cache.hpp"
#include "platform/pc_pixel_shape_cache.hpp"
#include "platform/pc_render_flush.hpp"
#include "platform/pc_vertex_shader_setup.hpp"
#include "system/exe_image.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace outrun::platform;
namespace {
unsigned checks;
void check(bool value,const char* message){++checks;if(!value){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
}
int main(){
    check(exe_image_loaded()||exe_image_autoload(),"Owned EXE data is required");
    std::uint32_t random=0x410b00u;
    auto next=[&]{random=random*1664525u+1013904223u;return random;};
    for(unsigned variant=0;variant<16;++variant)for(unsigned pattern=0;pattern<96;++pattern){
        render_state::PixelPipeline pipeline{};auto& block=pipeline.block;
        const bool v14=(variant&1u)!=0;
        const unsigned colour_table=v14?0x61f440u:0x61f320u,alpha_table=v14?0x61f2b0u:0x61f240u,bound_table=v14?0x61f5d0u:0x61f560u;
        block.slots=0x11100u|pattern%10u;
        block.bound_mask=pc_shader_data_u32(bound_table+(pattern%9u)*12u);
        for(unsigned i=0;i<9;++i){
            const auto colour=colour_table+((pattern+i*7u)%24u)*12u,alpha=alpha_table+((pattern*3u+i)%9u)*12u;
            block.colour_op[i]=pc_shader_data_u32(colour);block.colour_arg[i]=pc_shader_data_u32(colour+4u);
            block.alpha_op[i]=pc_shader_data_u32(alpha);block.alpha_arg[i]=pc_shader_data_u32(alpha+4u);
            block.constant_a[i]=next();block.constant_b[i]=next();
        }
        for(auto& word:block.unknown_89bc4c)word=next();
        for(auto& word:block.unknown_89bce4)word=next();
        for(auto& word:block.unknown_89bd1c)word=next();
        if(pattern%8u==0u){
            block.slots=0x11102u;block.bound_mask|=1u;
            block.colour_op[0]=0x5080000u;block.colour_arg[0]=0x50u;
            block.colour_op[1]=0x5380000u;block.colour_arg[1]=0x20050u;
        }
        if(pattern%8u==1u){block.slots=0x11101u;block.bound_mask|=1u;block.colour_op[0]=0u;block.colour_arg[0]=0x50u;}
        const auto original=pc_pixel_program_tokens(pipeline,variant);
        const auto key=PcPixelBlockCache::program_key(block);
        auto projected=pipeline;std::memcpy(&projected.block,key.data(),key.size());
        check(original==pc_pixel_program_tokens(projected,variant),"Code key retains the actual linked shader tokens");
        check(!original.empty()&&original.front()==(v14?0xffff0104u:0xffff0101u)&&original.back()==0xffffu,"Program has the original version and terminator");
        for(auto& word:projected.block.constant_a)word=next();
        for(auto& word:projected.block.constant_b)word=next();
        check(original==pc_pixel_program_tokens(projected,variant),"Uniform values remain independent of program linking");
    }
    for(unsigned slots=10;slots<16;++slots){
        render_state::CombinerBlock block{};auto* bytes=reinterpret_cast<unsigned char*>(&block);
        for(unsigned i=0;i<sizeof block;++i)bytes[i]=static_cast<unsigned char>(next());
        block.slots=0x11100u|slots;const auto key=PcPixelBlockCache::program_key(block);
        check(std::memcmp(&block,key.data(),sizeof block)==0,"Exceptional slot counts retain every legacy byte");
    }
    PcPixelShapeCache shapes;
    for(unsigned variant=0;variant<16;++variant)for(unsigned pattern=0;pattern<128;++pattern){
        render_state::PixelPipeline pipeline{};
        auto* history=reinterpret_cast<unsigned char*>(&pipeline.block);
        for(unsigned byte=0;byte<sizeof pipeline.block;++byte)history[byte]=static_cast<unsigned char>(next());
        for(unsigned s=0;s<5;++s){auto& stage=pipeline.stage[s];stage.colour_count=(next()>>27)&1u;stage.alpha_count=(next()>>27)&1u;
            auto& entry=stage.entry[0];entry.colour_op=pc_shader_data_u32(0x61f440u+((pattern+s)%24u)*12u);entry.colour_arg=pc_shader_data_u32(0x61f444u+((pattern+s)%24u)*12u);
            entry.alpha_op=pc_shader_data_u32(0x61f2b0u+((pattern+s)%9u)*12u);entry.alpha_arg=pc_shader_data_u32(0x61f2b4u+((pattern+s)%9u)*12u);
            entry.constant_a=next();entry.constant_b=next();}
        pipeline.stage[0].colour_count=pipeline.stage[0].alpha_count=1;
        for(auto& texture:pipeline.texture)texture.bound=(next()>>31)&1u;
        const bool skip=pattern&1u;pc_pixel_program_build_block(pipeline,skip);
        PcPixelShapeCache::Key key;check(PcPixelShapeCache::key(pipeline,variant,skip,key),"Single-entry stage shape is eligible");
        unsigned slot;shapes.find(key,slot);shapes.remember(slot,key,pipeline.block,pattern,false);
        check(shapes.find(key,slot)&&shapes.entry(slot).shader==pattern,"Shape cache retains the exact selected handle");
        auto changed=pipeline;
        for(auto& stage:changed.stage){stage.entry[0].constant_a=next();stage.entry[0].constant_b=next();}
        PcPixelShapeCache::Key changed_key;check(PcPixelShapeCache::key(changed,variant,skip,changed_key)&&key==changed_key,"Uniform changes do not change code identity");
        auto expected=changed;pc_pixel_program_build_block(expected,skip);
        const auto constants=PcPixelShapeCache::constants(changed,skip);
        PcPixelShapeCache::materialize(changed.block,shapes.entry(slot),constants);
        check(std::memcmp(&changed.block,&expected.block,sizeof expected.block)==0,"Deferred block exactly matches original assembly, including history");
        check(pc_pixel_program_tokens(changed,variant)==pc_pixel_program_tokens(expected,variant),"Materialized shape retains the actual linked tokens");
        auto other=changed;other.stage[0].entry[0].colour_arg^=0x10u;
        PcPixelShapeCache::Key other_key;check(PcPixelShapeCache::key(other,variant,skip,other_key)&&other_key!=key,"Every active code change leaves the previous key");
        other=changed;other.stage[0].colour_count=2;check(!PcPixelShapeCache::key(other,variant,skip,other_key),"Complex stages keep the legacy path");
        other=changed;other.texture[0].bound=2;check(!PcPixelShapeCache::key(other,variant,skip,other_key),"Exceptional binding words keep the legacy path");
        if(variant==0&&pattern<8){
            PcRenderGlobals globals;auto& live=globals.pixel();live=changed;
            globals.pixel_shapes.remember(slot,key,pipeline.block,1,false);
            const auto saved=expected.block;globals.defer_pixel_block(slot,live,skip);
            live.stage[0].entry[0].constant_a^=0x12345678u; // a later stage update must not change the captured block
            (void)globals.w(0x89bc54u);
            check(std::memcmp(&live.block,&saved,sizeof saved)==0,"Raw PC-address reads materialize captured constants before later stage updates");
            live=changed;globals.defer_pixel_block(slot,live,skip);
            for(auto* words:{live.block.alpha_op,live.block.alpha_arg,live.block.colour_op,live.block.colour_arg,live.block.constant_a,live.block.constant_b})
                for(unsigned i=0;i<9;++i)words[i]=0xdeadbeefu;
            check(globals.span(0x89bc24u,0x110u)!=nullptr&&std::memcmp(&live.block,&saved,sizeof saved)==0,"Spans overlapping the combiner materialize its exact bytes");
            live=changed;globals.defer_pixel_block(slot,live,skip);
            for(auto* words:{live.block.alpha_op,live.block.alpha_arg,live.block.colour_op,live.block.colour_arg,live.block.constant_a,live.block.constant_b})
                for(unsigned i=0;i<9;++i)words[i]=0xdeadbeefu;
            check(std::memcmp(&globals.pixel().block,&saved,sizeof saved)==0,"Public pipeline access materializes its exact bytes");
        }
    }
    std::printf("Pixel program keys: %u checks; actual linked tokens, 16 variants, constants/history, paint/glass and legacy overflow fallback\n",checks);
}
