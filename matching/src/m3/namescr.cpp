// Name entry screen: init and per-frame update.
#include "matching.h"
#include <string.h>

struct Sprite_m3ns
{
    int f0;
    int f4;
    int f8;
    char padc[0xa0 - 0xc];

    void FUN_465250();
    int FUN_4652e0();
    void FUN_4653c0(float x, float y, float z, int flag);
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_4659f0();
};

struct Pos_m3ns
{
    float x;
    float y;
};

struct Guid_m3ns
{
    unsigned int d[4];
};

struct Rec_m3ns
{
    char pad0[0x5];
    unsigned char b5;
    char pad6[0x3c - 0x6];
    Guid_m3ns id;
};

struct Screen_m3ns
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);
    int f4;
    char pad8[0x4c - 0x8];
    Sprite_m3ns cursor;
    int sel;
    Sprite_m3ns sprites[7];
    int count;
    Sprite_m3ns label;
    char text[0x101];
    char pad6f5;
    short len;
    short min;
    short max;
    char done;
    char pad6fd[0x700 - 0x6fd];
    int result;
    char pad704[0x708 - 0x704];
    unsigned int flags;

    Pos_m3ns *FUN_48e550(Pos_m3ns *out);
    char FUN_468d40(int key);
    void FUN_468e00();
    void FUN_468fb0();
    void FUN_468c00(int dir);
    bool FUN_468880();
    int FUN_469130();
};

extern int g_7f9420;
extern Pos_m3ns g_64c6d8;
extern Screen_m3ns *g_95af38;
extern int g_95aec4;
extern Rec_m3ns *g_8606d4[];
extern const Guid_m3ns g_59672c;
extern int g_64c838;
void FUN_4249f0(int);

// NONMATCHING: the EXE clears eax for the memset before the field stores and stores g_7f9420 after the first argument push (scheduling)
bool Screen_m3ns::FUN_468880()
{
    done = 0;
    sel = 1;
    text[0] = 0;
    text[0x100] = 0;
    memset(text, 0, sizeof(text));
    g_7f9420 = 0;
    len = 0;
    min = 0;
    max = 0;
    {
        Pos_m3ns a;
        Pos_m3ns b;
        Pos_m3ns *p = FUN_48e550(&a);
        cursor.FUN_465860(0x2c0110, 0, 0x14, 0xc, 3, p->x, FUN_48e550(&b)->y, 1.0f, 1.0f, 1.0f, 0);
        cursor.FUN_465970();
        p = FUN_48e550(&a);
        sprites[1].FUN_465860(0x2c0110, 0x14, 0x14, 0xc, 0, p->x, FUN_48e550(&b)->y, 1.0f, 1.0f, 1.0f, 0);
        p = FUN_48e550(&a);
        sprites[2].FUN_465860(0x2c0110, 0x15, 0x15, 0xc, 0, p->x, FUN_48e550(&b)->y, 1.0f, 1.0f, 1.0f, 0);
        p = FUN_48e550(&a);
        sprites[3].FUN_465860(0x2c0110, 0x16, 0x16, 0xc, 0, p->x, FUN_48e550(&b)->y, 1.0f, 1.0f, 1.0f, 0);
        p = FUN_48e550(&a);
        sprites[4].FUN_465860(0x2c0110, 0x17, 0x17, 0xc, 0, p->x, FUN_48e550(&b)->y, 1.0f, 1.0f, 1.0f, 0);
        p = FUN_48e550(&a);
        sprites[5].FUN_465860(0x2c0110, 0x18, 0x18, 0xc, 0, p->x, FUN_48e550(&b)->y, 1.0f, 1.0f, 1.0f, 0);
        count = 6;
        for (char i = 0; i < count; i++)
        {
            p = FUN_48e550(&a);
            sprites[i].FUN_4653c0(p->x, FUN_48e550(&b)->y, 0.0f, 0);
        }
        p = FUN_48e550(&a);
        label.FUN_465860(0x2c012f, 0, 0x1e, 0xc, 0, p->x + g_64c6d8.x - 320.0f, FUN_48e550(&b)->y + g_64c6d8.y - 240.0f, 1.0f, 1.0f, 1.0f, 0);
    }
    len = (short)strlen(text);
    g_95af38 = this;
    for (int k = 0; k < g_95aec4; k++)
    {
        Guid_m3ns id = g_8606d4[k]->id;
        if (!memcmp(&id, &g_59672c, sizeof(id)))
        {
            g_8606d4[k]->b5 = 0;
            g_64c838 = k;
            break;
        }
    }
    return true;
}

KEEP_METHOD(bool, Screen_m3ns, FUN_468880, ())

// NONMATCHING: the EXE keeps len in edx across FUN_468d40 (callee-known registers) and shares the sel store tail from case 0x27
int Screen_m3ns::FUN_469130()
{
    if ((flags & 2) && sprites[6].f8 == -1 && cursor.FUN_4652e0())
    {
        Pos_m3ns a;
        Pos_m3ns b;
        Pos_m3ns *p = FUN_48e550(&a);
        sprites[6].FUN_465860(0x2c0110, 0x1d, 0x1d, 0xc, 0, p->x, FUN_48e550(&b)->y, 1.0f, 1.0f, 1.0f, 0);
        count = 7;
        sprites[6].FUN_465970();
        sprites[6].FUN_4659f0();
    }
    cursor.FUN_4659f0();
    if (!cursor.FUN_4652e0())
        return 0;
    if (done)
    {
        v4();
        return result;
    }
    if (label.f8 == -1)
        label.FUN_465970();
    label.FUN_4659f0();
    if (!done && sprites[sel].f8 == -1)
    {
        FUN_468e00();
        sprites[sel].FUN_465970();
        if (count == 7)
            sprites[6].FUN_465970();
    }
    for (int i = 0; i < count; i++)
        sprites[i].FUN_4659f0();
    switch (v5(-1))
    {
    case 0:
    {
        int k = g_7f9420;
        if (k < 0x26)
        {
            if (len < max - 1)
            {
                text[len] = FUN_468d40(k);
                len++;
                if (sel == 3)
                    sel = 1;
                FUN_4249f0(0x40);
            }
            else
                FUN_4249f0(3);
            return 0;
        }
        if (k == 0x26)
        {
            if (len > 0)
            {
                len--;
                FUN_4249f0(0x40);
            }
            else
                FUN_4249f0(3);
            text[len] = 0;
            return 0;
        }
        if (k < 0x27)
            break;
        switch (k)
        {
        case 0x27:
            if (flags & 2)
                break;
            sprites[sel].FUN_465250();
            sel = sel != 2 ? 2 : 1;
            FUN_4249f0(0x40);
            return 0;
        case 0x28:
            if (flags & 4)
                break;
            sprites[sel].FUN_465250();
            sel = sel != 3 ? 3 : 1;
            FUN_4249f0(0x40);
            return 0;
        case 0x29:
            if (flags & 8)
                break;
            sprites[sel].FUN_465250();
            sel = sel == 4 ? 1 : 4;
            FUN_4249f0(0x40);
            return 0;
        case 0x2a:
            if (flags & 0x10)
                break;
            sprites[sel].FUN_465250();
            sel = sel != 5 ? 5 : 1;
            FUN_4249f0(0x40);
            return 0;
        case 0x2b:
            if (!((unsigned int)min > strlen(text)))
            {
                f4 = 0x53;
                result = 1;
                FUN_468fb0();
            }
            FUN_4249f0(0x40);
            return 0;
        }
        break;
    }
    case 1:
        f4 = 0x53;
        result = 2;
        FUN_468fb0();
        FUN_4249f0(0);
        return 0;
    case 3:
        FUN_468c00(0);
        return 0;
    case 2:
        FUN_468c00(1);
        return 0;
    case 5:
        FUN_468c00(2);
        return 0;
    case 4:
        FUN_468c00(3);
        return 0;
    }
    return 0;
}

KEEP_METHOD(int, Screen_m3ns, FUN_469130, ())
