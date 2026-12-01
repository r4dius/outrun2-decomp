#include "matching.h"

struct Vec3_40f480
{
    float x, y, z;
};

struct Key_43e790
{
    int block;
    int f4;
    short line;
    short pad;
    int fc;
};

struct Info_43e790
{
    int f0;
    int f4;
    Vec3_40f480 pos;
    char pad14[0x64 - 0x14];
};

struct Gate_44a520
{
    short line;
    short pad2;
    Vec3_40f480 a;
    short line2;
    short pad12;
    Vec3_40f480 b;
    float inv_len;
    Vec3_40f480 dir;
};

void FUN_43e570(Info_43e790 *out, Key_43e790 *key, int flags);
void *FUN_44bea0();
void FUN_409f90(void *);
void FUN_40a7d0(Vec3_40f480 *out, const Vec3_40f480 *v);
void FUN_40a010();
float FUN_40f140(const Vec3_40f480 *a, const Vec3_40f480 *b);
void FUN_40efa0(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *b);
float FUN_40eeb0(Vec3_40f480 *v);

void FUN_44a520(Gate_44a520 *g)
{
    Key_43e790 key;
    Info_43e790 info;
    key.block = 0;
    key.f4 = 0;
    key.line = g->line;
    FUN_43e570(&info, &key, -1);
    FUN_409f90(FUN_44bea0());
    g->a = info.pos;
    FUN_40a7d0(&g->a, &g->a);
    if (g->line == g->line2)
    {
        g->b = g->a;
        g->inv_len = 3.4028235e+38f;
        g->dir.z = 0.0f;
        g->dir.y = 0.0f;
        g->dir.x = 0.0f;
    }
    else
    {
        key.line = g->line2;
        FUN_43e570(&info, &key, -1);
        g->b = info.pos;
        FUN_40a7d0(&g->b, &g->b);
        g->inv_len = 1.0f / FUN_40f140(&g->a, &g->b);
        FUN_40efa0(&g->dir, &g->a, &g->b);
        FUN_40eeb0(&g->dir);
    }
    FUN_40a010();
}

int FUN_406780(unsigned int h, int mask);
void FUN_4044f0(int i, int a, int b, int c, unsigned int flags);
float FUN_4162b0(int i);
void FUN_4056d0(int id, float v, int a, int b);
void FUN_404540();

void FUN_452080(int id, float v)
{
    if (FUN_406780(id, 1) > 1)
    {
        if (v >= 0.9f)
        {
            FUN_4044f0(0, 0, 0, 0, 0xf);
            FUN_4044f0(1, 1, 0, 0, 8);
            FUN_4056d0(id, FUN_4162b0(0), 0, -1);
            FUN_4044f0(0, 0, 0, 0, 0);
            FUN_4044f0(1, 1, 0, 8, 7);
            FUN_4056d0(id, v, 0, -1);
        }
        else
        {
            FUN_4044f0(0, 1, 0, 8, 7);
            FUN_4044f0(1, 1, 0, 8, 7);
            FUN_4056d0(id, v, 0, -1);
        }
    }
    else
    {
        if (v >= 0.9f)
        {
            FUN_4044f0(0, 0, 0, 0, 0xf);
            FUN_4044f0(1, 0, 0, 0, 0xf);
            FUN_4056d0(id, FUN_4162b0(0), 0, -1);
        }
        else
        {
            FUN_4044f0(0, 1, 0, 8, 7);
            FUN_4044f0(1, 1, 0, 8, 7);
            FUN_4056d0(id, v, 0, -1);
        }
    }
    FUN_404540();
}


float FUN_449390(float x);
extern const float g_599438;

float FUN_46f2f0(float v)
{
    float a = FUN_449390(v);
    if (a > 2000.0f)
        return 0.0f;
    float s = 0.0f > v ? -1.0f : 1.0f;
    return (2000.0f - a) * g_599438 * s;
}

void FUN_409f30();
void FUN_40a410(float angle);
void FUN_40a3e0(float angle);
void FUN_40a820(Vec3_40f480 *out, const Vec3_40f480 *v);
void FUN_40f050(Vec3_40f480 *out, const Vec3_40f480 *v, float s);

void FUN_46d060(const float *ang, float s, Vec3_40f480 *out)
{
    Vec3_40f480 v;
    v.y = 0.0f;
    v.x = 0.0f;
    v.z = -1.0f;
    FUN_409f30();
    FUN_40a410(ang[1]);
    FUN_40a3e0(ang[0]);
    FUN_40a820(&v, &v);
    FUN_40a010();
    FUN_40f050(out, &v, s);
}

struct Tail_44f980
{
    char *base;
    int type;
};

struct Load_44f980
{
    int used;
    int state;
    void *file;
    int fc;
    const char *name;
    Tail_44f980 *tail;
    int pad18;
    int size;
    int mode;
    char *buf;
    int pad28;
    int type;
};

extern Load_44f980 g_7d34d0[];
extern Load_44f980 g_7d3650[];
extern char g_5a4584[];
extern char g_5a457c[];
void FUN_440d90(...);
void *FUN_4239c0(const char *, const char *);
int FUN_423f10(void *);
int FUN_423cf0(void *, int, int, void *, int);
int FUN_423e30(void *, int);
void FUN_423bd0(void *);
void FUN_440d10(int);
void FUN_440d50(int);
void *FUN_580253(unsigned int);
int FUN_440d30();
int FUN_440d70();

void FUN_44f980(Load_44f980 *l)
{
    FUN_440d90(l->name);
    switch (l->state)
    {
    case 0:
        if (l->mode == 1)
        {
            l->file = FUN_4239c0(l->name, g_5a4584);
            if (!l->file)
                break;
            l->size = FUN_423f10(l->file);
        }
        else
        {
            l->file = FUN_4239c0(l->name, g_5a457c);
            if (!l->file)
                break;
            l->fc = FUN_423cf0(&l->size, 4, 0, l->file, 0);
        }
        l->state = 1;
    case 1:
        if (l->mode != 1 && !FUN_423e30(l->file, l->fc))
            break;
        if (!l->buf)
        {
            FUN_440d90(l->name);
            if (l->type == 2 || l->type == 3)
                FUN_440d10(1);
            else
                FUN_440d10(0);
            if (l->type == 7 || l->type == 1 || l->type == 5 || l->type == 4 || l->type == 9 || l->type == 3)
                FUN_440d50(1);
            else
                FUN_440d50(0);
            char *p = (char *)FUN_580253(l->size + 8);
            Tail_44f980 *t = (Tail_44f980 *)(p + l->size);
            t->base = p;
            t->type = l->type;
            l->tail = t;
            FUN_440d30();
            FUN_440d70();
            l->buf = l->tail->base;
        }
        l->fc = FUN_423cf0(l->buf, l->size, 0, l->file, 0);
        l->state = 2;
    case 2:
        if (!FUN_423e30(l->file, l->fc))
            break;
        FUN_440d90();
        FUN_423bd0(l->file);
        l->file = 0;
        l->state = 4;
        break;
    }
    FUN_440d90(0);
}

// NONMATCHING: our build rotates the scan loop, the EXE tests at the top and jumps back (0.77)
int FUN_44fb20()
{
    for (Load_44f980 *l = g_7d34d0; l < g_7d3650; l++)
    {
        if (l && l->used && l->state >= 0 && l->state <= 2)
        {
            FUN_44f980(l);
            break;
        }
    }
    return 0;
}

