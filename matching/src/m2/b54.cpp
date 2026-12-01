#include "matching.h"
#include "d3d9_min.h"

extern IDirect3DDevice9 *g_89bd60_device;
extern int g_7d2614;
extern int g_7d25f0;
void FUN_40ed60();
void FUN_40ec70(int);
void FUN_410670();
void FUN_40d840(int);
void FUN_40bd80_o(int);
void FUN_43fb40(int, int, int);
void FUN_40be70(int);

struct View_449220
{
    int v[6];
};

void FUN_449220()
{
    View_449220 vp;
    g_89bd60_device->GetViewport(&vp);
    if (!g_7d2614)
        FUN_40ed60();
    FUN_40ec70(1);
    g_7d25f0 = 3;
    FUN_410670();
    FUN_40d840(0);
    FUN_40bd80_o(3);
    FUN_43fb40(8, 0x187, 0x187);
    FUN_40be70(3);
    g_7d25f0 = 5;
    FUN_410670();
    FUN_40d840(1);
    FUN_40bd80_o(5);
    FUN_43fb40(0x20, 0x183, 0x183);
    FUN_43fb40(0x20, 0x186, 0x186);
    FUN_43fb40(0x20, 0x20, 0x119);
    FUN_43fb40(0x20, 0x190, 0x190);
    FUN_43fb40(0x20, 0x18c, 0x18c);
    FUN_40be70(5);
    g_89bd60_device->SetViewport(&vp);
}

KEEP_FUNCTION(FUN_449220)

struct Vec3_40f480
{
    float x, y, z;
};

struct Frame_780110
{
    float f[16];
};

extern Frame_780110 *g_780110[];
void FUN_409ef0();
void FUN_40a010();
float *FUN_44bed0(int);
void FUN_40a170(float *);
void FUN_40a7d0(Vec3_40f480 *, const Vec3_40f480 *);

void FUN_43d1d0(int row, int set, Vec3_40f480 *o0, Vec3_40f480 *o1, Vec3_40f480 *o2, Vec3_40f480 *o3)
{
    float m[12];
    Frame_780110 *f = &g_780110[set][row];
    m[0] = f->f[0];
    m[1] = f->f[1];
    m[2] = f->f[2];
    m[3] = f->f[3];
    m[4] = f->f[4];
    m[5] = f->f[5];
    m[6] = f->f[6];
    m[7] = f->f[7];
    m[8] = f->f[8];
    m[9] = f->f[9];
    m[10] = f->f[10];
    m[11] = f->f[11];
    FUN_409ef0();
    FUN_40a170(FUN_44bed0(set));
    FUN_40a7d0(o0, (Vec3_40f480 *)&m[0]);
    FUN_40a7d0(o1, (Vec3_40f480 *)&m[3]);
    FUN_40a7d0(o2, (Vec3_40f480 *)&m[6]);
    FUN_40a7d0(o3, (Vec3_40f480 *)&m[9]);
    FUN_40a010();
}

KEEP_FUNCTION(FUN_43d1d0)
