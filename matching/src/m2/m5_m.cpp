// Game functions from 0x482f20 upwards (twelfth batch).
#include "matching.h"

struct Menu_4d4200
{
    int FUN_4d4200(int i);
};

struct Vec3_4a9f40
{
    float x;
    float y;
    float z;
};

struct Obj_4a9f40
{
    char pad0[0x40];
    Vec3_4a9f40 f40;
    char pad4c[4];
    float f48_unused;
    char pad54[4];
    int f58;
    char pad5c[0xc];
    Vec3_4a9f40 f68;
    int f74;
    Vec3_4a9f40 f78;
    Vec3_4a9f40 f84;
    float f90;
    float f94;
};
Obj_4a9f40 *FUN_4f0660();
void FUN_409f30();
void FUN_40a2d0(void *);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
void FUN_40a0d0(void *);
void FUN_40a010();
void FUN_40a250(void *);
void FUN_409f90(int);
int FUN_440b80();
int FUN_44bea0();
int FUN_44bec0();

void FUN_4a9f40()
{
    Obj_4a9f40 *o = FUN_4f0660();
    FUN_409f30();
    FUN_40a2d0(&o->f40);
    FUN_40a410(o->f68.y);
    FUN_40a3e0(o->f68.x);
    FUN_40a440(o->f68.z);
    FUN_40a0d0(o);
    FUN_40a010();
}
KEEP_FUNCTION(FUN_4a9f40)

struct Part_48c3f0
{
    void FUN_48c3f0();
    void FUN_48c290(int, unsigned char, int);
};

struct Cur_48dda0
{
    int index;

    void FUN_48dda0();
    void FUN_48dc10(int);
    void FUN_48dc60(int);
};

struct Snd_4467a0
{
    void FUN_4467a0();
    void FUN_446930();
    void FUN_4468a0();
};

struct Flag_4652e0
{
    int FUN_4652e0();
};

struct Ent_4d4e70
{
    char f0;
    char pad1[7];
    int f8;
    int fc;
    char pad10;
    unsigned char f11;
    char pad12[0xa];
};
char FUN_4c8f90(int);

struct Scr_4d4e70
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    char pad4[0x30];
    Ent_4d4e70 ents[1];
    char pad50[0x37c - 0x50];
    int f37c;
    Cur_48dda0 cur;
    char pad384[0x938 - 0x384];
    Flag_4652e0 flag;
    char pad939[0x9d8 - 0x939];
    Snd_4467a0 snd;
    char pad9d9[0xaa4 - 0x9d9];
    Part_48c3f0 part;
    char padaa5[0xbdc - 0xaa5];
    char fbdc;
    char padbdd[3];
    int fbe0;

    void FUN_4d3e80(int);
    int FUN_4d4200(int);
    void FUN_4d43f0();
    void FUN_4d46e0(int, int);
    int FUN_4d4e70();
};

int Scr_4d4e70::FUN_4d4e70()
{
    part.FUN_48c3f0();
    cur.FUN_48dda0();
    snd.FUN_4467a0();
    if (flag.FUN_4652e0())
        FUN_4d3e80(0x14);
    switch (v5(0))
    {
    case 0:
        FUN_4d46e0(((Menu_4d4200 *)this)->FUN_4d4200(fbe0), 4);
        break;
    case 1:
        f37c++;
        break;
    case 2:
    {
        cur.FUN_48dc10(0);
        int k = cur.index;
        snd.FUN_446930();
        part.FUN_48c290(ents[k].fc, ents[k].f11, 1);
        fbdc = 1;
        break;
    }
    case 4:
    {
        cur.FUN_48dc60(0);
        int k = cur.index;
        snd.FUN_4468a0();
        part.FUN_48c290(ents[k].fc, ents[k].f11, 1);
        fbdc = 1;
        break;
    }
    }
    int k = cur.index;
    if (FUN_4c8f90(ents[k].fc) != ents[k].f0)
    {
        ents[k].f0 = 1;
        FUN_4d43f0();
        part.FUN_48c290(ents[k].fc, ents[k].f11, 1);
    }
    return 0;
}
KEEP_METHOD(int, Scr_4d4e70, FUN_4d4e70, ())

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
extern char g_85b318;
extern char g_85b317;
extern char g_85b324;

struct List_51e140
{
    void FUN_51e140(int, int, int, int, int, int, int, int, int, int, int, int);
};

struct Menu_4cc410
{
    char pad0[0xec];
    int fec;
    char padf0[0x33c - 0xf0];
    List_51e140 list;
    char pad33d[0x27f94 - 0x33d];
    int f27f94;

    void FUN_4cc410();
};

// NONMATCHING: register choice: the EXE keeps the count in ebp and the kind in edi
void Menu_4cc410::FUN_4cc410()
{
    int kind;
    int count = 5;
    if (FUN_4035f0_m5b()->FUN_535ef0()->mode == 1 && fec != 0 && fec != 1)
    {
        kind = 6;
        g_85b318 = 1;
        count = 10;
    }
    else
    {
        kind = 1;
        g_85b318 = 0;
    }
    g_85b317 = 0;
    g_85b324 = 0;
    int i;
    for (i = 0; i < count; i++)
        list.FUN_51e140(kind, i, 0, 0, 0, i, 0, i, 0, 0, 0, -1);
    if (kind == 6)
        return;
    if (FUN_4035f0_m5b()->FUN_535ef0()->mode == 1 || FUN_4035f0_m5b()->FUN_535ef0()->mode == 4)
    {
        g_85b318 = 1;
        f27f94 = 6;
        list.FUN_51e140(1, 5, 0, 0, 0, 0, 0, 5, 0, 0, 0, -1);
        g_85b318 = 0;
    }
    else
    {
        g_85b318 = 0;
        f27f94 = 5;
    }
}
KEEP_METHOD(void, Menu_4cc410, FUN_4cc410, ())

struct Snd_65f0c0
{
    void FUN_4940d0();
    int FUN_493c10(bool, int, int, int, int, unsigned char);
    void FUN_493de0(int, int, int, int);
    void FUN_493e50();
};
extern Snd_65f0c0 g_65f0c0;

struct Tbl_659930
{
    int FUN_48f990(int, bool);
};
extern Tbl_659930 g_659930;
extern char g_84b0f6;
extern int g_7d68d8;

struct Mode_4d9230
{
    char pad0[0xec];
    int fec;
    char padf0[0x334 - 0xf0];
    unsigned char f334;
    char pad335[0x26459 - 0x335];
    char f26459;
    char pad2645a[0x271e4 - 0x2645a];
    char f271e4;

    void FUN_4d9230(int, int, int);
};

void Mode_4d9230::FUN_4d9230(int a, int b, int c)
{
    g_65f0c0.FUN_4940d0();
    int e = fec;
    int x = -1;
    int y = -1;
    switch (FUN_4035f0_m5b()->FUN_535ef0()->mode)
    {
    case 1:
    case 2:
    case 3:
        x = e;
        break;
    case 4:
        if (e >= 6)
            y = e - 6;
        else
            x = e;
        break;
    }
    Rules_4cfb90 *rr = FUN_4035f0_m5b()->FUN_535ef0();
    int t = g_659930.FUN_48f990(rr->mode, g_84b0f6 != 0);
    int r = g_65f0c0.FUN_493c10(g_84b0f6 == 0, t, x, a, y, f334);
    char m = f26459;
    if (m == 0)
        g_65f0c0.FUN_493de0(r, 1, b + 1, c);
    else if (m == 5)
        g_65f0c0.FUN_493de0(r, 4, b + 1, c);
    else if (m == 4)
        g_65f0c0.FUN_493de0(r, 2, b + 1, c);
    else if (m == 6)
        g_65f0c0.FUN_493de0(r, 3, b + 1, c);
    f271e4 = 1;
    g_7d68d8 = 0x1c;
    g_65f0c0.FUN_493e50();
}
KEEP_METHOD(void, Mode_4d9230, FUN_4d9230, (int, int, int))

extern int g_68f38c[];
void FUN_401000(int, int, int);

struct Scr_4d5210
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    char pad4[0x37c - 4];
    int f37c;
    Cur_48dda0 cur;
    char pad384[0x938 - 0x384];
    Flag_4652e0 flag;
    char pad939[0x9d8 - 0x939];
    Snd_4467a0 snd;
    char pad9d9[0xaa1 - 0x9d9];
    unsigned char faa1;
    char padaa2[0xbdc - 0xaa2];
    char fbdc;
    char padbdd[3];
    int fbe0;

    void FUN_4d3e80(int);
    int FUN_4d4200(int);
    void FUN_4d46e0(int, int);
    int FUN_4d5210();
};

int Scr_4d5210::FUN_4d5210()
{
    cur.FUN_48dda0();
    snd.FUN_4467a0();
    if (flag.FUN_4652e0())
        FUN_4d3e80(0x1d);
    switch (v5(0))
    {
    case 0:
        FUN_4d46e0(((Menu_4d4200 *)this)->FUN_4d4200(fbe0), 10);
        return 0;
    case 1:
        f37c++;
        return 0;
    case 2:
        if (faa1 > 0)
            faa1--;
        else
            faa1 = 0x14;
        FUN_401000(0, g_68f38c[faa1] + 0x21, 1);
        cur.FUN_48dc10(0);
        snd.FUN_446930();
        fbdc = 1;
        return 0;
    case 4:
        if (faa1 < 0x14)
            faa1++;
        else
            faa1 = 0;
        FUN_401000(0, g_68f38c[faa1] + 0x21, 1);
        cur.FUN_48dc60(0);
        snd.FUN_4468a0();
        fbdc = 1;
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Scr_4d5210, FUN_4d5210, ())
