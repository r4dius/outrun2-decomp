// Lobby course list screen update (FUN_4db740).
#include "matching.h"
#include <stdio.h>
#include <string.h>

struct Sprite_m3lc
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_4659f0();
    char pad0[8];
    int id;
    char padc[0xa0 - 0xc];
};

struct List_m3lc
{
    void FUN_51c440(int, int);
    void FUN_51c600();
    void FUN_51ec80();
    bool FUN_51f460(unsigned char, unsigned char, int, int, int);
};

struct Wheel_m3lc
{
    void FUN_51be30();
};

struct Row_m3lc
{
    int on;
    char pad4[0x144c - 4];
};

struct Game_m3lc
{
    void FUN_440ea0(int, int, int, int, int, int, int, int);
    void FUN_442f20(int, int);
};

struct Names_m3lc
{
    int FUN_48fb40(int, int, int);
};

struct Net_m3lc
{
    bool FUN_494040();
    bool FUN_4940b0();
};

struct Scr_m3lc
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);
    char pad4[0x34 - 4];
    char cursor;
    char pad35[0x38 - 0x35];
    int top;
    char pad3c;
    char done;
    char pad3e[0x40 - 0x3e];
    int result;
    List_m3lc list;
    char pad45[0x1311c - 0x45];
    Row_m3lc rows[14];
    char pad[0x26160 - 0x1311c - 14 * 0x144c];
    char focus;
    char kind;
    char pad26162[0x26ee8 - 0x26162];
    Wheel_m3lc wheel;
    char pad26ee9[0x270a0 - 0x26ee9];
    Sprite_m3lc hint;
    char b27140;
    char pad27141[3];
    char text[0x275d0 - 0x27144];
    float tick;
    int dots;

    void FUN_4db1e0(int, int);
    void FUN_4db270();
    void FUN_4db320();
    void FUN_4db610();
    int FUN_4db740();
};

extern char g_7d68bc;
extern char g_694099;
extern int g_672e00;
extern int g_672ddc;
extern Names_m3lc g_659930;
extern Net_m3lc g_65f0c0;
extern char g_6255d5[];
extern char g_624ce8[];
extern const float g_6282d4;

Game_m3lc *FUN_4035f0();
float FUN_4af500();
char *FUN_465eb0(int);
void FUN_48ee80(char *dst, const char *fmt, ...);
void FUN_4249f0(int);

// NONMATCHING: 0.62: the EXE keeps zero in ebp and 1 in ebx (ours zero in ebx), which shifts the pushes
int Scr_m3lc::FUN_4db740()
{
    if (done)
        return result;
    FUN_4035f0()->FUN_442f20(0, 0);
    if (!g_7d68bc)
    {
        result = 2;
        done = 1;
        return 0;
    }
    if (!cursor)
    {
        if (hint.id == -1)
        {
            hint.FUN_465860(0x4400cc, 1, 1, 4, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
            hint.FUN_465970();
            {
                Game_m3lc *g = FUN_4035f0();
                g->FUN_440ea0(-1, -1, 0x10, g_659930.FUN_48fb40(kind, 1, 1), -1, -1, 8, 0x296);
            }
        }
    }
    else
    {
        if (hint.id != -1)
            hint.FUN_465250();
        {
            Game_m3lc *g = FUN_4035f0();
            g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(kind, 1, 1), -1, -1, 8, 0x296);
        }
    }
    hint.FUN_4659f0();
    wheel.FUN_51be30();
    if (b27140)
    {
        if (g_65f0c0.FUN_494040())
        {
            b27140 = 0;
            FUN_4db270();
            if (g_65f0c0.FUN_4940b0())
                FUN_48ee80(text, FUN_465eb0(0x42b));
            else
                FUN_48ee80(text, g_6255d5);
        }
        else
        {
            float now = FUN_4af500();
            char buf[32];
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
                const char *msg = FUN_465eb0(0x42a);
                FUN_48ee80(text, g_624ce8, msg, buf);
                tick = now;
            }
        }
    }
    FUN_4db610();
    bool any;
    switch (v5(1))
    {
    case 6:
    case 8:
        if (list.FUN_51f460(top, g_7d68bc, 1, 1, 0))
            FUN_4db320();
        if (cursor == 1 || cursor == 7)
            {
                Game_m3lc *g = FUN_4035f0();
                g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(kind, 1, 1), -1, -1, 8, 0x296);
            }
        else
            {
                Game_m3lc *g = FUN_4035f0();
                g->FUN_440ea0(-1, -1, 0x10, g_659930.FUN_48fb40(kind, 1, 1), -1, -1, 8, 0x296);
            }
        list.FUN_51ec80();
        return 0;
    case 0:
        if (!cursor)
            break;
        if (cursor == 1)
        {
            if (g_7d68bc)
            {
                if (kind == 0 || kind == 6)
                {
                    if (top + 5 < g_672e00 && (kind != 6 || g_672ddc))
                    {
                        list.FUN_51c600();
                        list.FUN_51c440(1, 0);
                        if (kind == 6)
                        {
                            kind = 0;
                            {
                                Game_m3lc *g = FUN_4035f0();
                                g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(kind, 1, 0), -1, -1, 8, 0x296);
                            }
                        }
                        FUN_4db1e0(top + 5, 5);
                        top += 5;
                    }
                }
                else if ((kind == 4 || kind == 5) && g_672ddc >= 5)
                {
                    list.FUN_51c600();
                    list.FUN_51c440(1, 0);
                    FUN_4db1e0(top + 5, 5);
                    top += 5;
                }
            }
            focus = 1;
        }
        if (cursor == 7 && top > 0)
        {
            if (g_7d68bc)
            {
                if (kind == 0 || kind == 6)
                {
                    list.FUN_51c600();
                    list.FUN_51c440(1, 0);
                    if (kind == 6)
                    {
                        kind = 0;
                        {
                            Game_m3lc *g = FUN_4035f0();
                            g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(kind, 1, 0), -1, -1, 8, 0x296);
                        }
                    }
                    top -= 5;
                    if (top < 0)
                        top = 0;
                    FUN_4db1e0(top, 5);
                    focus = 2;
                    list.FUN_51ec80();
                    return 0;
                }
                if (kind == 4 || kind == 5)
                {
                    list.FUN_51c600();
                    list.FUN_51c440(1, 0);
                    top -= 5;
                    if (top < 0)
                        top = 0;
                    FUN_4db1e0(top, 5);
                }
            }
            focus = 2;
            list.FUN_51ec80();
            return 0;
        }
        break;
    case 1:
        result = 2;
        done = 1;
        list.FUN_51ec80();
        return 0;
    case 2:
        any = g_7d68bc && (kind == 0 || kind == 4 || kind == 6 || kind == 5);
        switch (cursor)
        {
        case 0:
            FUN_4249f0(1);
            cursor++;
            focus = 1;
            break;
        case 1:
            FUN_4249f0(1);
            cursor = 7;
            focus = 2;
            list.FUN_51ec80();
            return 0;
        case 2:
        case 3:
        case 4:
        case 5:
            focus = 0;
            if (g_694099 > 0)
            {
                if (any)
                {
                    rows[g_694099].on = 0;
                    g_694099--;
                    rows[g_694099].on = 1;
                }
                else
                {
                    rows[top + g_694099].on = 0;
                    g_694099--;
                    rows[top + g_694099].on = 1;
                }
            }
            if (any)
                rows[g_694099].on = 1;
            else
                rows[top + g_694099].on = 1;
            cursor++;
            list.FUN_51ec80();
            return 0;
        case 6:
            if (any)
                rows[g_694099].on = 0;
            else
                rows[top + g_694099].on = 0;
            cursor++;
            focus = 2;
            list.FUN_51ec80();
            return 0;
        }
        break;
    case 4:
        any = g_7d68bc && (kind == 0 || kind == 4 || kind == 6 || kind == 5);
        switch (cursor)
        {
        case 1:
            cursor--;
            FUN_4249f0(1);
            focus = 0;
            list.FUN_51ec80();
            return 0;
        case 2:
            cursor--;
            focus = 1;
            if (any)
                rows[g_694099].on = 0;
            else
                rows[top + g_694099].on = 0;
            list.FUN_51ec80();
            return 0;
        case 3:
        case 4:
        case 5:
        case 6:
            focus = 0;
            if (any && cursor <= 7 - g_672ddc)
            {
                focus = 1;
                cursor = 1;
                rows[g_694099].on = 0;
                list.FUN_51ec80();
                return 0;
            }
            if (g_694099 < 4)
            {
                if (any)
                {
                    rows[g_694099].on = 0;
                    g_694099++;
                    rows[g_694099].on = 1;
                }
                else
                {
                    rows[top + g_694099].on = 0;
                    g_694099++;
                    rows[top + g_694099].on = 1;
                }
            }
            rows[top + g_694099].on = 1;
            cursor--;
            list.FUN_51ec80();
            return 0;
        case 7:
            FUN_4249f0(1);
            cursor = 1;
            focus = 1;
            break;
        }
        break;
    }
    list.FUN_51ec80();
    return 0;
}
KEEP_METHOD(int, Scr_m3lc, FUN_4db740, ())
