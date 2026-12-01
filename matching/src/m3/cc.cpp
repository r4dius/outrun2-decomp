// Game functions of the m3 share (eighty-first batch).
#include "matching.h"

struct Vec3_m3cc
{
    float x, y, z;
};

struct Probe_m3cc
{
    int a;
    int b;
    int flags;
    int result;
};

struct Obj_m3cc
{
    int f0;
    unsigned int flags;
    char pad8[0x2a8 - 8];
    unsigned int hitFlags;
    char pad2ac[0x2e8 - 0x2ac];
    float angle;
};

struct Ctx_m3cc
{
    char pad0[0x10];
    char matrix[0x244 - 0x10];
    unsigned int flags;
    char pad248[0x670 - 0x248];
    int f670;
    char pad674[0x68c - 0x674];
    int count;
    Vec3_m3cc points[1];
};

void FUN_409ef0();
void FUN_40a170(void *);
void FUN_40a410(float);
void FUN_40a7d0(Vec3_m3cc *out, const Vec3_m3cc *v);
int FUN_43eee0(int, Vec3_m3cc *, int *, int *, unsigned int *);
int FUN_43eb60(int, Vec3_m3cc *, int *, int *, unsigned int *);
void FUN_504900(Obj_m3cc *, Ctx_m3cc *, int);
void FUN_5041b0(Obj_m3cc *, Ctx_m3cc *, Probe_m3cc *);
void FUN_40a010();

// NONMATCHING: accumulator slots only line up when all is set first, but the EXE then schedules any's zeroing first and reloads obj after them
void FUN_504ce0(Obj_m3cc *obj, Ctx_m3cc *ctx)
{
    unsigned int any;
    unsigned int all;
    int a;
    int b;
    unsigned int flags;
    Vec3_m3cc v;
    Probe_m3cc probes[8];
    FUN_409ef0();
    FUN_40a170(ctx->matrix);
    if ((obj->flags & 0x80000000) == 0x80000000)
        FUN_40a410(obj->angle);
    ctx->flags &= ~0x38;
    obj->flags &= ~0x20000;
    all = 0xffffffff;
    any = 0;
    for (int i = 0; i < ctx->count; i++)
    {
        int r;
        FUN_40a7d0(&v, &ctx->points[i]);
        if (obj->flags & 1)
            r = FUN_43eee0(0, &v, &a, &b, &flags);
        else
            r = FUN_43eb60(0, &v, &a, &b, &flags);
        any |= flags;
        all &= flags;
        probes[i].a = a;
        probes[i].b = b;
        probes[i].flags = flags;
        probes[i].result = r;
    }
    obj->hitFlags = any;
    if (all & 1)
    {
        FUN_504900(obj, ctx, 1);
        FUN_40a010();
        return;
    }
    if (!(all & 2) && (any & 0x10f4060))
    {
        FUN_5041b0(obj, ctx, probes);
        obj->flags |= 0x20000;
        FUN_40a010();
        return;
    }
    ctx->f670 = 0;
    FUN_40a010();
}
KEEP_FUNCTION(FUN_504ce0)
