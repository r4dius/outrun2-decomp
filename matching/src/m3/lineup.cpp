// Mission item lineup drawing (FUN_50dbe0) and its floating number sprites (FUN_50c1a0).
#include "matching.h"
#include <stdlib.h>
#include <math.h>

struct Vec3_m3lu
{
    float x, y, z;
};

struct Car_m3lu
{
    char pad0[0x14];
    Vec3_m3lu pos;
    char pad20[0x5c - 0x20];
    char key[8];
    short dist;
};

struct Obj_m3lu
{
    char pad0[0x7660];
    Car_m3lu *car;

    float FUN_4fb280(int, int, int *, int);
};

struct Info_m3lu
{
    int id;
    int kind;
};

struct Ent_m3lu
{
    char pad0[0x58];
    Info_m3lu *info;
};

struct Item_m3lu
{
    int vals[8];
    int mode;
    unsigned char steps;
    char pad25;
    short base;
};

struct Cam_m3lu
{
    char pad0[0x140];
    float m140;
    char pad144[0x150 - 0x144];
    float m150;
    char pad154[0x160 - 0x154];
    float m160;
};

struct Path_m3lu
{
    float u;
    int seg;

    void FUN_520bd0(Vec3_m3lu *pos, int);
};

struct Track_m3lu
{
    char pad0[0x14];
    int *course;
};

extern Track_m3lu *g_7d3188;
extern Cam_m3lu *g_79f574;
extern int g_5e5c08[];
extern int g_5e5c38[];
extern int g_5e5c8c[];
extern int g_5e5c20[];
extern int g_5e5cf8[];
extern int g_5e5d20[];
extern float g_5e5ca8[];
extern float g_5e5ccc[];
extern const float g_62806c;
extern const float g_62813c;
extern const float g_5a91bc;

int FUN_44f0f0(int, unsigned short);
void *FUN_44bed0(int);
void FUN_409f90(void *);
void FUN_40a840(Vec3_m3lu *, Vec3_m3lu *);
void FUN_40a010();
int FUN_479a70(Vec3_m3lu *, void *, int, int);
int FUN_44ddc0_s(int, unsigned short);
void FUN_43d920(int *, int *, void *, int);
void FUN_43d1d0(int, int, Vec3_m3lu *, Vec3_m3lu *, Vec3_m3lu *, Vec3_m3lu *);
void FUN_424940(int);
void FUN_40ef00(Vec3_m3lu *);
float FUN_40f140(const Vec3_m3lu *, const Vec3_m3lu *);
void FUN_40f050(Vec3_m3lu *out, const Vec3_m3lu *v, float s);
void FUN_40ef10(Vec3_m3lu *a, const Vec3_m3lu *b);
void FUN_40ef40(Vec3_m3lu *out, const Vec3_m3lu *a, const Vec3_m3lu *b);
void FUN_40efa0(Vec3_m3lu *out, const Vec3_m3lu *a, const Vec3_m3lu *b);
void FUN_4295d0(int id, Vec3_m3lu *pos, int, int, float, int, float, int, float);

struct Lineup_m3lu
{
    char pad0[4];
    Obj_m3lu *obj;
    char pad8[0x1204 - 8];
    int frame;

    int FUN_50bfd0(int n, int k);
    void FUN_50c1a0(Vec3_m3lu *pos, Vec3_m3lu *dir, int side, int v, int a5, float size, int sign, int box);
    void FUN_50dbe0(Ent_m3lu *e, Item_m3lu *it, int count);
};

// NONMATCHING: written, not compared in detail yet
int Lineup_m3lu::FUN_50bfd0(int n, int k)
{
    Car_m3lu *c = obj->car;
    int seg = -1;
    int a, b;
    Vec3_m3lu d, p, q, r;
    if (FUN_44f0f0(*g_7d3188->course, c->dist))
    {
        FUN_409f90(FUN_44bed0(0));
        FUN_40a840(&p, &obj->car->pos);
        FUN_40a010();
        if (!FUN_479a70(&p, obj->car->key, 0, 3))
            seg = FUN_44ddc0_s(*g_7d3188->course, obj->car->dist);
    }
    FUN_43d920(&a, &b, c->key, seg);
    FUN_43d1d0(a, 0, &d, &d, &d, &q);
    FUN_43d1d0(b, 0, &d, &d, &r, &d);
    FUN_40efa0(&d, &r, &q);
    float t = ((c->pos.z - q.z) * d.z + (c->pos.y - q.y) * d.y + (c->pos.x - q.x) * d.x) / (d.z * d.z + d.y * d.y + d.x * d.x);
    float inv = g_62806c / (float)n;
    if (t > (float)k * inv && (float)(k + 1) * inv > t)
        return 1;
    FUN_424940(0xd4);
    return 0;
}

// NONMATCHING: written, not compared in detail yet
void Lineup_m3lu::FUN_50c1a0(Vec3_m3lu *pos, Vec3_m3lu *dir, int side, int v, int a5, float size, int sign, int box)
{
    Vec3_m3lu off, at;
    int digit[3];
    off.x = 0.0f;
    off.y = 0.0f;
    off.z = 0.0f;
    float w = size * 1.25f;
    int n = abs(v);
    int count;
    if (n >= 100)
    {
        digit[0] = n / 100;
        digit[1] = (n - digit[0] * 100) / 10;
        digit[2] = n - (digit[0] * 10 + digit[1]) * 10;
        count = 3;
    }
    else if (n >= 10)
    {
        digit[0] = n / 10;
        digit[1] = n - digit[0] * 10;
        count = 2;
    }
    else
    {
        digit[0] = n;
        count = 1;
    }
    Car_m3lu *car = obj->car;
    if (car)
    {
        float f = FUN_40f140(pos, &car->pos);
        float grow = 0.0f;
        if (f > 125.0f)
        {
            float shift = 0.0f;
            f = (f - 125.0f) * 0.01f;
            if (f > g_62806c)
                f = g_62806c;
            int len = sign ? count + 1 : count;
            if (side == 1)
                shift = (float)len * f * (-1.5f);
            else if (side == 2)
                shift = (float)len * f * 1.5f;
            FUN_40f050(&off, dir, shift);
            FUN_40ef10(pos, &off);
            grow = f * 2.0f;
            if (2.6f > size)
                grow *= 0.5f;
            pos->y += grow;
        }
        w = (grow + g_62806c) * w;
    }
    float total = (float)count * w;
    if (sign)
        total += w;
    float half = total * 0.5f;
    int start = 0;
    if (box)
    {
        FUN_40f050(&off, dir, half - total * 0.25f);
        start = 1;
        FUN_40efa0(&at, pos, &off);
        at.y += 0.5f;
        FUN_4295d0(0x460019, &at, -1, 0, (float)a5, 0, size + 0.7853982f, start, 0.5f);
    }
    for (int i = 0; i < count; i++)
    {
        FUN_40f050(&off, dir, (float)(i + start) * w - half);
        FUN_40ef40(&at, pos, &off);
        at.y += 0.5f;
        int id = v < 0 ? g_5e5cf8[digit[i]] : g_5e5d20[digit[i]];
        FUN_4295d0(id, &at, -1, 0, (float)a5, 0, size, 1, 0.5f);
    }
    if (!box && sign)
    {
        FUN_40f050(&off, dir, half - total * 0.25f);
        FUN_40efa0(&at, pos, &off);
        at.y += 0.5f;
        FUN_4295d0(0x46000e, &at, -1, 0, (float)a5, 0, size, 1, 0.5f);
    }
}

static int Big_m3lu(Item_m3lu *it, int count, int col)
{
    return it->vals[col] < -9 || abs(it->vals[col]) > 99 || it->vals[count + col] < -9 || abs(it->vals[count + col]) > 99;
}

// NONMATCHING: written, not compared in detail yet
void Lineup_m3lu::FUN_50dbe0(Ent_m3lu *e, Item_m3lu *it, int count)
{
    Car_m3lu *me = obj->car;
    short d = it->base;
    if (d < me->dist - 2 || d >= me->dist + 50)
        return;
    Info_m3lu *info = e->info;
    int split = FUN_44f0f0(*g_7d3188->course, d);
    int passes = 1;
    if (split)
        passes = 2;
    int out[2];
    out[0] = 0;
    out[1] = 0;
    obj->FUN_4fb280(it->base, 0, out, 0);
    Vec3_m3lu fwd;
    fwd.x = g_79f574->m140;
    fwd.y = g_79f574->m150;
    fwd.z = g_79f574->m160;
    FUN_40ef00(&fwd);
    int rows = it->steps / count;
    float inv = g_62806c / (float)rows;
    for (int pass = 0; pass < passes; pass++)
    {
        for (int row = 0; row < rows; row++)
        {
            float x = (float)row * inv + inv * 0.5f;
            for (int col = 0; col < count; col++)
            {
                int v = it->vals[row * count + col];
                float u = x;
                if (0.5f > u)
                    u -= inv * g_62813c;
                else if (u > 0.5f)
                    u = inv * g_62813c + u;
                if (0.0f > u)
                    u = 0.0f;
                else if (u > g_62806c)
                    u = g_62806c;
                Path_m3lu p;
                p.seg = it->base;
                if (split)
                {
                    if (pass)
                        u += g_62806c;
                    u *= 0.5f;
                }
                p.u = u;
                Vec3_m3lu pos, step;
                p.FUN_520bd0(&pos, 0);
                FUN_40f050(&step, &fwd, g_5e5ca8[(count - 1) * 3 + col]);
                FUN_40ef10(&pos, &step);
                pos.y += 2.5f;
                if (it->mode == 1 || info->kind == 4 || info->kind == 0 || info->kind == 1 || info->kind == 3)
                    pos.y = (float)(sin((double)frame * g_5a91bc * 3.1415927f) + pos.y);
                pos.y += g_5e5ccc[(count - 1) * 3 + col];
                int side = 0;
                if (it->mode == 1)
                    side = row + 1;
                float size;
                switch (info->kind)
                {
                case 0:
                    FUN_4295d0(g_5e5c08[v], &pos, -1, 0, 1.5f, 0, 0.0f, 1, 0.2f);
                    break;
                case 1:
                    FUN_4295d0(g_5e5c38[v], &pos, -1, 0, 1.5f, 0, 0.0f, 1, 0.2f);
                    break;
                case 2:
                    if (it->mode == 1)
                        FUN_4295d0(g_5e5c8c[v], &pos, -1, 0, 1.5f, 0, 0.0f, 1, 0.2f);
                    break;
                case 3:
                    if (it->mode && v >= 0)
                    {
                        size = 3.0f;
                        if (it->mode == 1 && Big_m3lu(it, count, col))
                            size = 2.5f;
                        FUN_50c1a0(&pos, &fwd, side, v, 0, size, 0, 0);
                    }
                    else
                    {
                        if (!it->mode)
                            pos.y += 3.0f;
                        size = 3.0f;
                        if (it->mode == 1 && Big_m3lu(it, count, col))
                            size = 2.5f;
                        FUN_50c1a0(&pos, &fwd, side, v, 0, size, 1, 0);
                    }
                    break;
                case 4:
                    if (!it->mode)
                    {
                        if (v < 5)
                            FUN_4295d0(g_5e5c20[v], &pos, -1, 0, 1.3f, 0, 0.0f, 1, 0.2f);
                    }
                    else
                        FUN_50c1a0(&pos, &fwd, side, v, 0, 3.5f, 0, 0);
                    break;
                case 5:
                    if (it->mode == 1)
                    {
                        size = 3.0f;
                        if (it->vals[col] > 99 || it->vals[col + count] > 99)
                            size = 2.5f;
                        FUN_50c1a0(&pos, &fwd, side, v, 0, size, 0, 0);
                    }
                    break;
                case 6:
                    if (it->mode == 1)
                        FUN_50c1a0(&pos, &fwd, side, v, 0, 3.0f, 0, 0);
                    break;
                }
            }
        }
    }
}
KEEP_METHOD(int, Lineup_m3lu, FUN_50bfd0, (int, int))
KEEP_METHOD(void, Lineup_m3lu, FUN_50dbe0, (Ent_m3lu *, Item_m3lu *, int))
KEEP_METHOD(void, Lineup_m3lu, FUN_50c1a0, (Vec3_m3lu *, Vec3_m3lu *, int, int, int, float, int, int))
