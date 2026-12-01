// Traffic setup: builds the traffic car table from the course traffic config.
#include "matching.h"
extern const float g_5b4478;
extern const float g_5b4474;

struct Stats_m3tf;

struct Range_m3tf
{
    float base;
    float span;
};

struct Entry_m3tf
{
    int kind;
    int f4;
    int lane;
    int fc;
    int f10;
    int f14;
    int f18;
    float f1c;
    float f20;
    Range_m3tf *range;
};

struct Racer_m3tf
{
    float f0;
    float f4;
    float f8;
    float fc;
    float f10;
    float f14;
    float f18;
    float f1c;
    float f20;
    float f24;
    float f28;
    char pad2c[0x34 - 0x2c];
    float f34;
    float f38;
    unsigned int f3c;
    float f40;
    float f44;
    char pad48[0x4c - 0x48];
    int f4c;
    int f50;
    int f54;
    int f58;
    int f5c;
    int f60;
    int f64;
    int f68;
    int f6c;
    unsigned char b70;
    char pad71[0x72 - 0x71];
    char b72;
    char b73;
    char pad74[0x76 - 0x74];
    unsigned char b76;
    unsigned char b77;
    char name[32];
    int f98;
    int f9c;
};
struct Cfg_m3tf
{
    int count;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
    int f18;
    int f1c;
    char pad20[0x24 - 0x20];
    int f24;
    int f28;
    int seed;
    unsigned char flags;
    char pad31[0x34 - 0x31];
    Entry_m3tf *list;
    Stats_m3tf *stats;
    Range_m3tf *range;
    int f40;
};
struct Stats_m3tf
{
    char pad0[0x8];
    float f8;
    float fc;
    char pad10[0x1c - 0x10];
    int f1c;
    float f20;
    float f24;
    float f28;
    float f2c;
    float f30;
};

struct Name_m3tf
{
    int w[8];
};

struct Pick_m3tf
{
    unsigned char a;
    unsigned char b;
    unsigned short w;
};

struct Pool_m3tf
{
    const char *chars;
    unsigned int n;
};

struct Pair_m3tf
{
    unsigned char a;
    signed char b;
};

struct Pair2_m3tf
{
    signed char a;
    signed char b;
};

struct Car_m3tf
{
    char pad0[0x11];
    signed char b11;
    char pad12[0x25e - 0x12];
    unsigned short w25e;
};

extern int g_80fb28;
extern Cfg_m3tf *g_80fb0c;
extern Car_m3tf *g_799d18;
extern Cfg_m3tf g_64e040;
extern Cfg_m3tf g_64dff0;
extern int g_6a4e2c;
extern int g_64def0;
extern int g_64deec;
extern char g_5b3a3c[];
extern char g_5b3a30[];
extern int g_80fb04;
extern Racer_m3tf *g_80fb00;
extern unsigned char g_80fb08;
extern unsigned char g_80fb09;
extern int g_680ad4;
extern int g_680ad8;
extern int g_803710;
extern short g_804388;
extern Stats_m3tf g_64defc;
extern Stats_m3tf *g_64df64;
extern const Pool_m3tf g_64e090[];
extern const Pair_m3tf g_5b3c34[];
extern const signed char g_5b3a80[][8];
extern const Pair2_m3tf g_5b3c74[];
extern const float g_62806c;
extern const float g_64def8;
extern const float g_64def4;
extern const char g_5b4464[];

void *FUN_580253(unsigned int size);
void FUN_4774b0();
void FUN_476550();
int FUN_4b02a0();
unsigned short FUN_44b820(int);
Pick_m3tf *FUN_496300(int);
char FUN_4957f0();
int FUN_495b20();
int FUN_4961f0();
float FUN_4af540();
int FUN_465eb0(int);
int sprintf(char *, const char *, ...);
float FUN_505360(int);
Name_m3tf *FUN_505390(int);

static __forceinline int Rand_m3tf()
{
    g_6a4e2c = (unsigned short)(g_6a4e2c * 0x5e5 + 0x29);
    return g_6a4e2c;
}

// NONMATCHING: the EXE walks the table with a pointer biased by 0x73 and keeps top in the dead cfg slot; block order of the setup
void FUN_47cf40(Cfg_m3tf *cfg, char resume)
{
    g_80fb28 = 0;
    if (!cfg)
        cfg = g_799d18->b11 < 0xf ? &g_64dff0 : &g_64e040;
    g_80fb0c = cfg;
    if (cfg->seed)
        g_6a4e2c = (unsigned short)cfg->seed;
    else
        g_6a4e2c = 0xa5de;
    if (cfg->f40)
    {
        g_64def0 = cfg->f40;
        g_64deec = cfg->f40 + 0x20;
    }
    else
    {
        g_64def0 = (int)g_5b3a3c;
        g_64deec = (int)g_5b3a30;
    }
    int n = cfg->count;
    g_80fb04 = n;
    g_80fb00 = (Racer_m3tf *)FUN_580253(n * sizeof(Racer_m3tf));
    g_80fb08 = 0;
    g_80fb09 = 0;
    FUN_4774b0();
    FUN_476550();
    Cfg_m3tf *c = g_80fb0c;
    int k = c->f1c + 1;
    g_680ad4 = k;
    g_680ad8 = 0x18 - k;
    int extra = 0;
    int dist;
    if (resume)
    {
        if (g_799d18)
            extra = g_799d18->w25e;
        dist = FUN_4b02a0() + extra;
    }
    else
        dist = FUN_44b820(c->f18);
    c = g_80fb0c;
    int lap = c->f18;
    g_803710 = dist;
    if (lap > 0)
        g_804388 = (short)(dist / lap);
    else
        g_804388 = -1;
    n = g_80fb04;
    float step = (float)c->f10 / (float)n;
    float start = (float)c->f14 + (float)extra;
    float sp = (float)(c->f8 - c->f4) / (float)(n - 1);
    float top = (float)c->f8;
    if (!resume)
        top = (float)c->f8;
    Stats_m3tf *st = c->stats;
    if (!st)
        st = &g_64defc;
    g_64df64 = st;
    float sstep = (st->f8 - st->fc) / (float)n;
    float sv = sstep + st->fc;
    int i = 0;
    if (n > 0)
    {
        float fdist = (float)dist;
        Racer_m3tf *r = g_80fb00;
        do
        {
            Pick_m3tf *pre = FUN_496300(i);
            if (pre)
            {
                r->b72 = pre->a;
                r->b73 = pre->b;
            }
            else
            {
                int ty = g_80fb0c->f24;
                r->b72 = g_64e090[ty].chars[(unsigned int)Rand_m3tf() % g_64e090[ty].n];
                if ((float)g_80fb0c->f28 > (float)Rand_m3tf() * 0.0015259022f)
                    r->b73 = 1;
                else
                {
                    int j = 0;
                    while (g_5b3c34[j].b < 0 || g_5b3c34[j].b != r->b72)
                        j++;
                    int row = g_5b3c34[j].a;
                    char cc;
                    do
                        cc = g_5b3a80[row][Rand_m3tf() & 7];
                    while (cc == 1);
                    r->b73 = cc;
                }
            }
            r->b70 = i;
            r->f4c = -1;
            r->f50 = 1;
            if (FUN_4957f0() && FUN_495b20() == 6)
                r->f98 = FUN_4961f0();
            else
                r->f98 = 0;
            r->f9c = 0;
            r->f40 = start;
            r->f3c = (unsigned short)(int)start;
            float d = fdist - start;
            r->f44 = d / (FUN_4af540() * top) * 1.0431494f;
            r->f0 = d / top * g_5b4478 * g_5b4474;
            r->f4 = sv;
            r->f28 = 0.0f;
            r->f24 = 0.0f;
            r->f34 = top;
            r->f38 = g_62806c;
            r->f54 = 1;
            r->f58 = 0;
            r->f6c = 0;
            r->f60 = 0;
            r->f64 = 0;
            r->f5c = 0;
            r->f68 = 0;
            r->b77 = i;
            r->b76 = 0xff;
            Stats_m3tf *s = g_64df64;
            float a2c = s->f2c;
            float a30 = s->f30;
            float sz = s->f24 * 3612.0f;
            r->f8 = (float)s->f1c * (g_62806c - a2c) + (float)Rand_m3tf() * ((float)s->f1c * a2c) * 1.5258789e-05f;
            r->fc = (float)Rand_m3tf() * sz * a30 * 1.5258789e-05f + (g_62806c - a30) * sz;
            r->f10 = (float)Rand_m3tf() * r->fc * 1.5258789e-05f;
            r->f8 *= 0.0033898305f;
            s = g_64df64;
            float sz2 = s->f28 * 3612.0f;
            r->f14 = (float)Rand_m3tf() * (s->f20 * a2c) * 1.5258789e-05f + s->f20 * (g_62806c - a2c);
            r->f18 = (float)Rand_m3tf() * sz2 * a30 * 1.5258789e-05f + (g_62806c - a30) * sz2;
            r->f1c = (float)Rand_m3tf() * r->f18 * 1.5258789e-05f;
            if (pre)
                r->f20 = (float)pre->w * 1.5259022e-05f;
            else
            {
                Range_m3tf *rg = g_80fb0c->range;
                if (rg)
                    r->f20 = (float)Rand_m3tf() * rg->span * 1.5258789e-05f + rg->base;
                else
                    r->f20 = (float)Rand_m3tf() * g_64def8 * 1.5258789e-05f + g_64def4;
                if (r->f20 > g_62806c)
                    r->f20 = g_62806c;
            }
            sprintf(r->name, g_5b4464, FUN_465eb0(0x3d7), i + 1);
            start += step;
            top -= sp;
            sv += sstep;
            i++;
            r++;
        } while (i < g_80fb04);
    }
    c = g_80fb0c;
    Entry_m3tf *e = c->list;
    if (e && e->kind >= 0)
    {
        do
        {
            Racer_m3tf *r = &g_80fb00[g_80fb04 - e->fc];
            char k = (char)e->kind;
            if (k == 0x1e)
                r->b72 = 0x1d;
            else
            {
                int j = 0;
                while (g_5b3c74[j].a < 0 || g_5b3c74[j].a != k)
                    j++;
                r->b72 = g_5b3c74[j].b;
            }
            for (int j = 0; j < 8; j++)
                if (g_5b3a80[e->kind][j] == e->f4)
                    break;
            r->b73 = (char)e->f4;
            if (e->f1c != 0.0f)
                r->f38 = e->f1c;
            c = g_80fb0c;
            if (c->fc)
            {
                float lsp = (float)(c->f8 - c->fc) / (float)(g_80fb04 - 1);
                r->f34 = (float)(e->fc - 1) * lsp + (float)c->fc;
                top = r->f34;
                if (e->f18)
                {
                    r->f40 = (float)e->f18;
                    r->f3c = (unsigned short)(int)r->f40;
                    float d = dist - r->f40;
                    r->f44 = d / (FUN_4af540() * r->f34) * 1.0431494f;
                }
                r->f0 = (float)(dist - r->f3c) / top * g_5b4478 * g_5b4474;
            }
            else if (e->f14)
            {
                top = (float)e->f14;
                if (!resume)
                    top = (float)e->f14;
                r->f34 = top;
                if (e->f18)
                {
                    r->f40 = (float)e->f18;
                    r->f3c = (unsigned short)(int)r->f40;
                    float d = dist - r->f40;
                    r->f44 = d / (FUN_4af540() * r->f34) * 1.0431494f;
                }
                r->f0 = (float)(dist - r->f3c) / top * g_5b4478 * g_5b4474;
            }
            else
            {
                if (e->f10)
                    r->f0 = (float)e->f10 * 0.0033898305f;
                if (e->f18)
                {
                    r->f40 = (float)e->f18;
                    r->f3c = (unsigned short)(int)r->f40;
                    float d = dist - r->f40;
                    r->f44 = d / (FUN_4af540() * r->f34) * 1.0431494f;
                }
            }
            if (e->f20 != 0.0f)
                r->f4 = e->f20;
            int lane = e->lane;
            if (lane >= 0 && lane < 6)
            {
                r->b76 = lane;
                r->f60 = 1;
                g_80fb28 = 1;
                Range_m3tf *rg = e->range;
                if (rg)
                {
                    r->f20 = (float)Rand_m3tf() * rg->span * 1.5258789e-05f + rg->base;
                    if (r->f20 > g_62806c)
                        r->f20 = g_62806c;
                }
                else
                    r->f20 = FUN_505360(r->b76);
                *(Name_m3tf *)r->name = *FUN_505390(r->b76);
                c = g_80fb0c;
            }
            e++;
        } while (e->kind >= 0);
    }
    int on1 = c && (c->flags & 8);
    int on2 = c && (c->flags & 0x10);
    if (!on1 && !on2)
        g_80fb08 = 1;
}
