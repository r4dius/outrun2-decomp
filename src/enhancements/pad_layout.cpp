#include "enhancements/pad_layout.hpp"

#if OR2_ENHANCEMENTS
namespace outrun::enhancements {
namespace {
bool g_nintendo{};
}
void pad_layout_set_nintendo(bool nintendo){g_nintendo=nintendo;}
bool pad_layout_nintendo(){return g_nintendo;}
}
#endif
