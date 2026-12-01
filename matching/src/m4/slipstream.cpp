#include "matching.h"
// Slipstream boost: gap to the leader, decay and the course-end fade.

struct Car_458e40
{
    char pad0[4];
    unsigned int flags;
    char pad8[8];
    unsigned char group;
    char pad11[0x4b];
    int rival;
    char pad60[4];
    short pos;
    char pad66[2];
    int course;
    char pad6c[0x10c];
    float speed178;
    char pad17c[0x48];
    float speed;
    char pad1c8[0x98];
    unsigned short dist;
    char pad262[0xb4f];
    unsigned char level;
    char pad_db2[2];
    float boost;
    short timer;
    short decay;
    float scale;
    float scale2;
};

struct List_456bb0
{
    unsigned char kind;

    unsigned short FUN_456bb0();
};

extern unsigned char g_7df10f;
extern unsigned char g_7dd138;
extern List_456bb0 g_7de418;
extern const float g_5a9098[];

int FUN_4963e0();
int FUN_44c940(int key);
int FUN_44c980();
short FUN_43d470(int i);

static inline float Clamp01_458e40(float v)
{
    if (v < 0.0f)
        return 0.0f;
    if (v > 1.0f)
        return 1.0f;
    return v;
}

short FUN_43d470_o(int i);
int FUN_44c980_o();
// NONMATCHING: our build hoists the 0.0/1.0 constants into xmm registers and lays out the clamps differently
void FUN_458e40(Car_458e40 *c)
{
    c->boost = 0.0f;
    c->level = 0;
    c->scale = 1.0f;
    c->scale2 = 1.0f;
    if (g_7df10f <= 1 || c->group != g_7dd138 || !FUN_4963e0())
        return;
    int gap;
    if (c->flags & 0x200000)
        gap = 0;
    else
    {
        gap = g_7de418.FUN_456bb0() - c->dist;
        int lvl = (int)(gap * g_5a9098[g_7de418.kind]);
        if (lvl < 0)
            lvl = 0;
        else if (lvl > 15)
            lvl = 15;
        c->level = (unsigned char)lvl;
        c->boost = (unsigned char)lvl * 0.06666667f;
    }
    short t = c->timer;
    if (gap > 0)
        t++;
    else
        t--;
    if (t < 0)
        t = 0;
    else if (t > 1200)
        t = 1200;
    c->timer = t;
    float f = 0.0f;
    if (FUN_44c940(c->course) == FUN_44c980_o())
    {
        int n = (unsigned short)FUN_43d470_o(0);
        int half = n / 2;
        f = Clamp01_458e40((float)(c->pos - half) / (float)(n - half));
    }
    float a = c->level * 0.013333334f + 1.0f;
    float b = c->timer * 2.5e-05f + c->level * 0.011333333f + 1.0f;
    float s = (a - b) * f + b;
    short d = c->decay;
    if (d > 0)
    {
        if (d > 1200)
            s = 1.0f;
        else
            s -= (s - 1.0f) * d * 0.00083333335f;
        c->decay = d - 1;
    }
    c->scale = s;
    float s1 = s - 1.0f;
    c->scale2 = s - s1 * f;
    float r = Clamp01_458e40((c->speed - c->speed178) * (-123.183075f));
    float q = 1.0f - r;
    float sp = c->speed;
    if (sp > 0.13842747f)
        sp = 0.13842747f;
    else if (sp < 0.0f)
        sp = 0.0f;
    c->scale = sp * 7.224f * s1 * q + 1.0f;
    if (FUN_44c940(c->course) == FUN_44c980_o())
        return;
    if (!c->rival)
    {
        int n = (unsigned short)FUN_43d470_o(0);
        int lo = n - 10;
        float k = Clamp01_458e40((float)(c->pos - lo) / (float)(n - lo));
        c->scale -= (c->scale - 1.0f) * k;
    }
    else
    {
        int n = (unsigned short)FUN_43d470_o(1);
        int lo = n - 25;
        float k = Clamp01_458e40((float)(c->pos - lo) / (float)(n - lo));
        c->scale = (c->scale - 1.0f) * k + 1.0f;
    }
}
KEEP_FUNCTION(FUN_458e40)
