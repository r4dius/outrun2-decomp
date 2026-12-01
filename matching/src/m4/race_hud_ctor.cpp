// flags: /O2 /Ob1 /GL /Gy /EHsc
#include "matching.h"
// Race HUD object and its per-player panel constructors.

struct Sprite_465160
{
    Sprite_465160();
    ~Sprite_465160();

    char pad0[0xa0];
};

struct Gauge_51c050
{
    Gauge_51c050();
    virtual ~Gauge_51c050();

    char pad4[0x488];
};

struct Panel_51c050
{
    char pad0[0x60];
    char b60;
    char pad61;
    short w62;
    char b64;
    char pad65[3];
    Gauge_51c050 gauge0;
    Gauge_51c050 gauge1;
    Gauge_51c050 gauge2;
    Sprite_465160 sprite0;
    Sprite_465160 sprite1;
    Sprite_465160 sprite2;
    Sprite_465160 sprite3;
    Sprite_465160 sprite4;
    Sprite_465160 sprite5;
    Sprite_465160 sprite6;
    Sprite_465160 sprite7;
    Sprite_465160 sprite8;
    Sprite_465160 sprite9;

    __declspec(dllexport) Panel_51c050();
    ~Panel_51c050();
};

Panel_51c050::Panel_51c050()
{
    b60 = 0;
    b64 = 0;
    w62 = 0;
}

struct Part_51e080
{
    Part_51e080();
    ~Part_51e080();

    char pad0[0x8c];
};

struct Hud_51e080
{
    char pad0[0x30];
    Panel_51c050 panels[15];
    Panel_51c050 panels2[15];
    char pad26118[8];
    Sprite_465160 sprite;
    Gauge_51c050 gauge;
    char pad2664c[0x24];
    Part_51e080 parts[15];

    __declspec(dllexport) Hud_51e080();
    void FUN_51c440(int, int);
};

Hud_51e080::Hud_51e080()
{
    FUN_51c440(3, 1);
}
