// Game functions of the m3 share (online grid placement).
#include "matching.h"

struct Vec3_m3hj
{
    float x, y, z;
};

struct __declspec(align(16)) Mat_m3hj
{
    Vec3_m3hj r0;
    float w0;
    Vec3_m3hj r1;
    float w1;
    Vec3_m3hj r2;
    float w2;
};

struct Key_m3hj
{
    int a;
    int b;
    short id;
};

struct Info_m3hj
{
    char pad0[0x24];
    Vec3_m3hj c0;
    Vec3_m3hj c1;
    Vec3_m3hj c2;
    Vec3_m3hj c3;
    char pad54[0x60 - 0x54];
};

struct Place_m3hj
{
    Vec3_m3hj pos;
    Vec3_m3hj rot;
    int f18;
    int f1c;
    int f20;
    int f24;
};

extern int g_5ea1f0[];

void FUN_40f050(Vec3_m3hj *out, const Vec3_m3hj *v, float s);
void FUN_40ef10(Vec3_m3hj *a, const Vec3_m3hj *b);
void FUN_43e570(Info_m3hj *out, Key_m3hj *key, int flags);
void FUN_40f180(Vec3_m3hj *out, const Vec3_m3hj *a, float ta, const Vec3_m3hj *b, float tb);
void FUN_40efa0(Vec3_m3hj *out, const Vec3_m3hj *a, const Vec3_m3hj *b);
float FUN_40eeb0(Vec3_m3hj *v);
void FUN_40eff0(Vec3_m3hj *out, const Vec3_m3hj *a, const Vec3_m3hj *b);
void FUN_449640(Vec3_m3hj *out, Mat_m3hj *m);

struct Grid_m3hj
{
    char pad0[4];
    short id;
    char pad6[0x10 - 6];
    int slot;
    char pad14[0x1c - 0x14];
    int busy;

    void FUN_520c30(Vec3_m3hj *pos, Vec3_m3hj *dir);
    void FUN_520e60(Place_m3hj *out);
};

// NONMATCHING: stack layout of the vector locals differs (EXE: pos at +0x18, axes at +0x24, matrix at +0xa0) and the EXE keeps &out->rot in ebx instead of a zero register
void Grid_m3hj::FUN_520e60(Place_m3hj *out)
{
    Vec3_m3hj pos;
    Vec3_m3hj ax[3];
    Key_m3hj key;
    Vec3_m3hj back, front, left, right;
    Vec3_m3hj dir;
    Vec3_m3hj step;
    Mat_m3hj m;
    Info_m3hj info;
    FUN_520c30(&pos, &dir);
    FUN_40f050(&step, &dir, 0.6f);
    FUN_40ef10(&pos, &step);
    key.a = 0;
    key.b = 0;
    key.id = id;
    FUN_43e570(&info, &key, -1);
    FUN_40f180(&back, &info.c0, 0.5f, &info.c2, 0.5f);
    FUN_40f180(&front, &info.c1, 0.5f, &info.c3, 0.5f);
    FUN_40f180(&left, &info.c0, 0.5f, &info.c1, 0.5f);
    FUN_40f180(&right, &info.c2, 0.5f, &info.c3, 0.5f);
    FUN_40efa0(&ax[0], &front, &back);
    FUN_40efa0(&ax[2], &right, &left);
    FUN_40eeb0(&ax[0]);
    FUN_40eeb0(&ax[2]);
    FUN_40eff0(&ax[1], &ax[2], &ax[0]);
    m.r0.x = ax[0].x;
    m.r0.y = ax[0].y;
    m.r0.z = ax[0].z;
    m.r1.x = ax[1].x;
    m.r1.y = ax[1].y;
    m.r1.z = ax[1].z;
    m.r2.x = ax[2].x;
    m.r2.y = ax[2].y;
    m.r2.z = ax[2].z;
    FUN_449640(&out->rot, &m);
    switch (slot)
    {
    case 2:
    case 3:
        out->f24 = 20;
        out->f1c = 6;
        out->f18 = g_5ea1f0[slot];
        out->f20 = 5;
        out->pos = pos;
        break;
    case 4:
        out->f24 = 20;
        out->f1c = 7;
        out->f18 = g_5ea1f0[slot];
        out->f20 = 6;
        out->pos = pos;
        break;
    case 6:
        out->f24 = 20;
        out->f1c = 11;
        out->f18 = g_5ea1f0[slot];
        out->f20 = 9;
        out->pos = pos;
        break;
    case 7:
        out->f24 = 0;
        out->f1c = 10;
        out->f18 = g_5ea1f0[slot];
        out->f20 = 8;
        out->pos = pos;
        break;
    case 5:
    case 8:
        out->f24 = 0;
        out->f1c = 2;
        out->f18 = g_5ea1f0[slot];
        out->pos = pos;
        out->f20 = 1;
        break;
    case 9:
        out->f24 = 0;
        out->f1c = 13;
        out->f18 = g_5ea1f0[slot];
        out->pos = pos;
        out->f20 = 11;
        out->rot.z = 0.0f;
        out->rot.y = 0.0f;
        out->rot.x = 0.0f;
        break;
    case 10:
    case 14:
        out->f24 = 0;
        out->f1c = 14;
        out->f18 = g_5ea1f0[slot];
        out->f20 = 12;
        out->pos = pos;
        break;
    default:
        out->f24 = 20;
        out->f1c = 2;
        out->f18 = g_5ea1f0[slot];
        out->pos = pos;
        out->f20 = 1;
        break;
    }
    busy = 0;
}
KEEP_METHOD(void, Grid_m3hj, FUN_520e60, (Place_m3hj *))

struct Grid2_m3hj
{
    float t;
    short id;
    char pad6[0xc - 6];
    int z;

    void FUN_520c30(Vec3_m3hj *pos, Vec3_m3hj *dir);
};

struct Item_m3hj
{
    char pad0[0x24];
    unsigned char steps;
    char pad25;
    unsigned short base;
};

struct Spawn_m3hj
{
    Vec3_m3hj pos;
    Vec3_m3hj rot;
    int f18;
    int f1c;
    int f20;
    int f24;
};

struct Track_m3hj
{
    char pad0[0x14];
    int *course;
};

extern Track_m3hj *g_7d3188;
extern unsigned char g_79fb68[];
extern const float g_62806c;

int FUN_44f0f0(int, unsigned short);
Spawn_m3hj *FUN_4f03e0(int);
void FUN_4f0d70(int, int);

// NONMATCHING: written, not compared in detail yet (shares the placement block with FUN_520e60)
void __stdcall FUN_50d600(Item_m3hj *it, int count)
{
    Grid2_m3hj g;
    g.z = 0;
    int split = FUN_44f0f0(*g_7d3188->course, it->base);
    int passes = 1;
    if (split)
        passes = 2;
    for (int pass = 0; pass < passes; pass++)
    {
        for (int j = 0; j < count; j++)
        {
            int base;
            if (count > 1)
                base = (short)it->base - count / 2 + j;
            else
                base = (short)it->base;
            float step = g_62806c / (float)it->steps;
            for (int k = 0; k < it->steps + 1; k++)
            {
                float t = (float)k * step;
                g.t = t;
                g.z = 0;
                g.id = (short)base;
                if (split)
                {
                    if (pass == 0)
                        g.t = t * 0.5f;
                    else
                    {
                        g.t = (t + g_62806c) * 0.5f;
                        if (k == 0)
                            g.t += 0.001f;
                    }
                }
                Vec3_m3hj pos, dir, stp;
                g.FUN_520c30(&pos, &dir);
                FUN_40f050(&stp, &dir, 0.6f);
                FUN_40ef10(&pos, &stp);
                Key_m3hj key;
                key.id = g.id;
                key.a = 0;
                key.b = 0;
                Info_m3hj info;
                FUN_43e570(&info, &key, -1);
                Vec3_m3hj back, front, left, right, fwd, side, up;
                FUN_40f180(&back, &info.c0, 0.5f, &info.c2, 0.5f);
                FUN_40f180(&front, &info.c1, 0.5f, &info.c3, 0.5f);
                FUN_40f180(&left, &info.c0, 0.5f, &info.c1, 0.5f);
                FUN_40f180(&right, &info.c2, 0.5f, &info.c3, 0.5f);
                FUN_40efa0(&fwd, &front, &back);
                FUN_40efa0(&side, &right, &left);
                FUN_40eeb0(&fwd);
                FUN_40eeb0(&side);
                FUN_40eff0(&up, &side, &fwd);
                Mat_m3hj m;
                m.r2.z = side.z;
                m.r0.x = fwd.x;
                m.r0.y = fwd.y;
                m.r0.z = fwd.z;
                m.r1.x = up.x;
                m.r1.y = up.y;
                m.r1.z = up.z;
                m.r2.x = side.x;
                m.r2.y = side.y;
                Vec3_m3hj rot;
                FUN_449640(&rot, &m);
                for (int s = 0; s < 0xfa; s++)
                {
                    if (g_79fb68[s] & 3)
                        continue;
                    Spawn_m3hj *sp = FUN_4f03e0(0);
                    if (!sp)
                        continue;
                    sp += s;
                    sp->f24 = 0x14;
                    sp->f1c = 2;
                    sp->f18 = 6;
                    sp->f20 = 1;
                    sp->pos = pos;
                    sp->rot = rot;
                    FUN_4f0d70(s, 0);
                    s = 0xfa;
                }
            }
        }
    }
}
KEEP_FUNCTION(FUN_50d600)
