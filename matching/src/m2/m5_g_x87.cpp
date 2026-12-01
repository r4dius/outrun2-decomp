// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
// Game functions from 0x482f20 upwards built with x87 float code.
#include <string.h>

struct Bar_48caf0
{
    float FUN_48caf0();
};

struct Text_4edcc0
{
    void FUN_4edcc0(int, int);
    void FUN_4edb90();
    void FUN_4edcf0(const char *);
};

extern float g_697d74;

struct Entry_4dfd10
{
    char pad0[0x780];
    Bar_48caf0 bar;
    char pad781[0x1a30 - 0x781];
    Text_4edcc0 score;
    char pad1a31[0x1abc - 0x1a31];
    Text_4edcc0 name;
    char pad1abd[0x1b58 - 0x1abd];
    char f1b58[0x10];

    void FUN_4dfd10();
};

void Entry_4dfd10::FUN_4dfd10()
{
    char buf[0xc];
    unsigned int i;
    g_697d74 = bar.FUN_48caf0() + 34.0f;
    score.FUN_4edcc0(0x150, (int)g_697d74);
    score.FUN_4edb90();
    name.FUN_4edcc0(0x150, (int)(g_697d74 + 17.0f));
    strncpy(buf, f1b58, 8);
    for (i = 0; i < strlen(f1b58); i++)
        buf[i] = '#';
    name.FUN_4edcf0(buf);
    name.FUN_4edb90();
}
KEEP_METHOD(void, Entry_4dfd10, FUN_4dfd10, ())

struct Flags_4832f0
{
    unsigned int b0 : 1;
    unsigned int b1 : 1;
    unsigned int kind : 5;
};
struct Car_cam
{
    char pad0[0x2f0];
    Flags_4832f0 f2f0;
    char pad2f4[0xd18 - 0x2f4];
    int fd18;
    char padd1c[0xd68 - 0xd1c];
    short fd68;
};
struct Cam_cam
{
    char pad0[0x340];
    short w340;
    short w342;
    short w344;
    short w346;
    short w348;
    char pad34a[0x360 - 0x34a];
    unsigned char b360;
};
struct Net_7f9460
{
    int FUN_55a930();
};
extern Net_7f9460 g_7f9460;
extern int g_780258;
float FUN_4f6580(signed char);

// Register convention: car in edi, camera in esi (callers 4858d0 and 485b40 of Matching 2).
// NONMATCHING: the EXE places the net-race branch (b360 = 0) after the return and keeps the shifted flags in eax
void FUN_4832f0(Car_cam *car, Cam_cam *c)
{
    int net = 0;
    if (g_7f9460.FUN_55a930() && car->fd18 > 0)
        net = 1;
    else if (!car->f2f0.b0)
        return;
    if (car->fd68 > 2)
    {
        short v = (short)(1 - (int)(FUN_4f6580(car->f2f0.kind) * (-60.2f)));
        c->w346 = v;
        c->w348 = v;
    }
    if (!net)
    {
        int kind = car->f2f0.kind;
        if (kind != 1 && kind != 2 && kind != 5)
            return;
        c->b360 = car->f2f0.kind;
    }
    else
        c->b360 = 0;
    short w = (short)(1 - (int)(FUN_4f6580(c->b360) * (-60.2f)));
    c->w340 = w;
    c->w342 = w;
    c->w344 = g_780258 ? 0x5a : 0;
}
