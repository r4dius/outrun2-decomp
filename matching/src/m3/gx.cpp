#include "matching.h"
#include <string.h>

struct Vec3_m3gx
{
    float x;
    float y;
    float z;
};

struct Tune_m3gx
{
    char pad0[0x15f8];
    float f15f8;
};

struct Crash_m3gx
{
    unsigned int on : 2;
    unsigned int kind : 5;
    unsigned int sub : 3;
    unsigned int rest : 22;
};

struct Car_m3gx
{
    int f0;
    int f4;
    char pad8[0x10 - 0x8];
    char b10;
    char b11;
    char b12;
    char pad13[0x14 - 0x13];
    Vec3_m3gx pos;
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
    Vec3_m3gx v130[4];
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
    Tune_m3gx * tune;
    char pad2b8[0x2c8 - 0x2b8];
    float f2c8;
    float f2cc;
    float f2d0;
    char pad2d4[0x2d8 - 0x2d4];
    float f2d8[6];
    Crash_m3gx crash;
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
    Vec3_m3gx vd28;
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

struct Start_m3gx
{
    int f0;
    int f4;
    unsigned char b8;
    char pad9[3];
    char bc;
    char bd;
    char pade[2];
};

struct Spec_m3gx
{
    char pad0[0xc];
    int fc;
    int f10;
    int f14;
    char pad18[4];
    float f1c;
};

extern char g_841bc8;
extern Start_m3gx g_841ac0[];
extern int g_83db30[15];
extern int g_780258;
extern int g_78024c;
extern Vec3_m3gx g_5c2500[];
extern Vec3_m3gx g_5c2560;

void FUN_4874f0(Car_m3gx *c, int a);
void FUN_5051d0(Car_m3gx *c, unsigned char b);
void FUN_487570(Car_m3gx *c);
void FUN_455a90(Car_m3gx *c);
Vec3_m3gx *FUN_46bbf0(Car_m3gx *c, int i);
Spec_m3gx *FUN_4866c0(int);
void FUN_4f6e40(Car_m3gx *c);
int FUN_4963b0();
int FUN_456e00(int);
void FUN_44c190(Vec3_m3gx *out, int a);
void FUN_40ef10(Vec3_m3gx *a, const Vec3_m3gx *b);
int FUN_43eb60(int, Vec3_m3gx *, int, int, int);
int FUN_43f730(const Vec3_m3gx *pos, int *key, int kind);
void FUN_455e70(Car_m3gx *c);
void FUN_4a2ee0(Car_m3gx *c);

struct Car_46c6e0;
void FUN_4a5830(Car_46c6e0 *car);

void FUN_4a5f10(Car_m3gx *c)
{
    Vec3_m3gx d;
    int keep = c->f1054;
    FUN_4a5830((Car_46c6e0 *)c);
    c->f1054 = keep;
    FUN_4f6e40(c);
    c->fdd8 = 1.5f;
    c->fddc = 1.5f;
    if (g_780258 == 4)
    {
        if (!FUN_4963b0())
            c->pos = g_5c2500[0];
        else
            c->pos = g_5c2500[FUN_456e00(c->f1054)];
        if (g_78024c == 0 || g_78024c == 2)
            c->pos.x = 0.0f - c->pos.x;
        FUN_44c190(&d, 0);
        FUN_40ef10(&c->pos, &d);
        FUN_43eb60(0x100, &c->pos, 0, 0, 0);
        c->vd28 = c->pos;
        c->f178 = 0.0f;
        c->f1c4 = 0.0f;
        FUN_43f730(&c->pos, &c->f5c, c->f5c);
        c->w260 = c->w64;
    }
    else
    {
        c->pos = g_5c2560;
        FUN_44c190(&d, 0);
        FUN_40ef10(&c->pos, &d);
        FUN_43eb60(0x100, &c->pos, 0, 0, 0);
        c->vd28 = c->pos;
        c->f178 = 0.0f;
        c->f1c4 = 0.0f;
        FUN_4a2ee0(c);
    }
    FUN_455e70(c);
}

KEEP_FUNCTION(FUN_4a5f10)
