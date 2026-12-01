#include "enhancements/view_editor.hpp"
#include "enhancements/camera_views.hpp"
#include "enhancements/tweaks.hpp"

namespace outrun::enhancements {
const char* view_editor_label(std::size_t row){
    static constexpr const char* Labels[ViewEditorRows]{"HEIGHT","DISTANCE","ANGLE","FOV","SAVE","CANCEL"};
    return row<ViewEditorRows?Labels[row]:"";
}
namespace {
constexpr CustomViewRow ValueRows[ViewEditorValueRows]{CustomViewRow::Height,CustomViewRow::Distance,CustomViewRow::Pitch,CustomViewRow::Fov};
ViewEditorMenu g_menu{};
ExtraView g_extra{};   // the view before it, back on cancel
}
void view_editor_start(){
    auto& v=g_camera_views;
    if(!v.custom_on||v.editing)return;
    v.backup=v.custom;g_extra=v.extra;v.editing=true;
    v.extra=ExtraView::Custom;   // the race camera shows CUSTOM VIEW meanwhile
    g_menu=ViewEditorMenu::Build;
}
bool view_editor_active(){return g_camera_views.editing;}
ViewEditorMenu view_editor_menu(){return g_menu;}
void view_editor_set_menu(ViewEditorMenu m){g_menu=m;}
bool view_editor_step(std::size_t row,bool next){
    return g_camera_views.editing&&row<ViewEditorValueRows&&custom_view_step(ValueRows[row],next);
}
void view_editor_close(bool save){
    auto& v=g_camera_views;
    if(!v.editing)return;
    if(save){save_custom_view();v.show_custom=true;}
    else{v.custom=v.backup;v.extra=g_extra;}
    v.editing=false;g_menu=ViewEditorMenu::Restore;
}
std::optional<bool> view_editor_action(std::size_t row,std::uint32_t action,const std::function<bool()>& sound){
    switch(action){
    case 0:   // confirm (Cross / Enter): SAVE, the window's left button, on any row
        view_editor_close(true);return sound();
    case 1:view_editor_close(false);return true;   // back: as CANCEL
    case 3:case 5:return view_editor_step(row,action==5)?sound():true;
    default:return std::nullopt;
    }
}
}
