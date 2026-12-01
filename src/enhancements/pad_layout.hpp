#pragma once
#include "enhancements/config.hpp"

namespace outrun::enhancements {
// The Switch uses A on the right and B at the bottom.
#if OR2_ENHANCEMENTS
void pad_layout_set_nintendo(bool nintendo);
bool pad_layout_nintendo();
#else
inline void pad_layout_set_nintendo(bool){}
inline bool pad_layout_nintendo(){return false;}
#endif
}
