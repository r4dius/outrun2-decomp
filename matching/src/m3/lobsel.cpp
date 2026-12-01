// Lobby course/slot selection state machine (FUN_4cc740) and its screen update (FUN_4cd140).
#include "matching.h"
#include <string.h>

struct Sub_m3lb
{
    void FUN_51c440(int, int);
    void FUN_51c600();
    void FUN_51ca90(int, int);
    void FUN_51cb70(int, int);
    void FUN_51ec80();
};

struct Sub2_m3lb
{
    bool FUN_51f460(unsigned char, unsigned char, int, int, int);
};

struct Wheel_m3lb
{
    void FUN_51bb10();
    void FUN_51bba0();
    void FUN_51be30();
};

struct Row_m3lb
{
    int picked;
    char pad4[0x144c - 4];
};

struct Spr_m3lb
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_4659f0();
    char pad0[8];
    int id;
    char padc[0xa0 - 0xc];
};

struct Lob_m3lb
{
    virtual void w0();
    virtual void w1();
    virtual void w2();
    virtual void w3();
    virtual void w4();
    virtual int w5(int);
    int next;
    char pad8[0x34 - 8];
    int slot;
    Wheel_m3lb wheel;
    char pad39[0xec - 0x39];
    int page;
    char padf0[0x1f0 - 0xf0];
    Spr_m3lb lock;
    Spr_m3lb hint;
    char mode;
    char pad331;
    char shown;
    char done;
    char pad334[0x338 - 0x334];
    int ret;
    union
    {
        Sub_m3lb sub;
        Sub2_m3lb sub2;
    };
    char pad33d[0x13414 - 0x33d];
    Row_m3lb rows[14];
    char pad[0x26458 - 0x13414 - 14 * 0x144c];
    char state;
    char host;
    char pad2645a[0x26988 - 0x2645a];
    int kind;
    char pad2698c[0x271e0 - 0x2698c];
    char b271e0;
    char pad271e1[3];
    char text[0x27f88 - 0x271e4];
    float tick;
    int dots;
    char pad27f90[0x27f98 - 0x27f90];
    int pages;

    void FUN_4cc170(int, int, int);
    void FUN_4cc330();
    void FUN_4cc540();
    void FUN_4cc650();
    void FUN_4cc740(char net, int a, int b, int c);
    void FUN_4cc970();
    void FUN_4cce50();
    int FUN_4cd140();
};

extern char g_7d68bc;
extern int g_69012c;

// NONMATCHING: 0.56: the EXE keeps the done flag in a stack slot and 1 in ebx, and lays out the non-network block before the reset
void Lob_m3lb::FUN_4cc740(char net, int a, int b, int c)
{
    char done = 0;
    if (!net)
    {
        if (g_7d68bc)
        {
            mode = 0;
            state = 0;
            g_69012c = 5;
            return;
        }
        if ((host == 3 || host == 0) && mode)
        {
            if (c == 1)
            {
                if (mode == 1)
                {
                    state = 1;
                    slot = a;
                    g_69012c = 5;
                    return;
                }
                if (mode == 7)
                {
                    mode = 7;
                    state = 2;
                    slot = a;
                    g_69012c = 0;
                    return;
                }
            }
            rows[a + b].picked = 1;
            slot = a;
            g_69012c = b;
        }
        return;
    }
    if (g_7d68bc && host != 3)
    {
        mode = 0;
        state = 0;
        g_69012c = 5;
        return;
    }
    if ((host == 3 || (host == 0 && !g_7d68bc)) && mode)
    {
        int r = b;
        int s = a;
        if (c == 6)
        {
            if (kind == 5 && r == 5)
            {
                r = 4;
                mode = 1;
            }
            if (kind == 1 && r == 5)
            {
                r = 4;
                mode = 2;
            }
        }
        else if (c == 1)
        {
            int m = kind;
            if (m == 6)
            {
                s = 0;
                if (mode == 1)
                    r = 5;
                else if (mode == 7)
                {
                    r = 0;
                    mode = 6;
                }
            }
            if (m == 1)
            {
                if (mode == 1)
                {
                    r = 5;
                    state = 1;
                    done = 1;
                }
                else if (mode == 7)
                {
                    r = 0;
                    mode = 7;
                    state = 2;
                    done = 1;
                }
            }
            if (m == 5)
            {
                if (mode == 1)
                    r = 4;
                else if (mode == 7)
                {
                    r = 0;
                    mode = 5;
                }
                s = 0;
            }
            if (m == 1)
                sub.FUN_51cb70(s, s);
        }
        if (!done)
            rows[r + s].picked = 1;
        g_69012c = r;
        slot = s;
    }
}
KEEP_METHOD(void, Lob_m3lb, FUN_4cc740, (char, int, int, int))

struct Opt_m3lb
{
    char pad0[0x208];
    unsigned int flags;
};

struct Game_m3lb
{
    int FUN_440eb0(int);
    int FUN_440ec0(int);
    void FUN_440ea0(int, int, int, int, int, int, int, int);
    void FUN_442f20(int, int);
    Opt_m3lb *FUN_535ef0();
};

struct Names_m3lb
{
    int FUN_48fb40(int, int, int);
};

struct Net_m3lb
{
    bool FUN_494030(int);
    bool FUN_494040();
    bool FUN_4940b0();
};

struct Peer_m3lb
{
    char pad0[0x28];
    int kind;
    char pad2c[0x40 - 0x2c];
};

struct Mgr_m3lb
{
    bool FUN_4474e0(int);
};

extern char g_84b0f6;
extern int g_85b31c;
extern int g_85b320;
extern int g_7d68d8;
extern int g_672df0;
extern Names_m3lb g_659930;
extern Net_m3lb g_65f0c0;
extern Mgr_m3lb g_7c23e0;
extern char g_6255d5[];
extern char g_624ce8[];
extern const float g_6282d4;

Game_m3lb *FUN_4035f0();
float FUN_4af500();
char *FUN_465eb0(int);
void FUN_48ee80(char *dst, const char *fmt, ...);

static inline bool Wide_m3lb(char h)
{
    return h == 0 || h == 4 || h == 6 || h == 5;
}

// NONMATCHING: 0.82: the EXE keeps the menu selection in a callee-saved register and orders the frame differently
int Lob_m3lb::FUN_4cd140()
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
        host = 0;
        Game_m3lb *g = FUN_4035f0();
        g->FUN_440ea0(a[0], b[0], 0x10, g_659930.FUN_48fb40(host, 0, 0), a[2], b[2], a[3], b[3]);
        sub.FUN_51c600();
        FUN_4cc650();
        shown = 1;
        mode = 0;
        state = 0;
        g_69012c = 5;
    }
    if (shown && !g_7d68bc)
    {
        for (i = 0; i < 4; i++)
        {
            a[i] = FUN_4035f0()->FUN_440ec0(i);
            b[i] = FUN_4035f0()->FUN_440eb0(i);
        }
        if ((FUN_4035f0()->FUN_535ef0()->flags & 0xe0) == 0x80 && g_84b0f6)
            host = 7;
        else
            host = 0;
        if ((FUN_4035f0()->FUN_535ef0()->flags & 0xe0) == 0x80 && g_84b0f6)
        {
            Game_m3lb *g = FUN_4035f0();
            g->FUN_440ea0(a[0], b[0], 0x10, g_659930.FUN_48fb40(host, 1, 0), a[2], b[2], a[3], b[3]);
        }
        else
            {
                Game_m3lb *g = FUN_4035f0();
                g->FUN_440ea0(a[0], b[0], -1, -1, a[2], b[2], a[3], b[3]);
            }
        FUN_4cc650();
        shown = 0;
        mode = 0;
        state = 0;
        g_69012c = 5;
    }
    FUN_4cc970();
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
    if (page > 1 && !g_7c23e0.FUN_4474e0((page == 2) + 0xcb))
    {
        lock.FUN_465250();
        lock.FUN_465860(0x440047, 5, 5, 4, 0, -363.0f, -206.0f, 1.0f, 1.0f, 1.0f, 0);
        lock.FUN_465970();
    }
    else
        lock.FUN_465250();
    FUN_4035f0()->FUN_442f20(0, 0);
    if (done)
        return ret;
    wheel.FUN_51be30();
    if (b271e0)
    {
        if (g_65f0c0.FUN_494040())
        {
            b271e0 = 0;
            FUN_4cc330();
            if (g_65f0c0.FUN_4940b0())
                FUN_48ee80(text, FUN_465eb0(0x42b));
            else
                FUN_48ee80(text, g_6255d5);
        }
        else
        {
            float now = FUN_4af500();
            buf[0] = 0;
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
    FUN_4cce50();
    int sel = g_69012c;
    int k = kind;
    int t = slot;
    char multi;
    Opt_m3lb *o;
    switch (w5(1))
    {
    case 6:
    case 8:
        multi = page > 1;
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
            sub2.FUN_51f460((unsigned char)slot, 0, 0, 0, 1);
            FUN_4cc650();
        }
        else if (sub2.FUN_51f460((unsigned char)slot, g_7d68bc, multi, 0, 0))
            FUN_4cc540();
        FUN_4cc740(0, t, sel, k);
        if (g_7d68bc)
            {
                Game_m3lb *g = FUN_4035f0();
                g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(host, multi, 0), -1, -1, 8, 0x296);
            }
        else if ((FUN_4035f0()->FUN_535ef0()->flags & 0xe0) == 0x80 && g_84b0f6)
            {
                Game_m3lb *g = FUN_4035f0();
                g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(host, 0, 0), -1, -1, 8, 0x296);
            }
        else
            FUN_4035f0()->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
        break;
    case 0:
        if (!mode)
        {
            switch (((FUN_4035f0()->FUN_535ef0()->flags >> 5) & 7) - 1)
            {
            case 0:
            case 1:
            case 2:
                if (page > 1)
                {
                    if (!g_7c23e0.FUN_4474e0((page == 2) + 0xcb))
                        break;
                    o = FUN_4035f0()->FUN_535ef0();
                    o->flags ^= (o->flags ^ page) & 3;
                }
                ret = 1;
                next = 0x32;
                done = 1;
                return 0;
            case 3:
            case 4:
                ret = 1;
                next = 0x32;
                FUN_4035f0()->FUN_535ef0()->flags |= 0x800;
                done = 1;
                break;
            }
            if (!page)
                FUN_4035f0()->FUN_535ef0()->flags &= ~3;
            else
            {
                o = FUN_4035f0()->FUN_535ef0();
                o->flags = (o->flags & ~2) | 1;
            }
            break;
        }
        if ((FUN_4035f0()->FUN_535ef0()->flags & 0xe0) == 0x20 && page > 1)
        {
            if (mode == 1)
            {
                if (slot < 5)
                {
                    if (g_7d68bc && Wide_m3lb(host))
                        FUN_4cc170(page, slot + 5, 5);
                    else
                        sub.FUN_51cb70(slot + 5, 5);
                    slot += 5;
                }
                state = 1;
            }
            else if (mode == 7)
            {
                if (slot > 0)
                {
                    if (g_7d68bc && Wide_m3lb(host))
                        FUN_4cc170(page, slot - 5, 5);
                    else
                        sub.FUN_51ca90(slot - 5, 5);
                    slot -= 5;
                }
                state = 2;
            }
        }
        g_7d68d8 = 0x1d;
        i = 6 - mode;
        if (g_65f0c0.FUN_494030(i))
        {
            o = FUN_4035f0()->FUN_535ef0();
            o->flags ^= (o->flags ^ page) & 3;
            g_672df0 = ((Peer_m3lb *)&g_65f0c0)[i].kind;
        }
        break;
    case 1:
        FUN_4035f0()->FUN_535ef0()->flags &= ~3;
        FUN_4035f0()->FUN_535ef0()->flags &= ~0x800;
        ret = 2;
        rows[slot + g_69012c].picked = 0;
        done = 1;
        break;
    case 3:
        if (!page)
            break;
        slot = 0;
        sub.FUN_51c600();
        sub.FUN_51c440(pages == 5 ? 5 : 6, 0);
        FUN_4035f0()->FUN_535ef0()->flags &= ~3;
        wheel.FUN_51bba0();
        if (g_7d68bc && Wide_m3lb(host))
            FUN_4cc170(page, 0, 5);
        else
            FUN_4cc650();
        FUN_4cc740(1, t, sel, k);
        break;
    case 5:
        if (page == 1)
            break;
        slot = 0;
        sub.FUN_51c600();
        sub.FUN_51c440(pages == 5 ? 5 : 6, 0);
        o = FUN_4035f0()->FUN_535ef0();
        o->flags = (o->flags & ~2) | 1;
        wheel.FUN_51bb10();
        if (g_7d68bc && Wide_m3lb(host))
            FUN_4cc170(page, 0, 5);
        else
            FUN_4cc650();
        FUN_4cc740(1, t, sel, k);
        break;
    }
    sub.FUN_51ec80();
    return 0;
}
KEEP_METHOD(int, Lob_m3lb, FUN_4cd140, ())
