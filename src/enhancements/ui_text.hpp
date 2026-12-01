#pragma once
// Port enhancement: the text the enhancements add to the game's screens (the Options > Settings
// rows and their values, the CUSTOM VIEW editor) in the language the game runs (language.hpp:
// outrun2006.ini LANGUAGE, 0 English, 1 French, 2 German, 3 Italian, 4 Spanish), written in the
// fonts' character table as the game's text tables are (465DF0 keeps each UTF-16 unit's low byte:
// à..ü 0x8A..0x9D, À..Ü 0xA4..0xB7, ç 0xA0, ß 0xA1, Ç 0xBA, ñ 0xCC, Ñ 0xCE). On/Off are the
// game's own words (text 0x12 / 0x13: Oui / Non, An / Aus, Sì / No, Sí / No) and the language
// names its own (text 0x0D..0x11, each in its language). The table (ui_text_table.inc) is made from
// work/enhancements/lang/ui_text.json by mk_ui_text.py, which checks every entry fits the window.
#include "enhancements/config.hpp"
#include <cstdint>
#include <string>
#include <string_view>

namespace outrun::enhancements {
// `english` in `language`; text without an entry is returned as it is ("1280x720", "FXAA", "4X").
// "Up 10" / "Down 4" (the CUSTOM VIEW angle) translate their word.
std::string ui_text(std::string_view english,std::uint32_t language);
#if OR2_ENHANCEMENTS
// The same in the language the LANGUAGE row has selected (the game switches to it at once).
std::string ui_text(std::string_view english);
#else
inline std::string ui_text(std::string_view english){return std::string(english);}   // the original game: no added text
#endif
}
