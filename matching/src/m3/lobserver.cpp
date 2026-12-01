// Lobby record list screen update (FUN_4cef30).
#include "matching.h"
#include <stdio.h>
#include <string.h>

struct Sprite_m3lv
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_4659f0();
    char pad0[8];
    int id;
    char padc[0xa0 - 0xc];
};

struct List_m3lv
{
    int top;
    void FUN_51c440(int, int);
    void FUN_51c600();
    void FUN_51ca90(int, int);
    void FUN_51cb70(int, int);
    void FUN_51e140(int, int, int, int, int, int, int, short, int, char, char, int);
    void FUN_51ec80();
    void FUN_51f280(unsigned char, unsigned char, int);
    bool FUN_51f460(unsigned char, unsigned char, int, int, int);
};

struct Wheel_m3lv
{
    void FUN_51bb10();
    void FUN_51bba0();
    void FUN_51be30();
};

struct Row_m3lv
{
    int on;
    char pad4[0x144c - 4];
};

struct Opt_m3lv
{
    char pad0[0x208];
    unsigned int flags;
};

struct Game_m3lv
{
    int FUN_440eb0(int);
    int FUN_440ec0(int);
    void FUN_440ea0(int, int, int, int, int, int, int, int);
    void FUN_442f20(int, int);
    Opt_m3lv *FUN_535ef0();
};

struct Names_m3lv
{
    int FUN_48fb40(int, int, int);
};

struct Net_m3lv
{
    bool FUN_494030(int);
    bool FUN_494040();
    bool FUN_4940b0();
};

struct Peer_m3lv
{
    char pad0[0x28];
    int kind;
    char pad2c[0x40 - 0x2c];
};

struct Mode_m3lv
{
    int f0;
    int id;
};

struct Scr_m3lv
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);
    int result;
    char pad8[0x34 - 8];
    char cursor;
    char pad35[0x38 - 0x35];
    Wheel_m3lv wheel;
    char pad39[0xec - 0x39];
    int mode;
    char padf0[0x1f0 - 0xf0];
    Sprite_m3lv hint;
    char pad290[0x292 - 0x290];
    char done;
    char shown;
    int ret;
    List_m3lv list;
    char pad29c[0x13370 - 0x29c];
    Row_m3lv rows[14];
    char pad[0x263b4 - 0x13370 - 14 * 0x144c];
    char focus;
    char kind;
    char pad263b6[0x268e4 - 0x263b6];
    int f268e4;
    char pad268e8[0x2713c - 0x268e8];
    int top;
    char b27140;
    char pad27141[3];
    char text[0x27a5c - 0x27144];
    float tick;
    int dots;
    char pad27a64;
    char pages;

    void FUN_4ce230();
    void FUN_4ce340();
    void FUN_4ce480();
    void FUN_4ce5a0(int, int, int, int);
    void FUN_4ce7a0();
    void FUN_4ce8e0(int);
    void FUN_4cea20();
    void FUN_4ceb60();
    int FUN_4cef30();
};

extern char g_7d68bc;
extern int g_690e7c;
extern int g_672ddc;
extern char g_672df7;
extern int g_672dfc;
extern int g_672df0;
extern int g_7d68d8;
extern char g_85b317;
extern char g_85b318;
extern Mode_m3lv g_690e80[];
extern Names_m3lv g_659930;
extern Net_m3lv g_65f0c0;

extern char g_6255d5[];
extern char g_624ce8[];
extern const float g_6282d4;

Game_m3lv *FUN_4035f0();
float FUN_4af500();
char *FUN_465eb0(int);
void FUN_48ee80(char *dst, const char *fmt, ...);
void FUN_4249f0(int);

// NONMATCHING: 0.85: the EXE keeps the menu selection (g_690e7c) in edi and its frame is 0x10 larger; ours puts the constant 1 in edi
int Scr_m3lv::FUN_4cef30()
{
    int a[4], b[4];
    char buf[16];
    int i;
    if (g_7d68bc && !shown)
    {
        for (i = 0; i < 4; i++)
        {
            a[i] = FUN_4035f0()->FUN_440ec0(i);
            b[i] = FUN_4035f0()->FUN_440eb0(i);
        }
        Game_m3lv *g = FUN_4035f0();
        g->FUN_440ea0(a[0], b[0], 0x10, g_659930.FUN_48fb40(kind, 0, 0), a[2], b[2], a[3], b[3]);
        list.FUN_51c600();
        FUN_4ce8e0(1);
        shown = 1;
        cursor = 0;
        focus = 0;
        g_690e7c = 5;
    }
    if (shown && !g_7d68bc)
    {
        for (i = 0; i < 4; i++)
        {
            a[i] = FUN_4035f0()->FUN_440ec0(i);
            b[i] = FUN_4035f0()->FUN_440eb0(i);
        }
        {
            Game_m3lv *g = FUN_4035f0();
            g->FUN_440ea0(a[0], b[0], -1, -1, a[2], b[2], a[3], b[3]);
        }
        list.FUN_51c600();
        FUN_4ce8e0(1);
        shown = 0;
        cursor = 0;
        focus = 0;
        g_690e7c = 5;
    }
    FUN_4ce7a0();
    if (g_672df7)
    {
        g_672df7 = 0;
        g_7d68d8 = 0x1d;
        if (g_65f0c0.FUN_494030(g_672dfc))
        {
            g_672df0 = ((Peer_m3lv *)&g_65f0c0)[g_672dfc].kind;
            return 0;
        }
        list.FUN_51ec80();
        return 0;
    }
    if (!cursor)
    {
        if (hint.id == -1)
        {
            hint.FUN_465860(0x4400cc, 1, 1, 4, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
            hint.FUN_465970();
        }
    }
    else if (hint.id != -1)
        hint.FUN_465250();
    hint.FUN_4659f0();
    FUN_4035f0()->FUN_442f20(0, 0);
    if (done)
        return ret;
    wheel.FUN_51be30();
    if (b27140)
    {
        if (g_65f0c0.FUN_494040())
        {
            b27140 = 0;
            FUN_4ce340();
            if (g_65f0c0.FUN_4940b0())
                FUN_48ee80(text, FUN_465eb0(0x42b));
            else
                FUN_48ee80(text, g_6255d5);
        }
        else
        {
            float now = FUN_4af500();
            sprintf(buf, g_6255d5);
            if (now - tick > g_6282d4)
            {
                FUN_48ee80(text, g_6255d5);
                if (dots >= 3)
                    dots = 0;
                else
                    dots++;
                int n = 0;
                if (dots > 0)
                {
                    n = dots;
                    memset(buf, '.', n);
                }
                buf[n] = 0;
                FUN_48ee80(text, g_624ce8, FUN_465eb0(0x42a), buf);
                tick = now;
            }
        }
    }
    FUN_4ceb60();
    int t = top;
    int sel = g_690e7c;
    int x = f268e4;
    char any;
    switch (v5(1))
    {
    case 6:
    case 8:
        if (list.FUN_51f460(top, g_7d68bc, 0, 0, 0))
            FUN_4cea20();
        FUN_4ce5a0(0, t, sel, x);
        {
            Game_m3lv *g = FUN_4035f0();
            if (g_7d68bc)
                g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(kind, 0, 0), -1, -1, 8, 0x296);
            else
                g->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
        }
        break;
    case 0:
        any = g_7d68bc && !kind;
        if (!cursor)
        {
            ret = 1;
            result = g_690e80[mode].id;
            switch (mode)
            {
            case 0:
                FUN_4035f0()->FUN_535ef0()->flags |= 0x800;
                break;
            case 1:
                FUN_4035f0()->FUN_535ef0()->flags &= ~0x800;
                break;
            }
            g_85b318 = 0;
            done = 1;
            break;
        }
        if (cursor == 1)
        {
            if (mode == 1)
            {
                if (any)
                {
                    if (list.top - top > 5)
                    {
                        list.FUN_51cb70(top + 5, 5);
                        top += 5;
                    }
                }
                else if (top < 0xa)
                {
                    list.FUN_51cb70(top + 5, 5);
                    top += 5;
                }
            }
            focus = 1;
            break;
        }
        if (cursor == 7)
        {
            if (mode == 1 && top >= 5)
            {
                list.FUN_51ca90(top - 5, 5);
                top -= 5;
            }
            focus = 2;
        }
        break;
    case 1:
        ret = 2;
        FUN_4035f0()->FUN_535ef0()->flags |= 0x800;
        g_85b317 = 0;
        rows[top + g_690e7c].on = 0;
        done = 1;
        break;
    case 3:
        if (!mode)
            break;
        top = 0;
        list.FUN_51c600();
        if ((FUN_4035f0()->FUN_535ef0()->flags & 0xe0) == 0xa0)
        {
            pages = 5;
            list.FUN_51c440(5, 0);
        }
        else
        {
            list.FUN_51c440(6, 0);
            pages = 6;
        }
        g_690e7c = pages - 1;
        wheel.FUN_51bba0();
        g_85b317 = 0;
        if (g_7d68bc && !kind)
            FUN_4ce230();
        else
        {
            FUN_4ce480();
            list.FUN_51f280(kind, top, 0);
        }
        FUN_4ce5a0(1, t, sel, x);
        break;
    case 5:
        if (mode == 1)
            break;
        top = 0;
        list.FUN_51c600();
        pages = 5;
        list.FUN_51c440(1, 0);
        wheel.FUN_51bb10();
        g_85b317 = 1;
        if (g_7d68bc && !kind)
            FUN_4ce230();
        else
        {
            for (i = 0; i < 0xf; i++)
                list.FUN_51e140(2, i, 1, 4, 1, 2, 0, 0, 0, 0, 0, -1);
            list.FUN_51f280(kind, top, 0);
        }
        FUN_4ce5a0(1, t, sel, x);
        break;
    case 2:
        if (b27140)
            break;
        any = g_7d68bc && !kind;
        if (!mode)
            break;
        switch (cursor)
        {
        case 0:
            cursor++;
            focus = 1;
            FUN_4249f0(1);
            break;
        case 1:
            FUN_4249f0(1);
            cursor = 7;
            focus = 2;
            break;
        case 2:
        case 3:
        case 4:
        case 5:
            focus = 0;
            if (g_690e7c > 0)
            {
                if (any)
                {
                    rows[g_690e7c].on = 0;
                    g_690e7c--;
                    rows[g_690e7c].on = 1;
                }
                else
                {
                    rows[top + g_690e7c].on = 0;
                    g_690e7c--;
                    rows[top + g_690e7c].on = 1;
                }
            }
            if (any)
                rows[g_690e7c].on = 1;
            else
                rows[top + g_690e7c].on = 1;
            cursor++;
            break;
        case 6:
            rows[top + g_690e7c].on = 0;
            cursor++;
            focus = 2;
            break;
        }
        break;
    case 4:
        any = g_7d68bc && !kind;
        if (!mode)
            break;
        switch (cursor)
        {
        case 1:
            cursor--;
            focus = 0;
            FUN_4249f0(1);
            break;
        case 2:
            cursor--;
            focus = 1;
            rows[top + g_690e7c].on = 0;
            break;
        case 3:
        case 4:
        case 5:
        case 6:
        {
            focus = 0;
            int left = g_672ddc - top;
            if (left > 5)
                left = 5;
            if (any && cursor <= 7 - left)
            {
                focus = 1;
                cursor = 1;
                rows[top + g_690e7c].on = 0;
                break;
            }
            if (g_690e7c < 4)
            {
                rows[top + g_690e7c].on = 0;
                g_690e7c++;
                rows[top + g_690e7c].on = 1;
            }
            rows[top + g_690e7c].on = 1;
            cursor--;
            break;
        }
        case 7:
            cursor = 1;
            FUN_4249f0(1);
            focus = 1;
            break;
        }
        break;
    }
    list.FUN_51ec80();
    return 0;
}
KEEP_METHOD(int, Scr_m3lv, FUN_4cef30, ())
