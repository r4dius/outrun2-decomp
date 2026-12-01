#include "matching.h"
#include <math.h>

struct Vec3_b22
{
    float x, y, z;
};

struct Obj_4aa7d0
{
    char pad[0x30];
    Vec3_b22 pos;
    char pad3c[0x50 - 0x3c];
    float alpha;
    char pad54[0x60 - 0x54];
    int f60;
    char pad64[0x74 - 0x64];
    float f74;
    int f78;
    int f7c;
    int f80;
    float f84;
    float f88;
    float f8c;
    float f90;
    float f94;
    float f98;
    float f9c;
    int fa0;
    int fa4;
    int fa8;
    int fac;
    int fb0;
    float fb4;
    float fb8;
    float fbc;
    float fc0;
};

Obj_4aa7d0 *FUN_4f0660();
void FUN_429780(int, int *, int *);
void FUN_409f90(void *);
void FUN_40a7d0(Vec3_b22 *, Vec3_b22 *);
void FUN_40a010();
int FUN_43f370(Vec3_b22 *);
int FUN_43e790(int);

void FUN_4aa7d0()
{
    Obj_4aa7d0 *o = FUN_4f0660();
    o->f80 = -1;
    o->f60 = -1;
    o->f9c = 3.0f;
    o->f78 = 0xd6;
    o->f7c = 0;
    o->f84 = 0.0f;
    o->f88 = 0.0f;
    o->f8c = 0.0f;
    o->f90 = 0.0f;
    o->f94 = 0.0f;
    o->f98 = 0.0f;
    o->f74 = 0.0f;
    o->fa0 = 1;
    FUN_429780(0x2c0002, &o->fac, &o->fb0);
    o->fa8 = o->fac;
    o->alpha = 1.0f;
    FUN_409f90(o);
    Vec3_b22 in;
    Vec3_b22 out;
    in.x = 3.0f;
    in.z = 0.0f;
    in.y = 0.0f;
    FUN_40a7d0(&out, &in);
    o->fb4 = out.x;
    o->fb8 = out.z;
    in.x = -3.0f;
    FUN_40a7d0(&out, &in);
    o->fbc = out.x;
    o->fc0 = out.z;
    FUN_40a010();
    o->fa4 = FUN_43e790(FUN_43f370(&o->pos));
}

KEEP_FUNCTION(FUN_4aa7d0)

struct Node_482b90
{
    char pad[8];
    int f8;
    int fc;
    int f10;
    int f14;
    int f18;

    Node_482b90()
    {
        fc = 0;
        f10 = 0;
        f14 = 0;
        f18 = 0;
        f8 = 1;
    }
    void FUN_482980();
    void FUN_482920();
};

struct Slot_482b90
{
    int a;
    int b;
    int c;
    int d;
};

extern unsigned char g_64f0ce;

struct Track_482b90
{
    char pad[0x78];
    Node_482b90 *list;
    Node_482b90 *list2;
    char pad80[0x88 - 0x80];
    int f88;
    char pad8c[0x90 - 0x8c];
    Slot_482b90 slots[2];
    char padb0[0x100 - 0xb0];
    int stats[15];
    char pad13c[0x148 - 0x13c];
    int f148;
    char pad14c[0x168 - 0x14c];
    int mode;
    int f16c;
    int f170;
    char pad174[0x57fc - 0x174];
    int f57fc;
    int f5800;
    int f5804;

    void FUN_481250(int);
    void FUN_482340();
    void FUN_4ff030(int, int);
    void FUN_4fd490();
    void FUN_482b90(int mode);
};

void Track_482b90::FUN_482b90(int mode)
{
    FUN_481250(g_64f0ce);
    g_64f0ce = 0;
    int n = 2;
    int i = 0;
    do
    {
        slots[i].a = 0;
        slots[i].b = 0;
        slots[i].c = 1;
        i++;
    } while (--n);
    f148 = 0;
    this->mode = mode;
    Node_482b90 *old = list;
    if (old)
    {
        old->FUN_482980();
        operator delete(old);
        list = 0;
        f88 = 0;
    }
    list = new Node_482b90;
    f88 = 0;
    FUN_482340();
    old = list2;
    if (old)
    {
        old->FUN_482920();
        operator delete(old);
    }
    list2 = new Node_482b90;
    if (list2)
        list2->f8 = 0;
    f57fc = 0;
    f5800 = 0;
    f5804 = 0;
    for (int j = 0; j < 0x42; j++)
        FUN_4ff030(j, 1);
    FUN_4fd490();
    f16c = 0;
    f170 = -1;
    for (int k = 0; k < 15; k++)
        stats[k] = 0;
}

KEEP_METHOD(void, Track_482b90, FUN_482b90, (int))

struct Disk_7f9460
{
    int FUN_55a930();
};

extern Disk_7f9460 g_7f9460;
int FUN_43f8e0();
void FUN_440330(int, int);
void FUN_4401d0(int);
void FUN_440a30(int, int);
void FUN_4489c0();
void FUN_44c3d0();
void FUN_44a1a0();
void FUN_43de50(int);
void FUN_4f11b0(int);
void FUN_4f0600(int);
void FUN_46fc30(int);
void FUN_4f2210();
extern int g_780258;

void FUN_49a4f0()
{
    if (FUN_43f8e0() != 0x19)
        return;
    FUN_440330(8, 0x18);
    FUN_440330(0x16a, 0x15);
    FUN_4401d0(0x18a);
    FUN_4401d0(0x167);
    FUN_4401d0(0x181);
    FUN_4401d0(0x186);
    FUN_4401d0(0x187);
    FUN_4401d0(0x18d);
    FUN_4401d0(0x184);
    FUN_4401d0(0x17f);
    FUN_4401d0(0x183);
    FUN_4401d0(6);
    int mode = g_780258;
    if (mode == 4 || mode == 6)
        FUN_4401d0(0x191);
    else if (g_7f9460.FUN_55a930())
        FUN_4401d0(0x190);
    else if (mode == 9)
        FUN_4401d0(0x192);
    else if (mode == 7)
        FUN_4401d0(0x193);
    else if (mode == 8)
        FUN_4401d0(0x194);
    FUN_440a30(0x182, 1);
    FUN_4489c0();
    FUN_44c3d0();
    FUN_44a1a0();
    FUN_43de50(0);
    FUN_43de50(1);
    FUN_43de50(2);
    FUN_43de50(3);
    FUN_4f11b0(0);
    FUN_4f11b0(1);
    FUN_4f11b0(2);
    FUN_4f0600(0);
    FUN_4f0600(1);
    FUN_4f0600(2);
    FUN_46fc30(0);
    FUN_46fc30(1);
    FUN_4f2210();
}

KEEP_FUNCTION(FUN_49a4f0)

extern int g_83db20;
extern char g_5c2488[];
int FUN_453310();
int FUN_4bfb20();
void FUN_43f8c0(int);
void FUN_4249f0(int);
void FUN_4b7630();
void FUN_4b72f0(int);
int FUN_42df90();
int FUN_4299a0();
void FUN_43f900(int);
void FUN_440110(int, int);
void FUN_45a840();
int FUN_4552f0();
int FUN_45a920();
void FUN_42cc00(int, int);
void FUN_42cce0(const char *);
int FUN_458c10();
int FUN_43f910();
int FUN_458c80();
int FUN_43fa90();

// NONMATCHING: EXE lays out the (A || B) block right after the tests (je skips it); 3052 moves that block after the rest
void FUN_49e8b0()
{
    switch (g_83db20)
    {
    case 0:
        if (FUN_453310() || FUN_4bfb20())
        {
            FUN_43f8c0(7);
            FUN_4249f0(5);
            FUN_4b7630();
            FUN_4b72f0(1);
            return;
        }
        if (FUN_42df90() && FUN_4299a0())
        {
            FUN_43f900(0x4b0);
            FUN_440110(3, 0x2f);
            g_83db20 = 1;
            FUN_4b7630();
        }
        return;
    case 1:
        FUN_45a840();
        if (FUN_4552f0())
        {
            FUN_43f8c0(6);
            g_83db20 = 0;
            FUN_4b72f0(1);
            return;
        }
        if (!FUN_45a920())
        {
            FUN_42cc00(0x10, 0x14);
            FUN_42cce0(g_5c2488);
            return;
        }
        g_83db20 = 2;
    case 2:
        if (FUN_453310() || FUN_4bfb20())
        {
            FUN_43f8c0(7);
            FUN_4249f0(5);
            g_83db20 = 0;
            FUN_4b72f0(1);
        }
        else if (FUN_458c10())
        {
            FUN_43f8c0(2);
            g_83db20 = 0;
        }
        else
        {
            if (FUN_43f910() < 0xb4 && FUN_458c80())
                FUN_43f900(0);
            if (FUN_43fa90())
            {
                FUN_43f8c0(3);
                g_83db20 = 0;
            }
        }
        break;
    }
}

KEEP_FUNCTION(FUN_49e8b0)

struct Mat_b22
{
    float m[16];
};

struct Cam_484c90
{
    char pad[0xa0];
    float fov_y;
    float fov_x;
    char pada8[0xb0 - 0xa8];
    float scale_x;
    float scale_y;
    float znear;
    float zfar;
    float c0;
    float c4;
    float c8;
    char padcc[0xf8 - 0xcc];
    Vec3_b22 eye;
    char pad104[0x128 - 0x104];
    float pitch;
    float yaw;
    float roll;
    char pad134[0x140 - 0x134];
    Mat_b22 view;
    Mat_b22 prev;
    Mat_b22 inverse;
};

void FUN_409ef0();
void FUN_483c10(Cam_484c90 *);
void FUN_40a980(float, float, float, float, float, float);
void FUN_409df0(int);
void FUN_409e00(int);
void FUN_409f30();
void FUN_40a440(float);
void FUN_40a3e0(float);
void FUN_40a410(float);
void FUN_40a310(Vec3_b22 *);
void FUN_40a0d0(Mat_b22 *);
void FUN_40a240();

void FUN_484c90(Cam_484c90 *cam, int rebuild, int refresh)
{
    FUN_409ef0();
    if (refresh)
        FUN_483c10(cam);
    FUN_40a980(cam->fov_y, cam->znear, cam->zfar, cam->c0, cam->c4, cam->c8);
    FUN_409df0(1);
    FUN_409e00(1);
    FUN_40a010();
    if (rebuild)
    {
        FUN_409f30();
        FUN_40a440(0.0f - cam->roll);
        FUN_40a3e0(0.0f - cam->pitch);
        FUN_40a410(0.0f - cam->yaw);
        FUN_40a310(&cam->eye);
        cam->prev = cam->view;
        FUN_40a0d0(&cam->view);
    }
    else
        FUN_409f90(&cam->view);
    FUN_409df0(0);
    FUN_409e00(0);
    FUN_40a010();
    FUN_409f90(&cam->view);
    FUN_40a240();
    FUN_40a0d0(&cam->inverse);
    FUN_40a010();
    cam->scale_y = 240.0f / tan(cam->fov_y * 0.5f);
    cam->scale_x = 320.0f / tan(cam->fov_x * 0.5f);
}

KEEP_FUNCTION(FUN_484c90)
