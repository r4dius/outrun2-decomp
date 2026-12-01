// Lobby record screen update, ghost variant (FUN_4d2820).
#include "matching.h"
#include <stdio.h>
#include <string.h>

struct Spr_m3l5
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_4659f0();
    char pad0[8];
    int id;
    char padc[0xa0 - 0xc];
};

struct Sub_m3l5
{
    void FUN_51c440(int, int);
    void FUN_51c600();
    void FUN_51ca90(int, int);
    void FUN_51cb70(int, int);
    void FUN_51e140(int, int, int, int, int, int, int, short, int, char, char, int);
    void FUN_51ec80();
    void FUN_51f280(unsigned char, unsigned char, int);
    bool FUN_51f460(unsigned char, unsigned char, int, int, int);
};

struct Wheel_m3l5
{
    void FUN_51bb10();
    void FUN_51bba0();
    void FUN_51be30();
};

struct Row_m3l5
{
    char pad0[0x140];
    int picked;
    char pad144[0x144c - 0x144];
};

struct Opt_m3l5
{
    char pad0[0x208];
    unsigned int flags;
    unsigned int f20c;
};

struct Game_m3l5
{
    int FUN_440eb0(int);
    int FUN_440ec0(int);
    void FUN_440ea0(int, int, int, int, int, int, int, int);
    void FUN_442f20(int, int);
    void FUN_4459f0(int);
    Opt_m3l5 *FUN_535ef0();
};

struct Names_m3l5
{
    int FUN_48fb40(int, int, int);
};

struct Net_m3l5
{
    bool FUN_494010(int);
    bool FUN_494030(int);
    bool FUN_494040();
    bool FUN_4940b0();
};

struct Peer_m3l5
{
    char pad0[0x28];
    int kind;
    char pad2c[0x40 - 0x2c];
};

struct Mgr_m3l5
{
    bool FUN_4474e0(int);
};

struct Lob_m3l5
{
    virtual void w0();
    virtual void w1();
    virtual void w2();
    virtual void w3();
    virtual void w4();
    virtual int w5(int);
    int next;
    char pad8[0x34 - 8];
    char mode;
    char pad35[0x38 - 0x35];
    Wheel_m3l5 wheel;
    char pad39[0xec - 0x39];
    int page;
    char padf0[0x150 - 0xf0];
    Spr_m3l5 lock;
    char pad1f0[0x290 - 0x1f0];
    Spr_m3l5 hint;
    Spr_m3l5 cursor;
    Spr_m3l5 ghost;
    Spr_m3l5 badge;
    char pad510;
    char shown;
    char done;
    char pad513;
    char alt;
    char pad515[3];
    int ret;
    Sub_m3l5 sub;
    char pad51d[0x134b4 - 0x51d];
    Row_m3l5 rows[14];
    char pad[0x26638 - 0x134b4 - 14 * 0x144c];
    char state;
    char host;
    char pad2663a[0x26b68 - 0x2663a];
    int kind;
    char pad26b6c[0x273c0 - 0x26b6c];
    int top;
    char b27284;
    char flag;
    char pad273c6[2];
    char text[0x27ce0 - 0x273c8];
    float tick;
    int dots;

    void FUN_4d1aa0(int, int);
    void FUN_4d1b90();
    void FUN_4d1d50(char, char, int, int, int);
    void FUN_4d1f80();
    void FUN_4d2440(int);
    void FUN_4d2590();
    void FUN_4d2680();
    int FUN_4d2820();
};

extern char g_7d68bc;
extern char g_7d68d2;
extern char g_84b0f8;
extern char g_84b0f9;
extern char g_85b324;

extern char g_672df7;
extern int g_672dfc;
extern int g_672df0;
extern int g_672e00;
extern int g_672ddc;
extern int g_7d68d8;
extern int g_691c3c;
struct Pair_m3l5
{
    int next;
    int b;
};
extern Pair_m3l5 g_691c40_m3l5[];
extern Names_m3l5 g_659930;
extern Net_m3l5 g_65f0c0;
extern Mgr_m3l5 g_7c23e0;
extern char g_6255d5[];
extern char g_624ce8[];
extern const float g_6282d4;

Game_m3l5 *FUN_4035f0();
float FUN_4af500();
char *FUN_465eb0(int);
void FUN_48ee80(char *dst, const char *fmt, ...);
void FUN_4249f0(int);
void FUN_492690(int, char *, int, int);

static __forceinline bool Wide_m3l5(char h)
{
    return h == 0 || h == 4 || h == 6 || h == 5;
}

// NONMATCHING: 0.82: the EXE keeps the host 0/6 and 4/5 paging branches separate where ours cross-jumps them; frame is 0x10 smaller
int Lob_m3l5::FUN_4d2820()
{
    int a[4], b[4];
    char buf[16];
    int i;
    Opt_m3l5 *o;
    if (g_7d68bc && !shown && !g_7d68d2)
    {
        for (i = 0; i < 4; i++)
        {
            a[i] = FUN_4035f0()->FUN_440ec0(i);
            b[i] = FUN_4035f0()->FUN_440eb0(i);
        }
        Game_m3l5 *g = FUN_4035f0();
        g->FUN_440ea0(a[0], b[0], 0x10, g_659930.FUN_48fb40(host, 0, 0), a[2], b[2], a[3], b[3]);
        sub.FUN_51c600();
        FUN_4d2440(0);
        shown = 1;
        mode = 0;
        state = 0;
        g_691c3c = 5;
    }
    if (shown && !g_7d68bc)
    {
        for (i = 0; i < 4; i++)
        {
            a[i] = FUN_4035f0()->FUN_440ec0(i);
            b[i] = FUN_4035f0()->FUN_440eb0(i);
        }
        {
            Game_m3l5 *g = FUN_4035f0();
            g->FUN_440ea0(a[0], b[0], -1, -1, a[2], b[2], a[3], b[3]);
        }
        FUN_4d2440(0);
        shown = 0;
        mode = 0;
        state = 0;
        g_691c3c = 5;
    }
    FUN_4d1f80();
    if (g_672df7)
    {
        g_672df7 = 0;
        g_7d68d8 = 0x1d;
        if (!g_65f0c0.FUN_494030(g_672dfc))
            return 0;
        FUN_4035f0()->FUN_535ef0()->f20c &= ~1;
        if (flag)
            FUN_4035f0()->FUN_535ef0()->f20c |= 1;
        g_672df0 = ((Peer_m3l5 *)&g_65f0c0)[g_672dfc].kind;
        return 0;
    }
    if (alt)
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
    char locked = 0;
    if (((FUN_4035f0()->FUN_535ef0()->flags & 0xe0) == 0x80 || (FUN_4035f0()->FUN_535ef0()->flags & 0xe0) == 0xa0) &&
        alt)
    {
        bool ok;
        if (!(FUN_4035f0()->FUN_535ef0()->flags & 3))
            ok = g_7c23e0.FUN_4474e0(flag ? 0xab : page * 2 + 0x8b);
        else
            ok = g_7c23e0.FUN_4474e0(flag ? 0xaa : page * 2 + 0x8a);
        if (!ok)
        {
            lock.FUN_465250();
            lock.FUN_465860(0x440047, 5, 5, 4, 0, -363.0f, -206.0f, 1.0f, 1.0f, 1.0f, 0);
            lock.FUN_465970();
            locked = 1;
            goto lock_done;
        }
    }
    lock.FUN_465250();
lock_done:
    FUN_4035f0()->FUN_442f20(0, 0);
    if (done)
        return ret;
    if (!page)
    {
        if ((FUN_4035f0()->FUN_535ef0()->flags & 3) == 1)
        {
            if (alt)
            {
                if (g_7c23e0.FUN_4474e0(0xaa))
                {
                    if (ghost.id == -1)
                    {
                        ghost.FUN_465250();
                        ghost.FUN_465860(0x4400bf, 0, 0xa, 4, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
                        ghost.FUN_465970();
                    }
                    ghost.FUN_4659f0();
                    goto ghost_done;
                }
            }
            else
            {
                if (g_7c23e0.FUN_4474e0(0xa8))
                {
                    if (ghost.id == -1)
                    {
                        ghost.FUN_465250();
                        ghost.FUN_465860(0x4400bf, 0, 0xa, 4, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
                        ghost.FUN_465970();
                    }
                    ghost.FUN_4659f0();
                    goto ghost_done;
                }
            }
        }
        else
        {
            if (alt)
            {
                if (g_7c23e0.FUN_4474e0(0xab))
                {
                    if (ghost.id == -1)
                    {
                        ghost.FUN_465250();
                        ghost.FUN_465860(0x4400bf, 0, 0xa, 4, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
                        ghost.FUN_465970();
                    }
                    ghost.FUN_4659f0();
                    goto ghost_done;
                }
            }
            else
            {
                if (g_7c23e0.FUN_4474e0(0xa9))
                {
                    if (ghost.id == -1)
                    {
                        ghost.FUN_465250();
                        ghost.FUN_465860(0x4400bf, 0, 0xa, 4, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
                        ghost.FUN_465970();
                    }
                    ghost.FUN_4659f0();
                    goto ghost_done;
                }
            }
        }
    }
    ghost.FUN_465250();
ghost_done:
    wheel.FUN_51be30();
    if (flag)
        badge.FUN_4659f0();
    if (b27284)
    {
        if (g_65f0c0.FUN_494040())
        {
            b27284 = 0;
            FUN_4d1b90();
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
                const char *msg = FUN_465eb0(0x42a);
                FUN_48ee80(text, g_624ce8, msg, buf);
                tick = now;
            }
        }
    }
    FUN_4d2680();
    int t = top;
    int sel = g_691c3c;
    int k = kind;
    int key = w5(0);
    char any;
    switch (key)
    {
    case 6:
    case 8:
        if (sub.FUN_51f460((unsigned char)top, g_7d68bc, 1, 0, 0))
            FUN_4d2590();
        FUN_4d1d50(0, 0, t, sel, k);
        if (g_7d68bc && !g_7d68d2)
            {
                Game_m3l5 *g = FUN_4035f0();
                g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(host, 1, 0), -1, -1, 8, 0x296);
            }
        else
            FUN_4035f0()->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
        break;
    case 11:
        flag = 0;
        cursor.FUN_465250();
        FUN_4d2440(1);
        FUN_4d1d50(1, 0, t, sel, k);
        badge.FUN_465250();
        break;
    case 0:
        if (!mode)
        {
            int v = page;
            ret = 1;
            next = g_691c40_m3l5[page].next;
            if (alt)
                v += 15;
            o = FUN_4035f0()->FUN_535ef0();
            o->flags ^= ((v << 12) ^ o->flags) & 0x3f000;
            FUN_4035f0()->FUN_535ef0()->f20c &= ~1;
            if (flag)
            {
                FUN_4035f0()->FUN_535ef0()->f20c |= 1;
                if (alt)
                    FUN_4035f0()->FUN_535ef0()->flags = FUN_4035f0()->FUN_535ef0()->flags & 0xfffcffff | 0xf000;
                else
                    FUN_4035f0()->FUN_535ef0()->flags &= 0xfffc0fff;
            }
            else if (((FUN_4035f0()->FUN_535ef0()->flags & 0xe0) == 0x80 ||
                      (FUN_4035f0()->FUN_535ef0()->flags & 0xe0) == 0xa0) &&
                     alt)
            {
                if (!g_7c23e0.FUN_4474e0((FUN_4035f0()->FUN_535ef0()->flags & 3) ? page * 2 + 0x8a : page * 2 + 0x8b))
                {
                    FUN_4249f0(3);
                    break;
                }
            }
            FUN_4249f0(0x40);
            done = 1;
            break;
        }
        if (mode == 1)
        {
            if (g_7d68bc)
            {
                if (host == 0 || host == 6)
                {
                    if (top + 5 >= g_672e00)
                        goto state1;
                    if (host == 6 && !g_672ddc)
                        goto state1;
                    sub.FUN_51c600();
                    sub.FUN_51c440(1, 0);
                    if (host == 6)
                    {
                        host = 0;
                        FUN_4035f0()->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(host, 1, 0), -1, -1, 8, 0x296);
                    }
                    FUN_4d1aa0(top + 5, 5);
                    goto add5;
                }
                if (host == 4 || host == 5)
                {
                    if (g_672ddc < 5)
                        goto state1;
                    sub.FUN_51c600();
                    sub.FUN_51c440(1, 0);
                    FUN_4d1aa0(top + 5, 5);
                    goto add5;
                }
            }
            if (top >= 5)
                goto state1;
            sub.FUN_51cb70(top + 5, 5);
        add5:
            top += 5;
            FUN_4249f0(0x40);
        state1:
            state = 1;
            break;
        }
        if (mode == 7)
        {
            if (top > 0)
            {
                if (g_7d68bc)
                {
                    if (host == 0 || host == 6)
                    {
                        sub.FUN_51c600();
                        sub.FUN_51c440(1, 0);
                        if (host == 6)
                        {
                            host = 0;
                            FUN_4035f0()->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(host, 1, 0), -1, -1, 8, 0x296);
                        }
                        top -= 5;
                        FUN_4249f0(0x40);
                        if (top < 0)
                            top = 0;
                        FUN_4d1aa0(top, 5);
                        state = 2;
                        break;
                    }
                    if (host == 4 || host == 5)
                    {
                        sub.FUN_51c600();
                        sub.FUN_51c440(1, 0);
                        top -= 5;
                        FUN_4249f0(0x40);
                        if (top < 0)
                            top = 0;
                        FUN_4d1aa0(top, 5);
                        state = 2;
                        break;
                    }
                }
                sub.FUN_51ca90(top - 5, 5);
                top -= 5;
                FUN_4249f0(0x40);
            }
            state = 2;
            break;
        }
        if (!locked && g_7d68bc && host != 3)
        {
            g_672dfc = 6 - mode;
            if (g_65f0c0.FUN_494010(g_672dfc))
            {
                FUN_492690(2, FUN_465eb0(0x342), -1, 0xf);
                FUN_4249f0(0x40);
                FUN_4035f0()->FUN_4459f0(0);
            }
        }
        break;
    case 1:
        g_84b0f9 = 0;
        flag = 0;
        FUN_4035f0()->FUN_535ef0()->flags &= 0xfffc0fff;
        ret = 2;
        rows[top + g_691c3c].picked = 0;
        done = 1;
        break;
    case 3:
        if (!page)
            break;
        top = 0;
        sub.FUN_51c600();
        sub.FUN_51c440(1, 0);
        wheel.FUN_51bba0();
        if (g_7d68bc && Wide_m3l5(host))
            FUN_4d1aa0(0, 5);
        else
        {
            g_85b324 = alt != 0;
            short c = (char)page;
            for (i = 0; i < 10; i++)
                sub.FUN_51e140(7, i, 0, 0, 0, 0, 0, c, i, 0, 0, -1);
            sub.FUN_51f280(host, top, 0);
        }
        FUN_4d1d50(0, 1, t, sel, k);
        break;
    case 5:
        ghost.FUN_465250();
        cursor.FUN_465250();
        flag = 0;
        if (page == 0x1d)
            break;
        top = 0;
        sub.FUN_51c600();
        sub.FUN_51c440(1, 0);
        wheel.FUN_51bb10();
        if (g_7d68bc && Wide_m3l5(host))
            FUN_4d1aa0(0, 5);
        else
        {
            g_85b324 = alt != 0;
            short c = (char)page;
            for (i = 0; i < 10; i++)
                sub.FUN_51e140(7, i, 0, 0, 0, 0, 0, c, i, 0, 0, -1);
            sub.FUN_51f280(host, top, 0);
        }
        FUN_4d1d50(0, 1, t, sel, k);
        break;
    case 2:
        if (b27284)
            break;
        any = g_7d68bc && Wide_m3l5(host);
        switch (mode)
        {
        case 0:
            FUN_4249f0(1);
            mode++;
            state = 1;
            break;
        case 1:
            if (g_7d68bc && host != 3)
            {
                if (any)
                {
                    int n = 5 - g_672ddc;
                    g_691c3c = 4 - n;
                    if (g_691c3c < 0)
                    {
                        g_691c3c = 0;
                        mode = 7;
                        state = 2;
                        FUN_4249f0(1);
                        break;
                    }
                    rows[g_691c3c].picked = 1;
                    mode += n + 1;
                }
                else
                {
                    rows[top + 4].picked = 1;
                    g_691c3c = 4;
                    mode++;
                }
                state = 0;
                FUN_4249f0(1);
                break;
            }
            mode = 7;
            state = 2;
            FUN_4249f0(1);
            break;
        case 2:
        case 3:
        case 4:
        case 5:
            FUN_4249f0(1);
            state = 0;
            if (g_691c3c > 0)
            {
                if (any)
                {
                    rows[g_691c3c].picked = 0;
                    g_691c3c--;
                    rows[g_691c3c].picked = 1;
                }
                else
                {
                    rows[top + g_691c3c].picked = 0;
                    g_691c3c--;
                    rows[top + g_691c3c].picked = 1;
                }
            }
            if (any)
                rows[g_691c3c].picked = 1;
            else
                rows[top + g_691c3c].picked = 1;
            mode++;
            break;
        case 6:
            FUN_4249f0(1);
            if (any)
                rows[g_691c3c].picked = 0;
            else
                rows[top + g_691c3c].picked = 0;
            mode++;
            state = 2;
            break;
        }
        break;
    case 4:
        any = g_7d68bc && Wide_m3l5(host);
        switch (mode)
        {
        case 0:
            if (page)
                break;
            if (!flag)
            {
                if ((FUN_4035f0()->FUN_535ef0()->flags & 3) == 1)
                {
                    if (!g_7c23e0.FUN_4474e0((alt != 0) * 2 + 0xa8))
                        break;
                    cursor.FUN_465860(alt ? 0x4400cf : 0x4400be, 0, 0xf, 1, 5, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
                }
                else
                {
                    if (!g_7c23e0.FUN_4474e0((alt != 0) * 2 + 0xa9))
                        break;
                    cursor.FUN_465860(alt ? 0x4400ce : 0x4400bd, 0, 0xf, 1, 5, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
                }
                cursor.FUN_465970();
                flag = 1;
                break;
            }
            flag = 0;
            if ((FUN_4035f0()->FUN_535ef0()->flags & 3) == 1)
            {
                if (alt)
                {
                    cursor.FUN_465860(0x4400cf, 0xf, 0x1e, 1, 3, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
                    cursor.FUN_465970();
                }
                else
                {
                    cursor.FUN_465860(0x4400be, 0xf, 0x1e, 1, 3, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
                    cursor.FUN_465970();
                }
            }
            else if (alt)
            {
                cursor.FUN_465860(0x4400ce, 0xf, 0x1e, 1, 3, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
                cursor.FUN_465970();
            }
            else
            {
                cursor.FUN_465860(0x4400bd, 0xf, 0x1e, 1, 3, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
                cursor.FUN_465970();
            }
            break;
        case 1:
            FUN_4249f0(1);
            mode--;
            state = 0;
            break;
        case 2:
            mode--;
            FUN_4249f0(1);
            state = 1;
            if (any)
                rows[g_691c3c].picked = 0;
            else
                rows[top + g_691c3c].picked = 0;
            break;
        case 3:
        case 4:
        case 5:
        case 6:
            FUN_4249f0(1);
            state = 0;
            if (any && mode <= 7 - g_672ddc)
            {
                state = 1;
                mode = 1;
                rows[g_691c3c].picked = 0;
                break;
            }
            if (g_691c3c < 4)
            {
                if (any)
                {
                    rows[g_691c3c].picked = 0;
                    g_691c3c++;
                    rows[g_691c3c].picked = 1;
                }
                else
                {
                    rows[top + g_691c3c].picked = 0;
                    g_691c3c++;
                    rows[top + g_691c3c].picked = 1;
                }
            }
            rows[top + g_691c3c].picked = 1;
            mode--;
            break;
        case 7:
            FUN_4249f0(1);
            if (g_7d68bc && host != 3 && (!any || g_672ddc))
            {
                g_691c3c = 0;
                state = 0;
                if (any)
                    rows[0].picked = 1;
                else
                    rows[top].picked = 1;
                mode--;
                break;
            }
            mode = 1;
            state = 1;
            break;
        }
        break;
    }
    sub.FUN_51ec80();
    return 0;
}
KEEP_METHOD(int, Lob_m3l5, FUN_4d2820, ())
