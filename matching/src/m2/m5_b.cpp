// Game functions from 0x482f20 upwards (second batch).
#include "matching.h"
#include <stdio.h>
#include <string.h>

extern int g_656234;
char FUN_48b140();
char FUN_48b180();
char FUN_48b1a0();
int __stdcall FUN_450580(bool, bool, int);

struct Sys_7b17f8
{
    void FUN_447f60(int, int);
};
extern Sys_7b17f8 g_7b17f8;

void FUN_48b3d0()
{
    if (g_656234 < 0x3c)
    {
        int a = FUN_48b140();
        bool b = FUN_48b180() == 1;
        bool c = FUN_48b1a0() == 1;
        g_7b17f8.FUN_447f60(g_656234, FUN_450580(b, c, a));
    }
}
KEEP_FUNCTION(FUN_48b3d0)

void FUN_42ca60(int);
void FUN_42ccb0(int);
void FUN_42cb90(int, int);
void FUN_42cce0(const char *, const char *);
extern int g_842104;
extern const char *g_5c4c00_names[];
extern char g_6270ec[];

void FUN_4af220()
{
    FUN_42ca60(0);
    FUN_42ccb0(0xe);
    int x = 0x19 - strlen(g_5c4c00_names[g_842104]) / 2;
    if (x < 3)
        x = 3;
    FUN_42cb90(x, 0x14);
    FUN_42cce0(g_6270ec, g_5c4c00_names[g_842104]);
}
KEEP_FUNCTION(FUN_4af220)

struct Vec3_487790
{
    float x;
    float y;
    float z;
};
float FUN_40eeb0(Vec3_487790 *);

void FUN_487790(float ax, float az, float bx, float bz, float *outx, float *outz)
{
    Vec3_487790 v;
    v.x = ax - bx;
    v.y = 0.0f;
    v.z = az - bz;
    float z = FUN_40eeb0(&v) == 0.0f ? 1.0f : v.z;
    *outx = v.x;
    *outz = z;
}
KEEP_FUNCTION(FUN_487790)

extern int g_84210c_blk[9];
extern float g_842110;
extern float g_842114;
extern float g_842118;
extern int g_84211c;
extern float g_842120;
extern float g_842124;

// NONMATCHING: store order of the zeroed block and float constants
void FUN_4af420()
{
    memset(g_84210c_blk, 0, sizeof(g_84210c_blk));
    g_842110 = 0.0f;
    g_842114 = 1.0f;
    g_842118 = -1.0f;
    g_84211c = 1;
    g_842120 = 0.0f;
    g_842124 = -1.0f;
}
KEEP_FUNCTION(FUN_4af420)

extern int g_844908;
extern int g_688b38;
extern char g_5c2120[];
extern char g_5b0334[];
void FUN_4ba9d0(int, int, int, char *, int, float);

void FUN_4bd9b0(int t)
{
    if (g_844908 < g_688b38)
    {
        char buf[8];
        int n = (int)(t * 0.016611295f + 0.34f);
        int x;
        if (n < 100)
        {
            x = 0x12d;
            sprintf(buf, g_5c2120, n);
        }
        else
        {
            x = 0x114;
            sprintf(buf, g_5b0334, n);
        }
        FUN_4ba9d0(0, x, 0x59, buf, 9, 1.0f);
    }
}
KEEP_FUNCTION(FUN_4bd9b0)

extern float g_842838;
extern float g_5a91b8;
extern int g_84283c;

struct Quad_4b7180
{
    int flags;
    char pad4[0x10];
    float w;
    float h;
    char pad1c[0x10];
    int color;
    char pad30[0x18];
};
void FUN_42a070(Quad_4b7180 *);
void FUN_42cfe0(Quad_4b7180 *, float);

// NONMATCHING: the EXE converts with __ftol2 and no zero extension before the shift; only an unsigned char cast gets __ftol2 here (adds movzx)
void FUN_4b7180()
{
    if (g_842838 > 0.0f)
    {
        Quad_4b7180 q;
        FUN_42a070(&q);
        q.flags = 0x3000a;
        q.color = (unsigned char)(g_842838 * 255.0f) << 24 | (g_84283c & 0xffffff);
        q.w = 80.0f;
        q.h = 60.0f;
        FUN_42cfe0(&q, 2.0f);
    }
}
KEEP_FUNCTION(FUN_4b7180)

void FUN_455710();
int FUN_4556f0();
void FUN_45a840();

void FUN_42deb0(int, int);

void FUN_49e790()
{
    FUN_42deb0(0x13, 9);
    FUN_455710();
    if (FUN_4556f0())
        FUN_45a840();
}
KEEP_FUNCTION(FUN_49e790)

extern int g_83db1c;
int FUN_43fa90();
int FUN_42df70(int);
void FUN_43f900(int);
void FUN_440110(int, int);
void FUN_43f8c0(int);

void FUN_49e7b0()
{
    switch (g_83db1c)
    {
    case 2:
        if (FUN_43fa90())
        {
            FUN_43f8c0(0x20);
            g_83db1c = 0;
        }
        break;
    case 0:
        if (FUN_42df70(0x13))
        {
            FUN_43f900(0x258);
            FUN_440110(3, 0x2e);
            g_83db1c = 2;
        }
        break;
    }
}
KEEP_FUNCTION(FUN_49e7b0)
