// Lobby record list screen update, second variant (FUN_4cb480).
#include "matching.h"
#include <string.h>

struct Sub_m3l2
{
    void FUN_51c440(int, int);
    void FUN_51c600();
    void FUN_51ca90(int, int);
    void FUN_51cb70(int, int);
    void FUN_51ec80();
};

struct Sub2_m3l2
{
    bool FUN_51f460(unsigned char, unsigned char, int, int, int);
};

struct Wheel_m3l2
{
    void FUN_51bb10();
    void FUN_51bba0();
    void FUN_51be30();
};

struct Row_m3l2
{
    int picked;
    char pad4[0x144c - 4];
};

struct Spr_m3l2
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_4659f0();
    char pad0[8];
    int id;
    char padc[0xa0 - 0xc];
};

struct Lob_m3l2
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
    Wheel_m3l2 wheel;
    char pad39[0xec - 0x39];
    int page;
    char padf0[0x1f0 - 0xf0];
    Spr_m3l2 lock;
    Spr_m3l2 hint;
    char pad330;
    char mode;
    char pad332;
    char shown;
    char done;
    char pad335[3];
    int ret;
    union
    {
        Sub_m3l2 sub;
        Sub2_m3l2 sub2;
    };
    char pad33d[0x13414 - 0x33d];
    Row_m3l2 rows[14];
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

    void FUN_4ca400(int, int, int);
    void FUN_4ca5e0();
    void FUN_4ca8c0();
    void FUN_4caa10();
    void FUN_4cab60(char net, int a, int b, int c);
    void FUN_4cad70();
    void FUN_4cb270();
    int FUN_4cb480();
};

extern char g_7d68bc;
extern char g_7d68d2;
extern int g_68fa84;
extern int g_672e00;
extern int g_672ddc;
void FUN_4249f0(int);

struct Opt_m3l2
{
    char pad0[0x208];
    unsigned int flags;
};

struct Game_m3l2
{
    int FUN_440eb0(int);
    int FUN_440ec0(int);
    void FUN_440ea0(int, int, int, int, int, int, int, int);
    void FUN_442f20(int, int);
    Opt_m3l2 *FUN_535ef0();
};

struct Names_m3l2
{
    int FUN_48fb40(int, int, int);
};

struct Net_m3l2
{
    bool FUN_494030(int);
    bool FUN_494040();
    bool FUN_4940b0();
};

struct Peer_m3l2
{
    char pad0[0x28];
    int kind;
    char pad2c[0x40 - 0x2c];
};

struct Mgr_m3l2
{
    bool FUN_4474e0(int);
};

extern char g_84b0f6;
extern int g_85b31c;
extern int g_85b320;
extern int g_7d68d8;
extern int g_672df0;
extern Names_m3l2 g_659930;
extern Net_m3l2 g_65f0c0;
extern Mgr_m3l2 g_7c23e0;
extern char g_6255d5[];
extern char g_624ce8[];
extern const float g_6282d4;

Game_m3l2 *FUN_4035f0();
float FUN_4af500();
char *FUN_465eb0(int);
void FUN_48ee80(char *dst, const char *fmt, ...);

static inline bool Wide_m3l2(char h)
{
    return h == 0 || h == 4 || h == 6 || h == 5;
}


// NONMATCHING: 0.66: register allocation (the EXE keeps zero in ebx) moves the host paging blocks, the EXE repeats the success tails per branch; the frame differs
int Lob_m3l2::FUN_4cb480()
{
    int a[4], b[4];
    int i;
    if (g_7d68bc && !shown && !g_7d68d2)
    {
        for (i = 0; i < 4; i++)
        {
            a[i] = FUN_4035f0()->FUN_440ec0(i);
            b[i] = FUN_4035f0()->FUN_440eb0(i);
        }
        Game_m3l2 *g = FUN_4035f0();
        g->FUN_440ea0(a[0], b[0], 0x10, g_659930.FUN_48fb40(host, 0, 0), a[2], b[2], a[3], b[3]);
        FUN_4caa10();
        shown = 1;
        mode = 0;
        state = 0;
        g_68fa84 = 5;
    }
    if (shown && !g_7d68bc)
    {
        for (i = 0; i < 4; i++)
        {
            a[i] = FUN_4035f0()->FUN_440ec0(i);
            b[i] = FUN_4035f0()->FUN_440eb0(i);
        }
        {
            Game_m3l2 *g = FUN_4035f0();
            g->FUN_440ea0(a[0], b[0], -1, -1, a[2], b[2], a[3], b[3]);
        }
        FUN_4caa10();
        shown = 0;
        mode = 0;
        state = 0;
        g_68fa84 = 5;
    }
    FUN_4cad70();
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
            FUN_4ca5e0();
            if (g_65f0c0.FUN_4940b0())
                FUN_48ee80(text, FUN_465eb0(0x42b));
            else
                FUN_48ee80(text, g_6255d5);
        }
        else
        {
            float now = FUN_4af500();
            char buf[16];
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
                FUN_48ee80(text, g_624ce8, FUN_465eb0(0x42a), buf);
                tick = now;
            }
        }
    }
    FUN_4cb270();
    int sel, k, t;
    char multi;
    Opt_m3l2 *o;
    switch (w5(0))
    {
    case 6:
    case 8:
        k = kind;
        t = slot;
        sel = g_68fa84;
        multi = page > 1;
        if (sub2.FUN_51f460((unsigned char)slot, g_7d68bc, multi, 0, 0))
            FUN_4ca8c0();
        FUN_4cab60(0, t, sel, k);
        if (g_7d68bc && !g_7d68d2)
            {
                Game_m3l2 *g = FUN_4035f0();
                g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(host, multi, 0), -1, -1, 8, 0x296);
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
                    {
                        FUN_4249f0(3);
                        break;
                    }
                }
                o = FUN_4035f0()->FUN_535ef0();
                o->flags ^= (o->flags ^ page) & 3;
                next = 0xa;
                ret = 1;
                FUN_4249f0(0x40);
                done = 1;
                return 0;
            case 3:
            case 4:
                ret = 1;
                next = 0x25;
                FUN_4035f0()->FUN_535ef0()->flags |= 0x800;
                FUN_4249f0(0x40);
                done = 1;
                break;
            case 5:
                ret = 1;
                next = 0x2b;
                FUN_4249f0(0x40);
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
        if ((FUN_4035f0()->FUN_535ef0()->flags & 0xe0) != 0x20 || page <= 1)
            break;
        if (mode == 1)
        {
            if (g_7d68bc)
            {
                if (host == 0 || host == 6)
                {
                    if (slot + 5 < g_672e00 && (host != 6 || g_672ddc))
                    {
                        sub.FUN_51c600();
                        sub.FUN_51c440(1, 0);
                        if (host == 6)
                        {
                            host = 0;
                            {
                                Game_m3l2 *g = FUN_4035f0();
                                g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(host, 1, 0), -1, -1, 8, 0x296);
                            }
                        }
                        FUN_4ca400(page, slot + 5, 5);
                        slot += 5;
                    }
                }
                else if ((host == 4 || host == 5) && g_672ddc >= 5)
                {
                    sub.FUN_51c600();
                    sub.FUN_51c440(1, 0);
                    FUN_4ca400(page, slot + 5, 5);
                    slot += 5;
                }
            }
            else if (slot < 5)
            {
                sub.FUN_51cb70(slot + 5, 5);
                slot += 5;
            }
            state = 1;
            FUN_4249f0(0x40);
        }
        else if (mode == 7)
        {
            if (slot > 0)
            {
                if (g_7d68bc && (host == 0 || host == 6))
                {
                    sub.FUN_51c600();
                    sub.FUN_51c440(1, 0);
                    if (host == 6)
                    {
                        host = 0;
                        {
                            Game_m3l2 *g = FUN_4035f0();
                            g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(host, 1, 0), -1, -1, 8, 0x296);
                        }
                    }
                    slot -= 5;
                    if (slot < 0)
                        slot = 0;
                    FUN_4ca400(page, slot, 5);
                }
                else if (g_7d68bc && (host == 4 || host == 5))
                {
                    sub.FUN_51c600();
                    sub.FUN_51c440(1, 0);
                    slot -= 5;
                    if (slot < 0)
                        slot = 0;
                    FUN_4ca400(page, slot, 5);
                }
                else
                {
                    sub.FUN_51ca90(slot - 5, 5);
                    slot -= 5;
                }
            }
            state = 2;
            FUN_4249f0(0x40);
        }
        break;
    case 1:
        FUN_4035f0()->FUN_535ef0()->flags &= ~3;
        FUN_4035f0()->FUN_535ef0()->flags &= ~0x800;
        ret = 2;
        rows[slot + g_68fa84].picked = 0;
        done = 1;
        break;
    case 3:
        if (!page)
            break;
        k = kind;
        t = slot;
        sel = g_68fa84;
        slot = 0;
        sub.FUN_51c600();
        sub.FUN_51c440(pages == 5 ? 5 : 6, 0);
        wheel.FUN_51bba0();
        goto flip;
    case 5:
        if (page == ((FUN_4035f0()->FUN_535ef0()->flags & 0xe0) == 0x20 ? 1 : 3))
            break;
        k = kind;
        t = slot;
        sel = g_68fa84;
        slot = 0;
        sub.FUN_51c600();
        sub.FUN_51c440(pages == 5 ? 5 : 6, 0);
        wheel.FUN_51bb10();
    flip:
        if (!page || page == 2)
            FUN_4035f0()->FUN_535ef0()->flags &= ~3;
        else
        {
            o = FUN_4035f0()->FUN_535ef0();
            o->flags = (o->flags & ~2) | 1;
        }
        FUN_4caa10();
        FUN_4cab60(1, t, sel, k);
        break;
    case 2:
        if (b271e0)
            break;
        if ((FUN_4035f0()->FUN_535ef0()->flags & 0xe0) != 0x20 || page <= 1)
            break;
        switch (mode)
        {
        case 0:
            mode++;
            state = 1;
            FUN_4249f0(1);
            break;
        case 1:
            mode = 7;
            state = 2;
            FUN_4249f0(1);
            break;
        case 2:
        case 3:
        case 4:
        case 5:
            state = 0;
            if (g_68fa84 > 0)
            {
                rows[slot + g_68fa84].picked = 0;
                g_68fa84--;
                rows[slot + g_68fa84].picked = 1;
            }
            rows[slot + g_68fa84].picked = 1;
            mode++;
            FUN_4249f0(1);
            break;
        case 6:
            rows[slot + g_68fa84].picked = 0;
            mode++;
            state = 2;
            FUN_4249f0(1);
            break;
        }
        break;
    case 4:
        if ((FUN_4035f0()->FUN_535ef0()->flags & 0xe0) != 0x20 || page <= 1)
            break;
        switch (mode)
        {
        case 1:
            mode--;
            state = 0;
            FUN_4249f0(1);
            break;
        case 2:
            mode--;
            state = 1;
            rows[slot + g_68fa84].picked = 0;
            FUN_4249f0(1);
            break;
        case 3:
        case 4:
        case 5:
        case 6:
            state = 0;
            if (g_68fa84 < 4)
            {
                rows[slot + g_68fa84].picked = 0;
                g_68fa84++;
                rows[slot + g_68fa84].picked = 1;
            }
            rows[slot + g_68fa84].picked = 1;
            mode--;
            FUN_4249f0(1);
            break;
        case 7:
            mode = 1;
            state = 1;
            FUN_4249f0(1);
            break;
        }
        break;
    }
    sub.FUN_51ec80();
    return 0;
}
KEEP_METHOD(int, Lob_m3l2, FUN_4cb480, ())
