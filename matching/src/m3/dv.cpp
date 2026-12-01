// Game functions of the m3 share (hundred-and-twenty-sixth batch).
#include "matching.h"

struct Vec3_m3dv
{
    float x, y, z;
};

struct Seg_m3dv
{
    char pad0[0x18];
    Vec3_m3dv start;
    Vec3_m3dv end;
    char pad30[0x10];
};

struct Dir_m3dv
{
    char pad0[0x18];
    Vec3_m3dv start;
    Vec3_m3dv end;
};

struct Key_m3dv
{
    int sel;
    int node;
    short lap;
};

struct Level_m3dv
{
    char pad0[0x14];
    int *info;
};

extern Seg_m3dv *g_780110[];
extern Dir_m3dv *g_780120[];
extern Level_m3dv *g_7d3188;
int FUN_44f0f0(int, short);
int FUN_44ddc0(int, short);
void FUN_43d920(int *a, int *b, Key_m3dv *key, int);
void FUN_40f180(Vec3_m3dv *, Vec3_m3dv *, float, Vec3_m3dv *, float);
void FUN_40ef00(Vec3_m3dv *);

struct Path_5209a0
{
    float t;
    short lap;
    char pad6[6];
    int node;

    void FUN_5209a0(Vec3_m3dv *pos, Vec3_m3dv *dir);
};

// NONMATCHING: stack layout: the EXE frame has 4 more bytes (key struct probably 0x10) but VC then reorders our locals
void Path_5209a0::FUN_5209a0(Vec3_m3dv *pos, Vec3_m3dv *dir)
{
    float u = t;
    int a;
    int b;
    Key_m3dv key;
    Vec3_m3dv p1;
    Vec3_m3dv p2;
    key.sel = 0;
    key.node = node;
    key.lap = lap;
    if (node)
        key.sel = 1;
    if (!g_780110[key.sel])
    {
        pos->x = 0.0f;
        pos->y = 0.0f;
        pos->z = 0.0f;
        if (dir)
        {
            dir->x = 0.0f;
            dir->y = 1.0f;
            dir->z = 0.0f;
        }
        return;
    }
    int piece = -1;
    if (FUN_44f0f0(*g_7d3188->info, key.lap))
    {
        if (t > 0.5f)
        {
            piece = FUN_44ddc0(*g_7d3188->info, key.lap);
            u = t * 2.0f - 1.0f;
        }
        else
            u = t * 2.0f;
    }
    FUN_43d920(&a, &b, &key, piece);
    p1.x = g_780110[key.sel][a].end.x;
    p1.y = g_780110[key.sel][a].end.y;
    p1.z = g_780110[key.sel][a].end.z;
    p2.x = g_780110[key.sel][b].start.x;
    p2.y = g_780110[key.sel][b].start.y;
    p2.z = g_780110[key.sel][b].start.z;
    FUN_40f180(pos, &p2, u, &p1, 1.0f - u);
    if (dir)
    {
        p1.x = g_780120[key.sel][a].end.x;
        p1.y = g_780120[key.sel][a].end.y;
        p1.z = g_780120[key.sel][a].end.z;
        p2.x = g_780120[key.sel][b].start.x;
        p2.y = g_780120[key.sel][b].start.y;
        p2.z = g_780120[key.sel][b].start.z;
        FUN_40f180(dir, &p2, u, &p1, 1.0f - u);
        FUN_40ef00(dir);
    }
}
KEEP_METHOD(void, Path_5209a0, FUN_5209a0, (Vec3_m3dv *, Vec3_m3dv *))
