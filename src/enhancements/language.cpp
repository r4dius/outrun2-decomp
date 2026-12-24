#include "enhancements/language.hpp"
#include <algorithm>
#include <fstream>
#include <iterator>
#include <utility>

namespace outrun::enhancements {
namespace {
struct Target {
    bool set{};
    std::string ini;
    std::uint32_t selected{};
    std::function<void(std::uint32_t)> apply;
};
Target& target(){static Target t;return t;}
bool space(char c){return c==' '||c=='\t'||c=='\r'||c=='\n';}
}
const char* language_label(std::uint32_t language){
    static constexpr const char* Labels[LanguageCount]{"English","French","German","Italian","Spanish"};
    return language<LanguageCount?Labels[language]:"English";
}
namespace {
// The game's language for a locale name's language part, none when it has no such language.
std::optional<std::uint32_t> known_language(const std::string& locale){
    static constexpr const char* Codes[LanguageCount]{"en","fr","de","it","es"};
    const auto code=locale.substr(0,locale.find_first_of("_.@-"));
    for(std::uint32_t i=0;i<LanguageCount;++i)if(code==Codes[i])return i;
    return std::nullopt;
}
std::optional<std::uint32_t>& default_language(){static std::optional<std::uint32_t> l;return l;}
}
std::uint32_t language_from_locale(const std::string& locale){return known_language(locale).value_or(0u);}
std::uint32_t language_from_environment(const std::string& locale,const std::string& preferred){
    const auto name=locale.substr(0,locale.find('.'));
    if(name.empty()||name=="C"||name=="POSIX")return 0u;
    for(std::size_t at=0;at<preferred.size();){
        const auto end=std::min(preferred.find(':',at),preferred.size());
        if(const auto l=known_language(preferred.substr(at,end-at)))return *l;
        at=end+1;
    }
    return language_from_locale(locale);
}
void set_language_default(std::uint32_t language){default_language()=language<LanguageCount?language:0u;}
std::optional<std::uint32_t> language_default(){return default_language();}
void set_language_target(std::string ini_path,std::uint32_t running,std::function<void(std::uint32_t)> apply){
    // Without the host's call there is nothing to switch: no row.
    auto& t=target();t.ini=std::move(ini_path);t.selected=running<LanguageCount?running:0u;t.apply=std::move(apply);t.set=bool(t.apply);
}
void clear_language_target(){target()=Target{};}
bool language_available(){return target().set;}
std::uint32_t language_selected(){return target().selected;}
void language_switched(std::uint32_t language){if(language<LanguageCount)target().selected=language;}
std::vector<std::string> language_choices(int& index){
    std::vector<std::string> out;
    for(std::uint32_t i=0;i<LanguageCount;++i)out.push_back(language_label(i));
    index=int(target().selected);return out;
}
std::string language_ini_text(const std::string& text,std::uint32_t language){
    const std::string value=std::to_string(language);
    // 40E4D0's tokens: the key, "=", the value, separated by spaces, tabs and line ends.
    for(std::size_t at=text.find("LANGUAGE");at!=std::string::npos;at=text.find("LANGUAGE",at+1)){
        if(at>0&&!space(text[at-1]))continue;
        std::size_t i=at+8;
        if(i<text.size()&&!space(text[i])&&text[i]!='=')continue;
        while(i<text.size()&&space(text[i]))++i;
        if(i>=text.size()||text[i]!='=')continue;
        ++i;while(i<text.size()&&space(text[i]))++i;
        std::size_t end=i;while(end<text.size()&&!space(text[end]))++end;
        return text.substr(0,i)+value+text.substr(end);
    }
    // The file's line ends; CRLF (the installed file's) when it has none.
    const std::string newline=text.find('\n')!=std::string::npos&&text.find("\r\n")==std::string::npos?"\n":"\r\n";
    std::string out=text;
    if(!out.empty()&&out.back()!='\n')out+=newline;
    return out+"LANGUAGE = "+value+newline;
}
bool language_step(bool next){
    auto& t=target();
    if(!t.set)return false;
    const int to=int(t.selected)+(next?1:-1);
    if(to<0||to>=int(LanguageCount))return false;
    t.selected=std::uint32_t(to);
    std::string text;
    {std::ifstream in(t.ini,std::ios::binary);if(in)text.assign(std::istreambuf_iterator<char>(in),{});}
    {std::ofstream out(t.ini,std::ios::binary|std::ios::trunc);if(out)out<<language_ini_text(text,t.selected);}
    t.apply(t.selected);   // set: the host's call exists
    return true;
}
}
