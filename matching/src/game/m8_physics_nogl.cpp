// flags: /O2 /Ob1 /Gy /arch:SSE
// Rigid body helpers compiled without whole program optimisation.
#include "matching.h"

struct Vec3_46e250
{
    float x;
    float y;
    float z;
};

struct DVec3_4a61f0
{
    float x;
    float y;
    float z;
    DVec3_4a61f0()
    {
    }
    DVec3_4a61f0(float a, float b, float c)
    {
        x = a;
        y = b;
        z = c;
    }
};

struct Wheel_4a69f0
{
    int f0;
    Vec3_46e250 pos;
    char pad10[0x14];
    float f24;
    float f28;
    char pad2c[0x4];
    short spin;
    short f32;
    float f34;
    float f38;
    char pad3c[0x4];
    DVec3_4a61f0 dir;
    char pad4c[0x88];
    float fd4;
    float fd8;
    char paddc[0x8];
    float fe4;
    char pade8[0xc];
};

struct Body_4a69f0
{
    int f0;
    char pad4[0xc];
    float f10[4];
    char pad20[0x20];
    DVec3_4a61f0 pos;
    char pad4c[0x10];
    DVec3_4a61f0 vel;
    DVec3_4a61f0 f68;
    DVec3_4a61f0 f74;
    char pad80[0x18];
    float f98;
    float invMass;
    float fa0;
    float fa4;
    float fa8;
    float fac;
    float fb0;
    float fb4;
    char padb8[0x8];
    DVec3_4a61f0 fc0;
    DVec3_4a61f0 fcc;
    char padd8[0x108];
    float f1e0[16];
    float f220;
    float f224;
    float f228;
    DVec3_4a61f0 f22c;
    DVec3_4a61f0 f238;
    char pad244[0x4];
    Wheel_4a69f0 *wheels[4];
    Wheel_4a69f0 w[4];
    Vec3_46e250 f628;
    char pad634[0x40];
    float f674;
    float f678;
    float f67c;
    float f680;
    float f684;
    float f688;
    int f68c;
    Vec3_46e250 corners[4];
    char pad6c0[0x240];
};

void FUN_40efa0(Vec3_46e250 *out, const Vec3_46e250 *a, const Vec3_46e250 *b);
void FUN_40f050(Vec3_46e250 *out, const Vec3_46e250 *v, float s);
void FUN_40f1f0(Vec3_46e250 *out, const Vec3_46e250 *a, const Vec3_46e250 *dir);
void FUN_517010(Body_4a69f0 *b, void *force, void *point, int mode);

void FUN_518010(Body_4a69f0 *b)
{
    Vec3_46e250 d;
    Vec3_46e250 up;
    up.z = 0.0f;
    up.x = 0.0f;
    up.y = 1.0f;
    FUN_40efa0(&d, &b->f628, &up);
    FUN_40f050(&d, &d, -b->f98);
    FUN_40f1f0(&d, &d, (Vec3_46e250 *)&b->vel);
    Vec3_46e250 p = *(Vec3_46e250 *)&b->pos;
    FUN_517010(b, &d, &p, 3);
}
KEEP_FUNCTION(FUN_518010)
