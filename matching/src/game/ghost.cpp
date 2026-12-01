// Ghost car recording.
#include "matching.h"

struct Ghost_81373c
{
    int magic;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14[4];
    char pad24[0x2f - 0x24];
    char course;
    char rest[0xfd4 - 0x30];
};
struct Vec3_47f330
{
    float x, y, z;
};
struct D3DXVECTOR3
{
    float x, y, z;
};
struct D3DXMATRIX;
struct Vec3_449640
{
    float x, y, z;
};
struct Mat_449640;
struct Car_47f780
{
    int f0;
    int f4;
    char pad8[0x14 - 0x8];
    D3DXVECTOR3 pos;
    char pad20[0x2c - 0x20];
    short rx;
    short ry;
    short rz;
    char pad32;
    unsigned char b33;
    char pad34[0x38 - 0x34];
    int f38;
    char pad3c[0x5c - 0x3c];
    int model;
    char pad60[0x68 - 0x60];
    int key;
    char pad6c[0x2c8 - 0x6c];
    float speed;
    char pad2cc[0x2d8 - 0x2cc];
    Vec3_47f330 vel;
    Vec3_47f330 ang;
};
struct State_81010c
{
    int on;
    int pos;
    float x;
    float y;
    float z;
    unsigned char a0;
    unsigned char a1;
    unsigned char a2;
    unsigned char b3;
};
extern Ghost_81373c *g_81373c_g;
extern int g_78026c;
extern int g_780258;
extern int g_81010c;
extern int g_810110;
extern int g_810440;
extern int g_81043c;
extern float g_810114;
extern float g_810118;
extern float g_81011c;
extern char g_810121;
extern char g_810123;
extern char g_813748;
int FUN_44c940(int);
unsigned int FUN_450130();
unsigned int FUN_44ff10();
int FUN_451180(int mode);
int FUN_450750(int v);
int FUN_4505a0(int i);
int FUN_450630(int a, int b);
short FUN_49b2d0();
void FUN_47ed90();
float __fastcall FUN_4493a0(int v);
int __stdcall FUN_4493b0(float x);
char *FUN_44bed0(int sel);
void FUN_409f90(const D3DXMATRIX *m);
void FUN_40a240();
void FUN_40a7d0(D3DXVECTOR3 *out, const D3DXVECTOR3 *v);
void FUN_449640(Vec3_449640 *out, Mat_449640 *m);
void FUN_40a410(float angle);
void FUN_40a3e0(float angle);
void FUN_40a440(float angle);
void FUN_40a010();
extern const float g_628254;
extern State_81010c g_81010c_s;

int __stdcall FUN_4493b0_o(float x);
// NONMATCHING: the EXE keeps car and n on the stack (ghost in ecx, state in esi); ours passes car in a register
void FUN_47f330(Ghost_81373c *g, Car_47f780 *car, unsigned int n, State_81010c *s)
{
    if (s->pos >= 0xf60)
    {
        g->magic = 0;
        s->on = 0;
        return;
    }
    if (g_81043c % n)
        return;
    unsigned char *buf = (unsigned char *)g + 0x34;
    FUN_409f90((const D3DXMATRIX *)FUN_44bed0(car->model));
    FUN_40a240();
    D3DXVECTOR3 p;
    FUN_40a7d0(&p, &car->pos);
    FUN_40a410(FUN_4493a0(car->ry) * g_628254);
    FUN_40a3e0(FUN_4493a0(car->rx) * g_628254);
    FUN_40a440(FUN_4493a0(car->rz) * g_628254);
    Vec3_449640 a;
    FUN_449640(&a, 0);
    FUN_40a010();
    p.x = (float)(int)(p.x * 1e+02f) * 0.01f;
    p.y = (float)(int)(p.y * 1e+02f) * 0.01f;
    p.z = (float)(int)(p.z * 1e+02f) * 0.01f;
    unsigned char a0 = (unsigned char)(FUN_4493b0_o(a.x * 10430.378f) >> 8);
    unsigned char a1 = (unsigned char)(FUN_4493b0_o(a.y * 10430.378f) >> 8);
    unsigned char a2 = (unsigned char)(FUN_4493b0_o(a.z * 10430.378f) >> 8);
    unsigned char fl = 0;
    if (s->pos > 0 && car->b33 == s->b3)
        fl = 2;
    if (s->pos > 0 && a0 == s->a0)
        fl |= 4;
    if (s->pos > 0 && a1 == s->a1)
        fl |= 8;
    if (s->pos > 0 && a2 == s->a2)
        fl |= 0x10;
    if (car->speed > 0.0f && car->f4 < 0)
        fl |= 1;
    if (!car->model)
        fl |= 0x20;
    if (car->f38 > 0)
        fl |= 0x40;
    if (p.x == s->x)
        buf[s->pos++] = 0x80;
    else
    {
        int q = (int)(p.x * 4.096f);
        buf[s->pos] = (unsigned char)(q >> 8);
        buf[s->pos + 1] = (unsigned char)q;
        s->pos += 2;
    }
    if (p.y == s->y)
        buf[s->pos++] = 0x80;
    else
    {
        int q = (int)(p.y * 40.96f);
        buf[s->pos] = (unsigned char)(q >> 8);
        buf[s->pos + 1] = (unsigned char)q;
        s->pos += 2;
    }
    if (p.z == s->z)
        buf[s->pos++] = 0x80;
    else
    {
        int q = (int)(p.z * 4.096f);
        buf[s->pos] = (unsigned char)(q >> 8);
        buf[s->pos + 1] = (unsigned char)q;
        s->pos += 2;
    }
    s->x = p.x;
    s->y = p.y;
    s->z = p.z;
    buf[s->pos++] = fl;
    if (!(fl & 4))
        buf[s->pos++] = a0;
    if (!(fl & 8))
        buf[s->pos++] = a1;
    if (!(fl & 0x10))
        buf[s->pos++] = a2;
    s->a1 = a1;
    s->a0 = a0;
    s->a2 = a2;
    if (!(fl & 2))
        buf[s->pos++] = car->b33;
    if (!(fl & 1))
    {
        car->speed = 0.0f;
        return;
    }
    unsigned int bits = *(unsigned int *)&car->speed;
    buf[s->pos] = (unsigned char)(bits >> 24);
    buf[s->pos + 1] = (unsigned char)(bits >> 16);
    buf[s->pos + 2] = (unsigned char)(bits >> 8);
    buf[s->pos + 3] = (unsigned char)bits;
    s->pos += 4;
    int q = (int)(car->vel.x * 4096.0f);
    buf[s->pos] = (unsigned char)(q >> 8);
    buf[s->pos + 1] = (unsigned char)q;
    s->pos += 2;
    q = (int)(car->vel.y * 4096.0f);
    buf[s->pos] = (unsigned char)(q >> 8);
    buf[s->pos + 1] = (unsigned char)q;
    s->pos += 2;
    q = (int)(car->vel.z * 4096.0f);
    buf[s->pos] = (unsigned char)(q >> 8);
    buf[s->pos + 1] = (unsigned char)q;
    s->pos += 2;
    buf[s->pos++] = (unsigned char)(FUN_4493b0_o(car->ang.x * 10430.378f) >> 8);
    buf[s->pos++] = (unsigned char)(FUN_4493b0_o(car->ang.y * 10430.378f) >> 8);
    buf[s->pos++] = (unsigned char)(FUN_4493b0_o(car->ang.z * 10430.378f) >> 8);
}

// NONMATCHING: car and k swap esi/edi (follows the 47f330 convention)
void FUN_47f780(Car_47f780 *car)
{
    int k = FUN_44c940(car->key);
    if (g_78026c != 16 || g_780258)
        return;
    if (FUN_450130() || FUN_44ff10())
    {
        int slot;
        if (FUN_44ff10())
        {
            slot = k;
            g_81373c_g[k].f8 = FUN_451180(0);
        }
        else
        {
            slot = k - 1;
            if (FUN_450750(k))
                g_81373c_g[k].f10 = g_810440;
            g_81373c_g[k].course = (char)car->key;
        }
        Ghost_81373c *g = &g_81373c_g[slot];
        if (g_81010c == 1)
        {
            g->magic = 0x544f4851;
            g->fc = g_810110;
            g->f4 = FUN_4505a0(slot);
        }
        for (int i = 0; i < 4; i++)
            g->f14[i] = FUN_450630(slot, i);
        g->f14[3] = FUN_4505a0(slot);
        if (FUN_450750(slot))
            g->f14[2] = FUN_4505a0(slot);
        g_81043c = 0;
        g_810114 = g_810118 = g_81011c = (-99999.99f);
        g_810121 = 0;
        g_810123 = 0;
        g_810110 = 0;
        g_81010c = 1;
    }
    if (FUN_44ff10())
        return;
    if (FUN_49b2d0() > 60)
    {
        FUN_47ed90();
        return;
    }
    g_813748 = 1;
    FUN_47f330(&g_81373c_g[k], car, 16, &g_81010c_s);
}
KEEP_FUNCTION(FUN_47f780)
