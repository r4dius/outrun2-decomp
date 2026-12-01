// Game functions of the m3 share (hundred-and-twelfth batch).
#include "matching.h"

struct Vec3_m3dh
{
    float x, y, z;
};

struct __declspec(align(16)) Mat_m3dh
{
    float m[4][4];
};

struct Key_m3dh
{
    int set;
    int mask;
    short id;
    int extra;
};

struct Info_m3dh
{
    char pad0[8];
    Vec3_m3dh pos;
    char pad14[0x10];
    Vec3_m3dh corner[4];
    char pad54[0x14];
};

void FUN_43e570(Info_m3dh *out, Key_m3dh *key, int flags);
void FUN_40f180(Vec3_m3dh *, Vec3_m3dh *, float, Vec3_m3dh *, float);
void FUN_40efa0(Vec3_m3dh *, Vec3_m3dh *, Vec3_m3dh *);
float FUN_40eeb0(Vec3_m3dh *);
void FUN_40eff0(Vec3_m3dh *, const Vec3_m3dh *, const Vec3_m3dh *);
void FUN_449640(void *, Mat_m3dh *);

void __stdcall FUN_4fb090(short id, int set, Vec3_m3dh *pos, void *out, int flags)
{
    Vec3_m3dh axis[3];
    Key_m3dh key;
    Vec3_m3dh mid[4];
    Mat_m3dh m;
    Info_m3dh info;
    key.set = set;
    key.mask = set ? 0x65 : 0;
    key.id = id;
    FUN_43e570(&info, &key, flags);
    *pos = info.pos;
    FUN_40f180(&mid[0], &info.corner[0], 0.5f, &info.corner[2], 0.5f);
    FUN_40f180(&mid[1], &info.corner[1], 0.5f, &info.corner[3], 0.5f);
    FUN_40f180(&mid[2], &info.corner[0], 0.5f, &info.corner[1], 0.5f);
    FUN_40f180(&mid[3], &info.corner[2], 0.5f, &info.corner[3], 0.5f);
    FUN_40efa0(&axis[0], &mid[1], &mid[0]);
    FUN_40efa0(&axis[2], &mid[3], &mid[2]);
    FUN_40eeb0(&axis[0]);
    FUN_40eeb0(&axis[2]);
    FUN_40eff0(&axis[1], &axis[2], &axis[0]);
    m.m[0][0] = axis[0].x;
    m.m[0][1] = axis[0].y;
    m.m[0][2] = axis[0].z;
    m.m[1][0] = axis[1].x;
    m.m[1][1] = axis[1].y;
    m.m[1][2] = axis[1].z;
    m.m[2][0] = axis[2].x;
    m.m[2][1] = axis[2].y;
    m.m[2][2] = axis[2].z;
    FUN_449640(out, &m);
}
KEEP_FUNCTION(FUN_4fb090)
