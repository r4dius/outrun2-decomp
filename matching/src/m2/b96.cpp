// Replay camera script interpreter.
#include "matching.h"

struct Vec3_486730
{
    float x, y, z;
};

struct Mat_486730
{
    float m[16];
};

struct Key_43d4d0
{
    int block;
    int kind;
    short line;
    short pad;
    int fc;
};

struct Node_486730
{
    char pad0[0x18];
    Vec3_486730 v18;
    Vec3_486730 v24;
    char pad30[0x40 - 0x30];
};

struct Step_653788
{
    int op;
    int a;
    int b;
    int c;
    int d;
    float e;
    float f;
    int pad1c[2];
    short time;
    short pad26;
    int pending;
};

struct Car_486730
{
    int f0;
    unsigned int flags;
    char pad8[0x14 - 8];
    Vec3_486730 pos;
    char pad20[0x2c - 0x20];
    short w2c;
    short w2e;
    short w30;
    char pad32[0x38 - 0x32];
    int f38;
    char pad3c[0x5c - 0x3c];
    Key_43d4d0 key;
    char pad6c[0x1f4 - 0x6c];
    int f1f4;
    char pad1f8[0x2dc - 0x1f8];
    float f2dc;
    char pad2e0[0xd28 - 0x2e0];
    Vec3_486730 vd28;
};

struct Cam_486730
{
    char pad0[0xbc];
    float fbc;
    float fc0;
};

struct Obj_799b38
{
    void *obj;
    char pad4[0x3c - 4];
};

extern Step_653788 *g_653788[];
extern unsigned char g_82e7d4;
extern Cam_486730 *g_79f574_c486730;
extern Car_486730 *g_799d18_c486730;
extern short g_82e7c4;
extern int g_82e7c8;
extern int g_82e7e4;
extern short g_82e7dc;
extern int g_82e7d0;
extern int g_82e7c0;
extern int g_82e7d8;
extern Node_486730 *g_780110_c486730[];
extern Obj_799b38 g_799b38_c486730[];

int FUN_4532e0();
int FUN_428320_c486730(int id, int pool, int f10);
int FUN_428460_c486730(int id, int pool, int f10, int start, int end);
int FUN_401000_c486730(int a, int b, int c);
void FUN_42e020_c486730(int a, float vol, int b);
void FUN_401050_c486730();
int FUN_401030_c486730(int);
char FUN_48b1e0();
float FUN_427aa0_c486730(int i);
int FUN_4493c0();
int FUN_450240();
int FUN_4249f0_c486730(unsigned int code);
void FUN_440bb0(int slot, void (*fn)());
void FUN_475720();
void FUN_4a8330();
int FUN_46c3f0();
bool FUN_4957f0();
int FUN_495b10();
bool FUN_48b310();
int FUN_48b320();
bool FUN_495490();
int FUN_4954f0();
void FUN_46c400(int);
void *FUN_44bec0();
void *FUN_44bea0();
void FUN_409f90(const void *m);
void FUN_40a240();
void FUN_40a7d0(Vec3_486730 *out, const Vec3_486730 *v);
void FUN_40a010();
int FUN_43d920(int *first, int *last, Key_43d4d0 *key, int hint);
void FUN_40f180(Vec3_486730 *out, const Vec3_486730 *a, float ta, const Vec3_486730 *b, float tb);
void FUN_40a410(float);
void FUN_40a0d0(Mat_486730 *m);
void FUN_449640(Vec3_486730 *out, const void *m);
short __stdcall FUN_4493b0(float x);
void FUN_440a10_c486730(int id, int v);
void FUN_440a30_c486730(int id, int v);
void FUN_487b70(void *obj, int id, int arg);
void FUN_41fb10_c486730();
void FUN_49a650(...);
void FUN_41c420_c486730();
void FUN_4a7d70(int a, int b);
void FUN_49f7c0(int a, int b);
void FUN_49f7d0(int a, int b);
void FUN_4502e0(int a);

void FUN_409f90_o(const void *m);
void FUN_40a010_o();
// NONMATCHING: register allocation: the EXE keeps 1 in ebx, 0 in edx and the car in edi, and spills the step cursor (0.58)
void FUN_486730()
{
    Step_653788 *s = g_653788[g_82e7d4];
    Cam_486730 *cam = g_79f574_c486730;
    Car_486730 *car = g_799d18_c486730;
    for (; s->time >= 0; s++)
    {
        if (!s->pending || s->time > g_82e7c4)
            continue;
        s->pending = 0;
        switch (s->op)
        {
        case 17:
            if (!(FUN_4532e0() == 1))
                FUN_428320_c486730(s->b, s->c, s->d);
            else
                FUN_428320_c486730(s->a, s->c, s->d);
            break;
        case 0:
            FUN_428320_c486730(s->a, s->b, s->c);
            break;
        case 24:
            if (!(FUN_4532e0() == 1))
                FUN_428460_c486730(s->b, s->c, s->d, (int)s->e, (int)s->f);
            else
                FUN_428460_c486730(s->a, s->c, s->d, (int)s->e, (int)s->f);
            break;
        case 23:
            FUN_428460_c486730(s->a, s->b, s->c, (int)s->e, (int)s->f);
            break;
        case 1:
            FUN_401000_c486730(s->a, s->b, s->c);
            break;
        case 2:
            FUN_42e020_c486730(s->a, s->e, s->b);
            break;
        case 3:
        {
            int v = s->a;
            if (!(v == 3))
                FUN_401030_c486730(v);
            else
                FUN_401050_c486730();
            break;
        }
        case 4:
            FUN_401000_c486730(s->a, FUN_48b1e0(), 1);
            FUN_42e020_c486730(s->a, FUN_427aa0_c486730(FUN_48b1e0()), 0);
            break;
        case 5:
            if (s->a == 0x16a && FUN_4493c0())
                break;
            if (FUN_450240() == 6)
                break;
            if (FUN_450240() == 7)
                break;
            FUN_4249f0_c486730(s->a);
            break;
        case 6:
            switch (s->a)
            {
            case 1:
                FUN_440bb0(8, FUN_475720);
                car->flags |= 0x800000;
                break;
            case 0:
                FUN_440bb0(8, FUN_4a8330);
                car->flags &= ~0x800000;
                break;
            }
            break;
        case 7:
            if ((FUN_46c3f0() && s->a == 1) || (FUN_4957f0() && FUN_495b10() == 2) ||
                (FUN_48b310() && FUN_48b320() < 0x3c) || (FUN_495490() && FUN_4954f0() < 0x3c))
            {
                FUN_46c400(0);
                Key_43d4d0 key = car->key;
                FUN_409f90_o(FUN_44bec0());
                FUN_40a240();
                Vec3_486730 p;
                FUN_40a7d0(&p, &car->vd28);
                FUN_40a010_o();
                if (0.0f > p.x)
                    key.kind = 0x64;
                else
                    key.kind = 0x65;
                int first;
                int last;
                FUN_43d920(&first, &last, &key, -1);
                Node_486730 *nodes = g_780110_c486730[key.block];
                Vec3_486730 a = nodes[first].v24;
                Vec3_486730 b = nodes[last].v18;
                FUN_40f180(&p, &b, 0.5f, &a, 0.5f);
                FUN_409f90_o(FUN_44bec0());
                FUN_40a7d0(&car->pos, &p);
                if (!(key.kind == 0x64))
                    FUN_40a410(-1.5707964f);
                else
                    FUN_40a410(1.5707964f);
                __declspec(align(16)) Mat_486730 m;
                FUN_40a0d0(&m);
                Vec3_486730 ang;
                FUN_449640(&ang, &m);
                car->w2c = FUN_4493b0(ang.y * 10430.378f);
                car->w2e = FUN_4493b0(ang.x * 10430.378f);
                car->w30 = FUN_4493b0(ang.z * 10430.378f);
                FUN_40a010_o();
            }
            else
            {
                void *mat;
                int v = s->a;
                if (v == 0)
                    mat = FUN_44bea0();
                else if (v == 1)
                    mat = FUN_44bec0();
                else
                    break;
                FUN_409f90_o(mat);
                Vec3_486730 z;
                z.x = 0.0f;
                z.y = 0.0f;
                z.z = 0.0f;
                FUN_40a7d0(&car->pos, &z);
                Vec3_486730 ang;
                FUN_449640(&ang, mat);
                car->w2c = FUN_4493b0(ang.y * 10430.378f);
                car->w2e = FUN_4493b0(ang.x * 10430.378f);
                car->w30 = FUN_4493b0(ang.z * 10430.378f);
                FUN_40a010_o();
            }
            break;
        case 8:
            g_82e7c8 = s->a;
            break;
        case 9:
            FUN_440a10_c486730(8, 1);
            FUN_440a10_c486730(0x181, 1);
            FUN_440a10_c486730(0x18d, 1);
            FUN_440a10_c486730(0x187, 1);
            FUN_440a10_c486730(0x20, 0xfa);
            FUN_440a10_c486730(0x11a, 0x1a);
            FUN_440a10_c486730(0x16a, 0x15);
            break;
        case 10:
            FUN_440a30_c486730(8, 1);
            FUN_440a30_c486730(0x181, 1);
            FUN_440a30_c486730(0x18d, 1);
            FUN_440a30_c486730(0x187, 1);
            FUN_440a30_c486730(0x20, 0xfa);
            FUN_440a30_c486730(0x11a, 0x1a);
            FUN_440a30_c486730(0x16a, 0x15);
            break;
        case 25:
            FUN_440a10_c486730(s->a, s->b);
            break;
        case 26:
            FUN_440a30_c486730(s->a, s->b);
            break;
        case 11:
            if (s->a == 1)
            {
                car->f38 = 0xff;
                car->f1f4 = 0x1e0;
            }
            else
            {
                car->f38 = 0;
                car->f1f4 = 0;
            }
            break;
        case 12:
            g_82e7e4 = s->a;
            g_82e7dc = (short)s->b;
            break;
        case 13:
            FUN_487b70(g_799b38_c486730[s->a].obj, s->b, 0);
            break;
        case 14:
            g_82e7d0 = s->a;
            break;
        case 15:
            g_82e7c0 = s->a;
            break;
        case 16:
            FUN_41fb10_c486730();
            FUN_49a650();
            break;
        case 18:
            FUN_49a650(0x16a, s->a);
            FUN_49a650(0x16b, s->a);
            break;
        case 19:
            cam->fbc = s->e;
            break;
        case 20:
            cam->fc0 = s->e;
            break;
        case 21:
            FUN_41fb10_c486730();
            FUN_41c420_c486730();
            FUN_4a7d70(s->a, s->b);
            break;
        case 22:
            FUN_49f7c0(s->a, s->b);
            break;
        case 27:
            FUN_49f7d0(s->a, s->b);
            break;
        case 28:
        case 29:
            FUN_4502e0(s->a);
            break;
        case 30:
            car->f2dc = 0.0f;
            g_82e7d8 = 0;
            break;
        }
    }
}
KEEP_FUNCTION(FUN_486730)
