#include "platform/xbox_course_slot.hpp"
#include "enhancements/config.hpp"
#if OR2_ENHANCEMENTS
#include "platform/native_runtime.hpp"
#include "platform/course_asset_pack.hpp"
#include "platform/retail_asset_store.hpp"
#include "enhancements/xbox_stages.hpp"
#include "system/exe_image.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <string>
#include <vector>
namespace outrun::platform {
namespace {
constexpr std::uint32_t PrimaryDescriptors=0x6A54E0u,DescriptorBytes=0x98u;
constexpr std::uint32_t RouteBytes=0x100u;   // per section in the port area (the longest, 7C, takes 0x84)
static_assert(RouteBytes*enhancements::XboxSectionCount<=ExePortAreaSize);
struct Slot{bool on=false;std::uint8_t saved[DescriptorBytes]{};std::string folder;};
std::array<Slot,enhancements::XboxSectionCount>& slot_table(){static std::array<Slot,enhancements::XboxSectionCount> s;return s;}
std::uint32_t host_token(int host){return exe_image_u32(PrimaryDescriptors+std::uint32_t(host)*4u);}
// The host's stage folder: the directory of its collision file (+0C, "\Stage\LAKE\coli_CS_LAKE_bin.sz").
std::string stage_folder(std::uint32_t token){
    std::string path;const std::uint32_t at=exe_image_u32(token+0x0Cu);
    for(std::uint32_t i=0;at&&i<260u;++i){const char ch=char(*exe_image_bytes(at+i,1));if(!ch)break;path.push_back(ch);}
    const auto s=path.find_last_of("\\/");
    return s==std::string::npos?std::string():path.substr(0,s+1);
}
// The descriptor in the image and in the course pack's copy (the 44D720 tables read it there).
void write_descriptor(NativeRuntimeContext& c,int host,const std::uint8_t* bytes){
    exe_image_patch(host_token(host),bytes,DescriptorBytes);
    if(const auto* pack=c.game_mode.course_assets;pack&&std::size_t(host)<pack->descriptors.storage.size())
        std::memcpy(const_cast<CourseAssetPack*>(pack)->descriptors.storage[std::size_t(host)].data(),bytes,DescriptorBytes);
}
void forget(NativeRuntimeContext& c,const std::string& folder){
    if(auto* retail=c.event_function36.retail_assets)retail_asset_forget_folder(*retail,folder);
}
bool apply_sections(NativeRuntimeContext& c,unsigned sections);
}

bool xbox_course_slot_apply(NativeRuntimeContext& c,unsigned sections){
    (void)xbox_course_slot_course(c,-1);
    return apply_sections(c,sections);
}
namespace {
bool apply_sections(NativeRuntimeContext& c,unsigned sections){
    auto& slots=slot_table();
    unsigned active=0;for(int s=0;s<enhancements::XboxSectionCount;++s)if(slots[s].on)active|=1u<<s;
    if(sections==active)return true;
    for(int s=0;s<enhancements::XboxSectionCount;++s){   // the hosts' own courses again
        auto& slot=slots[s];if(!slot.on)continue;
        write_descriptor(c,xbox_course_slot_host(s),slot.saved);
        forget(c,slot.folder);
        slot=Slot{};
    }
    enhancements::xbox_stage_redirect_clear();
    if(!sections)return true;
    if(sections>>enhancements::XboxSectionCount||!enhancements::xbox_stages_available()||!exe_image_loaded())return false;
    for(int s=0;s<enhancements::XboxSectionCount;++s){
        if(!(sections>>s&1u))continue;
        const int host=xbox_course_slot_host(s);
        const auto token=host_token(host);
        auto& slot=slots[s];std::memcpy(slot.saved,exe_image_bytes(token,DescriptorBytes),DescriptorBytes);
        const auto route_va=ExePortAreaVa+std::uint32_t(s)*RouteBytes;
        std::vector<std::uint8_t> descriptor,route;
        slot.folder=stage_folder(token);
        if(slot.folder.empty()||!enhancements::xbox_stage_host_descriptor(s,slot.saved,route_va,descriptor,route)||route.size()>RouteBytes){
            slot=Slot{};(void)apply_sections(c,0u);return false;}
        exe_image_patch(route_va,route.data(),std::uint32_t(route.size()));
        write_descriptor(c,host,descriptor.data());
        slot.on=true;
        enhancements::xbox_stage_redirect_add(slot.folder,s);
        forget(c,slot.folder);
    }
    return true;
}
}   // namespace

namespace {
// The secondary descriptors (6A55E8, 77 tokens) the course's junctions and goal take: 72..74, which
// only csc_data_cvt_ren's tables name (never raced with a bonus course; restored after it).
constexpr std::uint32_t SecondaryTokens=0x6A55E8u,ResourcePaths=0x633558u;
constexpr std::uint32_t SecondarySlot[3]{72u,73u,74u};               // 1N, 1Q, goal
constexpr std::uint32_t SecondaryTemplate[3]{10u,11u,0u};            // BK_TULI / BK_METR goals, BK_PALM fork
constexpr std::uint32_t SecondaryArea=ExePortAreaVa+0x800u;          // past the routes (7 x 0x100)
static_assert(0x800u+3u*DescriptorBytes<=ExePortAreaSize);
constexpr std::uint32_t NoResource=0x223u;
// The sections of each course in race order (Xbox SCRIPTDATA.BIN ScudCourse / DaytonaCourse) and the
// junction after each (0 BK_1N, 1 BK_1Q, 2 the goal).
struct Leg{int section,junction;};
constexpr Leg ScudRace[4]{{0,0},{1,1},{2,1},{3,2}};
constexpr Leg DaytonaUsa2[3]{{5,0},{6,0},{4,2}};
struct CourseState{
    int course=-1;
    std::uint32_t saved_tokens[3]{};
    std::vector<std::uint8_t> records;std::int32_t count=0;
    float ends[2][6]{};
    std::vector<std::string> files;   // the donor BK files read as the junctions'
};
CourseState& course_state(){static CourseState s;return s;}
std::string exe_string(std::uint32_t at){
    std::string s;
    for(std::uint32_t i=0;at&&i<260u;++i){const char ch=char(*exe_image_bytes(at+i,1));if(!ch)break;s.push_back(ch);}
    return s;
}
void write_secondary_token(NativeRuntimeContext& c,std::uint32_t index,std::uint32_t token){
    exe_image_patch(SecondaryTokens+index*4u,&token,4);
    if(const auto* pack=c.game_mode.course_assets;pack&&index<pack->descriptors.secondary_count)
        const_cast<CourseAssetPack*>(pack)->descriptors.secondary_tokens[index]=token;
}
void put(std::uint8_t* d,std::uint32_t at,std::uint32_t v){std::memcpy(d+at,&v,4);}
std::uint32_t get(const std::uint8_t* d,std::uint32_t at){std::uint32_t v;std::memcpy(&v,d+at,4);return v;}
void course_off(NativeRuntimeContext& c){
    auto& st=course_state();
    if(st.course<0)return;
    for(int i=0;i<3;++i)write_secondary_token(c,SecondarySlot[i],st.saved_tokens[i]);
    for(int j=0;j<2;++j)enhancements::xbox_junction_set_token(j,0u,st.ends[j]);
    for(const auto& f:st.files)forget(c,f);
    enhancements::xbox_goal_set_token(0u);
    st=CourseState{};
}
}

bool xbox_course_slot_course(NativeRuntimeContext& c,int course){
    auto& st=course_state();
    if(course>=0&&course==st.course)return true;
    course_off(c);
    if(course<0){(void)apply_sections(c,0u);return true;}
    if(course>=XboxCourseCount){(void)apply_sections(c,0u);return false;}
    const Leg* legs=course==0?ScudRace:DaytonaUsa2;const int n=course==0?4:3;
    unsigned sections=0;for(int i=0;i<n;++i)sections|=1u<<legs[i].section;
    if(!apply_sections(c,sections))return false;
    const auto fail=[&]{course_off(c);(void)apply_sections(c,0u);return false;};
    std::uint32_t lengths[2]{};
    for(int j=0;j<2;++j)if(!enhancements::xbox_junction_end(j,st.ends[j],lengths[j]))return fail();
    for(int i=0;i<3;++i)st.saved_tokens[i]=exe_image_u32(SecondaryTokens+SecondarySlot[i]*4u);
    st.course=course;
    // The descriptors: a junction is its template (a goal BK: one model, no objects) with its donor's
    // BK files read as the junction's, no LRBK / ENVBK of its own and its length; the goal is the fork
    // without its model (the Xbox's goals 0x12 / 0x13: no BK model, the fork's collision and ENVBK).
    for(int i=0;i<3;++i){
        std::uint8_t d[DescriptorBytes];
        std::memcpy(d,exe_image_bytes(exe_image_u32(SecondaryTokens+SecondaryTemplate[i]*4u),DescriptorBytes),DescriptorBytes);
        put(d,0x30,0u);put(d,0x34,0u);
        if(i<2){
            const std::uint32_t model=get(d,0x04);
            const auto model_path=exe_string(exe_image_u32(ResourcePaths+model*4u)),coli_path=exe_string(get(d,0x0C));
            if(model>=NoResource||model_path.empty()||coli_path.empty())return fail();
            put(d,0x10,model);put(d,0x60,NoResource);
            put(d,0x7C,(get(d,0x7C)&0xFFFF0000u)|lengths[i]);
            enhancements::xbox_stage_redirect_file(model_path,i,enhancements::XboxJunctionFile::Model);
            enhancements::xbox_stage_redirect_file(coli_path,i,enhancements::XboxJunctionFile::Collision);
            st.files.push_back(model_path);st.files.push_back(coli_path);
        }else{put(d,0x04,NoResource);put(d,0x38,NoResource);}
        const std::uint32_t token=SecondaryArea+std::uint32_t(i)*DescriptorBytes;
        exe_image_patch(token,d,DescriptorBytes);
        write_secondary_token(c,SecondarySlot[i],token);
        if(i<2)enhancements::xbox_junction_set_token(i,token,st.ends[i]);
        else enhancements::xbox_goal_set_token(token);
    }
    for(const auto& f:st.files)forget(c,f);
    // The records (44D720 table, csc_data_cvt's layout): +04 key, +1C primary, +20 secondary, +2C / +30
    // the next record's key on both sides (-1 after the last); 44D720 fills the rest.
    st.count=n;st.records.assign(std::size_t(n)*driving::PcCourseRecord44d720Size,0u);
    return true;
}
bool xbox_course_slot_records_active(){return course_state().course>=0;}
bool xbox_course_slot_any(){
    for(const auto& slot:slot_table())if(slot.on)return true;
    return course_state().course>=0;
}
driving::PcCourseRecordSource44d720 xbox_course_slot_records(void*,const char*){
    auto& st=course_state();
    if(st.course<0)return {};
    const Leg* legs=st.course==0?ScudRace:DaytonaUsa2;
    std::fill(st.records.begin(),st.records.end(),0u);   // 44D720 rewrote the last load's
    for(std::int32_t i=0;i<st.count;++i){
        auto* r=st.records.data()+std::size_t(i)*driving::PcCourseRecord44d720Size;
        const std::uint32_t next=i+1<st.count?std::uint32_t(i+1):0xFFFFFFFFu;
        put(r,0x04,std::uint32_t(i));put(r,0x1C,std::uint32_t(xbox_course_slot_host(legs[i].section)));
        put(r,0x20,SecondarySlot[legs[i].junction]);put(r,0x2C,next);put(r,0x30,next);
    }
    return {st.records.data(),st.records.size(),st.count};
}
}

#else
namespace outrun::platform {
bool xbox_course_slot_apply(NativeRuntimeContext&,unsigned sections){return sections==0;}
bool xbox_course_slot_course(NativeRuntimeContext&,int course){return course<0;}
bool xbox_course_slot_any(){return false;}
bool xbox_course_slot_records_active(){return false;}
driving::PcCourseRecordSource44d720 xbox_course_slot_records(void*,const char*){return {};}
}
#endif // OR2_ENHANCEMENTS
