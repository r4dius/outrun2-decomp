#include "enhancements/ui_text.hpp"
#include "enhancements/language.hpp"
#include <array>

namespace outrun::enhancements {
namespace {
struct Entry { const char* english;std::array<const char*,LanguageCount> text; };
constexpr Entry Table[]{
#include "enhancements/ui_text_table.inc"
};
const Entry* find(std::string_view english){
    for(const auto& e:Table)if(english==e.english)return &e;
    return nullptr;
}
}
std::string ui_text(std::string_view english,std::uint32_t language){
    if(language>=LanguageCount)language=0;
    if(const auto* e=find(english))return e->text[language];
    // "Up 10", "Down 4": the word, then the number.
    const auto space=english.rfind(' ');
    if(space!=std::string_view::npos&&space+1<english.size()&&english.find_first_not_of("0123456789",space+1)==std::string_view::npos)
        if(const auto* e=find(english.substr(0,space)))return std::string(e->text[language])+std::string(english.substr(space));
    // "Vulkan (Restart)": the value, then its note in brackets, each translated.
    if(english.size()>3&&english.back()==')')if(const auto open=english.rfind(" (");open!=std::string_view::npos)
        if(const auto* e=find(english.substr(open+2,english.size()-open-3)))
            return ui_text(english.substr(0,open),language)+" ("+e->text[language]+")";
    return std::string(english);
}
std::string ui_text(std::string_view english){return ui_text(english,language_selected());}
}
