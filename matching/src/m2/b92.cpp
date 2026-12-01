#include "matching.h"

struct Vec3_457db0
{
    float x, y, z;
};

struct Key_457db0
{
    int block;
    int f4;
    int line;
    int fc;
};

struct Info_457db0
{
    int first;
    int last;
    Vec3_457db0 center;
    float yaw;
    char pad18[0x64 - 0x18];
};

struct Chan_457db0
{
    int curved;
    int t0;
    float p0;
    float v0;
    float a;
    char pad14[0x104 - 0x14];
};

struct Slot_457db0
{
    Chan_457db0 ch[3];
};

struct Lap_457db0
{
    char pad0[0x60];
    float progress;
    char pad64[0x6c - 0x64];
};

struct Car_457db0
{
    char pad0[8];
    unsigned int flags;
    char padc[0x14 - 0xc];
    Vec3_457db0 pos;
    Vec3_457db0 vel;
    short rx;
    short ry;
    short rz;
    char pad32[0x5c - 0x32];
    Key_457db0 key;
    float m70[16];
    char padb0[0x162 - 0xb0];
    short w162;
    char pad164[0x1c4 - 0x164];
    float speed;
    char pad1c8[0x1fc - 0x1c8];
    short ax;
    short ay;
    short az;
    char pad202[0x25e - 0x202];
    short w25e;
    short w260;
    short w262;
    char pad264[0x1054 - 0x264];
    int id;
};

struct Car_4560a0;
struct Car_457480;
struct Car_457b20;
extern int g_7f1938;
extern Lap_457db0 g_7de420_l457db0[];
extern Slot_457db0 g_7dd140_s457db0[];
extern float g_62813c;
extern char g_5a9218[];
void FUN_4560a0(Car_4560a0 *car);
int FUN_43f730(const Vec3_457db0 *pos, Key_457db0 *key, int kind);
void FUN_457b20(Car_457b20 *car, int t);
int FUN_43e3b0(Info_457db0 *out, Key_457db0 *key, int hint);
float FUN_449360(float);
float FUN_449370(float);
float FUN_40efd0(const Vec3_457db0 *a, const Vec3_457db0 *b);
void FUN_40f050(Vec3_457db0 *out, const Vec3_457db0 *v, float s);
void FUN_40efa0(Vec3_457db0 *out, const Vec3_457db0 *a, const Vec3_457db0 *b);
float FUN_40f0e0(const Vec3_457db0 *v);
float FUN_40eeb0(Vec3_457db0 *v);
void FUN_40ef40(Vec3_457db0 *out, const Vec3_457db0 *a, const Vec3_457db0 *b);
void FUN_40f080(Vec3_457db0 *out, const Vec3_457db0 *v, float length);
void FUN_40ef10(Vec3_457db0 *a, const Vec3_457db0 *b);
void FUN_449800(Vec3_457db0 *out, const Vec3_457db0 *v);
short __stdcall FUN_4493b0(float);
float __fastcall FUN_4493a0(int);
int FUN_580f92(const char *, ...);
void FUN_46e4b0(Car_457db0 *car);
void FUN_409f30();
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
void FUN_40a0d0(void *);
void FUN_40a010();
int FUN_43d4c0(int i);
float FUN_457480(Car_457480 *car);

static inline float Pos_457db0(const Chan_457db0 *c, int t)
{
    float dt = (float)(t - c->t0);
    float p = c->v0 * dt + c->p0;
    if (c->curved)
        p = c->a * dt * dt * 0.5f + p;
    return p;
}

static inline float Vel_457db0(const Chan_457db0 *c, int t)
{
    float v = c->v0;
    if (c->curved)
        v = (t - c->t0) * c->a + v;
    return v;
}

static inline float Clamp_457db0(float v, float ref, float k, float add)
{
    float lim = ref + add;
    float a = (v - ref) * k + ref;
    if (a > lim)
        lim = a;
    if (0.0f > v)
        return 0.0f;
    if (v > lim)
        return lim;
    return v;
}

// NONMATCHING: network car extrapolation; written for correctness, scheduling not tuned
void FUN_457db0(Car_457db0 *car)
{
    int t = g_7f1938 - 1;
    FUN_4560a0((Car_4560a0 *)car);
    g_7de420_l457db0[car->id].progress = 0.0f;
    Vec3_457db0 p;
    p.x = Pos_457db0(&g_7dd140_s457db0[car->id].ch[0], t);
    p.y = car->pos.y;
    p.z = Pos_457db0(&g_7dd140_s457db0[car->id].ch[1], t);
    Vec3_457db0 v;
    v.x = Vel_457db0(&g_7dd140_s457db0[car->id].ch[0], t);
    v.y = car->vel.y;
    v.z = Vel_457db0(&g_7dd140_s457db0[car->id].ch[1], t);
    Key_457db0 key;
    if (FUN_43f730(&p, &key, car->key.block))
    {
        Vec3_457db0 old_vel = car->vel;
        Vec3_457db0 d;
        FUN_40efa0(&d, &p, &car->pos);
        Info_457db0 info;
        if (FUN_43e3b0(&info, &key, -1))
        {
            Vec3_457db0 n;
            n.x = -FUN_449360(info.yaw);
            n.y = 0.0f;
            n.z = -FUN_449370(info.yaw);
            Vec3_457db0 vn;
            FUN_40f050(&vn, &n, FUN_40efd0(&v, &n));
            Vec3_457db0 vs;
            FUN_40efa0(&vs, &v, &vn);
            Vec3_457db0 dn;
            FUN_40f050(&dn, &n, FUN_40efd0(&d, &n));
            Vec3_457db0 ds;
            FUN_40efa0(&ds, &d, &dn);
            float l = FUN_40f0e0(&vn);
            float s = FUN_40eeb0(&dn);
            FUN_40f050(&dn, &dn, Clamp_457db0(s, l, g_62813c, 0.02f));
            l = FUN_40f0e0(&vs);
            s = FUN_40eeb0(&ds);
            FUN_40f050(&ds, &ds, Clamp_457db0(s, l, 0.016666668f, 0.01f));
            FUN_40ef40(&d, &dn, &ds);
            float ld = FUN_40f0e0(&d);
            float lo = FUN_40f0e0(&old_vel);
            if (ld - lo > 0.02f)
                FUN_40f080(&d, &d, lo + 0.02f);
            car->vel = d;
            FUN_40ef10(&car->pos, &d);
            car->ry = (short)(int)Pos_457db0(&g_7dd140_s457db0[car->id].ch[2], t);
            Vec3_457db0 g;
            g.x = 0.0f - car->vel.x;
            g.y = 0.0f - car->vel.y;
            g.z = 0.0f - car->vel.z;
            car->speed = FUN_40f0e0(&g);
            Vec3_457db0 a;
            FUN_449800(&a, &g);
            car->ax = FUN_4493b0(a.x * 10430.378f);
            car->ay = FUN_4493b0(a.y * 10430.378f);
            car->az = FUN_4493b0(a.z * 10430.378f);
            if (FUN_43f730(&car->pos, &car->key, car->key.block))
            {
                FUN_46e4b0(car);
                FUN_409f30();
                FUN_40a410(FUN_4493a0(car->ry) * 9.58738019e-05f);
                FUN_40a3e0(FUN_4493a0(car->rx) * 9.58738019e-05f);
                FUN_40a440(FUN_4493a0(car->rz) * 9.58738019e-05f);
                FUN_40a0d0(car->m70);
                FUN_40a010();
                car->w162 = car->ay - car->ry;
                car->w262 = car->w260;
                car->w25e = FUN_43d4c0(car->key.block);
                car->w260 = car->w25e + key.line;
                car->flags &= ~1;
                g_7de420_l457db0[car->id].progress = FUN_457480((Car_457480 *)car);
                return;
            }
            FUN_580f92(g_5a9218);
        }
    }
    FUN_457b20((Car_457b20 *)car, t);
    car->flags |= 1;
}

KEEP_FUNCTION(FUN_457db0)
