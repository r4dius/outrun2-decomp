#pragma once
#include "config.hpp"
#include "menu_profile.hpp"
#include <memory>
#include <optional>
#include <string>
#include <vector>
namespace outrun::platform {class FrontendTitleWidgets;}
namespace outrun::enhancements {
struct MenuState {
    bool active{},configuration_return{},reset_armed{};
    const MenuPlatform* platform{};
    const MenuDefinition* menu{};
    std::vector<MenuEntry> rows;
    std::vector<unsigned> pack_rows;
    struct Location {const MenuDefinition* menu;std::size_t selected,scroll;};
    std::vector<Location> history;
    std::size_t selected{},scroll{};
    bool drawn_reset_armed{};
    unsigned language{};
    unsigned repeat_ticks{};
    unsigned previous_action{12};
    // Port: a held up / down (D-pad, arrow keys or stick) repeats with an acceleration (MenuAccess::control).
    unsigned hold_direction{12},hold_ticks{},hold_next{};
};
struct MenuAccess {
    static bool root(platform::FrontendTitleWidgets&);
    static std::optional<bool> control(platform::FrontendTitleWidgets&,unsigned pc,unsigned& result);
    static bool display(platform::FrontendTitleWidgets&);
    static bool open(platform::FrontendTitleWidgets&,const char* id,bool push=true);
    static bool window(platform::FrontendTitleWidgets&);
    static bool style_dialog(platform::FrontendTitleWidgets&,const char* id,std::string_view body);
    // native_bottom: the bottom edge the PC gives the window (y + height); its rows stay where the PC puts them.
    static bool configuration_window(platform::FrontendTitleWidgets&,std::string_view title,std::string_view body,unsigned flags,unsigned layer,unsigned decoration,float native_bottom);
};
#if OR2_ENHANCEMENTS
// Every authored value row (platform/menu/id) of every platform's layouts that the runtime cannot
// bind to a setting: opening its page would throw "Unbound authored menu entry" (test_menu_entries_bound).
std::vector<std::string> menu_unbound_entries();
#endif
}
