// Offline layout workbench: the game's window, row, font and sprite renderers.
// Reads only owned retail data. Requests and derived previews stay outside src/assets.
#include "platform/frontend_window.hpp"
#include "platform/frontend_title_widgets.hpp"
#include "platform/pc_sprite_2d.hpp"
#include "platform/pc_soft_d3d9.hpp"
#include "platform/retail_gpu_cache.hpp"
#include "enhancements/enhancements_menu.hpp"
#include "enhancements/button_icons.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/settings_rows.hpp"
#include "enhancements/camera_views.hpp"
#include "enhancements/texture_packs.hpp"
#include "enhancements/language.hpp"
#include "enhancements/menu_font_labels.hpp"
#include "system/exe_image.hpp"
#include "system/dev_hooks.hpp"
#include "platform/native_runtime.hpp"
#include "platform/pc_network.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iostream>
#include <iomanip>
#include <set>
#include <map>
#include <memory>
#include <cstring>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <zlib.h>
#include "native_choices.hpp"
using namespace outrun;
namespace fs=std::filesystem;
using driving::Bytes;
static std::string quote(const std::string& s){std::string o="\"";for(unsigned char c:s){if(c=='"'||c=='\\')o+='\\';if(c=='\n')o+="\\n";else if(c>=32)o+=char(c);}return o+'"';}
static std::vector<unsigned char> inflated(const fs::path& p){std::ifstream f(p,std::ios::binary);std::vector<unsigned char>b((std::istreambuf_iterator<char>(f)),{}),out(32<<20);uLongf n=out.size();if(b.empty()||uncompress(out.data(),&n,b.data(),b.size())!=Z_OK)throw std::runtime_error("Cannot inflate "+p.string());out.resize(n);return out;}
static unsigned word(const unsigned char* p){unsigned v;std::memcpy(&v,p,4);return v;}
static float real(const unsigned char* p){float v;std::memcpy(&v,p,4);return v;}
struct Device:platform::PcSoftD3D9Device {
 int direct_label{-1};
 std::array<float,4>* captured_bounds{};
 std::set<unsigned> font_textures;
 fs::path cache;std::ofstream* output{};bool first{};std::set<unsigned> exported;std::map<unsigned,unsigned> label_ids;std::map<unsigned,std::array<float,2>> label_sizes;
 Device(const fs::path& p):PcSoftD3D9Device(640,480,RasterStorage::Gpu),cache(p){}
 void draw_primitive_up(unsigned type,unsigned count,const void* vertices,unsigned stride)override{
  if((!output&&!captured_bounds)||stride!=28||type!=5||count!=2||!textures[0])return;
  if(captured_bounds){const auto* point=static_cast<const unsigned char*>(vertices);for(unsigned k=0;k<4;++k,point+=stride){
   (*captured_bounds)[0]=std::min((*captured_bounds)[0],real(point));(*captured_bounds)[1]=std::min((*captured_bounds)[1],real(point+4));
   (*captured_bounds)[2]=std::max((*captured_bounds)[2],real(point));(*captured_bounds)[3]=std::max((*captured_bounds)[3],real(point+4));}
   if(!output)return;
  }
  const auto tex=textures[0];auto* o=object(tex);if(!o)return;
  if(exported.insert(tex).second){auto rgba=platform::pc_dds_rgba(o->texture,0,0);if(rgba.empty()){ensure_rgba(o);if(!o->rgba.empty()&&!o->rgba[0].empty())rgba=o->rgba[0][0];}
   unsigned w=0,h=0;texture_level_size(tex,0,w,h);std::ofstream f(cache/(std::to_string(tex)+".rgba"),std::ios::binary);f.write(reinterpret_cast<char*>(&w),4);f.write(reinterpret_cast<char*>(&h),4);f.write(reinterpret_cast<char*>(rgba.data()),std::streamsize(rgba.size()));}
  if(!first)*output<<',';first=false;*output<<"{\"texture\":"<<tex<<",\"font\":"<<(font_textures.count(tex)?"true":"false");
  if(direct_label>=0){const auto* p=static_cast<const unsigned char*>(vertices);*output<<",\"label\":"<<direct_label<<",\"localSize\":["<<std::fabs(real(p+stride*2)-real(p))<<','<<std::fabs(real(p+stride+4)-real(p+4))<<']';}
  else if(auto it=label_ids.find(tex);it!=label_ids.end()){const auto size=label_sizes.at(tex);*output<<",\"label\":"<<it->second<<",\"localSize\":["<<size[0]<<','<<size[1]<<']';}
  *output<<",\"vertices\":[";
  const auto* p=static_cast<const unsigned char*>(vertices);for(unsigned k=0;k<4;++k,p+=stride){if(k)*output<<',';*output<<'['<<real(p)<<','<<real(p+4)<<','<<real(p+20)<<','<<real(p+24)<<','<<word(p+16)<<']';}*output<<"]}";
 }
};
struct Preview {
 struct Instance { unsigned token{},layer{10};float frame{};std::array<float,16> matrix{}; };
 struct Widget { unsigned id{},color{},anchor{};float x{},y{},height{},width{},step{},letters{},spaces{},scale{};std::string text; };
 std::vector<Widget> widgets;
 fs::path retail_root;Device device;platform::PcSprite2dState sprite;platform::FrontendSprites pool;
 platform::FrontendFontPack fonts;platform::FrontendTextTable text;
 std::vector<enhancements::MenuFontImageLabel> edited_labels;
 std::vector<std::string> edited_text;
 std::array<unsigned char,64*64> matrices{};driving::PcMatrixStack stack{Bytes(matrices.data(),matrices.size()),0,0,64};
 Preview(const fs::path& retail,const fs::path& cache):retail_root(retail),device(cache){
  enhancements::set_button_icons_option(int(enhancements::ButtonFamily::PlayStation));
  enhancements::texture_packs_set_root(retail.string());
  enhancements::set_language_target((retail/"outrun2006.ini").string(),0,{});
  platform::RetailAssetStore store;store.root=retail.string();std::string error;
  if(!platform::build_retail_font_pack(store,fonts,&error)||!text.load((retail/"Text/English_US.bin").string().c_str(),&error))throw std::runtime_error(error);
  for(auto bank:{0u,3u,0x2cu}){const char* file=bank==0?"Sprite/spr_font_xst.sz":bank==3?"Sprite/spr_etc_xst.sz":"Sprite/spr_SPRANI_ETC_CVT_Exst.sz";
   if(!platform::pc_sprite_bank_load_xst(sprite.banks[bank],device,inflated(retail/file),error,{},{},bank==0u,bank))throw std::runtime_error(error);}
  if(!platform::pc_sprite_bank_load_animation(sprite.banks[0x2c],0x2c,inflated(retail/"Sprani/ani_SPRANI_ETC_CVT.sz"),error))throw std::runtime_error(error);
  pool.bind_timing(0x2c,std::vector<platform::FrontendSpriteTiming>(319,{100,60}));sprite.sprite_95b218=true;
 }
 void load_scene_bank(unsigned token){
  const unsigned bank=token>>16;
  if(bank!=0x44u&&bank!=0x2cu)throw std::runtime_error("Unsupported audit scene bank");
  if(sprite.banks[bank].animation.empty()){
   const auto retail=retail_root;
   std::string error;
   if(!platform::pc_sprite_bank_load_xst(sprite.banks[bank],device,inflated(retail/"Sprite/spr_SPRANI_SUMO_FE_CVT_Exst.sz"),error,{},{},false,bank)||
      !platform::pc_sprite_bank_load_animation(sprite.banks[bank],bank,inflated(retail/"Sprani/ani_SPRANI_SUMO_FE_CVT.sz"),error))throw std::runtime_error(error);
   pool.bind_timing(bank,std::vector<platform::FrontendSpriteTiming>(224,{1000,60}));
  }
 }
 void scene(unsigned token,unsigned frame,const fs::path& destination,const std::vector<Instance>& instances={}){
  load_scene_bank(token);for(const auto& instance:instances)load_scene_bank(instance.token);
  pool.reset();sprite.cursor_956bf4=sprite.count_95b220=0;sprite.heads_956c00.fill(0);sprite.clear_report();
  if(instances.empty()){
   const auto h=pool.create(token,10,0,frame,frame,true);if(h==~0u)throw std::runtime_error("Cannot allocate audit scene");
  }else for(const auto& instance:instances){
   const auto h=pool.create(instance.token,instance.layer,0,0,0,true);
   if(h==~0u)throw std::runtime_error("Cannot allocate captured scene");
   pool.set_matrix(h,instance.matrix);pool.get_mutable(h)->frame=instance.frame;
  }
  platform::pc_sprite_pool_display_428170(sprite,device,stack,pool);
  device.label_ids.clear();device.label_sizes.clear();
  for(const auto& [key,value]:sprite.menu_label_textures){const auto tag=key.rfind("\t#");if(tag!=std::string::npos){const auto id=unsigned(std::stoul(key.substr(tag+2)));const auto& label=edited_labels.at(id);const auto scale=label.cap_height/(85.f/8.f);device.label_ids[value.texture]=id;device.label_sizes[value.texture]={value.width*scale*label.scale_x,value.height*scale};}}
  std::ofstream out(destination);device.output=&out;device.first=true;out<<"{\"quads\":[";
  platform::PcRenderGlobals globals;platform::PcFlushContext flush{device,globals,{},{}};
  platform::pc_2d_flush_42d710(sprite,flush,device.sprite(),0,21,0);
  for(const auto& widget:widgets){
   auto font=fonts.fonts[9];const float scale=widget.height/(85.f/8.f);
   for(auto& metric:font.layout_metrics)metric[1]+=widget.letters/(scale*widget.scale);
   font.layout_metrics[0][1]+=widget.spaces/(scale*widget.scale);
   platform::FrontendTextStyle style;style.color=0xff000000u|widget.color;style.scale_x=scale*widget.scale;style.scale_y=scale;style.clip_left=-32768;style.clip_right=32767;
   style.flags=widget.anchor==0?1:widget.anchor==1?4:0;
   const float anchor=widget.anchor==2?1.f:widget.anchor==1?.5f:0.f;
   std::vector<platform::FrontendGlyph> glyphs;platform::FrontendTextCursor cursor{std::int16_t(widget.x+widget.width*anchor),std::int16_t(widget.x+widget.width*anchor),std::int16_t(widget.y)};
   if(!platform::frontend_text_draw_advance(font,style,cursor,widget.text,glyphs))throw std::runtime_error("Cannot render dynamic widget");
   const float origin=glyphs.empty()?0:glyphs.front().y;
   for(auto& g:glyphs){g.y=origin+(g.y-origin)/17.f*widget.step;glyph(g);}
   device.direct_label=int(widget.id);platform::pc_2d_flush_42d710(sprite,flush,device.sprite(),0,21,0);device.direct_label=-1;
  }
  device.output=nullptr;out<<"]}";
  if(sprite.missing)throw std::runtime_error("Native scene renderer fault "+std::to_string(sprite.missing));
 }
 void lettering(const fs::path& request,const fs::path& destination){
  // Preview overrides never enter the game settings or the compiled label table.
  for(const auto& [key,value]:sprite.menu_label_textures)if(value.texture){device.release(value.texture);device.exported.erase(value.texture);}
  sprite.menu_label_textures.clear();sprite.banks[0].textures.resize(10);
  edited_labels.assign(std::begin(enhancements::MenuFontImageLabels),std::end(enhancements::MenuFontImageLabels));
  edited_text.resize(edited_labels.size());
  widgets.clear();
  unsigned token=0x440045,frame=0;bool original=false;std::vector<Instance> instances;std::ifstream input(request);std::string line;
  while(std::getline(input,line)){
   std::istringstream row(line);std::string key;std::getline(row,key,'\t');
   if(key=="scene"){row>>token>>frame;continue;}if(key=="original"){row>>original;continue;}
   if(key=="instance"){
    Instance instance;row>>instance.token>>instance.frame>>instance.layer;
    for(auto& value:instance.matrix)row>>value;
    if(!row||instance.layer>=platform::FrontendSprites::Layers)throw std::runtime_error("Invalid captured instance");
    instances.push_back(instance);continue;
   }
   if(key=="widget"){
    Widget widget;std::string hex;row>>widget.id>>widget.x>>widget.y>>widget.height>>widget.width>>widget.anchor>>widget.step>>widget.color>>widget.letters>>widget.spaces>>widget.scale>>hex;
    if(!row)throw std::runtime_error("Invalid dynamic widget");
    for(std::size_t i=0;i+1<hex.size();i+=2)widget.text+=char(std::stoul(hex.substr(i,2),nullptr,16));widgets.push_back(std::move(widget));continue;
   }
   if(key!="label")continue;unsigned id;int x,y,height,width,anchor,step;unsigned color;float letters,spaces,scale;std::string hex;
   row>>id>>x>>y>>height>>width>>anchor>>step>>color>>letters>>spaces>>scale>>hex;
   if(!row||id>=edited_labels.size())throw std::runtime_error("Invalid preview label");
   auto& label=edited_labels[id];label.ink_x=x;label.ink_y=y;label.cap_height=height;label.ink_width=width;label.anchor=anchor;label.line_step=step;label.color=color;label.letter_spacing=letters;label.word_spacing=spaces;label.scale_x=scale;
   auto& value=edited_text[id];value.clear();for(std::size_t i=0;i+1<hex.size();i+=2)value+=char(std::stoul(hex.substr(i,2),nullptr,16));label.text=value.c_str();
  }
  sprite.menu_label_preview=[this](const auto* label){return &edited_labels[std::size_t(label-std::begin(enhancements::MenuFontImageLabels))];};
  platform::dev_hooks().original_menu_font=original;
  try{scene(token,frame,destination,instances);}catch(...){sprite.menu_label_preview={};platform::dev_hooks().original_menu_font=false;throw;}
  sprite.menu_label_preview={};platform::dev_hooks().original_menu_font=false;
 }
 void glyph(const platform::FrontendGlyph& g){std::array<unsigned char,0x48> r{};auto w=[&](unsigned p,unsigned v){std::memcpy(r.data()+p,&v,4);};auto f=[&](unsigned p,float v){std::memcpy(r.data()+p,&v,4);};w(0,g.token);w(4,g.left);w(8,g.top);w(12,g.right);w(16,g.bottom);f(20,g.scale_x);f(24,g.scale_y);f(36,g.x);f(40,g.y);w(44,g.color);platform::pc_image_record_42cfe0(sprite,r,float(g.mode));}
 std::map<std::pair<unsigned,int>,std::array<float,4>> gauge_geometry;
 const std::array<float,4>& gauge_bounds(unsigned token,int frame){
  const auto key=std::make_pair(token,frame);if(auto it=gauge_geometry.find(key);it!=gauge_geometry.end())return it->second;
  // Measure the owned artwork at a zero anchor, once per native gauge frame.
  pool.reset();sprite.cursor_956bf4=sprite.count_95b220=0;sprite.heads_956c00.fill(0);
  const auto h=pool.create(token,10,0,frame,frame,true);std::array<float,16> matrix{};
  matrix[0]=matrix[5]=matrix[10]=matrix[15]=1;matrix[12]=-320;matrix[13]=-240;pool.set_matrix(h,matrix);
  platform::pc_sprite_pool_display_428170(sprite,device,stack,pool);
  std::array<float,4> bounds{1e9f,1e9f,-1e9f,-1e9f};device.captured_bounds=&bounds;
  try{platform::PcRenderGlobals globals;platform::PcFlushContext flush{device,globals,{},{}};platform::pc_2d_flush_42d710(sprite,flush,device.sprite(),0,21,0);}
  catch(...){device.captured_bounds=nullptr;throw;}
  device.captured_bounds=nullptr;
  if(!(bounds[2]>bounds[0]&&bounds[3]>bounds[1]))throw std::runtime_error("Native gauge has no measurable geometry");
  bounds[2]-=bounds[0];bounds[3]-=bounds[1];return gauge_geometry.emplace(key,bounds).first->second;
 }
 void render(const fs::path& request,const fs::path& destination){
  std::ifstream input(request);std::string line;std::map<std::string,float> p;struct Row{std::string label,value;int kind{},index{},count{};unsigned sprite{},frame{};};std::vector<Row> rows;std::map<std::string,std::string> strings;
  while(std::getline(input,line)){const auto tab=line.find('\t');if(tab==std::string::npos)continue;auto key=line.substr(0,tab),value=line.substr(tab+1);if(key=="row"){std::istringstream parts(value);Row r;std::string kind,index,count,token,frame;std::getline(parts,r.label,'\t');std::getline(parts,r.value,'\t');std::getline(parts,kind,'\t');std::getline(parts,index,'\t');std::getline(parts,count,'\t');std::getline(parts,token,'\t');std::getline(parts,frame,'\t');r.kind=kind.empty()?0:std::stoi(kind);r.index=index.empty()?0:std::stoi(index);r.count=count.empty()?0:std::stoi(count);r.sprite=token.empty()?0:unsigned(std::stoul(token));r.frame=frame.empty()?0:unsigned(std::stoul(frame));rows.push_back(std::move(r));}else if(key.rfind("text.",0)==0)strings[key]=value;else p[key]=std::stof(value);}
  auto get=[&](const char* k,float d){auto it=p.find(k);return it==p.end()?d:it->second;};
  const float w=get("window.width",406),roww=get("rows.width",351),rowh=get("rows.height",15),gap=get("rows.step",16);
  const bool message=get("rows.message",0)!=0;
  const int visible=std::max(1,int(get("rows.visible",24)));const int start=std::max(0,int(get("scroll",0)));const int n=strings["text.body"].empty()||message?std::max(0,std::min(visible,int(rows.size())-start)):0;
  const float top=get("rows.y",50.5f);
  const float height=get("window.height",232);
  const float x=get("window.x",107),y=get("window.y",110);
  const float rowx=x+get("rows.x",24.5f),rowy=y+top;
  std::vector<std::array<float,4>> gauge_boxes(rows.size());
  for(unsigned i=0;i<rows.size();++i)if(rows[i].kind)gauge_boxes[i]=gauge_bounds(rows[i].kind==1?0x2c00f8u:0x2c0100u,rows[i].index+(rows[i].kind==2?1:0));
  pool.reset();sprite.cursor_956bf4=sprite.count_95b220=0;sprite.heads_956c00.fill(0);sprite.clear_report();
  platform::FrontendTextLines lines;std::vector<platform::FrontendGlyph> glyphs;std::vector<platform::FrontendListImage> images;std::vector<platform::FrontendWindowIcon> icons;
  std::array<unsigned char,platform::PcFrontendWindowBytes> window{};Bytes win(window.data(),window.size());
  std::array<unsigned char,platform::TitleOwnerPcSize> reference_owner{};
  platform::FrontendUiResources reference_ui{pool};std::unique_ptr<platform::FrontendChoiceList> reference_list;
  const bool left=get("footer.leftVisible",1)!=0,right=get("footer.rightVisible",1)!=0;
  int body_height=0;
  if(get("reference.pause",0)){
   // Independent reference: the actual in-game initializer/list, not the editor's layout.
   Bytes parent(reference_owner.data(),reference_owner.size());unsigned repeat{};unsigned char game{},flag{};
   if(!platform::title_owner_construct_complete_4d7140(reference_owner.data(),reference_owner.size(),game,flag,repeat))throw std::runtime_error("Cannot construct native reference");
   reference_list=std::make_unique<platform::FrontendChoiceList>(parent.sub(0x34,platform::PcFrontendChoiceListBytes),reference_ui,fonts);auto& list=*reference_list;
   platform::TitleMenuGlobals globals{3,1};platform::TitleOwnerGlobals layers;layers.scene_ids[0]=2;layers.scene_ids[1]=5;layers.scene_ids[2]=10;
   if(!platform::frontend_title_init_4d5e40(parent,list,fonts,text,lines,globals,layers,{},repeat)||!list.display_48dda0(0,lines,glyphs))throw std::runtime_error("Cannot draw native reference");
   auto reference=parent.sub(0x9bc,platform::PcFrontendWindowBytes);
   if(!platform::title_controller_motion_48cc00(reference.data(),reference.size(),1)||!platform::frontend_window_display_48c5f0(reference,fonts,lines,glyphs,images,icons))throw std::runtime_error("Cannot draw native reference window");
  }else{
  const unsigned flags=(left?1u:0u)|(right?2u:0u);
  if(!platform::frontend_window_init_48d0c0(win,fonts,text,lines,strings["text.title"],strings["text.body"],flags,x,y,w,height-(flags?32:0),2,0))throw std::runtime_error("Invalid native window");
  const auto footer=[&](unsigned off,const char* key,float px){auto t=win.sub(off,platform::PcTextWidgetBytes);platform::frontend_text_set_48f280(t,strings[key],9,0xffffffffu);t.putf(0x34,px);t.putf(0x38,y+height+get("footer.y",-38));t.putf(0x478,get("footer.scaleX",1));t.putf(0x47c,get("footer.scaleY",1));};
  auto body=win.sub(0x4d4,platform::PcTextWidgetBytes);body.putf(0x34,x+get("body.x",14));body.putf(0x38,y+get("body.y",38));body.putf(0x478,get("body.scaleX",1));body.putf(0x47c,get("body.scaleY",1));
  const float body_x=x+get("body.x",14),body_y=y+get("body.y",38);
  const float body_width=get("body.width",0)>0?get("body.width",0):w-28;
  const float body_limit=get("body.height",0)>0?get("body.height",0):height-(flags?32:0)-76;
  const bool custom_body=get("body.width",0)>0||get("body.height",0)>0;
  if(custom_body){
   if(!platform::frontend_text_box_48f1b0(body,strings["text.body"],255,
       {int(body_x),int(body_y),int(body_x+body_width),int(body_y+std::max(1.f,body_limit))},
       1,9,2,0xff000000,get("body.scaleX",1),get("body.scaleY",1)))throw std::runtime_error("Invalid message bounds");
   body.putf(0x34,body_x);body.putf(0x38,body_y);
   body.put8(0x4c,0); // Draw this bounded preview text separately; the native window is unchanged.
  }
  footer(0xdec,"text.left",x+45);footer(0x960,"text.right",x+w-45);
  platform::FrontendWindowFooterLayout footer_layout;
  footer_layout.text_gap=get("footer.gap",8);footer_layout.icon_size=get("footer.iconSize",28);
  footer_layout.left_icon_x=get("footer.leftIconX",27);footer_layout.right_icon_x=get("footer.rightIconX",-27);
  footer_layout.icon_y=get("footer.iconY",-30);
  footer_layout.left_text_offset=get("footer.leftX",0);footer_layout.right_text_offset=get("footer.rightX",0);
  platform::frontend_window_display_48c5f0(win,fonts,lines,glyphs,images,icons,footer_layout);
  if(custom_body){
   body.put8(0x4c,1);std::vector<platform::FrontendGlyph> message_glyphs;
   if(!platform::frontend_text_display_48f3c0(body,fonts,lines,message_glyphs))throw std::runtime_error("Invalid message text");
   // The offline editor bounds glyphs to the requested area. Clip source atlas texels too.
   for(auto g:message_glyphs){
    if(g.scale_x<=0||g.scale_y<=0)continue;
    const auto clip_axis=[](float& origin,int& first,int& last,float scale,float low,float high){
     if(origin<low){const int trim=int(std::ceil((low-origin)/scale));first+=trim;origin+=float(trim)*scale;}
     if(origin+float(last-first)*scale>high)last=first+int(std::floor((high-origin)/scale));
     return last>first;
    };
    int l=int(g.left),r=int(g.right),t=int(g.top),b=int(g.bottom);
    if(!clip_axis(g.x,l,r,g.scale_x,body_x,body_x+body_width)||
       !clip_axis(g.y,t,b,g.scale_y,body_y,body_y+std::max(0.f,body_limit)))continue;
    g.left=l;g.right=r;g.top=t;g.bottom=b;glyphs.push_back(g);
   }
  }
  if(!platform::frontend_text_height_48ef90(body,fonts,lines,body_height))throw std::runtime_error("Invalid message height");
  // Names and values deliberately have independent origins and scales, just
  // like the list's label widget and the game's immediate value fields.
  const auto print=[&](const std::string& v,float px,float py,float sx,float sy,unsigned color,unsigned flags=1){platform::FrontendTextStyle style;style.color=color;style.mode=10;style.scale_x=sx;style.scale_y=sy;style.flags=flags;
   if(!platform::frontend_text_draw(fonts.fonts[9],style,{short(px),short(px),short(py)},v,glyphs))throw std::runtime_error("Invalid native text");};
  for(int r=0;r<n;++r){const auto& row=rows[std::size_t(start+r)];float py=rowy+gap*r;
   const bool selected=int(get("selected",0))==start+r;const auto h=pool.create(0x2c00f3,5,0,selected?12:10,selected?12:10,true);
   std::array<float,16> matrix{};matrix[0]=roww/325.f;matrix[5]=rowh/15.f;matrix[10]=matrix[15]=1;matrix[12]=rowx+roww/2-320;matrix[13]=py+rowh/2-240;
   if(message){pool.release(h);const unsigned color=selected?0xffffce0a:0xff8b9091;
    images.push_back({0x42d300,0,0x30048,color,int(rowx),int(py),0,14,rowh,5});
    images.push_back({0x42d300,1,0x30049,color,int(rowx+14),int(py),0,roww-28,rowh,5});
    images.push_back({0x42d300,0,0x30047,color,int(rowx+roww-14),int(py),0,14,rowh,5});
   }else pool.set_matrix(h,matrix);
   const auto labelColor=unsigned(get("label.color",0x3f474a))|0xff000000u,valueColor=unsigned(get("value.color",0x3f474a))|0xff000000u;
   if(row.sprite){
    const auto h=pool.create(row.sprite,10,0,row.frame,row.frame,true);std::array<float,16> matrix{};
    matrix[0]=get("label.scaleX",1);matrix[5]=get("label.scaleY",1);matrix[10]=matrix[15]=1;
    // Pause sprite labels and its added text row share the original text anchor.
    matrix[12]=rowx+get("label.x",41)-320+71.5f*matrix[0];
    matrix[13]=py+get("label.y",-1.3f)-240+8.8f*matrix[5];pool.set_matrix(h,matrix);
   }else{
    const auto first=glyphs.size();const float lx=rowx+get("label.x",10.5f),limit=get("label.width",0);
    print(row.label,lx,py+get("label.y",0),get("label.scaleX",1),get("label.scaleY",1),labelColor);
    // Fit only this name's glyphs; preserve its baseline, values and row geometry.
    if(limit>0){float right=lx;for(auto i=first;i<glyphs.size();++i){const auto& g=glyphs[i];right=std::max(right,g.x+float(g.right-g.left)*g.scale_x);}
     if(right-lx>limit){const float fit=limit/(right-lx);for(auto i=first;i<glyphs.size();++i){auto& g=glyphs[i];g.x=lx+(g.x-lx)*fit;g.scale_x*=fit;}}
    }
   }
   if(!row.value.empty()){
    const float vx=rowx+get("value.x",202.5f),vy=py+get("value.y",0),vw=get("value.width",151);
    if(row.kind){const auto token=row.kind==1?0x2c00f8u:0x2c0100u;const auto frame=row.index+(row.kind==2?1:0);const auto h=pool.create(token,10,0,frame,frame,true);std::array<float,16> mat{};mat[0]=get("slider.scaleX",1);mat[5]=get("slider.scaleY",1);mat[10]=mat[15]=1;mat[12]=rowx+get("slider.x",188.5f)-320;mat[13]=py+get("slider.y",7.5f)-240;pool.set_matrix(h,mat);}
    const int align=int(get("value.align",0));if(!row.kind)print(row.value,vx+(align==1?vw/2:align==2?vw:0),vy,get("value.scaleX",1),get("value.scaleY",1),valueColor,align==0?1:align==1?4:0);
    if(get("arrows.visible",1))for(unsigned side=0;side<2;++side)if(side?row.index+1<row.count:row.index>0)images.push_back({0x42d280,0,0x3004a,~0u,int(vx+(side?vw:0)+get("arrows.x",-12)),int(vy+get("arrows.y",3)),int(side),0,0,10});
   }
  }
  // The native list uses vertical-arrow frame 0 above and frame 2 below.
  // These indicate hidden entries; left/right option arrows are independent.
  const bool arrow_preview=get("scrollbar.preview",0)!=0;
  const float sw=std::max(1.f,get("scrollbar.width",9)),ah=sw*8.f/9.f;
  const float span=std::max(2*ah,get("scrollbar.height",0)>0?get("scrollbar.height",0):gap*std::max(0,n-1)+get("rows.height",15)-2.5f);
  const float sx=rowx+get("scrollbar.x",-10),sy=rowy+get("scrollbar.y",2);
  if(start>0||arrow_preview)images.push_back({0x42d280,0,0x3004b,~0u,int(sx),int(sy),0,0,0,6});
  if(start+n<int(rows.size())||arrow_preview)images.push_back({0x42d280,0,0x3004b,~0u,int(sx),int(sy+span-ah),2,0,0,6});
  }
  std::array<unsigned char,0x48> arrow_entry{};
  platform::pc_image_entry_42c2f0(sprite,arrow_entry.data(),0x3004b);
  const float arrow_width=float(word(arrow_entry.data()+0xc)-word(arrow_entry.data()+4));
  const float arrow_height=float(word(arrow_entry.data()+0x10)-word(arrow_entry.data()+8));
  for(const auto& im:images)if(im.token==0x3004b&&get("scrollbar.width",9)!=arrow_width){
   const float aw=std::max(1.f,get("scrollbar.width",9));
   const float ah=aw*arrow_height/arrow_width;
   platform::pc_image_42d300(sprite,0,im.token,im.x,im.y+((im.frame&2)?int(ah):0),aw,(im.frame&2)?-ah:ah,im.layer,im.color);
  }else if(im.pc==0x42d280)platform::pc_image_42d280(sprite,im.token,im.x,im.y,im.frame,im.layer,im.color);else platform::pc_image_42d300(sprite,im.mode,im.token,im.x,im.y,im.width,im.height,im.layer,im.color);
  platform::pc_sprite_pool_display_428170(sprite,device,stack,pool);for(const auto& g:glyphs)glyph(g);
  device.font_textures.clear();for(auto texture:sprite.banks[0].textures)device.font_textures.insert(texture);
  std::ofstream out(destination);device.output=&out;device.first=true;out<<"{\"quads\":[";
  platform::PcRenderGlobals globals;platform::PcFlushContext flush{device,globals,{},{}};platform::pc_2d_flush_42d710(sprite,flush,device.sprite(),0,21,0);device.output=nullptr;
  out<<"],\"window\":["<<x<<','<<y<<','<<w<<','<<height<<"],\"rows\":["<<rowx<<','<<rowy<<','<<roww<<','<<rowh<<','<<gap<<','<<n<<"],\"icons\":[";
  for(unsigned i=0;i<unsigned(left)+unsigned(right);++i){if(i)out<<',';const bool l=left&&i==0;out<<'['<<(l?x+get("footer.leftIconX",27):x+w+get("footer.rightIconX",-27))<<','<<y+height+get("footer.iconY",-30)<<','<<get("footer.iconSize",28)<<','<<(l?1:0)<<']';}
  out<<"],\"gauges\":[";bool first_gauge=true;
  for(int i=start;i<start+n;++i)if(rows[std::size_t(i)].kind){const auto& box=gauge_boxes[std::size_t(i)];
   if(!first_gauge)out<<',';first_gauge=false;
   const float sx=get("slider.scaleX",1),sy=get("slider.scaleY",1);
   out<<"{\"row\":"<<i<<",\"offset\":["<<box[0]<<','<<box[1]<<"],\"rect\":["
      <<rowx+get("slider.x",188.5f)+box[0]*sx<<','<<rowy+gap*(i-start)+get("slider.y",7.5f)+box[1]*sy<<','<<box[2]*sx<<','<<box[3]*sy<<"]}";
  }
  out<<"],\"scrollArrowSize\":["<<arrow_width<<','<<arrow_height<<"],\"bodyHeight\":"<<body_height<<'}';
  if(sprite.missing)throw std::runtime_error("Native sprite renderer fault "+std::to_string(sprite.missing));
 }
};
static void audit_cursor(Preview& preview,const fs::path& destination){
 // Exercise the actual persistent print state used by screen 46, rather than
 // the editor's fresh per-label cursors. Position commands delimit text runs;
 // consecutive draw commands deliberately continue the same fractional pen.
 platform::PcNetworkPlatform network;int socket=100;
 network.open_udp=[&](std::uint16_t,bool){return socket++;};network.close=[](int){};
 network.interfaces=[](){return std::vector<platform::PcNetworkInterface>{};};
 network.receive_from=[](int,std::uint8_t*,unsigned,std::uint32_t&,std::uint16_t&){return 0;};
 network.send_to=[](int,const std::uint8_t*,unsigned n,std::uint32_t,std::uint16_t){return int(n);};
 platform::native_network_set_platform(network);
 auto runtime=std::make_unique<platform::NativeRuntimeContext>();
 if(!platform::native_network_tick_454670(*runtime))throw std::runtime_error("Cannot initialize cursor audit");
 auto& state=runtime->event_function36;state.frontend_fonts=&preview.fonts;
 auto call=[&](unsigned pc,std::initializer_list<unsigned> args){unsigned eax{};
  if(!platform::native_frontend_owner_call(*runtime,pc,0,args.begin(),args.size(),eax))throw std::runtime_error("Cursor audit call failed");};
 constexpr unsigned format=0x84b3d0,text=0x84b400;
 platform::native_network_put_string(format,"%s");std::ofstream out(destination);
 out<<"{\"frames\":[";unsigned differences=0;
 for(unsigned frame=0;frame<32;++frame){
  float actual_first=0,expected_first=0;
  for(const auto* value:{"Yes","No","Are you sure you want to quit OutRun2006:","Coast2Coast?"}){
   auto& widget=state.network_widgets;widget.glyphs_.clear();
   platform::native_network_put_string(text,value);call(0x42ca60,{9});call(0x42cc00,{174,225});
   platform::FrontendTextCursor cursor{174,174,225};std::vector<platform::FrontendGlyph> expected;
   platform::frontend_text_draw_advance(preview.fonts.fonts[9],widget.style,cursor,value,expected);
   call(0x42cdd0,{format,text});
   if(std::string_view(value).substr(0,3)=="Are"){
    actual_first=widget.glyphs_.front().x;expected_first=expected.front().x;
   }
   if(widget.glyphs_.size()!=expected.size())++differences;
   else for(unsigned i=0;i<expected.size();++i)if(widget.glyphs_[i].x!=expected[i].x||widget.glyphs_[i].y!=expected[i].y)++differences;
  }
  if(frame)out<<',';out<<"{\"frame\":"<<frame<<",\"actualFirstX\":"<<actual_first<<",\"expectedFirstX\":"<<expected_first<<'}';
 }
 auto& widget=state.network_widgets;widget.glyphs_.clear();call(0x42ca60,{9});call(0x42cc00,{174,225});
 widget.cursor.fractional_x=0; // Establish the split-run reference independently of prior frames.
 platform::native_network_put_string(text,"O");call(0x42cdd0,{format,text});
 platform::native_network_put_string(text,"utRun");call(0x42cdd0,{format,text});
 platform::FrontendTextCursor reference{174,174,225};std::vector<platform::FrontendGlyph> expected;
 // O/u has no pair correction in this font; splitting must retain the fractional advance.
 platform::frontend_text_draw_advance(preview.fonts.fonts[9],widget.style,reference,"O",expected);
 platform::frontend_text_draw_advance(preview.fonts.fonts[9],widget.style,reference,"utRun",expected);
 bool continuous=widget.glyphs_.size()==expected.size();
 for(unsigned i=0;continuous&&i<expected.size();++i)continuous=widget.glyphs_[i].x==expected[i].x;
 out<<"],\"glyphPositionDifferences\":"<<differences<<",\"splitRunContinuous\":"<<(continuous?"true":"false")<<'}';
 runtime.reset();platform::native_network_set_platform({});
}
int main(int argc,char** argv){try{
 if(argc!=3&&argc!=4)throw std::runtime_error("Usage: menu_layout_preview <owned game data> <derived cache>");
 platform::dev_hooks().experimental_menu_font=true;
 platform::dev_hooks().original_menu_font=argc==4&&std::string(argv[3])=="original";
 fs::create_directories(argv[2]);Preview preview{fs::path(argv[1]),fs::path(argv[2])};
 std::cout<<"READY\n"<<std::flush;std::string line;
 while(std::getline(std::cin,line)){try{auto tab=line.find('\t');if(tab==std::string::npos)continue;
  if(line.substr(0,tab)=="SCENE"){
   std::istringstream args(line.substr(tab+1));unsigned token,frame;std::string destination;
   args>>token>>frame;args.get();std::getline(args,destination);preview.scene(token,frame,destination);
  }else if(line.substr(0,tab)=="CURSOR_AUDIT"){
   audit_cursor(preview,line.substr(tab+1));
  }else if(line.substr(0,tab)=="LETTERING"){
   const auto separator=line.find('\t',tab+1);if(separator==std::string::npos)throw std::runtime_error("Missing lettering output");
   preview.lettering(line.substr(tab+1,separator-tab-1),line.substr(separator+1));
  }else if(line.substr(0,tab)=="CHOICES"){
   const auto separator=line.find('\t',tab+1);if(separator==std::string::npos)throw std::runtime_error("Missing choice output");
   menu_choices::write(line.substr(tab+1,separator-tab-1),line.substr(separator+1),{*preview.text.get(3),*preview.text.get(4),*preview.text.get(5),"Custom"},quote);
  }else if(line.substr(0,tab)=="CATALOG"){
   std::ofstream out(line.substr(tab+1));out<<'[';
   for(unsigned p=0;p<8;++p){if(p)out<<',';out<<'[';bool first=true;for(const auto r:enhancements::enhancements_rows(enhancements::EnhancementsPage(p),true)){
    if(!first)out<<',';first=false;int index=0;const auto choices=enhancements::enhancements_choices(r,index);
    out<<"{\"label\":"<<quote(enhancements::enhancements_row_label(r))<<",\"choices\":[";for(unsigned i=0;i<choices.size();++i){if(i)out<<',';out<<quote(choices[i]);}out<<"],\"index\":"<<index<<'}';}out<<']';}
   const auto emit=[&](const char* label,const std::vector<std::string>& values,int index,bool comma){if(comma)out<<',';out<<"{\"label\":"<<quote(label)<<",\"choices\":[";for(unsigned i=0;i<values.size();++i){if(i)out<<',';out<<quote(values[i]);}out<<"],\"index\":"<<index<<'}';};
   struct Backend:enhancements::VideoBackend{bool widescreen_available()const override{return true;}std::vector<unsigned> heights()const override{return {720,1080,1440,2160};}std::vector<enhancements::Antialiasing> antialiasing_modes()const override{return {enhancements::Antialiasing::Off,enhancements::Antialiasing::Fxaa,enhancements::Antialiasing::Msaa2x,enhancements::Antialiasing::Msaa4x};}std::vector<unsigned> frame_rates()const override{return {60,120};}std::vector<enhancements::FsrVersion> fsr_versions()const override{return {enhancements::FsrVersion::Fsr31};}enhancements::VideoSettings current()const override{enhancements::VideoSettings s;s.widescreen=true;s.resolution={3840,2160};s.antialiasing=enhancements::Antialiasing::Msaa4x;s.frame_rate=120;return s;}void apply(const enhancements::VideoSettings&)override{}} backend;
   out<<",[";emit(enhancements::settings_original_label(1),{*preview.text.get(6),*preview.text.get(7)},0,false);emit(enhancements::settings_original_label(3),{*preview.text.get(0x12),*preview.text.get(0x13)},0,true);
   const auto label=[](enhancements::SettingsOption o){using O=enhancements::SettingsOption;switch(o){case O::Aspect:return "ASPECT RATIO";case O::Resolution:return "RESOLUTION";case O::Upscaler:return "UPSCALING";case O::FsrProcessing:return "FSR PROCESSING";case O::FsrSharpening:return "FSR SHARPENING";case O::FrameGeneration:return "FRAME GENERATION";case O::FrameRate:return "FRAME RATE";case O::Anisotropy:return "TEXTURE FILTER";case O::Language:return "LANGUAGE";case O::LogFile:return "LOG FILE";default:return "ANTI-ALIASING";}};
   for(auto o:enhancements::settings_options(backend)){int index{};const auto values=enhancements::settings_choices(backend,backend.current(),o,index);emit(label(o),values,index,true);}out<<"],[";
   for(unsigned i=0;i<4;++i){int index{};const auto values=enhancements::custom_view_choices(enhancements::CustomViewRow(i),index);const char* labels[]{"HEIGHT","DISTANCE","ANGLE","FOV"};emit(labels[i],values,index,i!=0);}out<<"],[";emit(preview.text.get(0x3a7)->c_str(),{},0,false);out<<"],[";
   emit(preview.text.get(0x4b3)->c_str(),{*preview.text.get(0x1f1),*preview.text.get(0x1f2)},0,false);out<<"],";
   std::array<unsigned char,platform::PcFrontendWindowBytes> storage{};Bytes win(storage.data(),storage.size());platform::FrontendTextLines lines;
   const auto f=[](unsigned address){const auto bits=platform::exe_image_u32(address);float result;std::memcpy(&result,&bits,4);return result;};
   if(!platform::frontend_window_init_48d0c0(win,preview.fonts,preview.text,lines,"",*preview.text.get(0x4b3),0,f(0x65cff4),f(0x65cff8),f(0x65cffc),f(0x65d000),10,0)||
      !platform::frontend_window_height_48cef0(win,preview.fonts,lines,1,30))throw std::runtime_error("Cannot fit native exit message");
   out<<"{\"window.x\":"<<win.f32(0x1280)<<",\"window.y\":"<<win.f32(0x1284)<<",\"window.width\":"<<win.i16(0x36)<<",\"window.height\":"<<win.i16(0x38)
      <<",\"window.minRows\":0,\"window.paddingBottom\":23,\"rows.x\":17,\"rows.y\":"<<float(win.i32(0x12ac))+13-win.f32(0x1284)<<",\"rows.width\":"<<win.i16(0x36)-37
      <<",\"rows.step\":17,\"label.x\":7,\"label.y\":0,\"label.scaleY\":1,\"footer.leftVisible\":0,\"footer.rightVisible\":0},[";
   emit(enhancements::settings_original_label(0),{*preview.text.get(3),*preview.text.get(4),*preview.text.get(5),"Custom"},2,false);
   emit(enhancements::settings_original_label(2),{*preview.text.get(8),*preview.text.get(9),*preview.text.get(10),*preview.text.get(11),*preview.text.get(12)},2,true);
   int language_index{};emit("LANGUAGE",enhancements::language_choices(language_index),language_index,true);
   for(auto row:{enhancements::EnhancementsRow::VibrationLevel,enhancements::EnhancementsRow::PspStages,enhancements::EnhancementsRow::RenderWorker}){
    int index{};const auto choices=enhancements::enhancements_choices(row,index);emit(enhancements::enhancements_row_label(row),choices,index,true);}
   out<<"]]";
  }else preview.render(line.substr(0,tab),line.substr(tab+1));std::cout<<"OK\n"<<std::flush;
 }catch(const std::exception& e){std::cout<<"ERROR "<<e.what()<<'\n'<<std::flush;}}
 return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
