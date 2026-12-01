#pragma once
#include <array>
#include <cstddef>
#include <iterator>
#include <string_view>

namespace outrun::enhancements {
enum class MenuField : unsigned {
    X,Y,Width,Height,MinRows,PaddingBottom,RowsX,RowsY,RowsWidth,RowsHeight,RowsStep,RowsVisible,
    LabelX,LabelY,LabelScaleX,LabelScaleY,LabelColor,ValueX,ValueY,ValueWidth,ValueScaleX,ValueScaleY,ValueAlign,ValueColor,
    ArrowsVisible,ArrowsX,ArrowsY,BodyX,BodyY,BodyWidth,BodyHeight,BodyScaleX,BodyScaleY,
    SliderX,SliderY,SliderScaleX,SliderScaleY,LeftVisible,RightVisible,FooterGap,FooterLeftX,FooterRightX,FooterY,
    FooterScaleX,FooterScaleY,LeftIconX,RightIconX,IconY,IconSize,LabelWidth,ScrollX,ScrollY,ScrollWidth,ScrollHeight,Count
};
struct MenuLayout {
    std::array<float,unsigned(MenuField::Count)> values;
    float operator[](MenuField field)const{return values[unsigned(field)];}
};
struct MenuEntry {const char* id;const char* label;const char* opens;unsigned kind;};
struct MenuDefinition {
    const char* id;const char* title;const char* parent;const char* left;const char* family;const char* body;
    MenuLayout layout;bool auto_fit;const MenuEntry* entries;std::size_t count;
};
struct MenuPlatform {
    const char* id;const MenuDefinition*const* menus;std::size_t count;
    const MenuDefinition* find(std::string_view id)const{for(std::size_t i=0;i<count;++i)if(id==menus[i]->id)return menus[i];return nullptr;}
};
const MenuPlatform& menu_platform(std::string_view id={});
}
