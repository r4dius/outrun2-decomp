// Game functions of the m3 share (seventy-eighth batch).
#include "matching.h"
#include <string.h>

struct Vec3_m3bz
{
    float x, y, z;
};

struct Entry_m3bz
{
    Vec3_m3bz pos;
    Vec3_m3bz rot;
    int kind;
    int f1c;
    int type;
    int f24;
};

struct Range_m3bz
{
    int first;
    int f4;
};

struct Info_m3bz
{
    int a;
    int b;
};

struct Obj_m3bz
{
    char pad0[0x40];
    Vec3_m3bz pos;
    int f4c;
    float scale;
    char pad54[4];
    int hi;
    int kind;
    int f60;
    int f64;
    Vec3_m3bz rot;
    char pad74[8];
    int f7c;
};

extern Entry_m3bz **g_84d6cc[];
extern Range_m3bz g_5da050[];
extern unsigned int g_5da2a0[];
extern Info_m3bz g_5da0a8[];
int FUN_440b80();
Obj_m3bz *FUN_440a60(unsigned int size, int kind);
void *FUN_44bea0();
void *FUN_44bec0();
void FUN_409f90(void *);
void FUN_40a2d0(const Vec3_m3bz *);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
void FUN_40a250(const Vec3_m3bz *);
void FUN_449640(const Vec3_m3bz *, int);
void FUN_40a020();
void FUN_40a0d0(Obj_m3bz *);
void FUN_40a010();

Obj_m3bz *FUN_4f0660()
{
    int k = FUN_440b80();
    int hi = k >= 0x11a;
    Entry_m3bz **t = g_84d6cc[hi];
    Entry_m3bz *base;
    if (!t)
        base = 0;
    else
        base = *t;
    Entry_m3bz *e = base + (k - g_5da050[hi].first);
    Obj_m3bz *obj;
    if (hi == 0)
        obj = FUN_440a60(g_5da2a0[e->type], 7);
    else
        obj = FUN_440a60(g_5da2a0[e->type], 2);
    memset(obj, 0, g_5da2a0[e->type]);
    obj->hi = hi;
    obj->pos = e->pos;
    obj->rot = e->rot;
    obj->scale = 1.0f;
    if (e->type == 2)
        obj->f7c = e->f24;
    if (e->kind != 3 && e->kind != 0x3e)
    {
        FUN_409f90(hi == 0 ? FUN_44bea0() : FUN_44bec0());
        FUN_40a2d0(&obj->pos);
        FUN_40a410(obj->rot.y);
        FUN_40a3e0(obj->rot.x);
        FUN_40a440(obj->rot.z);
        FUN_40a250(&obj->pos);
        FUN_449640(&obj->rot, 0);
        FUN_40a020();
        FUN_40a2d0(&obj->pos);
        FUN_40a410(obj->rot.y);
        FUN_40a3e0(obj->rot.x);
        FUN_40a440(obj->rot.z);
        FUN_40a0d0(obj);
        FUN_40a010();
    }
    obj->kind = e->kind;
    obj->f64 = g_5da0a8[e->kind].a;
    obj->f4c = g_5da0a8[e->kind].b;
    obj->f60 = -1;
    return obj;
}
KEEP_FUNCTION(FUN_4f0660)
