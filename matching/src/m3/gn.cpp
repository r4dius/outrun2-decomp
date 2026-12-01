#include "matching.h"

struct Vec3_m3gn
{
    float x, y, z;
};

struct Fade_m3gn
{
    int f0;
    int target;
    int state;
    float value;
    int f10;
    short timer;
};

struct Car_m3gn
{
    char pad0[0x5c];
    int running;
    char pad60[0xb0 - 0x60];
    float mb0[16];
};

struct Spin_m3gn
{
    Vec3_m3gn angle;
    Vec3_m3gn pos;
    Vec3_m3gn speed;
    char pad24[0xc];
    float mat[16];
};

struct Effect_m3gn
{
    unsigned char flags;
    char pad1[0xf];
    Spin_m3gn spin;
    char pad80[0x10];
    Fade_m3gn fade;
    char pada8[0x130 - 0xa8];
    char sky[1];
};

extern Car_m3gn *g_799d18;
extern unsigned int *g_79f5ec;

void FUN_409f30();
void FUN_40a010();
void FUN_40a0d0(float *dst);
void FUN_40a2d0(const Vec3_m3gn *v);
void FUN_40a3a0(const Vec3_m3gn *v);
void FUN_40a3e0(float angle);
void FUN_40ef10(Vec3_m3gn *, const Vec3_m3gn *);
extern float g_842130, g_842134, g_842138, g_84213c, g_842140, g_842144, g_842148, g_84214c;
extern float g_842150, g_842154, g_842158, g_84215c, g_842160, g_842164, g_842168, g_84216c;
extern float g_842170, g_842174, g_842178, g_84217c, g_842180, g_842184, g_842188, g_84218c;
extern float g_842194;
extern const float g_62806c;
extern float g_6281c4;
extern const float g_628244;

float FUN_449360(float);
float FUN_449370(float);
void FUN_409ef0();
void FUN_40a020();
void FUN_40a170(const float *m);
void FUN_40a220(const float *m);
void FUN_40a7d0(Vec3_m3gn *out, const Vec3_m3gn *v);
void FUN_40a900(const Vec3_m3gn *eye, const Vec3_m3gn *at, const Vec3_m3gn *up);
void FUN_40ef00(Vec3_m3gn *v);
void FUN_40ef40(Vec3_m3gn *out, const Vec3_m3gn *a, const Vec3_m3gn *b);
void FUN_40efa0(Vec3_m3gn *out, const Vec3_m3gn *a, const Vec3_m3gn *b);
void FUN_407c30(int, int, int, int);
void FUN_407c90(int, int, int, int);
void FUN_407cf0(int, int, int, float, float, float);
void FUN_407d60(int, int, int, float);
void FUN_407dd0(int, int, int, float, float, float);
void FUN_407e40(int, int, int, float, float, float);
void FUN_407eb0(int, int, int, float, float, float);
void FUN_407fc0(int, int, int, const Vec3_m3gn *);
void FUN_4080a0(int, int, int, float);
void FUN_408100(int, int, int, float);
void FUN_408130(int, int, int, float, float, int);
void FUN_4081f0(int, int, int, float, float);

void FUN_4af630(float *sky)
{
    __declspec(align(16)) float m[16];
    Vec3_m3gn up, c1, p1, c2, p2, c3, p3, q1, q2, q3, d1, d2;
    Car_m3gn *car = g_799d18;
    up.x = 0.0f;
    up.y = g_62806c;
    up.z = 0.0f;
    p1.x = 0.0f;
    c1.x = 0.0f;
    c1.y = g_842160;
    p1.y = FUN_449360(g_6281c4 * g_84216c) * g_628244 + c1.y;
    c1.z = g_842170;
    p1.z = c1.z - FUN_449370(g_84216c * g_6281c4) * g_628244;
    p2.x = 0.0f;
    c2.z = 0.0f;
    c2.x = 0.0f;
    c2.y = g_842188;
    p2.y = FUN_449360(g_6281c4 * g_84217c) * g_628244 + c2.y;
    c2.z = g_84218c;
    p2.z = c2.z - FUN_449370(g_84217c * g_6281c4) * g_628244;
    p3.x = 0.0f;
    c3.z = 0.0f;
    c3.x = 0.0f;
    c3.y = g_842164;
    p3.y = FUN_449360(g_6281c4 * g_842138) * g_628244 + c3.y;
    c3.z = g_842184;
    p3.z = c3.z - FUN_449370(g_842138 * g_6281c4) * g_628244;
    FUN_409ef0();
    FUN_40a020();
    FUN_409f30();
    FUN_40a170(car->mb0);
    FUN_40ef40(&q1, &c1, &p1);
    FUN_40ef40(&q2, &c2, &p2);
    FUN_40ef40(&q3, &c3, &p3);
    FUN_40a7d0(&c1, &c1);
    FUN_40a7d0(&c2, &c2);
    FUN_40a7d0(&c3, &c3);
    FUN_40a7d0(&q1, &q1);
    FUN_40a7d0(&q2, &q2);
    FUN_40a7d0(&q3, &q3);
    FUN_40a010();
    FUN_40efa0(&d1, &q1, &c1);
    FUN_40ef00(&d1);
    FUN_40efa0(&d2, &q2, &c2);
    FUN_40ef00(&d2);
    for (int i = 1; i <= 2; i++)
    {
        FUN_407eb0(i, 1, 0, c1.x, c1.y, c1.z);
        FUN_407fc0(i, 1, 0, &d1);
        FUN_407cf0(i, 1, 0, g_84215c, g_84215c, g_84215c);
        FUN_407e40(i, 1, 0, g_842144, g_842144, g_842144);
        FUN_407dd0(i, 1, 0, g_842148, g_842148, g_842148);
        FUN_407c90(i, 1, 0, 2);
        FUN_408130(i, 1, 0, g_842130, g_842194, 0);
        FUN_4081f0(i, 1, 0, g_842168 * g_6281c4, g_842150 * g_6281c4);
        FUN_4080a0(i, 1, 0, g_842178);
        FUN_407c30(i, 1, 0, 1);
        FUN_408100(i, 1, 0, 1.0f);
        FUN_407d60(i, 1, 0, 1.0f);
        FUN_407eb0(i, 1, 1, c2.x, c2.y, c2.z);
        FUN_407fc0(i, 1, 1, &d2);
        FUN_407cf0(i, 1, 1, g_842158, g_842158, g_842158);
        FUN_407e40(i, 1, 1, g_842174, g_842174, g_842174);
        FUN_407dd0(i, 1, 1, g_84213c, g_84213c, g_84213c);
        FUN_407c90(i, 1, 1, 2);
        FUN_408130(i, 1, 1, g_84214c, g_842134, 0);
        FUN_4081f0(i, 1, 1, g_842180 * g_6281c4, g_842154 * g_6281c4);
        FUN_4080a0(i, 1, 1, g_842140);
        FUN_407c30(i, 1, 1, 1);
        FUN_408100(i, 1, 1, 1.0f);
        FUN_407d60(i, 1, 1, 1.0f);
    }
    FUN_40a900(&c3, &q3, &up);
    FUN_40a0d0(m);
    FUN_40a020();
    FUN_40a220(sky);
    FUN_40a220(m);
    FUN_40a0d0(sky + 16);
    FUN_40a010();
}


// NONMATCHING: register allocation of the fade blend (0.92)
void FUN_4afcc0(Fade_m3gn *f)
{
    if (!g_799d18->running)
        return;
    if (f->timer < 0)
        return;
    if (f->state == f->target)
    {
        f->timer = -1;
        return;
    }
    if (f->state == 1 && f->target == 0)
    {
        if (f->timer == 120)
            f->value = 1.0f;
        if (f->timer > 0)
        {
            f->value -= 0.008305647f;
            f->timer--;
            return;
        }
        f->value = 0.0f;
        f->state = 0;
        *g_79f5ec &= ~2;
        f->timer--;
        return;
    }
    if (f->timer == 120)
        f->value = 0.0f;
    if (f->timer > 0)
    {
        f->value += 0.008305647f;
        f->timer--;
        return;
    }
    f->value = 1.0f;
    f->timer--;
    f->state = f->target;
}

void FUN_4afdc0(Effect_m3gn *e)
{
    if (e->flags & 1)
    {
        Spin_m3gn *s = &e->spin;
        FUN_40ef10(&s->pos, &s->speed);
        FUN_409f30();
        FUN_40a3e0(1.5707964f);
        FUN_40a2d0(&s->pos);
        FUN_40a3a0(&s->angle);
        FUN_40a0d0(s->mat);
        FUN_40a010();
    }
    if (e->flags & 2)
        FUN_4afcc0(&e->fade);
    if (e->flags & 8)
        FUN_4af630((float *)e->sky);
}

KEEP_FUNCTION(FUN_4afdc0)
