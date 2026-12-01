// flags: /O2 /Ob1 /GL /Gy /EHsc
#include "matching.h"
// Main menu object constructor (static object at 0x7f9460).

struct Sprite_465160
{
    Sprite_465160();
    ~Sprite_465160();

    char pad0[0xa0];
};

struct Menu_7f9460
{
    char pad0[0x60];
    int f60;
    char pad64[0x24];
    int f88;
    char pad8c[0x60];
    int fec;
    char padf0[0x5828 - 0xf0];
    Sprite_465160 icons[15];
    Sprite_465160 labels[31];
    Sprite_465160 cursor;

    __declspec(dllexport) Menu_7f9460();
    void FUN_481250(int mode);
};

Menu_7f9460::Menu_7f9460()
{
    FUN_481250(1);
    f60 = 0;
    fec = 0;
    f88 = 0;
}
