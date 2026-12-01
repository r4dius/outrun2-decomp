// Engine sound setup and HUD list helpers.
#include "matching.h"

struct Slot_487c30
{
    int index;
    int f4;
    int mode;
};

struct Pal_487c30
{
    int a[4];
};

struct Model_487c30
{
    void FUN_4f1ce0(int index);
    void FUN_4f1cf0(Pal_487c30 *p, Pal_487c30 *base);
    char pad[0xa4];
};

extern Model_487c30 g_82f5f0_c487c30[];
extern Pal_487c30 *g_84d974;
void FUN_440d50_s(int);
void FUN_440d70_s();
void FUN_514bf0_s(Slot_487c30 *s);
void FUN_514f60_s(Slot_487c30 *s, Model_487c30 *m);

int FUN_487c30(Slot_487c30 *s, char v)
{
    s->mode = v;
    Model_487c30 *m = &g_82f5f0_c487c30[s->index];
    m->FUN_4f1ce0(s->index);
    int r;
    switch (s->mode)
    {
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 19:
        FUN_440d50_s(0);
        r = 2;
        break;
    case 16:
        FUN_440d50_s(0);
        r = 5;
        break;
    case 13:
    case 14:
    case 15:
        FUN_440d50_s(0);
        r = 0;
        break;
    case 3:
    case 4:
        FUN_440d50_s(1);
        r = 4;
        break;
    case 11:
    case 12:
    case 17:
    case 18:
        FUN_440d50_s(0);
        r = 3;
        break;
    default:
        FUN_440d50_s(0);
        r = 3;
        break;
    }
    m->FUN_4f1cf0(&g_84d974[r], g_84d974);
    FUN_514bf0_s(s);
    FUN_514f60_s(s, m);
    FUN_440d70_s();
    return 1;
}
KEEP_FUNCTION(FUN_487c30)

struct Car_m3gy
{
    char pad0[0x34];
    int f34;
    int f38;
    char pad3c[0x202 - 0x3c];
    short w202;
    char pad204[0x2f8 - 0x204];
    float f2f8;
    char pad2fc[0xd50 - 0x2fc];
    short wd50;
};

extern int g_78026c;
int FUN_453720_s(int);

// NONMATCHING: the EXE pops each FUN_453720 argument right after the call in the else branch (0.96)
void FUN_49fad0(Car_m3gy *c)
{
    if (g_78026c != 0xd && g_78026c != 0xf && g_78026c != 0x12)
    {
        if (c->wd50 > 0x78)
        {
            c->f34 = 0;
            c->f38 = 0xff;
            return;
        }
        c->f34 = FUN_453720_s(1);
        if (c->f2f8 > 0.0f)
        {
            c->f38 = 0xff;
            c->w202 = FUN_453720_s(0) * 256;
        }
        else
        {
            c->f38 = FUN_453720_s(2);
            c->w202 = FUN_453720_s(0) * 256;
        }
        return;
    }
    c->f34 = 0;
    c->f38 = 0;
    c->w202 = 0;
}

struct Curve_48b970
{
    short count;
    short cur;
    char vshift;
    char tshift;
    short d[1];
};

// NONMATCHING: SSE scheduling of the Hermite terms and one stack slot differ (0.72)
float FUN_48b970(Curve_48b970 *c, float x)
{
    int end = c->count * 4;
    while ((float)c->d[c->cur] > x && c->cur > 0)
        c->cur -= 4;
    while (x > (float)c->d[c->cur] && c->cur < end)
        c->cur += 4;
    float vs = 1.0f / (float)(1 << c->vshift);
    if (c->cur >= end)
    {
        c->cur -= 4;
        return (float)c->d[c->cur + 1] * vs;
    }
    if (c->cur <= 0)
    {
        c->cur = 0;
        return (float)c->d[1] * vs;
    }
    int k = c->cur;
    short v0 = c->d[k - 3];
    short v1 = c->d[k + 1];
    short tout0 = c->d[k - 1];
    short tin1 = c->d[k + 2];
    float p0 = (float)v0 * vs;
    if (v0 == v1 && tout0 == tin1)
        return p0;
    float t0 = (float)c->d[k - 4];
    float dt = (float)c->d[k] - t0;
    float u = x - t0;
    float inv = 1.0f / dt;
    float u2 = u * u;
    float ts = 1.0f / (float)(1 << c->tshift);
    float s2 = u2 * (inv * inv);
    float h01 = s2 * 3.0f;
    float s2u = s2 * u;
    float u2i = u2 * inv;
    float h11 = s2u - u2i;
    float s3 = s2u * inv * 2.0f;
    return (h11 - u2i + u) * ((float)tout0 * ts) + ((float)v1 * vs) * (h01 - s3) + ((float)tin1 * ts) * h11 + (s3 - h01 + 1.0f) * p0;
}
KEEP_FUNCTION(FUN_48b970)

extern int g_656234;
extern int g_78024c;
char FUN_48b140();
char FUN_48b180();
char FUN_48b1a0();
int FUN_4505a0_s(int);
int FUN_451180_s(int);
int FUN_450320_s();

struct Launcher_48b430
{
    void FUN_4480b0(char, bool, int, int *, bool, bool, int);
    void FUN_447dc0(char, int, int *, bool, bool, int, int);
};
extern Launcher_48b430 g_7b17f8;

void FUN_48b430()
{
    if (g_656234 >= 0x3c)
    {
        int a = FUN_48b140();
        bool b = FUN_48b180() == 1;
        bool c = FUN_48b1a0() == 1;
        char d = 0;
        if (g_78024c == 0 || g_78024c == 2)
            d = 1;
        int values[15];
        for (int i = 0; i < 15; i++)
            values[i] = FUN_4505a0_s(i);
        if (g_656234 >= 0x50)
        {
            if (g_656234 == 0x51 || g_656234 == 0x53)
                g_7b17f8.FUN_4480b0(d, true, FUN_451180_s(0), values, b, c, a);
            else
                g_7b17f8.FUN_4480b0(d, false, FUN_451180_s(0), values, b, c, a);
        }
        else
        {
            d = (char)(g_656234 - 0x3c);
            g_7b17f8.FUN_447dc0(d, FUN_451180_s(0), values, b, c, a, FUN_450320_s());
        }
    }
}
KEEP_FUNCTION(FUN_48b430)
