// Game functions from 0x482f20 upwards (twenty-first batch).
#include "matching.h"

struct Info_4c0a10
{
    int *f0;
    char pad4[0x11];
    char f15;
    char pad16[2];
    char f18;
    char pad19[4];
    char f1d;
    char pad1e;
    char f1f;
    char f20;
    char pad21;
    char f22;
    char f23;
    char pad24[3];
    char f27;

    void FUN_4bf8d0();
};

extern short g_8449f8;
extern short g_84a2b4;
extern short g_8449e4;
extern short g_84494c;

// NONMATCHING: LTCG passes the record in ecx, the EXE in edx (the value then lives in ecx)
void Info_4c0a10::FUN_4bf8d0()
{
    Info_4c0a10 *p = this;
    int v = p->f0[p->f15];
    if (g_8449f8 != v)
    {
        g_8449f8 = (short)v;
        g_84a2b4 = 0;
        g_8449e4 = 0xf;
        g_84494c = 0;
    }
    short t;
    switch (v)
    {
    case 6:
        t = 1;
        break;
    case 4:
    case 5:
    case 8:
        t = 0xf;
        break;
    default:
        return;
    }
    if (p->f18)
        g_84a2b4 = t - 1;
    if (g_84a2b4)
        g_84a2b4--;
    if (g_8449e4)
        g_8449e4--;
}

void FUN_4c0a10(Info_4c0a10 *p);

void FUN_408880();

void FUN_4c22c0(Info_4c0a10 *p)
{
    FUN_408880();
    FUN_4c0a10(p);
}
KEEP_FUNCTION(FUN_4c22c0)

void FUN_4c2420(Info_4c0a10 *p)
{
    FUN_4c0a10(p);
}
KEEP_FUNCTION(FUN_4c2420)

struct Board_51cb70
{
    void FUN_51cb70(int, int);
};

struct Slot_4ce5a0
{
    int f0;
    char pad4[0x144c - 4];
};

extern char g_7d68bc;
extern int g_690e7c;

struct Race_4ce5a0
{
    char pad0[0x34];
    char f34;
    char pad35[0x298 - 0x35];
    Board_51cb70 board;
    char pad299[0x13370 - 0x299];
    Slot_4ce5a0 slots[1];
    char pad147bc[0x263b4 - 0x147bc];
    char f263b4;
    char f263b5;
    char pad263b6[0x268e4 - 0x263b6];
    int f268e4;
    char pad268e8[0x2713c - 0x268e8];
    int f2713c;

    void FUN_4ce5a0(char, int, int, int);
};

// NONMATCHING: register choice: the EXE keeps the constant 1 in ebx, 3052 keeps 0 and pushes ebp/edi at entry
void Race_4ce5a0::FUN_4ce5a0(char online, int b, int c, int d)
{
    char done = 0;
    int e;
    int k;
    if (!online)
    {
        if (g_7d68bc)
        {
            f34 = 0;
            f263b4 = 0;
            g_690e7c = 5;
            return;
        }
        if (f263b5 != 3 && f263b5 != 0)
            return;
        if (!f34)
            return;
        if (d == 1)
        {
            if (f34 == 1)
            {
                f263b4 = 1;
                f2713c = b;
                g_690e7c = 5;
                return;
            }
            if (f34 == 7)
            {
                f34 = 7;
                f263b4 = 2;
                f2713c = b;
                g_690e7c = 0;
                return;
            }
        }
        slots[b + c].f0 = 1;
        f2713c = b;
        g_690e7c = c;
        return;
    }
    else
    {
        if (g_7d68bc && f263b5 != 3)
        {
            f34 = 0;
            f263b4 = 0;
            g_690e7c = 5;
            return;
        }
        if (f263b5 != 3 && (f263b5 != 0 || g_7d68bc))
            return;
        if (!f34)
            return;
        e = c;
        k = b;
        if (d == 6)
        {
            if (f268e4 == 5 && e == 5)
            {
                e = 4;
                f34 = 1;
            }
            if (f268e4 == 1)
            {
                f34 = 0;
                f263b4 = 0;
                return;
            }
        }
        else if (d == 1)
        {
            if (f268e4 == 6)
            {
                f34 = 0;
                f263b4 = 0;
                return;
            }
            if (f268e4 == 1)
            {
                if (f34 == 1)
                {
                    e = 5;
                    f263b4 = 1;
                    done = 1;
                }
                else if (f34 == 7)
                {
                    e = 0;
                    f34 = 7;
                    f263b4 = 2;
                    done = 1;
                }
            }
            if (f268e4 == 5)
            {
                k = 0;
                if (f34 == 1)
                    e = 4;
                else if (f34 == 7)
                {
                    e = 0;
                    f34 = 5;
                }
            }
            if (f268e4 == 1)
                board.FUN_51cb70(k, k);
        }
    }
    if (!done)
        slots[e + k].f0 = 1;
    g_690e7c = e;
    f2713c = k;
}
KEEP_METHOD(void, Race_4ce5a0, FUN_4ce5a0, (char, int, int, int))

struct Game_m5a
{
    char pad0[0x518];
    int f518;
};
Game_m5a *FUN_4035f0_m5a();
int FUN_453720(int);
int FUN_453750(int);
extern int g_689fb8;
extern int g_689fb4;
extern int g_84a9f8;
extern int g_84a9f4;
extern int g_689fa4;
extern int g_84a2b0;
extern float g_84a314;
extern float g_689fa0;

int FUN_4c0bd0(int mode)
{
    int x = FUN_4035f0_m5a()->f518 <= 0 ? FUN_453720(0) : 0;
    int y = FUN_4035f0_m5a()->f518 <= 0 ? FUN_453750(0) : 0;
    int d = x - y;
    int result = 0;
    int cnt;
    if (x > g_689fb8 && x < g_689fb4)
    {
        if (++g_84a9f8 > 0x32)
        {
            g_689fb8 = -40;
            g_689fb4 = 40;
            g_84a9f8 = 0;
        }
        cnt = 0xffff;
        g_84a9f4 = cnt;
    }
    else
    {
        cnt = g_84a9f4;
        if (cnt < 0xffff)
            g_84a9f4 = ++cnt;
    }
    if (x > g_689fa4)
    {
        float f;
        if (d <= 0)
            f = ((float)(x - g_689fa4) - g_84a314) * g_689fa0 + g_84a314;
        else
            f = (float)(x - g_689fa4);
        g_84a314 = f;
        if (f < 40.0f)
            g_84a314 = 40.0f;
    }
    else if (x < -g_689fa4)
    {
        float f;
        if (d < 0)
            f = (float)(g_689fa4 + x);
        else
            f = ((float)(g_689fa4 + x) - g_84a314) * g_689fa0 + g_84a314;
        g_84a314 = f;
        if (f > -40.0f)
            g_84a314 = -40.0f;
    }
    else
        g_84a314 = 0.0f;
    bool hit;
    if (mode)
        hit = (x >= 0x50 && cnt > 0x28) || (x <= -0x50 && cnt > 0x28) || (x >= g_689fb4 && cnt > 0x50) || (x <= g_689fb8 && cnt > 0x50);
    else
        hit = ((x > 0 && (float)x > g_84a314) || (x < 0 && g_84a314 > (float)x)) &&
              ((x >= 0x50 && cnt > 0) || (x <= -0x50 && cnt > 0) || (x >= g_689fb4 && cnt > 0) || (x <= g_689fb8 && cnt > 0));
    if (hit)
    {
        g_84a9f8 = 0;
        g_84a9f4 = 0;
        if (x > 0)
        {
            result = 1;
            g_689fb4 = 0x1e;
            g_689fb8 = -0x5a;
        }
        else
        {
            g_689fb8 = -0x1e;
            g_689fb4 = 0x5a;
            result = -1;
        }
    }
    g_84a2b0 = result;
    return result;
}
KEEP_FUNCTION(FUN_4c0bd0)
