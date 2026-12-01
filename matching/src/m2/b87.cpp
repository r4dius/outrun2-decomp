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

struct Info_45d950
{
    char pad0[0x24];
    Vec3_40f480 a;
    Vec3_40f480 b;
    Vec3_40f480 c;
    Vec3_40f480 d;
    char pad54[0x64 - 0x54];
};

struct __declspec(align(16)) Mat_45d950
{
    float m[16];
};

extern short *g_780228[];
int FUN_43f330(const Vec3_40f480 *v);
void FUN_43e570(Info_45d950 *out, Key_43e790 *key, int flags);
void FUN_40f180(Vec3_40f480 *out, const Vec3_40f480 *a, float s, const Vec3_40f480 *b, float t);
void FUN_40efa0(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *b);
float FUN_40eeb0(Vec3_40f480 *v);
void FUN_40eff0(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *b);
void FUN_449640(Vec3_40f480 *out, Mat_45d950 *m);
void *FUN_44bea0();
void FUN_409f90(void *);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);

float FUN_40eeb0_o(Vec3_40f480 *v);
// NONMATCHING: the EXE frame is 0x10 bytes larger (unshared locals, 8 unknown bytes before info) (0.58)
void FUN_45d950(const Vec3_40f480 *pos, Vec3_40f480 *ang)
{
    Info_45d950 info;
    Mat_45d950 m;
    Vec3_40f480 p3;
    Vec3_40f480 p2;
    Vec3_40f480 p1;
    Vec3_40f480 p0;
    Key_43e790 key;
    Vec3_40f480 rot;
    Vec3_40f480 side;
    Vec3_40f480 up;
    Vec3_40f480 fwd;
    key.block = 0;
    key.f4 = 0;
    int r = FUN_43f330(pos);
    short line;
    if (r == -1)
        line = 0;
    else
        line = g_780228[key.block][r];
    key.line = line;
    FUN_43e570(&info, &key, r);
    FUN_40f180(&p0, &info.a, 0.5f, &info.c, 0.5f);
    FUN_40f180(&p1, &info.b, 0.5f, &info.d, 0.5f);
    FUN_40f180(&p2, &info.a, 0.5f, &info.b, 0.5f);
    FUN_40f180(&p3, &info.c, 0.5f, &info.d, 0.5f);
    FUN_40efa0(&fwd, &p1, &p0);
    FUN_40efa0(&side, &p3, &p2);
    FUN_40eeb0_o(&fwd);
    FUN_40eeb0_o(&side);
    FUN_40eff0(&up, &side, &fwd);
    m.m[0] = fwd.x;
    m.m[1] = fwd.y;
    m.m[2] = fwd.z;
    m.m[4] = up.x;
    m.m[5] = up.y;
    m.m[6] = up.z;
    m.m[8] = side.x;
    m.m[9] = side.y;
    m.m[10] = side.z;
    FUN_449640(&rot, &m);
    FUN_409f90(FUN_44bea0());
    FUN_40a410(rot.y);
    FUN_40a3e0(rot.x);
    FUN_40a440(rot.z);
    FUN_449640(ang, 0);
}

struct Obj_45db70
{
    float mat[16];
    Vec3_40f480 pos;
    char pad4c[0x5c - 0x4c];
    int type;
    char pad60[0x68 - 0x60];
    Vec3_40f480 ang;
};

struct Slot_45db70
{
    Obj_45db70 *obj;
    char pad4[0x3c - 4];
};

extern int g_78024c;
extern unsigned char g_79fb68[];
extern Slot_45db70 g_79a2b8[];
extern Vec3_40f480 g_5b0078;
float FUN_43f2f0(const Vec3_40f480 *v);
void FUN_409f30();
void FUN_40a2d0(const Vec3_40f480 *v);
void FUN_40a0d0(void *);
void FUN_40a7d0(Vec3_40f480 *out, const Vec3_40f480 *v);
void FUN_40a010();

void FUN_45db70()
{
    if (g_78024c)
        return;
    Slot_45db70 *s = g_79a2b8;
    for (int i = 0; i < 0x114; s++, i++)
    {
        if ((g_79fb68[i] & 3) != 2)
            continue;
        Obj_45db70 *o = s->obj;
        if (o->type == 10 || o->type == 0x22 || o->type == 0x39)
        {
            Vec3_40f480 v = o->pos;
            v.y = 9999.9f;
            o->pos.y = FUN_43f2f0(&v);
        }
        switch (o->type)
        {
        case 11:
        case 14:
        case 22:
            FUN_45d950(&o->pos, &o->ang);
            FUN_409f30();
            FUN_40a2d0(&o->pos);
            FUN_40a410(o->ang.y);
            FUN_40a3e0(o->ang.x);
            FUN_40a440(o->ang.z);
            FUN_40a0d0(o);
            FUN_40a010();
            break;
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
            FUN_45d950(&o->pos, &o->ang);
            FUN_409f30();
            FUN_40a2d0(&o->pos);
            FUN_40a410(o->ang.y);
            FUN_40a3e0(o->ang.x);
            FUN_40a440(o->ang.z);
            FUN_40a2d0(&g_5b0078);
            FUN_40a0d0(o);
            FUN_40a7d0(&o->pos, &g_5b0078);
            FUN_40a010();
            break;
        }
    }
}

KEEP_FUNCTION(FUN_45db70)
