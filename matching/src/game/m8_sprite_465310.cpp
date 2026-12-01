// Sprite move and scale tweens, and the result panel sprites that use them.
#include "matching.h"

struct Sprite_465310
{
    int f0;
    char pad4[0x4];
    int f8;
    char padc[0x1c];
    int f28;
    char pad2c[0x14];
    float x;
    float y;
    float z;
    float targetX;
    float targetY;
    float f54;
    float velX;
    float velY;
    float f60;
    float scaleX;
    float scaleY;
    float scaleZ;
    float scaleTargetX;
    float scaleTargetY;
    float f78;
    float scaleVelX;
    float scaleVelY;
    float f84;
    int moving;
    int scaling;
    int moveNext;
    int scaleNext;
    int *anchor;
    int hasAnchor;

    void setAnchor(int *p) { anchor = p; hasAnchor = p != 0; };
    void FUN_465200(Sprite_465310 *from);
    void FUN_465250();
    int FUN_4652e0();
    void FUN_465310(float x, float y, float time, int next);
    void FUN_4653c0(float x, float y, float time, int next);
    void FUN_465860(int, int, int, int, int, int, int, float, float, float, int);
    void FUN_465970();
};

struct Panel_4fe6c0
{
    char pad0[0x5bd0];
    int f5bd0;
    char pad5bd4[0x14];
    Sprite_465310 sel;
    char pad5c88[0x1e0];
    Sprite_465310 s0;
    Sprite_465310 s1;
    Sprite_465310 s2;
    char pad6048[0x140];
    Sprite_465310 slots[12];
    char pad6908[0xc94];
    int f759c;
    char pad75a0[0x4c];
    int state;
    int f75f0;
    int f75f4;
    char pad75f8[0x8c];
    int anchor[2];

    void FUN_4fe6c0(int id, int unused, float scale, int v, int last);
    void FUN_4fe760();
    void FUN_4fd060(int which);
};

extern float g_850b90;

void Panel_4fe6c0::FUN_4fe6c0(int id, int unused, float scale, int v, int last)
{
    s0.FUN_465250();
    s0.FUN_465860(id, -1, -1, 5, 0, anchor[0], anchor[1], 0.001f, 0.001f, 1.0f, last);
    s0.setAnchor(anchor);
    s0.FUN_465970();
    s0.FUN_465310(scale, scale, 0.35f, 0);
    state = 1;
    f75f0 = v;
}
KEEP_METHOD(void, Panel_4fe6c0, FUN_4fe6c0, (int, int, float, int, int))

void Panel_4fe6c0::FUN_4fe760()
{
    switch (state)
    {
    case 1:
        if (f75f4 == 1 || (f75f0 == 1 && f759c == 4 && !f5bd0 && sel.FUN_4652e0()))
        {
            state = 2;
            f75f4 = 0;
            sel.FUN_465250();
            s1.FUN_465200(&s0);
            s0.FUN_465250();
            s1.setAnchor(0);
            s1.FUN_465970();
            s1.FUN_4653c0(180.0f - g_850b90, -110.0f, 0.35f, 0);
            s1.FUN_465310(0.75f, 0.75f, 0.35f, 0);
        }
        break;
    case 2:
        if (!s1.moving)
        {
            s2.FUN_465250();
            s2.FUN_465200(&s1);
            s2.f28 = 1;
            s2.FUN_465970();
            s1.FUN_465250();
            state = 3;
        }
        break;
    case 4:
        s0.FUN_465250();
        s1.FUN_465250();
        s2.FUN_465250();
        state = 0;
        break;
    }
}
KEEP_METHOD(void, Panel_4fe6c0, FUN_4fe760, ())

struct Hud_4687c0
{
    char pad0[0x4c];
    Sprite_465310 back;
    int padec;
    Sprite_465310 items[7];
    int count;
    Sprite_465310 label;

    void FUN_48e530(float x, float y);
    void FUN_4687c0(float x, float y);
};

extern float g_64c6d8;
extern float g_64c6dc;

void Hud_4687c0::FUN_4687c0(float x, float y)
{
    for (char i = 0; i < count; i++)
        items[i].FUN_4653c0(x, y, 0.0f, 0);
    back.FUN_4653c0(x, y, 0.0f, 0);
    label.FUN_4653c0(g_64c6d8 + x - 320.0f, g_64c6dc + y - 240.0f, 0.0f, 0);
    FUN_48e530(x, y);
}
KEEP_METHOD(void, Hud_4687c0, FUN_4687c0, (float, float))

void FUN_424940(unsigned int id);

void Panel_4fe6c0::FUN_4fd060(int which)
{
    int k = 0;
    if (!which)
    {
        if (slots[1].f8 != -1)
            return;
        slots[1].FUN_465860(0x2b000e, -1, -1, 4, 1, anchor[0], anchor[1], 1.0f, 1.0f, 3.0f, 0);
        slots[1].FUN_465970();
        return;
    }
    for (int i = 2; i < 12; i++)
    {
        if (slots[i].f8 == -1)
            k = i;
    }
    Sprite_465310 *sp = &slots[k];
    sp->FUN_465860(0x2b0015, 0x3d, 0x69, 5, 1, anchor[0], anchor[1], 1.0f, 1.0f, 2.0f, 0);
    sp->FUN_4653c0(130.0f - g_850b90, -85.0f, 0.25f, 0);
    FUN_424940(0x52);
    sp->FUN_465970();
}
KEEP_METHOD(void, Panel_4fe6c0, FUN_4fd060, (int))

struct Pos_468c00
{
    float x;
    float y;
};

extern int g_7f9420;
extern int g_5b09e0[];
extern int g_5b0720[];
extern Pos_468c00 g_64c6d8_pos[];
void FUN_4249f0(int);

struct Hud_468c00
{
    char pad0[0x554];
    Sprite_465310 label;
    char pad5f4[0x114];
    int flags;

    Pos_468c00 *FUN_48e550(Pos_468c00 *out);
    void FUN_468c00(int idx);
};

// NONMATCHING: the EXE loads g_7f9420 before the index argument and keeps the first FUN_48e550 result in ebx; ours loads the argument first
void Hud_468c00::FUN_468c00(int idx)
{
    int old = g_7f9420;
    int k = idx + old * 4;
    int n;
    if (flags & 2)
        n = g_5b09e0[k];
    else
        n = g_5b0720[k];
    g_7f9420 = n;
    if (g_7f9420 != old)
        FUN_4249f0(1);
    if (g_7f9420 < 0x24)
    {
        if (old >= 0x24)
        {
            label.FUN_465250();
            label.f0 = 0x2c012f;
        }
    }
    else if (g_7f9420 == 0x25)
    {
        if (old != g_7f9420)
        {
            label.FUN_465250();
            label.f0 = 0x2c012c;
        }
    }
    else if (g_7f9420 == 0x26)
    {
        if (old != g_7f9420)
        {
            label.FUN_465250();
            label.f0 = 0x2c012d;
        }
    }
    else if (g_7f9420 >= 0x27)
    {
        if (old != g_7f9420)
        {
            label.FUN_465250();
            label.f0 = 0x2c0130;
        }
    }
    Pos_468c00 a;
    Pos_468c00 b;
    Pos_468c00 *p = FUN_48e550(&a);
    label.FUN_4653c0(g_64c6d8_pos[g_7f9420].x + p->x - 320.0f, FUN_48e550(&b)->y + g_64c6d8_pos[g_7f9420].y - 240.0f, 0.0f, 0);
    if (label.f8 == -1)
        label.FUN_465970();
}
KEEP_METHOD(void, Hud_468c00, FUN_468c00, (int))
