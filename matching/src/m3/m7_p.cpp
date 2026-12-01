// Game functions of the m7 share (sixteenth batch).
#include "matching.h"

void FUN_4249f0(int);

// ---------------------------------------------------------------- 4ddc50

struct Sprite_4ddc50
{
    int f0;

    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
};

extern char g_84b214;

struct Pad_4ddc50
{
    char pad0[4];
    int next;
    char pad8[0x30];
    int anim;
    int page;
    int a;
    int b;
    int c;
    char pad4c[0x22c - 0x4c];
    Sprite_4ddc50 s22c;
    char pad230[0x2cc - 0x230];
    Sprite_4ddc50 s2cc;
    char pad2d0[0x36c - 0x2d0];
    Sprite_4ddc50 s36c;
    char pad370[0x40c - 0x370];
    Sprite_4ddc50 s40c;
    char pad410[0x11a0 - 0x410];
    int f11a0;

    void FUN_4dd8d0();
    void FUN_4dd990(int);
    void FUN_4ddb30();
    void FUN_4ddc50(int key);
};

void Pad_4ddc50::FUN_4ddc50(int key)
{
    switch (page)
    {
    case 0:
        if (key == 0)
        {
            anim = 2;
            FUN_4ddb30();
            return;
        }
        if (key == 4)
        {
            page = 2;
            FUN_4dd990(6);
        }
        return;
    case 1:
        switch (key)
        {
        case 0:
            anim = 3;
            s2cc.FUN_465860(0x440072, a + 1, a + 1, 4, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
            s2cc.FUN_465970();
            return;
        case 2:
            page = 0;
            FUN_4dd990(4);
            return;
        case 4:
            page = 2;
            FUN_4dd990(6);
            return;
        }
        return;
    case 2:
        switch (key)
        {
        case 0:
            anim = 4;
            s36c.FUN_465860(0x440074, b + 1, b + 1, 4, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
            s36c.FUN_465970();
            return;
        case 2:
            page = 0;
            FUN_4dd990(4);
            return;
        case 4:
        case 5:
            page = 3;
            FUN_4dd990(7);
            return;
        }
        return;
    case 3:
        switch (key)
        {
        case 0:
            anim = 5;
            s40c.FUN_465860(0x440071, c + 1, c + 1, 4, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
            s40c.FUN_465970();
            return;
        case 2:
        case 3:
            page = 2;
            FUN_4dd990(6);
            return;
        case 4:
            FUN_4dd990(8);
            page = 4;
            return;
        }
        return;
    case 4:
        switch (key)
        {
        case 0:
            if (g_84b214)
            {
                g_84b214 = 0;
                f11a0 = 2;
            }
            else
            {
                next = 1;
                f11a0 = 1;
            }
            FUN_4dd8d0();
            return;
        case 2:
            page = 3;
            FUN_4dd990(7);
            s22c.FUN_465250();
            s22c.FUN_465860(0x440076, 1, 1, 4, 0, -84.0f, 110.0f, 1.0f, 1.0f, 1.0f, 0);
            s22c.FUN_465970();
            return;
        }
        return;
    }
}
KEEP_METHOD(void, Pad_4ddc50, FUN_4ddc50, (int))

// ---------------------------------------------------------------- 4c8360

struct Game_4c8360
{
    void FUN_442f20(int, int);
    void FUN_440ea0(int, int, int, int, int, int, int, int);
};

Game_4c8360 *FUN_4035f0();

struct Anim_4c8360
{
    void FUN_4659f0();
    int FUN_4652e0();
};

struct Net_4c8360
{
    virtual void v0();
    virtual void v1(int);

    char pad4;
    char host;
    char pad6;
    char ready;
    char pad8[0xc];
    int players;
};

extern Net_4c8360 *g_7d68ac_l4c8360;
Net_4c8360 **g_7d68ac_l4c8360_addr_m7_p = &g_7d68ac_l4c8360;
extern Net_4c8360 g_98a650;
extern int g_659940;
extern int g_7d68d8;
extern const char g_65a7b8[];
void FUN_4ee930();
void FUN_48ee80(void *, const char *);
void FUN_454220(int);

struct Lobby_4c8360
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int poll(int);
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();

    int next;
    char pad8[0x30];
    Anim_4c8360 anim;
    char pad39[0x56c - 0x39];
    int sel;
    char f570;
    char pad571[3];
    int f574;
    char pad578[0x58f - 0x578];
    char f58f;
    char pad590[0x9ec - 0x590];
    Anim_4c8360 anim2;
    char pad9ed[0xa8c - 0x9ed];
    char hasResult;
    char pada8d[3];
    int result;
    char pada94[0x1a84 - 0xa94];
    char title[4];

    void FUN_4ede00();
    void FUN_4ede10();
    int FUN_4c8360();
};

int Lobby_4c8360::FUN_4c8360()
{
    FUN_4035f0()->FUN_442f20(1, 0);
    FUN_4035f0()->FUN_440ea0(4, 0x295, 0x8000, 0x297, -1, -1, 8, 0x296);
    anim.FUN_4659f0();
    anim2.FUN_4659f0();
    if (!anim.FUN_4652e0())
        return 0;
    if (hasResult)
    {
        int v = result;
        hasResult = 0;
        return v;
    }
    if (g_7d68ac_l4c8360)
    {
        if (g_7d68ac_l4c8360->host)
        {
            v9();
            FUN_4ee930();
        }
        if (g_7d68ac_l4c8360 && sel >= g_7d68ac_l4c8360->players)
        {
            sel = g_7d68ac_l4c8360->players - 1;
            g_659940 = g_7d68ac_l4c8360->players - 1;
        }
    }
    FUN_48ee80(title, g_65a7b8);
    switch (poll(1))
    {
    case 0:
        if (f570)
        {
            switch (f574)
            {
            case 1:
                next = 0x11;
                return 4;
            case 0:
                next = 0x19;
                result = 4;
                break;
            }
            if (result == 4)
                return 4;
            if (g_7d68ac_l4c8360->players > 1)
                v10();
            return 0;
        }
        g_659940 = sel;
        next = 0x22;
        result = 4;
        hasResult = 1;
        return 0;
    case 1:
    {
        g_7d68d8 = 0x12;
        Net_4c8360 *n = g_7d68ac_l4c8360;
        if (n)
        {
            if (n != &g_98a650 || !n->ready)
            {
                FUN_454220(1);
                n = g_7d68ac_l4c8360;
            }
            n->v1(0);
            return 0;
        }
        FUN_454220(1);
        return 0;
    }
    case 2:
        if (f570)
        {
            f570 = 0;
            f58f = 1;
            FUN_4249f0(1);
            return 0;
        }
        v7();
        return 0;
    case 4:
        if (f570)
            return 0;
        if (!g_7d68ac_l4c8360)
            return 0;
        if (sel == g_7d68ac_l4c8360->players - 1)
        {
            f570 = 1;
            f58f = 0;
            FUN_4249f0(1);
            return 0;
        }
        v6();
        return 0;
    case 3:
        if (f570)
            FUN_4ede10();
        return 0;
    case 5:
        if (f570)
            FUN_4ede00();
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Lobby_4c8360, FUN_4c8360, ())
