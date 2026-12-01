#include "matching.h"
#include <string.h>
// Car model node tree: applies node transforms and routes special nodes to the car parts.

struct Vec3_4b5750
{
    float x;
    float y;
    float z;
};

struct Node_4b5750
{
    unsigned int flags;
    int f4;
    int id;
    const char *name;
    Vec3_4b5750 pos;
    Vec3_4b5750 rot;
    char pad28[0x14];
    int count;
    Node_4b5750 *children;
};

struct Car_4b5750
{
    char pad0[0x32];
    short w32;
    char pad34[0xc];
    short w40;
    short w42;
    short w44;
    short w46;
    char pad48[0x68];
    char model[0xb4];
    short w164;
    short w166;
    char pad168[0x1c8];
    unsigned int parts;
};

struct Wheel_4b5750
{
    char pad0[8];
    int side;
};

extern Car_4b5750 *g_799d18;
extern Wheel_4b5750 *g_79f010;
extern Wheel_4b5750 *g_79f04c;
extern const char g_5c6908[10];
extern const float g_6282c0;

void FUN_409ef0();
void FUN_40a010();
void FUN_40a290(float x, float y, float z);
void FUN_40a2d0(const Vec3_4b5750 *v);
void FUN_40a4e0(const Vec3_4b5750 *v);
void FUN_40a0d0(void *);
void FUN_514880(Wheel_4b5750 *w, const Vec3_4b5750 *v, int second);
void FUN_4208a0(int count, const Vec3_4b5750 *pos, unsigned int color);
void FUN_405360(int id, int temporary, int list, int count, int frames, int flag);
int __stdcall FUN_4493b0(float x);

int __stdcall FUN_4493b0_o(float x);
// NONMATCHING: the EXE compares the name bytewise (cmpsb) and swaps esi/edi for the node pointers
void FUN_4b5750(void *ctx, Node_4b5750 *n)
{
    FUN_409ef0();
    if (n->id != -1 && (n->flags & 0x100) && !memcmp(n->name, g_5c6908, 10))
        FUN_40a290(-0.045f, 0.056f, 0.0f);
    FUN_40a2d0(&n->pos);
    FUN_40a4e0(&n->rot);
    int id = n->id;
    if (id >= 0xbd0000 && id <= 0xbd001b)
    {
        Car_4b5750 *car = g_799d18;
        int bit = id & 0xffff;
        if (n->flags & 0x100)
            car->parts |= bit;
        else
            car->parts &= ~bit;
        switch (n->id - 0xbd0000)
        {
        case 0:
            FUN_40a0d0(car->model);
            break;
        case 1:
            car->w164 = (short)FUN_4493b0_o(n->rot.y * g_6282c0);
            break;
        case 2:
            car->w166 = (short)FUN_4493b0_o(n->rot.y * g_6282c0);
            break;
        case 7:
            car->w32 = (short)FUN_4493b0_o(n->rot.y * g_6282c0);
            break;
        case 8:
            car->w40 = (short)FUN_4493b0_o(n->rot.x * g_6282c0);
            break;
        case 12:
            car->w42 = (short)FUN_4493b0_o(n->rot.x * g_6282c0);
            break;
        case 16:
            car->w44 = (short)FUN_4493b0_o(n->rot.x * g_6282c0);
            break;
        case 20:
            car->w46 = (short)FUN_4493b0_o(n->rot.x * g_6282c0);
            break;
        }
        for (int i = 0; i < n->count; i++)
            FUN_4b5750(ctx, &n->children[i]);
    }
    else if (id >= 0xbd001c && id <= 0xbd001f)
    {
        Wheel_4b5750 *a = g_79f010;
        Wheel_4b5750 *b = g_79f04c;
        if (a->side != 0x10)
        {
            Wheel_4b5750 *t = a;
            a = b;
            b = t;
        }
        switch (id - 0xbd001c)
        {
        case 0:
            FUN_514880(a, &n->rot, 0);
            break;
        case 1:
            FUN_514880(a, &n->rot, 1);
            break;
        case 2:
            FUN_514880(b, &n->rot, 0);
            break;
        case 3:
            FUN_514880(b, &n->rot, 1);
            break;
        }
    }
    else if (id == 0xbd0020)
    {
        if (n->flags & 0x100)
            FUN_4208a0(0x60, &n->pos, 0x80ecdfcb);
    }
    else if (n->flags & 0x100)
    {
        if (id != -1)
            FUN_405360(id, 0, 0, 0, -1, 0);
        for (int i = 0; i < n->count; i++)
            FUN_4b5750(ctx, &n->children[i]);
    }
    FUN_40a010();
}
KEEP_FUNCTION(FUN_4b5750)
