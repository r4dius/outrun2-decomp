// flags: /O2 /Ob1 /Gy /arch:SSE
// Camera wobble setup, built without /GL.
#include "matching.h"

struct Vec3_4a9f40
{
    float x;
    float y;
    float z;
};

struct Obj_4a9f40
{
    char pad0[0x40];
    Vec3_4a9f40 f40;
    char pad4c[4];
    float f48_unused;
    char pad54[4];
    int f58;
    char pad5c[0xc];
    Vec3_4a9f40 f68;
    int f74;
    Vec3_4a9f40 f78;
    Vec3_4a9f40 f84;
    float f90;
    float f94;
};
Obj_4a9f40 *FUN_4f0660();
void FUN_409f30();
void FUN_40a2d0(void *);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
void FUN_40a0d0(void *);
void FUN_40a010();
void FUN_40a250(void *);
void FUN_409f90(int);
int FUN_440b80();
int FUN_44bea0();
int FUN_44bec0();

void FUN_4a9f80()
{
    Obj_4a9f40 *o = FUN_4f0660();
    o->f90 = 6.2831855f / (((int)(o->f40.z * o->f40.x) % 100 * 0.01f + 7.0f) * 60.0f);
    o->f78 = o->f40;
    o->f84 = o->f68;
    o->f74 = FUN_440b80();
    o->f94 = o->f68.z;
    int h;
    if (!o->f58)
        h = FUN_44bea0();
    else
        h = FUN_44bec0();
    FUN_409f90(h);
    FUN_40a2d0(&o->f78);
    FUN_40a440(o->f84.z);
    FUN_40a410(o->f84.y);
    FUN_40a3e0(o->f84.x);
    FUN_40a250(&o->f40);
    FUN_40a0d0(o);
    FUN_40a010();
}
KEEP_FUNCTION(FUN_4a9f80)
