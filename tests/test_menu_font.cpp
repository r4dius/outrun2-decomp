#include "enhancements/menu_font.hpp"
#include "enhancements/menu_font_labels.hpp"
#include "enhancements/menu_font_composite.hpp"
#include "platform/frontend_window.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <new>

namespace {bool watch_top_rgba{};unsigned top_rgba_allocations{};}
void* operator new(std::size_t size){
    // MSVC's vector allocator may include up to one cache line of alignment
    // bookkeeping in the underlying allocation request.
    if(watch_top_rgba&&size>=512u*512u*4&&size<=512u*512u*4+64u)++top_rgba_allocations;
    if(auto* memory=std::malloc(size?size:1))return memory;throw std::bad_alloc();
}
void operator delete(void* memory)noexcept{std::free(memory);}
void operator delete(void* memory,std::size_t)noexcept{std::free(memory);}

using namespace outrun;
namespace {
bool same_texture(const platform::PcDdsTexture& a,const platform::PcDdsTexture& b){
    if(a.format!=b.format||a.cube!=b.cube||a.width!=b.width||a.height!=b.height||a.levels!=b.levels||a.faces.size()!=b.faces.size())return false;
    for(unsigned face=0;face<a.faces.size();++face){
        if(a.faces[face].size()!=b.faces[face].size())return false;
        for(unsigned level=0;level<a.faces[face].size();++level){const auto& x=a.faces[face][level];const auto& y=b.faces[face][level];
            if(x.width!=y.width||x.height!=y.height||x.data!=y.data)return false;}}
    return true;
}
struct FallbackDevice:platform::PcSoftD3D9Device {
    FallbackDevice():PcSoftD3D9Device(8,8){}
    bool retained(std::uint32_t handle,const platform::PcDdsTexture& expected,
                  const std::vector<std::vector<std::vector<std::uint8_t>>>& rgba)const{
        const auto* value=object(handle);return value&&same_texture(value->texture,expected)&&value->rgba==rgba;
    }
};
bool prefetched_composite_contract(const platform::PcTextureFileRequest& fresh,const std::vector<std::uint8_t>& expected){
    const auto fail=[](const char* why){std::fprintf(stderr,"Menu composite: %s\n",why);return false;};
    auto decoded=std::make_shared<platform::PcDecodedTextureFile>();decoded->request=fresh;
    if(!platform::pc_take_texture_file(*decoded)||decoded->state!=2||decoded->rgba.empty()||decoded->rgba[0].empty())return fail("fixture decode incomplete");
    const auto texture=decoded->texture;const auto rgba=decoded->rgba;
    const auto* texture_storage=decoded->texture.faces[0][0].data.data();const auto* rgba_storage=decoded->rgba[0][0].data();
    auto request=fresh;request.data=nullptr;request.size=0;request.decoded=decoded;
    std::vector<std::uint8_t> out;top_rgba_allocations=0;watch_top_rgba=true;
    const bool complete=enhancements::menu_font_licence_card(0x44,65,request,out);watch_top_rgba=false;
    if(!complete||out!=expected)return fail("completed prefetched input reparsed or changed the composite pixels");
    if(top_rgba_allocations!=0)return fail("completed RGBA was copied or decoded again");
    if(!same_texture(decoded->texture,texture)||decoded->rgba!=rgba||decoded->texture.faces[0][0].data.data()!=texture_storage||
       decoded->rgba[0][0].data()!=rgba_storage)return fail("successful optional composite consumed upload ownership");

    // A missing/invalid cached level may be derived locally, never moved out
    // of the completed texture or written back into another consumer's cache.
    for(bool malformed:{false,true}){
        decoded->rgba[0][0]=malformed?std::vector<std::uint8_t>{1,2,3}:std::vector<std::uint8_t>{};
        const auto before=decoded->rgba;top_rgba_allocations=0;watch_top_rgba=true;
        const bool done=enhancements::menu_font_licence_card(0x44,65,request,out);watch_top_rgba=false;
        if(!done||out!=expected||top_rgba_allocations!=1||decoded->rgba!=before||!same_texture(decoded->texture,texture))
            return fail("local RGBA fallback changed the completed upload or decoded more than once");
    }

    // An unsupported optional card must leave both representations usable by
    // the real ordinary creator, even when the original file span is gone.
    std::vector<std::uint8_t> small(fresh.data,fresh.data+128);small.resize(128+16);
    for(unsigned i=128;i<small.size();++i)small[i]=std::uint8_t(17u+i*3u);
    const auto put=[&](unsigned at,unsigned value){std::memcpy(small.data()+at,&value,4);};put(12,2);put(16,2);put(20,8);
    auto ordinary=fresh;ordinary.data=small.data();ordinary.size=std::uint32_t(small.size());
    auto unsupported=std::make_shared<platform::PcDecodedTextureFile>();unsupported->request=ordinary;
    if(!platform::pc_take_texture_file(*unsupported))return fail("ordinary fallback fixture invalid");
    const auto original_texture=unsupported->texture;const auto original_rgba=unsupported->rgba;
    ordinary.data=nullptr;ordinary.size=0;ordinary.decoded=unsupported;std::vector<std::uint8_t> untouched{7,8,9};
    if(enhancements::menu_font_licence_card(0x44,65,ordinary,untouched)||untouched!=std::vector<std::uint8_t>{7,8,9}||
       !same_texture(unsupported->texture,original_texture)||unsupported->rgba!=original_rgba)
        return fail("refused dimensions consumed or changed ordinary fallback input");
    FallbackDevice device;const auto handle=device.create_texture_from_file(ordinary);
    if(!handle||!device.errors.empty()||!device.retained(handle,original_texture,original_rgba))return fail("ordinary backend could not consume the refused prefetched upload");

    auto failed=std::make_shared<platform::PcDecodedTextureFile>();failed->state=2;failed->ok=false;failed->error="injected completed decode failure";
    auto rejected=fresh;rejected.decoded=failed;
    if(enhancements::menu_font_licence_card(0x44,65,rejected,untouched)||untouched!=std::vector<std::uint8_t>{7,8,9}||failed->error!="injected completed decode failure")
        return fail("failed completed decode was ignored or its fallback state changed");
    return true;
}
}
int main(){
    platform::FrontendFont font; font.token=9;font.width=font.height=17;font.first=32;
    font.spacing_x=2;font.metrics.resize(192,{0,17});font.kerning.resize(192*192,0);
    // A normal launch must retain every original font path. The workshop is
    // an explicit development opt-in, not a saved or exposed game option.
    std::vector<std::uint8_t> retail_dds;
    if(enhancements::menu_font_enabled()||enhancements::apply_menu_font(font)||enhancements::menu_font_dds(retail_dds)||
       enhancements::menu_font_image_label(0x440001,0,90,440,133)||!font.layout_metrics.empty())return 31;
    platform::dev_hooks().experimental_menu_font=true;
    if(!enhancements::apply_menu_font(font)||font.atlas_cell_width!=18||font.height!=17)return 1;
    platform::FrontendTextStyle style;style.scale_x=1.25f;style.clip_right=20000;
    platform::FrontendTextCursor cursor{10,10,20};
    const float advance=font.layout_metrics['i'-32][1]*style.scale_x;
    std::string text(100,'i');std::vector<platform::FrontendGlyph> glyphs;
    if(!platform::frontend_text_draw_advance(font,style,cursor,text,glyphs)||glyphs.size()!=100)return 2;
    if(std::fabs(float(cursor.x)+cursor.fractional_x-(10+100*advance))>.001f)return 3;
    if(platform::frontend_text_width_42c480(font,style,text)!=int(100*advance))return 4;
    for(unsigned i=0;i<glyphs.size();++i){
        const float expected=10+float(i)*advance+font.layout_metrics['i'-32][0]*style.scale_x;
        if(std::fabs(glyphs[i].x-expected)>.001f||glyphs[i].bottom-glyphs[i].top!=18)return 5;
    }
    const auto space=font.layout_metrics[0][1];
    if(space<=0||space>=font.width)return 6;
    for(const unsigned code:{0x7bu,0x7du,0x7eu,0xbeu,0xc7u}){
        platform::FrontendGlyph glyph;
        if(!platform::frontend_text_glyph_42c860(font,style,{10,10,20},std::uint8_t(code),glyph))return 7;
        if(glyph.left!=int((code-32)&15)*18||glyph.top!=int((code-32)>>4)*18)return 8;
        if(font.layout_metrics[code-32][1]<=0)return 9;
    }
    platform::FrontendFont original=font;original.token=2;
    if(enhancements::apply_menu_font(original))return 10;
    std::vector<std::uint8_t> dds;
    if(!enhancements::menu_font_dds(dds)||dds.size()<128||std::memcmp(dds.data(),"DDS ",4))return 11;
    unsigned width{},height{};std::memcpy(&width,dds.data()+16,4);std::memcpy(&height,dds.data()+12,4);
    if(width!=4096||height!=2048||dds.size()!=128+std::size_t(width)*height*4)return 12;
    bool visible=false;for(std::size_t i=131;i<dds.size();i+=4)if(dds[i]){visible=true;break;}
    if(!visible)return 13;
    platform::FrontendFontPack fonts;fonts.fonts[9]=font;
    std::array<std::uint8_t,platform::PcFrontendWindowBytes> storage{};
    driving::Bytes window(storage.data(),storage.size());
    window.put8(0x34,1);window.putf(0x1280,100);window.putf(0x1284,50);
    window.put16(0x36,400);window.put16(0x38,250);window.put32(0x3c,10);
    for(const unsigned off:{0x48u,0x4d4u,0x960u,0xdecu}){
        auto widget=window.sub(off,platform::PcTextWidgetBytes);
        platform::frontend_text_init_48e640(widget);
        if(!platform::frontend_text_set_48f280(widget,"",9,~0u))return 14;
    }
    platform::FrontendWindowFooterLayout footer;
    footer.text_gap=9.5f;footer.icon_size=30;footer.left_icon_x=23;footer.right_icon_x=-29;
    for(const bool left:{true,false}){
        window.put8(0x42,left);window.put8(0x41,!left);
        const auto off=left?0xdecu:0x960u;
        auto widget=window.sub(off,platform::PcTextWidgetBytes);
        if(!platform::frontend_text_set_48f280(widget,left?"RESET":"BACK",9,~0u))return 15;
        widget.putf(0x34,left?145:455);widget.putf(0x38,262);widget.putf(0x478,1.3f);
        std::vector<platform::FrontendWindowIcon> icons;
        std::vector<platform::FrontendListImage> images;
        platform::FrontendTextLines lines;glyphs.clear();
        if(!platform::frontend_window_display_48c5f0(window,fonts,lines,glyphs,images,icons,footer)||icons.size()!=1)return 16;
        float low=INFINITY,high=-INFINITY;
        for(const auto& g:glyphs){
            const auto cell=(g.top/18)*16+g.left/18;
            low=std::min(low,g.x+font.layout_ink[cell][0]*g.scale_x);
            high=std::max(high,g.x+font.layout_ink[cell][1]*g.scale_x);
        }
        const float centre=icons[0].x+320,half=icons[0].size*.5f;
        const float gap=left?low-(centre+half):(centre-half)-high;
        if(std::fabs(gap-9.5f)>.0001f||widget.f32(0x34)!=(left?145.f:455.f))return 17;
    }
    // Complete ordinary labels are converted wherever the same sprite is
    // reused. Partial crops and decorative heading textures stay authored.
    const auto compact=enhancements::menu_font_label_bitmap("AA");
    const auto spaced=enhancements::menu_font_label_bitmap("AA",17,0,2,0);
    const auto word=enhancements::menu_font_label_bitmap("A A");
    const auto word_wide=enhancements::menu_font_label_bitmap("A A",17,0,0,5);
    const auto no_word=enhancements::menu_font_label_bitmap("AA",17,0,0,5);
    if(spaced.width<=compact.width||word_wide.width<word.width+4.9f||no_word.width!=compact.width)return 28;
    // A word texture must retain every source alpha sample, even when its
    // first glyph has a negative bearing. This caught AUTOMATIC's cut A.
    const auto& atlas=enhancements::menu_font_alpha();
    for(unsigned code=33;code<224;++code){
        const auto bitmap=enhancements::menu_font_label_bitmap(std::string(1,char(code)));
        std::uint64_t source_sum=0,word_sum=0;
        const unsigned cell=code-32,x0=(cell&15)*18*8,y0=(cell>>4)*18*8;
        for(unsigned y=0;y<18*8;++y)for(unsigned x=0;x<18*8;++x)source_sum+=atlas[(y0+y)*4096+x0+x];
        if(bitmap.dds)for(std::size_t i=131;i<bitmap.dds->size();i+=4)word_sum+=(*bitmap.dds)[i];
        if(source_sum!=word_sum){std::fprintf(stderr,"Clipped glyph %u: %llu / %llu\n",code,(unsigned long long)word_sum,(unsigned long long)source_sum);return 30;}
    }
    for(const auto& label:enhancements::MenuFontImageLabels){
        if(enhancements::menu_font_image_label(label.token,label.left,label.top,label.right,label.bottom)!=&label)return 18;
        if(enhancements::menu_font_image_label(label.token,label.left+1,label.top,label.right,label.bottom))return 19;
        const auto bitmap=enhancements::menu_font_label_bitmap(label.text);
        if(!bitmap.dds||bitmap.width<=0||bitmap.height<=0||bitmap.height>200){std::fprintf(stderr,"Invalid label %08x %s: %f x %f\n",label.token,label.text,bitmap.width,bitmap.height);return 20;}
        unsigned w{},h{};std::memcpy(&w,bitmap.dds->data()+16,4);std::memcpy(&h,bitmap.dds->data()+12,4);
        if(bitmap.dds->size()!=128+std::size_t(w)*h*4||w!=unsigned(bitmap.width*8)||h!=unsigned(bitmap.height*8))return 21;
        bool ink=false;for(std::size_t i=131;i<bitmap.dds->size();i+=4)ink|=(*bitmap.dds)[i]!=0;
        if(!ink)return 22;
    }
    if(enhancements::menu_font_image_label(0x44002c,0,279,200,314))return 23;
    if(enhancements::menu_font_label_bitmap("").dds)return 24;
    const auto paragraph=enhancements::menu_font_label_bitmap("FIRST LINE\nSecond line",23.f,2);
    if(!paragraph.dds||paragraph.height<30.f)return 25;
    // Every ordinary main carousel caption uses the same grey, including
    // Options, Rankings and OutRun2SP; compressed source colour noise is not a style.
    for(const auto& label:enhancements::MenuFontImageLabels)
        if(std::string_view(label.text)=="SINGLE PLAYER"&&label.cap_height==16&&label.color!=0x3f474a)return 26;
    platform::dev_hooks().original_menu_font=true;
    if(enhancements::menu_font_image_label(0x440001,0,90,440,133)||enhancements::apply_menu_font(font)||enhancements::menu_font_dds(dds))return 27;
    platform::dev_hooks().original_menu_font=false;
    // Baked-in licence labels must produce a DDS accepted by the same decoder
    // as the actual renderers; unsupported channel masks used to abort the UI.
    std::vector<std::uint8_t> card(128+512*512*4,255);
    std::fill(card.begin(),card.begin()+128,0);
    const auto put=[&](unsigned at,unsigned value){std::memcpy(card.data()+at,&value,4);};
    std::memcpy(card.data(),"DDS ",4);put(4,124);put(8,0x100f);put(12,512);put(16,512);put(20,2048);
    put(76,32);put(80,0x41);put(88,32);put(92,0x00ff0000);put(96,0x0000ff00);put(100,0x000000ff);put(104,0xff000000);put(108,0x1000);
    platform::PcTextureFileRequest request{};request.data=card.data();request.size=card.size();
    request.width=request.height=~0u;request.mip_levels=1;
    std::vector<std::uint8_t> patched;
    if(enhancements::menu_font_licence_card(0x44,64,request,patched)||!enhancements::menu_font_licence_card(0x44,65,request,patched))return 28;
    if(!prefetched_composite_contract(request,patched))return 32;
    request.data=patched.data();request.size=patched.size();
    platform::PcDdsTexture decoded;std::string error;
    if(!platform::pc_d3dx_texture_from_file(request,decoded,error)||decoded.width!=4096||decoded.height!=4096)return 29;
    std::puts("Menu font: natural spacing, artwork, atlas, footer gaps and ordinary sprite labels passed; decorative images retained.");
}
