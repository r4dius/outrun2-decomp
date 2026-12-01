// Game functions from 0x482f20 upwards (eleventh batch).
#include "matching.h"

struct Menu_4d4200
{
    int FUN_4d4200(int i);
};

struct Item_4e0c70
{
    virtual void v0();
    virtual void v1();

    char pad4[0x48c - 4];

    void FUN_48ef40(int);
};

struct Group_4e0c70
{
    float a;
    float b;
    Item_4e0c70 items[7];
    char pad1ffc[0x227c - 0x1ffc];
};

struct Scr_4e0c70
{
    char pad0[0x3580];
    Group_4e0c70 groups[3];

    void FUN_4e0c70();
};

void Scr_4e0c70::FUN_4e0c70()
{
    int i;
    for (i = 0; i < 3; i++)
    {
        groups[i].items[0].v1();
        groups[i].items[1].v1();
        groups[i].items[2].v1();
        groups[i].items[3].v1();
        groups[i].items[4].v1();
        groups[i].items[5].v1();
        groups[i].items[6].v1();
        groups[i].items[0].FUN_48ef40(3);
        groups[i].items[1].FUN_48ef40(3);
        groups[i].items[2].FUN_48ef40(3);
        groups[i].items[3].FUN_48ef40(3);
        groups[i].items[4].FUN_48ef40(3);
        groups[i].items[5].FUN_48ef40(3);
        groups[i].items[6].FUN_48ef40(3);
        *(int *)((char *)&groups[i].items[6] + 0x480) = 2;
        groups[i].a = 0.0f;
        groups[i].b = 0.0f;
    }
}
KEEP_METHOD(void, Scr_4e0c70, FUN_4e0c70, ())

char FUN_4957f0();
char FUN_4959e0();
extern int g_836d28;
extern int g_67f640;
extern int g_67f63c;
int FUN_428880(int);
int FUN_428320(int, int, int);
int FUN_4536f0(int);
void FUN_495a60();
void FUN_43f900(int);
void FUN_43f8c0(int);
void FUN_4249f0(int);

struct Game_m5a
{
    char pad0[0x518];
    int f518;
};
Game_m5a *FUN_4035f0_m5a();

void FUN_49d9c0()
{
    bool ok = false;
    if (FUN_4957f0() && FUN_4959e0())
        ok = true;
    switch (g_836d28)
    {
    case 1:
        if (FUN_428880(g_67f640) != 4)
            break;
        if (FUN_4035f0_m5a()->f518 > 0)
            break;
        {
            int r;
            if (FUN_4957f0() && ok)
            {
                if (FUN_4536f0(4))
                {
                    FUN_495a60();
                    goto start;
                }
                r = FUN_4536f0(0x10);
            }
            else
                r = FUN_4536f0(4);
            if (r)
            {
            start:
                FUN_43f900(0);
                FUN_43f8c0(0x1e);
                FUN_4249f0(0x40);
            }
        }
        if (FUN_4536f0(8))
        {
            FUN_43f900(0);
            FUN_43f8c0(0x1c);
            FUN_4249f0(0x40);
        }
        break;
    case 0:
        if (FUN_428880(g_67f63c) == 4)
        {
            if (FUN_4957f0() && ok)
                g_67f640 = FUN_428320(0x2b0069, 1, 5);
            else
                g_67f640 = FUN_428320(0x2b0068, 1, 5);
            g_836d28++;
        }
        break;
    }
}
KEEP_FUNCTION(FUN_49d9c0)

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

struct Ent_4d54e0
{
    int f0;
    int f4;
    char pad8[0x14];
};

struct Pick_5cba10
{
    int ent;
    unsigned char arg;
    char pad5[3];
};
extern Pick_5cba10 g_5cba10[];

struct Scr_4d54e0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    char pad4[0x38];
    Ent_4d54e0 ents[1];
    char pad58[0x37c - 0x58];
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
    void FUN_4d46e0(int, int);
    int FUN_4d54e0();
};

struct Shop_48c3f0
{
    void FUN_48c3f0();
};
struct Menu_48c290
{
    void FUN_48c290(int, char, char);
};
struct Bar_4467a0
{
    void FUN_4467a0();
};
struct Menu_446930
{
    void FUN_446930();
    void FUN_4468a0();
};
struct Voice_4652e0
{
    int FUN_4652e0();
};
struct List_48e200
{
    void FUN_48dc10(int);
};
struct List_48dc60
{
    void FUN_48dc60(int);
};
struct Menu_4d3e80
{
    void FUN_4d3e80(int);
};

// NONMATCHING: register choice: the EXE keeps the part pointer in ebx and the sound pointer in ebp
int Scr_4d54e0::FUN_4d54e0()
{
    ((Shop_48c3f0 *)&part)->FUN_48c3f0();
    cur.FUN_48dda0();
    ((Bar_4467a0 *)&snd)->FUN_4467a0();
    if (((Voice_4652e0 *)&flag)->FUN_4652e0())
        ((Menu_4d3e80 *)this)->FUN_4d3e80(0x20);
    switch (v5(0))
    {
    case 0:
        FUN_4d46e0(((Menu_4d4200 *)this)->FUN_4d4200(fbe0), 0xd);
        return 0;
    case 1:
        f37c++;
        return 0;
    case 2:
        ((List_48e200 *)&cur)->FUN_48dc10(0);
        ((Menu_446930 *)&snd)->FUN_446930();
        break;
    case 4:
        ((List_48dc60 *)&cur)->FUN_48dc60(0);
        ((Menu_446930 *)&snd)->FUN_4468a0();
        break;
    default:
        return 0;
    }
    int k = cur.index;
    ((Menu_48c290 *)&part)->FUN_48c290(ents[g_5cba10[k].ent].f4, g_5cba10[k].arg, 1);
    fbdc = 1;
    return 0;
}
KEEP_METHOD(int, Scr_4d54e0, FUN_4d54e0, ())

void FUN_42deb0(int, int);
void FUN_429920(int, int);
int FUN_450560(int);
int FUN_44dc50(int);
extern int g_836d0c;
void FUN_4b72f0(int);

void FUN_49a960()
{
    FUN_43f900(0);
    FUN_42deb0(0x3d, 9);
    FUN_42deb0(0x12, 9);
    FUN_42deb0(0x14, 9);
    FUN_42deb0(0x15, 9);
    FUN_429920(0x3d, 9);
    FUN_42deb0(0x36, 9);
    FUN_429920(0x36, 9);
    switch (FUN_44dc50(FUN_450560(4)))
    {
    case 11:
    case 25:
        FUN_42deb0(0x38, 9);
        FUN_429920(0x38, 9);
        break;
    case 13:
    case 26:
        FUN_42deb0(0x3a, 9);
        FUN_429920(0x3a, 9);
        break;
    case 12:
    case 27:
        FUN_42deb0(0x39, 9);
        FUN_429920(0x39, 9);
        break;
    case 14:
    case 28:
        FUN_42deb0(0x3b, 9);
        FUN_429920(0x3b, 9);
        break;
    case 10:
    case 29:
        FUN_42deb0(0x37, 9);
        FUN_429920(0x37, 9);
        break;
    default:
        FUN_42deb0(0x37, 9);
        FUN_429920(0x37, 9);
        break;
    }
    g_836d0c = 0;
    FUN_4b72f0(1);
}
KEEP_FUNCTION(FUN_49a960)
