#include "matching.h"

struct Item_m3gu
{
    char pad0[8];
    unsigned char m8 : 2;
    unsigned char r8 : 6;
    char pad9;
    unsigned char ma : 2;
    unsigned char ra : 6;
    char padb[0x10 - 0xb];
    short w10;
    short w12;
    char pad14[0x19 - 0x14];
    char b19;
    char b1a;
    char b1b;
    char pad1c[0x1f - 0x1c];
    char b1f;
    char pad20[0x22 - 0x20];
    char b22;
    char pad23[0x27 - 0x23];
    char b27;
    char pad28[0x3c - 0x28];
    short w3c;
    char b3e;
    char b3f;
    char b40;
    char b41;
    char pad42[0x50 - 0x42];
    int f50;
};

struct Saved_m3gu
{
    int f0;
    int f4;
    int f8;
    char bc;
    char bd;
    char be;
    char bf;
};

struct Item2_m3gu
{
    char pad0[8];
    unsigned char m8 : 2;
    unsigned char r8 : 6;
    char pad9;
    unsigned char ma : 2;
    unsigned char ra : 6;
    char padb[0x10 - 0xb];
    short w10;
    short w12;
    char pad14[0x19 - 0x14];
    char b19;
    char b1a;
    char pad1b[0x3c - 0x1b];
    Saved_m3gu saved;
    char pad4c[0x54 - 0x4c];
    int f54;
};

struct Stack_m3gu
{
    void FUN_446d90(int, int, int, int, int, int, int, int);
};

struct View_m3gu
{
    float m[16];
};

struct Cfg_m3gu
{
    int f0;
    int f4;
};

extern Stack_m3gu g_84a320_gu;
extern float g_84a26c;
extern float g_689aa0;
extern float g_689aa4;
extern int g_84a298;
extern int g_84a29c;
extern char g_84a291;
extern int g_84a2a0;
extern float g_84a278;
extern char g_84a260;
extern char g_84a261;
extern float g_84a27c;
extern float g_84a264;
extern float g_84a270;
extern float g_84a268;
extern char g_84a28c;
extern char g_84a28d;
extern char g_84a28e;
extern char g_84a28f;
extern char g_84a290;
extern char g_84a2a4;
extern float g_84a274;
extern float g_84a280;
extern float g_84a284;
extern float g_84a288;
extern char g_84a293;
extern float g_84a294;
extern char g_84a292;

extern int g_844950;
extern int g_8449e0;
extern int g_844944;
extern int g_689e50[];
extern float g_689e70;
extern float g_689e74;
extern float g_689e78;
extern float g_689e7c;
extern int g_8449f4;
extern Cfg_m3gu *g_5c8d00;
extern int g_844a00;
extern int g_8449bc;
extern int g_8449c0;
extern Saved_m3gu g_84492c;
extern char g_84493c;
extern char g_84493d;
extern int g_8449e8;
extern int g_84a238;
extern char g_84a248;
extern int g_84a21c;

void FUN_4493c0();
void FUN_424940(int);

// NONMATCHING: 3052 passes only one float of FUN_4bee90 in xmm (the EXE also passes z in xmm4) and keeps the 0xfc bit mask in a register
void FUN_4bee90(float y, int n, Item_m3gu *it, char count, int id, float x, float z)
{
    g_84a26c = 1.0f;
    float w = (g_689aa4 + g_689aa0 + x) * 2.0f;
    g_84a298 = id;
    g_84a29c = id;
    g_84a291 = count;
    g_84a2a0 = n;
    g_84a278 = w;
    float span = count * w;
    g_84a260 = 2;
    g_84a261 = 2;
    g_84a27c = span;
    float c = w * 0.5f + x;
    g_84a264 = c;
    g_84a270 = c;
    g_84a268 = 0.0f;
    g_84a28c = 1;
    g_84a28d = 0;
    g_84a28e = 0;
    g_84a28f = 0;
    g_84a290 = 0;
    g_84a2a4 = 0;
    g_84a274 = x;
    g_84a280 = z;
    g_84a284 = span + z;
    g_84a288 = 0.0f;
    g_84a293 = 0;
    g_84a294 = y;
    g_84a292 = 10;
    it->b19 = 0;
    it->b1a = 0;
}

static __forceinline void Open_m3gu(float y, int n, int id, char count, float x, float z, Item_m3gu *it)
{
    FUN_4bee90(y, n, it, count, id, x, z);
}

// NONMATCHING: 3052 passes only one float of FUN_4bee90 in xmm (the EXE also passes z in xmm4) and keeps the 0xfc bit mask in a register
void FUN_4c01e0(Item_m3gu *it)
{
    it->m8 = 0;
    it->ma = 0;
    it->w10 = 900;
    it->w12 = 60;
    it->w3c = 0;
    it->b1f = -1;
    g_844950 = 0;
    switch (g_8449e0)
    {
    case 0:
        Open_m3gu(1080.0f, 7, g_689e50[g_844944], 3, g_689e74, g_689e70, it);
        break;
    case 1:
    case 2:
        Open_m3gu(1080.0f, 7, g_689e50[g_844944], 5, g_689e74, g_689e70, it);
        break;
    }
    it->b3e = 0;
    it->b3f = 0;
    it->b40 = 0;
    it->b41 = 0;
    it->b19 = 0;
    it->b1a = 0;
    it->b27 = 0;
    FUN_4493c0();
    FUN_424940(4);
    g_84a320_gu.FUN_446d90(4, 0x295, 8, 0x296, 0x20, -1, -1, -1);
}

KEEP_FUNCTION(FUN_4c01e0)

// NONMATCHING: 3052 passes only one float of FUN_4bee90 in xmm (the EXE also passes z in xmm4) and keeps the 0xfc bit mask in a register
void FUN_4c04d0(Item2_m3gu *it)
{
    g_8449f4 = 3;
    if (!it->f54)
    {
        g_844950 = 0;
        Open_m3gu(740.0f, 7, 0x2e0028, 8, g_689e7c, g_689e78, (Item_m3gu *)it);
        it->m8 = 0;
        it->ma = 0;
        it->w10 = 1200;
        it->w12 = 60;
        it->b19 = 0;
        it->b1a = 0;
        it->saved.bc = 0;
        it->saved.f0 = 0;
        it->saved.f8 = 0;
        it->saved.bd = 0;
        it->saved.be = 0;
        it->saved.bf = 0;
        g_844a00 = g_5c8d00->f4;
        it->f54 = 1;
    }
    else
    {
        it->m8 = 0;
        it->ma = 0;
        g_8449bc = -1;
        g_8449c0 = -1;
        it->saved = g_84492c;
        it->b19 = g_84493c;
        it->b1a = g_84493d;
    }
    g_84a320_gu.FUN_446d90(4, 0x295, 8, 0x296, 0x10, 0x32e, 0x20, 0x423);
    g_8449e8 = 0;
    g_84a238 = 0;
    g_84a248 = 0;
    g_84a21c = 2;
}

KEEP_FUNCTION(FUN_4c04d0)

extern int g_844954;
extern int g_844948;
extern int g_844928;
extern void *g_84a208;
extern char g_5c8ea8[];
extern char g_84494e;
extern int g_84a2e0;
extern int g_84a2e4;
extern int g_84a214;
extern int g_780258;
extern int g_689aac[];
extern float g_689acc;
extern float g_689ad0;
extern char g_844a08[];
extern View_m3gu g_844a38;
extern View_m3gu g_844a78;
extern char g_59daec[];
extern char g_62563c[];

unsigned char FUN_455ad0();
unsigned char FUN_455b00(int);
unsigned char FUN_456d60();
void FUN_401000(int, int, int);
void **FUN_449fa0(int i);
void *FUN_4239c0(const char *, const char *);
int FUN_423cb0(void *, int, int, void *);
void FUN_423bd0(void *);
void FUN_448fd0(unsigned int mask, void (*fn)());
void FUN_4bfa20();

// NONMATCHING: 3052 passes only one float of FUN_4bee90 in xmm (the EXE also passes z in xmm4) and keeps the 0xfc bit mask in a register
void FUN_4c18c0(Item_m3gu *it)
{
    View_m3gu v;
    it->b1f = -1;
    it->b22 = -1;
    g_844950 = 0;
    g_844954 = 0;
    g_844948 = 0;
    g_844928 = 0;
    g_84a208 = g_5c8ea8;
    g_84494e = 0;
    g_84a2e0 = 0;
    g_84a2e4 = 0;
    g_84a320_gu.FUN_446d90(4, 0x295, 8, 0x296, 0x10, 0x32d, -1, -1);
    it->m8 = 0;
    it->ma = 0;
    g_84a214 = 12;
    it->w10 = 1200;
    it->w12 = 60;
    if (it->f50 == 1)
    {
        int id;
        if (g_780258 != 3 && g_780258 != 4)
            id = 0x2e0019;
        else
            id = g_689aac[FUN_455b00(FUN_455ad0())];
        Open_m3gu(0.0f, 7, id, 10, g_689acc, g_689ad0, it);
    }
    it->b1b = FUN_456d60();
    FUN_401000(0, 30, 1);
    FUN_4493c0();
    FUN_424940(4);
    v.m[0] = 1.0f;
    v.m[1] = 1.0f;
    v.m[2] = 1.0f;
    v.m[3] = 0.0f;
    v.m[4] = 0.0f;
    v.m[5] = 0.0f;
    v.m[6] = 0.0f;
    v.m[7] = 0.0f;
    v.m[8] = 0.0f;
    v.m[9] = 0.0f;
    v.m[10] = 0.0f;
    v.m[11] = 0.0f;
    v.m[12] = (-45.0f);
    v.m[13] = (-45.0f);
    v.m[14] = 0.0f;
    v.m[15] = 0.0f;
    *FUN_449fa0(1) = g_844a08;
    *FUN_449fa0(2) = g_844a08;
    g_844a38 = v;
    g_844a78 = v;
    void *f = FUN_4239c0(g_59daec, g_62563c);
    if (f)
    {
        FUN_423cb0(g_844a08, 0xb0, 0x80, f);
        FUN_423bd0(f);
    }
    FUN_448fd0(0x100, FUN_4bfa20);
}

KEEP_FUNCTION(FUN_4c18c0)
