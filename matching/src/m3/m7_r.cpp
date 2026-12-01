// Game functions of the m7 share (eighteenth batch: profile screen layout).
#include "matching.h"

struct Widget_4e2640
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void show();

    void FUN_48e530(float, float);
};

struct Anim_4e2640
{
    void FUN_4659f0();
};

struct Rec_4e2640
{
    char pad[0x108];
    float time;
    char pad10c[0x40c - 0x10c];
};

struct Slot_4e2640
{
    int id;
    int f4;
    int f8;
};

extern Rec_4e2640 *g_7b17f0_r4e2640;
extern int g_7b17f8_r4e2640;
extern Rec_4e2640 g_7c23e0_rec;

struct Scr_4e2640
{
    char pad0[0x3c];
    int last;
    char pad40[4];
    int cur;
    char pad48[0x3580 - 0x48];
    float x;
    float y;
    Widget_4e2640 w3588;
    char pad358c[0x3a14 - 0x358c];
    Widget_4e2640 w3a14;
    char pad3a18[0x3ea0 - 0x3a18];
    Widget_4e2640 w3ea0;
    char pad3ea4[0x432c - 0x3ea4];
    Widget_4e2640 w432c;
    char pad4330[0x47b8 - 0x4330];
    Widget_4e2640 w47b8;
    char pad47bc[0x4c44 - 0x47bc];
    Widget_4e2640 w4c44;
    char pad4c48[0x50d0 - 0x4c48];
    Widget_4e2640 w50d0;
    char pad50d4[0x555c - 0x50d4];
    Anim_4e2640 a555c;
    char pad555d[0x55fc - 0x555d];
    Anim_4e2640 a55fc;
    char pad55fd[0x569c - 0x55fd];
    Anim_4e2640 a569c;
    char pad569d[0x573c - 0x569d];
    Anim_4e2640 a573c;
    char pad573d[0x9c94 - 0x573d];
    Slot_4e2640 slots[16];

    void FUN_4e2640();
};

// NONMATCHING: 0.92: EXE keeps a dead comiss of the record time after the copy (probably two identical branches merged) and stores x/y before reading cur/last
void Scr_4e2640::FUN_4e2640()
{
    x = 80.0f;
    y = 60.0f;
    if (cur == last)
    {
        w3a14.FUN_48e530(359.0f, 209.0f);
        w432c.FUN_48e530(x + 284.0f, y + 195.0f);
        w47b8.FUN_48e530(x + 279.0f, y + 218.0f);
    }
    else
    {
        int k = g_7b17f8_r4e2640;
        int id = slots[cur].id;
        if (id == k)
            (*(g_7b17f0_r4e2640 + id)) = g_7c23e0_rec;
        w432c.FUN_48e530(x + 279.0f, y + 195.0f);
        w3a14.FUN_48e530(x + 274.0f, y + 149.0f);
        w47b8.FUN_48e530(x + 279.0f - 5.0f, y + 218.0f);
    }
    w3588.FUN_48e530(x + 122.0f, y + 107.0f);
    w3588.show();
    w3a14.show();
    w3ea0.FUN_48e530(x + 279.0f, y + 172.0f);
    w3ea0.show();
    w432c.show();
    w47b8.show();
    w4c44.FUN_48e530(x + 130.0f, y + 251.0f);
    w4c44.show();
    a555c.FUN_4659f0();
    a569c.FUN_4659f0();
    a55fc.FUN_4659f0();
    w50d0.FUN_48e530(x + 390.0f, y + 83.0f);
    w50d0.show();
    a573c.FUN_4659f0();
}
KEEP_METHOD(void, Scr_4e2640, FUN_4e2640, ())
