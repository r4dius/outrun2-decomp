// Game functions of the m3 share (hundred-and-twenty-first batch).
#include "matching.h"

struct Vec3_520bd0
{
    float x, y, z;
};

struct Model_520bd0
{
    void FUN_520bd0(Vec3_520bd0 *pos, Vec3_520bd0 *dir);
};

struct Item_m3dq
{
    int f0;
    int f4;
    int f8;
    int fc;
    int type;
    int idx;
    int f18;
    int f1c;
    int mode;
    char pad24[0x2c - 0x24];
};
extern Item_m3dq g_85b358[];
extern int g_85b350;

struct Obj_m3dq
{
    char pad0[0x40];
    Vec3_520bd0 pos;
    char pad4c[0x10];
    int kind;
    char pad60[0x24];
    float f84;
    char pad88[0x28];
    Vec3_520bd0 dir;
    int fbc;
    int fc0;
};

struct Slot_m3dq
{
    Obj_m3dq *obj;
    char pad4[0x38];
};
extern Slot_m3dq g_799b38[];
extern unsigned char g_79fb48[];

void FUN_409f30();
void FUN_4044a0();
void FUN_4044e0(int);
void FUN_409df0(int);
void FUN_4052b0();
void FUN_4052c0();
void FUN_4044c0();
void FUN_40a010();
void FUN_40a020();
void FUN_40a2d0(Vec3_520bd0 *);
void FUN_40a360(float, float, float);
void FUN_449800(Vec3_520bd0 *, Vec3_520bd0 *);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
void FUN_405360(int, int, int, int, int, int);

struct Hook_50ada0
{
    void FUN_49a650();
    void FUN_50ada0();
};

void Hook_50ada0::FUN_50ada0()
{
    int i;
    FUN_49a650();
    FUN_409f30();
    FUN_4044a0();
    FUN_4044e0(9);
    FUN_409df0(6);
    FUN_4052b0();
    for (i = 0; i < g_85b350; i++)
    {
        if (g_85b358[i].idx >= 0 && g_85b358[i].type == 9 && g_85b358[i].mode == 1)
        {
            if ((g_79fb48[g_85b358[i].idx] & 3) != 2)
            {
                g_85b358[i].idx = -2;
                return;
            }
            Obj_m3dq *o = g_799b38[g_85b358[i].idx].obj;
            Vec3_520bd0 p;
            Vec3_520bd0 r;
            if (o && o->kind == 0x3d)
            {
            if (o->fc0 && o->fbc)
            {
                p = o->pos;
                p.y += 2.0f;
                FUN_40a020();
                FUN_40a2d0(&p);
                FUN_40a360(1.0f, 1.0f, 1.0f);
                FUN_449800(&r, &o->dir);
                FUN_40a410(r.y);
                FUN_40a3e0(r.x - 1.5707964f);
                FUN_40a440(r.z);
                FUN_405360(0x1ee0005, 0, 0, 0, -1, 0);
            }
            else if (o->fc0)
            {
                ((Model_520bd0 *)&g_85b358[i])->FUN_520bd0(&p, 0);
                FUN_40a020();
                FUN_40a2d0(&p);
                FUN_40a360(0.75f, 0.75f, 0.75f);
                FUN_449800(&r, &o->dir);
                FUN_40a410(r.y);
                FUN_40a3e0(r.x);
                FUN_40a440(o->f84);
                FUN_405360(0x1ee0003, 0, 0, 0, -1, 0);
            }
            }
        }
    }
    FUN_4052c0();
    FUN_4044c0();
    FUN_40a010();
}
KEEP_METHOD(void, Hook_50ada0, FUN_50ada0, ())
