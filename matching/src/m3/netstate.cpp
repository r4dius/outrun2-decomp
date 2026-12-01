// Network lobby state dispatcher (FUN_4dc1a0).
#include "matching.h"

struct Sprite_m3ns
{
    void FUN_465250();
    int FUN_4652e0();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_4659f0();
    char pad0[8];
    int id;
    char padc[0xa0 - 0xc];
};

struct Session_m3ns
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    char pad4;
    char b5;
    char pad6;
    char b7;
    bool FUN_453ca0();
};

struct Opt_m3ns
{
    char pad0[0x208];
    unsigned int flags;
};

struct Game_m3ns
{
    int FUN_442ec0();
    int FUN_442ef0();
    int FUN_443040();
    void FUN_440e00(int);
    void FUN_444b20(int, int, int);
    Opt_m3ns *FUN_535ef0();
    void FUN_441130();
};

struct Peer_m3ns
{
    int used;
    char pad4[0x90 - 4];
};

struct Lobby_m3ns
{
    bool FUN_494410();
};

struct Sound_m3ns
{
    void FUN_434e00();
};

extern char g_7d68bc;
extern char g_7d68bd;
extern char g_7d68be;
extern char g_7d68bf;
extern char g_7d68c7;
extern char g_7d68c8;
extern char g_7d68c9;
extern char g_7d68ca;
extern char g_7d68d0;
extern char g_7d68d1;
extern char g_7d68d2;
extern int g_7d68d8;
extern Session_m3ns *g_7d68ac;
Session_m3ns **g_7d68ac_addr_netstate = &g_7d68ac;
extern Session_m3ns *g_7d68b0;
extern char g_830c00;
extern int g_63aa70;
extern Lobby_m3ns g_83612c;
extern int g_68c81c;
extern int g_659930;
extern int g_659934;
extern int g_659938;
extern int g_65993c;
extern Peer_m3ns g_7dbddc[];
extern int g_672df0;
extern Sound_m3ns g_988f40;
extern Session_m3ns g_98a650;

Game_m3ns *FUN_4035f0();
void FUN_454220(int);
void FUN_454b00(int, int);
void FUN_454140(int, int);
void FUN_454100(int);
bool FUN_454230();
void FUN_454240();
void FUN_454180(int, int);
char *FUN_465eb0(int);
void FUN_492690(int, char *, int, int);

struct Scr_m3ns
{
    virtual void v0();
    int next;
    char pad8[0x34 - 8];
    char shown;
    char pad35[0x38 - 0x35];
    Sprite_m3ns wait;

    int FUN_4dc1a0();
};

// NONMATCHING: 0.72: register allocation (the EXE keeps this in ebp, zero in edi and -1 in ebx; ours this in edi, zero in ebx)
int Scr_m3ns::FUN_4dc1a0()
{
    wait.FUN_4659f0();
    if (wait.id == -1 || wait.FUN_4652e0())
    {
        wait.FUN_465860(0x2c00fe, 0x14, 0x50, 0xf, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
        wait.FUN_465970();
        shown = 1;
    }
    if (!shown)
        return 0;
    if (g_7d68bd && g_7d68bc)
    {
        g_7d68bd = 0;
        switch (g_7d68d8)
        {
        case 6:
            next = 1;
            return 1;
        case 7:
            next = 7;
            return 1;
        case 8:
            next = 0x21;
            return 4;
        }
        return 2;
    }
    int st;
    if (g_7d68bf)
    {
        if (!g_7d68be || g_830c00 || (g_7d68ac && g_7d68ac->FUN_453ca0()))
        {
            st = g_7d68d8;
            if (st != 0x13 && st != 0x14 && st != 0xa && st != 0xb)
                return 0;
        }
        else
        {
            st = g_7d68d8;
            if (st != 0x13)
            {
                g_7d68bf = 0;
                g_7d68bc = 0;
                g_7d68bd = 0;
                FUN_454220(0);
                if (g_63aa70 != -1)
                {
                    FUN_454b00(g_63aa70, 0);
                    g_63aa70 = -1;
                }
                if (g_7d68d1)
                {
                    g_7d68d1 = 0;
                    if (g_83612c.FUN_494410())
                        return 0;
                    if (g_7d68d2)
                    {
                        g_7d68d2 = 0;
                        return 0;
                    }
                    int e = FUN_4035f0()->FUN_443040();
                    int f = 0;
                    if (e)
                        f = FUN_4035f0()->FUN_442ec0();
                    if (e == 7 || e == 8 || e == 0xb || e == 0xc || e == 0xd || (e == 0x15 && (f == 0xc || f == 0xd)))
                    {
                        next = 6;
                        return 3;
                    }
                    next = e;
                    return 3;
                }
                st = g_7d68d8;
            }
        }
    }
    else
        st = g_7d68d8;
    if (g_7d68c9 && g_7d68ca)
    {
        g_7d68c9 = 0;
        return 2;
    }
    if (g_7d68c7 && g_7d68c8)
    {
        g_7d68c7 = 0;
        switch (st)
        {
        case 2:
            return 2;
        case 3:
            g_7d68d8 = 0x16;
            FUN_454220(1);
            FUN_454100(0);
            return 0;
        case 4:
            g_7d68d8 = 0x16;
            FUN_454140(0, 1);
            return 0;
        }
    }
    if (((g_7d68ac && g_7d68ac->FUN_453ca0()) || (g_7d68b0 && g_7d68b0->FUN_453ca0())) && !FUN_454230())
        return 0;
    FUN_454220(0);
    switch (g_7d68d8)
    {
    case 0:
        return 0;
    case 15:
        if (g_7d68d0)
            g_7d68d0 = 0;
        if (g_7d68ac)
            g_7d68ac->v6();
        next = 6;
        return 3;
    case 16:
        if (g_7d68d0)
            g_7d68d0 = 0;
        if (g_7d68ac)
            g_7d68ac->v6();
        next = 8;
        return 3;
    case 17:
        if (g_7d68d0)
            g_7d68d0 = 0;
        if (g_7d68ac)
            g_7d68ac->v6();
        next = 7;
        return 3;
    case 18:
    case 19:
        if (g_830c00 || (g_7d68ac && g_7d68ac->FUN_453ca0()))
            break;
        if (g_7d68d8 == 0x13)
        {
            g_7d68d8 = 0;
            FUN_454240();
            return 0;
        }
        if (g_7d68d0)
            g_7d68d0 = 0;
        if (g_7d68ac)
            g_7d68ac->v6();
        if (g_7d68d8 == 0x12)
            FUN_4035f0()->FUN_444b20(0, 1, 0);
        else
            FUN_4035f0()->FUN_444b20(1, 0, 1);
        return 2;
    case 20:
    case 21:
        if (g_830c00 || (g_7d68ac && g_7d68ac->FUN_453ca0()) || (g_7d68b0 && g_7d68b0->FUN_453ca0()))
            break;
        if (g_7d68d0)
            g_7d68d0 = 0;
        if (g_7d68ac)
            g_7d68ac->v6();
        return 2;
    case 23:
        g_7d68d8 = 0;
        if (g_7d68ac && g_7d68ac->b5)
            return 2;
        return 2;
    case 22:
        if (g_7d68ac && g_7d68ac->b5)
        {
            next = g_7d68ac->b7 ? 0xc : 0xd;
            return 1;
        }
        if (FUN_4035f0()->FUN_442ef0() == 7 && !g_68c81c)
        {
            int n = g_659930;
            int i = 0;
            g_659934 = 0;
            for (; i < n; i++)
            {
                if (g_7dbddc[i].used)
                    break;
            }
            g_659934 = i;
            if (i < n)
            {
                FUN_454180(1, 0);
                return 0;
            }
            g_7d68d8 = 0;
            FUN_492690(0x14, FUN_465eb0(0x1f0), -1, 0xa);
            next = 0x2e;
            return 4;
        }
        next = 0xb;
        return 1;
    case 24:
        if (g_830c00 || (g_7d68ac && g_7d68ac->FUN_453ca0()))
            break;
        if (g_7d68ac)
            g_7d68ac->v6();
        g_7d68d8 = 0x16;
        FUN_4035f0()->FUN_440e00(1);
        g_988f40.FUN_434e00();
        return 0;
    case 13:
        next = 0;
        return 1;
    case 28:
        g_7d68d8 = 0;
        return 2;
    case 2:
    case 3:
    case 4:
        if (g_7d68c7 || g_7d68c9)
            return 0;
        return 2;
    case 29:
    {
        int v = g_672df0;
        Opt_m3ns *o;
        if (v >= 0x50)
        {
            FUN_4035f0()->FUN_535ef0()->flags |= 0x800;
            o = FUN_4035f0()->FUN_535ef0();
            if (v == 0x51 || v == 0x53)
                o->flags = (o->flags & 0xfffcbfff) | 0xb000;
            else
                o->flags = (o->flags & 0xfffc5fff) | 0x5000;
            next = 0xa;
            return 1;
        }
        char hi = 0;
        if (v >= 0x3c)
        {
            if (v >= 0x46)
                hi = 1;
            FUN_4035f0()->FUN_535ef0()->flags |= 0x800;
            if (FUN_4035f0()->FUN_535ef0()->flags & 3)
            {
                o = FUN_4035f0()->FUN_535ef0();
                v = hi ? v - 0xb : v - 1;
            }
            else
            {
                o = FUN_4035f0()->FUN_535ef0();
                v = hi ? v - 6 : v + 4;
            }
            o->flags ^= ((v << 12) ^ o->flags) & 0x3f000;
            if (hi)
            {
                o = FUN_4035f0()->FUN_535ef0();
                o->flags ^= (((o->flags & 0xfffff000) + 0x6000) ^ o->flags) & 0x3f000;
            }
            next = 0xa;
            return 1;
        }
        if (v >= 0x1e)
            hi = 1;
        if (FUN_4035f0()->FUN_535ef0()->flags & 3)
        {
            o = FUN_4035f0()->FUN_535ef0();
            v = hi ? v + 0x13 : v - 0xf;
        }
        else
        {
            o = FUN_4035f0()->FUN_535ef0();
            v = hi ? v - 0x1e : v - 0xf;
        }
        o->flags ^= ((v << 12) ^ o->flags) & 0x3f000;
        if (hi)
        {
            o = FUN_4035f0()->FUN_535ef0();
            o->flags ^= (((o->flags & 0xfffff000) + 0xf000) ^ o->flags) & 0x3f000;
        }
        FUN_4035f0()->FUN_535ef0()->flags &= ~0x800;
        next = 0xa;
        return 1;
    }
    case 10:
    case 11:
        if (g_830c00)
            break;
        if (g_7d68d0)
            g_7d68d0 = 0;
        return 2;
    case 1:
    case 5:
    case 6:
    case 7:
    case 8:
    case 25:
    case 26:
    case 27:
    case 30:
    case 32:
        return 2;
    case 34:
        if (g_830c00 || (g_7d68ac && g_7d68ac->FUN_453ca0()) || (g_7d68b0 && g_7d68b0->FUN_453ca0()))
            break;
        if (g_7d68d0)
            g_7d68d0 = 0;
        if (g_7d68ac)
            g_7d68ac->v6();
        g_7d68d8 = 0;
        FUN_492690(0x14, FUN_465eb0(0x1f0), -1, 0xa);
        next = 0x2e;
        return 4;
    case 33:
        if (g_830c00 || (g_7d68ac && g_7d68ac->FUN_453ca0()) || (g_7d68b0 && g_7d68b0->FUN_453ca0()))
            break;
        if (g_7d68d0)
            g_7d68d0 = 0;
        if (g_7d68ac)
            g_7d68ac->v6();
        g_659930 = g_659938;
        g_659934 = g_65993c;
        g_7d68ac = &g_98a650;
        g_7d68d8 = 0x16;
        FUN_454180(1, 0);
        return 0;
    default:
        return 0;
    }
    FUN_454220(1);
    return 0;
}
KEEP_METHOD(int, Scr_m3ns, FUN_4dc1a0, ())
