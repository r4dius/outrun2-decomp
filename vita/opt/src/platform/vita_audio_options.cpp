#include "platform/vita_audio_options.hpp"
#include "platform/psp_stage_data.hpp"
#include <atomic>
#include <cstdio>
#include <memory>

namespace outrun::platform {
namespace {
std::atomic<std::uint8_t> g_mode{std::uint8_t(VitaAudioMode::Full)},g_source{std::uint8_t(VitaMusicSource::Pc)};
std::atomic<unsigned> g_generation{0};
// Opened once at boot, never closed: the game thread's checks take no lock while the loader
// thread reads (psp::Archive::read serialises its own file).
std::atomic<psp::Archive*> g_archive{nullptr};
// The PSP's BGM table (EBOOT name table, the same order as the PC table 771AD8): files of ALL.PSP
// under \MUSIC\. SEGA441 is not in the PSP archive.
constexpr const char* PspTracks[]{
    "01SPLASH_WAVE.AT3","02MAGICAL_SOUND_SHOWER.AT3","03PASSING_BREEZE.AT3","04RISKY_RIDE1.AT3","05SHINY_WORLD.AT3",
    "06NIGHT_FLIGHT.AT3","07LIFE_WAS_A_BORE.AT3","08_RADIATION.AT3","09_NIGHT_BIRD.AT3","03SPLASH_WAVE_CVT.AT3",
    "01MAGICAL_SOUND_SHOWER_CVT.AT3","02PASSING_BREEZE_CVT.AT3","04SHAKE_THE_STREET_CVT.AT3","05RUSH_A_DIFFICULTY_CVT.AT3",
    "06WHO_ARE_YOU_CVT.AT3","07KEEP_YOUR_HEART_CVT.AT3","17_SPLASH_EURO.AT3","18_MSS_EURO.AT3","19_PASSING_EURO.AT3",
    "20_RISKY_GUITAR.AT3","21_SHAKE_ARR.AT3","22_WHO_RU_ARR.AT3","23_RUSH_ARR.AT3","24_KEEP_ARR.AT3","25_SHINY_PRO.AT3",
    "26_NIGHT_FLIGHT_PRO.AT3","27_BORE_INS.AT3","28_NIGHT_FLIGHT_INS.AT3","08LAST_WAVE.AT3",nullptr,"BEACH_WAVE.AT3",
    "TITLE_PATTERN1.AT3","TITLE_01.AT3","SEL_01SPLASH_W.AT3","SEL_02MAGICAL_S.AT3","SEL_03PASSING_B.AT3","SEL_04RISKY_R.AT3",
    "SEL_05SHINY_W.AT3","SEL_06NIGHT_F.AT3","SEL_07LIFE_WAS.AT3","SEL_08_RADIATION.AT3","SEL_09_NIGHT_BIRD.AT3",
    "SEL_03SPLASH_WAVE_ORG.AT3","SEL_01MGCL_SND_SHWR_ORG.AT3","SEL_02PASSING_BREEZE_ORG.AT3","SEL_04SHAKE_THE_STREET.AT3",
    "SEL_05RUSH_A_DIFFICULTY.AT3","SEL_06WHO_ARE_YOU.AT3","SEL_07KEEP_YOUR_HEART.AT3","SEL_17_SPLASH_EUROMIX.AT3",
    "SEL_18_MSS_EUROMIX.AT3","SEL_19_PASSING_EUROMIX.AT3","SEL_20_RISKY_GUITAR.AT3","SEL_21_SHAKE_ARR.AT3",
    "SEL_22_WHO_RU_ARR.AT3","SEL_23_RUSH_ARR.AT3","SEL_24_KEEP_YR_HRT_ARR.AT3","SEL_25_SHINY_PRO.AT3","SEL_26_NIGHT_PRO.AT3",
    "SEL_27_BORE_INS.AT3","SEL_28_NIGHT_INS.AT3","OR2ED1.AT3","OR2ED2.AT3","OR2ED3A.AT3","OR2ED3B.AT3","OR2ED4.AT3","OR2ED5.AT3"};
constexpr unsigned PspTrackCount=sizeof PspTracks/sizeof PspTracks[0];
static_assert(PspTrackCount==0x43u,"the PC table 771AD8 has 0x43 tracks");
std::string trim(std::string s){while(!s.empty()&&(s.back()=='\r'||s.back()=='\n'||s.back()==' '||s.back()=='\t'))s.pop_back();
    while(!s.empty()&&(s.front()==' '||s.front()=='\t'))s.erase(s.begin());return s;}
std::string lower(std::string s){for(char& c:s)if(c>='A'&&c<='Z')c=char(c+32);return s;}
std::string psp_path(const std::string& name){return std::string("MUSIC/")+name;}
}
VitaAudioMode vita_audio_mode(){return VitaAudioMode(g_mode.load(std::memory_order_relaxed));}
void set_vita_audio_mode(VitaAudioMode m){g_mode.store(std::uint8_t(m));g_generation.fetch_add(1);}
VitaMusicSource vita_music_source(){return VitaMusicSource(g_source.load(std::memory_order_relaxed));}
void set_vita_music_source(VitaMusicSource s){g_source.store(std::uint8_t(s));g_generation.fetch_add(1);}
unsigned vita_audio_generation(){return g_generation.load();}
const char* vita_audio_mode_key(VitaAudioMode m){return m==VitaAudioMode::Off?"off":m==VitaAudioMode::NoMusic?"nomusic":"full";}
const char* vita_music_source_key(VitaMusicSource s){return s==VitaMusicSource::Psp?"psp":"pc";}
void vita_audio_options_configure(const std::string& data_root,const std::string& options_ini){
    std::string archive="ALL.PSP";
    if(auto* f=std::fopen(options_ini.c_str(),"rb")){
        char b[1024];
        while(std::fgets(b,sizeof b,f)){
            const std::string l=b;const auto e=l.find('=');if(e==std::string::npos)continue;
            const auto k=lower(trim(l.substr(0,e)));const auto v=lower(trim(l.substr(e+1)));
            if(k=="vita_audio")g_mode.store(std::uint8_t(v=="off"?VitaAudioMode::Off:v=="nomusic"?VitaAudioMode::NoMusic:VitaAudioMode::Full));
            else if(k=="vita_music")g_source.store(std::uint8_t(v=="psp"?VitaMusicSource::Psp:VitaMusicSource::Pc));
            else if(k=="psp_archive")archive=trim(l.substr(e+1));
        }
        std::fclose(f);
    }
    const bool absolute=!archive.empty()&&(archive.front()=='/'||archive.find(':')!=std::string::npos);
    if(!g_archive.load()){
        auto a=std::make_unique<psp::Archive>();std::string error;
        if(a->open(absolute?archive:data_root+"/"+archive,error)&&a->contains(psp_path(PspTracks[0])))g_archive.store(a.release());
    }
    g_generation.fetch_add(1);
}
const char* vita_psp_music_name(unsigned track){return track<PspTrackCount?PspTracks[track]:nullptr;}
bool vita_psp_music_available(unsigned track){
    const char* name=vita_psp_music_name(track);if(!name)return false;
    auto* a=g_archive.load();return a&&a->contains(psp_path(name));
}
bool vita_psp_music_read(unsigned track,std::vector<std::uint8_t>& bytes,std::string& error){
    const char* name=vita_psp_music_name(track);
    if(!name){error="music: no PSP track "+std::to_string(track);return false;}
    auto* a=g_archive.load();
    if(!a){error="music: PSP archive unavailable";return false;}
    return a->read(psp_path(name),bytes,error);
}
}
