// Lobby record list screen update, third variant (FUN_4da3f0).
#include "matching.h"
#include <stdio.h>
#include <string.h>

struct Spr_m3l3
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_4659f0();
    char pad0[8];
    int id;
    char padc[0xa0 - 0xc];
};

struct Sub_m3l3
{
    void FUN_51c440(int, int);
    void FUN_51c600();
    void FUN_51ca90(int, int);
    void FUN_51cb70(int, int);
    void FUN_51ec80();
    void FUN_51f280(unsigned char, unsigned char, int);
    bool FUN_51f460(unsigned char, unsigned char, int, int, int);
};

struct Wheel_m3l3
{
    void FUN_51bb10();
    void FUN_51bba0();
    void FUN_51be30();
};

struct Row_m3l3
{
    int picked;
    char pad4[0x144c - 4];
};

struct Opt_m3l3
{
    char pad0[0x208];
    unsigned int flags;
};

struct Game_m3l3
{
    int FUN_440eb0(int);
    int FUN_440ec0(int);
    void FUN_440ea0(int, int, int, int, int, int, int, int);
    void FUN_442f20(int, int);
    Opt_m3l3 *FUN_535ef0();
};

struct Names_m3l3
{
    int FUN_48fb40(int, int, int);
};

struct Net_m3l3
{
    bool FUN_494040();
    bool FUN_4940b0();
};

struct Lob_m3l3
{
    virtual void w0();
    virtual void w1();
    virtual void w2();
    virtual void w3();
    virtual void w4();
    virtual int w5(int);
    char pad4[0x34 - 4];
    char mode;
    char pad35[0x38 - 0x35];
    Wheel_m3l3 wheel;
    char pad39[0xec - 0x39];
    int page;
    char padf0[0x1f0 - 0xf0];
    Spr_m3l3 hint;
    Spr_m3l3 badge;
    char pad330;
    char shown;
    char done;
    char pad333;
    char online;
    char pad335[3];
    int ret;
    Sub_m3l3 sub;
    char pad33d[0x13414 - 0x33d];
    Row_m3l3 rows[14];
    char pad[0x26458 - 0x13414 - 14 * 0x144c];
    char state;
    char host;
    char pad2645a[0x26988 - 0x2645a];
    int kind;
    char pad2698c[0x271e0 - 0x2698c];
    int top;
    char b271e4;
    char pad271e5[3];
    char text[0x27b00 - 0x271e8];
    float tick;
    int dots;

    void FUN_4d9230(int, int, int);
    void FUN_4d9360();
    void FUN_4d94a0();
    void FUN_4d9910(char, char, int, int, int);
    void FUN_4d9b90();
    void FUN_4d9fc0(int);
    void FUN_4da0b0();
    void FUN_4da180();
    int FUN_4da3f0();
};

extern char g_7d68bc;
extern char g_84b0f6;
extern char g_84b20d;
extern char g_84b20e;
extern char g_85b317;
extern int g_85b31c;
extern int g_85b320;
extern int g_6939f4;
extern int g_672e00;
extern int g_672ddc;
extern Names_m3l3 g_659930;
extern Net_m3l3 g_65f0c0;
extern char g_6255d5[];
extern char g_624ce8[];
extern const float g_6282d4;

Game_m3l3 *FUN_4035f0();
float FUN_4af500();
char *FUN_465eb0(int);
void FUN_48ee80(char *dst, const char *fmt, ...);
void FUN_4249f0(int);

static __forceinline bool Net_m3l3f()
{
    return (FUN_4035f0()->FUN_535ef0()->flags & 0xe0) == 0x80 && g_84b0f6;
}

// NONMATCHING: 0.68: register allocation (the EXE keeps zero in ebx, ours six) moves the host paging blocks; the frame differs
int Lob_m3l3::FUN_4da3f0()
{
    int a[4], b[4];
    int i;
    if (g_7d68bc && !shown)
    {
        for (i = 0; i < 4; i++)
        {
            a[i] = FUN_4035f0()->FUN_440ec0(i);
            b[i] = FUN_4035f0()->FUN_440eb0(i);
        }
        host = 0;
        Game_m3l3 *g = FUN_4035f0();
        g->FUN_440ea0(a[0], b[0], 0x10, g_659930.FUN_48fb40(host, 0, 0), a[2], b[2], a[3], b[3]);
        sub.FUN_51c600();
        FUN_4d9fc0(1);
        mode = 0;
        state = 0;
        g_6939f4 = 5;
        shown = 1;
    }
    if (shown && !g_7d68bc)
    {
        for (i = 0; i < 4; i++)
        {
            a[i] = FUN_4035f0()->FUN_440ec0(i);
            b[i] = FUN_4035f0()->FUN_440eb0(i);
        }
        if (Net_m3l3f())
            host = 7;
        else
            host = 0;
        if (Net_m3l3f())
        {
            Game_m3l3 *g = FUN_4035f0();
            g->FUN_440ea0(a[0], b[0], 0x10, g_659930.FUN_48fb40(host, 1, 0), a[2], b[2], a[3], b[3]);
        }
        else
            {
                Game_m3l3 *g = FUN_4035f0();
                g->FUN_440ea0(a[0], b[0], -1, -1, a[2], b[2], a[3], b[3]);
            }
        FUN_4d9fc0(1);
        shown = 0;
        mode = 0;
        state = 0;
        g_6939f4 = 5;
    }
    FUN_4d9b90();
    if (!mode)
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
    int limit = g_84b20d ? 0x29 : 0xb;
    if (Net_m3l3f())
    {
        if (online)
        {
            if (badge.id == -1)
            {
                badge.FUN_465860(0x4400d9, 1, 1, 4, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
                badge.FUN_465970();
            }
        }
        else if (badge.id == -1)
        {
            badge.FUN_465860(0x4400d9, 0, 0, 4, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
            badge.FUN_465970();
        }
        badge.FUN_4659f0();
    }
    if (done)
        return ret;
    wheel.FUN_51be30();
    if (b271e4)
    {
        if (g_65f0c0.FUN_494040())
        {
            b271e4 = 0;
            FUN_4d9360();
            if (g_65f0c0.FUN_4940b0())
                FUN_48ee80(text, FUN_465eb0(0x42b));
            else
                FUN_48ee80(text, g_6255d5);
        }
        else
        {
            float now = FUN_4af500();
            char buf[16];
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
    FUN_4da180();
    int sel = g_6939f4;
    int k = kind;
    int t = top;
    char moved = 0;
    switch (w5(1))
    {
    case 6:
    case 8:
        if (g_84b0f6)
        {
            if (g_84b0f6 == 1 && (FUN_4035f0()->FUN_535ef0()->flags & 0xe0) == 0x80)
            {
                if (host >= 7 && host <= 10)
                {
                    if (!g_85b31c)
                    {
                        if (!g_85b320)
                            g_85b31c = 1;
                        else
                            g_85b320 = 0;
                    }
                    else if (!g_85b320)
                        g_85b320 = 1;
                    else
                        g_85b31c = 0;
                }
                moved = 1;
                sub.FUN_51f460((unsigned char)top, 0, 1, 0, 1);
                FUN_4d9fc0(1);
                FUN_4d9910(1, 0, t, sel, k);
            }
            else if (sub.FUN_51f460((unsigned char)top, g_7d68bc, 1, 0, 0))
            {
                moved = 1;
                FUN_4da0b0();
            }
            FUN_4d9910(0, 0, t, sel, k);
            if (g_7d68bc)
                {
                    Game_m3l3 *g = FUN_4035f0();
                    g->FUN_440ea0(-1, -1, 0x10, g_659930.FUN_48fb40(host, moved, 0), -1, -1, 8, 0x296);
                }
            else if (Net_m3l3f())
                {
                    Game_m3l3 *g = FUN_4035f0();
                    g->FUN_440ea0(-1, -1, 0x10, g_659930.FUN_48fb40(host, 1, 0), -1, -1, 8, 0x296);
                }
            else
                FUN_4035f0()->FUN_440ea0(-1, -1, -1, -1, -1, -1, 8, 0x296);
            break;
        }
        if (sub.FUN_51f460((unsigned char)top, g_7d68bc, 1, 0, 0))
            FUN_4da0b0();
        FUN_4d9910(0, 0, t, sel, k);
        if (g_7d68bc)
            {
                Game_m3l3 *g = FUN_4035f0();
                g->FUN_440ea0(-1, -1, 0x10, g_659930.FUN_48fb40(host, 1, 0), -1, -1, 8, 0x296);
            }
        else if (Net_m3l3f())
            {
                Game_m3l3 *g = FUN_4035f0();
                g->FUN_440ea0(-1, -1, 0x10, g_659930.FUN_48fb40(host, 1, 0), -1, -1, 8, 0x296);
            }
        else
            FUN_4035f0()->FUN_440ea0(-1, -1, -1, -1, -1, -1, 8, 0x296);
        break;
    case 11:
        if (((FUN_4035f0()->FUN_535ef0()->flags & 0xe0) == 0x80 || (FUN_4035f0()->FUN_535ef0()->flags & 0xe0) == 0xa0) && !g_84b0f6)
        {
            badge.FUN_465250();
            FUN_4d9fc0(0);
            FUN_4d9910(1, 0, t, sel, k);
        }
        break;
    case 0:
        if (!mode)
            break;
        if (mode == 1)
        {
            if (g_7d68bc)
            {
                if (host == 0 || host == 6)
                {
                    if (top + 5 < g_672e00 && (host != 6 || g_672ddc))
                    {
                        sub.FUN_51c600();
                        sub.FUN_51c440(1, 0);
                        if (host == 6)
                        {
                            host = 0;
                            {
                                Game_m3l3 *g = FUN_4035f0();
                                g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(host, 1, 0), 0x4000, 0x29a, 8, 0x296);
                            }
                        }
                        FUN_4d9230(FUN_4035f0()->FUN_535ef0()->flags & 3, top + 5, 5);
                        top += 5;
                    }
                }
                else if ((host == 4 || host == 5) && g_672ddc >= 5)
                {
                    sub.FUN_51c600();
                    sub.FUN_51c440(1, 0);
                    FUN_4d9230(FUN_4035f0()->FUN_535ef0()->flags & 3, top + 5, 5);
                    top += 5;
                }
            }
            else if (top < 5)
            {
                sub.FUN_51cb70(top + 5, 5);
                top += 5;
            }
            state = 1;
        }
        if (mode == 7)
        {
            if (g_7d68bc && (host == 0 || host == 6 || host == 4 || host == 5))
            {
                sub.FUN_51c600();
                sub.FUN_51c440(1, 0);
                if (host == 6)
                {
                    host = 0;
                    {
                        Game_m3l3 *g = FUN_4035f0();
                        g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(host, 1, 0), 0x4000, 0x29a, 8, 0x296);
                    }
                }
                top -= 5;
                if (top < 0)
                    top = 0;
                FUN_4d9230(FUN_4035f0()->FUN_535ef0()->flags & 3, top, 5);
                state = 2;
                break;
            }
            if (top >= 5)
            {
                sub.FUN_51ca90(top - 5, 5);
                top -= 5;
            }
            state = 2;
        }
        break;
    case 1:
        g_84b20e = 0;
        ret = 2;
        g_85b317 = 0;
        rows[top + g_6939f4].picked = 0;
        done = 1;
        break;
    case 3:
        if (!page)
            break;
        top = 0;
        sub.FUN_51c600();
        sub.FUN_51c440(1, 0);
        wheel.FUN_51bba0();
        goto refill;
    case 5:
        if (page == limit)
            break;
        top = 0;
        sub.FUN_51c600();
        sub.FUN_51c440(1, 0);
        wheel.FUN_51bb10();
    refill:
        if (g_7d68bc && (host == 0 || host == 4 || host == 6 || host == 5))
            FUN_4d9230(FUN_4035f0()->FUN_535ef0()->flags & 3, 0, 5);
        else
        {
            top = 0;
            sub.FUN_51c600();
            sub.FUN_51c440(1, 1);
            FUN_4d94a0();
            sub.FUN_51f280(host, top, 0);
        }
        FUN_4d9910(0, 1, t, sel, k);
        break;
    case 2:
        switch (mode)
        {
        case 0:
            mode++;
            state = 1;
            for (i = 0; i < 4; i++)
            {
                a[i] = FUN_4035f0()->FUN_440ec0(i);
                b[i] = FUN_4035f0()->FUN_440eb0(i);
            }
            FUN_4035f0()->FUN_440ea0(4, 0x295, a[0], b[0], a[2], b[2], a[3], b[3]);
            break;
        case 1:
            mode = 7;
            state = 2;
            break;
        case 2:
        case 3:
        case 4:
        case 5:
            state = 0;
            if (g_6939f4 > 0)
            {
                rows[top + g_6939f4].picked = 0;
                g_6939f4--;
                rows[top + g_6939f4].picked = 1;
            }
            rows[top + g_6939f4].picked = 1;
            mode++;
            break;
        case 6:
            rows[top + g_6939f4].picked = 0;
            mode++;
            state = 2;
            break;
        default:
            sub.FUN_51ec80();
            return 0;
        }
        FUN_4249f0(1);
        break;
    case 4:
        switch (mode)
        {
        case 1:
            mode--;
            state = 0;
            for (i = 0; i < 4; i++)
            {
                a[i] = FUN_4035f0()->FUN_440ec0(i);
                b[i] = FUN_4035f0()->FUN_440eb0(i);
            }
            FUN_4035f0()->FUN_440ea0(-1, -1, a[0], b[0], a[2], b[2], a[3], b[3]);
            break;
        case 2:
            mode--;
            state = 1;
            rows[top + g_6939f4].picked = 0;
            break;
        case 3:
        case 4:
        case 5:
        case 6:
            state = 0;
            if (g_6939f4 < 4)
            {
                rows[top + g_6939f4].picked = 0;
                g_6939f4++;
                rows[top + g_6939f4].picked = 1;
            }
            rows[top + g_6939f4].picked = 1;
            mode--;
            break;
        case 7:
            mode = 1;
            state = 1;
            break;
        default:
            sub.FUN_51ec80();
            return 0;
        }
        FUN_4249f0(1);
        break;
    }
    sub.FUN_51ec80();
    return 0;
}
KEEP_METHOD(int, Lob_m3l3, FUN_4da3f0, ())
