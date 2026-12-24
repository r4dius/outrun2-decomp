// The language the game starts in without a LANGUAGE in outrun2006.ini (enhancements/language.hpp). No game data.
#include "enhancements/language.hpp"
#include "platform/pc_glare.hpp"   // outrun2006.ini
#include <cstdio>
#include <exception>
#include <stdexcept>
namespace en=outrun::enhancements;
namespace {
unsigned checks=0;
void check(bool ok,const char* what){++checks;if(!ok)throw std::runtime_error(what);}
}
int main(){
    try{
        check(en::language_from_locale("en_US.UTF-8")==0u&&en::language_from_locale("fr_CA.UTF-8")==1u&&en::language_from_locale("de")==2u&&
              en::language_from_locale("it_IT@euro")==3u&&en::language_from_locale("es-MX")==4u,"locale names");
        check(en::language_from_locale("pt_BR.UTF-8")==0u&&en::language_from_locale("est")==0u&&en::language_from_locale("")==0u,"other locales: English");
        check(en::language_from_environment("en_US.UTF-8","")==0u&&en::language_from_environment("de_DE.UTF-8","")==2u,"the locale");
        check(en::language_from_environment("en_US.UTF-8","pt_BR:it:fr")==3u&&en::language_from_environment("fr_FR.UTF-8","pt")==1u,"the first LANGUAGE the game has");
        check(en::language_from_environment("C.UTF-8","fr")==0u&&en::language_from_environment("","fr")==0u,"LANGUAGE unused in the C locale");
        check(!en::language_default(),"no default unless the port sets one");
        en::set_language_default(4u);check(en::language_default()==4u,"default set");
        const auto none=outrun::platform::pc_config_parse_40e4d0("DX/FOG = 1\n"),french=outrun::platform::pc_config_parse_40e4d0("LANGUAGE = 1\n");
        check(!none.language_set&&none.language_740ca0==1,"no LANGUAGE: the PC default, French");
        check(french.language_set&&french.language_740ca0==1,"LANGUAGE read");
        std::printf("language: %u checks ok\n",checks);return 0;
    }catch(const std::exception& e){std::printf("FAIL after %u checks: %s\n",checks,e.what());return 1;}
}
