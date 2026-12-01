// Car placement on the road after a reset (FUN_504900) and its register-convention helper FUN_503780.
#include "matching.h"

struct Vec3_m3cs
{
    float x, y, z;
};

struct Key_m3cs
{
    int k0;
    int k1;
    short w8;
    char pada[2];
    int k3;
};

struct Res_m3cs
{
    Vec3_m3cs v0;
    float fc;
    char pad10[0x18 - 0x10];
    float yaw;
    char pad1c[0x20 - 0x1c];
    Vec3_m3cs pos;
    char pad2c[0x64 - 0x2c];
};

struct Tune_m3cs
{
    char pad0[0xb48];
    float fb48;
    char padb4c[0xb94 - 0xb4c];
    float fb94;
    char padb98[0x15f8 - 0xb98];
    float f15f8;
};

struct Wheel_m3cs
{
    char pad0[0xd4];
    float fd4;
    float fd8;
    char paddc[0xee - 0xdc];
    short wee;
};

struct Ctx_m3cs
{
    char pad0[0x50];
    Vec3_m3cs v50;
    Vec3_m3cs vel;
    char pad68[0xc0 - 0x68];
    Vec3_m3cs vc0;
    Vec3_m3cs vcc;
    char padd8[0x248 - 0xd8];
    Wheel_m3cs *wheels[4];
};

struct Car_m3cs
{
    char pad0[8];
    unsigned int f8;
    char padc[0x14 - 0xc];
    Vec3_m3cs pos;
    Vec3_m3cs vel;
    short w2c;
    short w2e;
    short w30;
    char pad32[0x4c - 0x32];
    short w4c;
    short w4e;
    char pad50[0x5c - 0x50];
    Key_m3cs key;
    char pad6c[0x160 - 0x6c];
    short w160;
    char pad162[0x16c - 0x162];
    Vec3_m3cs v16c;
    float f178;
    short w17c;
    short w17e;
    short w180;
    char pad182[0x1c0 - 0x182];
    int f1c0;
    float f1c4;
    char pad1c8[0x21c - 0x1c8];
    float f21c;
    char pad220[0x2b4 - 0x220];
    Tune_m3cs *tune;
    char pad2b8[0x2f0 - 0x2b8];
    unsigned int f2f0;
    char pad2f4[0xd44 - 0x2f4];
    short wd44;
    short wd46;
    char padd48[0xd68 - 0xd48];
    short wd68;
    short wd6a;
    Vec3_m3cs vd6c;
    short wd78;
    char padd7a[2];
    Key_m3cs kd7c;
    char padd8c[0xdb4 - 0xd8c];
    float fdb4;
};

extern const float g_628254;

void FUN_43e3b0_s(Res_m3cs *, Key_m3cs *, int);
void FUN_46fe70(Key_m3cs *, int);
float FUN_40f140_s(const Vec3_m3cs *, const Vec3_m3cs *);
float __fastcall FUN_4493a0(int);
short __stdcall FUN_4493b0(float);
float FUN_449360(float);
float FUN_449370(float);
void FUN_4a2650_s(Car_m3cs *);
void FUN_503dd0(Car_m3cs *, Ctx_m3cs *);

// NONMATCHING: written with its caller FUN_504900, not compared in detail yet
void FUN_503780(Car_m3cs *c, Key_m3cs *k, Res_m3cs *out)
{
    Key_m3cs ka, kb;
    Res_m3cs r, r2;
    if (!c->key.k0)
        FUN_43e3b0_s(&r, k, c->f1c0);
    else if (k->w8 > 0x28)
        FUN_43e3b0_s(&r, k, c->f1c0);
    else
    {
        ka = *k;
        kb = *k;
        ka.k1 = 100;
        FUN_43e3b0_s(&r, &ka, c->f1c0);
        kb.k1 = 101;
        FUN_43e3b0_s(&r2, &kb, c->f1c0);
        float d1 = FUN_40f140_s(&c->pos, &r.pos);
        Key_m3cs sel;
        if (d1 > FUN_40f140_s(&c->pos, &r2.pos))
        {
            r = r2;
            sel = kb;
        }
        else
            sel = ka;
        *k = sel;
    }
    *out = r;
}

// NONMATCHING: written, not compared in detail yet
void FUN_504900(Car_m3cs *c, Ctx_m3cs *x, int n)
{
    Res_m3cs r;
    if (n > 1)
    {
        c->kd7c = c->key;
        FUN_46fe70(&c->kd7c, 10);
        FUN_503780(c, &c->kd7c, &r);
        c->wd78 = FUN_4493b0(r.yaw * 10430.378f);
        c->vd6c = r.v0;
        c->f8 = (c->f8 & ~0x100) | 0x40;
        c->wd6a = c->wd68 = n + 1;
        return;
    }
    float sp = c->f1c4;
    unsigned int m = (c->f2f0 >> 2) & 0x1f;
    if (m == 2 || m == 5)
    {
        c->f1c4 = c->f1c4 * 0.67f;
        if (c->f1c4 > 0.7382798f)
            c->f1c4 = 0.7382798f;
    }
    else
        c->f1c4 = 0.0f;
    float v = (sp - c->f1c4) * c->fdb4 + c->f1c4;
    Key_m3cs key = c->key;
    c->f1c4 = v;
    c->f178 = v;
    FUN_503780(c, &key, &r);
    short yaw = FUN_4493b0(r.yaw * 10430.378f);
    c->pos = r.pos;
    c->f8 &= ~0x140;
    c->v16c = r.pos;
    c->w17c = c->w2c = -c->w2c;
    c->w180 = c->w30 = -c->w30;
    c->w160 = yaw;
    c->w17e = yaw;
    c->w2e = yaw;
    c->vel.x = -(FUN_449360(FUN_4493a0(c->w160) * g_628254) * c->f1c4);
    c->vel.y = 0.0f;
    c->vel.z = -(FUN_449370(FUN_4493a0(c->w160) * g_628254) * c->f1c4);
    c->w4e = 0;
    c->w4c = 0;
    c->wd46 = 0;
    c->wd44 = 0;
    FUN_4a2650_s(c);
    Vec3_m3cs zero;
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    x->v50 = zero;
    x->vc0 = zero;
    x->vcc = zero;
    FUN_503dd0(c, x);
    x->vel.x = c->vel.x * 60.2f;
    x->vel.y = c->vel.y * 60.2f;
    x->vel.z = c->vel.z * 60.2f;
    c->f21c = c->tune->f15f8;
    Wheel_m3cs *w = x->wheels[0];
    w->wee = 0;
    w->fd4 = c->f1c4 * 60.2f;
    w->fd8 = w->fd4 / c->tune->fb48;
    w = x->wheels[1];
    w->wee = 0;
    w->fd4 = c->f1c4 * 60.2f;
    w->fd8 = w->fd4 / c->tune->fb48;
    w = x->wheels[2];
    w->wee = 0;
    w->fd4 = c->f1c4 * 60.2f;
    w->fd8 = w->fd4 / c->tune->fb94;
    w = x->wheels[3];
    w->wee = 0;
    w->fd4 = c->f1c4 * 60.2f;
    w->fd8 = w->fd4 / c->tune->fb94;
}
KEEP_FUNCTION(FUN_504900)
