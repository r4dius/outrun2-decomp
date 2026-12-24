#pragma once
// Port enhancement (not in the PC game): LANGUAGE in Options > Settings. The PC
// game reads it once from outrun2006.ini (40E4D0 -> [740CA0], stored in [7D2698]
// by 4493D0); here a change is saved to that file in the game's own "KEY = value"
// form and handed to the game host, which switches the text, the 2D banks and
// [7D2698] at the next frame (game_host set_game_language).
#include "enhancements/config.hpp"
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace outrun::enhancements {
// The languages the retail data ships (465DF0's text files 0..4; 5, english.bin, is not shipped).
constexpr std::uint32_t LanguageCount=5;
const char* language_label(std::uint32_t language);   // "English", "French", ... (the game's value style)
// The language of a POSIX locale name ("fr_FR.UTF-8", "de", "es_MX@euro"): its index, English when
// the game has no such language.
std::uint32_t language_from_locale(const std::string& locale);
// The same from the environment's values: `locale` (the first set of LC_ALL, LC_MESSAGES, LANG) and
// `preferred` (LANGUAGE, "fr:de:en": the first one the game has; not read in the C locale, as gettext).
std::uint32_t language_from_environment(const std::string& locale,const std::string& preferred);
// The language to start in when outrun2006.ini has no LANGUAGE, set by a port that knows the
// system's; none (the default) keeps the PC game's own (French, .data 1).
void set_language_default(std::uint32_t language);
std::optional<std::uint32_t> language_default();
// The game host: the outrun2006.ini to rewrite, the language now running and the
// call that switches the game to another one. Without a target (or without the
// call) there is no row.
void set_language_target(std::string ini_path,std::uint32_t running,std::function<void(std::uint32_t)> apply);
void clear_language_target();
bool language_available();
std::uint32_t language_selected();
// The game host switched the game to `language` (the row's change or another caller): the row and
// the enhancements' text (ui_text.hpp) follow it.
void language_switched(std::uint32_t language);
// The row's values and the index of the selected one.
std::vector<std::string> language_choices(int& index);
// One step left / right (no wrap): saved and applied; false at either end.
bool language_step(bool next);
// outrun2006.ini text with LANGUAGE set to `language` (the other bytes kept, the key appended when missing).
std::string language_ini_text(const std::string& text,std::uint32_t language);
#if !OR2_ENHANCEMENTS
// The original game: no LANGUAGE row; outrun2006.ini's LANGUAGE as read at boot.
inline const char* language_label(std::uint32_t){return "";}
inline std::uint32_t language_from_locale(const std::string&){return 0u;}
inline std::uint32_t language_from_environment(const std::string&,const std::string&){return 0u;}
inline void set_language_default(std::uint32_t){}
inline std::optional<std::uint32_t> language_default(){return std::nullopt;}
inline void set_language_target(std::string,std::uint32_t,std::function<void(std::uint32_t)>){}
inline void clear_language_target(){}
inline bool language_available(){return false;}
inline std::uint32_t language_selected(){return 0u;}
inline void language_switched(std::uint32_t){}
inline std::vector<std::string> language_choices(int& index){index=0;return {};}
inline bool language_step(bool){return false;}
inline std::string language_ini_text(const std::string& text,std::uint32_t){return text;}
#endif
}
