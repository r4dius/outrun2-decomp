#include "platform/vita_actor_pack.hpp"
#include "platform/race_area.hpp"
#include "system/exe_image.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <stdexcept>
#include <vector>

namespace outrun::platform {
namespace {
constexpr unsigned Player=1,Rivals=2,Traffic=4,Characters=8,Shared=16,GraphBase=0x57000000u;
struct Asset {unsigned category{},resource{},cube{},slot{};std::string path;};
struct Colour {unsigned list{},key{};std::vector<unsigned> alternate;};
struct State {
    unsigned mask{};std::array<std::uint8_t,30*296> layouts{};
    std::array<unsigned,44> lods{};std::vector<std::uint8_t> graph;
    std::map<unsigned,unsigned> hands;std::vector<Colour> colours;
    std::vector<Asset> assets;std::map<std::string,std::size_t> paths;std::map<unsigned,std::size_t> banks;
    std::array<std::uint8_t,44*68> car_records{};bool records_ready{};
    bool selected(unsigned category)const{return category==Shared?mask!=0:(mask&category)!=0;}
};
State state;
std::string normalize(std::string s){
    for(auto& c:s){if(c=='\\')c='/';else if(c>='A'&&c<='Z')c+=32;}
    while(!s.empty()&&s.front()=='/')s.erase(s.begin());return s;
}
struct Reader {
    std::vector<std::uint8_t> data;std::size_t at{};
    const std::uint8_t* take(std::size_t n){if(at>data.size()||n>data.size()-at)throw std::runtime_error("truncated actor metadata");const auto* p=data.data()+at;at+=n;return p;}
    unsigned u(){const auto* p=take(4);return unsigned(p[0])|(unsigned(p[1])<<8)|(unsigned(p[2])<<16)|(unsigned(p[3])<<24);}
    void align(){take((-at)&3u);}
};
bool exists(const std::string& path){auto* f=std::fopen(path.c_str(),"rb");if(!f)return false;std::fclose(f);return true;}
bool valid_path(const std::string& s){return !s.empty()&&s.front()!='/'&&s.find(':')==std::string::npos&&s.find("..") == std::string::npos&&s.find('\\')==std::string::npos&&s.find('\0')==std::string::npos;}
void put(std::uint8_t* p,unsigned v){for(unsigned i=0;i<4;++i)p[i]=std::uint8_t(v>>(i*8));}
}
bool vita_actor_configure(const std::string& root,const std::string& home,std::string& message){
    state=State{};message.clear();
    const auto prefix=root+"/psp_actors/";
    std::unique_ptr<std::FILE,decltype(&std::fclose)> file(std::fopen((prefix+"metadata.bin").c_str(),"rb"),std::fclose);
    if(!file){message="R12 PSP actor pack absent; PC actors selected";return false;}
    try{
        State next;next.mask=Player|Rivals|Traffic|Characters;
        if(auto* options=std::fopen((home+"/vita-actors.ini").c_str(),"rb")){
            char line[256];while(std::fgets(line,sizeof line,options)){
                std::string s=normalize(line);while(!s.empty()&&(s.back()=='\r'||s.back()=='\n'||s.back()==' '))s.pop_back();
                const auto e=s.find('=');if(e==std::string::npos)continue;
                const auto k=s.substr(0,e),v=s.substr(e+1);unsigned bit=0;
                if(k=="player")bit=Player;else if(k=="rivals")bit=Rivals;else if(k=="traffic")bit=Traffic;else if(k=="characters")bit=Characters;
                if(bit){if(v=="psp")next.mask|=bit;else if(v=="pc")next.mask&=~bit;else{std::fclose(options);throw std::runtime_error("actor choice must be pc or psp");}}
            }std::fclose(options);
        }
        if(std::fseek(file.get(),0,SEEK_END))throw std::runtime_error("cannot size actor metadata");
        const auto size=std::ftell(file.get());if(size<28||size>2*1024*1024)throw std::runtime_error("actor metadata size invalid");
        std::rewind(file.get());Reader r;r.data.resize(std::size_t(size));
        if(std::fread(r.data.data(),1,r.data.size(),file.get())!=r.data.size())throw std::runtime_error("actor metadata read failed");
        if(std::memcmp(r.take(8),"OR2ACT12",8)||r.u()!=1)throw std::runtime_error("unsupported actor metadata version");
        const auto assets=r.u(),graph=r.u(),hands=r.u(),colours=r.u();
        if(assets>256||graph>1024*1024||hands>256||colours>512)throw std::runtime_error("actor metadata limits exceeded");
        std::memcpy(next.layouts.data(),r.take(next.layouts.size()),next.layouts.size());
        for(auto& lod:next.lods){lod=r.u();if(lod<GraphBase||lod-GraphBase+20>graph)throw std::runtime_error("actor LOD root outside graph");}
        const auto* g=r.take(graph);next.graph.assign(g,g+graph);
        for(unsigned i=0;i<hands;++i){const auto old=r.u(),value=r.u();next.hands.emplace(old,value);}
        for(unsigned i=0;i<colours;++i){Colour c;c.list=r.u();c.key=r.u();const auto n=r.u();if(n>16)throw std::runtime_error("actor colour row too large");for(unsigned j=0;j<n;++j)c.alternate.push_back(r.u());next.colours.push_back(std::move(c));}
        unsigned missing=0;
        for(unsigned i=0;i<assets;++i){
            Asset a;a.category=r.u();a.resource=r.u();a.cube=r.u();a.slot=r.u();const auto n=r.u();if(!n||n>256)throw std::runtime_error("actor path length invalid");
            const auto* p=r.take(n);a.path.assign(reinterpret_cast<const char*>(p),n);r.align();
            if(!valid_path(a.path)||(a.category!=Player&&a.category!=Rivals&&a.category!=Traffic&&a.category!=Characters&&a.category!=Shared))throw std::runtime_error("actor path/category invalid");
            if(next.selected(a.category)&&!exists(prefix+a.path))missing|=a.category;
            if(!next.paths.emplace(a.path,next.assets.size()).second)throw std::runtime_error("duplicate actor path");
            if(a.resource&&!next.banks.emplace(a.resource,next.assets.size()).second)throw std::runtime_error("duplicate actor resource");
            next.assets.push_back(std::move(a));
        }
        if(r.at!=r.data.size())throw std::runtime_error("trailing actor metadata");
        if(missing)throw std::runtime_error("selected actor pack incomplete; install every pack member");
        state=std::move(next);char msg[160];std::snprintf(msg,sizeof msg,"R12 actors: player=%s rivals=%s traffic=%s characters=%s files=%u",
            state.mask&Player?"PSP":"PC",state.mask&Rivals?"PSP":"PC",state.mask&Traffic?"PSP":"PC",state.mask&Characters?"PSP":"PC",unsigned(state.assets.size()));message=msg;return true;
    }catch(const std::exception& e){state=State{};message="R12 actor pack rejected; PC actors selected: "+std::string(e.what());return false;}
}
std::string vita_actor_path(const std::string& root,const std::string& relative){
    const auto i=state.paths.find(normalize(relative));if(i==state.paths.end())return {};
    const auto& a=state.assets[i->second];return state.selected(a.category)?root+"/psp_actors/"+a.path:std::string{};
}
const std::uint8_t* vita_actor_player_layout(unsigned model,const std::uint8_t* original){return (state.mask&Player)&&model<30?state.layouts.data()+model*296:original;}
void vita_actor_car_tables(PcRaceMemory& m){
    if(!(state.mask&(Rivals|Traffic)))return;
    if(!state.records_ready){
        std::memcpy(state.car_records.data(),exe_image_bytes(0x650500u,30*68),30*68);
        std::memcpy(state.car_records.data()+30*68,exe_image_bytes(0x650cf8u,14*68),14*68);
        for(unsigned i=0;i<44;++i)if(state.mask&(i<30?Rivals:Traffic))put(state.car_records.data()+i*68,state.lods[i]);
        state.records_ready=true;
    }
    m.map_const(GraphBase,state.graph.data(),state.graph.size());
    m.map_const(0x650500u,state.car_records.data(),state.car_records.size());
}
std::uint32_t vita_actor_hand(std::uint32_t h){if(state.mask&Characters)if(auto i=state.hands.find(h);i!=state.hands.end())return i->second;return h;}
std::uint32_t vita_actor_cube(std::uint32_t token){
    if(auto i=state.banks.find(token>>16);i!=state.banks.end()){const auto& a=state.assets[i->second];if(state.selected(a.category)&&a.cube==token)return (token&0xffff0000u)|a.slot;}return token;
}
bool vita_actor_colour(std::uint32_t list,std::uint32_t key,std::uint32_t index,std::uint32_t& alt,bool& handled){
    handled=false;if(auto i=state.banks.find(key>>16);i!=state.banks.end())handled=state.selected(state.assets[i->second].category);
    if(!handled)return false;
    for(const auto& c:state.colours)if(c.list==list&&c.key==key&&index<c.alternate.size()){alt=c.alternate[index];return true;}
    return false;
}
}
