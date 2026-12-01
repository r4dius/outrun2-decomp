// Game functions of the m3 share (hundred-and-twenty-ninth batch).
#include "matching.h"

struct Vec3_m3dy
{
    float x, y, z;
};

void FUN_409f90(void *);
void *FUN_44bea0();
void *FUN_44bec0();
void FUN_40a7d0(Vec3_m3dy *out, const Vec3_m3dy *v);
void FUN_40a010();
int FUN_43ed20(int, int, Vec3_m3dy *, int, int, int);
void FUN_40ef00(Vec3_m3dy *);
void FUN_40a840(Vec3_m3dy *, Vec3_m3dy *);
void FUN_40a8a0(Vec3_m3dy *, Vec3_m3dy *);

struct Path_520c30
{
    char pad0[0xc];
    int alt;

    void FUN_5209a0(Vec3_m3dy *pos, Vec3_m3dy *dir);
    void FUN_520c30(Vec3_m3dy *out, Vec3_m3dy *nrm);
};

void Path_520c30::FUN_520c30(Vec3_m3dy *out, Vec3_m3dy *nrm)
{
    int side = 0;
    Vec3_m3dy pos;
    Vec3_m3dy v;
    Vec3_m3dy n;
    float h0;
    float h1;
    if (alt)
        side = 1;
    FUN_5209a0(&pos, 0);
    if (!alt)
        FUN_409f90(FUN_44bea0());
    else
        FUN_409f90(FUN_44bec0());
    FUN_40a7d0(&pos, &pos);
    FUN_40a010();
    v.x = pos.x;
    v.y = pos.y;
    v.z = pos.z;
    FUN_43ed20(side, 0x400, &v, 0, 0, 0);
    out->x = v.x;
    out->y = v.y;
    out->z = v.z;
    h0 = v.y * 0.5f;
    v.x = pos.x + 0.5f;
    v.y = pos.y;
    v.z = pos.z;
    FUN_43ed20(side, 0x400, &v, 0, 0, 0);
    h1 = v.y * 0.5f;
    v.x = pos.x;
    v.y = pos.y;
    v.z = pos.z + 0.5f;
    FUN_43ed20(side, 0x400, &v, 0, 0, 0);
    n.x = h0 - h1;
    n.y = 0.25f;
    n.z = h0 - v.y * 0.5f;
    FUN_40ef00(&n);
    if (!alt)
        FUN_409f90(FUN_44bea0());
    else
        FUN_409f90(FUN_44bec0());
    out->x += n.x * 0.01f;
    out->y += n.y * 0.01f;
    out->z += n.z * 0.01f;
    FUN_40a840(out, out);
    if (nrm)
        FUN_40a8a0(nrm, &n);
    FUN_40a010();
}
KEEP_METHOD(void, Path_520c30, FUN_520c30, (Vec3_m3dy *, Vec3_m3dy *))
