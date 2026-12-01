#pragma once
// Port enhancement: the CUSTOM VIEW editor (custom_view=1, camera_views.hpp). In the race pause,
// SETTINGS > CUSTOM VIEW (Cross / Enter) turns the SETTINGS window into the editor: the game's
// own list, window, font and arrows (settings_rows.hpp) with the rows
//   HEIGHT  DISTANCE  ANGLE  FOV   Left / Right step the value
//   SAVE                           keeps the values (options.ini) and returns to SETTINGS
//   CANCEL                         restores the values before it and returns (also Back)
// The race stays paused; the race camera runs on CUSTOM VIEW and the platform gives it one
// update a frame (the paused race runs no CAMERA event), so each change shows at once.
#include "enhancements/config.hpp"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>

namespace outrun::enhancements {
// The SETTINGS window's state: Build / Restore are done by its next display (settings_rows.cpp).
enum class ViewEditorMenu : std::uint8_t { Closed, Build, Open, Restore };
constexpr std::size_t ViewEditorRows=6,ViewEditorValueRows=4,ViewEditorSave=4,ViewEditorCancel=5;
const char* view_editor_label(std::size_t row);   // HEIGHT .. CANCEL
#if OR2_ENHANCEMENTS
void view_editor_start();
bool view_editor_active();
ViewEditorMenu view_editor_menu();
void view_editor_set_menu(ViewEditorMenu);
// One step of a value row (0 HEIGHT .. 3 FOV); false at either end.
bool view_editor_step(std::size_t row,bool next);
// SAVE (options.ini) or CANCEL (the values and the view before it); the SETTINGS rows come back.
void view_editor_close(bool save);
// 4D86F0 while the editor is open: the list row and the 48F5F0 action (0 confirm, 1 back,
// 3 / 5 left / right). Empty for an action the list keeps (2 / 4); `sound` is 4249F0(1).
std::optional<bool> view_editor_action(std::size_t row,std::uint32_t action,const std::function<bool()>& sound);
#else
inline void view_editor_start(){}
inline bool view_editor_active(){return false;}
inline ViewEditorMenu view_editor_menu(){return ViewEditorMenu::Closed;}
inline void view_editor_set_menu(ViewEditorMenu){}
inline bool view_editor_step(std::size_t,bool){return false;}
inline void view_editor_close(bool){}
inline std::optional<bool> view_editor_action(std::size_t,std::uint32_t,const std::function<bool()>&){return std::nullopt;}
#endif
}
