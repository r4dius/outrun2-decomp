#include "matching.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

int FUN_43d950(int index, char mirrored, char second)
{
    int r;
    if (mirrored)
    {
        switch (index)
        {
        case 0:
            r = 15;
            break;
        case 1:
            r = 21;
            break;
        case 2:
            r = 24;
            break;
        case 3:
            r = 17;
            break;
        case 4:
            r = 16;
            break;
        case 5:
            r = 20;
            break;
        case 6:
            r = 23;
            break;
        case 7:
            r = 18;
            break;
        case 8:
            r = 19;
            break;
        case 9:
            r = 22;
            break;
        case 10:
            r = 29;
            break;
        case 11:
            r = 25;
            break;
        case 12:
            r = 27;
            break;
        case 13:
            r = 28;
            break;
        case 14:
            r = 26;
            break;
        }
    }
    else
    {
        switch (index)
        {
        case 0:
            r = 0;
            break;
        case 1:
            r = 1;
            break;
        case 2:
            r = 3;
            break;
        case 3:
            r = 6;
            break;
        case 4:
            r = 8;
            break;
        case 5:
            r = 9;
            break;
        case 6:
            r = 5;
            break;
        case 7:
            r = 2;
            break;
        case 8:
            r = 4;
            break;
        case 9:
            r = 7;
            break;
        case 10:
            r = 10;
            break;
        case 11:
            r = 11;
            break;
        case 12:
            r = 12;
            break;
        case 13:
            r = 14;
            break;
        case 14:
            r = 13;
            break;
        }
    }
    if (second)
        r += 0x1e;
    return r;
}

KEEP_FUNCTION(FUN_43d950)

struct Options_453440
{
    unsigned short version;
    char data[0x94 - 2];
    unsigned short sum;
    short pad96;
};

struct Records_453440
{
    unsigned short version;
    char data[0x2bc8 - 2];
};

struct Save_453440
{
    unsigned short version;
    char b[44];
    unsigned short sum;
    Options_453440 options;
    Records_453440 records;
};

extern Save_453440 *g_63960c_s;
extern char g_5a79b0[];
extern char g_5a7b14[];
extern char g_5a7b18[];
extern char g_5a7afc[];
extern char g_5a7aec[];
extern int g_7d676c;
unsigned int FUN_47f110();
void FUN_4021b0(char *, ...);
unsigned int __fastcall FUN_452be0(unsigned short *p, unsigned int len);
void FUN_452b80();
void FUN_453210();
void FUN_4f3ea0();
void FUN_4f3ad0();

// NONMATCHING: 3052 keeps 0x2020202 in a register (same as FUN_452b80), free(0) pushes an immediate
void FUN_453440()
{
    Save_453440 *s = g_63960c_s;
    Records_453440 *records = &s->records;
    Options_453440 *options = &s->options;
    if (!FUN_47f110())
    {
        memset(s, 0, 0x30);
        s->version = 11;
        memset(&s->b[0], 2, 4);
        s->b[7] = 0;
        s->b[11] = 0;
        s->b[14] = 0;
        s->b[16] = 0;
        s->b[15] = 0;
        s->b[17] = 2;
        s->b[18] = 2;
        s->b[5] = 1;
        s->b[4] = 1;
        s->b[6] = 1;
        s->b[8] = 1;
        s->b[9] = (char)0x80;
        s->b[10] = 1;
        s->b[12] = 1;
        s->b[13] = 1;
        char *tail = &s->b[19];
        memset(tail, 2, 4);
        FUN_4f3ea0();
        FUN_453210();
        memset(options, 0, sizeof(*options));
        options->version = 0x12;
        FUN_4f3ad0();
        return;
    }
    FILE *f = fopen(g_5a79b0, g_5a7b14);
    if (f)
    {
        fread(&g_63960c_s->records, 0x2bc8, 1, f);
        fclose(f);
    }
    if (records->version != 1)
    {
        memset(options, 0, sizeof(*options));
        options->version = 0x12;
        if (FUN_47f110())
        {
            FUN_4021b0(g_5a7b18);
            Save_453440 *t = g_63960c_s;
            t->options.sum = 0;
            t->options.sum = FUN_452be0(&t->options.version, 0x98);
        }
        FUN_452b80();
        if (FUN_47f110())
        {
            FUN_4021b0(g_5a7afc);
            Save_453440 *t = g_63960c_s;
            t->sum = 0;
            t->sum = FUN_452be0(&t->version, 0x30);
        }
        void *p = malloc(0x300200);
        FUN_4021b0(g_5a7aec, p);
        p = 0;
        free(p);
        memset(records, 0, sizeof(*records));
        records->version = 1;
    }
    FUN_4f3ea0();
    FUN_453210();
    g_7d676c = 0;
}

KEEP_FUNCTION(FUN_453440)

struct Sub_4ef260
{
    int v[3];

    Sub_4ef260();
};

extern char g_59dcd0[];

struct Cell_4471a0
{
    short v;

    void Reset()
    {
        v = 0x7777;
    }
};

struct Profile_4471a0
{
    char active;
    char pad1[0x14 - 1];
    int f14;
    int f18;
    int f1c;
    int f20;
    float f24;
    char name28[0x96];
    char padbe[2];
    float fc0;
    float fc4;
    float fc8;
    int fcc;
    int fd0;
    int fd4;
    int fd8;
    int fdc;
    int fe0;
    int fe4;
    char fe8;
    char fe9;
    char fea;
    char feb;
    char fec;
    char fed;
    char fee;
    char padef;
    int ff0;
    int ff4;
    int ff8;
    int padfc;
    float f100;
    float f104;
    float f108;
    int f10c;
    Sub_4ef260 sub;
    int f11c;
    char pad120[5];
    char a125[0x52];
    char a177[0x52];
    char a1c9[10];
    char a1d3[10];
    char a1dd[0xc8];
    char a2a5[0xc8];
    char pad36d;
    Cell_4471a0 cells[0x42];
    char pad3f2[2];
    unsigned char lock : 1;
    unsigned char named : 1;
    char pad3f5[7];
    char tag[12];
    int seed;

    __declspec(dllexport) Profile_4471a0();
};

// NONMATCHING: the 0x7777 fill becomes rep stos here, a word loop in the EXE; 2 not kept in eax
Profile_4471a0::Profile_4471a0()
    : f14(0), f18(10), f1c(0), f20(0), f24(0.0f), fc0(1.0f), fc4(0.0f), fc8(0.0f), fcc(10), fd0(10), fd4(10),
      fd8(2), fdc(0), fe0(2), fe4(1), fe8(0), fe9(0), fea(0), feb(4), fec(1), fed(0), fee(0), ff0(0), ff4(1), ff8(0),
      f100(0.0f), f10c(0), f11c(0)
{
    f104 = 0.0f;
    f108 = 0.0f;
    f100 = 0.0f;
    active = 0;
    memset(name28, 0, sizeof(name28));
    memset(a125, 7, sizeof(a125));
    memset(a177, 7, sizeof(a177));
    memset(a1dd, 7, sizeof(a1dd));
    memset(a2a5, 0, sizeof(a2a5));
    memset(a1c9, 0, sizeof(a1c9));
    memset(a1d3, 0, sizeof(a1d3));
    for (int i = 0; i < 0x42; i++)
        cells[i].Reset();
    lock = 0;
    named = 0;
    seed = rand();
    strncpy(tag, g_59dcd0, 12);
    named = 1;
    fe0 = 0;
}

struct Spot_479670
{
    int block;
    int f4;
    short line;
    signed char side;
    char padb;
    int fc;
};

struct Vec3_479670
{
    float x, y, z;
};

struct Hit_479670
{
    int kind;
    int f4;
    Vec3_479670 pos;
    char pad14[0x64 - 0x14];
};

struct Car_479670
{
    char pad0[4];
    unsigned char flags;
    char pad5[0x5c - 5];
    Spot_479670 spot;
    char pad6c[0x1c0 - 0x6c];
    int surface;
    char pad1c4[0xb52 - 0x1c4];
    char delay;
    char padb53;
    float slope;
};

extern int g_80fb14;
unsigned short FUN_43d470(int);
int FUN_43e570(Hit_479670 *out, Spot_479670 *key, int flags);
int FUN_46fe70(Spot_479670 *spot, short step);
float FUN_46f190(Vec3_479670 *, Vec3_479670 *, Vec3_479670 *);
float FUN_46f040(Vec3_479670 *, Vec3_479670 *, Vec3_479670 *);

void FUN_479670(Car_479670 *car)
{
    if (car->delay > 0)
    {
        car->delay--;
        return;
    }
    short line = car->spot.line;
    if (line + 3 > FUN_43d470(car->spot.block))
    {
        car->slope = 1e+05f;
        return;
    }
    if (car->spot.block && (line < 10 || line > 0xaa))
    {
        car->slope = 1e+05f;
        return;
    }
    Spot_479670 spot = car->spot;
    Vec3_479670 p[3];
    Hit_479670 hit;
    if (!FUN_43e570(&hit, &spot, car->surface))
        return;
    p[0] = hit.pos;
    if (!FUN_46fe70(&spot, 1))
        return;
    if (!FUN_43e570(&hit, &spot, car->surface))
        return;
    p[1] = hit.pos;
    if (!FUN_46fe70(&spot, 1))
        return;
    if (!FUN_43e570(&hit, &spot, car->surface))
        return;
    p[2] = hit.pos;
    if (g_80fb14 && (car->flags & 0x20))
        car->slope = FUN_46f190(&p[0], &p[1], &p[2]);
    else
        car->slope = FUN_46f040(&p[0], &p[1], &p[2]);
    car->delay = 4;
}

KEEP_FUNCTION(FUN_479670)
