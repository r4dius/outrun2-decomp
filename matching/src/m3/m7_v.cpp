// Game functions of the m7 share (twenty-second batch).
#include "matching.h"
#include <stdio.h>

const char *FUN_465eb0(int);

// ---------------------------------------------------------------- 4e5e40

struct Text_4e5e40
{
    virtual void v0();
    virtual void v1();
    virtual void v2();

    bool FUN_48cbb0();
};

struct Sprite_4e5e40
{
    char pad0[8];
    int f8;
    char padc[0x94];

    int FUN_4652e0();
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
};

struct Icon_4e5e40
{
    int a;
    int b;
    int c;
};

struct Lan_4e5e40
{
    const char *FUN_563b10();
};

extern Icon_4e5e40 g_5cde90[8];
extern Icon_4e5e40 g_5cddd0[];
extern float g_69af84;
extern int g_84b344;
extern int g_69af9c;
extern Lan_4e5e40 g_830d48_l;
void FUN_492690(int, const char *, int, int);

struct Scr_4e5e40
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int poll(int);

    char pad4[0x30];
    Text_4e5e40 text;
    char pad38[0x12e4 - 0x38];
    char f12e4;
    char pad12e5[3];
    int result;
    Sprite_4e5e40 icons[8];
    Sprite_4e5e40 marks[8];

    void FUN_4e5db0(int);
    int FUN_4e5e40();
};

int Scr_4e5e40::FUN_4e5e40()
{
    char buf[0x100];
    text.v2();
    if (!text.FUN_48cbb0())
        return 0;
    if (f12e4)
        return result;
    int y;
    int i = 0;
    for (y = 0; i < 8; i++, y += 0x10)
    {
        Sprite_4e5e40 *s = &icons[i];
        if (s->f8 == -1 || s->FUN_4652e0())
        {
            s->FUN_465250();
            s->FUN_465860(g_5cde90[i].a, g_5cde90[i].b, g_5cde90[i].c, 0xe, 1, 0.0f, (float)y + g_69af84, 1.0f,
                          1.0f, 1.0f, 0);
            s->FUN_465970();
        }
        int k = 0xb;
        if (i == g_84b344)
            k = 0xc;
        Sprite_4e5e40 *m = &marks[i];
        m->FUN_465250();
        m->FUN_465860(g_5cddd0[k].a, g_5cddd0[k].b, g_5cddd0[k].c, 0xd, 1, 0.0f, (float)y + g_69af84, 1.0f, 1.0f,
                      1.0f, 0);
        m->FUN_465970();
    }
    switch (poll(1))
    {
    case 0:
        if (g_84b344 <= 1)
            sprintf(buf, FUN_465eb0(0x3cd), g_830d48_l.FUN_563b10());
        else
            sprintf(buf, FUN_465eb0(0x45e), g_830d48_l.FUN_563b10());
        FUN_492690(0xc, buf, g_69af9c, 0xd);
        FUN_4e5db0(0x2e);
        return 0;
    case 1:
        FUN_4e5db0(g_69af9c);
        return 0;
    case 2:
        if (g_84b344 > 0)
            g_84b344--;
        else
            g_84b344 = 7;
        return 0;
    case 4:
        if (g_84b344 < 7)
            g_84b344++;
        else
            g_84b344 = 0;
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Scr_4e5e40, FUN_4e5e40, ())
