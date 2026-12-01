// flags: /O2 /Ob1 /GL /Gy /EHsc
#include "matching.h"
// Lobby screen task hooks.

struct Menu_431850
{
    void FUN_431850();
};

struct Task_435ee0
{
    void FUN_435ee0();
};

extern Task_435ee0 *g_7d68ac;
extern Menu_431850 g_988ed4;

void Task_435ee0::FUN_435ee0()
{
    g_7d68ac = this;
    g_988ed4.FUN_431850();
}
KEEP_METHOD(void, Task_435ee0, FUN_435ee0, ())

struct Sprite_465160
{
    ~Sprite_465160();

    char pad0[0xa0];
};

struct Screen_440da0
{
    __declspec(dllexport) ~Screen_440da0();

    char pad0[0x40c];
    Sprite_465160 sprites[4];
};

Screen_440da0::~Screen_440da0()
{
}
