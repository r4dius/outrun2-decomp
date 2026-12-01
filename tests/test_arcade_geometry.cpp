// Genuine arcade geometry regression: preserve all positions except the identified Palm corner.
#include "enhancements/arcade_models.hpp"
#include "enhancements/tweaks.hpp"
#include "platform/retail_asset_store.hpp"
#include "platform/pc_pmt_loader.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>
using Bytes=std::vector<unsigned char>;
static unsigned checks;
static void check(bool ok,const char* m){++checks;if(!ok){std::fprintf(stderr,"FAIL: %s\n",m);std::exit(1);}}
static Bytes read(const std::string& p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
static unsigned u(const Bytes& b,std::size_t at){if(at+4>b.size())throw std::out_of_range("geometry u32");return unsigned(b[at])|unsigned(b[at+1])<<8|unsigned(b[at+2])<<16|unsigned(b[at+3])<<24;}
static float f(const Bytes& b,std::size_t at){const auto v=u(b,at);float x;std::memcpy(&x,&v,4);return x;}
int main(int argc,char** argv){try{
    check(argc==3,"Provide owned PC root and arcade data directory");
    outrun::enhancements::arcade_set_first_folder(argv[2]);
    // Independent raw car colours, including the HDR exposure word. A PC
    // scenery compatibility adjustment must not overwrite cabinet car data.
    struct CarEntry{const char* path;const char* plan;};
    static constexpr CarEntry entries[]{
#include "enhancements/arcade_model_table.inc"
    };
    unsigned car_files=0,car_colours=0,car_vertices=0,car_normals=0,pc_car_materials=0;
    for(const auto& entry:entries){
        const std::string relative=entry.path;
        if(relative.rfind("cars/",0)!=0)continue;
        const auto file=relative.substr(5),stem=file.substr(0,file.size()-7);
        const auto archive=read(std::string(argv[2])+"/"+stem+"_xmt.gz");
        const auto raw=outrun::enhancements::arcade_xmt_member(archive,"mdl.bin");
        if(raw.empty())continue;
        Bytes native;
        check(outrun::enhancements::arcade_model_file(argv[2],relative,std::string(argv[1])+"/"+relative,native),"Convert genuine car colour records");
        std::vector<int> objects;
        const char* plan=entry.plan;
        if(plan[0]=='m'&&plan[1]==':'){
            plan+=2;
            while(*plan&&*plan!=';'){objects.push_back(int(std::strtol(plan,const_cast<char**>(&plan),10)));if(*plan==',')++plan;}
        }else for(unsigned k=0;k<u(raw,4);++k)objects.push_back(int(k));
        for(unsigned k=0;k<objects.size();++k){
            if(objects[k]<0)continue;
            const auto object=u(raw,u(raw,8)+unsigned(objects[k])*4),source=object+u(raw,object+32),count=u(raw,object+48);
            const auto target=16+u(native,16+24+k*60+56);
            const auto dest=16+24+k*60;
            for(unsigned g=0;g<u(raw,object+36);++g){
                const auto rg=object+u(raw,object+24)+g*44,cg=16+u(native,dest+48)+g*44;
                const auto rs=u(raw,rg+36),cs=u(native,cg+36),fvf=u(raw,rg+32),count=u(raw,rg+28)/rs;
                check(count==u(native,cg+28)/cs,"Every actual car group retains its vertex count");
                const auto streams=std::max(1u,u(raw,rg));
                for(unsigned stream=0;stream<streams;++stream){
                    const auto rv=object+u(raw,rg+8+stream*4);
                    const auto vr=16+u(native,16+u(native,dest+8)+(g*4+stream)*4);
                    const auto cv=16+u(native,8)+u(native,vr+4);
                    for(unsigned v=0;v<count;++v){
                        const auto ra=rv+v*rs,ca=cv+v*cs;
                        check(std::memcmp(raw.data()+ra,native.data()+ca,12)==0,"Every original car position reaches the port without movement");++car_vertices;
                        if(!fvf||(fvf&0x10u)){
                            const auto position=fvf&0x400eu;
                            const unsigned no=(position==4u||position==0x4002u)?16u:
                                position>=6u&&position<=14u?12u+4u*(1u+((position-6u)>>1)):12u;
                            const auto bits=u(raw,ra+no);int x=int(bits&0x7ff),y=int(bits>>11&0x7ff),z=int(bits>>22&0x3ff);
                            if(x&0x400)x-=0x800;if(y&0x400)y-=0x800;if(z&0x200)z-=0x400;
                            const float original[3]{float(double(x)/1023.),float(double(y)/1023.),float(double(z)/511.)};
                            for(unsigned axis=0;axis<3;++axis)check(std::fabs(f(native,ca+no+axis*4)-original[axis])<1e-6f,"Every cabinet car normal preserves the original lighting direction");
                            ++car_normals;
                        }
                    }
                }
            }

            for(unsigned c=0;c<count;++c){
                if(std::memcmp(raw.data()+source+c*72,native.data()+target+c*72,72)!=0)
                    std::fprintf(stderr,"Car colour differs: %s object %u colour %u\n",entry.path,k,c);
                check(std::memcmp(raw.data()+source+c*72,native.data()+target+c*72,72)==0,"Every arcade car light colour and exposure remains authored");
                ++car_colours;
            }
        }

        Bytes pc,live,builtin;
        check(outrun::platform::retail_asset_inflate_sz(read(std::string(argv[1])+"/"+relative),pc),"Read genuine PC car controls");
        const bool has_live=outrun::enhancements::arcade_pc_lighting_file(argv[2],relative,std::string(argv[1])+"/"+relative,live);
        const bool has_builtin=outrun::enhancements::car_lighting_builtin_file(relative,std::string(argv[1])+"/"+relative,builtin);
        check(has_live&&has_builtin&&live==builtin,"Built-in and source-loaded optional car tables stay consistent");
        outrun::platform::PcPmtResources bank;
        bank.system.assign(live.begin()+16,live.begin()+16+u(live,8));bank.video=live.data()+16+u(live,8);bank.video_size=u(live,12);
        check(outrun::platform::pmt_car_lighting(bank,true),"Select PC car materials through the production runtime switch");
        const auto pc_system=bank.system;
        for(unsigned o=0;o<u(pc,20);++o){
            const auto object=16+24+o*60,info=16+u(pc,object+24),mats=16+u(pc,object+52),dest=u(live,object+52);
            for(unsigned m=0;m<u(pc,info+44);++m){
                check(std::memcmp(pc.data()+mats+m*88,bank.system.data()+dest+m*88,88)==0,"PC car lighting retains every original PC material word");++pc_car_materials;
            }
        }
        check(outrun::platform::pmt_car_lighting(bank,false)&&outrun::platform::pmt_car_lighting(bank,true)&&bank.system==pc_system,"PC/arcade/PC lighting switches leave no stale material state");
        ++car_files;
    }
    check(car_files==12&&car_colours==2395,"All 12 genuine player/rival/traffic banks and 2395 colour records are exercised");
    std::printf("arcade_car_colours: %u banks; %u independent original records; %u positions; %u packed normals\n",car_files,car_colours,car_vertices,car_normals);
    std::printf("pc_car_controls: %u original material records; 12 built-in/source tables and switch roundtrips\n",pc_car_materials);
    const auto a=outrun::enhancements::arcade_xmt_member(read(std::string(argv[2])+"/cs_cs_palm_xmt.gz"),"mdl.bin");
    check(a.size()>12,"Read genuine arcade Palm geometry");
    Bytes b;check(outrun::enhancements::arcade_model_file(argv[2],"stage/palm/cs_cs_palm_pmt.sz",std::string(argv[1])+"/STAGE/PALM/cs_cs_palm_pmt.sz",b),"Convert native Palm geometry");
    const auto ob=u(a,u(a,8)+4),gr=ob+u(a,ob+24)+2*44;
    const auto raw=ob+u(a,gr+8),stride=u(a,gr+36),count=u(a,gr+28)/stride;
    const unsigned record=16+0x18+0x3c,group=16+u(b,record+0x30)+2*44;
    const auto vrec=16+u(b,16+u(b,record+8)+2*16);
    const auto conv=16+u(b,8)+u(b,vrec+4),cs=u(b,group+36);
    check(count==u(b,group+28)/cs,"Conversion keeps every vertex");
    unsigned corrected=0;
    for(unsigned k=0;k<count;++k){const auto r=raw+k*stride,c=conv+k*cs;
        const bool corner=std::fabs(f(a,r)+575.726013f)<.001f && std::fabs(f(a,r+4)-19.989429f)<.001f &&
            std::fabs(f(a,r+8)+1654.70105f)<.001f && std::fabs(f(a,r+20)-.909091f)<.00001f;
        check(u(b,c)==u(a,r)&&u(b,c+8)==u(a,r+8),"Every horizontal position stays authored");
        check(corner?std::fabs(f(b,c+4)-20.90723f)<.00001f:u(b,c+4)==u(a,r+4),
            corner?"The collapsed top corner is restored to the adjacent cap height":"Other vertex heights stay authored");
        check(u(b,c+24)==u(a,r+16)&&u(b,c+28)==u(a,r+20),"UV coordinates stay authored");
        corrected+=corner;
    }
    check(corrected==4,"Exactly four seam copies identify the defect; empty work cannot pass");
    {
        using namespace outrun::enhancements;
        const std::string relative="stage/palm_t/cs_cs_palm_t_pmt.sz",path=std::string(argv[1])+"/"+relative;
        check(!arcade_data_dir().empty()&&arcade_model_kind(relative)==0,
            "The first C2C finish uses the PC PALM_T bank even with arcade data installed");
        Bytes original;
        check(outrun::platform::retail_asset_inflate_sz(read(path),original),"Read genuine PC PALM_T");
        const auto old_geometry=tweak_on(Tweak::CourseGeometryFixes),old_models=tweak_on(Tweak::ArcadeModels);
        for(const bool arcade:{false,true}){
            set_tweak(Tweak::ArcadeModels,arcade);
            set_tweak(Tweak::CourseGeometryFixes,false);
            Bytes fixed;
            check(!arcade_models_read(relative,path,fixed),"Course Geometry off loads the original PALM_T bank");
            set_tweak(Tweak::CourseGeometryFixes,true);
            check(arcade_models_read(relative,path,fixed),"Course Geometry on repairs the PALM_T bank");
            const auto wall_group=16+u(original,record+0x30)+3*44;
            const auto wall_stride=u(original,wall_group+36),wall_count=u(original,wall_group+28)/wall_stride;
            const auto wall_stream=[&](const Bytes& bytes){
                const auto vertex_record=16+u(bytes,16+u(bytes,record+8)+3*16);
                return 16+u(bytes,8)+u(bytes,vertex_record+4);
            };
            check(wall_stride==40&&wall_count>2296,"Locate the PALM_T wall in the original bank");
            check(fixed.size()>original.size(),"The two checkpoint verge ramps remain present");
            for(unsigned i=0;i<wall_count;++i){
                const auto before=wall_stream(original)+i*wall_stride,after=wall_stream(fixed)+i*wall_stride;
                const bool cap=i==2285||i==2296;
                check(cap?std::fabs(f(original,before+4)-19.989429f)<.001f&&std::fabs(f(fixed,after+4)-20.90723f)<.00001f:
                    u(original,before+4)==u(fixed,after+4),"Only the two collapsed PALM_T corner vertices change height");
                check(u(original,before)==u(fixed,after)&&std::memcmp(original.data()+before+8,fixed.data()+after+8,wall_stride-8)==0,
                    "The PALM_T wall keeps its other vertex data");
            }
        }
        set_tweak(Tweak::ArcadeModels,old_models);
        set_tweak(Tweak::CourseGeometryFixes,old_geometry);
    }
    // At Deep Lake, the race selects sky slot 2. Its lower hemisphere
    // supplies the backdrop seen through the water beneath the bridge.
    const auto sky=outrun::enhancements::arcade_xmt_member(
        read(std::string(argv[2])+"/obj_course_obj_sky_lake_xmt.gz"),"mdl.bin");
    Bytes converted_sky;
    check(outrun::enhancements::arcade_model_file(argv[2],"stage/lake/obj_course_obj_sky_lake_pmt.sz",
        std::string(argv[1])+"/STAGE/LAKE/obj_course_obj_sky_lake_pmt.sz",converted_sky),"Convert genuine Lake sky");
    const unsigned raw_sky=u(sky,u(sky,8)+2*4),native_sky=16+24+2*60;
    check(u(sky,raw_sky+36)==2,"The original Lake sky includes the lower hemisphere");
    check(u(converted_sky,native_sky)==outrun::enhancements::ArcadeObjectLightingTag&&
        u(converted_sky,16+u(converted_sky,native_sky+24)+36)==2,
        "Lake sky slot 2 must select the original two-group arcade sky");
    const auto raw_lower=raw_sky+u(sky,raw_sky+24)+44;
    const auto native_lower=16+u(converted_sky,native_sky+48)+44;
    const auto raw_sky_stride=u(sky,raw_lower+36),native_sky_stride=u(converted_sky,native_lower+36);
    const auto sky_vertices=u(sky,raw_lower+28)/raw_sky_stride;
    check(sky_vertices==105&&u(converted_sky,native_lower+28)/native_sky_stride==sky_vertices&&
        u(converted_sky,native_lower+32)==0x152u,"The lower sky keeps its 105 diffuse vertices");
    const auto raw_sky_stream=raw_sky+u(sky,raw_lower+8);
    const auto native_sky_record=16+u(converted_sky,16+u(converted_sky,native_sky+8)+16);
    const auto native_sky_stream=16+u(converted_sky,8)+u(converted_sky,native_sky_record+4);
    for(unsigned i=0;i<sky_vertices;++i){
        const auto source=raw_sky_stream+i*raw_sky_stride,dest=native_sky_stream+i*native_sky_stride;
        check(std::memcmp(sky.data()+source,converted_sky.data()+dest,12)==0,
            "The lower sky position matches the authored arcade mesh");
        check(u(sky,source+16)==u(converted_sky,dest+24),
            "The lower sky colour matches the authored arcade mesh");
    }
    const auto lake=outrun::enhancements::arcade_xmt_member(read(std::string(argv[2])+"/cs_cs_lake_xmt.gz"),"mdl.bin");
    check(lake.size()>12,"Read genuine arcade water material");
    Bytes water;check(outrun::enhancements::arcade_model_file(argv[2],"stage/lake/cs_cs_lake_pmt.sz",std::string(argv[1])+"/STAGE/LAKE/cs_cs_lake_pmt.sz",water),"Convert native water material");
    const unsigned lo=u(lake,u(lake,8)+7*4),lm=lo+u(lake,lo+7*4),wr=16+0x18+7*0x3c,wm=16+u(water,wr+0x34);
    check(((u(lake,lm+4)>>19)&15u)==5u,"Fixture material is water");
    check(u(water,wm+16)==u(lake,lm+16),"Arcade water retains its authored bump-map LOD bias");
    const unsigned lg=lo+u(lake,lo+24),lv=lo+u(lake,lg+8),ls=u(lake,lg+36),nv=u(lake,lg+28)/ls;
    const unsigned wg=16+u(water,wr+48),wslot=16+u(water,16+u(water,wr+8)),wv=16+u(water,8)+u(water,wslot+4),ws=u(water,wg+36);
    check(u(lake,lg+40)==3u&&ls==44u&&ws==52u,"Genuine water uses the type-3 custom declaration");
    for(unsigned k=0;k<nv;++k){const auto raw=lv+k*ls,conv=wv+k*ws;
        check(u(water,conv+24)==u(lake,raw+16)&&u(water,conv+28)==u(lake,raw+20),"Primary water UV matches the original input field");
        check(u(water,conv+44)==u(lake,raw+24)&&u(water,conv+48)==u(lake,raw+28),"Type-3 secondary UV occupies the retail declaration's offset 44");
        const unsigned packed=u(lake,raw+12);int nx=int(packed&0x7ff),ny=int(packed>>11&0x7ff),nz=int(packed>>22&0x3ff);
        if(nx&0x400)nx-=0x800;if(ny&0x400)ny-=0x800;if(nz&0x200)nz-=0x400;
        const float normal[3]{float(double(nx)/1023.),float(double(ny)/1023.),float(double(nz)/511.)};
        const float bx=f(lake,raw+32),by=f(lake,raw+36),bz=f(lake,raw+40);
        const float expected[3]{bx,by,bz};
        for(unsigned j=0;j<3;++j)check(std::fabs(f(water,conv+32+j*4)-expected[j])<.00001f,"Type-3 arcade binormal reaches its dedicated shader at offset 32");
    }
    // Light-map bias is part of the original material, not an image-quality preference.
    const auto metro=outrun::enhancements::arcade_xmt_member(read(std::string(argv[2])+"/cs_cs_metr_xmt.gz"),"mdl.bin");
    Bytes native;check(outrun::enhancements::arcade_model_file(argv[2],"stage/metr/cs_cs_metr_pmt.sz",std::string(argv[1])+"/Stage/metr/cs_cs_metr_pmt.sz",native),"Convert genuine Metropolis material layers");
    unsigned metro_vertices=0,metro_nodes=0;
    for(unsigned i=0;i<u(metro,4);++i){
        const unsigned source=u(metro,u(metro,8)+i*4),dest=16+24+i*60;
        const unsigned rn=source+u(metro,source),cn=16+u(native,dest+28);
        const unsigned nn=(u(metro,source+4)-u(metro,source))/56;
        for(unsigned k=0;k<nn;++k){
            check(std::memcmp(metro.data()+rn+k*56,native.data()+cn+k*56,56)==0,"Every Metropolis node, bound, transform and LOD mesh link remains arcade");++metro_nodes;
        }
        for(unsigned j=0;j<u(metro,source+36);++j){
            const unsigned rg=source+u(metro,source+24)+j*44,cg=16+u(native,dest+48)+j*44;
            const unsigned rs=u(metro,rg+36),cs=u(native,cg+36),rv=source+u(metro,rg+8);
            const unsigned rec=16+u(native,16+u(native,dest+8)+j*16),cv=16+u(native,8)+u(native,rec+4);
            const unsigned count=u(metro,rg+28)/rs;
            check(count==u(native,cg+28)/cs,"Every Metropolis group keeps its actual vertex count");
            for(unsigned k=0;k<count;++k){
                check(std::memcmp(metro.data()+rv+k*rs,native.data()+cv+k*cs,12)==0,"All facade and Eiffel Tower positions remain authored arcade geometry");
                if(rs>=24&&cs>=32&&(u(metro,rg+32)&0x10u))check(std::memcmp(metro.data()+rv+k*rs+16,native.data()+cv+k*cs+24,8)==0,"Metropolis primary artwork coordinates remain arcade");
                ++metro_vertices;
            }
        }
    }
    check(metro_vertices==215493&&metro_nodes==2736,"Independent Metropolis geometry census is nonempty and complete");
    unsigned biased=0;
    for(unsigned object=0;object<u(metro,4);++object){
        const auto source=u(metro,u(metro,8)+object*4),mats=source+u(metro,source+28),nm=u(metro,source+44);
        const auto dest=16+u(native,16+0x18+object*60+52);
        for(unsigned k=0;k<nm;++k)for(unsigned layer=0;layer<3;++layer){
            const auto offset=k*88+16+layer*20;
            check(u(native,dest+offset)==u(metro,mats+offset),"Every Metropolis layer retains its authored float sampler bias");
            if(f(metro,mats+offset)<0.f)++biased;
        }
    }
    check(biased>100,"The regression exercises real negative scenery and light-map biases");
    const auto texture=[](const Bytes& p,unsigned slot){
        const unsigned rec=16+24+u(p,16+4)*60+u(p,16+8)*4+4+12+slot*20;
        const unsigned begin=16+u(p,8)+u(p,rec+4),size=u(p,rec+16)+128;
        return Bytes(p.begin()+begin,p.begin()+begin+size);
    };
    const auto metro_tex=outrun::enhancements::arcade_xmt_member(read(std::string(argv[2])+"/cs_cs_metr_xmt.gz"),"tex.bin");
    const unsigned raw_building=u(metro,u(metro,8)+3*4),raw_mats=raw_building+u(metro,raw_building+28);
    const unsigned native_mats=16+u(native,16+24+3*60+52);
    for(unsigned material:{21u,22u,24u}){
        const auto authored=outrun::enhancements::arcade_xpr_dds(metro_tex,u(metro,raw_mats+material*88+24));
        const auto kept=texture(native,u(native,native_mats+material*88+24));
        check(authored.size()==kept.size()&&std::equal(authored.begin()+128,authored.end(),kept.begin()+128),"First Metropolis facade and floor trim use their exact arcade texture payload and mip chain");
    }
    // The PC-only fireworks reuse the PC material slots. The arcade picture
    // at index 125 belongs to scenery and already has a separate slot (133).
    Bytes metro_pc;
    check(outrun::platform::retail_asset_inflate_sz(read(std::string(argv[1])+"/Stage/metr/cs_cs_metr_pmt.sz"),metro_pc),
          "Read genuine PC Metropolis fireworks");
    constexpr unsigned fireworks_object=16+24+10*60;
    const unsigned fireworks_mats=16+u(native,fireworks_object+52);
    const unsigned pc_fireworks_mats=16+u(metro_pc,fireworks_object+52);
    for(unsigned k=0;k<3;++k){
        const auto slot=u(metro_pc,pc_fireworks_mats+k*88+24);
        check(slot==144&&u(native,fireworks_mats+k*88+24)==slot,
              "All three retained fireworks materials use PC slot 144");
    }
    check(texture(native,144)==texture(metro_pc,144),"Metropolis fireworks retain the original PC star texture");
    const unsigned arcade_scenery_mats=16+u(native,16+24+8*60+52);
    const auto scenery_slot=u(native,arcade_scenery_mats+17*88+24);
    const auto scenery_picture=texture(native,scenery_slot);
    const auto authored_scenery=outrun::enhancements::arcade_xpr_dds(metro_tex,125);
    check(scenery_slot==133&&authored_scenery.size()==scenery_picture.size()&&authored_scenery.size()>128&&
          std::equal(authored_scenery.begin()+128,authored_scenery.end(),scenery_picture.begin()+128),
          "Arcade scenery sharing the old picture keeps its own exact arcade texture");
    Bytes forest_pc;check(outrun::platform::retail_asset_inflate_sz(read(std::string(argv[1])+"/Stage/fore/obj_course_obj_cs_fore_pmt.sz"),forest_pc),"Read genuine PC Forest signs");
    Bytes forest;check(outrun::enhancements::arcade_model_file(argv[2],"stage/fore/obj_course_obj_cs_fore_pmt.sz",std::string(argv[1])+"/Stage/fore/obj_course_obj_cs_fore_pmt.sz",forest),"Convert Forest model set");
    for(unsigned slot:{12u,13u,14u})check(texture(forest,slot)==texture(forest_pc,slot),"Only the reviewed Forest sign pictures retain their cleaner PC artwork");
    Bytes desert;check(outrun::enhancements::arcade_model_file(argv[2],"stage/dese/obj_course_obj_cs_dese_pmt.sz",std::string(argv[1])+"/Stage/dese/obj_course_obj_cs_dese_pmt.sz",desert),"Convert Desert model set");
    const auto desert_tex=outrun::enhancements::arcade_xmt_member(read(std::string(argv[2])+"/obj_course_obj_cs_dese_xmt.gz"),"tex.bin");
    const auto authored=outrun::enhancements::arcade_xpr_dds(desert_tex,14),kept=texture(desert,16);
    check(authored.size()==kept.size()&&std::equal(authored.begin()+128,authored.end(),kept.begin()+128),"Desert keeps the authored arcade picture and full mip chain");
    Bytes vegas_pc;check(outrun::platform::retail_asset_inflate_sz(read(std::string(argv[1])+"/Stage/lasv/cs_cs_lasv_pmt.sz"),vegas_pc),"Read genuine PC Las Vegas arrow pictures");
    Bytes vegas;check(outrun::enhancements::arcade_model_file(argv[2],"stage/lasv/cs_cs_lasv_pmt.sz",std::string(argv[1])+"/Stage/lasv/cs_cs_lasv_pmt.sz",vegas),"Convert genuine Las Vegas model set");
    for(unsigned slot:{117u,119u})check(texture(vegas,slot)==texture(vegas_pc,slot),"Only reviewed Las Vegas single/double arrows retain PC artwork");
    const auto vegas_tex=outrun::enhancements::arcade_xmt_member(read(std::string(argv[2])+"/cs_cs_lasv_xmt.gz"),"tex.bin");
    const auto curved=outrun::enhancements::arcade_xpr_dds(vegas_tex,45),vegas_kept=texture(vegas,45);
    check(curved.size()==vegas_kept.size()&&std::equal(curved.begin()+128,curved.end(),vegas_kept.begin()+128),"Other Las Vegas arrow artwork and mip levels stay arcade");
    // The two black Jungle tree crowns have an all-zero authored vertex tint.
    // Their PC counterpart has no diffuse vertex stream (neutral white).
    // This is an explicit artwork repair, not cabinet rendering parity.
    Bytes jungle;
    check(outrun::enhancements::arcade_model_file(argv[2],"stage/amaz/cs_cs_amaz_pmt.sz",std::string(argv[1])+"/Stage/amaz/cs_cs_amaz_pmt.sz",jungle),"Read the repaired Jungle foliage");
    const auto jungle_raw=outrun::enhancements::arcade_xmt_member(read(std::string(argv[2])+"/cs_cs_amaz_xmt.gz"),"mdl.bin");
    const auto jo=u(jungle_raw,u(jungle_raw,8)+3*4),jg=jo+u(jungle_raw,jo+24)+3*44;
    const auto jv=jo+u(jungle_raw,jg+8),js=u(jungle_raw,jg+36);
    const unsigned no=16+24+3*60,ng=16+u(jungle,no+48)+3*44;
    const auto jungle_nv=16+u(jungle,8)+u(jungle,16+u(jungle,16+u(jungle,no+8)+3*16)+4);
    const auto ns=u(jungle,ng+36);unsigned black_crown_vertices=0;
    check(u(jungle_raw,jg+32)==0x252&&u(jungle,ng+32)==0x252,"The exact affected two-UV vertex declaration is retained");
    for(unsigned k=0;k<u(jungle_raw,jg+28)/js;++k){
        const auto original=u(jungle_raw,jv+k*js+16),current=u(jungle,jungle_nv+k*ns+24);
        if(original==0xff000000u){++black_crown_vertices;check(current==0xffffffffu,"Black crown tint becomes neutral PC-equivalent white");}
        else check(current==original,"Every other Jungle crown tint remains authored");
        check(std::memcmp(jungle_raw.data()+jv+k*js,jungle.data()+jungle_nv+k*ns,12)==0,"Jungle crown positions stay unchanged");
        check(std::memcmp(jungle_raw.data()+jv+k*js+20,jungle.data()+jungle_nv+k*ns+28,16)==0,"Both Jungle crown UV pairs stay unchanged");
    }
    check(black_crown_vertices==336,"The actual source has exactly two affected 168-vertex crowns");
    std::printf("jungle_foliage: %u repaired crown vertices; other tints, positions and UVs preserved\n",black_crown_vertices);
    const std::string sky_path="stage/sanf/obj_course_obj_sky_sanf_pmt.sz";
    const auto sky_raw=outrun::enhancements::arcade_xmt_member(
        read(std::string(argv[2])+"/obj_course_obj_sky_sanf_xmt.gz"),"mdl.bin");
    Bytes reflection_sky;
    check(outrun::enhancements::arcade_model_file(argv[2],sky_path,std::string(argv[1])+"/"+sky_path,reflection_sky),
          "Convert the Bay Area reflection sky");
    const auto source_sky=u(sky_raw,u(sky_raw,8)+4);
    const auto sky_object=16+24+60;
    const auto sky_info=16+u(reflection_sky,sky_object+0x18);
    check(u(reflection_sky,sky_info+0x34)==outrun::enhancements::ArcadeDiffuseAlphaInfoTag,
          "Keep a separate alpha table for the reflection sky");
    const auto source_alpha=source_sky+u(sky_raw,source_sky+32)+0xc;
    const auto reflection_alpha=16+u(reflection_sky,sky_info+0x38);
    check(u(reflection_sky,reflection_alpha)==u(sky_raw,source_alpha)&&f(reflection_sky,reflection_alpha)==1.f,
          "Reflections use the authored alpha from Lindbergh");
    check(f(reflection_sky,16+u(reflection_sky,sky_object+0x38)+0xc)==0.25f,
          "The main sky retains its exposure adjustment");
    for(const auto* code:{"newy","lasv","amaz","maya","prin","flor"}){
        Bytes stage;
        const auto relative=std::string("stage/")+code+"/cs_cs_"+code+"_pmt.sz";
        const auto path=std::string(argv[1])+"/"+relative;
        const bool ok=outrun::enhancements::arcade_model_file(argv[2],relative,path,stage);
        if(!ok)std::fprintf(stderr,"Failed arcade course conversion: %s\n",code);
        check(ok,"Every reviewed SP course converts instead of silently falling back to PC geometry");
        check(u(stage,16+24)==outrun::enhancements::ArcadeObjectLightingTag,"Converted course contains genuine tagged arcade objects");
    }
    std::printf("arcade_geometry: %u checks; %u vertices; %u corrected seam copies\n",checks,count,corrected);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Geometry exception: %s\n",e.what());return 2;}}
