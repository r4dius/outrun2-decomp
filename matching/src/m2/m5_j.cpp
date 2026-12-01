// Game functions from 0x482f20 upwards (ninth batch).
#include "matching.h"
#include <string.h>

struct Rules_4cfb90
{
    char pad0[0x208];
    unsigned int b0 : 2;
    unsigned int b2 : 3;
    unsigned int mode : 3;
};

struct Game_m5b
{
    Rules_4cfb90 *FUN_535ef0();
};
Game_m5b *FUN_4035f0_m5b();

struct Snd_65f0c0
{
    void FUN_4940d0();
    int FUN_493c10(int, int, int, int, int, unsigned char);
    void FUN_493de0(int, int, int, int);
    void FUN_493e50();
};
extern Snd_65f0c0 g_65f0c0;

struct Tbl_659930
{
    int FUN_48f990(int, int);
};
extern Tbl_659930 g_659930;
extern int g_7d68d8;

struct Mode_4cf980
{
    char pad0[0xec];
    int fec;
    char padf0[0x3d3 - 0xf0];
    unsigned char f3d3;
    char pad3d4[0x264f9 - 0x3d4];
    char f264f9;
    char pad264fa[0x27284 - 0x264fa];
    char f27284;

    void FUN_4cf980(int, int);
};

void Mode_4cf980::FUN_4cf980(int a, int b)
{
    g_65f0c0.FUN_4940d0();
    Rules_4cfb90 *r1 = FUN_4035f0_m5b()->FUN_535ef0();
    int e = fec;
    Rules_4cfb90 *r2 = FUN_4035f0_m5b()->FUN_535ef0();
    int t = g_65f0c0.FUN_493c10(1, g_659930.FUN_48f990(r2->mode, 0), e, r1->b0, -1, f3d3);
    char m = f264f9;
    if (m == 0)
        g_65f0c0.FUN_493de0(t, 1, a + 1, b);
    else if (m == 5)
        g_65f0c0.FUN_493de0(t, 4, a + 1, b);
    else if (m == 4)
        g_65f0c0.FUN_493de0(t, 2, a + 1, b);
    else if (m == 6)
        g_65f0c0.FUN_493de0(t, 3, a + 1, b);
    f27284 = 1;
    g_7d68d8 = 0x1c;
    g_65f0c0.FUN_493e50();
}
KEEP_METHOD(void, Mode_4cf980, FUN_4cf980, (int, int))

struct Slot_7b17f0
{
    char pad0[0x3f4];
    unsigned char f3f4;
    char pad3f5[0x40c - 0x3f5];
};
extern Slot_7b17f0 *g_7b17f0;
extern int g_7b17f8_n;
extern Slot_7b17f0 g_7c23e0_slot;
void *keep_m5_g_7b17f0 = &g_7b17f0;

struct Ent_4e1c00
{
    int player;
    int link;
    char flag;
};

struct Lobby_4e1c00
{
    char pad0[0x40];
    int count;
    char pad44[0x9c94 - 0x44];
    Ent_4e1c00 ents[4];

    void FUN_4e1c00();
};

void Lobby_4e1c00::FUN_4e1c00()
{
    int i;
    count = 0;
    for (i = 0; i < 4; i++)
    {
        if (i == g_7b17f8_n)
            g_7b17f0[i] = g_7c23e0_slot;
        if (g_7b17f0[i].f3f4 & 1)
        {
            ents[count].player = i;
            ents[count].flag = 0;
            ents[count].link = -1;
            count++;
        }
    }
    int n = count;
    for (i = 0; i < 4; i++)
    {
        if (i == g_7b17f8_n)
            g_7b17f0[i] = g_7c23e0_slot;
        if (!(g_7b17f0[i].f3f4 & 1))
        {
            ents[n].player = i;
            ents[n].flag = 0;
            ents[n].link = -1;
            return;
        }
    }
}
KEEP_METHOD(void, Lobby_4e1c00, FUN_4e1c00, ())

struct Vec3_484df0
{
    float x;
    float y;
    float z;
};

struct Cam_484df0
{
    char pad0[0xf8];
    float ff8;
    float ffc;
    float f100;
    float f104;
    float f108;
    float f10c;
    char pad110[0x18];
    float f128;
    float f12c;
};
float FUN_40f140(Vec3_484df0 *, Vec3_484df0 *);
float FUN_449330(float, float);

// NONMATCHING: local layout: the EXE keeps both heights in locals and reuses the argument slot for the distance
void FUN_484df0(Cam_484df0 *c)
{
    float y1 = c->ffc;
    float y2 = c->f108;
    Vec3_484df0 p;
    Vec3_484df0 q;
    p.x = c->f104;
    p.y = 0.0f;
    p.z = c->f10c;
    q.y = 0.0f;
    q.x = c->ff8;
    q.z = c->f100;
    float d = FUN_40f140(&p, &q);
    c->f128 = FUN_449330(y2 - y1, d);
    c->f12c = FUN_449330(c->ff8 - c->f104, c->f100 - c->f10c);
}
KEEP_FUNCTION(FUN_484df0)

struct Flags_491090
{
    unsigned int b0 : 1;
    unsigned int b1 : 1;
    unsigned int b2 : 1;
    unsigned int b3 : 1;
    unsigned int b4 : 1;
    unsigned int b5 : 1;
    unsigned int b6 : 1;
    unsigned int b7 : 1;
    unsigned int b8 : 1;
    unsigned int b9 : 1;
    unsigned int b10 : 1;
    unsigned int b11 : 1;
    unsigned int b12 : 1;
    unsigned int b13 : 1;
    unsigned int b14 : 1;
    unsigned int b15 : 1;
    unsigned int b16 : 1;
    unsigned int b17 : 1;
    unsigned int b18 : 1;
    unsigned int b19 : 1;
    unsigned int b20 : 1;
    unsigned int b21 : 1;
    unsigned int b22 : 1;
    unsigned int b23 : 1;
    unsigned int b24 : 1;
    unsigned int b25 : 1;
    unsigned int b26 : 1;
    unsigned int b27 : 1;
    unsigned int b28 : 1;
    unsigned int b29 : 1;
    unsigned int b30 : 1;
    unsigned int b31 : 1;
};

extern int g_5e3104[];

struct Pad_491280
{
    char pad0[4];
    union
    {
        unsigned int f4;
        struct
        {
            unsigned char lo[3];
            signed char kind;
        } k;
    };
    char f8;
    char pad9[7];
    Flags_491090 f10;

    bool FUN_491090(int);
    void FUN_491280();
    void FUN_491370();
};

bool Pad_491280::FUN_491090(int i)
{
    switch (i)
    {
    case 0:
        return f10.b4;
    case 2:
        return f10.b8;
    case 3:
        return f10.b24;
    case 1:
    case 4:
        return true;
    case 5:
        return f10.b28;
    case 6:
        return f10.b10;
    case 7:
        return f10.b6;
    case 8:
        return f10.b26;
    case 9:
        return f10.b22;
    case 10:
        return f10.b12;
    case 11:
        return f10.b14;
    case 12:
        return f10.b16;
    case 13:
        return f10.b18;
    case 14:
        return f10.b20;
    case 15:
        return f10.b5;
    case 16:
        return f10.b1;
    case 17:
        return f10.b9;
    case 18:
        return f10.b25;
    case 19:
        return f10.b3;
    case 20:
        return f10.b29;
    case 21:
        return f10.b11;
    case 22:
        return f10.b7;
    case 23:
        return f10.b27;
    case 24:
        return f10.b23;
    case 25:
        return f10.b13;
    case 26:
        return f10.b15;
    case 27:
        return f10.b17;
    case 28:
        return f10.b19;
    case 29:
        return f10.b21;
    }
    return false;
}
KEEP_METHOD(bool, Pad_491280, FUN_491090, (int))

// NONMATCHING: frame layout: the EXE keeps an 8-byte frame with the flag bytes zeroed through ebx
void Pad_491280::FUN_491280()
{
    union
    {
        int all;
        char b[4];
    } seen;
    seen.all = 0;
    if (f8)
        return;
    int mode = k.kind;
    if (!mode)
        return;
    int i;
    for (i = 0; i < 15; i++)
    {
        if (FUN_491090(i))
        {
            int t = g_5e3104[i];
            if (t == 0xe)
                seen.b[1] = 1;
            if (t == 0xf || t == 0x10)
                seen.b[2] = 1;
            if (t == 0x11 || t == 0x12)
                seen.b[3] = 1;
        }
    }
    bool any = false;
    for (i = 15; i < 30; i++)
    {
        if (FUN_491090(i))
            any = true;
    }
    if (mode == 4 && !any)
        k.kind = 3;
    if ((f4 & 0xff000000) == 0x3000000 && !seen.b[3])
        k.kind = 2;
    if ((f4 & 0xff000000) == 0x2000000 && !seen.b[2])
        k.kind = 1;
    if ((f4 & 0xff000000) == 0x1000000 && !seen.b[1])
        k.kind = 0;
}
KEEP_METHOD(void, Pad_491280, FUN_491280, ())

struct Blk_84a220
{
    char c[20];
};
extern Blk_84a220 g_84a220_blk;

struct Game_m5a
{
    char pad0[0x518];
    int f518;
};
Game_m5a *FUN_4035f0_m5a();
int FUN_453720(int);
extern int g_8449f4;
extern int g_84a2c8;
extern int g_844958;

struct Sel_4c2330
{
    char pad0[8];
    unsigned char f8lo : 2;
    unsigned char f8hi : 6;
    char pad9;
    unsigned char fa;
    char padb[0xe];
    char f19;
    char f1a;
    char pad1b[0x21];
    Blk_84a220 blk;
};

// NONMATCHING: the EXE clears the low bits of +8 in memory and keeps a zero register for the else blocks
void FUN_4c2330(Sel_4c2330 *s)
{
    s->f8lo = 0;
    s->fa &= 0xfc;
    Blk_84a220 *b = &s->blk;
    *b = g_84a220_blk;
    g_8449f4 = 3;
    char v;
    if (FUN_4035f0_m5a()->f518 > 0)
        v = 1;
    else
    {
        int x = FUN_453720(0);
        if (x <= 100 && x >= -100)
            v = 1;
        else if (FUN_4035f0_m5a()->f518 <= 0 && FUN_453720(0) > 100)
            v = 2;
        else
            v = 0;
    }
    b->c[0] = v;
    s->blk.c[1] = v;
    s->f19 = v;
    s->f1a = v;
    g_84a2c8 = 0;
    g_844958 = 1;
}
KEEP_FUNCTION(FUN_4c2330)

struct Obj_447520
{
    bool FUN_447520(int);
};
extern Obj_447520 g_7c23e0;
extern char g_84b370;
extern char g_84b374;
extern char g_84b384;
extern char g_84b37c;
extern char g_84b388;
extern char g_84b38c;
extern char g_84b394;
extern char g_84b390;
extern char g_84b398;
extern char g_84b39c;
extern char g_659a54;
extern char g_84b380;
extern char g_84b3a0[];

void Pad_491280::FUN_491370()
{
    char *p = (char *)this;
    p[0] = g_84b370;
    p[1] = g_84b374;
    p[2] = g_84b384;
    p[3] = g_84b37c;
    p[4] = g_84b388;
    p[5] = g_84b38c;
    p[7] = g_84b394;
    p[8] = g_84b390;
    p[9] = g_84b398;
    p[0xb] = g_84b39c;
    p[0xc] = g_659a54;
    p[0xd] = p[3] + 2;
    p[0xe] = g_84b380;
    strncpy(p + 0x14, g_84b3a0, 0x10);
    f10.b4 = g_7c23e0.FUN_447520(0);
    f10.b8 = g_7c23e0.FUN_447520(2);
    f10.b24 = g_7c23e0.FUN_447520(3);
    f10.b28 = g_7c23e0.FUN_447520(5);
    f10.b10 = g_7c23e0.FUN_447520(6);
    f10.b6 = g_7c23e0.FUN_447520(7);
    f10.b26 = g_7c23e0.FUN_447520(8);
    f10.b22 = g_7c23e0.FUN_447520(9);
    f10.b12 = g_7c23e0.FUN_447520(10);
    f10.b14 = g_7c23e0.FUN_447520(11);
    f10.b16 = g_7c23e0.FUN_447520(12);
    f10.b18 = g_7c23e0.FUN_447520(13);
    f10.b20 = g_7c23e0.FUN_447520(14);
    f10.b5 = g_7c23e0.FUN_447520(15);
    f10.b1 = g_7c23e0.FUN_447520(16);
    f10.b9 = g_7c23e0.FUN_447520(17);
    f10.b25 = g_7c23e0.FUN_447520(18);
    f10.b3 = g_7c23e0.FUN_447520(19);
    f10.b29 = g_7c23e0.FUN_447520(20);
    f10.b11 = g_7c23e0.FUN_447520(21);
    f10.b7 = g_7c23e0.FUN_447520(22);
    f10.b27 = g_7c23e0.FUN_447520(23);
    f10.b23 = g_7c23e0.FUN_447520(24);
    f10.b13 = g_7c23e0.FUN_447520(25);
    f10.b15 = g_7c23e0.FUN_447520(26);
    f10.b17 = g_7c23e0.FUN_447520(27);
    f10.b19 = g_7c23e0.FUN_447520(28);
    f10.b21 = g_7c23e0.FUN_447520(29);
    FUN_491280();
}
KEEP_METHOD(void, Pad_491280, FUN_491370, ())
