#include "matching.h"

struct Vec3_40f480
{
    float x, y, z;
};

struct Pos_4a3f80;

struct Car_457480
{
    char pad0[0x14];
    Vec3_40f480 pos;
    char pad20[0x5c - 0x20];
    char path_pos[0x260 - 0x5c];
    unsigned short gear;
};

struct Track_457480
{
    char pad0[0x18];
    Vec3_40f480 up;
    Vec3_40f480 a0;
    Vec3_40f480 a1;
    Vec3_40f480 b0;
    Vec3_40f480 b1;
    char pad54[0x64 - 0x54];
};

struct Lap_7de480
{
    float progress;
    char pad4[0x6c - 4];
};

extern char *g_799d18;
extern unsigned char g_7dd138;
extern Lap_7de480 g_7de480[];

int FUN_43e3b0(char *, Pos_4a3f80 *, int);
void FUN_40efa0(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *b);
void FUN_40eff0(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *b);
float FUN_40efd0(const Vec3_40f480 *a, const Vec3_40f480 *b);
float FUN_40f0e0(const Vec3_40f480 *v);

// NONMATCHING: matches except one store order once FUN_40efa0/40eff0/40efd0/40f0e0 are built without /GL (0.989)
float FUN_457480(Car_457480 *car)
{
    Track_457480 t;
    if (FUN_43e3b0((char *)&t, (Pos_4a3f80 *)car->path_pos, -1))
    {
        Vec3_40f480 d0, d1, n0, n1, e0, e1;
        FUN_40efa0(&d0, &t.a1, &t.a0);
        FUN_40efa0(&d1, &t.b1, &t.b0);
        FUN_40eff0(&n0, &d0, &t.up);
        FUN_40eff0(&n1, &t.up, &d1);
        FUN_40efa0(&e0, &car->pos, &t.a0);
        FUN_40efa0(&e1, &car->pos, &t.b0);
        float l0 = FUN_40f0e0(&n0);
        float l1 = FUN_40f0e0(&n1);
        float s0 = FUN_40efd0(&e0, &n0) / l0;
        float s1 = FUN_40efd0(&e1, &n1) / l1;
        s1 = s1 / (s0 + s1);
        return s1 + car->gear;
    }
    return 0.0f;
}

void FUN_457770()
{
    g_7de480[g_7dd138].progress = FUN_457480((Car_457480 *)g_799d18);
}

KEEP_FUNCTION(FUN_457770)
