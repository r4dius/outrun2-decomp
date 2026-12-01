#include "matching.h"

struct Vec3_457b20
{
    float x, y, z;
};

struct Chan_457b20
{
    int curved;
    int t0;
    float p0;
    float v0;
    float a;
    char pad14[0x104 - 0x14];
};

struct Slot_457b20
{
    Chan_457b20 ch[3];
};

struct Car_457b20
{
    char pad0[0x14];
    float x;
    float f18;
    float z;
    float vx;
    float vy;
    float vz;
    short rx;
    short ry;
    short rz;
    char pad32[0x70 - 0x32];
    float m70[16];
    char padb0[0x162 - 0xb0];
    short w162;
    char pad164[0x1c4 - 0x164];
    float speed;
    char pad1c8[0x1fc - 0x1c8];
    short ax;
    short ay;
    short az;
    char pad202[0x1054 - 0x202];
    int id;
};

struct Obj_4561e0;
extern Slot_457b20 g_7dd140_s457b20[];
void FUN_4561e0(Obj_4561e0 *o);
float FUN_40f0e0(const Vec3_457b20 *v);
void FUN_449800(Vec3_457b20 *out, const Vec3_457b20 *v);
short __stdcall FUN_4493b0(float);
float __fastcall FUN_4493a0(int);
void FUN_409f30();
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
void FUN_40a0d0(void *);
void FUN_40a010();

static inline float Pos_457b20(const Chan_457b20 *c, int t)
{
    float dt = (float)(t - c->t0);
    float p = c->v0 * dt + c->p0;
    if (c->curved)
        p = c->a * dt * dt * 0.5f + p;
    return p;
}

static inline float Vel_457b20(const Chan_457b20 *c, int t)
{
    float v = c->v0;
    if (c->curved)
        v = (t - c->t0) * c->a + v;
    return v;
}

// NONMATCHING: ecx/edx swap in the second channel time difference (0.97)
void FUN_457b20(Car_457b20 *car, int t)
{
    FUN_4561e0((Obj_4561e0 *)car);
    int id = car->id;
    car->x = Pos_457b20(&g_7dd140_s457b20[id].ch[0], t);
    car->z = Pos_457b20(&g_7dd140_s457b20[id].ch[1], t);
    float vx = Vel_457b20(&g_7dd140_s457b20[id].ch[0], t);
    car->vx = vx;
    float vz = Vel_457b20(&g_7dd140_s457b20[id].ch[1], t);
    car->vz = vz;
    car->ry = (short)(int)Pos_457b20(&g_7dd140_s457b20[id].ch[2], t);
    Vec3_457b20 v;
    v.x = 0.0f - vx;
    v.y = 0.0f - car->vy;
    v.z = 0.0f - vz;
    car->speed = FUN_40f0e0(&v);
    Vec3_457b20 ang;
    FUN_449800(&ang, &v);
    car->ax = FUN_4493b0(ang.x * 10430.378f);
    car->ay = FUN_4493b0(ang.y * 10430.378f);
    car->az = FUN_4493b0(ang.z * 10430.378f);
    FUN_409f30();
    FUN_40a410(FUN_4493a0(car->ry) * 9.58738019e-05f);
    FUN_40a3e0(FUN_4493a0(car->rx) * 9.58738019e-05f);
    FUN_40a440(FUN_4493a0(car->rz) * 9.58738019e-05f);
    FUN_40a0d0(car->m70);
    FUN_40a010();
    car->w162 = car->ay - car->ry;
}
