// Compare converted visibility with genuine arcade section lists, not PC usage.
#include "enhancements/arcade_models.hpp"
#include "enhancements/draw_distance.hpp"
#include "enhancements/tweaks.hpp"
#include "enhancements/node_lists.hpp"
#include "platform/retail_asset_store.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>
using Bytes=std::vector<unsigned char>;
static unsigned checks;
static void check(bool ok,const char* m){++checks;if(!ok){std::fprintf(stderr,"FAIL: %s\n",m);std::exit(1);}}
static Bytes read(const std::string& p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
static unsigned u32(const Bytes& b,unsigned at){if(at+4>b.size())throw std::out_of_range("visibility u32");return unsigned(b[at])|unsigned(b[at+1])<<8|unsigned(b[at+2])<<16|unsigned(b[at+3])<<24;}
static std::vector<std::vector<unsigned>> lists(const Bytes& b,unsigned object,unsigned width){
    const unsigned table=u32(b,8+object*4),segments=u32(b,table)/4;
    std::vector<std::vector<unsigned>> out;
    for(unsigned s=0;s<segments;++s){unsigned at=table+u32(b,table+s*4);std::vector<unsigned> row;
        for(unsigned count=0;;++count){if(count>65536||at+width>b.size())throw std::out_of_range("visibility list");
            const unsigned v=width==4?u32(b,at):unsigned(b[at])|unsigned(b[at+1])<<8;at+=width;
            if(v==(width==4?0xffffffffu:0xffffu))break;row.push_back(v);}
        out.push_back(std::move(row));}
    return out;
}
int main(int argc,char** argv){try{
    check(argc==3,"Provide owned PC root and arcade data directory");
    {
        using namespace outrun::enhancements;
        const bool arcade=tweak_on(Tweak::ArcadeModels);set_tweak(Tweak::ArcadeModels,false);
        outrun::platform::RetailAssetStore store;store.root=argv[1];Bytes file;
        check(outrun::platform::retail_asset_read_relative_inflated(store,"Stage/BEAC/cs_CS_BEAC_bin.sz",file),"Read genuine visibility lists for the Max benchmark");
        file.erase(file.begin(),file.begin()+4);set_tweak_draw_distance(1024u);
        std::size_t reads=0;
        DrawDistanceReader reader{
            [&](std::uint32_t address){++reads;return u32(file,address);},
            [&](std::uint32_t address){++reads;return std::uint16_t(file.at(address)|(unsigned(file.at(address+1))<<8));}
        };
        auto pass=[&](std::uint64_t revision){
            reader.section_list_revision=revision;reads=0;std::uint64_t hash=1469598103934665603ull;
            const auto begin=std::chrono::steady_clock::now();
            for(unsigned section=50;section<100;++section)for(unsigned object=0;object<6;++object){
                const auto part=u32(file,8+object*4),count=u32(file,part)/4;
                const auto address=draw_distance_nodes(8,0,object,part,section,count,reader);
                for(const auto node:*node_list_find(address)){hash^=node;hash*=1099511628211ull;}
            }
            const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
            return std::array<double,3>{ms,double(reads),double(hash&0x1fffffffffffffull)};
        };
        const auto original=pass(0),cold=pass(20001),cached=pass(20001);
        check(original[2]==cold[2]&&original[2]==cached[2],"Genuine Max visibility is unchanged by decoded-list caching");
        check(cached[1]==0,"The genuine moving-car Max path performs no repeated source reads");
        std::printf("Genuine Max visibility, 50 advancing frames: original %.3f ms (%g source reads), cached %.3f ms (%g reads), initial decode %.3f ms\n",original[0],original[1],cached[0],cached[1],cold[0]);
        set_tweak(Tweak::ArcadeModels,arcade);
    }
    {
        using namespace outrun::enhancements;
        constexpr unsigned part=0x43000000u,count=600u;
        std::vector<std::uint16_t> bytes(count*4u);
        for(unsigned section=0;section<count;++section){
            bytes[section*4u]=std::uint16_t(section%40u);
            bytes[section*4u+1]=std::uint16_t(100u+section%17u);
            bytes[section*4u+2]=std::uint16_t(section%7u);
            bytes[section*4u+3]=0xffffu;
        }
        std::size_t reads=0;
        DrawDistanceReader reader{
            [&](std::uint32_t address){++reads;return count*4u+(address-part)/4u*8u;},
            [&](std::uint32_t address){++reads;return bytes.at((address-part-count*4u)/2u);}
        };
        reader.section_list_revision=10001u;set_tweak_draw_distance(1024u);
        auto draw=[&](unsigned section){return *node_list_find(draw_distance_nodes(0,9,3,part,section,count,reader));};
        draw(0);check(reads>0,"Max initially decodes source visibility lists");
        for(unsigned section=1;section<32;++section){
            reads=0;const auto cached=draw(section);
            check(reads==0,"Advancing at Max does not remap previously decoded section nodes");
            reader.section_list_revision=0;const auto original=draw(section);
            check(cached==original,"Decoded Max unions retain exact original order and exclusions");
            reader.section_list_revision=10001u;
        }
        bytes[4]=777u;reader.section_list_revision=10002u;reads=0;
        const auto changed=draw(1);
        check(reads>0&&changed.front()==777u,"A model reload replaces decoded nodes at reused addresses");
    }
    {
        using namespace outrun::enhancements;
        constexpr std::uint32_t part=0x42001000u;
        std::uint16_t live_node=12;
        DrawDistanceReader reader{
            [](std::uint32_t){return 4u;},
            [&](std::uint32_t address){return address==part+4u?live_node:std::uint16_t(0xffffu);}
        };
        auto draw=[&]{return draw_distance_nodes(0,6,3,part,0,1,reader);};
        reader.section_list_revision=1;
        const auto first=draw();
        check(node_list_find(first)->front()==12,"Use the first visibility source's node");
        check(draw()==first,"Keep the cache warm while the section source is live");
        live_node=31;
        reader.section_list_revision=2;
        const auto second=draw();
        check(second!=first&&node_list_find(second)->front()==31,"Reused course address does not inherit visibility nodes");
        check(draw()==second,"Reuse the new revision on the next display frame");
        live_node=67;
        reader.section_list_revision=3;
        check(node_list_find(draw())->front()==67,"In-place model reload invalidates merged visibility");
        reader.section_list_revision=0;
        live_node=83;
        check(node_list_find(draw())->front()==83,"An unidentified source reads current bytes");
        live_node=99;
        check(node_list_find(draw())->front()==99,"An unidentified source cannot hit another source's cached list");

        constexpr std::uint16_t detail=126,proxy=0;
        const std::array extended{node_list_add(&detail,1),node_list_add(&proxy,1)};
        set_tweak_draw_distance(0);
        live_node=proxy;
        reader.section_list_revision=4;
        const auto authored=draw_distance_palm_buildings(extended,part+4u,reader);
        check(node_list_find(authored[1])->front()==proxy,"Retain the authored Palm proxy");
        check(draw_distance_palm_buildings(extended,part+4u,reader)==authored,"Reuse the current Palm selection");
        live_node=1;
        reader.section_list_revision=5;
        const auto reloaded=draw_distance_palm_buildings(extended,part+4u,reader);
        check(node_list_find(reloaded[0])->front()==detail&&node_list_find(reloaded[1])->front()==0xffffu,
              "Read the new Palm schedule when the authored address is reused");
        live_node=proxy;
        reader.section_list_revision=6;
        set_tweak_draw_distance(128);
        const auto shorter=draw_distance_palm_buildings(extended,part+4u,reader);
        check(node_list_find(shorter[0])->front()==detail&&node_list_find(shorter[1])->front()==0xffffu,
              "Every extended distance keeps one stable detailed facade");
        set_tweak_draw_distance(1024);
        const auto max=draw_distance_palm_buildings(extended,part+4u,reader);
        check(node_list_find(max[0])->front()==detail&&node_list_find(max[1])->front()==0xffffu,
              "Max keeps detail even when the current section requests the proxy");
    }
    {
        using namespace outrun::enhancements;
        outrun::platform::RetailAssetStore store;
        store.root=argv[1];
        Bytes file;
        check(outrun::platform::retail_asset_read_relative_inflated(store,"Stage/PALM_T/CS_CS_PALM_T_bin.sz",file)&&file.size()>12,
              "Read the PC PALM_T visibility table");
        const Bytes visibility(file.begin()+4,file.end());
        const auto part=u32(visibility,8+4);
        const auto rows=lists(visibility,1,2);
        DrawDistanceReader reader{
            [&](unsigned at){return u32(visibility,at);},
            [&](unsigned at){return std::uint16_t(visibility.at(at)|unsigned(visibility.at(at+1))<<8);},
            {},false,7
        };
        constexpr std::array<std::uint16_t,3> shore{0,24,25};
        for(const unsigned distance:{0u,1024u}){
            set_tweak_draw_distance(distance);
            for(const bool arcade:{false,true}){
                reader.arcade_models=arcade;
                for(const auto section:{287u,288u,365u,423u,424u}){
                    for(const bool enabled:{true,false}){
                        set_tweak(Tweak::CourseGeometryFixes,enabled);
                        const auto address=draw_distance_nodes(distance?8u:0u,60,1,part,section,
                            unsigned(rows.size()),reader,0,restore_palm_trial_shore(section));
                        const auto* nodes=node_list_find(address);
                        const bool expected=enabled&&section>=288u&&section<=423u;
                        check(nodes&&std::all_of(shore.begin(),shore.end(),[&](auto node){
                            return std::count(nodes->begin(),nodes->end(),node)==(expected?1:0);
                        }),"PALM_T shore follows its own section range in both asset modes");
                    }
                }
            }
        }
        set_tweak(Tweak::CourseGeometryFixes,true);
    }
    {
        using namespace outrun::enhancements;
        const bool arcade=tweak_on(Tweak::ArcadeModels);
        set_tweak(Tweak::ArcadeModels,false);
        for(const bool geometry:{false,true}){
            set_tweak(Tweak::CourseGeometryFixes,geometry);
            outrun::platform::RetailAssetStore store;store.root=argv[1];
            Bytes file;
            check(outrun::platform::retail_asset_read_relative_inflated(store,"Stage/NEWY/cs_cs_newy_pmt.sz",file),
                  "Read the original Skyscrapers model through the normal asset loader");
            const auto materials=16u+u32(file,16u+0x18u+5u*0x3cu+0x34u);
            for(unsigned material=0;material<7u;++material)
                check((u32(file,materials+material*0x58u+0x50u)==PcHiddenFoliageTag)==(material>=4u),
                      "Only the three incompatible PC canopy materials retain original visibility");
        }
        set_tweak(Tweak::CourseGeometryFixes,true);
        set_tweak(Tweak::ArcadeModels,arcade);
    }
    const auto original=outrun::enhancements::arcade_xmt_member(read(std::string(argv[2])+"/cs_cs_palm_bin.gz"),nullptr);
    check(original.size()>12,"Read genuine arcade Palm visibility");
    Bytes converted;check(outrun::enhancements::arcade_model_file(argv[2],"stage/palm/cs_cs_palm_bin.sz",std::string(argv[1])+"/STAGE/PALM/cs_cs_palm_bin.sz",converted),"Convert native visibility");
    converted.erase(converted.begin(),converted.begin()+4);
    const unsigned objects=(u32(original,8)-8)/4;unsigned city_nodes=0;
    for(unsigned object=0;object<objects;++object){const auto expected=lists(original,object,4),actual=lists(converted,object,2);
        if(object==3)for(const auto& row:expected)city_nodes+=unsigned(row.size());
        check(actual==expected,object==3?"Arcade hillside city remains visible despite unused PC counterpart":"Other Palm object visibility stays authored");}
    check(city_nodes>0,"The original really uses the city, so an empty comparison cannot pass");
    // Each original Palm proxy occupies the same location as its detailed
    // counterpart. Exercise both representations at every authored section.
    const std::array<unsigned,32> palm_details{
        126,127,124,121,118,120,123,122,125,171,157,163,170,156,114,119,
        115,116,117,111,112,113,164,172,160,158,159,165,173,135,136,152};
    const auto palm_near=lists(original,2,4),palm_far=lists(original,3,4);
    const auto palm_near_part=u32(converted,8+2*4),palm_far_part=u32(converted,8+3*4);
    check(palm_near.size()==palm_far.size()&&palm_near.size()==591,"Complete Palm LOD section schedule");
    outrun::enhancements::DrawDistanceReader palm_reader;
    palm_reader.arcade_models=true;
    palm_reader.u32=[&](unsigned at){return u32(converted,at);};
    palm_reader.u16=[&](unsigned at){return unsigned(converted.at(at))|unsigned(converted.at(at+1))<<8;};
    outrun::enhancements::set_tweak_draw_distance(1024);
    const auto contains=[](const auto& nodes,unsigned node){return std::find(nodes.begin(),nodes.end(),node)!=nodes.end();};
    unsigned conflicts=0,proxy_only=0;
    for(unsigned section=0;section<palm_near.size();++section){
        const std::array<std::uint32_t,2> extended{
            outrun::enhancements::draw_distance_nodes(8,0,2,palm_near_part,section,unsigned(palm_near.size()),palm_reader),
            outrun::enhancements::draw_distance_nodes(8,0,3,palm_far_part,section,unsigned(palm_far.size()),palm_reader)};
        const auto extended_near=*outrun::enhancements::node_list_find(extended[0]);
        const auto extended_far=*outrun::enhancements::node_list_find(extended[1]);
        const auto selected=outrun::enhancements::draw_distance_palm_buildings(
            extended,palm_far_part+u32(converted,palm_far_part+section*4),palm_reader);
        const auto& near=*outrun::enhancements::node_list_find(selected[0]);
        const auto& far=*outrun::enhancements::node_list_find(selected[1]);
        for(unsigned proxy=0;proxy<palm_details.size();++proxy){
            const auto detail=palm_details[proxy];
            const bool own_near=contains(palm_near[section],detail),own_far=contains(palm_far[section],proxy);
            const bool before_near=contains(extended_near,detail),before_far=contains(extended_far,proxy);
            const bool after_near=contains(near,detail),after_far=contains(far,proxy);
            conflicts+=before_near&&before_far;
            proxy_only+=before_far&&!before_near;
            check(!(own_near&&own_far),"Cabinet authored LOD selections are exclusive");
            check(!(after_near&&after_far),"Max distance never draws both Palm LODs");
            check((before_near||before_far)==(after_near||after_far),"The distance extension still draws every selected building");
            check(after_near==(before_near||before_far)&&!after_far,
                  "Max uses the same detailed Palm facade in every section where either version is visible");
        }
        for(auto node:extended_near)if(!contains(palm_details,node))
            check(contains(near,node),"Other Palm scenery retains extended visibility");
    }
    check(conflicts>0,"Genuine extended Palm lists contain overlapping LODs before selection");
    check(proxy_only>0,"Genuine sections exercise Max with only the distant LOD originally selected");

    const auto castle_original=outrun::enhancements::arcade_xmt_member(read(std::string(argv[2])+"/cs_cs_cast_bin.gz"),nullptr);
    Bytes castle;
    check(outrun::enhancements::arcade_model_file(argv[2],"stage/cast/cs_cs_cast_bin.sz",std::string(argv[1])+"/STAGE/CAST/cs_cs_cast_bin.sz",castle),
        "Convert genuine arcade Castle Wall lists");
    castle.erase(castle.begin(),castle.begin()+4);
    check((u32(castle_original,8)-8)/4==7,"Castle arcade asset contains seven scenery groups");
    for(unsigned object=0;object<7;++object)
        check(lists(castle,object,2)==lists(castle_original,object,4),"Castle Wall retains its original arcade wall and scenery selection");
    struct CloudBank {const char* code;unsigned stage,object;};
    for(const auto& cloud:{CloudBank{"clou",5,2},CloudBank{"mach",23,10}})for(bool arcade:{false,true}){
        Bytes file;const auto relative=std::string("stage/")+cloud.code+"/cs_cs_"+cloud.code+"_bin.sz";
        if(arcade)check(outrun::enhancements::arcade_model_file(argv[2],relative,std::string(argv[1])+"/"+relative,file),"Convert genuine arcade cloud lists");
        else check(outrun::platform::retail_asset_inflate_sz(read(std::string(argv[1])+"/"+relative),file),"Read genuine PC cloud lists");
        file.erase(file.begin(),file.begin()+4);
        const auto expected=lists(file,cloud.object,2);check(expected.size()>400,"Exercise the full nonempty cloud schedule");
        const auto part=u32(file,8+cloud.object*4);
        outrun::enhancements::DrawDistanceReader reader;
        reader.arcade_models=arcade;reader.u32=[&](unsigned a){return u32(file,a);};
        reader.u16=[&](unsigned a){return unsigned(file.at(a))|unsigned(file.at(a+1))<<8;};
        outrun::enhancements::set_tweak_draw_distance(1024);
        for(unsigned section=0;section<expected.size();++section){
            const auto address=outrun::enhancements::draw_distance_nodes(8,cloud.stage,cloud.object,part,section,unsigned(expected.size()),reader);
            std::vector<unsigned> actual;
            if(const auto* extra=outrun::enhancements::node_list_find(address))actual.assign(extra->begin(),extra->end());
            else for(unsigned a=address;reader.u16(a)!=0xffffu;a+=2)actual.push_back(reader.u16(a));
            check(actual==expected[section],"Max distance retains authored cloud reveal timing in every section");
        }
    }
    // Exact camera picks identified these future-section nodes; never remove
    // them from their authored current section or suppress the whole object.
    struct Case {const char* code;unsigned stage,object,pc,arcade;};
    unsigned preserved=0,suppressed=0;
    for(const auto& c:{Case{"amaz",22,3,15,15},Case{"maya",25,2,696,700},
        Case{"maya",25,2,697,701},Case{"maya",25,2,699,703},Case{"maya",25,2,700,704},
        Case{"maya",25,2,702,706},Case{"maya",25,2,729,733},Case{"maya",25,2,731,735},Case{"east",29,1,60,62},Case{"flor",28,5,0,0},
        Case{"metr",11,7,0xffffffffu,2},Case{"metr",11,7,0xffffffffu,4},Case{"metr",11,7,0xffffffffu,5}}){
        for(bool arcade:{false,true}){
            if(!arcade&&c.pc==0xffffffffu)continue; // cabinet-only impostor schedule
            Bytes file;const auto relative=std::string("stage/")+c.code+"/cs_cs_"+c.code+"_bin.sz";
            if(arcade)check(outrun::enhancements::arcade_model_file(argv[2],relative,std::string(argv[1])+"/"+relative,file),"Read genuine arcade extended-visibility case");
            else check(outrun::platform::retail_asset_inflate_sz(read(std::string(argv[1])+"/"+relative),file),"Read genuine PC extended-visibility case");
            file.erase(file.begin(),file.begin()+4);
            const auto rows=lists(file,c.object,2);const auto part=u32(file,8+c.object*4),node=arcade?c.arcade:c.pc;
            bool encountered=false,hidden=false;
            outrun::enhancements::DrawDistanceReader reader;
            reader.arcade_models=arcade;reader.u32=[&](unsigned a){return u32(file,a);};
            reader.u16=[&](unsigned a){return unsigned(file.at(a))|unsigned(file.at(a+1))<<8;};
            for(unsigned section=0;section+1<rows.size();++section){
                const auto address=outrun::enhancements::draw_distance_nodes(8,c.stage,c.object,part,section,unsigned(rows.size()),reader);
                const auto* merged=outrun::enhancements::node_list_find(address);check(merged!=nullptr,"Exercise a real Max-distance union");
                const bool own=std::find(rows[section].begin(),rows[section].end(),node)!=rows[section].end();
                const bool drawn=std::find(merged->begin(),merged->end(),node)!=merged->end();
                check(drawn==own,"Identified wall/tree stays visible exactly in its authored current sections at Max distance");
                encountered|=own;hidden|=!own;preserved+=own;suppressed+=!own;
            }
            check(encountered&&hidden,"Regression covers both original use and premature visibility");
        }
    }
    check(preserved>100&&suppressed>100,"Nonempty retained and suppressed section coverage");
    {
        using namespace outrun::enhancements;
        struct Pair {unsigned stage,first_object,first_node,second_object,second_node;};
        constexpr Pair alternatives[]{
#include "enhancements/arcade_visibility_pairs.inc"
        };
        const char* codes[]{"palm","lake","indu","alpi","snow","clou","cast","ghos","fore","dese",
            "tuli","metr","ruin","cape","impe","beac","sequ","niag","lasv","alas","gran","sanf","amaz","mach","yose","maya","newy","prin","flor","east"};
        unsigned resolved=0,retained=0;
        for(unsigned stage=0;stage<std::size(codes);++stage){
            if(std::none_of(std::begin(alternatives),std::end(alternatives),[&](const auto& p){return p.stage==stage;}))continue;
            const auto relative=std::string("stage/")+codes[stage]+"/cs_cs_"+codes[stage]+"_bin.sz";
            Bytes file;check(arcade_model_file(argv[2],relative,std::string(argv[1])+"/"+relative,file),"Read owned arcade alternative schedules");
            file.erase(file.begin(),file.begin()+4);
            const auto objects=(u32(file,8)-8)/4;
            std::vector<std::vector<std::vector<unsigned>>> rows;
            for(unsigned object=0;object<objects;++object)rows.push_back(lists(file,object,2));
            DrawDistanceReader reader;
            reader.arcade_models=true;reader.section_list_revision=100000u+stage;
            reader.u32=[&](unsigned at){return u32(file,at);};
            reader.u16=[&](unsigned at){return std::uint16_t(file.at(at)|unsigned(file.at(at+1))<<8);};
            for(const auto& p:alternatives)if(p.stage==stage){
                check(p.first_object<objects&&p.second_object<objects,"Alternative metadata names existing objects");
                for(unsigned section=0;section<rows[p.first_object].size();++section)
                    check(!(contains(rows[p.first_object][section],p.first_node)&&contains(rows[p.second_object][section],p.second_node)),
                          "Genuine arcade schedules never co-select an identified alternative pair");
            }
            for(const unsigned distance:{128u,256u,512u,1024u}){
                set_tweak_draw_distance(distance);
                for(unsigned section=0;section+1<rows[0].size();section+=17u){
                    std::vector<std::uint32_t> extended,authored;
                    for(unsigned object=0;object<objects;++object){
                        const auto part=u32(file,8+object*4);
                        extended.push_back(draw_distance_nodes(8,stage,object,part,section,unsigned(rows[object].size()),reader));
                        authored.push_back(part+u32(file,part+section*4u));
                    }
                    const auto selected=draw_distance_arcade_alternatives(stage,extended,authored,reader);
                    check(draw_distance_arcade_alternatives(stage,extended,authored,reader)==selected,"Unchanged scenery reuses its resolved node lists");
                    for(unsigned object=0;object<objects;++object){
                        const auto* nodes=node_list_find(selected[object]);check(nodes!=nullptr,"Resolved scenery list stays live");
                        for(const auto node:rows[object][section]){
                            check(contains(*nodes,node),"All authored current-section scenery survives alternative resolution");++retained;
                        }
                    }
                    for(const auto& p:alternatives)if(p.stage==stage){
                        const auto a=contains(*node_list_find(selected[p.first_object]),p.first_node);
                        const auto b=contains(*node_list_find(selected[p.second_object]),p.second_node);
                        check(!(a&&b),"Extended visibility never superposes authored alternatives");
                        if(contains(*node_list_find(extended[p.first_object]),p.first_node)&&
                           contains(*node_list_find(extended[p.second_object]),p.second_node))++resolved;
                    }
                    reader.arcade_models=false;
                    check(draw_distance_arcade_alternatives(stage,extended,authored,reader)==extended,"PC geometry never receives arcade alternative filtering");
                    reader.arcade_models=true;
                }
            }
        }
        check(resolved>100&&retained>1000,"Real courses exercise overlapping alternatives and preserved scenery");
        std::printf("Arcade alternatives: %u overlaps resolved; %u authored nodes retained\n",resolved,retained);
    }
    std::printf("arcade_visibility: %u checks; %u genuine city node references; %u overlapping Palm LOD selections removed; %u proxy-only selections use detail at Max\n",checks,city_nodes,conflicts,proxy_only);return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Visibility exception: %s\n",e.what());return 2;}}
