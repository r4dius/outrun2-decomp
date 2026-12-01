// Game functions from 0x482f20 upwards (eighth batch).
#include "matching.h"
#include <stdlib.h>

void FUN_407930();
int FUN_453720(int);

struct Rep_48f4f0
{
    char up;
    char down;
};

struct Pad_48f4f0
{
    char pad0[0xc];
    short cur[4];
    short prev[4];
    int timer[4];
    Rep_48f4f0 rep[4];

    void FUN_48f4f0();
};

// NONMATCHING: the EXE copies the current axes through a pointer register and inverts the timer test
void Pad_48f4f0::FUN_48f4f0()
{
    FUN_407930();
    short *c = cur;
    prev[0] = c[0];
    prev[1] = c[1];
    prev[2] = c[2];
    prev[3] = c[3];
    c[0] = FUN_453720(3);
    cur[1] = FUN_453720(4);
    cur[2] = FUN_453720(5);
    cur[3] = FUN_453720(6);
    int *t = timer;
    Rep_48f4f0 *r = rep;
    int n;
    for (n = 4; n; n--)
    {
        if (*t >= 0)
        {
            if (!(abs(*c) > 0x40))
                *t = -1;
            else
                *t = *t - 1;
            r->up = 0;
            r->down = 0;
        }
        else if (abs(*c) <= 0x40)
        {
            r->up = 0;
            r->down = 0;
        }
        else if (*c > 0x40)
        {
            r->up = 1;
            r->down = 0;
            *t = 0x14;
        }
        else
        {
            r->up = 0;
            r->down = 1;
            *t = 0x14;
        }
        t++;
        c++;
        r++;
    }
}
KEEP_METHOD(void, Pad_48f4f0, FUN_48f4f0, ())

struct Track_4b5670
{
    int key;
    int f4;
};

struct Ctx_4b5670
{
    char pad0[4];
    int f4;
    char pad8[0x80];
    char (*mats)[0x40];
};

struct Node_4b5670
{
    unsigned int flags;
    char pad4[0xc];
    struct
    {
        float v[9];
    } xf;
    int f34;
    Track_4b5670 *tracks;
    int count;
    Node_4b5670 *children;
};
float FUN_513650(Track_4b5670 *, int);
void FUN_409ef0();
void FUN_40a2d0(void *);
void FUN_40a4e0(void *);
void FUN_40a0d0(void *);
void FUN_40a010();

// NONMATCHING: the EXE recomputes the address of the value block before each store
void FUN_4b5670(Ctx_4b5670 *ctx, Node_4b5670 *n)
{
    Track_4b5670 *tr = n->tracks;
    int i;
    if (tr)
    {
        for (i = 0; i < 10; i++)
        {
            if (tr[i].key)
            {
                float v = FUN_513650(&tr[i], ctx->f4);
                if (i == 9)
                {
                    if (v > 0.5f)
                        n->flags |= 0x100;
                    else
                        n->flags &= ~0x100;
                }
                else
                    ((float *)&n->xf)[i] = v;
            }
        }
    }
    if (n->flags & 0x100)
    {
        FUN_409ef0();
        FUN_40a2d0(&n->xf);
        FUN_40a4e0(&n->xf.v[3]);
        if (n->f34 != -1)
            FUN_40a0d0(ctx->mats[n->f34]);
        for (i = 0; i < n->count; i++)
            FUN_4b5670(ctx, &n->children[i]);
        FUN_40a010();
    }
}
KEEP_FUNCTION(FUN_4b5670)

struct Vec3_4a1a90
{
    float x;
    float y;
    float z;
};

struct Wheel_4a1a90
{
    unsigned char flags;
    char pad1[0x23];
    float f24;
    char pad28[0xc];
    float f34;
    char pad38[0x38];
    Vec3_4a1a90 f70;
};

struct Car_4a1a90
{
    char pad0[0x10];
    char f10[0x238];
    Wheel_4a1a90 *wheels[4];
};

struct Ctx_4a1a90
{
    char pad0[0x283];
    unsigned char f283;
};
void FUN_40a170(void *);
void FUN_40a820(Vec3_4a1a90 *, Vec3_4a1a90 *);
float FUN_40efd0(Vec3_4a1a90 *, Vec3_4a1a90 *);
float FUN_518110();
void FUN_518120(Car_4a1a90 *);
void FUN_518240(Ctx_4a1a90 *, Car_4a1a90 *);

// NONMATCHING: the EXE stores the zero x before loading the wheel load
void FUN_4a1a90(Ctx_4a1a90 *a, Car_4a1a90 *car)
{
    FUN_40a170(car->f10);
    Wheel_4a1a90 **w = car->wheels;
    int n;
    for (n = 4; n; n--)
    {
        Wheel_4a1a90 *s = *w;
        if (!(s->flags & 1) && a->f283 <= 0)
        {
            Vec3_4a1a90 v;
            v.x = 0.0f;
            v.y = s->f24;
            v.z = 0.0f;
            if (0.0f > v.y)
                v.y = 0.0f;
            FUN_40a820(&v, &v);
            float d = FUN_40efd0(&v, &s->f70);
            if (0.0f > d)
            {
                d = 0.0f;
                goto set;
            }
            if (3.402823466e+38f > d)
            {
            set:
                s->f34 = d / (FUN_518110() + 1.0f);
            }
        }
        w++;
    }
    FUN_518120(car);
    FUN_518240(a, car);
}
KEEP_FUNCTION(FUN_4a1a90)

struct Fx_465250
{
    void FUN_465250();
    void FUN_465860(void *, int, int, int, int, int, int, float, float, float, int);
    void FUN_465970();
};

struct Txt_1fe0
{
    virtual void v0();
    virtual void v1();

    void FUN_48ee70(int);
    void FUN_48e530(float, float);
};

struct Db_7c23e0
{
    bool FUN_4474e0(int);
};
extern Db_7c23e0 g_7c23e0;
extern char g_440033[];
extern char g_5cbf04[];
void FUN_48f280(Txt_1fe0 *, const char *, int, int);

struct Ent_4d4430
{
    char pad0[0x1c];
};

struct Scr_4d4430
{
    char pad0[0x3c];
    int f3c;
    char pad40[0x380 - 0x40];
    int f380;
    char pad384[0xb38 - 0x384];
    int fb38;
    Fx_465250 fx;
    char padb3d[0xbe0 - 0xb3d];
    int fbe0;
    char padbe4[0x1fe0 - 0xbe4];
    Txt_1fe0 text;

    void FUN_4d4430();
};

void Scr_4d4430::FUN_4d4430()
{
    fx.FUN_465250();
    int id = 0;
    if (fbe0 != 0xcf)
    {
        if (fbe0 < 0)
            id = *(int *)((char *)this + f380 * 0x1c + 0x3c);
        else
            id = f380 + fbe0;
    }
    if (g_7c23e0.FUN_4474e0(id))
    {
        fx.FUN_465860(g_440033, 0x14, 0x23, 0, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
        fb38 = 1;
    }
    else
    {
        fx.FUN_465860(g_440033, 0, 0xf, 0, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
        fb38 = 0;
    }
    if (fbe0 != 0xcf)
        fx.FUN_465970();
    text.v1();
    text.FUN_48ee70(9);
    FUN_48f280(&text, g_5cbf04, 0, -1);
    text.FUN_48e530(480.0f, 368.0f);
}
KEEP_METHOD(void, Scr_4d4430, FUN_4d4430, ())
