#include "matching.h"
#include <string.h>
// Car state initialisation from the start table (takes the car in esi).

struct Vec3_4a5830
{
    float x;
    float y;
    float z;
};

struct Tune_4a5830
{
    char pad0[0x15f8];
    float f15f8;
};

struct Crash_4a5830
{
    unsigned int on : 2;
    unsigned int kind : 5;
    unsigned int sub : 3;
    unsigned int rest : 22;
};

struct Car_46c6e0
{
    int f0;
    int f4;
    char pad8[0x10 - 0x8];
    char b10;
    char b11;
    char b12;
    char pad13[0x14 - 0x13];
    Vec3_4a5830 pos;
    char pad20[0x48 - 0x20];
    int f48;
    char pad4c[0x58 - 0x4c];
    float f58;
    int f5c;
    char pad60[0x64 - 0x60];
    short w64;
    char pad66[0x68 - 0x66];
    int f68;
    char pad6c[0x130 - 0x6c];
    Vec3_4a5830 v130[4];
    char pad160[0x178 - 0x160];
    float f178;
    char pad17c[0x1c4 - 0x17c];
    float f1c4;
    char pad1c8[0x1d0 - 0x1c8];
    float f1d0;
    float f1d4;
    int f1d8;
    float f1dc[6];
    char pad1f4[0x208 - 0x1f4];
    int f208;
    int f20c;
    int f210;
    char pad214[0x21c - 0x214];
    float f21c;
    char pad220[0x260 - 0x220];
    short w260;
    char pad262[0x2b4 - 0x262];
    Tune_4a5830 * tune;
    char pad2b8[0x2c8 - 0x2b8];
    float f2c8;
    float f2cc;
    float f2d0;
    char pad2d4[0x2d8 - 0x2d4];
    float f2d8[6];
    Crash_4a5830 crash;
    int f2f4;
    float f2f8;
    float f2fc;
    char pad300[0x30c - 0x300];
    float f30c;
    char pad310[0x314 - 0x310];
    int f314;
    int f318;
    int f31c;
    int f320;
    int f324;
    char pad328[0x32a - 0x328];
    char b32a;
    char b32b;
    char pad32c[0xae8 - 0x32c];
    int fae8;
    char padaec[0xd22 - 0xaec];
    char bd22;
    char bd23;
    float fd24;
    Vec3_4a5830 vd28;
    char padd34[0xd90 - 0xd34];
    int fd90;
    char padd94[0xdd4 - 0xd94];
    int fdd4;
    float fdd8;
    float fddc;
    char padde0[0xdf8 - 0xde0];
    int fdf8;
    int fdfc;
    int fe00;
    float fe04;
    float fe08;
    float fe0c;
    char pade10[0xe7c - 0xe10];
    int fe7c[6];
    float fe94;
    float fe98;
    float fe9c;
    short wea0;
    char padea2[0x1030 - 0xea2];
    short w1030;
    char pad1032[0x1054 - 0x1032];
    int f1054;
};

struct Start_4a5830
{
    int f0;
    int f4;
    unsigned char b8;
    char pad9[3];
    char bc;
    char bd;
    char pade[2];
};

struct Spec_4a5830
{
    char pad0[0xc];
    int fc;
    int f10;
    int f14;
    char pad18[4];
    float f1c;
};

struct Car_m3gx;
extern char g_841bc8;
extern Start_4a5830 g_841ac0[];
extern int g_83db30[15];

void FUN_4874f0(Car_m3gx *c, int a);
void FUN_5051d0(Car_m3gx *c, unsigned char b);
void FUN_487570(Car_m3gx *c);
void FUN_455a90(Car_m3gx *c);
Vec3_4a5830 *FUN_46bbf0(Car_m3gx *c, int i);
Spec_4a5830 *FUN_4866c0(int);

// NONMATCHING: start-table byte and float constant registers differ (xmm0/xmm1 roles), x87 conversion matches
void FUN_4a5830(Car_46c6e0 *c)
{
    FUN_4874f0((Car_m3gx *)c, 1);
    char k = g_841bc8;
    c->f0 = g_841ac0[k].f0;
    c->f4 = g_841ac0[k].f4;
    c->b10 = g_841ac0[k].bc;
    unsigned char b8 = g_841ac0[k].b8;
    g_841bc8 = k + 1;
    c->b11 = b8;
    c->b12 = g_841ac0[k].bd;
    FUN_5051d0((Car_m3gx *)c, b8);
    FUN_487570((Car_m3gx *)c);
    FUN_455a90((Car_m3gx *)c);
    memset(g_83db30, 0, sizeof(g_83db30));
    c->f208 = 1;
    float top = c->tune->f15f8;
    c->f21c = top;
    double t = top;
    int v = (int)(t * 9.549296f);
    c->f20c = v;
    c->f210 = v;
    c->f48 = v;
    for (int i = 0; i < 4; i++)
        c->v130[i] = *FUN_46bbf0((Car_m3gx *)c, i);
    c->f68 = 0;
    c->f2c8 = 0.0f;
    c->f2cc = 0.0f;
    c->f2d0 = 3.4028235e+38f;
    c->f2d8[0] = 0.0f;
    c->f2d8[1] = 0.0f;
    c->f2d8[2] = 0.0f;
    c->f2d8[3] = 0.0f;
    c->f2d8[4] = 0.0f;
    c->f2d8[5] = 0.0f;
    c->crash.on = 0;
    c->crash.kind = 1;
    c->crash.sub = 0;
    c->f2f4 = 0x7fffffff;
    c->b32a = 0;
    c->b32b = 0;
    c->f2f8 = 0.0f;
    c->f2fc = 0.0f;
    c->f30c = FUN_4866c0(c->b11)->f1c * 0.5f;
    c->f31c = FUN_4866c0(c->b11)->fc;
    c->f320 = FUN_4866c0(c->b11)->f10;
    c->f324 = FUN_4866c0(c->b11)->f14;
    c->f58 = 1.0f;
    c->fe9c = 1.0f;
    c->fe0c = 1.0f;
    c->f314 = 0;
    c->f318 = 0;
    c->fae8 = 0x19a;
    c->fdd4 = 0x19a;
    c->bd22 = 0;
    c->bd23 = 0;
    c->fd24 = 0.0f;
    c->fd90 = 0;
    c->wea0 = 0;
    c->fdf8 = 0;
    c->fdfc = 0;
    c->fe00 = 0;
    c->fe04 = 0.0f;
    c->fe08 = 0.0f;
    c->fe7c[0] = 0;
    c->fe7c[1] = 0;
    c->fe7c[2] = 0;
    c->fe7c[3] = 0;
    c->fe7c[4] = 0;
    c->fe7c[5] = 0;
    c->fe94 = 0.0f;
    c->fe98 = 3.4028235e+38f;
    c->w1030 = 0;
    c->f1d4 = 0.0f;
    c->f1d0 = 0.0f;
    c->f1d8 = 1;
    c->f1dc[0] = 0.0f;
    c->f1dc[1] = 0.0f;
    c->f1dc[2] = 0.0f;
    c->f1dc[3] = 0.0f;
    c->f1dc[4] = 0.0f;
    c->f1dc[5] = 0.0f;
}
