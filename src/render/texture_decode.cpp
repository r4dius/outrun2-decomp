#include "render/texture_decode.hpp"
#include "platform/load_operation_trace.hpp"
#include "system/dev_hooks.hpp"
#include <algorithm>
#include <cstring>
#if defined(__aarch64__) && defined(__ARM_NEON)
#include <arm_neon.h>
#elif defined(__SSE2__) || defined(_M_X64)
#include <emmintrin.h>
#endif
namespace outrun::render {
namespace {
std::uint32_t le32(const std::uint8_t* p){return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);}
struct DdsLayout {
    TextureImage::Format format{TextureImage::Format::rgba8};
    unsigned block_bytes{};
    bool has_alpha{};
    std::uint32_t width{},height{},file_levels{},requested{},wanted{},faces{};
};
const char* read_layout(const TextureDecodeRequest& q,DdsLayout& layout){
    if(!q.data||q.size<0x80u||std::memcmp(q.data,"DDS ",4)!=0)return "not a DDS file";
    const auto* h=q.data+4;
    const auto flags=le32(h+76),fourcc=le32(h+80);
    if(flags&4u){
        switch(fourcc){
        case 0x31545844u:layout.format=TextureImage::Format::bc1;layout.block_bytes=8u;break;
        case 0x33545844u:layout.format=TextureImage::Format::bc2;layout.block_bytes=16u;break;
        case 0x35545844u:layout.format=TextureImage::Format::bc3;layout.block_bytes=16u;break;
        default:return "unsupported DDS FourCC";
        }
    }else if(le32(h+84)!=32u||le32(h+88)!=0xff0000u||le32(h+92)!=0xff00u||le32(h+96)!=0xffu){
        return "unsupported DDS pixel format";
    }
    if(q.cube!=(le32(h+108)!=0u))return "DDS cube flag differs from the request";
    layout.has_alpha=(flags&1u)!=0u&&le32(h+100)==0xff000000u;
    layout.width=le32(h+12);layout.height=le32(h+8);
    if(!layout.width||!layout.height)return "DDS dimensions are zero";
    layout.file_levels=std::max(1u,le32(h+24));
    layout.faces=q.cube?6u:1u;
    std::uint32_t chain=1;
    for(auto w=layout.width,h=layout.height;w>1u||h>1u;w=std::max(1u,w/2u),h=std::max(1u,h/2u))++chain;
    layout.requested=(q.mip_levels==0u||q.mip_levels==0xffffffffu)?chain:std::min(q.mip_levels,chain);
    layout.wanted=q.omit_generated_levels?std::min(layout.requested,layout.file_levels):layout.requested;
    return nullptr;
}
std::uint32_t box_rgba(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t d){
    constexpr std::uint32_t lanes=0x00ff00ffu,half=0x00020002u;
    const auto even=(a&lanes)+(b&lanes)+(c&lanes)+(d&lanes);
    const auto odd=((a>>8)&lanes)+((b>>8)&lanes)+((c>>8)&lanes)+((d>>8)&lanes);
    return (((even+half)>>2)&lanes)|((((odd+half)>>2)&lanes)<<8);
}

#if defined(__aarch64__) && defined(__ARM_NEON)
uint8x16_t box_four(const std::uint8_t* top,const std::uint8_t* bottom){
    const auto t0=vreinterpretq_u32_u8(vld1q_u8(top)),t1=vreinterpretq_u32_u8(vld1q_u8(top+16u));
    const auto b0=vreinterpretq_u32_u8(vld1q_u8(bottom)),b1=vreinterpretq_u32_u8(vld1q_u8(bottom+16u));
    const auto a=vreinterpretq_u8_u32(vuzp1q_u32(t0,t1)),b=vreinterpretq_u8_u32(vuzp2q_u32(t0,t1));
    const auto c=vreinterpretq_u8_u32(vuzp1q_u32(b0,b1)),d=vreinterpretq_u8_u32(vuzp2q_u32(b0,b1));
    const auto low=vaddq_u16(vaddl_u8(vget_low_u8(a),vget_low_u8(b)),vaddl_u8(vget_low_u8(c),vget_low_u8(d)));
    const auto high=vaddq_u16(vaddl_high_u8(a,b),vaddl_high_u8(c,d));
    return vcombine_u8(vrshrn_n_u16(low,2),vrshrn_n_u16(high,2));
}
#elif defined(__SSE2__) || defined(_M_X64)
__m128i box_two(const std::uint8_t* top,const std::uint8_t* bottom){
    const auto a=_mm_loadu_si128(reinterpret_cast<const __m128i*>(top));
    const auto b=_mm_loadu_si128(reinterpret_cast<const __m128i*>(bottom));
    const auto zero=_mm_setzero_si128();
    const auto low=_mm_add_epi16(_mm_unpacklo_epi8(a,zero),_mm_unpacklo_epi8(b,zero));
    const auto high=_mm_add_epi16(_mm_unpackhi_epi8(a,zero),_mm_unpackhi_epi8(b,zero));
    const auto pairs=_mm_unpacklo_epi64(_mm_add_epi16(low,_mm_srli_si128(low,8)),
                                      _mm_add_epi16(high,_mm_srli_si128(high,8)));
    return _mm_srli_epi16(_mm_add_epi16(pairs,_mm_set1_epi16(2)),2);
}
#endif

void box_mip(const TextureImage::Level& source,TextureImage::Level& destination){
    for(std::uint32_t y=0;y<destination.height;++y){
        const auto* top=source.data.data()+std::size_t(y)*2u*source.width*4u;
        const auto* bottom=top+(source.height>1u?std::size_t(source.width)*4u:0u);
        auto* output=destination.data.data()+std::size_t(y)*destination.width*4u;
        std::uint32_t x=0;
#if defined(__aarch64__) && defined(__ARM_NEON)
        for(;x+4u<=destination.width;x+=4u)
            vst1q_u8(output+x*4u,box_four(top+x*8u,bottom+x*8u));
#elif defined(__SSE2__) || defined(_M_X64)
        for(;x+4u<=destination.width;x+=4u){
            const auto* a=top+x*8u;
            const auto* b=bottom+x*8u;
            _mm_storeu_si128(reinterpret_cast<__m128i*>(output+x*4u),
                _mm_packus_epi16(box_two(a,b),box_two(a+16u,b+16u)));
        }
#endif
        const auto right=source.width>1u?4u:0u;
        for(;x<destination.width;++x){
            const auto* a=top+x*8u;
            const auto* b=bottom+x*8u;
            std::uint32_t first,second,third,fourth;
            std::memcpy(&first,a,4u);std::memcpy(&second,a+right,4u);
            std::memcpy(&third,b,4u);std::memcpy(&fourth,b+right,4u);
            const auto pixel=box_rgba(first,second,third,fourth);
            std::memcpy(output+x*4u,&pixel,4u);
        }
    }
}
template<class Visit>
bool visit_authored_levels(const TextureDecodeRequest& q,const DdsLayout& layout,Visit visit){
    std::size_t offset=0x80u;
    for(unsigned face=0;face<layout.faces;++face){
        auto width=layout.width,height=layout.height;
        for(unsigned level=0;level<layout.file_levels;++level){
            const auto row=layout.block_bytes?std::max(1ull,(width+3ull)/4u)*layout.block_bytes:width*4ull;
            const auto rows=layout.block_bytes?std::max(1ull,(height+3ull)/4u):height;
            const auto remaining=q.size-offset;
            if(row&&rows&&(row>remaining||rows>remaining||row*rows>remaining))return false;
            const auto size=std::size_t(row*rows);
            if(level<layout.wanted)visit(face,width,height,q.data+offset,size);
            offset+=size;
            width=std::max(1u,width/2u);height=std::max(1u,height/2u);
        }
    }
    return true;
}
void rgb565(std::uint16_t c,std::uint8_t* o){
    const unsigned r=(c>>11)&31,g=(c>>5)&63,b=c&31;o[0]=std::uint8_t((r<<3)|(r>>2));o[1]=std::uint8_t((g<<2)|(g>>4));o[2]=std::uint8_t((b<<3)|(b>>2));}
// Colour block of DXT1 (with 1-bit alpha when c0<=c1) / DXT3/5 (always 4 colours).
void colour_block(const std::uint8_t* b,bool dxt1,std::uint8_t out[16][4]){
    const std::uint16_t c0=std::uint16_t(b[0]|(b[1]<<8)),c1=std::uint16_t(b[2]|(b[3]<<8));
    std::uint8_t p[4][4]{};rgb565(c0,p[0]);rgb565(c1,p[1]);p[0][3]=p[1][3]=255;
    if(!dxt1||c0>c1){
        for(unsigned k=0;k<3;++k){p[2][k]=std::uint8_t((2*p[0][k]+p[1][k])/3);p[3][k]=std::uint8_t((p[0][k]+2*p[1][k])/3);}
        p[2][3]=p[3][3]=255;
    }else{
        for(unsigned k=0;k<3;++k)p[2][k]=std::uint8_t((p[0][k]+p[1][k])/2);
        p[2][3]=255;p[3][0]=p[3][1]=p[3][2]=0;p[3][3]=0;
    }
    const std::uint32_t bits=le32(b+4);
    for(unsigned i=0;i<16;++i)std::memcpy(out[i],p[(bits>>(2*i))&3u],4);
}
}
std::vector<std::uint8_t> texture_image_rgba(const TextureImage& t,unsigned face,unsigned level){
    const auto& l=t.faces.at(face).at(level);
    if(t.format==TextureImage::Format::rgba8)return l.data;
    std::vector<std::uint8_t> out(std::size_t(l.width)*l.height*4);
    expand_bc_texture_level(t.format,l.width,l.height,l.data.data(),out.data());
    return out;
}
void expand_bc_texture_level(TextureImage::Format format,std::uint32_t width,std::uint32_t height,
        const std::uint8_t* blocks,std::uint8_t* rgba){
    const std::uint32_t bw=std::max(1u,(width+3)/4),bh=std::max(1u,(height+3)/4);
    const unsigned stride=format==TextureImage::Format::bc1?8u:16u;
    const bool write_blocks=!OR2_ENV_ON("OR2_TEXTURE_BC_PIXEL_REFERENCE");
    const auto complete_width=width&~3u,complete_height=height&~3u;
    for(std::uint32_t by=0;by<bh;++by)for(std::uint32_t bx=0;bx<bw;++bx){
        const std::uint8_t* b=blocks+(by*bw+bx)*stride;
        std::uint8_t px[16][4];
        if(format==TextureImage::Format::bc1)colour_block(b,true,px);
        else{
            colour_block(b+8,false,px);
            if(format==TextureImage::Format::bc2){
                for(unsigned i=0;i<16;++i){const unsigned a=(b[i/2]>>((i&1)*4))&15u;px[i][3]=std::uint8_t(a*17);}
            }else{
                const unsigned a0=b[0],a1=b[1];unsigned a[8]{a0,a1};
                if(a0>a1)for(unsigned k=1;k<7;++k)a[k+1]=((7-k)*a0+k*a1)/7;
                else{for(unsigned k=1;k<5;++k)a[k+1]=((5-k)*a0+k*a1)/5;a[6]=0;a[7]=255;}
                std::uint64_t bits=0;for(unsigned k=0;k<6;++k)bits|=std::uint64_t(b[2+k])<<(8*k);
                for(unsigned i=0;i<16;++i)px[i][3]=std::uint8_t(a[(bits>>(3*i))&7u]);
            }
        }
        const auto block_x=bx*4u,block_y=by*4u;
        if(write_blocks&&block_x<complete_width&&block_y<complete_height){
            auto* destination=rgba+(std::size_t(block_y)*width+block_x)*4u;
            const auto pixel_row=std::size_t(width)*4u;
            for(unsigned row=0;row<4u;++row)
                std::memcpy(destination+row*pixel_row,px[row*4u],16u);
        }else{
            for(unsigned i=0;i<16u;++i){const auto x=block_x+(i&3u),y=block_y+(i>>2u);
                if(x<width&&y<height)std::memcpy(rgba+(std::size_t(y)*width+x)*4u,px[i],4u);}
        }
    }
}
bool view_authored_bc_texture(const TextureDecodeRequest& q,AuthoredBcTexture& output){
    output={};
    DdsLayout layout;
    if(read_layout(q,layout)||!layout.block_bytes||!layout.width||!layout.height||
       layout.file_levels<layout.requested)return false;
    AuthoredBcTexture view{layout.format,layout.width,layout.height,layout.wanted,layout.faces,{}};
    view.data.reserve(std::size_t(layout.faces)*layout.wanted);
    if(!visit_authored_levels(q,layout,[&](unsigned,unsigned w,unsigned h,const std::uint8_t* bytes,std::size_t size){
           view.data.push_back({bytes,size,w,h});
       }))return false;
    output=std::move(view);
    return true;
}
bool describe_texture_image(const TextureDecodeRequest& q,TextureImageDescription& output){
    DdsLayout layout;
    if(read_layout(q,layout)||!visit_authored_levels(q,layout,[](auto...){ }))return false;
    const auto format=layout.file_levels<layout.requested?TextureImage::Format::rgba8:layout.format;
    output={format,layout.width,layout.height,layout.wanted};
    return true;
}

bool decode_texture_image(const TextureDecodeRequest& q,TextureImage& t,std::string& error){
    platform::LoadOperationTrace timing("DDS parse and mip generation");
    t=TextureImage{};
    DdsLayout layout;
    if(const auto* failure=read_layout(q,layout)){error=failure;return false;}
    t.format=layout.format;t.cube=q.cube;t.width=layout.width;t.height=layout.height;t.levels=layout.wanted;
    t.faces.resize(layout.faces);
    if(!visit_authored_levels(q,layout,[&](unsigned face,unsigned w,unsigned h,const std::uint8_t* bytes,std::size_t size){
        TextureImage::Level level{w,h,std::vector<std::uint8_t>(bytes,bytes+size)};
        if(!layout.block_bytes){ // B,G,R,A -> R,G,B,A, a word at a time
            const std::uint32_t opaque=layout.has_alpha?0u:0xff000000u;
            for(std::size_t k=0;k+4<=level.data.size();k+=4){
                std::uint32_t v;std::memcpy(&v,level.data.data()+k,4);
                v=(v&0xff00ff00u)|((v>>16)&0xffu)|((v&0xffu)<<16)|opaque;
                std::memcpy(level.data.data()+k,&v,4);
            }
        }
        t.faces[face].push_back(std::move(level));
    })){
        error="DDS file shorter than its levels";return false;
    }
    if(layout.file_levels<layout.requested&&layout.block_bytes){
        // Match the original upload format even when the generated tail can be omitted.
        for(unsigned f=0;f<layout.faces;++f)for(unsigned l=0;l<t.faces[f].size();++l){auto rgba=texture_image_rgba(t,f,l);t.faces[f][l].data=std::move(rgba);}
        t.format=TextureImage::Format::rgba8;
    }
    if(layout.file_levels<layout.wanted){
        const auto filter=q.mip_filter;
        const bool fast_box=filter==TextureMipFilter::Box&&!OR2_ENV_ON("OR2_TEXTURE_MIP_BOX_REFERENCE");
        for(unsigned f=0;f<layout.faces;++f)while(t.faces[f].size()<layout.wanted){
            const auto& src=t.faces[f].back();
            TextureImage::Level lv{std::max(1u,src.width/2),std::max(1u,src.height/2),{}};
            lv.data.resize(std::size_t(lv.width)*lv.height*4);
            if(fast_box)box_mip(src,lv);
            else for(std::uint32_t y=0;y<lv.height;++y)for(std::uint32_t x=0;x<lv.width;++x)for(unsigned c=0;c<4;++c){
                unsigned v;
                if(filter==TextureMipFilter::Copy)v=src.data[(std::size_t(y)*src.width+x)*4+c]; // NONE: no scaling, top-left part
                else if(filter==TextureMipFilter::Nearest)v=src.data[(std::size_t(std::min(y*2,src.height-1))*src.width+std::min(x*2,src.width-1))*4+c];
                else{unsigned s=0;for(unsigned dy=0;dy<2;++dy)for(unsigned dx=0;dx<2;++dx)
                        s+=src.data[(std::size_t(std::min(y*2+dy,src.height-1))*src.width+std::min(x*2+dx,src.width-1))*4+c];v=(s+2)/4;}
                lv.data[(std::size_t(y)*lv.width+x)*4+c]=std::uint8_t(v);
            }
            t.faces[f].push_back(std::move(lv));
        }
    }
    return true;
}
}
