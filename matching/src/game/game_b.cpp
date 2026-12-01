// Game functions (second translation unit).
#include "matching.h"
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <new>

void FUN_42cc00(int x, int y);

void FUN_449ac0(unsigned short *h, unsigned short *m, unsigned short *s, unsigned short *ms, unsigned int t);

int FUN_448820(int i);

struct Obj_465250
{
    void FUN_465250();
};

struct Iface
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};

struct Sprite_465860
{
    void FUN_465860(int, int, int, int, float, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_465250();
};

struct Entry_955ae8
{
    int value;
    char rest[0x14];
};
extern Entry_955ae8 g_955ae8[17];
void FUN_427630();

void FUN_424b10()
{
    int i;
    FUN_427630();
    for (i = 0; i < 17; i++)
        g_955ae8[i].value = 0;
}
KEEP_FUNCTION(FUN_424b10)

struct Player_564c90
{
    int FUN_564c90();
};

struct Game_4412c0
{
    char pad0[0x284];
    Player_564c90 *players[0x80];
    int count;
    Player_564c90 *mode;
    char started;

    int FUN_4412c0();
    int FUN_442ec0();
    int FUN_442ef0();
};

int Game_4412c0::FUN_4412c0()
{
    if (mode && started)
        return mode->FUN_564c90();
    return 0x53;
}
KEEP_METHOD(int, Game_4412c0, FUN_4412c0, ())

int Game_4412c0::FUN_442ec0()
{
    if (count && count >= 2)
        return players[count - 2]->FUN_564c90();
    return 0x53;
}
KEEP_METHOD(int, Game_4412c0, FUN_442ec0, ())

int Game_4412c0::FUN_442ef0()
{
    if (count && count >= 1)
        return players[count - 1]->FUN_564c90();
    return 0x53;
}
KEEP_METHOD(int, Game_4412c0, FUN_442ef0, ())

struct Stack_446a50
{
    char active;

    void FUN_446510(int);
    void FUN_446a50();
};

// NONMATCHING: register assignment (this in ebx, counter in edi)
void Stack_446a50::FUN_446a50()
{
    int i;
    if (active)
    {
        for (i = 0; i < 4; i++)
            FUN_446510(i);
    }
}
KEEP_METHOD(void, Stack_446a50, FUN_446a50, ())

extern int g_7d306c[2];
extern int g_7d2e64[2];
extern int g_7d2e70[2];

void FUN_44c2e0()
{
    int i;
    for (i = 0; i < 2; i++)
    {
        g_7d306c[i] = 0;
        g_7d2e64[i] = 0;
        g_7d2e70[i] = 0;
    }
}
KEEP_FUNCTION(FUN_44c2e0)

struct Item_44f880
{
    int used;
    int type;
};

int FUN_44f880(const Item_44f880 *it)
{
    int r = 1;
    if (it && it->used && it->type >= 0 && it->type <= 2)
        r = 0;
    return r;
}
KEEP_FUNCTION(FUN_44f880)

struct Row_452cd0
{
    int a[4];
    int b[4];
    int c[4];
};

struct Ranks_452cd0
{
    char pad0[0x40];
    Row_452cd0 rows[2];
};
extern Ranks_452cd0 *g_63960c_q;
extern int g_7d675c;
extern int g_7d6760;

void FUN_452cd0(unsigned short a, unsigned short b)
{
    g_7d675c = g_63960c_q->rows[b].a[a] + 1;
}
KEEP_FUNCTION(FUN_452cd0)

void FUN_452dd0(unsigned short a, unsigned short b)
{
    g_7d6760 = g_63960c_q->rows[b].b[a] + 1;
}
KEEP_FUNCTION(FUN_452dd0)

struct Ghost_465f70
{
    int magic;
    char rest[0x9ca8];
};
extern Ghost_465f70 *g_7f9224_h;

char FUN_465f70(int i)
{
    if (!g_7f9224_h)
        return 0;
    return g_7f9224_h[i].magic == 0x544f484e;
}
KEEP_FUNCTION(FUN_465f70)

extern char g_64c81b[][0x25];

struct Obj_468d40
{
    char pad0[0xec];
    int row;

    char FUN_468d40(int v);
};

char Obj_468d40::FUN_468d40(int v)
{
    if (v == 0x25)
        v = 0x24;
    return g_64c81b[row][v];
}
KEEP_METHOD(char, Obj_468d40, FUN_468d40, (int))

struct Obj_4962a0
{
    char pad0[0x20];
    int mode;
};
extern char g_836374_c;
extern Obj_4962a0 *g_83637c_m;

int FUN_4962a0()
{
    if (g_836374_c && g_83637c_m && g_83637c_m->mode == 4)
        return 1;
    return 0;
}
KEEP_FUNCTION(FUN_4962a0)

int FUN_4962d0()
{
    if (g_836374_c && g_83637c_m && g_83637c_m->mode == 6)
        return 1;
    return 0;
}
KEEP_FUNCTION(FUN_4962d0)

extern int g_844630;
void FUN_4285a0(int);
void FUN_45e290();

void FUN_4b8df0()
{
    if (g_844630 >= 0)
    {
        FUN_4285a0(g_844630);
        g_844630 = -1;
    }
    FUN_45e290();
}
KEEP_FUNCTION(FUN_4b8df0)

struct Stack_4bf4d0
{
    void FUN_446d90(int, int, int, int, int, int, int, int);
};
extern Stack_4bf4d0 g_84a320_s;

void FUN_4bf4d0()
{
    g_84a320_s.FUN_446d90(4, 0x295, 8, 0x296, -1, -1, -1, -1);
}
KEEP_FUNCTION(FUN_4bf4d0)

struct Name_4dfe10
{
    int a;
    int b;
    char c;

    void clear()
    {
        a = 0;
        b = 0;
        c = 0;
    }
};

struct Label_4dfe10
{
    void FUN_4edcf0(const char *s);
};

struct Menu_4dfe10
{
    char pad0[0x1abc];
    Label_4dfe10 label;
    char pad1abd[0x9b];
    Name_4dfe10 name;

    void FUN_4dfe10();
};

// NONMATCHING: EXE copies the name address to esi before clearing it
void Menu_4dfe10::FUN_4dfe10()
{
    name.clear();
    label.FUN_4edcf0((const char *)&name);
}
KEEP_METHOD(void, Menu_4dfe10, FUN_4dfe10, ())

extern int g_780258;
void FUN_4409c0();

struct Menu_4eb290
{
    char pad0[0x960];
    Iface s960;

    void FUN_4eb290();
};

void Menu_4eb290::FUN_4eb290()
{
    if (g_780258 != 4)
        FUN_4409c0();
    s960.v4();
}
KEEP_METHOD(void, Menu_4eb290, FUN_4eb290, ())

struct Obj_4fbb80
{
    char pad0[0x7630];
    int a[5];

    void FUN_4fbb80();
};

void Obj_4fbb80::FUN_4fbb80()
{
    a[0] = 0;
    a[1] = 0;
    a[2] = 0;
    a[3] = 0;
    a[4] = 0;
}
KEEP_METHOD(void, Obj_4fbb80, FUN_4fbb80, ())

struct Base_521910
{
    Base_521910();
};

struct Node_508490 : Base_521910
{
    void *vtbl;
    int f4;
    int kind;
    float value;

    __declspec(dllexport) Node_508490();
};
extern char g_5e589c[];

Node_508490::Node_508490()
{
    vtbl = g_5e589c;
    kind = 0x17;
    value = 0.0f;
}

struct Node_50ed70 : Base_521910
{
    void *vtbl;
    int f4;
    int kind;
    float value;

    __declspec(dllexport) Node_50ed70();
};
extern char g_5e5dc4[];

Node_50ed70::Node_50ed70()
{
    vtbl = g_5e5dc4;
    kind = 0xf;
    value = 0.0f;
}

int FUN_54aa10(void *, double);

struct Obj_413b00
{
    char pad0[0x10];
    char stream[4];

    long FUN_413b00();
};

long Obj_413b00::FUN_413b00()
{
    return FUN_54aa10(stream, 0.0) ? 0x80004005 : 0;
}
KEEP_METHOD(long, Obj_413b00, FUN_413b00, ())

void FUN_523200(void *);

struct FnVec_567c10
{
    void **data;
    int capacity;
    int count;

    void FUN_567c10(int n);

    void push(void *const &fn)
    {
        if (count == capacity)
            FUN_567c10(1);
        data[count] = fn;
        count++;
    }
};

struct C_627ffc
{
    C_627ffc()
    {
        vec.data = 0;
        vec.capacity = 0;
        vec.count = 0;
        locked = 0;
    }
    virtual ~C_627ffc();

    FnVec_567c10 vec;
    char locked;

    static C_627ffc *FUN_438c60();
    void add(void *const &fn)
    {
        if (!locked)
            vec.push(fn);
    }
};

C_627ffc::~C_627ffc()
{
    FUN_523200(vec.data);
    vec.data = 0;
    vec.count = 0;
    vec.capacity = 0;
}

extern C_627ffc *g_85deb0_r;
void FUN_438cf0();

// NONMATCHING: callback address kept in edi, null-new path not tail-merged
C_627ffc *C_627ffc::FUN_438c60()
{
    if (!g_85deb0_r)
    {
        g_85deb0_r = new C_627ffc;
        FUN_438c60()->add((void *)FUN_438cf0);
    }
    return g_85deb0_r;
}
void *keep_438c60 = (void *)&C_627ffc::FUN_438c60;

void *matching_new_627ffc()
{
    return new C_627ffc;
}

struct Inner_44c640
{
    char pad0[2];
    char kind;
};

struct Mode_44c640
{
    char pad0[0x58];
    Inner_44c640 *inner;
};

struct Obj_44c640
{
    char pad0[0x14];
    Mode_44c640 *mode;
};
extern Obj_44c640 *g_7d3188_m;
extern unsigned char g_79fcce;

// NONMATCHING: block order: the EXE puts the return 2 right after the mode test
char FUN_44c640()
{
    Inner_44c640 *in;
    if ((g_79fcce & 3) == 2)
    {
        in = g_7d3188_m->mode->inner;
        if (in)
            return in->kind;
    }
    return 2;
}
KEEP_FUNCTION(FUN_44c640)

struct Ranks_452e00
{
    Row_452cd0 rows[4];
};
extern Ranks_452e00 *g_63960c_s;
extern int g_7d6768;

void FUN_452e00(unsigned short a, unsigned short b)
{
    g_63960c_s->rows[b + 2].a[a] = g_7d6768;
}
KEEP_FUNCTION(FUN_452e00)

void FUN_452e30(unsigned short a, unsigned short b)
{
    g_7d6768 = g_63960c_s->rows[b + 2].a[a];
}
KEEP_FUNCTION(FUN_452e30)

struct Car_453eb0
{
    char pad0[0x26c];
    char flag;
    char value;
};

struct Scene_453eb0
{
    Car_453eb0 *FUN_453e70(int id);
    void FUN_453eb0(int id, char v);
};

void Scene_453eb0::FUN_453eb0(int id, char v)
{
    Car_453eb0 *c = FUN_453e70(id);
    if (c)
    {
        c->flag = 1;
        c->value = v;
    }
}
KEEP_METHOD(void, Scene_453eb0, FUN_453eb0, (int, char))

struct Course_455ba0
{
    char pad0[0x5e];
    unsigned char kinds[1];
};
extern Course_455ba0 *g_7f1930_e;
extern int g_7df34c;

int FUN_455ba0(int i)
{
    if (!g_7df34c)
        return 0;
    return (g_7f1930_e->kinds[i] >> 2) & 7;
}
KEEP_FUNCTION(FUN_455ba0)

struct Mode_45a280
{
    char pad0[8];
    int state;
};

struct Scene_45a280
{
    char pad0[0x58];
    Mode_45a280 *mode;
};
extern Scene_45a280 *g_7d68ac_m;
void FUN_45a0c0();

void FUN_45a280()
{
    Scene_45a280 *s = g_7d68ac_m;
    if (s && s->mode && s->mode->state != 7 && s->mode->state != 0)
        FUN_45a0c0();
}
KEEP_FUNCTION(FUN_45a280)

struct Ghost_466190
{
    int magic;
    int time;
    char rest[0x9ca4];
};
extern Ghost_466190 *g_7f9224_t;

int FUN_466190(int i)
{
    Ghost_466190 *g = &g_7f9224_t[i];
    if (g->magic != 0x544f484e)
        return -1;
    return g->time;
}
KEEP_FUNCTION(FUN_466190)

extern int g_7f92bc;
void FUN_4acfb0();
char FUN_467c60(int);
void FUN_466120();

void FUN_467e00()
{
    FUN_4acfb0();
    if (FUN_467c60(1))
        g_7f92bc = 1;
    FUN_466120();
}
KEEP_FUNCTION(FUN_467e00)

void FUN_4401d0(int);
void FUN_440330(int, int);

struct Obj_48c260
{
    int pending;

    void FUN_48c260();
};

void Obj_48c260::FUN_48c260()
{
    if (pending)
    {
        pending = 0;
        FUN_4401d0(0x181);
        FUN_440330(8, 0x18);
    }
}
KEEP_METHOD(void, Obj_48c260, FUN_48c260, ())

struct Global_494040a
{
    char FUN_436240();
};
struct Global_494040b
{
    char FUN_437980();
};
extern Global_494040a g_98a708_a;
extern Global_494040b g_98aaa0_b;

char FUN_494040()
{
    if (g_98a708_a.FUN_436240() && g_98aaa0_b.FUN_437980())
        return 1;
    return 0;
}
KEEP_FUNCTION(FUN_494040)

struct Obj_4963e0
{
    char pad0[0x10];
    int f10;
};
extern Obj_4963e0 *g_83637c_n;

int FUN_4963e0()
{
    if (g_780258 == 4 && g_83637c_n)
        return g_83637c_n->f10 != 0;
    return 0;
}
KEEP_FUNCTION(FUN_4963e0)

void FUN_4a2270(int, int, int, int, float);

void FUN_4a6ea0(int a, int b, int c, int d)
{
    FUN_4a2270(a, b, c, d, 1.0f);
}
KEEP_FUNCTION(FUN_4a6ea0)

extern int g_6840ec;
extern int g_6840f0;
extern float g_6840f4;

void FUN_4aeef0(int a, int b, float c)
{
    g_6840ec = a;
    g_6840f0 = b;
    g_6840f4 = c;
}
KEEP_FUNCTION(FUN_4aeef0)

extern short g_956bb8;
extern short g_956bba;
extern short g_956bb4;
extern short g_956bb6;


void FUN_42cc30(int *x, int *y)
{
    if (x)
        *x = g_956bb8;
    if (y)
        *y = g_956bba;
}
KEEP_FUNCTION(FUN_42cc30)

struct Global_988ea8
{
    void FUN_4917a0(int *, int, int, int);
};
extern Global_988ea8 g_988ea8;

void __stdcall FUN_4306d0(int v)
{
    int x = v;
    g_988ea8.FUN_4917a0(&x, 0xa1ef, 0, 0);
}
KEEP_FUNCTION(FUN_4306d0)

int FUN_44ddc0(int, unsigned short);


struct Obj_465220
{
    char pad0[0x2c];
    int set;
    int a;
    int b;
    float c;

    void FUN_465220(int a_, int b_, float c_);
};

void Obj_465220::FUN_465220(int a_, int b_, float c_)
{
    set = 1;
    a = a_;
    b = b_;
    c = c_;
}
KEEP_METHOD(void, Obj_465220, FUN_465220, (int, int, float))

struct Car_46bb90
{
    char pad0[0x11];
    signed char model;
};
struct Pair_46bb90
{
    int a;
    int b;
};
extern Pair_46bb90 g_5b2fe4[];
extern Car_46bb90 *g_799d18_c;
int FUN_414040();
void FUN_406680(int, int);

void FUN_46bb90()
{
    Car_46bb90 *c = g_799d18_c;
    FUN_406680(g_5b2fe4[c->model].a, FUN_414040());
}
KEEP_FUNCTION(FUN_46bb90)

struct Item_4765a0
{
    int pad0;
    int key;
};

int __cdecl FUN_4765a0(const void *pa, const void *pb)
{
    int a = ((const Item_4765a0 *)pa)->key;
    int b = ((const Item_4765a0 *)pb)->key;
    if (a > b)
        return 1;
    return a == b ? 0 : -1;
}
KEEP_FUNCTION(FUN_4765a0)

struct Obj_487980
{
    char bytes[0xa4];

    void FUN_4f2260();
};
extern Obj_487980 g_82f5f0_b[];
void FUN_514e80(const int *);

void FUN_487980(const int *index)
{
    g_82f5f0_b[*index].FUN_4f2260();
    FUN_514e80(index);
}
KEEP_FUNCTION(FUN_487980)

extern char g_830394_c;
extern int g_830398_i;
extern int g_83038c_i;
extern int g_830384_i;
extern int g_830388_i;

void FUN_48b8f0()
{
    g_830394_c = 1;
    g_830398_i = 0;
    g_83038c_i = 1;
    g_830384_i = 0;
    g_830388_i = 0;
}
KEEP_FUNCTION(FUN_48b8f0)

struct List_48e440
{
    void FUN_48e440();
    char pad[0xc];
};

struct List_4eda60
{
    void FUN_4eda60();
    char pad[0xc];
};

struct Menu_4d6090
{
    char pad0[0x34];
    List_48e440 s34;
    char pad40[0x978];
    char b9b8;
    char pad9b9[3];
    Iface s9bc;

    void FUN_4d6090();
};

void Menu_4d6090::FUN_4d6090()
{
    s34.FUN_48e440();
    s9bc.v4();
    b9b8 = 1;
}
KEEP_METHOD(void, Menu_4d6090, FUN_4d6090, ())

struct Menu_4e63a0
{
    char pad0[0x34];
    List_4eda60 s34;
    char pad40[0x30];
    Obj_465250 s70;
    char pad71[0xcaf];
    Iface sd20;

    void FUN_4e63a0();
};

void Menu_4e63a0::FUN_4e63a0()
{
    sd20.v4();
    s34.FUN_4eda60();
    s70.FUN_465250();
}
KEEP_METHOD(void, Menu_4e63a0, FUN_4e63a0, ())

extern int g_84ce94[];
extern int g_84ce7c[];
extern int g_84ce88[];
extern int g_84d6c0[];

void FUN_4f0400(int i)
{
    g_84ce94[i] = 0;
    g_84ce7c[i] = 0;
    g_84ce88[i] = 0;
    g_84d6c0[i] = 0;
}
KEEP_FUNCTION(FUN_4f0400)

struct Slot_5113a0
{
    int a;
    short b;
    char c;
    char pad[0xd];
};

struct Obj_5113a0
{
    char pad0[0x14];
    Slot_5113a0 slots[250];

    void FUN_5113a0();
};
void FUN_49a650();

void Obj_5113a0::FUN_5113a0()
{
    int i;
    FUN_49a650();
    for (i = 0; i < 250; i++)
    {
        slots[i].a = 0;
        slots[i].b = 0;
        slots[i].c = 0;
    }
}
KEEP_METHOD(void, Obj_5113a0, FUN_5113a0, ())

void FUN_42d5f0(int, int, int, int, int, int);

void FUN_42d5c0(int a, int b, int c, int d, int e)
{
    FUN_42d5f0(a, b, c, d, e, 0);
}
KEEP_FUNCTION(FUN_42d5c0)

struct Obj_437980
{
    int pad0;
    int state;
    char pad8[0x18];
    int a;
    int b;
    int c;

    char FUN_437980();
};

char Obj_437980::FUN_437980()
{
    if (a || b || c || state == 1)
        return 0;
    return 1;
}
KEEP_METHOD(char, Obj_437980, FUN_437980, ())

struct Load_448990
{
    char bytes[0x48];
};
extern Load_448990 g_7c2800_l[];
int FUN_42eb30_i(Load_448990 *);

int FUN_448990(int i)
{
    if (i >= 0x223)
        return 1;
    return FUN_42eb30_i(&g_7c2800_l[i]);
}
KEEP_FUNCTION(FUN_448990)

void FUN_4489c0()
{
    int i;
    for (i = 0; i < 547; i++)
    {
        if (i != 0)
            FUN_42eb30_i(&g_7c2800_l[i]);
    }
}
KEEP_FUNCTION(FUN_4489c0)

struct Ranks_452c60
{
    char pad0[0x38];
    int total;
};
extern Ranks_452c60 *g_63960c_t;
extern int g_7d676c;

void FUN_452c60(int v)
{
    Ranks_452c60 *r = g_63960c_t;
    int d = v - g_7d676c;
    if (d > 0)
    {
        g_7d676c = v;
        r->total += d;
    }
}
KEEP_FUNCTION(FUN_452c60)

struct Entry_4579f0
{
    char pad0[6];
    unsigned char level;
    char pad7[0x65];
};
extern Entry_4579f0 g_7de420_l[];

int FUN_4579f0(int i)
{
    int v = g_7de420_l[i].level;
    if (v < 1)
        return 1;
    if (v > 8)
        return 8;
    return v;
}
KEEP_FUNCTION(FUN_4579f0)

extern char g_8303d0[3];
extern int g_8303d4[3];

int FUN_48bea0()
{
    int i;
    for (i = 0; i < 3; i++)
    {
        if (!g_8303d0[i])
        {
            g_8303d0[i] = 1;
            return g_8303d4[i];
        }
    }
    return 0;
}
KEEP_FUNCTION(FUN_48bea0)

struct Rec_83db70
{
    char bytes[0xfd4];
};
extern Rec_83db70 g_83db70[];
void FUN_47f260(int, int, int, Rec_83db70 *);

void FUN_49f7d0(int a, int b)
{
    FUN_47f260(a, a - 8, 0, &g_83db70[b]);
}
KEEP_FUNCTION(FUN_49f7d0)

float *FUN_440a60(int, int);

void FUN_4b5150()
{
    int *p = (int *)FUN_440a60(0x124, 0);
    memset(p, 0, 0x124);
    p[0] = 0;
    p[7] = 0;
}
KEEP_FUNCTION(FUN_4b5150)

void FUN_4ba9d0(int, int, int, int, int, float);

void FUN_4bc990(int a, int b, int c, int d)
{
    FUN_4ba9d0(a, b, c, d, 9, 1.0f);
}
KEEP_FUNCTION(FUN_4bc990)

struct Global_4474e0
{
    bool FUN_4474e0(int bit);
};
extern Global_4474e0 g_7c23e0_g;
extern short g_68ea88[];

bool FUN_4c8f90(int k)
{
    if (k == 1 || k == 0)
        return 1;
    return g_7c23e0_g.FUN_4474e0(g_68ea88[k]);
}
KEEP_FUNCTION(FUN_4c8f90)

struct Rect_4dd590
{
    int a, b, c, d;
};

struct Obj_4dd590
{
    Rect_4dd590 rect;
    char pad10[0x3e4];
    unsigned char flags;

    void FUN_4dd590(const Rect_4dd590 *r);
};

void Obj_4dd590::FUN_4dd590(const Rect_4dd590 *r)
{
    flags |= 2;
    rect = *r;
}
KEEP_METHOD(void, Obj_4dd590, FUN_4dd590, (const Rect_4dd590 *))

struct Node_4ed0d0
{
    char pad[0x174];
    Node_4ed0d0 *next;
};

struct List_4ed0d0
{
    int cur;
    int count;
    Node_4ed0d0 *head;

    Node_4ed0d0 *FUN_4ed0d0(int i);
};

// NONMATCHING: register choice (counter in edx, index loaded inside the branch)
Node_4ed0d0 *List_4ed0d0::FUN_4ed0d0(int i)
{
    Node_4ed0d0 *n = head;
    int j = 0;
    while (n)
    {
        if (j == i)
            return n;
        n = n->next;
        j++;
    }
    return 0;
}
KEEP_METHOD(Node_4ed0d0 *, List_4ed0d0, FUN_4ed0d0, (int))

struct Node_50fab0 : Base_521910
{
    void *vtbl;
    int f4;
    int kind;
    int fc;
    char pad10[0xc];
    char b1c;
    char b1d;

    __declspec(dllexport) Node_50fab0();
};
extern char g_5e5f28[];

Node_50fab0::Node_50fab0()
{
    b1c = 0;
    b1d = 0;
    fc = 0;
    vtbl = g_5e5f28;
    kind = 0xd;
}

struct Entry_5147d0
{
    int pad0[2];
    int count;
    char rest[0x54];
};
extern Entry_5147d0 g_8577d8_c[];

void FUN_5147d0(const int *index)
{
    Entry_5147d0 *e = &g_8577d8_c[*index];
    if (--e->count <= 0)
        e->count = 0;
}
KEEP_FUNCTION(FUN_5147d0)

struct Entry_408390
{
    char pad0[0x6c];
    int a;
    int b;
    int c;
    char rest[0xa0 - 0x78];
};
extern Entry_408390 g_899b98_e[];

void FUN_408390(int i, int a, int b, int c)
{
    Entry_408390 *e = &g_899b98_e[i];
    e->a = a;
    e->b = b;
    e->c = c;
}
KEEP_FUNCTION(FUN_408390)

struct Row_43d440
{
    char pad0[0x3c];
    short value;
    short pad3e;
};
extern Row_43d440 *g_780110_r[];

short FUN_43d440(int i, int k)
{
    Row_43d440 *r = g_780110_r[i];
    if (!r)
        return 0;
    if (k == -1)
        return 0;
    return r[k].value;
}
KEEP_FUNCTION(FUN_43d440)

struct Fader_446120
{
    void *table;
    int count;
    int pos;
    char mode;
    char padd[3];
    int speed;

    void FUN_446120(void *t, int n, char m, int s);
};

void Fader_446120::FUN_446120(void *t, int n, char m, int s)
{
    table = t;
    count = n;
    speed = s;
    pos = 0;
    mode = m;
}
KEEP_METHOD(void, Fader_446120, FUN_446120, (void *, int, char, int))

struct Load_448820
{
    char pad0[0x10];
    int loaded;
    int state;
    char rest[0x30];
};
extern Load_448820 g_7c2800_m[];



struct Car_4517d0
{
    char pad0[0x5c];
    int ghost;
};
extern Car_4517d0 *g_799d18_g;
extern int g_7d3a00[];
void FUN_44b020(int *, int);
void FUN_44ab10(int *, int);

void FUN_4517d0()
{
    if (!g_799d18_g->ghost)
        FUN_44b020(g_7d3a00, 0);
    else
        FUN_44ab10(g_7d3a00, 0);
}
KEEP_FUNCTION(FUN_4517d0)

extern char g_7d68bf;

struct Scene_453d20
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    char b4;
    char b5;

    void FUN_453d20(char v);
};

void Scene_453d20::FUN_453d20(char v)
{
    g_7d68bf = v != 0;
    if (b5)
        v5();
    else
        v6();
}
KEEP_METHOD(void, Scene_453d20, FUN_453d20, (char))

struct Car_46c060
{
    char pad0[0x11];
    signed char model;
    char pad12[0x9e];
    char matrix[0x40];
};
void FUN_409f90(void *);
void FUN_469ff0(Car_46c060 *, int);
void FUN_40a010();

void FUN_46c060(Car_46c060 *c)
{
    FUN_409f90(c->matrix);
    FUN_469ff0(c, c->model);
    FUN_40a010();
}
KEEP_FUNCTION(FUN_46c060)

// NONMATCHING: register allocation (eax/ecx/edx rotated)
void FUN_47f0e0(int a, int b, float t, short *out)
{
    *out = (short)((int)((short)(b - a) * t) + a);
}

struct Players_48d870
{
    char pad0[0x4b0];
    void *players[8];
    int count;

    char FUN_48d870(void *p);
};

char Players_48d870::FUN_48d870(void *p)
{
    if (p)
    {
        players[count++] = p;
        return 1;
    }
    return 0;
}
KEEP_METHOD(char, Players_48d870, FUN_48d870, (void *))

struct Obj_4963b0
{
    char pad0[0xc];
    int fc;
};
extern Obj_4963b0 *g_83637c_q;

int FUN_4963b0()
{
    if (g_780258 == 4 && g_83637c_q)
        return g_83637c_q->fc != 0;
    return 1;
}
KEEP_FUNCTION(FUN_4963b0)

int FUN_43fa90();
void FUN_43f8c0(int);
int FUN_43f980();
void FUN_43f990(int);

void FUN_49aea0()
{
    if (FUN_43fa90())
        FUN_43f8c0(0x1c);
    if (FUN_43f980())
        FUN_43f990(0x1d);
}
KEEP_FUNCTION(FUN_49aea0)

struct Obj_49f790
{
    int kind;
};
void FUN_49a650_o(Obj_49f790 *);
void FUN_46bb20_o(Obj_49f790 *);
void FUN_470560_o(Obj_49f790 *);

void FUN_49f790(Obj_49f790 *o)
{
    if (o->kind == 8)
    {
        FUN_49a650_o(o);
        FUN_46bb20_o(o);
    }
    else
        FUN_470560_o(o);
}
KEEP_FUNCTION(FUN_49f790)

struct Vec3_4a8e70
{
    float x, y, z;
};

void FUN_4a8e70(Vec3_4a8e70 *v, float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}
KEEP_FUNCTION(FUN_4a8e70)

struct Record_4e0a40
{
    char pad0[0x3f4];
    unsigned char flags;
    char pad3f5[0x17];
};
extern Record_4e0a40 *g_7b17f0_r;

int FUN_4e0a40()
{
    unsigned int i;
    for (i = 0; i < 4; i++)
    {
        if (!(g_7b17f0_r[i].flags & 1))
            return i;
    }
    return -1;
}
KEEP_FUNCTION(FUN_4e0a40)

struct Obj_51b3f0
{
    char pad0[0x1c];
    int value;
};
extern int g_85b2e8;
void FUN_51b260(int);

void FUN_51b3f0(Obj_51b3f0 *o)
{
    int v = o->value;
    g_85b2e8 = 4;
    FUN_51b260(v);
    g_85b2e8 = 0;
}
KEEP_FUNCTION(FUN_51b3f0)

struct Range_445fe0
{
    int lo;
    int hi;
    int pos;
    int span;
    char mode;
    char pad11[3];
    int speed;

    void FUN_445fe0(int lo_, int hi_, char mode_, int speed_);
};

void Range_445fe0::FUN_445fe0(int lo_, int hi_, char mode_, int speed_)
{
    hi = hi_;
    lo = lo_;
    pos = lo_;
    span = hi_ - lo_;
    mode = mode_;
    speed = speed_;
}
KEEP_METHOD(void, Range_445fe0, FUN_445fe0, (int, int, char, int))

void FUN_4249f0(int);

struct Obj_446a20
{
    char pad0[0xac];
    int lives;

    void FUN_446440();
    void FUN_446a20();
};

void Obj_446a20::FUN_446a20()
{
    if (lives > 0)
    {
        lives--;
        FUN_4249f0(1);
    }
    FUN_446440();
}
KEEP_METHOD(void, Obj_446a20, FUN_446a20, ())

extern int g_7d2e88;
extern int g_7d2e80;

int FUN_44be50(int k)
{
    if (!k)
        return g_7d2e80 > 9;
    return g_7d2e88 == 20;
}
KEEP_FUNCTION(FUN_44be50)

struct Node_453c10
{
    char pad0[0x10];
    Node_453c10 *next;
};

struct List_453c10
{
    char pad0[0xc];
    Node_453c10 *head;

    void FUN_453c10(Node_453c10 *n);
};

void List_453c10::FUN_453c10(Node_453c10 *n)
{
    Node_453c10 **pp = &head;
    while (*pp)
        pp = &(*pp)->next;
    *pp = n;
}
KEEP_METHOD(void, List_453c10, FUN_453c10, (Node_453c10 *))

struct Table_456cb0
{
    void FUN_4566c0();
};
extern Table_456cb0 g_7de418_t2;
extern int g_7ee1f0;
extern int g_7ee1f4;
extern int g_7ee1f8;
extern int g_7ee204;

void FUN_456cb0()
{
    g_7de418_t2.FUN_4566c0();
    g_7ee1f0 = 0;
    g_7ee1f4 = 0;
    g_7ee1f8 = 0xf0;
    g_7ee204 = 0;
}
KEEP_FUNCTION(FUN_456cb0)

int FUN_428880(int index);

struct Voice_4652e0
{
    char pad0[8];
    int particle;
    char padc[0x18];
    int delay;

    int FUN_4652e0();
};

int Voice_4652e0::FUN_4652e0()
{
    if (delay > 0)
        return 0;
    if (particle != -1 && FUN_428880(particle) == 1)
        return 0;
    return 1;
}
KEEP_METHOD(int, Voice_4652e0, FUN_4652e0, ())

struct Entry_654868
{
    int value;
    int pad[3];
};
extern Entry_654868 g_654868[];
int FUN_487ee0();
int FUN_487f50();

int FUN_488090(int k)
{
    if (!k)
        return g_654868[FUN_487ee0()].value;
    return g_654868[FUN_487f50()].value;
}
KEEP_FUNCTION(FUN_488090)

extern char g_8303d0_b[3];
extern int g_8303d4_b[3];

void FUN_48bed0(int v)
{
    int i;
    for (i = 0; i < 3; i++)
    {
        if (v == g_8303d4_b[i])
            g_8303d0_b[i] = 0;
    }
}
KEEP_FUNCTION(FUN_48bed0)

struct Menu_493170
{
    char pad0[0x34];
    List_48e440 s34;
    char pad40[0x46c];
    Obj_465250 s4ac;
    char pad4ad[0xb6f];
    Iface s101c;

    void FUN_493170();
};

void Menu_493170::FUN_493170()
{
    s34.FUN_48e440();
    s4ac.FUN_465250();
    s101c.v4();
}
KEEP_METHOD(void, Menu_493170, FUN_493170, ())

struct Sub_495b30
{
    char pad0[0x18];
    int value;
};

struct Obj_495b30
{
    char pad0[0x1c];
    Sub_495b30 *sub;
    char pad20[0xc];
    int f2c;
};
extern Obj_495b30 *g_83637c_s;

int FUN_495b30()
{
    Sub_495b30 *s;
    if (g_780258 == 4)
        return g_83637c_s->f2c;
    s = g_83637c_s->sub;
    if (s)
        return s->value;
    return 0;
}
KEEP_FUNCTION(FUN_495b30)

struct Game_4d66d0
{
    char pad0[0x218];
    int mode;
};
Game_4d66d0 *FUN_4035f0_d();
extern int g_84b208;

struct Menu_4d66d0
{
    char pad0[0x9ac];
    int visits;

    char FUN_4d66d0();
};

char Menu_4d66d0::FUN_4d66d0()
{
    visits++;
    g_84b208 = FUN_4035f0_d()->mode == 3 ? 2 : 0;
    return 1;
}
KEEP_METHOD(char, Menu_4d66d0, FUN_4d66d0, ())

struct Gauge_4f1e30
{
    char pad0[0x14];
    float max;
    int pad18;
    float value;

    void FUN_4f1e30(float v);
};

void Gauge_4f1e30::FUN_4f1e30(float v)
{
    if (v > max)
        v = max;
    if (v <= 0.0f)
        v = max;
    value = v;
}
KEEP_METHOD(void, Gauge_4f1e30, FUN_4f1e30, (float))

struct Item_514e80
{
    void FUN_522280();
    char pad[0x20];
};
extern Item_514e80 g_85a7b8[][16];

void FUN_514e80(const int *index)
{
    int i;
    for (i = 0; i < 16; i++)
        g_85a7b8[*index][i].FUN_522280();
}
KEEP_FUNCTION(FUN_514e80)

struct Obj_442f20
{
    char pad0[0x220];
    signed char index;
    char a[0x20];
    char b[0x20];

    void FUN_442f20(char x, char y);
};

void Obj_442f20::FUN_442f20(char x, char y)
{
    a[index] = x;
    b[index] = y;
}
KEEP_METHOD(void, Obj_442f20, FUN_442f20, (char, char))

int FUN_449c10(unsigned short h, unsigned short m, unsigned short s, unsigned short ms)
{
    return ((h * 60 + m) * 60 + s) * 1000 + ms;
}
KEEP_FUNCTION(FUN_449c10)

extern int g_7d2d88_p;
extern int g_7d2d8c_i;

void FUN_44bff0()
{
    g_7d2d8c_i = 1;
    if (g_7d2d88_p)
    {
        delete[] (char *)g_7d2d88_p;
        g_7d2d88_p = 0;
    }
}
KEEP_FUNCTION(FUN_44bff0)

struct Ghost_465f40
{
    int magic;
    char pad4[0x117];
    char level;
    char rest[0x9b90];
};
extern Ghost_465f40 *g_7f9224_l;

// NONMATCHING: branch layout of the magic test
char FUN_465f40(int i)
{
    Ghost_465f40 *g;
    if (g_7f9224_l)
    {
        g = &g_7f9224_l[i];
        if (g->magic == 0x544f484e)
            return g->level;
    }
    return -1;
}
KEEP_FUNCTION(FUN_465f40)

struct Obj_477220
{
    char pad0[0x20];
    float scale;
};
extern Obj_477220 *g_80fb0c_s;

float FUN_477220()
{
    if (g_80fb0c_s && g_80fb0c_s->scale != 0.0f)
        return g_80fb0c_s->scale;
    return 1.0f;
}
KEEP_FUNCTION(FUN_477220)

struct N_4f15a0
{
    char pad0[0x20];
    N_4f15a0 *child;

    ~N_4f15a0()
    {
        delete child;
    }
};

struct Owner_4f15f0
{
    char pad0[0x14];
    N_4f15a0 *node;

    void FUN_4f15f0();
};

void Owner_4f15f0::FUN_4f15f0()
{
    delete node;
}
KEEP_METHOD(void, Owner_4f15f0, FUN_4f15f0, ())

struct N_4f1460
{
    char pad0[0x80];
    N_4f1460 *child;

    ~N_4f1460()
    {
        delete child;
    }
};

struct N_4f1490
{
    char pad0[0x100];
    N_4f1490 *child;

    ~N_4f1490()
    {
        delete child;
    }
};

struct N_4f1570
{
    char pad0[0x80];
    N_4f1570 *child;

    ~N_4f1570()
    {
        delete child;
    }
};

void *matching_delete_4f1460(N_4f1460 *n)
{
    delete n;
    return 0;
}

struct Owner_4f1620
{
    int pad0[2];
    N_4f1570 *node;

    void FUN_4f1620();
};

void Owner_4f1620::FUN_4f1620()
{
    delete node;
}
KEEP_METHOD(void, Owner_4f1620, FUN_4f1620, ())

void *matching_delete_4f1490(N_4f1490 *n)
{
    delete n;
    return 0;
}

struct Range_48bcf0
{
    int pad0;
    float lo;
    float hi;
};

int FUN_48bcf0(const Range_48bcf0 *r, float v)
{
    if (r && !(r->lo > v) && !(v >= r->hi))
        return 1;
    return 0;
}
KEEP_FUNCTION(FUN_48bcf0)

void FUN_4409c0();

struct Menu_4afe70
{
    char pad0[0x4d4];
    Iface s4d4;
    char pad4d8[0x488];
    Iface s960;

    void FUN_4afe70();
};

void Menu_4afe70::FUN_4afe70()
{
    s960.v4();
    s4d4.v4();
    FUN_4409c0();
}
KEEP_METHOD(void, Menu_4afe70, FUN_4afe70, ())

extern int g_84288c;
extern int g_8428b0;
extern int g_842890;

void FUN_4b89b0()
{
    FUN_4285a0(g_84288c);
    FUN_4285a0(g_8428b0);
    FUN_4285a0(g_842890);
}
KEEP_FUNCTION(FUN_4b89b0)

extern int g_659940;

struct Menu_4c73e0
{
    char pad0[0x56c];
    int sel56c;
    char pad570[0x1514];
    int sel1a84;

    void FUN_4c73e0();
    void FUN_4c8630();
};

void Menu_4c73e0::FUN_4c73e0()
{
    if (sel1a84 > 0)
    {
        sel1a84--;
        g_659940--;
        FUN_4249f0(1);
    }
}
KEEP_METHOD(void, Menu_4c73e0, FUN_4c73e0, ())

void Menu_4c73e0::FUN_4c8630()
{
    if (sel56c > 0)
    {
        sel56c--;
        g_659940--;
        FUN_4249f0(1);
    }
}
KEEP_METHOD(void, Menu_4c73e0, FUN_4c8630, ())

struct Game_4deee0
{
    void FUN_441130();
};
Game_4deee0 *FUN_4035f0_e();

struct Menu_4deee0
{
    char pad0[0x38];
    List_4eda60 s38;
    char pad44[0x4bc];
    Iface s500;

    void FUN_4deee0();
};

void Menu_4deee0::FUN_4deee0()
{
    s500.v4();
    s38.FUN_4eda60();
    FUN_4035f0_e()->FUN_441130();
}
KEEP_METHOD(void, Menu_4deee0, FUN_4deee0, ())

struct Node_512190 : Base_521910
{
    void *vtbl;
    int f4;
    int kind;
    int fc;
    float value;

    __declspec(dllexport) Node_512190();
};
extern char g_5e6094[];

Node_512190::Node_512190()
{
    vtbl = g_5e6094;
    kind = 6;
    fc = 0;
    value = 0.0f;
}

struct Check_4c7670
{
    virtual void v0();
    virtual void v1();
    virtual int v2();
};

struct Menu_4c7670
{
    char pad0[0x1f14];
    Check_4c7670 s1f14;
    char pad1f18[0x12ac];
    char b31c4;

    void FUN_4c7630();
    int FUN_4c7670();
};

int Menu_4c7670::FUN_4c7670()
{
    if (b31c4 && s1f14.v2())
        FUN_4c7630();
    return 0;
}
KEEP_METHOD(int, Menu_4c7670, FUN_4c7670, ())

struct Entry_85b368
{
    int kind;
    char rest[0x28];
};
extern Entry_85b368 g_85b368_e[];
extern int g_85b350;

struct Count_50b350
{
    char pad0[0xc];
    int count;

    void FUN_50b350();
    void FUN_511730();
};

void Count_50b350::FUN_50b350()
{
    int i;
    count = 0;
    for (i = 0; i < g_85b350; i++)
    {
        if (g_85b368_e[i].kind == 9)
            count++;
    }
}
KEEP_METHOD(void, Count_50b350, FUN_50b350, ())

void Count_50b350::FUN_511730()
{
    int i;
    count = 0;
    for (i = 0; i < g_85b350; i++)
    {
        if (g_85b368_e[i].kind == 7)
            count++;
    }
}
KEEP_METHOD(void, Count_50b350, FUN_511730, ())

struct Writer_4323a0
{
    char FUN_523580(int);
    char FUN_523300(int, int);
    char FUN_4323a0(int v);
};

char Writer_4323a0::FUN_4323a0(int v)
{
    if (FUN_523580(10) && FUN_523300(v, 0x40))
        return 1;
    return 0;
}
KEEP_METHOD(char, Writer_4323a0, FUN_4323a0, (int))

struct Range_446050
{
    int lo;
    int hi;
    int pos;
    int span;
    char wrap;

    void FUN_446050();
};

void Range_446050::FUN_446050()
{
    if (pos > lo)
    {
        pos--;
        FUN_4249f0(1);
    }
    else if (wrap)
    {
        pos = hi;
        FUN_4249f0(1);
    }
}
KEEP_METHOD(void, Range_446050, FUN_446050, ())

struct Car_44bd20
{
    char pad0[0x5c];
    int f5c;
    char pad60[0x124];
    int f184;
};
extern Car_44bd20 *g_799d18_d;
extern int g_7d2d80;
extern int g_7d3068;

int FUN_44bd20()
{
    Car_44bd20 *c = g_799d18_d;
    if (c->f184 && c->f5c && g_7d2d80 == 20 && g_7d3068 >= 0)
        return g_7d3068;
    return -1;
}
KEEP_FUNCTION(FUN_44bd20)

struct Mode_44dd60
{
    char pad0[0x7c];
    short w7c;
    short w7e;
};

struct Obj_44dd60
{
    char pad0[0x14];
    Mode_44dd60 *a;
    Mode_44dd60 *b;
};
Obj_44dd60 *FUN_44c8d0_d(int key);

// NONMATCHING: short return 0: EXE uses xor eax,eax (3052 xor ax,ax) and puts it last
short FUN_44dd60(int key, int which)
{
    Obj_44dd60 *o = FUN_44c8d0_d(key);
    if (o)
    {
        if (!which)
            return o->a->w7c;
        return o->b->w7c;
    }
    return 0;
}
KEEP_FUNCTION(FUN_44dd60)

// NONMATCHING: short return 0: EXE uses xor eax,eax (3052 xor ax,ax) and puts it last
short FUN_44dd90(int key, int which)
{
    Obj_44dd60 *o = FUN_44c8d0_d(key);
    if (o)
    {
        if (!which)
            return o->a->w7e;
        return o->b->w7e;
    }
    return 0;
}
KEEP_FUNCTION(FUN_44dd90)

struct Pair_46c8a0
{
    signed char key;
    signed char value;
};
extern Pair_46c8a0 g_5b3c74[];

int FUN_46c8a0(char v)
{
    int i;
    if (v == 0x1e)
        return 0x1d;
    for (i = 0;; i++)
    {
        if (g_5b3c74[i].key >= 0 && g_5b3c74[i].key == v)
            return g_5b3c74[i].value;
    }
}
KEEP_FUNCTION(FUN_46c8a0)

extern int g_656234;
extern int g_830398;
int FUN_451350(int);
void FUN_44fef0(int);

void FUN_48b3a0()
{
    if (g_656234 < 60)
    {
        if (FUN_451350(0) == 1)
            FUN_44fef0(1);
        g_830398 = 1;
    }
}
KEEP_FUNCTION(FUN_48b3a0)

struct Msg_4917a0
{
    int id;
    short a;
    short b;
    int extra;

    char FUN_4917a0(const int *p, short a_, short b_, const int *q);
};

char Msg_4917a0::FUN_4917a0(const int *p, short a_, short b_, const int *q)
{
    id = *p;
    a = a_;
    b = b_;
    if (q)
        extra = *q;
    return 1;
}
KEEP_METHOD(char, Msg_4917a0, FUN_4917a0, (const int *, short, short, const int *))

void FUN_4ab2b0()
{
    float *p = FUN_440a60(0x80, 1);
    memset(p, 0, 0x80);
    p[29] = 1.0f;
}
KEEP_FUNCTION(FUN_4ab2b0)

struct Part_51b7b0
{
    void FUN_51b7b0(void *, int, int);
};
extern char g_5c96d8[];
extern char g_84aa00;
extern int g_68c81c;

struct Menu_4c5dc0
{
    int pad0;
    int f4;
    char pad8[0x2c];
    Part_51b7b0 s34;

    char FUN_4c5dc0();
};

char Menu_4c5dc0::FUN_4c5dc0()
{
    f4 = 0x53;
    s34.FUN_51b7b0(g_5c96d8, 0, 6);
    g_84aa00 = 0;
    g_68c81c = 3;
    return 1;
}
KEEP_METHOD(char, Menu_4c5dc0, FUN_4c5dc0, ())

struct Inner_4ed3e0
{
    void FUN_4ed3e0();
};

struct Menu_4e0070
{
    char pad0[0x38];
    Inner_4ed3e0 s38;
    char pad39[0x747];
    Iface s780;
    char pad784[0x13df];
    char b1b63;

    void FUN_4dfd10();
    void FUN_4e0070();
};

void Menu_4e0070::FUN_4e0070()
{
    if (!b1b63)
    {
        FUN_4dfd10();
        s38.FUN_4ed3e0();
        s780.v3();
    }
}
KEEP_METHOD(void, Menu_4e0070, FUN_4e0070, ())

struct Bone_4f1ec0
{
    char bytes[0x350];
};

struct Mesh_4f1ec0
{
    char pad0[0x68];
    short count;
    char pad6a[0xa];
    Bone_4f1ec0 *bones;

    Bone_4f1ec0 *FUN_4f1ec0(int key);
};

// NONMATCHING: branch layout of the bounds test
Bone_4f1ec0 *Mesh_4f1ec0::FUN_4f1ec0(int key)
{
    int i = key & 0x7fff;
    if (count <= i || (key & 0x8000))
        return 0;
    return &bones[i];
}
KEEP_METHOD(Bone_4f1ec0 *, Mesh_4f1ec0, FUN_4f1ec0, (int))

struct Node_511ac0 : Base_521910
{
    void *vtbl;
    int f4;
    int kind;
    int fc;
    float value;
    int f14;
    int f18;

    __declspec(dllexport) Node_511ac0();
};
extern char g_5e603c[];

Node_511ac0::Node_511ac0()
{
    fc = 0;
    f14 = 0;
    f18 = 0;
    vtbl = g_5e603c;
    kind = 8;
    value = 0.0f;
}

struct Mat_402420
{
    int w[16];
};

struct Blk_402420
{
    int w[7];
};

struct Obj_402420
{
    char pad0[0x54];
    Blk_402420 blk;
    Mat_402420 mat;

    void FUN_402420(const Mat_402420 *m, const Blk_402420 *b);
};

void Obj_402420::FUN_402420(const Mat_402420 *m, const Blk_402420 *b)
{
    if (m)
        mat = *m;
    if (b)
        blk = *b;
}
KEEP_METHOD(void, Obj_402420, FUN_402420, (const Mat_402420 *, const Blk_402420 *))

struct Msg_430740
{
    int id;
    unsigned short kind;
};
struct Global_988eb4
{
    void FUN_491e60();
};
extern Global_988eb4 g_988eb4_g;
extern int g_988ed0;
extern int g_7d689c;
extern int g_7d6898;

void __stdcall FUN_430740(const Msg_430740 *m)
{
    g_988ed0 = -1;
    g_7d689c = m->id;
    g_7d6898 = m->kind;
    g_988eb4_g.FUN_491e60();
}
KEEP_FUNCTION(FUN_430740)

struct Spin_446190
{
    int pad0;
    int max;
    int pos;
    char wrap;

    void FUN_446190();
};

void Spin_446190::FUN_446190()
{
    if (!pos)
    {
        if (wrap)
        {
            pos = max - 1;
            FUN_4249f0(1);
        }
    }
    else
    {
        pos--;
        FUN_4249f0(1);
    }
}
KEEP_METHOD(void, Spin_446190, FUN_446190, ())

extern int g_7d26a8[];
void FUN_44a1d0();

void FUN_449f50()
{
    if (!g_799d18_g->ghost)
        FUN_44b020(g_7d26a8, 1);
    else
        FUN_44ab10(g_7d26a8, 1);
    FUN_44a1d0();
}
KEEP_FUNCTION(FUN_449f50)

struct Slot_46ef10
{
    int id;
    char rest[0x58];
};
extern Slot_46ef10 g_8037c8_s[32];
extern int g_804354;
extern int g_8037b4;

void FUN_46ef10()
{
    int i;
    for (i = 0; i < 32; i++)
        g_8037c8_s[i].id = 0x19a;
    g_804354 = 0;
    g_8037b4 = 0;
}
KEEP_FUNCTION(FUN_46ef10)

struct Entry_476710
{
    char pad0[0x10];
    unsigned char state;
    char pad11[0xb];
};
extern Entry_476710 *g_80fb20_e;
extern int g_80fb04;

// NONMATCHING: EXE adds the entry address before reading the state
Entry_476710 *FUN_476710(int i)
{
    Entry_476710 *e;
    if (i < 0 || i > g_80fb04)
        return 0;
    e = &g_80fb20_e[i];
    return e->state == 0xff ? 0 : e;
}
KEEP_FUNCTION(FUN_476710)

struct Obj_487d10
{
    char pad0[0x10];
    Mat_402420 m;
};
void FUN_40a0d0_m(Mat_402420 *);

void FUN_487d10(Obj_487d10 *o, const Mat_402420 *m)
{
    if (m)
        o->m = *m;
    else
        FUN_40a0d0_m(&o->m);
}
KEEP_FUNCTION(FUN_487d10)

int FUN_401030(int);
void FUN_427630();

void FUN_48b0f0()
{
    FUN_401030(0);
    FUN_427630();
    FUN_4401d0(0x17f);
    FUN_4401d0(0x181);
    FUN_440330(8, 0x18);
}
KEEP_FUNCTION(FUN_48b0f0)

extern int g_836350_i;
extern char *g_836354;
extern int g_836358;

void FUN_4961b0()
{
    char *p = g_836354;
    g_836350_i = 0;
    delete[] p;
    g_836354 = 0;
    g_836358 = 1;
}
KEEP_FUNCTION(FUN_4961b0)

extern int g_8367ec;
extern char g_8369a8;
extern char g_836918;
void FUN_43f900(int);
void FUN_424940(int);

// NONMATCHING: EXE stores immediates (3052 shares a zero register)
void placeholder_499e80()
{
    g_8367ec = 0;
    g_8369a8 = 0;
    g_836918 = 0;
    FUN_43f900(0x1e0);
    FUN_424940(0);
}
KEEP_FUNCTION(placeholder_499e80)

extern int g_7c24ec;
extern unsigned char g_7c27d4;
int FUN_4505d0();
void FUN_49a4f0();
void FUN_428600();

// NONMATCHING: or/add order after the call (scheduling)
void FUN_49d1e0()
{
    int base = g_7c24ec;
    int r = FUN_4505d0();
    g_7c27d4 |= 2;
    g_7c24ec = r + base;
    FUN_49a4f0();
    FUN_428600();
}
KEEP_FUNCTION(FUN_49d1e0)

void FUN_44fd00();
void FUN_42ebf0();
void FUN_4489f0();
void FUN_42dfd0();
void FUN_429a10();
int FUN_45aef0();
void FUN_487240();
void FUN_4b6f80();

void FUN_49f370()
{
    FUN_44fd00();
    FUN_42ebf0();
    FUN_4489f0();
    FUN_4489c0();
    FUN_42dfd0();
    FUN_429a10();
    FUN_45aef0();
    FUN_487240();
    FUN_4b6f80();
}
KEEP_FUNCTION(FUN_49f370)

extern int g_8420fc;

void FUN_4aed20()
{
    FUN_428600();
    g_8420fc = 0;
    g_6840ec = -1;
    g_6840f0 = -1;
    g_6840f4 = -1.0f;
}
KEEP_FUNCTION(FUN_4aed20)

struct Pad_4afd90
{
    unsigned int flags;
    char pad4[0x90];
    int two;
    char pad98[0xc];
    short delay;
};
extern Pad_4afd90 *g_79f5ec_p;

void FUN_4afd90(int mode)
{
    Pad_4afd90 *p = g_79f5ec_p;
    int two = mode == 2;
    p->delay = 0x78;
    p->two = two;
    if (two)
        g_79f5ec_p->flags |= 2;
}
KEEP_FUNCTION(FUN_4afd90)

struct Obj_51bc30
{
    int pad;
    Obj_465250 inner;

    bool FUN_51bc30();
};

struct Voice_4c9910
{
    char pad0[8];
    int particle;
    char padc[0x94];

    void FUN_465250();
};

struct Menu_4c9910
{
    char pad0[0x3c];
    Obj_465250 s3c;
    char pad3d[0x1df];
    Voice_4c9910 s21c;
    char pad2bc[0xa0];
    Obj_51bc30 s35c;

    void FUN_4c9910();
};

void Menu_4c9910::FUN_4c9910()
{
    s35c.FUN_51bc30();
    s3c.FUN_465250();
    if (s21c.particle != -1)
        s21c.FUN_465250();
}
KEEP_METHOD(void, Menu_4c9910, FUN_4c9910, ())

struct Part_51edc0
{
    void FUN_51edc0();
};

struct Menu_4cc390
{
    char pad0[0x33c];
    Part_51edc0 s33c;
    char pad33d[0x26ea7];
    Iface a;
    char pad271e8[0x914];
    Iface b;

    void FUN_4cc390();
};

void Menu_4cc390::FUN_4cc390()
{
    s33c.FUN_51edc0();
    a.v3();
    b.v3();
}
KEEP_METHOD(void, Menu_4cc390, FUN_4cc390, ())

struct Menu_4ce3b0
{
    char pad0[0x298];
    Part_51edc0 s298;
    char pad299[0x26eab];
    Iface a;
    char pad27148[0x488];
    Iface b;

    void FUN_4ce3b0();
};

void Menu_4ce3b0::FUN_4ce3b0()
{
    s298.FUN_51edc0();
    a.v3();
    b.v3();
}
KEEP_METHOD(void, Menu_4ce3b0, FUN_4ce3b0, ())

struct Menu_4d9430
{
    char pad0[0x33c];
    Part_51edc0 s33c;
    char pad33d[0x26eab];
    Iface a;
    char pad271ec[0x488];
    Iface b;

    void FUN_4d9430();
};

void Menu_4d9430::FUN_4d9430()
{
    s33c.FUN_51edc0();
    a.v3();
    b.v3();
}
KEEP_METHOD(void, Menu_4d9430, FUN_4d9430, ())

struct Item_4d4200
{
    int value;
    char pad[0x18];
};

struct Menu_4d4200
{
    char pad0[0x3c];
    Item_4d4200 items[0x14];
    char pad[0x380 - 0x3c - 0x14 * 0x1c];
    int sel;
    char pad384[0x85c];
    int state;

    __declspec(dllexport) int FUN_4d4200(int i);
};

int Menu_4d4200::FUN_4d4200(int i)
{
    int r = 0;
    if (state != 0xcf)
    {
        if (i < 0)
            return items[sel].value;
        r = sel + i;
    }
    return r;
}

struct Mask_453720
{
    int mask;
    int a;
    int b;
    int c;
};
extern Mask_453720 g_7d6810_m[][7];
extern Mask_453720 g_7d6790_m[8];
int FUN_47f110();


int FUN_453750(int i)
{
    int k = FUN_47f110();
    Mask_453720 *m;
    if (k >= 0)
        m = g_7d6810_m[k];
    else
        m = g_7d6790_m;
    return m[i].b;
}
KEEP_FUNCTION(FUN_453750)

int FUN_453780(int i)
{
    int k = FUN_47f110();
    Mask_453720 *m;
    if (k >= 0)
        m = g_7d6810_m[k];
    else
        m = g_7d6790_m;
    return m[i].c;
}
KEEP_FUNCTION(FUN_453780)

struct Stream_4917d0
{
    virtual void write(const void *data, int size);
};

struct Msg_4917d0
{
    int id;
    short a;
    short b;
    int extra;

    void FUN_4917d0(Stream_4917d0 *w);
};

void Msg_4917d0::FUN_4917d0(Stream_4917d0 *w)
{
    w->write(&id, 4);
    w->write(&a, 2);
    w->write(&extra, 4);
}
KEEP_METHOD(void, Msg_4917d0, FUN_4917d0, (Stream_4917d0 *))

struct Part_48e440
{
    void FUN_48e440();
};

struct Part_446830
{
    void FUN_446830();
};

struct Menu_4d4110
{
    char pad0[0x37c];
    int f37c;
    Part_48e440 p380;
    char pad381[0x657];
    Part_446830 p9d8;

    void FUN_4d3ee0(int id);
    void FUN_4d4110();
    void FUN_4d41d0();
};

void Menu_4d4110::FUN_4d4110()
{
    p380.FUN_48e440();
    p9d8.FUN_446830();
    FUN_4d3ee0(0x18);
    f37c = 0;
}
KEEP_METHOD(void, Menu_4d4110, FUN_4d4110, ())

void Menu_4d4110::FUN_4d41d0()
{
    p380.FUN_48e440();
    p9d8.FUN_446830();
    FUN_4d3ee0(0x1b);
    f37c = 0;
}
KEEP_METHOD(void, Menu_4d4110, FUN_4d41d0, ())

struct Part_4c5440
{
    void FUN_4c5440();
};

struct Menu_4d6340
{
    char pad0[0x34];
    List_48e440 s34;
    char pad40[0x6fc];
    Part_4c5440 s73c;
    char pad73d[0x27b];
    char b9b8;
    char pad9b9[3];
    Iface s9bc;

    void FUN_4d6340();
};

void Menu_4d6340::FUN_4d6340()
{
    s34.FUN_48e440();
    s73c.FUN_4c5440();
    s9bc.v4();
    b9b8 = 1;
}
KEEP_METHOD(void, Menu_4d6340, FUN_4d6340, ())

struct Label_4edc80
{
    void FUN_4edc80();
};

struct Menu_4e0920
{
    char pad0[0x34];
    List_4eda60 s34;
    char pad40[0x30];
    Label_4edc80 s70;
    char pad71[0x8b];
    Label_4edc80 sfc;
    char padfd[0x8f];
    Iface s18c;

    void FUN_4e0920();
};

void Menu_4e0920::FUN_4e0920()
{
    s34.FUN_4eda60();
    s18c.v4();
    s70.FUN_4edc80();
    sfc.FUN_4edc80();
}
KEEP_METHOD(void, Menu_4e0920, FUN_4e0920, ())

struct Menu_4e4700
{
    char pad0[0x130];
    Iface s130;
    char pad134[0x3060];
    Iface s3194;

    void FUN_4e4700();
};

void Menu_4e4700::FUN_4e4700()
{
    s130.v4();
    s3194.v4();
    FUN_4035f0_e()->FUN_441130();
}
KEEP_METHOD(void, Menu_4e4700, FUN_4e4700, ())

struct Widget_4e8040
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();

    char FUN_48cbb0();
};

struct Menu_4e8040
{
    char pad0[0x34];
    char busy;
    char pad35[7];
    Inner_4ed3e0 s3c;
    char pad3d[0x3f];
    Widget_4e8040 s7c;

    void FUN_4e8040();
};

void Menu_4e8040::FUN_4e8040()
{
    s7c.v3();
    if (s7c.FUN_48cbb0() && !busy)
        s3c.FUN_4ed3e0();
}
KEEP_METHOD(void, Menu_4e8040, FUN_4e8040, ())

struct Anim_4fc800
{
    void FUN_465aa0();
    void FUN_4659f0();
    char pad[0xa0];
};

struct Anims_4fc800
{
    char pad0[0x5828];
    Anim_4fc800 a[15];
    Anim_4fc800 b[31];
    Anim_4fc800 c;

    void FUN_4fc800();
};

void Anims_4fc800::FUN_4fc800()
{
    int i;
    for (i = 0; i < 15; i++)
        a[i].FUN_465aa0();
    c.FUN_4659f0();
}
KEEP_METHOD(void, Anims_4fc800, FUN_4fc800, ())

struct Obj_4fdf60
{
    char pad0[0x184];
    float rate;
    char pad188[0x7484];
    float timer;

    void FUN_4fdf60();
};

void Obj_4fdf60::FUN_4fdf60()
{
    float t = timer;
    if (t > 0.0f)
    {
        t -= rate;
        timer = t;
        if (0.0f > t)
            timer = 0.0f;
    }
}
KEEP_METHOD(void, Obj_4fdf60, FUN_4fdf60, ())

struct E20_51f6b0 { char b[20]; };
struct E24_51f720 { char b[24]; };
struct E12_5203c0 { char b[12]; };
struct E40_520450 { char b[40]; };
struct E72_520570 { char b[72]; };

E20_51f6b0 *FUN_51f6b0(int n)
{
    E20_51f6b0 *p = (E20_51f6b0 *)malloc(n * sizeof(E20_51f6b0));
    memset(p, 0, n * sizeof(E20_51f6b0));
    return p;
}
KEEP_FUNCTION(FUN_51f6b0)

E24_51f720 *FUN_51f720(int n)
{
    E24_51f720 *p = (E24_51f720 *)malloc(n * sizeof(E24_51f720));
    memset(p, 0, n * sizeof(E24_51f720));
    return p;
}
KEEP_FUNCTION(FUN_51f720)

E12_5203c0 *FUN_5203c0(int n)
{
    E12_5203c0 *p = (E12_5203c0 *)malloc(n * sizeof(E12_5203c0));
    memset(p, 0, n * sizeof(E12_5203c0));
    return p;
}
KEEP_FUNCTION(FUN_5203c0)

E40_520450 *FUN_520450(int n)
{
    E40_520450 *p = (E40_520450 *)malloc(n * sizeof(E40_520450));
    memset(p, 0, n * sizeof(E40_520450));
    return p;
}
KEEP_FUNCTION(FUN_520450)

E72_520570 *FUN_520570(int n)
{
    E72_520570 *p = (E72_520570 *)malloc(n * sizeof(E72_520570));
    memset(p, 0, n * sizeof(E72_520570));
    return p;
}
KEEP_FUNCTION(FUN_520570)

struct Obj_525f80
{
    void FUN_525f80();
};

struct Obj_438110
{
    char pad0[0x1c];
    int f1c;
    char pad20[0x10];
    Obj_525f80 *res;
    char pad34[0x28];
    int f5c;
    int f60;
    int f64;
    char b68;
    char b69;

    void FUN_48f900();
    void FUN_438110();
};

void Obj_438110::FUN_438110()
{
    FUN_48f900();
    f5c = 0;
    f60 = 0;
    f1c = 0;
    if (res)
    {
        res->FUN_525f80();
        res = 0;
    }
    f64 = 0;
    b68 = 0;
    b69 = 0;
}
KEEP_METHOD(void, Obj_438110, FUN_438110, ())

extern char g_780254;
extern char g_780248_b;
extern char g_780270_b;
extern int g_780264;
extern int g_780274;
extern int g_78025c;

void FUN_43f990(int v)
{
    g_780254 = 0;
    g_780248_b = 0;
    g_780270_b = 0;
    g_780264 = 0;
    FUN_4409c0();
    g_780274 = 1;
    g_78025c = v;
}
KEEP_FUNCTION(FUN_43f990)


extern int g_7d3a6c_v[2];
void FUN_411a50(int);

void FUN_451a00()
{
    FUN_411a50(g_7d3a6c_v[0]);
    g_7d3a6c_v[0] = 0;
    FUN_411a50(g_7d3a6c_v[1]);
    g_7d3a6c_v[1] = 0;
}
KEEP_FUNCTION(FUN_451a00)

struct Node_453ca0
{
    virtual void v0();
    int value;
    int pad[2];
    Node_453ca0 *next;
};
extern Node_453ca0 g_830bec_h;

struct Obj_453ca0
{
    int pad;
    char b4;
    char b5;
    char pad6[6];
    Node_453ca0 *head;

    char FUN_453ca0();
};

char Obj_453ca0::FUN_453ca0()
{
    Node_453ca0 *n;
    for (n = head; n; n = n->next)
    {
        if ((n != &g_830bec_h || b5) && n->value == 1)
            return 1;
    }
    return 0;
}
KEEP_METHOD(char, Obj_453ca0, FUN_453ca0, ())

struct Row_470210a
{
    char bytes[0x6120];
};
struct Row_470210b
{
    char bytes[0x5490];
};
extern Row_470210a g_804480_r[];
extern Row_470210b g_80a670_r[];
extern char g_80fb10[];

void *FUN_470210(int kind, int, int b)
{
    if (!kind)
    {
        if (b > 5)
            return g_80fb10;
        return &g_804480_r[b];
    }
    return &g_80a670_r[b];
}
KEEP_FUNCTION(FUN_470210)

char FUN_495990_c();
extern unsigned char g_7c25b7[][5];
extern int g_67e6a4;
extern int g_67e6a8;

char FUN_4959e0()
{
    int k;
    if (!FUN_495990_c())
        return 0;
    k = g_7c25b7[g_67e6a4][g_67e6a8];
    if (k < 4 || k == 7)
        return 0;
    return 1;
}
KEEP_FUNCTION(FUN_4959e0)

int FUN_43f8e0();
extern short g_8367bc;

void FUN_499e50()
{
    int v = FUN_43f8e0();
    int m = g_780258;
    if ((v < 0x11 || v > 0x12) && (m < 3 || m > 4) && g_8367bc <= 0)
        FUN_428600();
}
KEEP_FUNCTION(FUN_499e50)

extern char g_8367c0[44];
extern int g_836718;
extern int g_83679c;
extern int g_8369ac;
extern int g_8369b0;
extern int g_836798;

void FUN_49ba50()
{
    memset(g_8367c0, 0, sizeof(g_8367c0));
    g_836718 = 5;
    g_83679c = 0;
    g_8369ac = 0;
    g_8369b0 = 0;
    g_836798 = 0;
}
KEEP_FUNCTION(FUN_49ba50)

extern int g_687774;
extern int g_687778;

void FUN_4b7630()
{
    FUN_4285a0(g_687774);
    g_687774 = -1;
    FUN_4285a0(g_687778);
    g_687778 = -1;
}
KEEP_FUNCTION(FUN_4b7630)

extern short g_68eac8[][8];

bool placeholder_4c8fc0(int a, int b)
{
    int v = g_68eac8[a][b];
    if (v == -2)
        return 0;
    if (v == -1)
        return 1;
    return g_7c23e0_g.FUN_4474e0(v);
}
KEEP_FUNCTION(placeholder_4c8fc0)

struct Menu_4d4090
{
    char pad0[0x380];
    Part_48e440 p380;
    char pad381[0x657];
    Part_446830 p9d8;
    char pad9d9[0x163];
    Obj_465250 sb3c;

    void FUN_4d4090();
};

void Menu_4d4090::FUN_4d4090()
{
    FUN_401030(0);
    sb3c.FUN_465250();
    p380.FUN_48e440();
    p9d8.FUN_446830();
}
KEEP_METHOD(void, Menu_4d4090, FUN_4d4090, ())

struct Node_511ea0 : Base_521910
{
    void *vtbl;
    int f4;
    int kind;
    int fc;
    int f10;
    float value;
    int f18;
    int f1c;

    __declspec(dllexport) Node_511ea0();
};
extern char g_5e6068[];

Node_511ea0::Node_511ea0()
{
    fc = 0;
    f10 = 0;
    f18 = 0;
    f1c = 0;
    vtbl = g_5e6068;
    kind = 7;
    value = 0.0f;
}

struct Obj_403960
{
    char pad0[0x54];
    Blk_402420 blk;
    char pad70[0x360];
    Mat_402420 mat;

    void FUN_403960(const Mat_402420 *m, const Blk_402420 *b);
};

void Obj_403960::FUN_403960(const Mat_402420 *m, const Blk_402420 *b)
{
    if (m)
        mat = *m;
    if (b)
        blk = *b;
}
KEEP_METHOD(void, Obj_403960, FUN_403960, (const Mat_402420 *, const Blk_402420 *))

struct Table_406600
{
    int pad0[2];
    unsigned int count;
};

struct Slot_406600
{
    Table_406600 *table;
    char pad4[0x20];
    int **values;
};
Slot_406600 *FUN_448810_s(int);

int FUN_406600(unsigned int id)
{
    unsigned int lo = id & 0xffff;
    Slot_406600 *s = FUN_448810_s(id >> 16);
    if (lo >= s->table->count)
        return 0;
    return (*s->values)[lo];
}
KEEP_FUNCTION(FUN_406600)


extern int g_7f94c4;
extern int g_7f94c8;
extern int g_7f94cc;
extern int g_7f94d0;
extern int g_7f94d4;

void FUN_46c280(const int *p)
{
    g_7f94c4 = p[0];
    g_7f94c8 = p[1];
    g_7f94cc = p[2];
    g_7f94d0 = p[3];
    g_7f94d4 = p[4];
}
KEEP_FUNCTION(FUN_46c280)

struct Obj_46c490
{
    char pad[0x378];
    int active;
    int count;
    float step;
};
extern Obj_46c490 *g_79f574;

void FUN_46c490(int n, float total)
{
    Obj_46c490 *o = g_79f574;
    o->active = 1;
    o->count = n;
    o->step = total / (float)n;
}
KEEP_FUNCTION(FUN_46c490)

extern char g_836374_c;
extern char g_5c1dac[];
int FUN_4f12a0(const char *, void *, int, int);

char FUN_496180()
{
    g_836374_c = 0;
    if (g_836358 < 3 && !FUN_4f12a0(g_5c1dac, &g_836350_i, 1, 0))
        return 0;
    return 1;
}

struct Rand24_4fc460
{
    int v[24];

    void FUN_4fc460(int n);
};

void Rand24_4fc460::FUN_4fc460(int n)
{
    for (int i = 0; i < 24; i++)
    {
        if (n == 0)
            v[i] = n;
        else
            v[i] = rand() % n;
    }
}
KEEP_METHOD(void, Rand24_4fc460, FUN_4fc460, (int))

void FUN_440a10(int start, int n);

void FUN_424ae0()
{
    int i;
    FUN_427630();
    for (i = 0; i < 17; i++)
        g_955ae8[i].value = 0;
    FUN_440a10(0x17f, 1);
}
KEEP_FUNCTION(FUN_424ae0)

inline int level_4591c0(int i)
{
    int v = g_7de420_l[i].level;
    if (v < 1)
        return 1;
    if (v > 8)
        return 8;
    return v;
}

char FUN_4591c0(int i)
{
    if (g_7d68ac_m)
        return level_4591c0(i);
    return 0;
}
KEEP_FUNCTION(FUN_4591c0)

extern char g_83daf4_c;
extern char g_83db00_c;
extern char g_83daf8_c;
extern char g_83daeb_c;
int FUN_4b6f20();

void FUN_49ef40(char *out)
{
    out[0] = g_83daf4_c;
    out[1] = g_83db00_c;
    out[2] = g_83daf8_c;
    out[3] = g_83daeb_c;
    out[4] = (char)FUN_4b6f20();
}
KEEP_FUNCTION(FUN_49ef40)

void FUN_49a650_r(Rec_83db70 *r, int v);
extern int g_680bf4[4];

void FUN_49f800()
{
    for (int i = 0; i < 4; i++)
        FUN_49a650_r(&g_83db70[i], g_680bf4[i]);
}
KEEP_FUNCTION(FUN_49f800)

struct ShortPair_4a20f0
{
    short a;
    unsigned short b;
};
extern ShortPair_4a20f0 g_841b4c_p[];
extern int g_680bd0;

// NONMATCHING: register allocation of the -1 result
int FUN_4a20f0(unsigned short x)
{
    int r = -1;
    for (int i = 0; i < g_680bd0; i++)
    {
        if (x < (unsigned short)g_841b4c_p[i + 1].a)
            return g_841b4c_p[i].b;
    }
    return r;
}
KEEP_FUNCTION(FUN_4a20f0)

struct Entry_521270
{
    char pad0[8];
    short id;
    char state;
    char pad1;
    char value;
    char pad2[3];
    int timer;
};

void FUN_521270(Entry_521270 *e, char v)
{
    for (int i = 0; i < 100; i++, e++)
    {
        if (e->id < 0 || e->state < 0)
            return;
        e->value = v;
        e->timer = 0;
    }
}
KEEP_FUNCTION(FUN_521270)

struct Slot_42deb0
{
    int used;
    char pad4[0x10];
    int state;
    char pad18[0x10];
    int value;
};
extern Slot_42deb0 g_956d88[75];

void FUN_42deb0(int i, int v)
{
    if (i < 75)
    {
        Slot_42deb0 *s = &g_956d88[i];
        if (s->used == 0 && s->state == 3)
        {
            s->used = 1;
            s->state = 0;
            s->value = v;
        }
    }
}
KEEP_FUNCTION(FUN_42deb0)

struct Task_430b00
{
    char pad0[0x14];
    int value;
    char pad18[4];
    Global_988ea8 msg;

    void FUN_430b00();
    void FUN_48f900();
};

void Task_430b00::FUN_430b00()
{
    value = 0;
    FUN_48f900();
    int x = 0;
    msg.FUN_4917a0(&x, 0xa1ef, 0, 0);
}
KEEP_METHOD(void, Task_430b00, FUN_430b00, ())

struct Cycle_446150
{
    int pad0;
    int count;
    int cur;
    char loop;

    void FUN_446150();
};

void Cycle_446150::FUN_446150()
{
    if (cur == count - 1)
    {
        if (loop)
        {
            cur = 0;
            FUN_4249f0(1);
        }
    }
    else
    {
        cur++;
        FUN_4249f0(1);
    }
}
KEEP_METHOD(void, Cycle_446150, FUN_446150, ())

void FUN_44bbb0(int v)
{
    if (v == 0)
        FUN_4249f0(0x90);
    else if (v == 200 || v == 300)
        FUN_4249f0(0x8f);
}
KEEP_FUNCTION(FUN_44bbb0)

struct Game_44bce0
{
    char pad0[0x5c];
    int f5c;
    char pad60[0x124];
    int f184;
};
extern Game_44bce0 *g_799d18_gm;
extern int g_7d2d80;
extern int g_7d3068;

int FUN_44bce0()
{
    Game_44bce0 *g = g_799d18_gm;
    if (g->f184 && g->f5c && g_7d2d80 == 20 && g_7d3068 >= 0)
        return 1;
    return 0;
}
KEEP_FUNCTION(FUN_44bce0)

struct Net_659930
{
    char FUN_56ee70();
};
extern Net_659930 g_659930_n;
extern int g_63d9c8[];

struct Car_454060
{
    char pad0[0x60];
    int index;
    char pad64[0x2c];
    int value;

    void FUN_454060();
};

void Car_454060::FUN_454060()
{
    if (g_659930_n.FUN_56ee70() & 1)
        value = g_63d9c8[index];
    else
        value = g_63d9c8[0];
}
KEEP_METHOD(void, Car_454060, FUN_454060, ())

struct Text_468d80
{
    char pad0[0x5f4];
    char buf[0x102];
    short len;
    short pad6f8;
    short max;

    void FUN_468d80(char c);
};

void Text_468d80::FUN_468d80(char c)
{
    if (len < 0x100 && len < max - 1)
    {
        buf[len] = c;
        len++;
    }
}
KEEP_METHOD(void, Text_468d80, FUN_468d80, (char))

int FUN_46c530();

struct Timer_487d90
{
    char pad0[0x70];
    int value;
    int pad74;
    int elapsed;
    int running;
};
struct Slot_79f010
{
    Timer_487d90 *timer;
    char pad4[0x38];
};
extern Slot_79f010 g_79f010[];

void FUN_487d90(int i, int v)
{
    if (FUN_46c530() && i == 1)
        return;
    Timer_487d90 *t = g_79f010[i].timer;
    t->value = v;
    t->elapsed = 0;
    t->running = 1;
}
KEEP_FUNCTION(FUN_487d90)

struct Stream_491860
{
    void FUN_491860(void *p, int n);
};

struct Header_491800
{
    int a;
    short b;
    short pad6;
    int c;

    void FUN_491800(Stream_491860 *s);
};

void Header_491800::FUN_491800(Stream_491860 *s)
{
    s->FUN_491860(&a, 4);
    s->FUN_491860(&b, 2);
    s->FUN_491860(&c, 4);
}
KEEP_METHOD(void, Header_491800, FUN_491800, (Stream_491860 *))

int FUN_428460(int, int, int, int, int);
int FUN_4493c0();
extern int g_844990;
extern int g_844958;

void FUN_4bf3b0()
{
    g_844990 = FUN_428460(0x2e004f, 8, 1, 0, 0xe);
    FUN_4493c0();
    FUN_424940(0);
    g_844958 = 1;
}
KEEP_FUNCTION(FUN_4bf3b0)

struct Menu_4e4730
{
    char pad0[0x3194];
    Iface s3194;
    char pad3198[0x12ac];
    char done;
    char pad4445[0xf];
    List_4eda60 s4454;

    void FUN_4e4730();
};

void Menu_4e4730::FUN_4e4730()
{
    s3194.v4();
    FUN_4035f0_e()->FUN_441130();
    done = 1;
    s4454.FUN_4eda60();
}
KEEP_METHOD(void, Menu_4e4730, FUN_4e4730, ())

struct Flag_84b3c8
{
    int on;
    char pad[0xc];
};
extern Flag_84b3c8 g_84b3c8[4];
extern Flag_84b3c8 g_84b408[62];

void FUN_4e85e0()
{
    g_84b3c8[0].on = 1;
    g_84b3c8[1].on = 1;
    g_84b3c8[2].on = 1;
    g_84b3c8[3].on = 1;
    for (unsigned int i = 0; i < 62; i++)
        g_84b408[i].on = 1;
}
KEEP_FUNCTION(FUN_4e85e0)

struct Count_4fd6e0
{
    char pad0[0x184];
    float step;
    char pad188[0x748c];
    float left;

    int FUN_4fd6e0();
};

int Count_4fd6e0::FUN_4fd6e0()
{
    left -= step;
    if (left <= 0.0f)
    {
        left = 0.0f;
        return 1;
    }
    return 0;
}
KEEP_METHOD(int, Count_4fd6e0, FUN_4fd6e0, ())

struct Name_4dfe80
{
    char pad0[0x1b58];
    char name[0x20];

    int FUN_4dfe80();
};

int Name_4dfe80::FUN_4dfe80()
{
    if (strlen(name) < 4)
        return 1;
    return strrchr(name, ' ') ? 2 : 0;
}
KEEP_METHOD(int, Name_4dfe80, FUN_4dfe80, ())

struct Item_4bff80
{
    char pad0[8];
    unsigned char a8 : 1;
    unsigned char b8 : 1;
    unsigned char c8 : 6;
    char pad9;
    unsigned char aa : 1;
    unsigned char ba : 1;
    unsigned char ca : 6;
    char padb[5];
    short w10;
    short w12;
    char pad14[0x11];
    char b25;
    char b26;
    char pad27[0x15];
    char b3c;
    char b3d;
    char b3e;
};
extern int g_844950;
extern int g_84a310;

// NONMATCHING: 3052 shares the 0xfc mask in a register
void FUN_4bff80(Item_4bff80 *e)
{
    e->a8 = 0;
    e->b8 = 0;
    e->aa = 0;
    e->ba = 0;
    g_844950 = 0;
    e->w10 = 600;
    e->w12 = 60;
    e->b3c = 0;
    e->b3d = 0;
    e->b3e = 0;
    e->b25 = 0;
    e->b26 = 0;
    g_84a310 = 0;
}
KEEP_FUNCTION(FUN_4bff80)

struct Item_4bfb90
{
    char pad0[8];
    unsigned char a8 : 1;
    unsigned char b8 : 1;
    unsigned char c8 : 6;
    char pad9;
    unsigned char aa : 1;
    unsigned char ba : 1;
    unsigned char ca : 6;
    char padb[0x31];
    short w3c;
    short w3e;
    int f40;
};
void FUN_40ec60(int);
extern int g_84a210;
void FUN_4b88d0();

// NONMATCHING: 3052 shares the 0xfc mask and zero in registers
void FUN_4bfb90(Item_4bfb90 *e)
{
    e->a8 = 0;
    e->b8 = 0;
    e->aa = 0;
    e->ba = 0;
    FUN_40ec60(0);
    e->w3c = 0;
    e->w3e = 0;
    e->f40 = -1;
    if (!g_84a210)
        FUN_4b88d0();
}
KEEP_FUNCTION(FUN_4bfb90)

void FUN_523200(int);

struct Elem_523df0
{
    int v;
    void FUN_523df0();
};

struct Array_45aaa0
{
    Elem_523df0 *data;
    int capacity;
    unsigned int count;

    void FUN_45aaa0();
};

// NONMATCHING: this in esi instead of edi
void Array_45aaa0::FUN_45aaa0()
{
    Elem_523df0 *p = data;
    for (unsigned int n = count; n; n--)
    {
        p->FUN_523df0();
        p++;
    }
    FUN_523200((int)data);
    data = 0;
    count = 0;
    capacity = 0;
}
KEEP_METHOD(void, Array_45aaa0, FUN_45aaa0, ())

struct Elem_524cf0
{
    int v;
    void FUN_524cf0();
};

struct Array_4943d0
{
    Elem_524cf0 *data;
    int capacity;
    unsigned int count;

    void FUN_4943d0();
};

// NONMATCHING: this in esi instead of edi
void Array_4943d0::FUN_4943d0()
{
    Elem_524cf0 *p = data;
    for (unsigned int n = count; n; n--)
    {
        p->FUN_524cf0();
        p++;
    }
    FUN_523200((int)data);
    data = 0;
    count = 0;
    capacity = 0;
}
KEEP_METHOD(void, Array_4943d0, FUN_4943d0, ())

void FUN_449a60(void *, const void *, unsigned int);
extern int g_78024c;
extern char g_5a2a20[][0x1c2];
extern char g_7d2e98[0x1c2];

void FUN_44c020()
{
    int i;
    switch (g_78024c)
    {
    case 0:
        i = 0;
        break;
    case 1:
        i = 1;
        break;
    case 3:
        i = 6;
        break;
    case 2:
        i = 5;
        break;
    default:
        i = 0;
        break;
    }
    FUN_449a60(g_7d2e98, g_5a2a20[i], 0x1c2);
}
KEEP_FUNCTION(FUN_44c020)

struct Player_4552f0
{
    char pad0[0x10];
    short w10;
};
struct Obj_7f1888_s
{
    char pad0[0x15];
    char slot;
};
int FUN_42e030(int i);
extern int g_7df34c;
extern signed char g_7df10a;
extern Obj_7f1888_s *g_7f1888_s;
extern Player_4552f0 *g_7f1930;

int FUN_4552f0()
{
    int found = 0;
    if (!g_7df34c)
        return 0;
    for (int i = 0; i < g_7df10a; i++)
    {
        Player_4552f0 *p = (Player_4552f0 *)FUN_42e030(i);
        if (p->w10 > 0)
        {
            g_7f1888_s->slot = (char)i;
            g_7f1930 = p;
            found = 1;
            break;
        }
    }
    return found;
}
KEEP_FUNCTION(FUN_4552f0)

void FUN_4285a0(int);

struct Sound_7f2038
{
    int used;
    char pad4[0x20];
    int handle;
    char pad28[0x10];
};
extern Sound_7f2038 g_7f2038[16];

struct Sound_7f1a08
{
    int used;
    char pad4[0x10];
    int handle;
    int pad18;
};
extern Sound_7f1a08 g_7f1a08[20];

void FUN_45e290()
{
    int i;
    for (i = 0; i < 16; i++)
    {
        if (g_7f2038[i].used)
        {
            FUN_4285a0(g_7f2038[i].handle);
            g_7f2038[i].handle = -1;
            g_7f2038[i].used = 0;
        }
    }
    for (i = 0; i < 20; i++)
    {
        if (g_7f1a08[i].used)
        {
            FUN_4285a0(g_7f1a08[i].handle);
            g_7f1a08[i].handle = -1;
        }
    }
}
KEEP_FUNCTION(FUN_45e290)

extern int g_81373c;
extern int g_78026c;
extern int g_780258;
extern int g_81043c;
extern int g_810440;
extern char g_813748;
char FUN_43f9c0();
void FUN_47ff60();
short FUN_49b2d0();
void FUN_47fd40();

void FUN_480f80()
{
    if (g_81373c && g_78026c == 16 && !FUN_43f9c0() && !g_780258)
    {
        FUN_47ff60();
        if (FUN_49b2d0() <= 60)
        {
            FUN_47fd40();
            g_81043c++;
            g_810440++;
            g_813748 = 0;
        }
    }
}
KEEP_FUNCTION(FUN_480f80)

extern int g_82e7c0;
extern short g_82e7c4;
extern int g_82e7c8;
extern short g_82e7cc;
extern int g_82e7d0;
extern char g_82e7d4;
extern int g_82e7d8;
extern short g_82e7dc;
extern float g_82e7e0;
extern int g_82e7e4;
extern int g_82e7ec;

void FUN_4866d0()
{
    g_82e7d8 = 0;
    g_82e7e0 = 3.4028235e38f;
    g_82e7c4 = 0x7fff;
    g_82e7d4 = (char)0xff;
    g_82e7c8 = 0;
    g_82e7ec = 0;
    g_82e7e4 = 2;
    g_82e7dc = 0;
    g_82e7d0 = 1;
    g_82e7c0 = 1;
    g_82e7cc = 0;
}
KEEP_FUNCTION(FUN_4866d0)

struct Key_48bba0
{
    int value;
    char pad4[0x10];
};

struct Track_48bba0
{
    char pad0[8];
    int length;
    int count;
    Key_48bba0 *keys;
    int current;
};

void FUN_48bba0(Track_48bba0 *t, float pos)
{
    if (!t)
        return;
    int n = t->count;
    if (n < 1)
    {
        t->current = -1;
        return;
    }
    if (n == 1)
    {
        t->current = t->keys[0].value;
        return;
    }
    int k = (int)((float)t->length * pos + 0.001f);
    if (k < n)
        t->current = t->keys[k].value;
    else
        t->current = t->keys[n - 1].value;
}
KEEP_FUNCTION(FUN_48bba0)

void FUN_401000(int, int, int);
extern short g_84b0f4;
extern short g_84b0ec;
extern short g_84b0ee;
extern short g_84b0f0;
extern signed char g_68f36c;
extern signed char g_68f36d;
extern int g_68f370[];

void FUN_4c9a30()
{
    int i;
    switch (g_84b0f4)
    {
    case 1:
        i = g_84b0ee + g_68f36c;
        break;
    case 2:
        i = g_84b0f0 + g_68f36d + g_68f36c;
        break;
    default:
        i = g_84b0ec;
        break;
    }
    FUN_401000(0, g_68f370[i] + 0x21, 1);
}
KEEP_FUNCTION(FUN_4c9a30)

struct Game_4ebaf0
{
    int FUN_443040();
    int FUN_442ec0();
};
Game_4ebaf0 *FUN_4035f0_f();
extern char g_7d68d1;

struct Menu_4ebaf0
{
    int pad0;
    int mode;

    void FUN_4ebaf0();
};

void Menu_4ebaf0::FUN_4ebaf0()
{
    g_7d68d1 = 0;
    int m = FUN_4035f0_f()->FUN_443040();
    int sub = 0;
    if (m)
        sub = FUN_4035f0_f()->FUN_442ec0();
    if (m == 12 || m == 13 || m == 11 || (m == 21 && (sub == 12 || sub == 13)))
        mode = 8;
    else
        mode = m;
}
KEEP_METHOD(void, Menu_4ebaf0, FUN_4ebaf0, ())

struct State_4ed950
{
    int f0;
    int f4;
    int f8;
    int fc;
    char b10;
    char b11;
    char b12;
    char b13;
    char b14;
    char b15;
    char pad16[2];
    float f18;
    float f1c;
    float f20;
    float f24;
    int f28;
    int f2c;
    char b30;
    char pad31[3];
    int f34;
    int f38;

    __declspec(dllexport) State_4ed950();
};

State_4ed950::State_4ed950()
{
    f4 = 0;
    f0 = -1;
    b10 = 1;
    fc = 0;
    b14 = 0;
    b15 = 0;
    b11 = 0;
    b12 = 0;
    b13 = 0;
    f18 = 0.0f;
    f1c = 16.0f;
    f20 = 0.0f;
    f24 = 0.0f;
    f28 = 12;
    f2c = 0;
    b30 = 0;
    f34 = 0;
    f38 = 0;
    f8 = 0;
}

struct Scroll_51bdb0
{
    char pad0[0xac];
    int max;
    int prev;
    int cur;

    int FUN_51bdb0(int v);
};

int Scroll_51bdb0::FUN_51bdb0(int v)
{
    if (v > max || v < 0)
        return cur;
    prev = cur;
    cur = v;
    int d = v - prev;
    if (d > 1)
        prev = v - 1;
    else if (d < -1)
        prev = v + 1;
    return v;
}
KEEP_METHOD(int, Scroll_51bdb0, FUN_51bdb0, (int))

void FUN_42d5c0(int, int, int, float, int);
int FUN_43f910();
void FUN_4bc990(int, int, int, const char *);

void FUN_497900()
{
    char text[4];
    FUN_42d5c0(0x30000, 0, 0, 5.0f, -1);
    sprintf(text, "%d", FUN_43f910() / 60);
    FUN_4bc990(3, 0x11c, 0x10e, text);
}
KEEP_FUNCTION(FUN_497900)

struct Fade_799ca0
{
    int state;
    float f4;
    float f8;
    float fc;
    int f10;
    int f14;
    int pad18;
    int f1c;
    char pad20[0x34];
    int target;
    float f58;
    char pad5c[0x18];
    int f74;
    float f78;
    float f7c;
};
extern Fade_799ca0 *g_799ca0_f;

void FUN_4b5f60(int target)
{
    if (target && g_799ca0_f && g_799ca0_f->state == 0)
    {
        Fade_799ca0 *f = g_799ca0_f;
        f->f8 = 0.0f;
        f->f4 = 0.0f;
        f->fc = 0.0f;
        f->f58 = 0.0f;
        f->state = 3;
        f->target = target;
        f->f1c = 1;
        f->f14 = 0;
        f->f10 = 0;
        f->f74 = 0;
        f->f78 = 1.0f;
        f->f7c = 1.0f;
    }
}
KEEP_FUNCTION(FUN_4b5f60)

struct Reloc_4f1f30
{
    int offset;
    int *ptrs;
    int count;
    int pad;
};
extern int g_84de70;

void FUN_4f1f30(Reloc_4f1f30 *table)
{
    g_84de70 = 0;
    for (Reloc_4f1f30 *r = table; r->offset; r++)
    {
        g_84de70++;
        r->offset += (int)table;
        if (r->ptrs)
        {
            int *p = (int *)((char *)r->ptrs + (int)table);
            r->ptrs = p;
            for (int i = 0; i < r->count; i++, p++)
                *p += (int)table;
        }
    }
}
KEEP_FUNCTION(FUN_4f1f30)

struct Slot_9565b0
{
    int a;
    int b;
    int handle;
};
extern Slot_9565b0 g_9565b0[43];
extern int g_956938[43];
void FUN_440cd0(int *);

void FUN_429a10()
{
    for (int i = 0; i < 43; i++)
    {
        Slot_9565b0 *s = &g_9565b0[i];
        if (i == 19 || i == 12 || i == 40)
            continue;
        if (s->handle)
        {
            FUN_440cd0(&s->handle);
            g_956938[i] = 0;
        }
        s->a = 0;
        s->b = 2;
    }
}
KEEP_FUNCTION(FUN_429a10)

extern int g_64e190;
extern int g_64e194;
extern int g_80fb04;
extern int g_80fb2c;
extern int g_8037b8;
extern char *g_80fb1c_m;
extern char *g_80fb30_m;
extern char g_80fb18;

void FUN_4774b0()
{
    g_64e190 = -1;
    g_64e194 = -1;
    g_80fb2c = 0;
    g_8037b8 = 0;
    g_80fb1c_m = (char *)malloc((g_80fb04 + 1) * 20);
    g_80fb30_m = (char *)malloc((g_80fb04 + 1) * 8);
    g_80fb18 = 0;
}
KEEP_FUNCTION(FUN_4774b0)

void FUN_416420();

struct Scene_4d7da0
{
    char pad0[0x9ac];
    int count;
    int state;

    int FUN_4d7da0();
};

int Scene_4d7da0::FUN_4d7da0()
{
    switch (g_84b208)
    {
    case 0:
        if (g_7c27d4 & 2)
            FUN_416420();
        g_84b208++;
        break;
    case 1:
        g_84b208 = 2;
        break;
    case 2:
        if (g_7c27d4 & 2)
            FUN_416420();
        count++;
        state = 2;
        break;
    }
    return 0;
}
KEEP_METHOD(int, Scene_4d7da0, FUN_4d7da0, ())

struct Widget_468780
{
    virtual void v0();
    virtual void v1();

    void FUN_468780(int, int);
    void FUN_468710(int);
    void FUN_4687c0(int, float);
    void FUN_468d70(int);
};

struct Source_48eec0
{
    int FUN_48eec0();
};

struct Menu_4ddb30
{
    char pad0[0x5ec];
    Source_48eec0 s5ec;
    char pad5ed[0x48b];
    Widget_468780 wa78;
    char pada7c[0x708];
    char active;

    void FUN_4ddb30();
};

void Menu_4ddb30::FUN_4ddb30()
{
    active = 0;
    wa78.v1();
    active = 1;
    wa78.FUN_468780(1, 0x10);
    wa78.FUN_468710(s5ec.FUN_48eec0());
    wa78.FUN_4687c0(0, 60.0f);
    wa78.FUN_468d70(1);
}
KEEP_METHOD(void, Menu_4ddb30, FUN_4ddb30, ())

struct Item_4e3a00
{
    char pad0[0x924];
    int a;
    int b;
    char pad92c[0xb8];

    void FUN_4e3a00(int);
};

struct Pair_5cdce0
{
    int a;
    int b;
};
extern Pair_5cdce0 g_5cdce0[];
extern int g_659940;

struct Menu_4e3d80
{
    char pad0[0x34];
    int base;
    int count;
    int first;
    char pad40[0x13a0];
    Item_4e3a00 items[3];

    void FUN_4e3d80();
};

void Menu_4e3d80::FUN_4e3d80()
{
    g_659940 = base + first;
    for (int i = 0; i < count; i++)
    {
        if (i >= 3)
            break;
        items[i].FUN_4e3a00(first + i);
        items[i].a = g_5cdce0[i].a;
        items[i].b = g_5cdce0[i].b;
    }
}
KEEP_METHOD(void, Menu_4e3d80, FUN_4e3d80, ())

struct Session_453ca0
{
    char FUN_453ca0();
};
extern Session_453ca0 *g_7d68b0_s;
extern Session_453ca0 *g_7d68ac_s;
extern int g_836130;
char FUN_454230();

struct Game_441260
{
    char pad0[0x488];
    Player_564c90 *mode;

    char FUN_441260();
};

// NONMATCHING: 3052 inverts the early returns
char Game_441260::FUN_441260()
{
    if (mode && mode->FUN_564c90() == 14)
        return 0;
    if (g_7d68b0_s && g_7d68b0_s != g_7d68ac_s && g_7d68b0_s->FUN_453ca0())
        return 1;
    if (g_7d68ac_s && g_7d68ac_s->FUN_453ca0())
        return 1;
    if (g_836130 == 1)
        return 1;
    if (!FUN_454230())
        return 0;
    return 1;
}
KEEP_METHOD(char, Game_441260, FUN_441260, ())

struct Mode_4459f0
{
    virtual void v0();
    virtual char v1();
};

struct Game_4459f0
{
    char pad0[0x488];
    Mode_4459f0 *mode;
    char started;

    void FUN_4430b0();
    Mode_4459f0 *FUN_443eb0(int id);
    void FUN_441200(Mode_4459f0 *m);
    void FUN_444fe0(int id);
    void FUN_4459f0(char queue);
};

void Game_4459f0::FUN_4459f0(char queue)
{
    if (queue)
    {
        FUN_444fe0(0x2e);
        return;
    }
    FUN_4430b0();
    mode = FUN_443eb0(0x2e);
    if (!mode->v1())
    {
        FUN_441200(mode);
        mode = 0;
    }
    else
        started = 1;
}
KEEP_METHOD(void, Game_4459f0, FUN_4459f0, (char))

int FUN_4e82a0(int, void *);
extern const float g_632e6c[];

struct Car_447400
{
    float FUN_447400();
};

float Car_447400::FUN_447400()
{
    float sum = 0.0f;
    if (g_78026c == 32)
    {
        for (int i = 0; i < 7; i++)
            sum += g_632e6c[FUN_4e82a0(i, this)];
        return sum * 0.142857149f;
    }
    return 0.0f;
}
KEEP_METHOD(float, Car_447400, FUN_447400, ())

extern float g_7d34b0;
extern float g_7d34b4;
extern float g_7d34b8;
extern float g_7d34bc;
extern int g_7d34a8;
extern int g_7d34ac;
extern int g_7d34c0;
extern int g_7d34c4;
extern int g_7d34c8;

void FUN_44f7d0()
{
    g_7d34b0 = 16.1112957f;
    g_7d34b4 = 12.6112957f;
    g_7d34b8 = 29.2225914f;
    g_7d34c4 = 0;
    g_7d34c0 = 0;
    g_7d34a8 = 0;
    g_7d34bc = 66.4451828f;
    g_7d34c8 = 0;
    g_7d34ac = 0;
}
KEEP_FUNCTION(FUN_44f7d0)

struct Entry_989330
{
    char pad0[0x10];
    int a;
    int b;
    char pad18[0x18];
};
extern Entry_989330 g_989330[];
extern int g_98a5f0;

// NONMATCHING: EXE loads the keys into ebx before comparing
void __stdcall FUN_491f80(int a, int b, int, int, Entry_989330 **out)
{
    for (int i = 0; i < g_98a5f0; i++)
    {
        if (g_989330[i].a == a && g_989330[i].b == b)
        {
            *out = &g_989330[i];
            return;
        }
    }
    *out = 0;
}
KEEP_FUNCTION(FUN_491f80)

struct Options_535ef0
{
    char pad0[0x208];
    int flags;
};
struct Game_4ce420
{
    Options_535ef0 *FUN_535ef0();
};
Game_4ce420 *FUN_4035f0_g();
extern char g_5ca314[];
extern char g_5ca2d8[];

struct Part_4ce420
{
    void FUN_51b7b0(void *, int, int);
    int FUN_51bdb0(int);
};

struct Menu_4ce420
{
    char pad0[0x38];
    Part_4ce420 s38;

    void FUN_4ce420();
};

void Menu_4ce420::FUN_4ce420()
{
    s38.FUN_51b7b0((FUN_4035f0_g()->FUN_535ef0()->flags & 3) ? g_5ca314 : g_5ca2d8, 0, 4);
    if (FUN_4035f0_g()->FUN_535ef0()->flags & 0x800)
        s38.FUN_51bdb0(0);
    else
        s38.FUN_51bdb0(1);
}
KEEP_METHOD(void, Menu_4ce420, FUN_4ce420, ())

struct Mode_441200
{
    virtual ~Mode_441200();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};

struct List_4464f0
{
    void FUN_4464f0();
};

struct Game_441200
{
    char pad0[0x220];
    signed char depth;
    char stackA[0x20];
    char stackB[0x20];
    char pad261[0x2bb];
    List_4464f0 s51c;

    void FUN_441200(Mode_441200 *m);
};

void Game_441200::FUN_441200(Mode_441200 *m)
{
    if (!m)
        return;
    m->v4();
    delete m;
    if (depth > 0)
    {
        stackA[depth] = 0;
        stackB[depth] = 0;
        depth--;
        s51c.FUN_4464f0();
    }
}
KEEP_METHOD(void, Game_441200, FUN_441200, (Mode_441200 *))

struct Inner_44bd50
{
    char pad0[0x3c];
    int flags;
};
struct Obj_44bd50
{
    char pad0[0x14];
    Inner_44bd50 *inner;
};
extern Obj_44bd50 *g_7d3188_b;
void FUN_4af560();
void FUN_4af570();
void FUN_4afb40();
void FUN_4afb50();
void FUN_4afb70();
void FUN_4afb80();
void FUN_4af580();
void FUN_4af590();

void FUN_44bd50()
{
    int flags = g_7d3188_b->inner->flags;
    FUN_4afd90(flags & 2);
    if (flags & 1)
        FUN_4af560();
    else
        FUN_4af570();
    if (flags & 8)
        FUN_4afb40();
    else
        FUN_4afb50();
    if (flags & 0x10)
        FUN_4afb70();
    else
        FUN_4afb80();
    if (flags & 4)
        FUN_4af580();
    else
        FUN_4af590();
}
KEEP_FUNCTION(FUN_44bd50)

struct Node_4ed2a0
{
    char pad0[0xc];
    int enabled;
    char pad10[0x164];
    Node_4ed2a0 *next;
};

struct List_4ed2a0
{
    int cur;
    int count;
    Node_4ed2a0 *head;

    Node_4ed2a0 *at(int i)
    {
        int k = 0;
        for (Node_4ed2a0 *p = head; p; p = p->next, k++)
        {
            if (k == i)
                return p;
        }
        return 0;
    }
    void FUN_4ed2a0();
};

void List_4ed2a0::FUN_4ed2a0()
{
    do
    {
        if (++cur >= count)
            cur = 0;
    } while (!at(cur)->enabled);
    if (count > 1)
        FUN_4249f0(1);
}
KEEP_METHOD(void, List_4ed2a0, FUN_4ed2a0, ())

struct Sprite_4fe920
{
    char pad0[0x98];
    float *pos;
    int has_pos;

    void attach(float *p)
    {
        pos = p;
        has_pos = p != 0;
    }
    void FUN_465860(int, int, int, int, float, float, float, float, float, float, int);
    void FUN_465970();
};

struct Hud_4fe920
{
    char pad0[0x6048];
    Sprite_4fe920 sprite;
    char pad60e8[0x159c];
    float pos[2];

    void FUN_4fe920();
};

// NONMATCHING: 3052 folds pos != 0 to 1
void Hud_4fe920::FUN_4fe920()
{
    float *p = pos;
    Sprite_4fe920 *s = &sprite;
    s->FUN_465860(0x460059, -1, -1, 5, 0.0f, p[0], p[1], 1.0f, 1.0f, 1.0f, 0);
    s->attach(p);
    s->FUN_465970();
}
KEEP_METHOD(void, Hud_4fe920, FUN_4fe920, ())

struct Menu_4c99d0
{
    char pad0[0x35];
    char busy;

    void FUN_4c99d0();
};

void Menu_4c99d0::FUN_4c99d0()
{
    int i;
    busy = 0;
    switch (g_84b0f4)
    {
    case 1:
        i = g_84b0ee + g_68f36c;
        break;
    case 2:
        i = g_84b0f0 + g_68f36d + g_68f36c;
        break;
    default:
        i = g_84b0ec;
        break;
    }
    FUN_401000(0, g_68f370[i] + 0x21, 1);
}
KEEP_METHOD(void, Menu_4c99d0, FUN_4c99d0, ())

int FUN_43f960();
extern int g_7d39a0[14];

int FUN_450320()
{
    int r = 0;
    if (FUN_43f960())
    {
        for (int i = 0; i < 14; i += 2)
            r |= (g_7d39a0[i] << i) | (g_7d39a0[i + 1] << (i + 1));
        return r;
    }
    return (((g_7d39a0[3] << 1 | g_7d39a0[2]) << 1 | g_7d39a0[1]) << 1) | g_7d39a0[0];
}
KEEP_FUNCTION(FUN_450320)

struct Config_452b80
{
    short id;
    char b[46];
};
extern Config_452b80 *g_63960c_c;

// NONMATCHING: 3052 keeps 0x2020202 in a register
void FUN_452b80()
{
    Config_452b80 *c = g_63960c_c;
    memset(c, 0, sizeof(*c));
    c->id = 11;
    memset(&c->b[0], 2, 4);
    c->b[4] = 1;
    c->b[6] = 1;
    c->b[8] = 1;
    c->b[10] = 1;
    c->b[12] = 1;
    c->b[13] = 1;
    c->b[14] = 1;
    c->b[17] = 2;
    c->b[18] = 2;
    c->b[7] = 0;
    c->b[9] = (char)0x80;
    c->b[11] = 0;
    c->b[16] = 0;
    c->b[15] = 0;
    c->b[5] = 1;
    memset(&c->b[19], 2, 4);
}
KEEP_FUNCTION(FUN_452b80)

struct Racer_455480
{
    char pad0[0x10];
    short w10;
    char pad12[4];
    unsigned char slot;
    char pad17[0x37];
    char b4e;
    char b4e_1;
};
extern char g_7df108;
extern short g_7df198;
extern unsigned char g_7df10f;
extern unsigned char g_7df110[];

int FUN_455480()
{
    int found = 0;
    if (g_7df108)
        return 0;
    if (g_7df198 <= 0)
        return 0;
    for (int i = 0; i < g_7df10a; i++)
    {
        Racer_455480 *r = (Racer_455480 *)FUN_42e030(i);
        if (r != (Racer_455480 *)g_7f1930 && r->w10 > 0 && r->slot == i)
            found = 1;
    }
    return found;
}
KEEP_FUNCTION(FUN_455480)

int FUN_455680()
{
    int found = 0;
    if (g_7df108)
        return 0;
    if (g_7df198 < 60)
        return 0;
    for (int i = 0; i < g_7df10f; i++)
    {
        if (((Racer_455480 *)FUN_42e030(g_7df110[i]))->b4e)
            found = 1;
    }
    return found;
}
KEEP_FUNCTION(FUN_455680)

struct Writer_4918a0
{
    virtual void write(const void *p, int n);

    void FUN_4918a0(char tag, unsigned int v);
};

// NONMATCHING: 3052 folds (n-1)<<6 into sub
void Writer_4918a0::FUN_4918a0(char tag, unsigned int v)
{
    int n;
    if (v < 0x100)
        n = 1;
    else if (v < 0x10000)
        n = 2;
    else
        n = v < 0x1000000 ? 3 : 4;
    tag |= (n - 1) << 6;
    write(&tag, 1);
    write(&v, n);
}
KEEP_METHOD(void, Writer_4918a0, FUN_4918a0, (char, unsigned int))

struct Event_4f0d10
{
    int f0;
    float time;
    char pad8[0x14];
    int kind;
    char pad20[8];
};
struct Range_5da050
{
    int first;
    int pad;
};
extern Event_4f0d10 **g_84d6cc[];
extern Range_5da050 g_5da050[];
extern int g_5da068[];
void FUN_440110(int, int);

// NONMATCHING: 3052 compares the time the other way round
void FUN_4f0d10(int i)
{
    Event_4f0d10 **pp = g_84d6cc[i];
    if (!pp)
        return;
    Event_4f0d10 *e = *pp;
    if (!e)
        return;
    int k = g_5da050[i].first;
    while (-10000.0f <= e->time)
    {
        FUN_440110(k, g_5da068[e->kind]);
        e++;
        k++;
    }
}
KEEP_FUNCTION(FUN_4f0d10)

struct Scene_4d7b20
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);
    char pad4[0x9a8];
    int count;
    int state;
    int sub;

    int FUN_4d7b20();
};

int Scene_4d7b20::FUN_4d7b20()
{
    switch (g_84b208)
    {
    case 0:
        switch (v5(1))
        {
        case 0:
            g_84b208++;
            break;
        case 1:
            count++;
            sub = 0;
            state = 1;
            break;
        }
        break;
    case 1:
        count++;
        state = 2;
        break;
    }
    return 0;
}
KEEP_METHOD(int, Scene_4d7b20, FUN_4d7b20, ())

struct Unknown_414df0
{
    virtual long __stdcall QueryInterface(void *, void **) = 0;
    virtual unsigned long __stdcall AddRef() = 0;
    virtual unsigned long __stdcall Release() = 0;
};
extern Unknown_414df0 *g_8a8c70;
extern Unknown_414df0 *g_8a8c64;
extern Unknown_414df0 *g_8a8c0c;
extern Unknown_414df0 *g_8a8c60;
void FUN_414c80();

void FUN_414df0()
{
    FUN_414c80();
    if (g_8a8c70)
    {
        g_8a8c70->Release();
        g_8a8c70 = 0;
    }
    if (g_8a8c64)
    {
        g_8a8c64->Release();
        g_8a8c64 = 0;
    }
    if (g_8a8c0c)
    {
        g_8a8c0c->Release();
        g_8a8c0c = 0;
    }
    if (g_8a8c60)
    {
        g_8a8c60->Release();
        g_8a8c60 = 0;
    }
}
KEEP_FUNCTION(FUN_414df0)

int FUN_448960(int);
struct Unlocks_83039c
{
    char FUN_48bf80(int);
};
extern Unlocks_83039c g_83039c;
extern int g_68ea10[];

struct Shop_48c3f0
{
    int busy;
    int index;
    unsigned char kind;
    char pad9[0x87];
    unsigned char colour;

    void FUN_48c220(int, unsigned char, unsigned char);
    void FUN_48c3f0();
};

void Shop_48c3f0::FUN_48c3f0()
{
    if (FUN_448960(0xba) && FUN_448960(0xbb) && busy == 0)
    {
        int id = g_68ea10[index];
        if (g_83039c.FUN_48bf80(id))
            FUN_48c220(id, kind, colour);
    }
}
KEEP_METHOD(void, Shop_48c3f0, FUN_48c3f0, ())

extern unsigned char g_79fcc7;
unsigned int FUN_440a50(int i);
extern int g_956124;
extern int g_9560c0;
extern int g_9563e8[32];


char FUN_48b310();
int FUN_44dc50(int);
float FUN_449330(float y, float x);
float FUN_449380(float x);
void FUN_42d280(int, int, int, int, float, int);

struct Obj_424b90
{
    char pad0[0x68];
    int key;
};
char FUN_48b350();

int FUN_424b90(Obj_424b90 *o)
{
    if (FUN_48b310() && FUN_48b350())
        return 1;
    switch (FUN_44dc50(o->key))
    {
    case 12:
    case 25:
    case 28:
    case 29:
        return 1;
    default:
        return 0;
    }
}
KEEP_FUNCTION(FUN_424b90)

struct Res_525f80
{
    void FUN_525f80();
};
struct Owned_437380
{
    virtual ~Owned_437380();
};

struct Scene_437380
{
    char pad0[0x20];
    Res_525f80 *a;
    Res_525f80 *b;
    Res_525f80 *c;
    Owned_437380 *d;
    Owned_437380 *e;
    int pad34;
    int f38;

    void FUN_48f900();
    void FUN_437380();
};

void Scene_437380::FUN_437380()
{
    if (a)
    {
        a->FUN_525f80();
        a = 0;
    }
    if (b)
    {
        b->FUN_525f80();
        b = 0;
    }
    if (c)
    {
        c->FUN_525f80();
        c = 0;
    }
    if (d)
    {
        delete d;
        d = 0;
    }
    if (e)
    {
        delete e;
        e = 0;
    }
    f38 = 0;
    FUN_48f900();
}
KEEP_METHOD(void, Scene_437380, FUN_437380, ())

void FUN_445d40(int i, int n, int x, int y, int w, float s)
{
    if (i > 0)
        FUN_42d280(0x3004a, x - 12, y + 3, 0, s, -1);
    if (i < n - 1)
        FUN_42d280(0x3004a, x + w - 12, y + 3, 1, s, -1);
}
KEEP_FUNCTION(FUN_445d40)

struct Vec3_449800
{
    float x, y, z;
};

void FUN_449800(Vec3_449800 *out, const Vec3_449800 *v)
{
    out->y = FUN_449330(v->x, v->z);
    out->x = -FUN_449330(v->y, FUN_449380(v->x * v->x + v->z * v->z));
    out->z = 0.0f;
}
KEEP_FUNCTION(FUN_449800)

struct Cell_7ee240
{
    int v;
    char pad[0x20];
};
extern Cell_7ee240 g_7ee240[6][64];
extern Cell_7ee240 g_7df350[64];
extern int g_7df334;
extern int g_7df338;
extern int g_7df33c;
extern int g_7df340;
extern int g_7df344;
extern int g_7df348;
extern int g_7f1938;

void FUN_455ef0()
{
    for (int i = 0; i < 64; i++)
    {
        for (int k = 0; k < 6; k++)
            g_7ee240[k][i].v = 0x7fff;
        g_7df350[i].v = 0x7fff;
    }
    g_7df334 = 0;
    g_7df338 = 0;
    g_7df33c = 0;
    g_7df340 = 0;
    g_7df344 = 0;
    g_7df348 = 0;
    g_7f1938 = 0;
}
KEEP_FUNCTION(FUN_455ef0)

extern char g_95af09;
extern Unknown_414df0 *g_8a8c14;
extern Unknown_414df0 *g_8a8c10;
extern Unknown_414df0 *g_8a8c68[2];

void FUN_414c80()
{
    if (g_95af09)
    {
        if (g_8a8c14)
        {
            g_8a8c14->Release();
            g_8a8c14 = 0;
        }
        if (g_8a8c10)
        {
            g_8a8c10->Release();
            g_8a8c10 = 0;
        }
        for (int i = 0; i < 2; i++)
        {
            if (g_8a8c68[i])
            {
                g_8a8c68[i]->Release();
                g_8a8c68[i] = 0;
            }
        }
    }
}
KEEP_FUNCTION(FUN_414c80)

struct Item_454490
{
    int v[0x22];
};

struct List_454490
{
    Item_454490 items[10];
    int count;

    void FUN_454490(int idx, const Item_454490 *src);
};

void List_454490::FUN_454490(int idx, const Item_454490 *src)
{
    for (int i = ++count - 1; i > idx; i--)
        items[i] = items[i - 1];
    items[idx] = *src;
}
KEEP_METHOD(void, List_454490, FUN_454490, (int, const Item_454490 *))

struct Owned_403fb0
{
    virtual ~Owned_403fb0();
    virtual void v1();
    virtual void release();
};
extern int g_95aec4;
extern Owned_403fb0 *g_8606d4[];
extern Unknown_414df0 *g_8606e8_u;

void FUN_403fb0()
{
    for (int i = 0; i < g_95aec4; i++)
    {
        if (g_8606d4[i])
            g_8606d4[i]->release();
        if (g_8606d4[i])
            delete g_8606d4[i];
        g_8606d4[i] = 0;
    }
    if (g_8606e8_u)
    {
        g_8606e8_u->Release();
        g_8606e8_u = 0;
    }
}
KEEP_FUNCTION(FUN_403fb0)

struct Sprite_446830
{
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_465250();
};

struct Bar_446830
{
    char pad0[8];
    int index;
    char padc[0xc];
    Sprite_446830 sprite;
    char pad19[0x9f];
    int id;
    int step;
    int base;
    char padc4;
    char dirty;

    void FUN_446830();
};

// NONMATCHING: 3052 orders the index products differently
void Bar_446830::FUN_446830()
{
    Sprite_446830 *s = &sprite;
    s->FUN_465860(id, index * step + base, (index + 1) * step, 4, 3, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    s->FUN_465970();
    s->FUN_465250();
    dirty = 0;
}
KEEP_METHOD(void, Bar_446830, FUN_446830, ())

extern unsigned int g_6a4e34;

// NONMATCHING: 3052 keeps n in ecx instead of esi
void FUN_44bf80(int *a, unsigned int n, unsigned short seed)
{
    g_6a4e34 = seed;
    srand(seed);
    for (; (int)n > 1; n--)
    {
        g_6a4e34 = (unsigned short)(g_6a4e34 * 0x5e5 + 0x29);
        unsigned int j = g_6a4e34 % n;
        int t = a[n - 1];
        a[n - 1] = a[j];
        a[j] = t;
    }
}
KEEP_FUNCTION(FUN_44bf80)

struct Racer_456870
{
    unsigned short id;
    char pad2[6];
    int state;
};
struct Slot_456870
{
    Racer_456870 *racer;
    int id;
    char pad8[0x4c];
    int time;
    char b58;
    char pad59[0x13];
};
char FUN_4f53b0();

struct List_456870
{
    unsigned int count;
    Slot_456870 slots[4];

    char FUN_456870();
};

char List_456870::FUN_456870()
{
    for (unsigned int i = 0; i < count; i++)
    {
        Slot_456870 *s = &slots[i];
        int d = g_7f1938 - s->time;
        if (!FUN_4f53b0())
            d = 0;
        if (s->racer->id == s->id && (s->racer->state == 3 || s->racer->state == 4) && d < 0xff &&
            s->b58 != 1)
            return 0;
    }
    return 1;
}
KEEP_METHOD(char, List_456870, FUN_456870, ())

struct Entry_457410
{
    int key;
    char pad4[0x1c];
    int value;
    int f24;
    char pad28[0x28];
    int time;
    char pad54[0x18];
};
extern Entry_457410 g_7de420_e[];
extern unsigned int g_7de418;

// NONMATCHING: byte gathering order of the 32-bit value
void FUN_457410(const unsigned char *p, int key)
{
    unsigned int i;
    for (i = 0; i < g_7de418; i++)
    {
        if (key == g_7de420_e[i].key)
            goto found;
    }
    i = (unsigned int)-1;
found:
    int lo = p[0] | (p[1] << 8);
    p++;
    int hi = p[2] << 8;
    p++;
    hi |= *p;
    g_7de420_e[i].f24 = 0;
    g_7de420_e[i].time = g_7f1938;
    g_7de420_e[i].value = (hi << 16) | lo;
}
KEEP_FUNCTION(FUN_457410)

struct Sprite_4447d0
{
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_465250();
};

struct Menu_4447d0
{
    char pad0[0xcf4];
    Sprite_4447d0 sprite;

    int FUN_443ff0(int);
    void FUN_4447d0(int key);
};

void Menu_4447d0::FUN_4447d0(int key)
{
    int id = FUN_443ff0(key);
    if (id == -1)
    {
        sprite.FUN_465250();
        return;
    }
    Sprite_4447d0 *s = &sprite;
    s->FUN_465250();
    s->FUN_465860(id, 0, 0, 0, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    s->FUN_465970();
}
KEEP_METHOD(void, Menu_4447d0, FUN_4447d0, (int))

struct Pair_59db08
{
    unsigned short from;
    unsigned short to;
};
extern const unsigned short g_59dc08[61];
extern const Pair_59db08 g_59db08[64];

void FUN_445da0(unsigned short *s)
{
    for (; *s; s++)
    {
        unsigned short c = *s;
        if (c < 0x20 || c > 0x7b)
        {
            int i;
            for (i = 0; i < 61; i++)
            {
                if (g_59dc08[i] == c)
                    break;
            }
            if (i == 61)
                *s = 0xd1;
            else
            {
                for (i = 0; i < 64; i++)
                {
                    if (g_59db08[i].from == c)
                    {
                        *s = g_59db08[i].to;
                        break;
                    }
                }
            }
        }
    }
}
KEEP_FUNCTION(FUN_445da0)

struct Frame_446440
{
    int a;
    int b;
    int c;
};

struct Anim_446440
{
    Frame_446440 *frames;
    Sprite_446830 sprite;
    char pad5[0x9f];
    int frame;
    int pada8;
    int first;
    int padb0;
    float x;
    float y;
    int layer;

    void FUN_446440();
};

void Anim_446440::FUN_446440()
{
    Sprite_446830 *s = &sprite;
    s->FUN_465250();
    Frame_446440 *f = &frames[frame + first];
    s->FUN_465860(f->a, f->b, f->c, layer, 0, x, y, 1.0f, 1.0f, 1.0f, 0);
    s->FUN_465970();
}
KEEP_METHOD(void, Anim_446440, FUN_446440, ())

unsigned int FUN_54abb0(void *, void *, unsigned int, int, int, int, int *);

struct Stream_413a90
{
    char pad0[0x10];
    char inflate[4];

    long FUN_413a90(void *buf, unsigned int len, unsigned int *got);
};

long Stream_413a90::FUN_413a90(void *buf, unsigned int len, unsigned int *got)
{
    unsigned int total = 0;
    int err = 0;
    while (len > 0)
    {
        unsigned int n = FUN_54abb0(inflate, (char *)buf + total, len, 0, 2, 1, &err);
        if (n <= 0)
        {
            if (n == 0)
                break;
            return 0x80004005;
        }
        total += n;
        len -= n;
    }
    *got = total;
    return 0;
}
KEEP_METHOD(long, Stream_413a90, FUN_413a90, (void *, unsigned int, unsigned int *))

struct Item_42c2f0
{
    int id;
    char pad4[0x10];
    unsigned short w14;
    unsigned short w16;
    unsigned short w18;
    unsigned short w1a;
};
struct Table_42c2f0
{
    char pad0[0x18];
    unsigned int count;
    Item_42c2f0 *items;
};
struct Slot_956d88
{
    int pad0;
    Table_42c2f0 *table;
    char pad8[0x24];
};
extern Slot_956d88 g_956d88_t[75];

struct Info_42c2f0
{
    int id;
    int w14;
    int w16;
    int w18;
    int w1a;
};

void FUN_42c2f0(Info_42c2f0 *out, int handle)
{
    unsigned int slot = (handle >> 16) & 0xffff;
    if (slot >= 75)
        return;
    Table_42c2f0 *t = g_956d88_t[slot].table;
    unsigned int i = handle & 0xffff;
    if (!t || t->count <= i)
        return;
    Item_42c2f0 *e = &t->items[i];
    out->id = (slot << 16) | e->id;
    out->w16 = e->w16;
    out->w14 = e->w14;
    out->w1a = e->w1a;
    out->w18 = e->w18;
}
KEEP_FUNCTION(FUN_42c2f0)

struct State_5995b8
{
    void (*enter)();
    void (*update)();
    void (*leave)();
    int pad;
};
extern State_5995b8 g_5995b8[];
extern int g_780244;
extern int g_780264;
extern int g_780274;
extern int g_78025c;
extern int g_780268;
void FUN_424080();

void FUN_43fa20()
{
    g_780244 = g_780264;
    if (g_780274)
    {
        int prev = g_78026c;
        g_780274 = 0;
        g_780268 = prev;
        g_78026c = g_78025c;
        g_5995b8[g_78026c].enter();
    }
    g_5995b8[g_78026c].update();
    if (g_780274)
    {
        g_5995b8[g_78026c].leave();
        FUN_424080();
    }
}
KEEP_FUNCTION(FUN_43fa20)

struct Car_452b10
{
    char pad0[0x58];
    float f58;
};
extern Car_452b10 *g_799d18_f;
extern int g_638e98;
extern int g_7d3a74;
extern char g_7d3a88;
extern int g_638ea0;
extern int g_7d3a84;
void FUN_44c0d0();
void FUN_448fd0(int, void (*)());

void FUN_452b10()
{
    g_799d18_f->f58 = 1.0f;
    FUN_44c0d0();
    FUN_4af580();
    g_7d3a74 = 0;
    if (g_638e98 >= 0x26)
        g_638e98 = 0x25;
    g_7d3a88 = 0;
    g_638ea0 = -1;
    if (g_7d3a84 == 0)
    {
        FUN_40ec60(0);
        FUN_448fd0(0x100, FUN_49a650);
    }
}
KEEP_FUNCTION(FUN_452b10)

struct Session_454180
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4(int, int);
};
struct Net_830c08
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
};
extern Session_454180 *g_7d68ac_x;
extern Net_830c08 *g_830c08;
extern int g_659930_i;
extern int g_659934;
extern Task_430b00 g_988e8c;

void FUN_454180(int mode, int arg)
{
    switch (mode)
    {
    case 0:
        if (g_659930_i)
        {
            g_7d68ac_x->v4(g_659934, arg);
            g_830c08->v3();
            g_988e8c.FUN_430b00();
        }
        break;
    case 1:
        if (g_659930_i > 0 || g_659934 == -1)
            g_7d68ac_x->v4(g_659934, arg);
        break;
    }
}
KEEP_FUNCTION(FUN_454180)

struct Flag_48f8e0
{
    int on;

    void FUN_48f8e0();
};

struct Entry_4390b0
{
    int pad0;
    Flag_48f8e0 flag;
    char pad8[0xc];
    char name[0x11];
    char title[0x11];
    char extra[0x16];
    int f4c;
    int value;
    char b54;

    void FUN_4390b0(int v, const char *a, const char *b, const char *c);
};

void Entry_4390b0::FUN_4390b0(int v, const char *a, const char *b, const char *c)
{
    value = v;
    strcpy(name, a);
    strcpy(title, b);
    if (c)
        strcpy(extra, c);
    f4c = 0;
    b54 = 0;
    Flag_48f8e0 *f = &flag;
    f->FUN_48f8e0();
    f->on = 1;
}
KEEP_METHOD(void, Entry_4390b0, FUN_4390b0, (int, const char *, const char *, const char *))

struct Vec3_43d2d0
{
    float x, y, z;
};
extern Vec3_43d2d0 *g_780120[];
void FUN_409ef0();
void *FUN_44bed0(int);
void FUN_40a170(void *);
void FUN_40a820_v(Vec3_43d2d0 *out, const Vec3_43d2d0 *v);

void FUN_43d2d0(int i, int bone, Vec3_43d2d0 *a, Vec3_43d2d0 *b, Vec3_43d2d0 *c, Vec3_43d2d0 *d)
{
    Vec3_43d2d0 *v = &g_780120[bone][i * 4];
    FUN_409ef0();
    FUN_40a170(FUN_44bed0(bone));
    FUN_40a820_v(a, v);
    FUN_40a820_v(b, v + 1);
    FUN_40a820_v(c, v + 2);
    FUN_40a820_v(d, v + 3);
    FUN_40a010();
}
KEEP_FUNCTION(FUN_43d2d0)

struct Game_441300
{
    char pad0[0x488];
    Player_564c90 *mode;
    char started;

    void FUN_441200(Player_564c90 *m);
    char FUN_441300(int id);
};

char Game_441300::FUN_441300(int id)
{
    int cur = mode && started ? mode->FUN_564c90() : 0x53;
    if (cur != id && id != 0x53)
        return 0;
    if (started)
    {
        if (mode)
        {
            FUN_441200(mode);
            mode = 0;
        }
        started = 0;
    }
    return 1;
}
KEEP_METHOD(char, Game_441300, FUN_441300, (int))

int FUN_44c940(int);

// NONMATCHING: case block layout differs
int FUN_450250(int a, int b)
{
    int r;
    if ((short)g_78024c == 2 || (short)g_78024c == 3)
        return a + 1;
    switch (FUN_44c940(a))
    {
    case 0:
        r = 1;
        break;
    case 1:
        r = a + 2;
        break;
    case 2:
        r = a + 3;
        break;
    case 3:
        r = a + 4;
        break;
    default:
        return -1;
    }
    if (r != -1 && b == 1)
        r++;
    return r;
}
KEEP_FUNCTION(FUN_450250)

unsigned char FUN_456d60();
unsigned char FUN_45a2b0(int);
extern int g_7d388c[];
extern int g_680ad4;
extern unsigned char g_79fb48[];

struct Info_44fe80
{
    char pad0[0x10];
    unsigned char slot;
};
struct Car_44fe80
{
    Info_44fe80 *info;
    char pad4[0x38];
};
extern Car_44fe80 g_799d18_a[];

// NONMATCHING: loop setup order (esi=8 before the bound)
void FUN_44fe80()
{
    if (FUN_456d60() <= 1)
    {
        g_7d388c[0] = 8;
        return;
    }
    for (int i = 8; i < g_680ad4 + 8; i++)
    {
        if ((g_79fb48[i] & 3) == 2)
            g_7d388c[FUN_45a2b0(g_799d18_a[i - 8].info->slot)] = i;
    }
}
KEEP_FUNCTION(FUN_44fe80)

struct Racer_454a90
{
    char pad0[0x18];
    int count;
    int pad1c;
    Item_454490 items[8];
};
struct Session_454a90
{
    char pad0[0x58];
    Racer_454a90 *me;
};
extern Session_454a90 *g_7d68ac_r;
extern Session_454a90 g_988dc8;
extern int g_7dd130;
extern List_454490 g_7dcbe0;
extern char g_7dcc60;
void FUN_4549f0(Racer_454a90 *);

void FUN_454a90(Racer_454a90 *r)
{
    FUN_4549f0(r);
    for (int i = 0; i < r->count; i++)
    {
        Item_454490 *it = &r->items[i];
        Session_454a90 *s = g_7d68ac_r;
        if (*(char *)it && r != s->me && s != &g_988dc8)
        {
            if (g_7dd130 >= 10)
                g_7dd130--;
            g_7dcbe0.FUN_454490(0, it);
            g_7dcc60 = 0;
        }
    }
}
KEEP_FUNCTION(FUN_454a90)

struct List_456b40
{
    unsigned int count;
    Slot_456870 slots[4];

    int FUN_456b40();
};

int List_456b40::FUN_456b40()
{
    int n = 0;
    for (unsigned int i = 0; i < count; i++)
    {
        Slot_456870 *s = &slots[i];
        int d = g_7f1938 - s->time;
        if (!FUN_4f53b0())
            d = 0;
        if (s->racer->id == s->id && (s->racer->state == 3 || s->racer->state == 4) && d < 0xff)
            n++;
    }
    return n;
}
KEEP_METHOD(int, List_456b40, FUN_456b40, ())


extern int g_7d3a04_i;
extern int g_7d3a08_i;
extern int g_7d3a10;
extern int g_7d3a24;
extern unsigned char g_7d3a28;
extern unsigned char g_7d3a29;
extern unsigned char g_7d3a2a;
extern int g_7d3a2c;
extern int g_7d3a40;
extern unsigned char g_7d3a44;
extern unsigned char g_7d3a45;
extern unsigned char g_7d3a46;
extern int g_7d3a48;
extern int g_7d3a5c;
extern unsigned char g_7d3a60;
extern unsigned char g_7d3a61;
extern unsigned char g_7d3a62;

void FUN_4518e0()
{
    g_7d3a10 = 0;
    g_7d3a28 = 0xff;
    g_7d3a29 = 0xff;
    g_7d3a2a = 0xff;
    g_7d3a24 = 0xffffff;
    g_7d3a00[0] = 0;
    g_7d3a2c = 0;
    g_7d3a44 = 0xff;
    g_7d3a45 = 0xff;
    g_7d3a46 = 0xff;
    g_7d3a40 = 0xffffff;
    g_7d3a04_i = 0;
    g_7d3a48 = 0;
    g_7d3a60 = 0xff;
    g_7d3a61 = 0xff;
    g_7d3a62 = 0xff;
    g_7d3a5c = 0xffffff;
    g_7d3a08_i = 0;
}
KEEP_FUNCTION(FUN_4518e0)

struct Part_4050f0
{
    char pad0[0x24];
    int link;
    char pad28[0x10];
};
struct Mesh_4050f0
{
    char pad0[0x1c];
    Part_4050f0 *parts;
};
struct Model_4050f0
{
    char pad0[0x14];
    Mesh_4050f0 *mesh;
    char pad18[0x2c];
    short *list;
};
void FUN_404d10(Model_4050f0 *, int);

void FUN_4050f0(Model_4050f0 *o)
{
    Mesh_4050f0 *mesh = o->mesh;
    short *p = o->list;
    if (!p)
    {
        FUN_404d10(o, 0);
        return;
    }
    for (; *p != -1; p++)
    {
        Part_4050f0 *part = &mesh->parts[*p];
        int link = part->link;
        part->link = -1;
        FUN_404d10(o, *p);
        part->link = link;
    }
}
KEEP_FUNCTION(FUN_4050f0)

struct Rec_452f00
{
    int v[4];
};
struct Stats_452f00
{
    char pad0[0xcc];
    Rec_452f00 grid[4][5][10];
    char pad[0x250c - 0xcc - 4 * 5 * 10 * 16];
    Rec_452f00 alt[4][10];
};
extern Stats_452f00 *g_63960c_g;

// NONMATCHING: destination kept in eax instead of ecx
void FUN_452f00(const Rec_452f00 *src, unsigned short a, unsigned short b, unsigned short c)
{
    if (a == 2 || a == 3)
    {
        g_63960c_g->alt[a][c] = *src;
        return;
    }
    g_63960c_g->grid[a][b][c] = *src;
}
KEEP_FUNCTION(FUN_452f00)

inline unsigned int first_two_456720(unsigned int bits)
{
    unsigned int i;
    for (i = 0; i < 14; bits >>= 2, i++)
    {
        if ((bits & 3) == 2)
            break;
    }
    return i;
}

struct Slot_456720
{
    char pad0[0x2c];
    int f2c;
    unsigned int bits;
    int index;
    char pad38[0x34];
};

struct List_456720
{
    unsigned int count;
    Slot_456720 slots[8];
    unsigned int bits;
    int index;

    void FUN_456720(unsigned int bits);
};

void List_456720::FUN_456720(unsigned int v)
{
    unsigned int i = first_two_456720(v);
    for (unsigned int k = 0; k < count; k++)
    {
        slots[k].f2c = 0;
        slots[k].bits = v;
        slots[k].index = i;
    }
    bits = v;
    index = first_two_456720(v);
}
KEEP_METHOD(void, List_456720, FUN_456720, (unsigned int))

struct Arrows_446090
{
    int min;
    int max;
    int cur;
    char padc[8];
    int scale;

    void FUN_446090(int x, int y, int w);
};

void Arrows_446090::FUN_446090(int x, int y, int w)
{
    if (cur > min)
        FUN_42d280(0x3004a, x - 12, y + 3, 0, (float)scale, -1);
    if (cur < max)
        FUN_42d280(0x3004a, x + w - 12, y + 3, 1, (float)scale, -1);
}
KEEP_METHOD(void, Arrows_446090, FUN_446090, (int, int, int))

extern int g_7801a8_v[15];
extern int g_780240;
extern int g_78023c;

void FUN_43cc20(int v)
{
    g_780240 = 0;
    for (int i = 0; i < 15; i++)
        g_7801a8_v[i] = v;
    g_78023c = v;
}
KEEP_FUNCTION(FUN_43cc20)

struct Mode_442e00
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    int FUN_564c90();
};

struct Menu_446a50
{
    void FUN_446a50();
    void FUN_446ea0(int);
};

struct Game_442e00
{
    char pad0[0x280];
    Mode_442e00 *stack[0x81];
    int depth;
    Mode_442e00 *mode;
    char started;
    char pad48d[3];
    Mode_442e00 *next;
    char queued;
    char pad495[3];
    Mode_442e00 *overlay;
    char pad49c[0x7c];
    int overlays;
    Menu_446a50 menu;

    void FUN_442e00();
    void FUN_442f50(int);
    void FUN_442fd0();
};

void Game_442e00::FUN_442e00()
{
    if (depth > 0)
        stack[depth]->v3();
    if (overlays > 0)
        overlay->v3();
    if (queued && next)
        next->v3();
    if (started && mode)
        mode->v3();
    menu.FUN_446a50();
}
KEEP_METHOD(void, Game_442e00, FUN_442e00, ())

void Game_442e00::FUN_442fd0()
{
    int id = 0x53;
    Mode_442e00 *m;
    if (overlays > 0)
        m = overlay;
    else if (queued && next)
        m = next;
    else if (started)
        m = mode;
    else if (depth > 0)
        m = stack[depth];
    else
        goto done;
    id = m->FUN_564c90();
done:
    menu.FUN_446ea0(id);
    FUN_442f50(id);
}
KEEP_METHOD(void, Game_442e00, FUN_442fd0, ())

struct Sound_44f8b0
{
    int used;
    int state;
    char pad8[8];
    const char *name;
    char pad14[0x1c];
};
extern Sound_44f8b0 g_7d34d0_s[8];

// NONMATCHING: EXE loop is not rotated (test at the top)
Sound_44f8b0 *FUN_44f8b0(const char *name)
{
    for (Sound_44f8b0 *e = g_7d34d0_s; e < g_7d34d0_s + 8; e++)
    {
        if (e->used && e->state != 4 && !strcmp(name, e->name))
            return e;
    }
    return 0;
}
KEEP_FUNCTION(FUN_44f8b0)

char FUN_4957f0();
char FUN_495490();
void FUN_451140(int, int);
struct Inner_451350
{
    char pad0[0x2c];
    int a;
    int b;
};
extern Inner_451350 *g_7d3188_i;

// NONMATCHING: EXE keeps the constant 2 in edi
int FUN_451350(int i)
{
    int def = 2;
    if ((FUN_4957f0() || FUN_48b310() || FUN_495490()) && g_7d39a0[i] == def)
    {
        Inner_451350 *o = g_7d3188_i;
        int a = o->a;
        if (a == -1 && o->b != -1)
            FUN_451140(i, 1);
        else if (a != -1 && o->b == -1)
            FUN_451140(i, 0);
    }
    if (i < 14)
        return g_7d39a0[i];
    return def;
}
KEEP_FUNCTION(FUN_451350)

struct Racer_458c10
{
    char pad0[0x28];
    unsigned char lap;
};
extern unsigned char g_7df10e;

// NONMATCHING: early return block order
int FUN_458c10()
{
    if (!g_7df34c || g_7df108)
        return 0;
    int n = 0;
    int prev = g_7df10e;
    for (int i = 0; i < g_7df10a; i++)
    {
        int v = ((Racer_458c10 *)FUN_42e030(i))->lap;
        if (v <= 0 || v > 5)
            n++;
    }
    g_7df10e = (unsigned char)n;
    if (n == 0 && prev != 0)
        return 1;
    return 0;
}
KEEP_FUNCTION(FUN_458c10)

struct Car_453df0
{
    char bytes[0x870];

    void FUN_4f4bd0();
};
extern Car_453df0 g_7d6958[10];

struct Active_453df0
{
    char pad0[0x14];
    int count;
    Car_453df0 *list[10];

    Car_453df0 *FUN_453df0();
};

Car_453df0 *Active_453df0::FUN_453df0()
{
    int n = count;
    for (int k = 0; k < 10; k++)
    {
        int i;
        for (i = 0; i < count; i++)
        {
            if (list[i] == &g_7d6958[k])
                break;
        }
        if (i == n)
        {
            g_7d6958[k].FUN_4f4bd0();
            list[count] = &g_7d6958[k];
            count++;
            return &g_7d6958[k];
        }
    }
    return 0;
}
KEEP_METHOD(Car_453df0 *, Active_453df0, FUN_453df0, ())

struct List_4549f0
{
    Item_454490 items[10];
    int count;

    void FUN_4544f0(int);
};
extern List_4549f0 g_7dcbe0_l;

// NONMATCHING: loop shape: index spilled to the stack in the EXE
void FUN_4549f0(Racer_454a90 *r)
{
    int j = 0;
    Item_454490 *e = &g_7dcbe0_l.items[0];
    while (j < g_7dd130)
    {
        int i;
        for (i = 0; i < r->count; i++)
        {
            if (e->v[6] == r->items[i].v[6] && e->v[7] == r->items[i].v[7])
                break;
        }
        if (i < r->count)
            g_7dcbe0_l.FUN_4544f0(j);
        else
        {
            j++;
            e++;
        }
    }
}
KEEP_FUNCTION(FUN_4549f0)

struct Slot_456a60
{
    Racer_456870 *racer;
    int id;
    char pad8[0x48];
    unsigned int f50;
    int time;
    char b58;
    char pad59[0x13];
};

struct List_456a60
{
    unsigned int count;
    Slot_456a60 slots[4];

    int FUN_456a60();
    int FUN_456c30();
};

int List_456a60::FUN_456a60()
{
    int n = 0;
    for (unsigned int i = 0; i < count; i++)
    {
        Slot_456a60 *s = &slots[i];
        int d = g_7f1938 - s->time;
        if (!FUN_4f53b0())
            d = 0;
        if (s->racer->id == s->id && (s->racer->state == 3 || s->racer->state == 4) && d < 0xff &&
            s->f50 > 0)
            n++;
    }
    return n;
}
KEEP_METHOD(int, List_456a60, FUN_456a60, ())

int List_456a60::FUN_456c30()
{
    int n = 0;
    for (unsigned int i = 0; i < count; i++)
    {
        Slot_456a60 *s = &slots[i];
        if (s->b58)
        {
            n++;
            continue;
        }
        int d = g_7f1938 - s->time;
        if (!FUN_4f53b0())
            d = 0;
        if (s->racer->id == s->id && (s->racer->state == 3 || s->racer->state == 4) && d < 0xff)
            n++;
    }
    return n;
}
KEEP_METHOD(int, List_456a60, FUN_456c30, ())

void FUN_4c50f0(float);
void FUN_4c5100(float);
void FUN_4c5110();

struct Game_440ef0
{
    char pad0[0x261];
    char b261;
    char b262;
    char pad263;
    float f264;
    float f268;
    float f26c;
    float f270;
    float f274;
    float f278;
    int f27c;
    int f280;

    void FUN_440ef0();
};

void Game_440ef0::FUN_440ef0()
{
    f268 = 1.0f;
    f264 = 1.0f;
    f274 = 1.0f;
    f270 = 1.0f;
    f26c = 1.0f;
    f278 = 1.0f;
    f27c = 0;
    f280 = 0;
    b262 = 0;
    b261 = 0;
    FUN_49a650();
    FUN_4c50f0(1.0f);
    FUN_4c5100(1.0f);
    FUN_4c5110();
}
KEEP_METHOD(void, Game_440ef0, FUN_440ef0, ())

struct Sound_6319a8
{
    int id;
    char a;
    char b;
    char pad[2];
};
extern Sound_6319a8 g_6319a8[];

struct Game_442f50
{
    char pad0[0x220];
    signed char depth;
    char stackA[0x20];
    char stackB[0x20];

    void FUN_442f50(int id);
};

void Game_442f50::FUN_442f50(int id)
{
    for (int i = 0; g_6319a8[i].id != 0x53; i++)
    {
        if (g_6319a8[i].id == id)
        {
            char b = g_6319a8[i].b;
            char a = g_6319a8[i].a;
            stackA[depth] = a;
            stackB[depth] = b;
            return;
        }
    }
    stackA[depth] = 1;
    stackB[depth] = 1;
}
KEEP_METHOD(void, Game_442f50, FUN_442f50, (int))

extern Iface g_98a650_i;
extern Iface *g_7d68ac_f;
extern int g_77ffec;
extern int g_77fff0_a[13];

// NONMATCHING: EXE duplicates the virtual tail call
void FUN_435ae0(char reset)
{
    Iface *s = &g_98a650_i;
    g_7d68ac_f = s;
    g_77ffec = 1;
    if (reset)
    {
        for (int i = 0; i < 13; i++)
            g_77fff0_a[i] = -1;
        s->v3();
        return;
    }
    s->v3();
}
KEEP_FUNCTION(FUN_435ae0)

struct Row_454550
{
    char pad0[0x28];
    short w28;
    char pad2a[0x5e];
};

struct Table_454550
{
    Row_454550 rows[10];

    void FUN_454550();
};

// NONMATCHING: EXE unrolls the ten stores with a pointer walk
void Table_454550::FUN_454550()
{
    for (int i = 0; i < 10; i++)
        rows[i].w28 = 0;
}
KEEP_METHOD(void, Table_454550, FUN_454550, ())

struct Lap_7dd140
{
    int a;
    int b;
    float c;
    float d;
    char pad10[0xf4];
};
struct Laps_7dd140
{
    Lap_7dd140 laps[3];
};
extern Laps_7dd140 g_7dd140[];

struct Car_455e70
{
    char pad0[0x14];
    float f14;
    int pad18;
    float f1c;
    char pad20[0x1034];
    int slot;
};

// NONMATCHING: EXE copies the floats through xmm registers
void FUN_455e70(Car_455e70 *c)
{
    Lap_7dd140 *l = &g_7dd140[c->slot].laps[0];
    l->c = c->f14;
    l->d = 0.0f;
    l->a = 0;
    l->b = 0;
    l = &g_7dd140[c->slot].laps[1];
    l->a = 0;
    l->c = c->f1c;
    l->d = 0.0f;
    l->b = 0;
    l = &g_7dd140[c->slot].laps[2];
    l->a = 0;
    l->c = 0.0f;
    l->d = 0.0f;
    l->b = 0;
}
KEEP_FUNCTION(FUN_455e70)

struct Elem_406780
{
    int flags;
    char pad4[0x34];
};
struct Range_406780
{
    Elem_406780 *begin;
    Elem_406780 *end;
};
struct Part_406780
{
    char pad0[0x18];
    Range_406780 *range;
    Elem_406780 *elems;
    char pad20[0x1c];
};
struct Parts_406780
{
    Part_406780 *items;
};
struct Model_406780
{
    char pad0[0xc];
    unsigned int count;
    char pad10[0x10];
    Parts_406780 *parts;
};
Model_406780 *FUN_448810_m(int i);

// NONMATCHING: counter kept in edi instead of ebx
int FUN_406780(unsigned int h, int mask)
{
    int n = 0;
    if (h != 0xffffffff)
    {
        unsigned int i = h & 0xffff;
        Model_406780 *m = FUN_448810_m(h >> 16);
        if (i < m->count)
        {
            Part_406780 *p = &m->parts->items[i];
            int cnt = (unsigned int)((char *)p->range->end - (char *)p->range->begin) / sizeof(Elem_406780);
            Elem_406780 *e = p->elems;
            for (int k = 0; k < cnt; k++, e++)
            {
                if (e->flags & mask)
                    n++;
            }
            return n;
        }
    }
    return 0;
}
KEEP_FUNCTION(FUN_406780)

struct Node_44c850
{
    int pad0;
    int limit;
    int depth;
    char b;
    char padd[0x17];
    int left_i;
    int right_i;
    int left;
    int right;
    char pad34[0x44];
};
extern Node_44c850 *g_7d33bc_n;
extern int g_7d33c0;

void FUN_44c850(Node_44c850 *n, int depth, int b)
{
    n->depth = depth;
    n->b = (char)b;
    if (n->left != -1 && n->left > n->limit)
        FUN_44c850(&g_7d33bc_n[n->left_i], depth + 1, b);
    if (n->right != -1 && n->right > n->limit)
        FUN_44c850(&g_7d33bc_n[n->right_i], depth + 1, b + 1);
    if (depth > g_7d33c0)
        g_7d33c0 = depth;
}
KEEP_FUNCTION(FUN_44c850)

inline int clamp_43cb40(int v)
{
    if (v < 0)
        return 0;
    if (v > 0xff)
        return 0xff;
    return v;
}

// NONMATCHING: EXE keeps an unfolded shift of zero in the duplicated tail
int FUN_43cb40(float a, float b)
{
    int x = (int)(a + 3072.0f) / 6;
    int y = (int)(b + 3072.0f) / 6;
    return (clamp_43cb40(y) << 8) + clamp_43cb40(x);
}
KEEP_FUNCTION(FUN_43cb40)

struct Item_453fe0
{
    unsigned short id;
};
struct Session_453fe0
{
    char pad0[0x14];
    int count;
    Item_453fe0 *list[16];
};
extern Session_453fe0 *g_7d68ac_k;
extern int g_7d68b8;

// NONMATCHING: the EXE tests the found slot before looping again and duplicates the store
void FUN_453fe0(unsigned short *out)
{
    int n = g_7d68b8;
    Session_453fe0 *s = g_7d68ac_k;
    for (;;)
    {
        n = (n + 1) & 0x3fff;
        g_7d68b8 = n;
        if (!n)
            continue;
        if (!s)
            break;
        int i;
        for (i = 0; i < s->count; i++)
        {
            if (s->list[i]->id == n * 4)
                break;
        }
        if (i < s->count && s->list[i])
            continue;
        break;
    }
    *out = (unsigned short)(n * 4);
}

char FUN_43f860();
extern int g_95b210;
extern int g_754b0c;

void FUN_427db0()
{
    g_95b210 = FUN_4493c0();
    if (!FUN_43f860())
    {
        g_754b0c = (g_780258 != 2) + 3;
        return;
    }
    switch (g_780258)
    {
    case 2:
        g_754b0c = 0;
        break;
    case 5:
        switch (((unsigned int)FUN_4035f0_g()->FUN_535ef0()->flags >> 8) & 7)
        {
        case 4:
            g_754b0c = 0;
            break;
        case 5:
            g_754b0c = 2;
            break;
        default:
            g_754b0c = 1;
            break;
        }
        break;
    default:
        g_754b0c = 2;
        break;
    }
}
KEEP_FUNCTION(FUN_427db0)

struct Slot_456bb0
{
    Racer_456870 *racer;
    int id;
    char pad8[0x4c];
    int time;
    char pad58[2];
    unsigned short best;
    char pad5c[0x10];
};

struct List_456bb0
{
    unsigned int count;
    Slot_456bb0 slots[4];

    unsigned short FUN_456bb0();
};

// NONMATCHING: best value zero-extension and loop base differ
unsigned short List_456bb0::FUN_456bb0()
{
    unsigned short best = 0;
    for (unsigned int i = 0; i < count; i++)
    {
        Slot_456bb0 *s = &slots[i];
        int d = g_7f1938 - s->time;
        if (!FUN_4f53b0())
            d = 0;
        if (s->racer->id == s->id && (s->racer->state == 3 || s->racer->state == 4) && d < 0xff &&
            s->best > (unsigned short)best)
            best = s->best;
    }
    return (unsigned short)best;
}
KEEP_METHOD(unsigned short, List_456bb0, FUN_456bb0, ())

struct Rect_403750
{
    int x, y, w, h;
};

struct Screen_403750
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual char v18();
    char pad4[0x38];
    Rect_403750 rect;
    char pad4c[0x24];
    int a[16];
    char padb0[0x120];
    int z1[64];
    int z2[64];
    int b[16];

    char FUN_403750(Rect_403750 r, const int *src, int unused);
};

char Screen_403750::FUN_403750(Rect_403750 r, const int *src, int unused)
{
    memset(z1, 0, sizeof(z1));
    memset(z2, 0, sizeof(z2));
    rect = r;
    if (!v18())
        return 0;
    if (src)
    {
        for (int i = 0; i < 16; i++)
        {
            b[i] = a[i] = src[i];
        }
    }
    return 1;
}
KEEP_METHOD(char, Screen_403750, FUN_403750, (Rect_403750, const int *, int))

void FUN_42ca60(int);
void FUN_42ccb0(int);
void FUN_42cca0(int);
void FUN_42cc00(int, int);
void FUN_42cdd0(int, ...);
int FUN_465eb0(int i);
extern int g_631b30;
extern int g_631b34;
extern char g_7d68bc;
extern char g_830c20[];

struct Part_4652e0
{
    int FUN_4652e0();
};

struct Hud_441370
{
    char pad0[0xc48];
    Part_4652e0 part;
    char padc49[7];
    int id;

    void FUN_441370();
};

void Hud_441370::FUN_441370()
{
    if (id != -1 && part.FUN_4652e0())
    {
        FUN_42ca60(9);
        FUN_42ccb0(7);
        FUN_42cca0(-1);
        FUN_42cc00(g_631b30, g_631b34);
        if (g_7d68bc)
            FUN_42cdd0(FUN_465eb0(0x476), g_830c20);
        else
            FUN_42cdd0(FUN_465eb0(0x474));
    }
}
KEEP_METHOD(void, Hud_441370, FUN_441370, ())

struct Fade_445e60
{
    float x0;
    float y0;
    float z0;
    float x1;
    float y1;
    float f14;
    float dx;
    float dy;
    float f20;
    char active;

    void FUN_445e60(float x, float y, float t);
};


struct Game_445430
{
    void FUN_4450a0(int, int);
    void FUN_445160(int, int);
    void FUN_4442a0(int, int);
    void FUN_4448c0(int, int);
    void FUN_445310(int, int);
    char FUN_445430(int kind, int arg);
};

char Game_445430::FUN_445430(int kind, int arg)
{
    if (kind == 5)
        return 1;
    if (kind == 1)
        FUN_4450a0(arg, 0);
    else if (kind == 2)
        FUN_445160(arg, 0);
    else if (kind == 4)
        FUN_4442a0(arg, 0);
    else if (kind == 3)
        FUN_4448c0(arg, 0);
    else if (kind == 6)
        FUN_445310(arg, 0);
    return 0;
}
KEEP_METHOD(char, Game_445430, FUN_445430, (int, int))

struct Lineup_4553a0
{
    char pad0[0x17];
    char count;
    char slots[0x10];
};
extern Lineup_4553a0 *g_7f1888_l;
extern signed char g_7df10b;

// NONMATCHING: slot pointer setup and register choice
void FUN_4553a0()
{
    char *p = g_7f1888_l->slots;
    *p = g_7df10b;
    p++;
    int n = 1;
    for (int i = 0; i < g_7df10a; i++)
    {
        if (g_7df10b != i && g_7df10b == ((Racer_455480 *)FUN_42e030(i))->slot)
        {
            *p++ = (char)i;
            n++;
        }
    }
    g_7f1888_l->count = (char)n;
}
KEEP_FUNCTION(FUN_4553a0)

struct Arrows_4463a0
{
    char pad0[0xac];
    int cur;
    int max;
    char padb4[8];
    int scale;

    void FUN_4463a0(int x, int y, int w);
};

void Arrows_4463a0::FUN_4463a0(int x, int y, int w)
{
    if (cur > 0)
        FUN_42d280(0x3004a, x - 12, y + 3, 0, (float)scale, -1);
    if (cur < max)
        FUN_42d280(0x3004a, x + w - 12, y + 3, 1, (float)scale, -1);
}
KEEP_METHOD(void, Arrows_4463a0, FUN_4463a0, (int, int, int))

extern int g_7d672c;
extern int g_7d6730;
extern int g_7d6734;
extern int g_7d6738;
extern int g_7d673c;
extern int g_7d6740;
extern int g_7d6744;
extern int g_7d6748;
extern int g_7d674c;
extern int g_7d6750;
extern int g_7d6754;
extern int g_7d6758;

// NONMATCHING: EXE loads one byte ahead of each store
void FUN_453210()
{
    Config_452b80 *c = g_63960c_c;
    g_7d672c = (unsigned char)c->b[1];
    g_7d6730 = (unsigned char)c->b[7];
    g_7d6748 = (unsigned char)c->b[14];
    g_7d674c = (unsigned char)c->b[16];
    g_7d6734 = (unsigned char)c->b[12];
    g_7d6738 = (unsigned char)c->b[15];
    g_7d673c = (unsigned char)c->b[17];
    g_7d6740 = (unsigned char)c->b[18];
    g_7d6744 = 1;
    g_7d6754 = (unsigned char)c->b[5];
    g_7d6758 = (unsigned char)c->b[6];
    g_7d6750 = (unsigned char)c->b[4];
}
KEEP_FUNCTION(FUN_453210)

short FUN_44c610();
struct Car_44a000
{
    char pad0[0x64];
    short w64;
};
extern Car_44a000 *g_799d18_s;
extern int g_7d28c8;
extern short g_7d2934;
extern float g_7d28d8;

void FUN_44a000()
{
    Car_44a000 *c = g_799d18_s;
    switch (g_7d28c8)
    {
    case 0:
        g_7d2934 = (short)(FUN_44c640() * 60);
        g_7d28d8 = FUN_44c640() * 60.2000008f;
        g_7d28c8 = 1;
        break;
    case 1:
        if (c->w64 < FUN_44c610())
            break;
        g_7d28c8 = 2;
    case 2:
        if (--g_7d2934 < 0)
            g_7d28c8 = 3;
        break;
    }
}
KEEP_FUNCTION(FUN_44a000)

struct Stream_432a10
{
    void FUN_523cd0(int);
    void FUN_5236e0(void *, int);
};

struct Item_432a10
{
    char pad0[0xc];
    int fc;
    int f10;
    int f14;
    unsigned char b18;

    void FUN_527d70(Stream_432a10 *);
    void FUN_432a10(Stream_432a10 *s);
};

// NONMATCHING: EXE keeps the field in ebx across the call before spilling it
void Item_432a10::FUN_432a10(Stream_432a10 *s)
{
    FUN_527d70(s);
    int v = fc;
    s->FUN_523cd0(8);
    s->FUN_5236e0(&v, 0x20);
    int w[2];
    w[0] = f10;
    w[1] = f14;
    s->FUN_523cd0(10);
    s->FUN_5236e0(w, 0x40);
    v = b18;
    s->FUN_523cd0(8);
    s->FUN_5236e0(&v, 0x20);
}
KEEP_METHOD(void, Item_432a10, FUN_432a10, (Stream_432a10 *))

struct Arrows_446220
{
    int pad0;
    int count;
    int cur;
    char wrap;
    char padd[3];
    int scale;

    void FUN_446220(int x, int y, int w);
};

void Arrows_446220::FUN_446220(int x, int y, int w)
{
    if (wrap || cur > 0)
        FUN_42d280(0x3004a, x - 12, y + 3, 0, (float)scale, -1);
    if (wrap || cur < count - 1)
        FUN_42d280(0x3004a, x + w - 12, y + 3, 1, (float)scale, -1);
}
KEEP_METHOD(void, Arrows_446220, FUN_446220, (int, int, int))

struct Key_4499e0
{
    float key;
};

void FUN_4499e0(Key_4499e0 **a, int lo, int hi)
{
    while (lo < hi)
    {
        float pivot = a[(lo + hi) / 2]->key;
        int i = lo;
        int j = hi;
        for (;;)
        {
            while (pivot > a[i]->key)
                i++;
            while (a[j]->key > pivot)
                j--;
            if (i >= j)
                break;
            Key_4499e0 *t = a[i];
            a[i] = a[j];
            a[j] = t;
            i++;
            j--;
        }
        FUN_4499e0(a, lo, i - 1);
        lo = j + 1;
    }
}
KEEP_FUNCTION(FUN_4499e0)

struct Menu_77ff90
{
    int count;
    int sel;
    int f98;
    int f9c;
    char fa0;

    void FUN_434eb0();
};
extern Menu_77ff90 g_77ff90_m;
extern Flag_48f8e0 g_988ed8_f;
extern int g_988ef4;

void FUN_431b10(char keep)
{
    g_7d68ac_f = &g_98a650_i;
    g_77ff90_m.f98 = 0;
    g_77ff90_m.f9c = 0;
    g_77ff90_m.fa0 = 0;
    if (!keep)
    {
        g_77ff90_m.count = 6;
        g_77ff90_m.sel = 0;
    }
    g_77ff90_m.FUN_434eb0();
    if (g_77ff90_m.count <= 2)
        g_77ff90_m.count = 2;
    int last = g_77ff90_m.count - 1;
    if (g_77ff90_m.sel >= last)
        g_77ff90_m.sel = last;
    g_988ed8_f.FUN_48f8e0();
    g_988ef4 = 0;
    g_988ed8_f.on = 1;
}
KEEP_FUNCTION(FUN_431b10)

struct Mode_442d70
{
    virtual void v0();
    virtual void v1();
    virtual int v2();
};

struct Game_442d70
{
    char pad0[0x488];
    Mode_442d70 *mode;
    char started;
    char pad48d[3];
    Mode_442d70 *next;
    char queued;
    char pad495[3];
    Mode_442d70 *overlay;
    char pad49c[0x7c];
    int overlays;

    int FUN_442d70(int *kind);
};

int Game_442d70::FUN_442d70(int *kind)
{
    *kind = -1;
    int r = 0;
    if (overlays > 0)
    {
        *kind = 3;
        r = overlay->v2();
    }
    else if (queued && next)
    {
        *kind = 2;
        r = next->v2();
    }
    else if (started && mode)
    {
        *kind = 1;
        r = mode->v2();
    }
    return r;
}
KEEP_METHOD(int, Game_442d70, FUN_442d70, (int *))

void FUN_43f9d0(int);
void FUN_429810(int);
void FUN_449040(int);
struct Car_440930
{
    void *info;
    char pad4[0x38];
};
extern Car_440930 g_799b58[410];
extern int g_7a0db0;

void FUN_440930()
{
    FUN_43f9d0(1);
    FUN_429810(1);
    FUN_449040(1);
    for (int i = 0; i < 410; i++)
    {
        if (g_799b58[i].info)
            g_79fb48[i] |= 8;
    }
    g_7a0db0++;
}
KEEP_FUNCTION(FUN_440930)

struct Sprite_447000
{
    char data[0xa0];

    void FUN_465250();
};

struct Hud_447000
{
    char state;
    char flags[4];
    char pad5[0x407];
    Sprite_447000 sprites[4];

    void FUN_446c50(int);
    void FUN_447000(char on, char force);
};

// NONMATCHING: loop setup and registers differ
void Hud_447000::FUN_447000(char on, char force)
{
    if (!force)
    {
        if (on != state)
        {
            char *f = flags;
            for (int n = 4; n; n--, f++)
            {
                if (!on)
                {
                    FUN_446c50(f - flags);
                    *f = 0;
                }
                else
                    *f = 1;
            }
        }
        state = on;
        return;
    }
    char *f = flags;
    Sprite_447000 *s = sprites;
    for (int n = 4; n; n--, s++, f++)
    {
        s->FUN_465250();
        *f = 1;
    }
    state = on;
}
KEEP_METHOD(void, Hud_447000, FUN_447000, (char, char))

struct Racer_4557f0
{
    char pad0[0x29];
    char state;
};
struct Lineup_4557f0
{
    char pad0[0x29];
    char state;
};
extern Lineup_4557f0 *g_7f1888_q;

int FUN_4557f0()
{
    if (g_7df108)
        return 1;
    if (g_7df10f < 2)
        return 1;
    g_7f1888_q->state = 2;
    int n = 0;
    for (int i = 0; i < g_7df10f; i++)
    {
        int id = g_7df110[i];
        if (id == g_7df10b)
            id = -1;
        if (((Racer_4557f0 *)FUN_42e030(id))->state == 2)
            n++;
    }
    return n == g_7df10f;
}
KEEP_FUNCTION(FUN_4557f0)

int FUN_455880();

int FUN_458c80()
{
    if (!g_7df34c)
        return 1;
    if (g_7df108)
        return 1;
    if (!FUN_455880())
        return 0;
    g_7f1888_q->state = 4;
    int n = 0;
    for (int i = 0; i < g_7df10a; i++)
    {
        if (((Racer_4557f0 *)FUN_42e030(i == g_7df10b ? -1 : i))->state != 4)
            n++;
    }
    return n == g_7df10e;
}
KEEP_FUNCTION(FUN_458c80)

struct Car_440750
{
    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
    int f18;
    char pad1c[0x20];
};
extern Car_440750 g_799b58_c[410];
struct Grid_5998f4
{
    int pos;
    char pad[0x14];
};
extern Grid_5998f4 g_5998f4[];
extern int g_59c544[5];
extern int g_59c558[5];
void FUN_4ad1a0(int, char, int, int);
void FUN_4acfc0(int, char, int, int);

// NONMATCHING: counter spilled to the stack
void FUN_440750(char n)
{
    char k = 0;
    if (n > 0)
    {
        int slot = 9;
        Grid_5998f4 *g = g_5998f4;
        do
        {
            g_79fb48[slot] = (g_79fb48[slot] & 0xe7) | 1;
            k++;
            Car_440750 *c = &g_799b58_c[slot];
            c->f8 = g_59c544[0];
            c->fc = g_59c544[1];
            c->f10 = g_59c544[2];
            c->f14 = g_59c544[3];
            c->f18 = g_59c544[4];
            c->f4 = g->pos;
            FUN_4ad1a0(slot, k, 0, 0);
            g++;
            slot++;
        } while (k < n);
    }
}
KEEP_FUNCTION(FUN_440750)

// NONMATCHING: counter spilled to the stack
void FUN_4407e0(char n)
{
    char k = 0;
    if (n > 0)
    {
        int slot = 9;
        Grid_5998f4 *g = g_5998f4;
        do
        {
            g_79fb48[slot] = (g_79fb48[slot] & 0xe7) | 1;
            k++;
            Car_440750 *c = &g_799b58_c[slot];
            c->f8 = g_59c558[0];
            c->fc = g_59c558[1];
            c->f10 = g_59c558[2];
            c->f14 = g_59c558[3];
            c->f18 = g_59c558[4];
            c->f4 = g->pos;
            FUN_4acfc0(slot, k, 0, 0);
            g++;
            slot++;
        } while (k < n);
    }
}
KEEP_FUNCTION(FUN_4407e0)

struct Small_44c190
{
    int a;
    int b;
    short c;
};
struct Box_44c190
{
    char pad0[0x40];
    float min[3];
    float max[3];
    char pad58[0x10];
};
void FUN_43e3b0(Box_44c190 *, Small_44c190 *, int);
void FUN_49f3a0(float *, int);

// NONMATCHING: local frame layout off by 4
void FUN_44c190(float *out, int x)
{
    Box_44c190 b;
    Small_44c190 s;
    s.c = 0;
    s.a = 0;
    s.b = 0;
    FUN_43e3b0(&b, &s, -1);
    out[0] = (b.min[0] + b.max[0]) * 0.5f;
    out[1] = (b.min[1] + b.max[1]) * 0.5f;
    out[2] = (b.min[2] + b.max[2]) * 0.5f;
    FUN_49f3a0(out, x);
}
KEEP_FUNCTION(FUN_44c190)

struct Bar_446710
{
    int f0;
    int count;
    int index;
    int fc;
    char wrap;
    char pad11[3];
    int f14;
    Sprite_446830 sprite;
    char pad19[0x9f];
    int id;
    int step;
    int base;
    char bc4;
    char dirty;

    void FUN_446710(int id, int count, int step, int base, char wrap);
};

// NONMATCHING: 3052 pushes the zeros from a register
void Bar_446710::FUN_446710(int i, int n, int s, int b, char w)
{
    step = s;
    count = n;
    fc = n;
    id = i;
    base = b;
    bc4 = 0;
    dirty = 1;
    f0 = 0;
    index = 0;
    wrap = w;
    f14 = 15;
    Sprite_446830 *p = &sprite;
    p->FUN_465860(i, 1, b, 4, 1, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    p->FUN_465970();
}
KEEP_METHOD(void, Bar_446710, FUN_446710, (int, int, int, int, char))

struct Entry_457940
{
    int key;
    char pad4[0x1c];
    int f20;
    int f24;
    char pad28[0xc];
    int f34;
    int f38;
    int f3c;
    char pad40[0x10];
    int f50;
    char b54;
    char pad55[0x17];
};
extern Entry_457940 g_7de420_t[];
extern unsigned char g_7dd138;
struct List_456790
{
    int FUN_456790();
};
extern List_456790 g_7de418_l;
int FUN_4505d0();
void FUN_4f5f00(int, int, int);

void FUN_457940()
{
    int t = g_7f1938;
    g_7de420_t[g_7dd138].f24 = t;
    g_7de420_t[g_7dd138].f20 = t;
    g_7de420_t[g_7dd138].f50 = t;
    int sum = g_7de418_l.FUN_456790();
    sum += FUN_4505d0();
    g_7de420_t[g_7dd138].b54 = 1;
    if (!g_7de420_t[g_7dd138].f34)
        g_7de420_t[g_7dd138].f34 = 0;
    if (!g_7de420_t[g_7dd138].f38)
        g_7de420_t[g_7dd138].f38 = sum;
    FUN_4f5f00(g_7de420_t[g_7dd138].f3c, 0, g_7de420_t[g_7dd138].f38);
}
KEEP_FUNCTION(FUN_457940)

struct Slot_4569d0
{
    Racer_456870 *racer;
    int id;
    char pad8[0x1c];
    unsigned int f24;
    char pad28[0x2c];
    int time;
    char pad58[0x14];
};

struct List_4569d0
{
    unsigned int count;
    Slot_4569d0 slots[4];

    char FUN_4569d0(int dt);
};

// NONMATCHING: EXE reuses the loaded timer on the first iteration
char List_4569d0::FUN_4569d0(int dt)
{
    if (dt > 0)
        return 0;
    dt += g_7f1938;
    for (unsigned int i = 0; i < count; i++)
    {
        Slot_4569d0 *s = &slots[i];
        int d = g_7f1938 - s->time;
        if (!FUN_4f53b0())
            d = 0;
        if (s->racer->id == s->id && (s->racer->state == 3 || s->racer->state == 4) && d < 0xff &&
            s->f24 < (unsigned int)dt)
            return 0;
    }
    return 1;
}
KEEP_METHOD(char, List_4569d0, FUN_4569d0, (int))

struct Music_632228
{
    int id;
    int v[8];
};
extern Music_632228 g_632228[];

struct Menu_446ea0
{
    void FUN_446d90(int, int, int, int, int, int, int, int);
    char FUN_446ea0(int id);
};

char Menu_446ea0::FUN_446ea0(int id)
{
    if (id == -1 || id == 0x53)
        return 0;
    for (int i = 0; g_632228[i].id != 0x53; i++)
    {
        if (g_632228[i].id == id)
        {
            FUN_446d90(g_632228[i].v[0], g_632228[i].v[1], g_632228[i].v[2], g_632228[i].v[3],
                       g_632228[i].v[4], g_632228[i].v[5], g_632228[i].v[6], g_632228[i].v[7]);
            return 1;
        }
    }
    return 0;
}
KEEP_METHOD(char, Menu_446ea0, FUN_446ea0, (int))

struct Racer_458af0
{
    char pad0[0x33];
    unsigned char b33;
    unsigned char b34;
};
extern Racer_458af0 *g_7f1930_r;
extern Racer_458af0 *g_7f1884_r;
extern int g_7df1a0;
extern int g_7df1a4;

int FUN_458af0()
{
    if (g_7df10f <= 1 || g_7df108)
        return 1;
    int n = 0;
    for (int i = 0; i < g_7df10f; i++)
    {
        if (((Racer_458af0 *)FUN_42e030(g_7df110[i]))->b33)
            n++;
    }
    int all = n == g_7df10f;
    if (g_7f1930_r == g_7f1884_r || all == g_7f1930_r->b33)
        g_7df1a0 = all;
    if (n == g_7df10f || n == 0)
        return 1;
    return 0;
}
KEEP_FUNCTION(FUN_458af0)

int FUN_458b80()
{
    if (g_7df10f <= 1 || g_7df108)
        return 1;
    int n = 0;
    for (int i = 0; i < g_7df10f; i++)
    {
        if (((Racer_458af0 *)FUN_42e030(g_7df110[i]))->b34)
            n++;
    }
    int all = n == g_7df10f;
    if (g_7f1930_r == g_7f1884_r || all == g_7f1930_r->b34)
        g_7df1a4 = all;
    if (n == g_7df10f || n == 0)
        return 1;
    return 0;
}
KEEP_FUNCTION(FUN_458b80)

struct Stats_4024c0
{
    char pad0[0x70];
    int f70;
    int f74;
    int f78;
    int f7c;
    char pad80[8];
    int f88;
    int f8c;
    char pad90[8];
    int f98;
    int f9c;
    int fa0;

    int FUN_4024c0(int which);
};

int Stats_4024c0::FUN_4024c0(int which)
{
    switch (which)
    {
    case 0:
        return f8c;
    case 1:
        return f88;
    case 2:
        return f70;
    case 3:
        return f74;
    case 4:
        return f98;
    case 5:
        return f9c;
    case 6:
        return f78;
    case 7:
        return f7c;
    case 8:
        return fa0;
    case 9:
        return 0x10;
    }
    return 0x10;
}
KEEP_METHOD(int, Stats_4024c0, FUN_4024c0, (int))

struct Sprite_4467a0
{
    char pad0[8];
    int handle;
    char padc[0x94];

    void FUN_4659f0();
    int FUN_4652e0();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
};

struct Bar_4467a0
{
    char pad0[8];
    int index;
    char padc[0xc];
    Sprite_4467a0 sprite;
    int id;
    int step;
    int base;
    char bc4;
    char dirty;

    void FUN_4462a0(int);
    void FUN_4467a0();
};

// NONMATCHING: id/base load order before the sprite call
void Bar_4467a0::FUN_4467a0()
{
    if (!dirty)
        return;
    Sprite_4467a0 *s = &sprite;
    s->FUN_4659f0();
    if (s->FUN_4652e0() && sprite.handle != -1)
    {
        int v = step * index + base;
        int i = id;
        s->FUN_465860(i, v, v, 4, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
        s->FUN_465970();
        return;
    }
    if (s->FUN_4652e0() && sprite.handle == -1)
        FUN_4462a0(0);
}
KEEP_METHOD(void, Bar_4467a0, FUN_4467a0, ())

struct Car_43fab0
{
    void *obj;
    int pad4;
    void (*on_start)(void *);
    void (*on_update)(void *);
    int pad10;
    int pad14;
    void (*on_stop)(void *);
    char pad1c[0x20];
};
extern Car_43fab0 g_799b38[410];
extern char *g_7a01d0_c;

// NONMATCHING: 3052 biases the car pointer at a different field
void FUN_43fab0()
{
    for (int i = 0; i < 410; i++)
    {
        Car_43fab0 *c = &g_799b38[i];
        g_7a01d0_c = (char *)c - 8;
        if (g_79fb48[i] & 4)
        {
            if (c->on_stop)
                c->on_stop(c->obj);
            g_79fb48[i] &= 0xfb;
        }
        if (g_79fb48[i] & 1)
        {
            if (c->on_start)
                c->on_start(c->obj);
            g_79fb48[i] = (g_79fb48[i] & 0xfe) | 2;
        }
        if (!(g_79fb48[i] & 0x18) && (g_79fb48[i] & 2) && c->on_update)
            c->on_update(c->obj);
    }
}
KEEP_FUNCTION(FUN_43fab0)

void FUN_49a650_i(int);
void FUN_42cb90_2(int, int);
void FUN_42cce0(void *);
extern Racer_455480 *g_7e16c0;
extern char g_5a9194[];

int FUN_455a00()
{
    int r = 1;
    if (g_7df108)
        return r;
    FUN_49a650();
    FUN_49a650_i(2);
    int n = 0;
    for (int i = 0; i < g_7df10a; i++)
    {
        if (((Racer_455480 *)FUN_42e030(i))->b4e_1 == g_7e16c0->b4e_1)
            n++;
    }
    if (n != g_7df10a)
    {
        FUN_42ca60(0);
        FUN_42ccb0(5);
        FUN_42cb90_2(3, 0xb);
        FUN_42cce0(g_5a9194);
        r = 0;
    }
    return r;
}
KEEP_FUNCTION(FUN_455a00)

extern char g_7de784;
void FUN_4f5dc0(int, int, int, int);

void FUN_457840()
{
    int t = g_7f1938;
    g_7de420_t[g_7dd138].f24 = t;
    g_7de420_t[g_7dd138].f20 = t;
    g_7de420_t[g_7dd138].f50 = t;
    int sum = FUN_4505d0();
    unsigned int now = g_7f1938;
    g_7de420_t[g_7dd138].b54 = 1;
    if (now > 0)
        g_7de784 = 1;
    if (!g_7de420_t[g_7dd138].f34)
        g_7de420_t[g_7dd138].f34 = now;
    if (!g_7de420_t[g_7dd138].f38)
        g_7de420_t[g_7dd138].f38 = sum;
    FUN_4f5dc0(g_7de420_t[g_7dd138].f34, g_7de420_t[g_7dd138].f3c, 0, g_7de420_t[g_7dd138].f38);
}
KEEP_FUNCTION(FUN_457840)

struct Pool_956bec
{
    void *base;
    int f4;
};
extern int g_956bf0;
extern Pool_956bec *g_956bec;
extern int g_956bf4;
void FUN_440d10(int);
void FUN_440d50(int);
void FUN_440d30();
void FUN_440d70();
void FUN_49a650_p(Pool_956bec *);

void FUN_42dcc0()
{
    g_956bf0 = 0x25300;
    FUN_440d10(0);
    FUN_440d50(1);
    char *p = (char *)malloc(g_956bf0 + 8);
    Pool_956bec *h = (Pool_956bec *)(p + g_956bf0);
    h->base = p;
    h->f4 = 4;
    g_956bec = h;
    FUN_440d30();
    FUN_440d70();
    FUN_49a650_p(g_956bec);
    FUN_49a650_p(g_956bec);
    memset(g_956bec->base, 0, g_956bf0);
    g_956bf4 = 0;
}
KEEP_FUNCTION(FUN_42dcc0)

struct Keys_446f30
{
    char pad0[8];
    int keys[32][8];
    int row;

    void FUN_446bb0(int);
    char FUN_446f30(int key, char v);
};

char Keys_446f30::FUN_446f30(int key, char v)
{
    int i = 0;
    for (int n = 4; n; n--, i++)
    {
        if (keys[row][i] == key)
        {
            FUN_446bb0(i);
            switch (key)
            {
            case 4:
                if (v == 1)
                    FUN_4249f0(0x40);
                break;
            case 8:
                if (v >= 0)
                    FUN_4249f0(0);
                break;
            case 0x10:
            case 0x20:
            case 0x4000:
            case 0x8000:
                FUN_4249f0(0x40);
                break;
            }
        }
    }
    return 1;
}
KEEP_METHOD(char, Keys_446f30, FUN_446f30, (int, char))

struct Racer_458a60
{
    char pad0[0x10];
    short w10;
    char pad12[4];
    unsigned char slot;
};
struct Lineup_458a60
{
    char pad0[0x16];
    unsigned char slot;
};
extern Racer_458a60 *g_7f1930_s;
extern Racer_458a60 *g_7f1884_s;
extern Lineup_458a60 *g_7f1888_s16;

void FUN_458a60()
{
    if (g_7df108)
        return;
    if (g_7f1930_s == g_7f1884_s)
    {
        if (g_7df198 <= 0)
            return;
        for (int i = 0; i < g_7df10b; i++)
        {
            Racer_458a60 *r = (Racer_458a60 *)FUN_42e030(i);
            if (r->w10 > 0)
            {
                unsigned char s = r->slot;
                if (s == i)
                {
                    g_7f1930_s = r;
                    g_7f1888_s16->slot = s;
                    g_7df198 = 0;
                }
            }
        }
        return;
    }
    unsigned char s = g_7f1930_s->slot;
    g_7f1888_s16->slot = s;
    g_7f1930_s = (Racer_458a60 *)FUN_42e030(s);
}
KEEP_FUNCTION(FUN_458a60)

void FUN_453090(Rec_452f00 *out, unsigned short a, unsigned short b, unsigned short c)
{
    if (a == 2 || a == 3)
    {
        *out = g_63960c_g->alt[a][c];
        return;
    }
    *out = g_63960c_g->grid[a][b][c];
}
KEEP_FUNCTION(FUN_453090)

struct Undo_8995a0
{
    int *p;
    int v;
};
extern Undo_8995a0 g_8995a0[];
extern int g_864ef8;
extern int g_864f00;
extern int g_864f14;
extern int g_8999b0;
void FUN_405890(int *);

// NONMATCHING: EXE unrolls the undo loop four times
void FUN_4052c0()
{
    FUN_405890(&g_864ef8);
    for (int i = g_864f14 - 1; i >= 0; i--)
        *g_8995a0[i].p = g_8995a0[i].v;
    g_864ef8 = 0;
    g_864f00 = 0;
    g_864f14 = 0;
    g_8999b0 = 1;
}
KEEP_FUNCTION(FUN_4052c0)

struct Voice_7763e0
{
    short a;
    unsigned short id;
    char pad4[0xc];
    Owned_437380 *obj;
};
extern Voice_7763e0 g_7763e0[577];
struct Bank_95a450
{
    void *data;
    void *stream;
    int f8;
    int pad[2];
};
extern Bank_95a450 g_95a450[];
extern char g_95b248;
void FUN_423bd0(void *);

// NONMATCHING: 3052 keeps 0xff in ebp
int FUN_42f290(int id)
{
    if (g_95b248)
    {
        Bank_95a450 *b = &g_95a450[id];
        if (b->data)
        {
            free(b->data);
            b->data = 0;
        }
        for (int i = 0; i < 577; i++)
        {
            if (g_7763e0[i].id == id)
            {
                if (g_7763e0[i].obj)
                    delete g_7763e0[i].obj;
                g_7763e0[i].obj = 0;
                g_7763e0[i].id = 0xff;
                g_7763e0[i].a = 0xff;
            }
        }
        if (b->stream)
            FUN_423bd0(b->stream);
        b->f8 = 0;
    }
    return 0;
}
KEEP_FUNCTION(FUN_42f290)

struct Stats_452fc0
{
    char pad0[0xd4c];
    Rec_452f00 grid[1];
};
struct Alt_452fc0
{
    char pad0[0x228c];
    Rec_452f00 alt[1];
};
extern Stats_452fc0 *g_63960c_h;

// NONMATCHING: destination kept in eax instead of ecx (as 452f00)
void FUN_452fc0(const Rec_452f00 *src, unsigned short a, unsigned short b, unsigned short c, unsigned short d,
                unsigned short e)
{
    Stats_452fc0 *s = g_63960c_h;
    Rec_452f00 *t;
    if (a == 2 || a == 3)
        t = &((Alt_452fc0 *)s)->alt[((a * 2 + b) * 2 + c) * 10 + e];
    else
        t = &s->grid[(((a * 2 + b) * 2 + c) * 5 + d) * 10 + e];
    *t = *src;
}
KEEP_FUNCTION(FUN_452fc0)

struct Names_438900
{
    char pad0[0x18];
    int count;

    void FUN_438900(char (*out)[16]);
};
extern char g_7c205c[8][16];

void Names_438900::FUN_438900(char (*out)[16])
{
    count = 0;
    for (int i = 0; i < 8; i++)
    {
        if (!strlen(g_7c205c[i]))
            break;
        count++;
    }
    int k;
    for (k = 0; k < count; k++)
        strcpy(out[k], g_7c205c[k]);
    for (k = count; k < 8; k++)
        out[k][0] = 0;
}
KEEP_METHOD(void, Names_438900, FUN_438900, (char (*)[16]))

struct Icon_6321e8
{
    int key;
    int id;
};
extern Icon_6321e8 g_6321e8[8];
struct Pos_59dc84
{
    float x;
    float y;
};
extern Pos_59dc84 g_59dc84[];

struct Sprite_446b20
{
    char data[0xa0];

    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
};

struct Keys_446b20
{
    char pad0[8];
    int keys[32][8];
    int row;
    Sprite_446b20 sprites[4];

    void FUN_446b20(int i);
};

void Keys_446b20::FUN_446b20(int i)
{
    Sprite_446b20 *s = &sprites[i];
    s->FUN_465250();
    int key = keys[row][i];
    if (key == -1)
        return;
    int j;
    for (j = 0; j < 8; j++)
    {
        if (key == g_6321e8[j].key)
            goto found;
    }
    return;
found:
    int id = g_6321e8[j].id;
    if (id == -1)
        return;
    s->FUN_465860(id, 0x19, 0x19, 0xe, 0, g_59dc84[i].x, g_59dc84[i].y, 1.0f, 1.0f, 1.0f, 0);
    s->FUN_465970();
}
KEEP_METHOD(void, Keys_446b20, FUN_446b20, (int))

char FUN_4b00d0();
char FUN_44b7b0(int);
extern unsigned int g_7d38e8;
struct Driver_4512c0
{
    char pad0[0x68];
    int f68;
};
struct CarRef_4512c0
{
    Driver_4512c0 *driver;
    char pad4[0x38];
};
extern CarRef_4512c0 g_799b38_d[];
struct Ctx_4512c0
{
    int index;
    char pad4[0x259];
    unsigned char flags;
};

// NONMATCHING: EXE hoists the table load above the flag store
void FUN_4512c0(Ctx_4512c0 *c)
{
    if (FUN_4b00d0())
        return;
    if (!(g_7d38e8 & 8) || (g_7d38e8 & 1))
        return;
    int k = FUN_44c940(g_799b38_d[c->index].driver->f68);
    if (!FUN_44b7b0(0) && (c->flags & 0xc))
    {
        int v = ((int *)&g_7d38e8)[46 + k]; // g_7d39a0[k], read through the flags block
        g_7d38e8 = (g_7d38e8 & ~8) | 1;
        if (v == 2)
        {
            if (c->flags & 8)
                FUN_451140(k, 1);
            else
                FUN_451140(k, 0);
        }
    }
}
KEEP_FUNCTION(FUN_4512c0)

extern FILE *g_95ad58;
extern long g_95a550;
extern char g_95a558[0x800];
extern int g_95b260;
extern int g_95a54c;

// NONMATCHING: register choice for the read count
char FUN_4304d0()
{
    fseek(g_95ad58, g_95a550, 0);
    int n = fread(g_95a558, 1, 0x800, g_95ad58);
    memset(g_95a558 + n, 0, 0x800 - n);
    g_95b260 = n;
    if (!n)
        return 0;
    g_95a54c = 0;
    for (;;)
    {
        char c = g_95a558[n - 1];
        if (c == ' ' || c == '\t' || c == '\n')
            break;
        n--;
    }
    g_95a550 += n;
    g_95b260 = n;
    return 1;
}
KEEP_FUNCTION(FUN_4304d0)

struct Grid_447360
{
    char pad0[0x28];
    char a[0x96];
    char pad[0x67];
    char b[0x52];
    char c[0x52];
    char d[10];
    char e[10];
    char f[0xc8];
    char g[0xc8];
    char pad36d;
    short h[0x42];

    void FUN_447360();
};

// NONMATCHING: 3052 turns the short fill loop into rep stos
void Grid_447360::FUN_447360()
{
    memset(a, 0xff, sizeof(a));
    memset(b, 6, sizeof(b));
    memset(c, 6, sizeof(c));
    memset(f, 6, sizeof(f));
    memset(g, 6, sizeof(g));
    char *p = d;
    memset(p, 0, 10);
    p = e;
    memset(p, 0, 10);
    short *q = h;
    for (int n = 0x42; n; n--)
        *q++ = 0x6666;
}
KEEP_METHOD(void, Grid_447360, FUN_447360, ())

struct Shader_404050
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5(const void *, const void *);
};
extern Shader_404050 *g_8606d4_s[];
extern char g_61e6b8[];

// NONMATCHING: array init and register choice differ
char FUN_404050(int i)
{
    int n = g_95aec4 - 1;
    if (i == n)
    {
        g_8606d4_s[i]->v5(g_61e6b8, 0);
        return 1;
    }
    if (i < 0 || i >= n)
        return 0;
    int st[7];
    int arr[16];
    for (int k = 0; k < 16; k++)
        arr[k] = 0;
    st[0] = 8;
    st[1] = 8;
    st[2] = 2;
    st[3] = 0;
    st[4] = 4;
    st[5] = 1;
    st[6] = 3;
    g_8606d4_s[i]->v5(arr, st);
    return 1;
}
KEEP_FUNCTION(FUN_404050)

struct Mode_7b11d8
{
    int id;
    int (*enter)();
};
extern Mode_7b11d8 g_7b11d8[0x53];

struct Menu_443420
{
    void FUN_446fc0();
    void FUN_446ea0(int);
};

struct Game_443420
{
    char pad0[0x220];
    signed char depth;
    char stackA[0x20];
    char stackB[0x20];
    char pad261[0x2bb];
    Menu_443420 menu;

    void FUN_442f50(int);
    int FUN_443420(int id);
};

int Game_443420::FUN_443420(int id)
{
    int i;
    for (i = 0; i < 0x53; i++)
    {
        if (g_7b11d8[i].id == id)
            break;
    }
    if (i == 0x53)
        return 0;
    if (depth < 0x20)
    {
        depth++;
        stackA[depth] = stackA[depth - 1];
        stackB[depth] = stackB[depth - 1];
        menu.FUN_446fc0();
    }
    menu.FUN_446ea0(id);
    FUN_442f50(id);
    return g_7b11d8[i].enter();
}
KEEP_METHOD(int, Game_443420, FUN_443420, (int))

extern int g_780218_p[];
extern int g_7801e8_a[];
extern int g_7801f8_a[];
extern int g_780100_a[];
extern int g_780110_a[];
extern int g_780120_a[];
extern int g_780170_a[];
extern int g_780228_a[];
extern int g_780140_a[];
extern int g_780130_a[];
extern int g_780194_a[];
extern int g_780150_a[];
extern int g_780160_a[];
extern int g_780208_a[];
extern char g_780190;
void FUN_43cc20(int v);

void FUN_43db00(int i)
{
    g_7801e8_a[i] = 0;
    g_7801f8_a[i] = 0;
    g_780100_a[i] = 0;
    g_780110_a[i] = 0;
    g_780120_a[i] = 0;
    g_780170_a[i] = 0;
    g_780228_a[i] = 0;
    g_780140_a[i] = 0;
    g_780130_a[i] = 0;
    g_780194_a[i] = 0;
    g_780150_a[i] = 0;
    g_780160_a[i] = 0;
    g_780208_a[i] = 0;
    if (g_780218_p[i])
    {
        free((void *)g_780218_p[i]);
        g_780218_p[i] = 0;
    }
    if (i == 0)
        g_780190 = 0;
    FUN_43cc20(i);
}
KEEP_FUNCTION(FUN_43db00)

// NONMATCHING: register choice in the index arithmetic
void FUN_453170(Rec_452f00 *out, unsigned short a, unsigned short b, unsigned short c, unsigned short d,
                unsigned short e)
{
    Rec_452f00 *t;
    if (a == 2 || a == 3)
        t = &((Alt_452fc0 *)g_63960c_h)->alt[((a * 2 + b) * 2 + c) * 10 + e];
    else
        t = &g_63960c_h->grid[(((a * 2 + b) * 2 + c) * 5 + d) * 10 + e];
    *out = *t;
}
KEEP_FUNCTION(FUN_453170)

struct Stats_403c70
{
    char pad0[0x3d0];
    int f3d0;
    int f3d4;
    int f3d8;
    int f3dc;
    char pad3e0[8];
    int f3e8;
    int f3ec;
    char pad3f0[8];
    int f3f8;
    int f3fc;
    int f400;

    int FUN_403c70(int which);
};

int Stats_403c70::FUN_403c70(int which)
{
    switch (which)
    {
    case 0:
        return f3ec;
    case 1:
        return f3e8;
    case 2:
        return f3d0;
    case 3:
        return f3d4;
    case 4:
        return f3f8;
    case 5:
        return f3fc;
    case 6:
        return f3d8;
    case 7:
        return f3dc;
    case 8:
        return f400;
    case 9:
        return 0x10;
    }
    return 0x10;
}
KEEP_METHOD(int, Stats_403c70, FUN_403c70, (int))

struct Mode_444f40
{
    virtual void v0();
    virtual char v1();
    int FUN_564c90();
};

struct Game_444f40
{
    char pad0[0x280];
    Mode_444f40 *stack[0x81];
    int depth;
    Mode_444f40 *mode;
    char started;
    char pad48d[3];
    Mode_444f40 *next;
    char queued;

    void FUN_441200(Mode_444f40 *);
    void FUN_4430b0();
    void FUN_444880(int);
    void FUN_444f40();
};

// NONMATCHING: EXE copies the depth to ecx before indexing
void Game_444f40::FUN_444f40()
{
    if (queued)
    {
        FUN_441200(next);
        next = 0;
        queued = 0;
        return;
    }
    if (started)
    {
        FUN_4430b0();
        return;
    }
    int d = depth;
    if (d > 1)
    {
        FUN_441200(stack[d]);
        depth--;
        if (!stack[depth]->v1())
            return;
    }
    FUN_444880(stack[depth]->FUN_564c90());
}
KEEP_METHOD(void, Game_444f40, FUN_444f40, ())

struct Keys_446a80
{
    char pad0;
    char flags[7];
    int keys[32][8];
    int row;
    Sprite_446b20 sprites[4];

    void FUN_446a80(int i);
};

void Keys_446a80::FUN_446a80(int i)
{
    Sprite_446b20 *s = &sprites[i];
    s->FUN_465250();
    int key = keys[row][i];
    if (key == -1)
        return;
    int j;
    for (j = 0; j < 8; j++)
    {
        if (key == g_6321e8[j].key)
            goto found;
    }
    return;
found:
    int id = g_6321e8[j].id;
    if (id == -1)
        return;
    s->FUN_465860(id, 0, 0x19, 0xe, 3, g_59dc84[i].x, g_59dc84[i].y, 1.0f, 1.0f, 1.0f, 0);
    s->FUN_465970();
    flags[i] = 0;
}
KEEP_METHOD(void, Keys_446a80, FUN_446a80, (int))

struct Range_447100
{
    int min;
    int max;
};

struct Input_447100
{
    char active;
    char pad1[3];
    int a[4];
    int b[7];
    int c[16];
    Range_447100 ranges[8];

    void FUN_447100();
};

void Input_447100::FUN_447100()
{
    active = 0;
    int *p = a;
    memset(p, 0, sizeof(a));
    p = b;
    memset(p, 0, sizeof(b));
    memset(c, 0, sizeof(c));
    for (int i = 0; i < 8; i++)
    {
        ranges[i].min = -32767;
        ranges[i].max = 32768;
    }
}
KEEP_METHOD(void, Input_447100, FUN_447100, ())

struct Bar_4462a0
{
    char pad0[8];
    int index;
    char padc[0xc];
    Sprite_446830 sprite;
    char pad19[0x9f];
    int id;
    int step;
    int base;

    void FUN_4462a0(int mode);
};

// NONMATCHING: EXE loads base into edx before adding
void Bar_4462a0::FUN_4462a0(int mode)
{
    int a;
    int b;
    int c;
    switch (mode)
    {
    case 0:
    {
        int o = step * index;
        a = o + 1;
        b = base + o;
        c = 1;
        break;
    }
    case 1:
        a = step * index + base;
        b = a;
        c = 0;
        break;
    default:
        a = index * step + base;
        b = (index + 1) * step;
        c = 3;
        break;
    }
    Sprite_446830 *s = &sprite;
    s->FUN_465860(id, a, b, 4, c, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    s->FUN_465970();
}
KEEP_METHOD(void, Bar_4462a0, FUN_4462a0, (int))

struct Item_453ee0
{
    unsigned short id;
    char pad2[0x242];
    int owner;
    unsigned short slot;
    char pad24a[2];
    int alt;
};
struct Key_453ee0
{
    int owner;
    unsigned short slot;
    unsigned short id;
};
extern int g_7d6890;

struct List_453ee0
{
    char pad0[0x14];
    int count;
    Item_453ee0 *list[16];

    Item_453ee0 *FUN_453ee0(const Key_453ee0 *k);
};

// NONMATCHING: register allocation of this/key
Item_453ee0 *List_453ee0::FUN_453ee0(const Key_453ee0 *k)
{
    unsigned short id = k->id;
    int i;
    if (id)
    {
        for (i = 0; i < count; i++)
        {
            if (list[i]->id == id)
                return list[i];
        }
    }
    for (i = 0; i < count; i++)
    {
        Item_453ee0 *it = list[i];
        int v;
        if (g_7d6890 && g_7d6890 == it->owner)
            v = it->alt;
        else
            v = it->owner;
        if (v == k->owner && it->slot == k->slot)
            return list[i];
    }
    return 0;
}
KEEP_METHOD(Item_453ee0 *, List_453ee0, FUN_453ee0, (const Key_453ee0 *))

struct Sprite_446cf0
{
    char pad0[8];
    int handle;
    char padc[0x94];

    void FUN_4659f0();
    int FUN_4652e0();
};

struct Keys_446cf0
{
    char state;
    char flags[7];
    int keys[32][8];
    int row;
    Sprite_446cf0 sprites[4];

    void FUN_446a80(int);
    void FUN_446b20(int);
    void FUN_446cf0();
};

// NONMATCHING: EXE keeps a separate flag pointer and a stack counter
void Keys_446cf0::FUN_446cf0()
{
    int i = 0;
    char *f = flags;
    Sprite_446cf0 *s = sprites;
    for (int n = 4; n; n--, i++, s++, f++)
    {
        int *k = &keys[row][i + 4];
        if (*k == 0x298 || *k == 0x297)
            *k = g_7d68bc ? 0x297 : 0x298;
        s->FUN_4659f0();
        if (state && (s->handle == -1 || s->FUN_4652e0()))
        {
            if (*f)
                FUN_446a80(i);
            else
                FUN_446b20(i);
        }
    }
}
KEEP_METHOD(void, Keys_446cf0, FUN_446cf0, ())

extern int *g_780160_c[];

void FUN_43d130(int idx, int which, float *r, float *g, float *b, float *a)
{
    unsigned char *c;
    if (idx == -1 || !(c = (unsigned char *)g_780160_c[which]))
    {
        *r = 1.0f;
        *g = 1.0f;
        *b = 1.0f;
        *a = 1.0f;
        return;
    }
    *r = c[idx * 4] * 0.00392156886f;
    *g = c[idx * 4 + 1] * 0.00392156886f;
    *b = c[idx * 4 + 2] * 0.00392156886f;
    *a = c[idx * 4 + 3] * 0.00392156886f;
}
KEEP_FUNCTION(FUN_43d130)

struct Car_44dbb0
{
    int f0;
    int f4;
    char pad8[0x30];
    int f38;
    char pad3c[8];
    int f44;
    char pad48[0x18];
    int f60;
};
struct Sound_5d4fd8
{
    int id;
    int pad[3];
};
extern Car_44dbb0 *g_7d30bc;
extern Car_44dbb0 *g_7d30c0;
extern Sound_5d4fd8 g_5d4fd8[];
int FUN_44c9a0();
int FUN_44c9c0();

int FUN_44dbb0(int k)
{
    Car_44dbb0 *a = g_7d30bc;
    Car_44dbb0 *b = g_7d30c0;
    switch (k)
    {
    case 0:
        return a->f4;
    case 1:
        if (g_780258)
            return b->f4;
        return b->f4;
    case 2:
        return a->f38;
    case 3:
        return b->f38;
    case 6:
        return a->f60;
    case 7:
        return b->f60;
    case 10:
        return a->f44;
    case 11:
        return a->f0;
    case 12:
        return g_5d4fd8[FUN_44c9a0()].id;
    case 13:
        return g_5d4fd8[FUN_44c9c0()].id;
    }
    return 0;
}
KEEP_FUNCTION(FUN_44dbb0)

struct Scene_435ff0
{
    char pad0[0x14];
    int f14;
    Res_525f80 *a18;
    Res_525f80 *a1c;
    Res_525f80 *a20;
    Res_525f80 *a24;
    Res_525f80 *a28;
    Res_525f80 *a2c;
    Owned_437380 *a30;
    char pad34[0x358];
    int f38c;
    int f390;
    char b394;
    char b395;
    char b396;

    void FUN_48f900();
    void FUN_435ff0();
};

void Scene_435ff0::FUN_435ff0()
{
    b395 = 0;
    b394 = 0;
    b396 = 0;
    f38c = 0;
    f390 = 0;
    if (a24)
    {
        a24->FUN_525f80();
        a24 = 0;
    }
    if (a28)
    {
        a28->FUN_525f80();
        a28 = 0;
    }
    if (a2c)
    {
        a2c->FUN_525f80();
        a2c = 0;
    }
    if (a18)
    {
        a18->FUN_525f80();
        a18 = 0;
    }
    if (a1c)
    {
        a1c->FUN_525f80();
        a1c = 0;
    }
    if (a20)
    {
        a20->FUN_525f80();
        a20 = 0;
    }
    if (a30)
    {
        delete a30;
        a30 = 0;
    }
    f14 = 9;
    FUN_48f900();
}
KEEP_METHOD(void, Scene_435ff0, FUN_435ff0, ())

struct Sprite_446bb0
{
    char pad0[8];
    int handle;
    char padc[0x94];

    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
};

struct Keys_446bb0
{
    char pad0[8];
    int keys[32][8];
    int row;
    Sprite_446bb0 sprites[4];

    void FUN_446bb0(int i);
    void FUN_446c50(int i);
};

void Keys_446bb0::FUN_446bb0(int i)
{
    if (sprites[i].handle == -1)
        return;
    Sprite_446bb0 *s = &sprites[i];
    s->FUN_465250();
    int key = keys[row][i];
    if (key == -1)
        return;
    int j;
    for (j = 0; j < 8; j++)
    {
        if (key == g_6321e8[j].key)
            goto found;
    }
    return;
found:
    int id = g_6321e8[j].id;
    if (id == -1)
        return;
    s->FUN_465860(id, 0x19, 0x32, 0xe, 1, g_59dc84[i].x, g_59dc84[i].y, 1.0f, 1.0f, 1.0f, 0);
    s->FUN_465970();
}
KEEP_METHOD(void, Keys_446bb0, FUN_446bb0, (int))

void Keys_446bb0::FUN_446c50(int i)
{
    if (sprites[i].handle == -1)
        return;
    Sprite_446bb0 *s = &sprites[i];
    s->FUN_465250();
    int key = keys[row][i];
    if (key == -1)
        return;
    int j;
    for (j = 0; j < 8; j++)
    {
        if (key == g_6321e8[j].key)
            goto found;
    }
    return;
found:
    int id = g_6321e8[j].id;
    if (id == -1)
        return;
    s->FUN_465860(id, 0x19, 0, 0xe, 3, g_59dc84[i].x, g_59dc84[i].y, 1.0f, 1.0f, -1.0f, 0);
    s->FUN_465970();
}
KEEP_METHOD(void, Keys_446bb0, FUN_446c50, (int))

struct Car_44c220
{
    char pad0[0xc];
    int fc;
    char pad10[8];
    int f18;
    int f1c;
    int f20;
    int f24;
    int f28;
    int f2c;
    int f30;
    int f34;
    char pad38[0x2c];
    int f64;
    int f68;
    int f6c;
};
extern Car_44c220 *g_7d30bc_q;
extern Car_44c220 *g_7d30c0_q;

int FUN_44c220(int k)
{
    Car_44c220 *a = g_7d30bc_q;
    Car_44c220 *b = g_7d30c0_q;
    switch (k)
    {
    case 0:
        return a->fc;
    case 1:
        return b->fc;
    case 2:
        return b->f18;
    case 3:
        return b->f1c;
    case 4:
        return a->f20;
    case 5:
        return a->f24;
    case 6:
        return a->f28;
    case 7:
        return a->f2c;
    case 8:
        return a->f30;
    case 9:
        return b->f30;
    case 10:
        return a->f34;
    case 11:
        return b->f34;
    case 12:
        return a->f64;
    case 13:
        return a->f68;
    case 14:
        return b->f68;
    case 15:
        return a->f6c;
    }
    return 0;
}
KEEP_FUNCTION(FUN_44c220)

struct Game_440f70
{
    char pad0[0x261];
    char b261;
    char b262;
    char pad263;
    float f264;
    float f268;
    float f26c;
    float f270;
    float f274;
    float f278;
    int f27c;
    int f280;

    void FUN_440f70(char mode, int v, int unused);
};

void Game_440f70::FUN_440f70(char mode, int v, int unused)
{
    f268 = 1.0f;
    f264 = 1.0f;
    f274 = 1.0f;
    f270 = 1.0f;
    f280 = v;
    f26c = 3.0f;
    f278 = 0.75f;
    f27c = 0;
    b261 = mode;
    b262 = 0;
    if (!mode)
    {
        FUN_4c50f0(3.0f);
        FUN_4c5100(0.75f);
        return;
    }
    FUN_4c50f0(1.0f);
    FUN_4c5100(1.0f);
}
KEEP_METHOD(void, Game_440f70, FUN_440f70, (char, int, int))

float FUN_4494d0(float a, float b, float t)
{
    float d = a - b;
    if (d > 3.14159274f)
        a -= 6.28318548f;
    else if (-3.14159274f > d)
        a += 6.28318548f;
    float r = (1.0f - t) * a + b * t;
    while (r > 3.14159274f)
        r -= 6.28318548f;
    while (-3.14159274f > r)
        r += 6.28318548f;
    return r;
}
KEEP_FUNCTION(FUN_4494d0)

struct Car_4404e0
{
    char pad0[0xc];
    int fc;
    int f10;
    int f14;
    int f18;
    int f1c;
    int f20;
    char pad24[0x18];
};
extern Car_4404e0 g_799b30_s[];
extern int g_59c1c0;
extern int g_59c1c4;
extern int g_59c1c8;
extern int g_59c1d0;
struct Grid_59981c
{
    int x;
    char pad[0x14];
};
extern Grid_59981c g_59981c[];
void FUN_49fa80(int, int, int, int, int);
void FUN_4ad1a0_i(int, int, int, int);

// NONMATCHING: EXE routes 0x4081 through eax
void FUN_4404e0(int arg)
{
    for (char k = 0; k < 4; k++)
    {
        int slot = k + 8;
        g_79fb48[slot] = (g_79fb48[slot] & 0xe7) | 1;
        Car_4404e0 *c = &g_799b30_s[slot];
        c->f10 = g_59c1c0;
        c->f14 = g_59c1c4;
        c->f18 = g_59c1c8;
        c->f20 = g_59c1d0;
        c->f1c = 0;
        c->fc = g_59981c[slot].x;
        if (k == 0)
            FUN_49fa80(8, 0, arg, 0, 0x4081);
        else
            FUN_4ad1a0_i(slot, (unsigned char)(k + 1), 0, 0);
    }
}
KEEP_FUNCTION(FUN_4404e0)

extern signed char g_65a7a4[15];
extern char g_65a7b8[];

struct Config_434eb0
{
    int f0;
    int f4;
    char pad8[0xc];
    int v[13];
    char name[0x10];

    void FUN_434eb0();
};

void Config_434eb0::FUN_434eb0()
{
    v[0] = g_65a7a4[0];
    v[1] = g_65a7a4[1];
    v[2] = g_65a7a4[2];
    v[3] = g_65a7a4[3];
    v[4] = g_65a7a4[4];
    v[5] = g_65a7a4[5];
    v[6] = g_65a7a4[6];
    v[7] = g_65a7a4[7];
    v[8] = g_65a7a4[8];
    v[9] = g_65a7a4[9];
    v[10] = g_65a7a4[10];
    v[11] = g_65a7a4[11];
    v[12] = g_65a7a4[12];
    f0 = g_65a7a4[13];
    f4 = g_65a7a4[14];
    strncpy(name, g_65a7b8, 0x10);
}
KEEP_METHOD(void, Config_434eb0, FUN_434eb0, ())

struct Rect_430310
{
    int x, y, w, h;
};
struct Window_430310
{
    virtual void v0();
    virtual void v1();
    void FUN_48eee0(Rect_430310 r);
    void FUN_48e530(float, float);
    void FUN_48ef30(int);
};
struct Text_48d0c0
{
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
};
extern char g_6255d5[];

struct Menu_430310
{
    char pad0[0x38];
    List_48e440 s38;
    char pad44[0x48c];
    int f4d0;
    Window_430310 w4d4;
    char pad4d8[0x488];
    Text_48d0c0 s960;
    char pad961[0x12a4];
    char b1c05;

    char FUN_430310();
};

// NONMATCHING: EXE loads the vptr before the field store
char Menu_430310::FUN_430310()
{
    Window_430310 *w = &w4d4;
    f4d0 = 0;
    w->v1();
    Rect_430310 r;
    r.x = 150;
    r.y = 200;
    r.w = 490;
    b1c05 = 1;
    r.h = 300;
    w->FUN_48eee0(r);
    w->FUN_48e530(150.0f, 200.0f);
    w->FUN_48ef30(-1);
    s960.FUN_48d0c0(g_6255d5, g_6255d5, 0, 100.0f, 150.0f, 440.0f, 180.0f, 0x11, 0);
    s38.FUN_48e440();
    return 1;
}
KEEP_METHOD(char, Menu_430310, FUN_430310, ())

struct Buf_434b10
{
    int pad0;
    void *data;
    int f8;
    int fc;
};
struct Res_52aef0
{
    void *FUN_52aef0(int);
};
struct Pool_526810
{
    Res_52aef0 *FUN_526810();
};
struct Mgr_434b10
{
    char pad0[0x8c];
    Pool_526810 *pool;
    char pad90[0x10];
    Res_52aef0 *res;
};
extern Mgr_434b10 *g_98a6fc_m;

struct Scene_434b10
{
    int pad0;
    Flag_48f8e0 flag;
    char pad8[0x3d0];
    void *f3d8;
    Buf_434b10 *f3dc;
    char pad3e0[0x12d0];
    int f16b0;
    char pad16b4[0x19];
    char b16cd;
    char pad16ce[0xe];
    int f16dc;

    void FUN_434b10(char keep);
};

void Scene_434b10::FUN_434b10(char keep)
{
    if (f3d8)
        return;
    Buf_434b10 *b = f3dc;
    f16b0 = 0;
    b16cd = keep;
    if (b)
    {
        FUN_523200((int)b->data);
        b->data = 0;
        b->fc = 0;
        b->f8 = 0;
    }
    f16dc = 0;
    if (!g_98a6fc_m->res)
        g_98a6fc_m->res = g_98a6fc_m->pool->FUN_526810();
    if (!f3d8)
        f3d8 = g_98a6fc_m->res->FUN_52aef0(0);
    if (!b16cd)
    {
        Flag_48f8e0 *f = &flag;
        f->FUN_48f8e0();
        f->on = 1;
    }
}
KEEP_METHOD(void, Scene_434b10, FUN_434b10, (char))

struct Mode_4442a0
{
    int FUN_48f4e0();
};

struct Overlay_441410
{
    void FUN_441410(int);
};

struct Game_4442a0
{
    char pad0[0x280];
    Mode_4442a0 *stack[0x81];
    int depth;
    Mode_4442a0 *mode;
    char started;
    char pad48d[3];
    Mode_4442a0 *next;
    char queued;
    char pad495[3];
    Mode_4442a0 *overlay;

    void FUN_443fa0(int);
    void FUN_441200(Mode_4442a0 *);
    int FUN_4442a0(int which, int unused);
};

int Game_4442a0::FUN_4442a0(int which, int unused)
{
    switch (which)
    {
    case 0:
        FUN_443fa0(stack[depth]->FUN_48f4e0());
        break;
    case 1:
        FUN_443fa0(mode->FUN_48f4e0());
        break;
    case 2:
        FUN_443fa0(next->FUN_48f4e0());
        break;
    case 3:
    {
        Mode_4442a0 **o = &overlay;
        FUN_443fa0((*o)->FUN_48f4e0());
        FUN_441200(*o);
        ((Overlay_441410 *)o)->FUN_441410(0);
        break;
    }
    }
    return 0;
}
KEEP_METHOD(int, Game_4442a0, FUN_4442a0, (int, int))

struct Vec3_43d390
{
    float x, y, z;
};
extern Vec3_43d390 *g_780120_v[];
void FUN_40ef10_v(Vec3_43d390 *, const Vec3_43d390 *);
void FUN_40ef00(Vec3_43d390 *);
void FUN_40a820_w(Vec3_43d390 *out, const Vec3_43d390 *v);

void FUN_43d390(int i, int bone, Vec3_43d390 *out)
{
    Vec3_43d390 *t = g_780120_v[bone];
    if (!t)
    {
        out->z = 0.0f;
        out->x = 0.0f;
        out->y = 1.0f;
        return;
    }
    Vec3_43d390 sum;
    sum.z = 0.0f;
    sum.y = 0.0f;
    sum.x = 0.0f;
    Vec3_43d390 *v = &t[i * 4];
    for (int n = 4; n; n--, v++)
        FUN_40ef10_v(&sum, v);
    FUN_40ef00(&sum);
    FUN_409ef0();
    FUN_40a170(FUN_44bed0(bone));
    FUN_40a820_w(out, &sum);
    FUN_40a010();
}
KEEP_FUNCTION(FUN_43d390)

struct Writer_4137f0
{
    char pad0[0xc];
    void *mmio;
    char pad10[0x28];
    unsigned int flags;
    char pad3c[0x18];
    char *next;
    int pad58;
    char *end;
    char pad60[0x24];
    int read_only;

    long FUN_4137f0(unsigned int n, const char *src, unsigned int *out);
};
extern "C" __declspec(dllimport) unsigned int __stdcall mmioAdvance(void *, void *, unsigned int);

long Writer_4137f0::FUN_4137f0(unsigned int n, const char *src, unsigned int *out)
{
    if (read_only)
        return 0x80004001;
    if (!mmio)
        return 0x800401f0;
    if (!out || !src)
        return 0x80070057;
    *out = 0;
    for (unsigned int i = 0; i < n; i++)
    {
        if (next == end)
        {
            flags |= 0x10000000;
            if (mmioAdvance(mmio, &flags, 1))
                return 0x80004005;
        }
        *next = src[i];
        next++;
        (*out)++;
    }
    return 0;
}
KEEP_METHOD(long, Writer_4137f0, FUN_4137f0, (unsigned int, const char *, unsigned int *))

struct Chunk_4133b0
{
    unsigned int id;
    unsigned int size;
    unsigned int type;
    unsigned int offset;
    unsigned int flags;
};
extern "C" __declspec(dllimport) long __stdcall mmioSeek(void *, long, int);
extern "C" __declspec(dllimport) unsigned int __stdcall mmioDescend(void *, Chunk_4133b0 *, const Chunk_4133b0 *, unsigned int);
extern "C" __declspec(dllimport) unsigned int __stdcall mmioCreateChunk(void *, Chunk_4133b0 *, unsigned int);
extern "C" __declspec(dllimport) unsigned int __stdcall mmioGetInfo(void *, void *, unsigned int);

struct Wave_4133b0
{
    char pad0[0xc];
    void *mmio;
    Chunk_4133b0 data;
    Chunk_4133b0 riff;
    char pad38[0x48];
    int mode;
    int read_only;
    int f88;
    int f8c;

    long FUN_4133b0();
};

// NONMATCHING: EXE shares the push of 0 between both mmio paths
long Wave_4133b0::FUN_4133b0()
{
    if (read_only)
    {
        f8c = f88;
        return 0;
    }
    if (!mmio)
        return 0x800401f0;
    if (mode == 1)
    {
        if (mmioSeek(mmio, riff.offset + 4, 0) == -1)
            return 0x80004005;
        data.id = 0x61746164;
        if (mmioDescend(mmio, &data, &riff, 0x10))
            return 0x80004005;
        return 0;
    }
    data.id = 0x61746164;
    data.size = 0;
    if (mmioCreateChunk(mmio, &data, 0))
        return 0x80004005;
    if (mmioGetInfo(mmio, (char *)this + 0x38, 0))
        return 0x80004005;
    return 0;
}
KEEP_METHOD(long, Wave_4133b0, FUN_4133b0, ())

struct Load_4488a0
{
    char pad0[0x14];
    int state;
    char pad18[0x30];
};
extern Load_4488a0 g_7c2800_s[];
extern int g_7cc1d8;
int FUN_448850(int);
void FUN_42e0b0();
void FUN_42e0d0(int, int);
extern int g_633de4;
extern int g_633558[];

int FUN_4488a0()
{
    if (!g_7cc1d8)
        return 0;
    if (g_633de4 != -1)
    {
        if (FUN_448850(g_633de4))
            return 1;
        g_633de4 = -1;
    }
    int i;
    for (i = 0; i < 0x223; i++)
    {
        if (g_7c2800_s[i].state != 7)
            goto found;
    }
    g_7cc1d8 = 0;
    return 0;
found:
    Load_4488a0 *e = &g_7c2800_s[i];
    switch (e->state)
    {
    case 0:
        FUN_42e0b0();
        e->state = 1;
    case 1:
        FUN_42e0d0(g_633558[i], i);
        break;
    }
    g_633de4 = i;
    return 1;
}
KEEP_FUNCTION(FUN_4488a0)

struct List_435d60
{
    int pad0;
    char b4;
    char pad5[7];
    int fc;

    void FUN_453c10(void *);
    void FUN_453c40();
    void FUN_435d60();
};
extern char g_98ab70[];
extern char g_98ab00[];
extern char g_98aae0[];
extern char g_988ed4[];
extern char g_988efc[];
extern char g_988f1c[];
extern char g_988f40[];
extern char g_98a708[];
extern char g_98aaa0[];
extern char g_98a628[];
extern char g_830bec[];
extern List_435d60 *g_7d68b0_l;
extern char g_7d68bd;

void List_435d60::FUN_435d60()
{
    if (!fc)
    {
        FUN_453c10(g_98ab70);
        FUN_453c10(g_98ab00);
        FUN_453c10(g_98aae0);
        FUN_453c10(g_988ed4);
        FUN_453c10(g_988efc);
        FUN_453c10(g_988f1c);
        FUN_453c10(g_988f40);
        FUN_453c10(g_98a708);
        FUN_453c10(g_98aaa0);
        FUN_453c10(g_98a628);
        FUN_453c10(g_830bec);
    }
    if (!g_7d68b0_l)
        g_7d68b0_l = this;
    b4 = 0;
    g_7d68bd = 0;
    FUN_453c40();
}
KEEP_METHOD(void, List_435d60, FUN_435d60, ())

extern int g_7d2618_z[27];
extern int g_7d2614;
void FUN_42cfa0();

void FUN_448ce0()
{
    g_7d2618_z[0] = 0;
    g_7d2618_z[1] = 0;
    g_7d2618_z[2] = 0;
    g_7d2618_z[3] = 0;
    g_7d2618_z[4] = 0;
    g_7d2618_z[5] = 0;
    g_7d2618_z[6] = 0;
    g_7d2618_z[7] = 0;
    g_7d2618_z[8] = 0;
    g_7d2618_z[9] = 0;
    g_7d2618_z[10] = 0;
    g_7d2618_z[11] = 0;
    g_7d2618_z[12] = 0;
    g_7d2618_z[13] = 0;
    g_7d2618_z[14] = 0;
    g_7d2618_z[15] = 0;
    g_7d2618_z[16] = 0;
    g_7d2618_z[17] = 0;
    g_7d2618_z[18] = 0;
    g_7d2618_z[19] = 0;
    g_7d2618_z[20] = 0;
    g_7d2618_z[21] = 0;
    g_7d2618_z[22] = 0;
    g_7d2618_z[23] = 0;
    g_7d2618_z[24] = 0;
    g_7d2618_z[25] = 0;
    g_7d2618_z[26] = 0;
    FUN_42cfa0();
    g_7d2614 = 0;
}
KEEP_FUNCTION(FUN_448ce0)

int FUN_448da0();
extern int g_897d30;
extern int g_897d34;
extern int g_897d38;
extern int g_897d3c;
extern int g_897d40;
extern int g_897d44;
extern int g_897d48;
extern int g_897d4c;
extern int g_897d50;
extern int g_897d54;
extern int g_897d58;
extern int g_897d5c;

// NONMATCHING: 3052 shares 0/1 constants in other registers
void FUN_404540()
{
    int m = FUN_448da0();
    g_897d34 = 0;
    g_897d3c = 0x80;
    g_897d58 = 0;
    g_897d50 = 0;
    g_897d54 = 8;
    switch (m)
    {
    case 0:
        g_897d30 = 1;
        g_897d40 = 1;
        g_897d44 = 15;
        g_897d38 = 0;
        g_897d5c = 15;
        g_897d4c = 1;
        g_897d48 = 1;
        break;
    default:
        g_897d4c = 1;
        g_897d40 = 1;
        g_897d30 = 1;
        if (m == 2)
        {
            g_897d44 = 0;
            g_897d38 = 0;
            g_897d48 = 0;
            g_897d5c = 0;
        }
        else
        {
            g_897d44 = 15;
            g_897d38 = 1;
            g_897d5c = 7;
            g_897d48 = 1;
        }
        break;
    }
}
KEEP_FUNCTION(FUN_404540)

struct Game_4450a0
{
    char pad0[0x280];
    Mode_4442a0 *stack[0x81];
    int depth;
    Mode_4442a0 *mode;
    char started;
    char pad48d[3];
    Mode_4442a0 *next;
    char queued;
    char pad495[3];
    Mode_4442a0 *overlay;

    void FUN_444fe0(int);
    void FUN_441200(Mode_4442a0 *);
    int FUN_4450a0(int which, int unused);
};

int Game_4450a0::FUN_4450a0(int which, int unused)
{
    switch (which)
    {
    case 0:
        FUN_444fe0(stack[depth]->FUN_48f4e0());
        break;
    case 1:
        FUN_444fe0(mode->FUN_48f4e0());
        break;
    case 2:
        FUN_444fe0(next->FUN_48f4e0());
        break;
    case 3:
    {
        Mode_4442a0 **o = &overlay;
        int id = (*o)->FUN_48f4e0();
        FUN_441200(*o);
        ((Overlay_441410 *)o)->FUN_441410(0);
        FUN_444fe0(id);
        break;
    }
    }
    return 0;
}
KEEP_METHOD(int, Game_4450a0, FUN_4450a0, (int, int))

extern int g_9563e8_m[32];
extern int g_9560c0_m;

void FUN_424880()
{
    g_9563e8_m[0] = -1;
    g_9563e8_m[1] = -1;
    g_9563e8_m[2] = -1;
    g_9563e8_m[3] = -1;
    g_9563e8_m[4] = -1;
    g_9563e8_m[5] = -1;
    g_9563e8_m[6] = -1;
    g_9563e8_m[7] = -1;
    g_9563e8_m[8] = -1;
    g_9563e8_m[9] = -1;
    g_9563e8_m[10] = -1;
    g_9563e8_m[11] = -1;
    g_9563e8_m[12] = -1;
    g_9563e8_m[13] = -1;
    g_9563e8_m[14] = -1;
    g_9563e8_m[15] = -1;
    g_9563e8_m[16] = -1;
    g_9563e8_m[17] = -1;
    g_9563e8_m[18] = -1;
    g_9563e8_m[19] = -1;
    g_9563e8_m[20] = -1;
    g_9563e8_m[21] = -1;
    g_9563e8_m[22] = -1;
    g_9563e8_m[23] = -1;
    g_9563e8_m[24] = -1;
    g_9563e8_m[25] = -1;
    g_9563e8_m[26] = -1;
    g_9563e8_m[27] = -1;
    g_9563e8_m[28] = -1;
    g_9563e8_m[29] = -1;
    g_9563e8_m[30] = -1;
    g_956124 = 0;
    g_9560c0_m = 31;
    g_9563e8_m[31] = -1;
}
KEEP_FUNCTION(FUN_424880)

struct Game_444470
{
    char pad0[0x488];
    Player_564c90 *mode;
    char started;
};
Game_444470 *FUN_4035f0_h();
int FUN_4872e0();
char FUN_4999c0_c();
int FUN_450240();
unsigned int FUN_4536f0(unsigned int);

struct Menu_444470
{
    char pad0[0x218];
    int f218;
    char pad21c[0x26c];
    Player_564c90 *mode;
    char pad48c[0x90];
    Keys_446f30 keys;

    char FUN_443060();
    void FUN_443fa0(int);
    void FUN_444470();
};

void Menu_444470::FUN_444470()
{
    if (g_78026c != 16 || FUN_4872e0())
        return;
    Game_444470 *g = FUN_4035f0_h();
    if (g->mode && g->started && g->mode->FUN_564c90() == 0x1b)
        return;
    if (FUN_443060() || FUN_4999c0_c() || FUN_450240() == 7 || FUN_450240() == 6 || FUN_450240() ||
        !FUN_4536f0(1))
        return;
    if (f218 == 2)
        keys.FUN_446f30(1, 1);
    if (mode && mode->FUN_564c90() == 0x2c)
        return;
    FUN_443fa0(0x2c);
}
KEEP_METHOD(void, Menu_444470, FUN_444470, ())

extern char g_95b248;
void FUN_4279c0();
void FUN_424880();
void FUN_424a00();
void FUN_427320();
extern int g_955ae0[0x66];
extern int g_955c78;
extern int g_956140;
extern int g_956144;
extern int g_95610c;
extern int g_9560c4;
extern int g_9560cc_i;
extern int g_955c9c;
extern int g_9560c8;
extern int g_955c7c;
extern int g_95b208;
extern int g_95b20c;
extern int g_956114;
extern int g_956118;
extern int g_95611c;
extern int g_956120;

void FUN_424650()
{
    if (!g_95b248)
        return;
    FUN_4279c0();
    for (int i = 0; i < 0x66; i++)
        g_955ae0[i] = 0x7fff;
    g_955c78 = 0;
    g_956140 = 0x57;
    FUN_424880();
    FUN_424a00();
    g_956144 = -1;
    g_95610c = 0;
    g_9560c4 = 0;
    g_9560cc_i = 0x3db851ec;
    g_955c9c = 0x46;
    g_9560c8 = 0;
    g_955c7c = 1;
    FUN_427630();
    FUN_427320();
    g_95b208 = 0;
    g_95b20c = 0;
    g_956114 = 0;
    g_956118 = 0;
    g_95611c = 0;
    g_956120 = 0;
}
KEEP_FUNCTION(FUN_424650)

struct Mat_44b900
{
    int m[16];
};
extern Mat_44b900 g_7d2da0_x;
extern Mat_44b900 g_7d3130;
extern char g_7d3190[];
extern char g_7d3124[];
extern char g_636048[];
extern char g_636060[];
extern float g_636054;
extern float g_636058;
extern float g_63605c;
extern float g_63606c;
extern float g_636070;
extern float g_636074;
extern int g_7d2e80;
void FUN_409f90_c(void *);
void FUN_40a2d0_c(const void *);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
void FUN_40a0d0_x(Mat_44b900 *);
void FUN_449640(void *, Mat_44b900 *);

void FUN_44b900(int mode)
{
    if (g_7d2e80 <= 7)
        return;
    g_7d3130 = g_7d2da0_x;
    FUN_409f90_c(g_7d3190);
    switch (mode)
    {
    case 0:
        FUN_40a2d0_c(g_636048);
        FUN_40a410(g_636058);
        FUN_40a3e0(g_636054);
        FUN_40a440(g_63605c);
        break;
    case 1:
        FUN_40a2d0_c(g_636060);
        FUN_40a410(g_636070);
        FUN_40a3e0(g_63606c);
        FUN_40a440(g_636074);
        break;
    }
    FUN_40a0d0_x(&g_7d2da0_x);
    FUN_449640(g_7d3124, &g_7d2da0_x);
    FUN_40a010();
}
KEEP_FUNCTION(FUN_44b900)

char Stats_4024c0_set(Stats_4024c0 *s, int which, int v);

struct StatsW_402550
{
    char pad0[0x70];
    int f70;
    int f74;
    int f78;
    int f7c;
    char pad80[8];
    int f88;
    int f8c;
    char pad90[8];
    int f98;
    int f9c;
    int fa0;

    char FUN_402550(int which, int v);
};

char StatsW_402550::FUN_402550(int which, int v)
{
    switch (which)
    {
    case 0:
        f8c = v;
        return 1;
    case 1:
        f88 = v;
        return 1;
    case 2:
        f70 = v;
        return 1;
    case 3:
        f74 = v;
        return 1;
    case 4:
        f98 = v;
        return 1;
    case 5:
        f9c = v;
        return 1;
    case 6:
        f78 = v;
        return 1;
    case 7:
        f7c = v;
        return 1;
    case 8:
        fa0 = v;
        return 1;
    }
    return 0;
}
KEEP_METHOD(char, StatsW_402550, FUN_402550, (int, int))

struct Block_440a60
{
    void *data;
    int kind;
};
struct Ctx_440a60
{
    int f0;
    int pad4;
    void *f8;
    char padc[0x18];
    Block_440a60 *f24;
};
extern Ctx_440a60 *g_7a01d0_k;
void FUN_440d90(int);
void FUN_49a650_b(Block_440a60 *);

float *FUN_440a60(int size, int kind)
{
    FUN_440d90(g_7a01d0_k->f0);
    if (kind == 2 || kind == 3)
        FUN_440d10(1);
    else
        FUN_440d10(0);
    if (kind == 7 || kind == 1 || kind == 5 || kind == 4 || kind == 9 || kind == 3)
        FUN_440d50(1);
    else
        FUN_440d50(0);
    char *p = (char *)malloc(size + 8);
    Block_440a60 *b = (Block_440a60 *)(p + size);
    b->kind = kind;
    b->data = p;
    g_7a01d0_k->f24 = b;
    FUN_440d30();
    FUN_440d70();
    FUN_49a650_b(g_7a01d0_k->f24);
    FUN_49a650_b(g_7a01d0_k->f24);
    FUN_440d90(0);
    void *d = g_7a01d0_k->f24->data;
    g_7a01d0_k->f8 = d;
    return (float *)d;
}
KEEP_FUNCTION(FUN_440a60)

extern char *g_7b17f0_p;
extern int g_7b17f8;
struct Car_7c23e0
{
    int v[0x103];
};
extern Car_7c23e0 g_7c23e0_c;
extern const float g_62813c;
void FUN_42efa0(int);
void FUN_42fc90(float);

void FUN_448520(int idx)
{
    g_7b17f8 = idx;
    if (g_7b17f0_p && idx != -1)
    {
        g_7c23e0_c = *(Car_7c23e0 *)(g_7b17f0_p + idx * 0x40c);
        int v = g_7c23e0_c.v[0x35];
        if (v > 10 || v < 0)
        {
            v = 0;
            g_7c23e0_c.v[0x35] = 0;
        }
        FUN_42efa0((int)(v * g_62813c * 128.0f));
        v = g_7c23e0_c.v[0x34];
        if (v > 10 || v < 0)
        {
            v = 0;
            g_7c23e0_c.v[0x34] = 0;
        }
        FUN_42fc90(v * g_62813c);
        FUN_49a650_i(((signed char *)&g_7c23e0_c)[0xeb]);
        FUN_49a650_i(((signed char *)&g_7c23e0_c)[0xea]);
    }
}
KEEP_FUNCTION(FUN_448520)

int FUN_4168d0(int idx, int a, int b);

int FUN_4169d0(int a, int b, int on, int k4, unsigned char k5, unsigned char k6, unsigned char k7, int k8,
               unsigned char k9)
{
    int idx;
    if (on)
    {
        idx = ((((k4 == 0) * 2 + k5) * 2 + k6) * 20 + k9) * 2 + k7 + 0x54;
        if (k8)
            return FUN_4168d0(idx + 10, a, b);
    }
    else
        idx = k9;
    return FUN_4168d0(idx, a, b);
}
KEEP_FUNCTION(FUN_4169d0)

extern int g_7d34a8;
int FUN_44fb60();

void FUN_44fce0(int v)
{
    if (FUN_44fb60())
        g_7d34c0 = v;
}
KEEP_FUNCTION(FUN_44fce0)

void FUN_44fcc0(int v)
{
    if (FUN_44fb60())
    {
        g_7d34c4 = v;
        g_7d34a8 = 0;
    }
}
KEEP_FUNCTION(FUN_44fcc0)

struct Move_51f580 : Fade_445e60
{
    int f28;
    int f2c;
    char f30;
    char f31;

    void FUN_51f580(float x, float y, int a, int b);
};

void Move_51f580::FUN_51f580(float x, float y, int a, int b)
{
    FUN_445e60(x, y, 0.0f);
    f28 = a;
    f2c = b;
    f31 = 0;
    f30 = 1;
}
KEEP_METHOD(void, Move_51f580, FUN_51f580, (float, float, int, int))

struct Car_464d20
{
    char pad0[4];
    unsigned flags;
    char pad8[0x54];
    int f5c;
    char pad60[8];
    int key;
    char pad6c[0x158];
    float f1c4;
    char pad1c8[0x30];
    float speed;
    char pad1fc[0xf4];
    unsigned f2f0;
    char pad2f4[0xae0];
    int target;
};
struct SlotArg_799b38
{
    Car_464d20 *car;
    char pad[0x38];
};
extern Car_464d20 *g_799d18_q;
extern SlotArg_799b38 g_799b38_q[];
extern float g_7f1c38;
extern float g_7f1c40;
extern int g_7f8b34;
extern int g_7f2428;
extern void (*g_7f2528)();
extern int g_7f23c4;
extern int g_7f1c80;
extern int g_7f1cac;
extern int g_7f8b30;
extern int g_7f2520;
extern float g_7f251c;
extern float g_7f2518;
extern float g_7f24e0;
extern int g_7f2460;
extern int g_7f2464;
extern int g_7f2438[5];
extern int g_7f244c[5];
float FUN_449470(float a);
float FUN_449360(float x);
int FUN_450130();
void FUN_45db70();
void FUN_45e610();
void FUN_45f3d0();
void FUN_45f540();
void FUN_45e8a0();
void FUN_45eeb0();
void FUN_45efb0();
void FUN_45f180();
void FUN_45f7f0();
void FUN_4617a0();
void FUN_461850();
void FUN_45cca0();
void FUN_461940();
void FUN_462410();
void FUN_4626e0();
void FUN_45d2a0();
void FUN_45afb0(int amount);
void FUN_45bd30(int, int, int);
void FUN_45bcd0();
void FUN_45fb80();
void FUN_45b950();
void FUN_424940(int id);
// NONMATCHING: handlers not written yet (register-convention callees)
void FUN_464350();
void FUN_460ad0();
void FUN_4628d0();
void FUN_45d7a0();

// NONMATCHING: the EXE adds the step as s then 2*s (no folding); loop base register differs
void FUN_464d20()
{
    Car_464d20 *car = g_799d18_q;
    int n = FUN_44c940(car->key);
    g_7f1c38 = (float)(g_7f1c38 + (double)0.20943952f);
    g_7f1c38 = FUN_449470(g_7f1c38);
    g_7f1c40 = FUN_449360(g_7f1c38);
    if (FUN_450130())
        FUN_45db70();
    if (car->f5c)
        g_7f8b34++;
    switch (g_7f2428)
    {
    case 0:
        FUN_45e610();
        break;
    case 1:
        break;
    case 2:
    case 22:
        FUN_45f3d0();
        break;
    case 6:
        FUN_45f540();
        break;
    case 7:
    case 24:
        FUN_45e8a0();
        break;
    case 8:
    case 23:
        FUN_45eeb0();
        break;
    case 9:
        FUN_45efb0();
        break;
    case 11:
        FUN_45f180();
        break;
    case 14:
        FUN_45f7f0();
        break;
    case 15:
        FUN_4617a0();
        break;
    case 16:
    case 25:
        FUN_461850();
        break;
    case 17:
        FUN_45cca0();
        break;
    case 19:
        FUN_461940();
        break;
    case 18:
        FUN_462410();
        break;
    case 20:
        FUN_4626e0();
        break;
    case 21:
        FUN_45d2a0();
        break;
    default:
        car = g_799d18_q;
        if ((car->flags & 0x80000) || (car->f2f0 & 1))
        {
            switch (((car->f2f0 >> 2) & 0x1f) - 1)
            {
            case 0:
            case 1:
            case 4:
            case 5:
            case 11:
            case 12:
            case 13:
                FUN_45afb0(50);
                FUN_45bd30(0x150, 0x3c, 5);
                break;
            case 2:
            case 3:
            case 6:
                if (car->target != 0x19a)
                {
                    float a = car->f1c4;
                    float b = g_799b38_q[car->target].car->f1c4;
                    if (!(car->flags & 0x4000000) ? a > b : b > a)
                    {
                        FUN_45afb0(20);
                        FUN_45bd30(0x14c, 0x3c, 5);
                    }
                }
                break;
            }
        }
        if (car->target != 0x19a && (car->flags & 0x4000000) &&
            g_799b38_q[car->target].car->f1c4 > car->f1c4)
        {
            FUN_45afb0(10);
            FUN_45bd30(0x14b, 0x3c, 5);
        }
        if (g_7f2528)
            g_7f2528();
        break;
    }
    int target = g_7f23c4;
    int cur = g_7f1c80;
    if (target == cur)
        g_7f1cac = 0;
    else
        g_7f1cac = (target > cur) * 2 - 1;
    int step = (target - cur) / 32;
    if (abs(step) * 32 < 20000)
        cur = target;
    else
        cur += step;
    g_7f1c80 = cur;
    if (cur < 0)
    {
        g_7f23c4 = 0;
        g_7f1c80 = 0;
        g_7f1cac = -1;
    }
    FUN_45bcd0();
    FUN_45fb80();
    FUN_45b950();
    if (g_7f8b30 > 0)
    {
        if (g_7f8b30 % 10 == 0)
            FUN_424940(0xd5);
        g_7f8b30--;
    }
    FUN_464350();
    FUN_460ad0();
    if (g_7f2428 != 3)
    {
        float sp = g_799d18_q->speed;
        int c = ++g_7f2520;
        g_7f251c += g_799d18_q->speed;
        g_7f2518 = g_7f251c / (float)c;
        if (g_7f24e0 > sp)
            g_7f24e0 = sp;
    }
    FUN_4628d0();
    FUN_45d7a0();
    int want = g_7f2460;
    if (want != g_7f2464)
    {
        int s = (want >= 0) * 2 - 1;
        int v = g_7f2464 + s * 3;
        g_7f2464 = v;
        if (abs(v) > abs(want))
            g_7f2464 = want;
    }
    int *p = g_7f2438;
    for (int i = n; i > 0; i--, p++)
    {
        int w = p[0];
        if (w && p[5] != w)
        {
            int s = (w >= 0) * 2 - 1;
            int v = p[5] + s * 3;
            p[5] = v;
            if (abs(v) > abs(w))
                p[5] = w;
        }
    }
}
KEEP_FUNCTION(FUN_464d20)

struct Sound2_465970
{
    void FUN_4659f0();
};
struct Pos_48e260
{
    void FUN_48e530(float a, float b);
};
struct Obj_440de0
{
    void FUN_48ef40(int v);
};
struct Text_48f280;
void FUN_48f280(Text_48f280 *t, const char *format, int a, int b, ...);
struct Label_4de2b0
{
    virtual void f0();
    virtual void f4();
    virtual int f8();
};
struct Screen_4de2b0
{
    virtual void v0();
    virtual void v4();
    virtual void v8();
    virtual void vc();
    virtual void v10();
    virtual int v14(int dir);

    char pad4[0x34];
    int state;
    int f3c;
    int f40;
    int f44;
    int f48;
    char sprite4c[0xa0];
    char spriteec[0xa0];
    char sprite18c[0xa0];
    char sprite22c[0xa0];
    char pad2cc[0x1e0];
    char sprite4ac[0xa0];
    char sprite54c[0xa0];
    Label_4de2b0 text;
    char pad5f0[0x488];
    Label_4de2b0 dialog;
    char pada7c[0x708];
    char f1184;
    char f1185;
    char rect[0x10];
    char pad1196[2];
    int f1198;
    int f119c;
    int result;

    int FUN_4de2b0();
    void FUN_4dd890();
    void FUN_4dd8d0();
    void FUN_4ddc50(int r);
    void FUN_4ddb90(int r);
    void FUN_4ddef0(int r);
    void FUN_4de020(int r);
    void FUN_4de160(int r);
};

extern char g_7c23e0_s[];
extern float g_7c2404;
extern int g_7c23fc;
extern int g_7c23f8;
extern char g_84b214;
extern char g_626468[];
int FUN_416420_i();

// NONMATCHING: 3052 compares the 14-byte name with cmpsw (the EXE uses cmpsb); flag stores scheduled differently
int Screen_4de2b0::FUN_4de2b0()
{
    int r;
    if (!f1184 && state != 6)
        r = v14(1);
    else
        r = v14(-1);
    ((Sound2_465970 *)sprite4ac)->FUN_4659f0();
    ((Sound2_465970 *)sprite54c)->FUN_4659f0();
    switch (state)
    {
    case 0:
        if (((Voice_4652e0 *)sprite4ac)->FUN_4652e0())
        {
            ((Sprite_465860 *)sprite4ac)->FUN_465250();
            ((Sprite_465860 *)sprite54c)->FUN_465250();
            state = 1;
            f3c = 0;
            ((Sprite_465860 *)sprite4ac)->FUN_465860(0x440073, 0x33, 0x33, 5, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
            ((Sprite_465860 *)sprite4ac)->FUN_465970();
            ((Sprite_465860 *)sprite54c)->FUN_465860(0x440081, 0x33, 0x33, 4, 0.0f, -8.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
            ((Sprite_465860 *)sprite54c)->FUN_465970();
            ((Sprite_465860 *)sprite4c)->FUN_465860(0x44006a, f40, f40, 4, 0.0f, -199.0f, -8.0f, 1.0f, 1.0f, 1.0f, 0);
            ((Sprite_465860 *)sprite4c)->FUN_465970();
            ((Sprite_465860 *)spriteec)->FUN_465860(0x440077, f44, f44, 4, 0.0f, -216.0f, 44.0f, 1.0f, 1.0f, 1.0f, 0);
            ((Sprite_465860 *)spriteec)->FUN_465970();
            ((Sprite_465860 *)sprite18c)->FUN_465860(0x440078, f48, f48, 4, 0.0f, -182.0f, 44.0f, 1.0f, 1.0f, 1.0f, 0);
            ((Sprite_465860 *)sprite18c)->FUN_465970();
            ((Sprite_465860 *)sprite22c)->FUN_465860(0x440076, 1, 1, 4, 0.0f, -84.0f, 110.0f, 1.0f, 1.0f, 1.0f, 0);
            ((Sprite_465860 *)sprite22c)->FUN_465970();
            text.f4();
            FUN_48f280((Text_48f280 *)&text, g_626468, 9, -1, g_7c23e0_s);
            ((Pos_48e260 *)&text)->FUN_48e530(126.0f, 168.0f);
            ((Obj_440de0 *)&text)->FUN_48ef40(5);
            f1184 = 0;
            f1185 = 0;
        }
        break;
    case 1:
        FUN_4dd890();
        if (r == 1)
        {
            result = 2;
            f1185 = 1;
            if (!memcmp(g_7c23e0_s, "MILESANDMILES", 14))
            {
                g_7c27d4 |= 2;
                g_7c2404 += 1e+06f;
            }
            else if (!memcmp(g_7c23e0_s, "ENTIRETY", 9))
                ((Grid_447360 *)g_7c23e0_s)->FUN_447360();
            g_7c27d4 |= 2;
            g_7c23fc = f1198;
            g_7c27d4 |= 2;
            g_7c23f8 = f119c;
            ((Obj_4dd590 *)g_7c23e0_s)->FUN_4dd590((Rect_4dd590 *)rect);
            FUN_4dd8d0();
            return 0;
        }
        FUN_4ddc50(r);
        return 0;
    case 2:
        FUN_4dd890();
        if (f1184)
        {
            FUN_4ddb90(dialog.f8());
            return 0;
        }
        state = 1;
        return 0;
    case 3:
        FUN_4dd890();
        FUN_4ddef0(r);
        return 0;
    case 4:
        FUN_4dd890();
        FUN_4de020(r);
        return 0;
    case 5:
        FUN_4dd890();
        FUN_4de160(r);
        return 0;
    case 6:
        if (((Voice_4652e0 *)sprite4ac)->FUN_4652e0() && !f1185)
        {
            state = 7;
            int v = FUN_416420_i();
            if (v == 2 && result == 1)
                return 1;
            return v;
        }
        if (((Voice_4652e0 *)sprite4ac)->FUN_4652e0() && f1185)
        {
            if (g_84b214)
            {
                g_84b214 = 0;
                f1185 = 0;
                return result;
            }
            g_7c27d4 &= ~1;
            f1185 = 0;
            return result;
        }
        break;
    case 7:
        return result;
    }
    return 0;
}
KEEP_METHOD(int, Screen_4de2b0, FUN_4de2b0, ())

struct Ghost_4662f0
{
    char pad0[0xf8];
    unsigned count;
    char padfc[0x21];
    unsigned char f11d;
    char pad11e[2];
    unsigned char data[1];
};

int FUN_4662f0(const Ghost_4662f0 *g)
{
    const unsigned char *p = g->data;
    int size = 0x120;
    for (unsigned i = 0; i < g->count; i++)
    {
        if (*p & 1)
        {
            if (i)
            {
                size += 0x10;
                p += 0x10;
            }
            else
            {
                size += 0x1c;
                p += 0x1c;
            }
        }
        else if (i)
        {
            size += 8;
            p += 8;
        }
        else
        {
            size += 0x14;
            p += 0x14;
        }
    }
    return size;
}

extern Ghost_4662f0 *g_7f9228_g;
extern char *g_7f9224_g;
extern int g_7f8d80;
extern int g_7f92b8;
extern int g_7f92bc;
extern int g_7f92c0;
extern int g_7f92c4;
void FUN_466be0(int *buf, unsigned char id, char v);
short FUN_48b320();
int FUN_451180(int i);
char FUN_4167f0();

void FUN_4677b0(char v)
{
    int buf[64];
    FUN_466be0(buf, g_7f9228_g->f11d, v);
    Ghost_4662f0 *g = g_7f9228_g;
    FUN_4168d0(g_7f8d80, (int)g, FUN_4662f0(g));
    FUN_4167f0();
}

void FUN_467960()
{
    int buf[64];
    if (!g_7f92c4 || !g_7f92c0)
        return;
    if (!g_7f92b8)
    {
        if (!(char)FUN_4962a0())
        {
            unsigned best;
            if (*(int *)(g_7f9224_g + 0x9cac) == 0x544f484e)
                best = *(unsigned *)(g_7f9224_g + 0x9cb0);
            else
                best = 0x7fffffff;
            if (best > (unsigned)FUN_451180(1))
            {
                FUN_48b320();
                FUN_4677b0(1);
                g_7f92c4 = 0;
                return;
            }
        }
    }
    else if (g_7f92bc)
    {
        Ghost_4662f0 *g = (Ghost_4662f0 *)(g_7f9224_g + 0x9cac);
        int size = FUN_4662f0(g);
        FUN_466be0(buf, g->f11d, 1);
        FUN_4168d0(g_7f8d80, (int)(g_7f9224_g + 0x9cac), size);
        FUN_4167f0();
    }
    g_7f92c4 = 0;
}
KEEP_FUNCTION(FUN_467960)

struct GhostFrame_4668f0
{
    float x, y, z;
    short rx, ry, rz;
    short gear;
    float f14, f18, f1c, f20;
    short f24, f26, f28, f2a;
    short f2c, f2e;
};

// NONMATCHING: the EXE hoists the 0.0f into xmm0 before the branch
void FUN_4668f0(GhostFrame_4668f0 *out, const unsigned char *in)
{
    short gear = (short)((*(const unsigned *)in >> 1) & 7);
    if (gear == 7)
        out->gear = -1;
    else
        out->gear = gear;
    float k = 0.03125f;
    out->x = (float)((int)(*(const unsigned *)(in + 4) << 8) >> 20) * k;
    out->y = (float)((int)(*(const unsigned *)in << 16) >> 23) * 0.125f;
    out->z = (float)((int)(*(const unsigned *)(in + 4) << 20) >> 20) * k;
    out->rx = *(const unsigned short *)(in + 6) & 0xff00;
    out->ry = in[2] << 8;
    out->rz = *(const unsigned short *)(in + 2) & 0xff00;
    out->f2c = ((int)(*(const unsigned *)in << 25) >> 17) & 0xfffff000;
    out->f2e = 0;
    if (in[0] & 1)
    {
        float s = 0.00024414062f;
        out->f14 = (float)*(const short *)(in + 8) * s;
        out->f1c = (float)*(const short *)(in + 0xa) * s;
        out->f24 = in[0xc] << 8;
        out->f26 = in[0xd] << 8;
        out->f2a = 0;
        out->f18 = 0.0f;
        out->f20 = 0.0f;
        out->f28 = in[0xe] << 8;
    }
    else
    {
        out->f24 = 0;
        out->f26 = 0;
        out->f28 = 0;
        out->f2a = 0;
        out->f14 = 0.0f;
        out->f1c = 0.0f;
        out->f18 = 0.0f;
        out->f20 = 0.0f;
    }
}

struct GhostSave_4675f0
{
    int magic;
    unsigned time;
    int times[15][4];
    unsigned count;
    int crc;
    int size;
    char name[0x19];
    unsigned char car;
    char pad11e[0x9cac - 0x11e];
};
extern GhostSave_4675f0 *g_7f9228_s;
extern int g_7f8ef4;
extern int g_7f8ef8;
int FUN_4505d0();
int FUN_450320();
int FUN_450610(int a, int b);
struct Obj_466460;
void FUN_466460(Obj_466460 *o);
void FUN_449a60(void *dst, const void *src, unsigned int n);
struct Ghost_467260
{
    char pad0[0xf8];
    int count;
    char padfc[0x24];
    unsigned char data[1];
};

// NONMATCHING: loop counter and bound get eax/edx swapped
void FUN_467260(Ghost_467260 *g)
{
    GhostFrame_4668f0 f;
    unsigned char *data = g->data;
    int n = g->count;
    unsigned char *last = data;
    for (int i = 0; i < n - 1; i++)
    {
        if (*last & 1)
        {
            if (i)
                last += 0x10;
            else
                last += 0x1c;
        }
        else if (i)
            last += 8;
        else
            last += 0x14;
    }
    FUN_4668f0(&f, last);
    if (fabs(f.x) == 63.0f || fabs(f.y) == 31.0f || fabs(f.z) == 63.0f)
    {
        unsigned char *prev = data;
        for (int i = 0; i < n - 2; i++)
        {
            if (*prev & 1)
            {
                if (i)
                    prev += 0x10;
                else
                    prev += 0x1c;
            }
            else if (i)
                prev += 8;
            else
                prev += 0x14;
        }
        FUN_449a60(last, prev, 0x1c);
    }
}

unsigned short FUN_449a80(const unsigned char *p, int n);

// NONMATCHING: the EXE keeps g_7f9228 in eax across the magic store; register choice in the table loop
void FUN_4675f0(short id, const char *name)
{
    if (!g_7f8ef4 || FUN_4505d0() <= 600)
        return;
    if (!g_7f92b8 && FUN_4505d0() > 0xf618)
        return;
    if (g_7f8ef8)
        return;
    FUN_449a60(g_7f9228_s->name, name, 0x17);
    g_7f9228_s->magic = 0x544f484e;
    if (id < 0)
        g_7f9228_s->car = (unsigned char)FUN_450320();
    else
        g_7f9228_s->car = (unsigned char)id;
    g_7f9228_s->time = FUN_451180(1);
    for (int r = 0; r < 15; r++)
        for (int c = 0; c < 4; c++)
            g_7f9228_s->times[r][c] = FUN_450610(r, c);
    GhostSave_4675f0 *g = g_7f9228_s;
    g->count = g_7f8ef4;
    FUN_466460((Obj_466460 *)g);
    if (g_7f92b8)
        FUN_467260((Ghost_467260 *)g);
    unsigned char *buf = (unsigned char *)malloc(0x9e00);
    g = g_7f9228_s;
    int size = FUN_4662f0((Ghost_4662f0 *)g);
    g->size = size;
    memset(buf, 0, 0x9e00);
    FUN_449a60(buf, g, 0x9cac);
    ((GhostSave_4675f0 *)buf)->crc = 0xffff;
    int crc = FUN_449a80(buf, size);
    ((GhostSave_4675f0 *)buf)->crc = crc;
    g_7f9228_s->crc = crc;
    free(buf);
}

extern char g_7c23e0_s[];
extern unsigned char g_64bfed;
void FUN_467760(char value);
int FUN_416700(int, int, int, int, int, int, unsigned char);

void FUN_467880()
{
    int buf[64];
    if (!g_7f92c4 || !g_7f92c0)
        return;
    if (!g_7f92b8)
    {
        if ((char)FUN_4962a0())
            return;
        unsigned best;
        if (*(int *)(g_7f9224_g + 0x9cac) == 0x544f484e)
            best = *(unsigned *)(g_7f9224_g + 0x9cb0);
        else
            best = 0x7fffffff;
        if (best <= (unsigned)FUN_451180(1))
            return;
        short id = FUN_48b320();
        FUN_4675f0(id, g_7c23e0_s);
        FUN_48b320();
        FUN_467760(1);
    }
    else if (g_7f92bc)
    {
        FUN_466be0(buf, ((Ghost_4662f0 *)(g_7f9224_g + 0x9cac))->f11d, 1);
        g_7f8d80 = FUN_416700(0, 0, 0, 0, 0, 0, g_64bfed);
    }
}
KEEP_FUNCTION(FUN_467880)

struct Row4_7f8f00
{
    int a, b, c, d;
};
extern Row4_7f8f00 g_7f8f00_r[][15];
extern int g_7f91d4;
extern int g_7f91d8;
extern int g_7f91dc;
extern int g_7f91e0;
extern char g_7f91d0;
extern char g_7f9204;
extern char g_7f9208[];
extern char g_7f8ef0;
extern unsigned char g_79fb51[];
struct Obj_4662b0;
void FUN_4662b0(const Obj_4662b0 *src, int index);
void FUN_4acfc0(int a, char c, int b, unsigned char d);
void FUN_440180(int i, int k);
void FUN_440200(int i);

// NONMATCHING: two byte stores and a g_7f9228 load are scheduled earlier than in the EXE
char FUN_467c60(int idx)
{
    char ok = 0;
    short id = FUN_48b320();
    FUN_4675f0(id, g_7c23e0_s);
    GhostSave_4675f0 *slot = (GhostSave_4675f0 *)(g_7f9224_g + idx * 0x9cac);
    unsigned best = slot->magic != 0x544f484e ? 0xffffffff : slot->time;
    if (g_7f9228_s->time < best)
    {
        if (slot->magic != 0x544f484e || slot->time > 0)
        {
            g_7f91d4 = g_7f8f00_r[idx][0].a;
            g_7f91d8 = g_7f8f00_r[idx][0].b;
            g_7f91dc = g_7f8f00_r[idx][0].c;
            g_7f91e0 = g_7f8f00_r[idx][0].d;
            g_7f91d0 = slot->name[0x17];
            g_7f9204 = slot->name[0x18];
            FUN_449a60(g_7f9208, slot->name, 0x17);
            g_7f8ef0 = 1;
            FUN_424940(0xaf);
        }
        FUN_449a60(g_7f9224_g + idx * 0x9cac, g_7f9228_s, 0x9cac);
        FUN_4662b0((const Obj_4662b0 *)(g_7f9224_g + idx * 0x9cac), idx);
        if ((g_79fb51[idx] & 3) == 2)
            FUN_440200(idx + 9);
        slot = (GhostSave_4675f0 *)(g_7f9224_g + idx * 0x9cac);
        FUN_4acfc0(idx + 9, (char)(idx + 1), (signed char)slot->name[0x17], (unsigned char)slot->name[0x18]);
        FUN_440180(idx + 9, 0x58);
        ok = 1;
    }
    GhostSave_4675f0 *all = (GhostSave_4675f0 *)g_7f9224_g;
    unsigned t = all[2].magic != 0x544f484e ? 0xffffffff : all[2].time;
    if (g_7f9228_s->time < t)
        FUN_449a60(&all[2], g_7f9228_s, 0x9cac);
    return ok;
}
KEEP_FUNCTION(FUN_467c60)

extern char g_672e08[];
extern int g_7f91f8[];

// NONMATCHING: ebx/ebp swapped between the buffer and the size
void FUN_466340(int v)
{
    int size;
    GhostSave_4675f0 *ghost = (GhostSave_4675f0 *)malloc(0x9cac);
    unsigned char *tmp = (unsigned char *)malloc(0x9e00);
    memset(tmp, 0, 0x9e00);
    memset(ghost, 0, 0x9cac);
    signed char c = (signed char)v;
    g_7f91f8[c] = 0;
    FUN_449a60(ghost, g_672e08, 0x120);
    if (ghost->magic == 0x544f484e)
    {
        size = ghost->size;
        FUN_449a60(ghost, g_672e08, size);
        FUN_449a60(tmp, ghost, 0x9cac);
        if (ghost->time > (unsigned)FUN_449c10(0, 0, 0xf, 0) && ghost->time <= (unsigned)FUN_449c10(0, 0x11, 0x1e, 0))
        {
            ((GhostSave_4675f0 *)tmp)->crc = 0xffff;
            if ((unsigned short)FUN_449a80((const unsigned char *)tmp, size) == ghost->crc)
            {
                FUN_449a60(g_7f9224_g + c * 0x9cac, ghost, 0x9cac);
                FUN_4662b0((const Obj_4662b0 *)ghost, c);
                g_7f91f8[c] = v ? v : 2;
            }
        }
    }
    free(tmp);
    free(ghost);
}
KEEP_FUNCTION(FUN_466340)

struct Inner_423f10;
int FUN_423f10(Inner_423f10 **p);
int FUN_423cb0(int a, int b, int c, int d);
char FUN_416870(int id, void *dst, int size);
void *FUN_4239c0(const char *, const char *);
void FUN_423bd0(void *);
extern const char g_62563c[];
struct Name5_5b0570
{
    char c[5];
};
extern Name5_5b0570 g_5b0570;

// NONMATCHING: 3052 keeps status and 0xffff in registers (the EXE uses a stack slot and immediates)
void FUN_467340(int id, char slot, int v)
{
    int status;
    char path[0x100];
    GhostSave_4675f0 *ghost = (GhostSave_4675f0 *)malloc(0x9cac);
    GhostSave_4675f0 *tmp = (GhostSave_4675f0 *)malloc(0x9e00);
    memset(tmp, 0, 0x9e00);
    memset(ghost, 0, 0x9cac);
    g_7f91f8[slot] = 0;
    if (FUN_416870(g_7f8d80, ghost, 0x9cac))
    {
        int size = ghost->size;
        FUN_449a60(tmp, ghost, 0x9cac);
        if (ghost->time > (unsigned)FUN_449c10(0, 0, 0xf, 0) && ghost->time <= (unsigned)FUN_449c10(0, 0x11, 0x1e, 0))
        {
            tmp->crc = 0xffff;
            if ((unsigned short)FUN_449a80((const unsigned char *)tmp, size) == ghost->crc)
            {
                status = 2;
                goto install;
            }
        }
    }
    FUN_466be0((int *)path, (unsigned char)id, 0xb);
    {
        void *f = FUN_4239c0(path, g_62563c);
        if (!f)
            goto done;
        int n = FUN_423f10((Inner_423f10 **)f);
        if (!n)
            goto done;
        FUN_423cb0((int)ghost, n, 1, (int)f);
        FUN_423bd0(f);
        memset(tmp, 0, 0x9e00);
        FUN_449a60(tmp, ghost, 0x9cac);
        tmp->crc = 0xffff;
        if ((unsigned short)FUN_449a80((const unsigned char *)tmp, tmp->size) != ghost->crc)
        {
            memset(tmp, 0, 0x9e00);
            memset(ghost, 0, 0x9cac);
            f = FUN_4239c0(path, g_62563c);
            if (!f)
                goto done;
            FUN_423cb0((int)ghost, 0x9cac, 1, (int)f);
            FUN_423bd0(f);
            memset(tmp, 0, 0x9e00);
            FUN_449a60(tmp, ghost, 0x9cac);
            tmp->crc = 0xffff;
            if ((unsigned short)FUN_449a80((const unsigned char *)tmp, 0x9e00) != ghost->crc)
                goto done;
        }
    }
    FUN_466460((Obj_466460 *)ghost);
    if (ghost->time <= (unsigned)FUN_449c10(0, 0, 0xf, 0))
        goto done;
    *(Name5_5b0570 *)ghost->name = g_5b0570;
    ghost->name[0x18] = 1;
    status = 1;
install:
    FUN_467260((Ghost_467260 *)ghost);
    FUN_449a60(g_7f9224_g + slot * 0x9cac, ghost, 0x9cac);
    FUN_4662b0((const Obj_4662b0 *)ghost, slot);
    g_7f91f8[slot] = v ? v : status;
    {
        unsigned short h, m, s, ms;
        FUN_449ac0(&h, &m, &s, &ms, ((GhostSave_4675f0 *)(g_7f9224_g + slot * 0x9cac))->time);
    }
done:
    free(tmp);
    free(ghost);
}
KEEP_FUNCTION(FUN_467340)

struct GhostPose_47f930
{
    float x, y, z;
    float vx, vy, vz;
    float f18;
    int f1c;
    short f20, f22, f24, f26, f28, f2a, f2c;
    char f2e;
};

// NONMATCHING: 3052 LTCG passes prev in edi too (the EXE keeps it on the stack) and picks other registers
int FUN_47f930(int pos, const unsigned char *base, GhostPose_47f930 *out, const GhostPose_47f930 *prev)
{
    union
    {
        short s;
        float f;
        unsigned char b[4];
    } u;
    float k = 0.00024414062f;
    float kx = 1e+03f;
    float zero = 0.0f;
    int start = pos;
    if (base[pos] == 0x80)
    {
        if (prev)
            out->x = prev->x;
        else
            out->x = zero;
        pos++;
    }
    else
    {
        u.b[1] = base[pos];
        u.b[0] = base[pos + 1];
        out->x = kx * (k * u.s);
        pos += 2;
    }
    if (base[pos] == 0x80)
    {
        if (prev)
            out->y = prev->y;
        else
            out->y = zero;
        pos++;
    }
    else
    {
        u.b[1] = base[pos];
        u.b[0] = base[pos + 1];
        out->y = 1e+02f * (k * u.s);
        pos += 2;
    }
    if (base[pos] == 0x80)
    {
        if (prev)
            out->z = prev->z;
        else
            out->z = zero;
        pos++;
    }
    else
    {
        u.b[1] = base[pos];
        u.b[0] = base[pos + 1];
        out->z = kx * (k * u.s);
        pos += 2;
    }
    unsigned char flags = base[pos++];
    if (flags & 4)
        if (prev)
            out->f20 = prev->f20;
        else
            out->f20 = 0;
    else
        out->f20 = base[pos++] << 8;
    if (flags & 8)
        if (prev)
            out->f22 = prev->f22;
        else
            out->f22 = 0;
    else
        out->f22 = base[pos++] << 8;
    if (flags & 0x10)
        if (prev)
            out->f24 = prev->f24;
        else
            out->f24 = 0;
    else
        out->f24 = base[pos++] << 8;
    if (flags & 2)
        if (prev)
            out->f2c = prev->f2c;
        else
            out->f2c = 0;
    else
        out->f2c = base[pos++] << 8;
    out->f1c = ((unsigned char)~flags >> 5) & 1;
    out->f2e = (flags >> 6) & 1;
    if (flags & 1)
    {
        int adv;
        if (base[pos] == 0xff)
            adv = -1;
        else
        {
            u.b[3] = base[pos];
            u.b[2] = base[pos + 1];
            u.b[1] = base[pos + 2];
            u.b[0] = base[pos + 3];
            out->f18 = u.f;
            adv = 4;
        }
        pos += adv;
        u.b[0] = base[pos + 1];
        u.b[1] = base[pos];
        out->vx = u.s * k;
        pos += 2;
        u.b[1] = base[pos];
        u.b[0] = base[pos + 1];
        out->vy = u.s * k;
        pos += 2;
        u.b[0] = base[pos + 1];
        u.b[1] = base[pos];
        out->vz = u.s * k;
        pos += 2;
        out->f26 = base[pos] << 8;
        out->f28 = base[pos + 1] << 8;
        out->f2a = base[pos + 2] << 8;
        pos += 3;
        return pos - start;
    }
    out->f2a = 0;
    out->f28 = 0;
    out->f26 = 0;
    out->f18 = zero;
    out->vz = zero;
    out->vy = zero;
    out->vx = zero;
    return pos - start;
}


struct GhostRec_813740
{
    int magic;
    char pad4[8];
    int length;
    unsigned start;
    char pad14[0x10];
    short kind;
    char pad26[2];
    signed char f28;
    char pad29[6];
    signed char car;
    char pad30[2];
    char active;
    signed char rate;
    unsigned char data[0x1fa8 - 0x34];
};
struct GhostSlot_81012c
{
    GhostPose_47f930 pose[3];
    int frame;
    int pos;
    int f98;
};
struct CarGhost_80fb48
{
    GhostPose_47f930 pose[3];
    GhostRec_813740 *rec;
    int pos;
    int frame;
    char pad9c[8];
};
struct CarRef_799d54
{
    struct
    {
        char pad[0xc5c];
        unsigned flags;
    } *car;
    char pad[0x38];
};
extern char g_81044c;
extern char *g_813740;
extern GhostSlot_81012c g_81012c[5];
extern CarGhost_80fb48 g_80fb48[];
extern CarGhost_80fb48 *g_810124;
extern void *g_810438;
extern unsigned g_810440_u;
extern CarRef_799d54 g_799d54_r[4];
int FUN_450780();

// NONMATCHING: follows the 47f930 register convention; esi/edi swapped for the car and key
void FUN_47fd40()
{
    Car_464d20 *car = g_799d18_q;
    if (g_81044c)
        return;
    int k = FUN_44c940(car->key);
    CarGhost_80fb48 *sel;
    GhostRec_813740 *rec;
    GhostSlot_81012c *slot;
    if (k != FUN_450780())
    {
        sel = g_810124;
        goto have;
    }
    sel = g_810124;
    if (sel)
        goto check;
    for (int n = 0; n < 5; n++)
    {
        rec = &((GhostRec_813740 *)(g_813740 + 0x14c64))[n];
        slot = &g_81012c[n];
        if (rec && rec->magic == 0x544f4851 && rec->kind == 0x132 && rec->active && rec->car == car->key)
            goto found;
    }
replay:
    for (int j = 0; j < 5; j++)
    {
        GhostRec_813740 *r = &((GhostRec_813740 *)(g_813740 + 0x14c64))[j];
        if (g_810440_u < r->start || r->magic != 0x544f4851 || r->kind != 0x132 || !r->active)
            continue;
        if (g_81012c[j].pos >= r->length)
            continue;
        if (g_81012c[j].frame % r->rate == 0)
        {
            g_81012c[j].pose[0] = g_81012c[j].pose[1];
            g_81012c[j].pos += FUN_47f930(g_81012c[j].pos, r->data, &g_81012c[j].pose[1], 0);
            if (g_81012c[j].pos < r->length)
                FUN_47f930(g_81012c[j].pos, r->data, &g_81012c[j].pose[2], &g_81012c[j].pose[1]);
        }
        g_81012c[j].frame++;
    }
    return;
found:
    if (g_810440_u > rec->start + 0x3c)
    {
        g_81044c = 2;
        return;
    }
    {
        int i;
        void *c;
        for (i = 0; i < 4; i++)
        {
            c = g_799d54_r[i].car;
            if (!(g_799d54_r[i].car->flags & 0x300000))
                goto got;
        }
        goto replay;
    got:
        sel = &g_80fb48[i];
        FUN_47f260(i + 9, i, rec->f28, (Rec_83db70 *)rec);
        sel->pos = slot->pos;
        sel->frame = slot->frame;
        sel->pose[0] = slot->pose[0];
        sel->pose[1] = slot->pose[1];
        sel->pose[2] = slot->pose[2];
        g_810124 = sel;
        g_810438 = c;
    }
have:
    if (!sel)
        goto replay;
check:
    if (g_810440_u >= sel->rec->start)
        g_81044c = 1;
}
KEEP_FUNCTION(FUN_47fd40)

struct Node_44d720
{
    int f0;
    int id;
    int f8;
    int fc;
    int f10;
    int *f14;
    int f18;
    int f1c;
    int f20;
    int link[2];
    int key[2];
    char pad34[0x44];
};
struct Data_44d720
{
    char pad0[0x18];
    int count;
};
extern int g_635f2c;
extern int g_635f30;
extern int g_635f34;
extern int g_635f38;
extern int g_7d33f8;
extern int g_7d33f4;
extern int g_7d33e8;
extern int g_7d33b0;
extern int g_7d3404;
extern int g_7d3408;
extern int g_7d3448;
extern int g_7d3444;
extern int g_7d343c;
extern int g_7d3440;
extern int g_7d33dc;
extern Node_44d720 g_7d33d8_n[];
extern int g_7d33c4;
extern Node_44d720 *g_7d33bc_d;
extern Node_44d720 g_7d30a8_n;
extern Node_44d720 *g_7d3188_d;
extern Node_44d720 g_7d2de0_n;
extern int g_6a55e8[];
extern int *g_6a54e0[];
extern const char g_5a4310[];
struct Entry_44bf30;
void FUN_44bf30(Entry_44bf30 *e, int n);
int FUN_4f1a90_n(void *, void *);
unsigned int FUN_4f1ba0(void *, void *);
void FUN_46c360(int value);

// NONMATCHING: block layout and register choice differ in the mode/preset part
int FUN_44d720(const char *name, void *a2, int *a3, int id, int single, int a6, int shuffle, Node_44d720 *preset, int count, int a10)
{
    char buf[0x50];
    g_635f30 = g_635f2c = -1;
    if (!preset)
    {
        if (a3 && a3[2] < 3)
        {
            sprintf(buf, g_5a4310, name);
            if (!FUN_4f12a0(buf, a3, a6, a10))
                goto fail;
        }
        else
            return 1;
    }
    Node_44d720 *d;
    int mode = g_635f34;
    if (mode != 0x42)
    {
        g_7d33f8 = g_635f38;
        g_7d33f4 = mode;
        g_7d33e8 = 0x5a;
        if (g_7d33b0 == 0)
        {
            g_7d3404 = 0;
            g_7d3408 = 0;
        }
        else
        {
            g_7d3404 = -1;
            g_7d3408 = -1;
        }
        g_7d3448 = 0;
        g_7d3444 = 0;
        g_7d343c = 0;
        g_7d3440 = 0;
        g_7d33dc = 0;
        d = g_7d33d8_n;
    }
    else
    {
        if (preset)
            d = preset;
        else
            d = (Node_44d720 *)FUN_4f1a90_n(a2, a3);
        mode = g_635f34;
        if (!d)
            return 1;
    }
    int n;
    if (mode != 0x42)
        n = 1;
    else
    {
        if (preset)
            n = count;
        else
            n = FUN_4f1ba0(a2, a3);
        if (shuffle && n == 0xf)
        {
            FUN_44bf30((Entry_44bf30 *)&d[1], 9);
            FUN_44bf30((Entry_44bf30 *)&d[10], 5);
        }
    }
    for (int i = 0; i < n; i++)
    {
        Node_44d720 *e = &d[i];
        e->f18 = g_6a55e8[e->f20];
        e->f14 = g_6a54e0[e->f1c];
        e->f0 = *e->f14;
        for (int j = 0; j < 2; j++)
        {
            e->link[j] = -1;
            int key = e->key[j];
            for (int k = 0; k < n; k++)
            {
                if (key == d[k].id)
                {
                    d[i].link[j] = k;
                    k = n;
                }
            }
        }
    }
    int sel = 0;
    if (single)
    {
        for (int k = 0; k < n; k++)
        {
            Node_44d720 *e = &d[k];
            if (e->id == id)
            {
                e->link[0] = 0;
                e->link[1] = -1;
                e->key[0] = e->id;
                e->key[1] = -1;
                e->f20 = 0;
                e->f18 = g_6a55e8[0];
                e->f10 = 0x63;
                sel = k;
            }
        }
        g_7d33c4 = 1;
        FUN_46c360(1);
    }
    else
        g_7d33c4 = n;
    Node_44d720 *s = &d[sel];
    g_7d33bc_d = s;
    g_7d33c0 = 0;
    FUN_44c850((Node_44c850 *)s, 0, 0);
    g_7d30a8_n = *s;
    g_7d3188_d = &g_7d30a8_n;
    g_7d2de0_n = *s;
    FUN_44c0d0();
    return 1;
fail:
    return 0;
}
KEEP_FUNCTION(FUN_44d720)

extern int g_7d2d84[];
extern int g_7d2d8c;
extern const char g_5a4324[];

char FUN_44da00(int kind, char flag)
{
    char base[0x14];
    char path[0x50];
    if (kind == 1 || kind == 4)
        strcpy(base, "csc_data_2");
    else if (kind == 0 || kind == 3)
        strcpy(base, "csc_data_cvt");
    else if (kind == 2)
        strcpy(base, "csc_data_easy");
    else if (kind == 5 || kind == 8 || kind == 7 || kind == 10)
        strcpy(base, "csc_data_cvt_ren");
    else if (kind == 6 || kind == 9)
        strcpy(base, "csc_data_2_ren");
    sprintf(path, g_5a4324, base);
    if (flag)
        return FUN_44d720(base, path, g_7d2d84, 0, 0, 1, 0, 0, 0, 1) != 0;
    g_7d2d8c = 1;
    FUN_44d720(base, path, g_7d2d84, 0, 0, 0, 0, 0, 0, 1);
    return 1;
}
KEEP_FUNCTION(FUN_44da00)

struct Course_7f94c4
{
    int idx;
    int single;
    int id;
    int a;
    int b;
};
extern Course_7f94c4 g_7f94c4_c;
extern const char *g_64f040[];
extern int g_7f94f0[];

// NONMATCHING: ecx/edx swapped between the flag and the id, branch sense inverted
int FUN_46c2f0()
{
    Course_7f94c4 p = g_7f94c4_c;
    const char *name = g_64f040[p.idx];
    if (p.single)
        return FUN_44d720(name, (void *)name, g_7f94f0, p.id, 1, 1, 0, 0, 0, 0);
    return FUN_44d720(name, (void *)name, g_7f94f0, p.single, p.single, 1, 0, 0, 0, 0);
}
KEEP_FUNCTION(FUN_46c2f0)

int FUN_43d950(int v, char b0, char b1);
extern const char g_5c1670[];
extern const char g_5c179c[];
extern const char g_5c1790[];
extern const char g_5c177c[];
extern const char g_5c1768[];
extern const char g_5c174c[];
extern const char g_5c1734[];
extern const char g_5c1710[];
extern const char g_5c16f0[];
extern const char g_5c16d4[];
extern const char g_5c16bc[];
extern const char g_5c1698[];
extern const char g_5c1678[];
extern const char g_5a4360[];
extern const char g_5a434c[];
extern const char *g_656224[];
extern const char *g_656210[];
extern const char *g_6561fc[];
extern const char *g_6561e8[];
extern const char *g_6561d4[];

// NONMATCHING: the EXE keeps 0 in esi for the stores and pushes of the first branch; jump table size
char placeholder_48b550(int *a1, int idx, char flag)
{
    if (idx < 60)
    {
        char b1 = 0;
        char b0 = 0;
        int v = idx;
        if (idx >= 30)
        {
            b1 = 1;
            v = idx - 30;
        }
        if (v >= 15)
        {
            b0 = 1;
            v -= 15;
        }
        g_635f38 = 0;
        g_7d33b0 = 0;
        int r = FUN_43d950(v, b0, b1);
        g_635f34 = r;
        if (r == 0)
            g_635f34 = 60;
        else if (r == 15)
            g_635f34 = 61;
        if (flag)
        {
            switch (g_635f34)
            {
            case 0:
            case 60:
                g_635f34 = 0x3e;
                break;
            case 30:
                g_635f34 = 0x40;
                break;
            case 15:
            case 61:
                g_635f34 = 0x3f;
                break;
            case 45:
                g_635f34 = 0x41;
                break;
            }
        }
        return FUN_44d720(g_5c179c, (void *)g_5c1670, a1, 0, 0, 1, 0, 0, 0, 0) ? 1 : 0;
    }
    if (idx <= 64)
        return FUN_44d720(g_5c179c, (void *)(FUN_43f860() && g_830394_c ? g_656224[idx] : g_656210[idx]), a1, 0, 0, 1, 0, 0, 0, 0) ? 1 : 0;
    if (idx <= 69)
        return FUN_44d720(g_5c1790, (void *)(FUN_43f860() && g_830394_c ? g_656210[idx] : g_6561fc[idx]), a1, 0, 0, 1, 0, 0, 0, 0) ? 1 : 0;
    if (idx <= 74)
        return FUN_44d720(g_5c177c, (void *)(FUN_43f860() && g_830394_c ? g_6561fc[idx] : g_6561e8[idx]), a1, 0, 0, 1, 0, 0, 0, 0) ? 1 : 0;
    if (idx <= 79)
        return FUN_44d720(g_5c1768, (void *)(FUN_43f860() && g_830394_c ? g_6561e8[idx] : g_6561d4[idx]), a1, 0, 0, 1, 0, 0, 0, 0) ? 1 : 0;
    if (idx == 80)
        return FUN_44d720(g_5a4360, (void *)(FUN_43f860() && g_830394_c ? g_5c174c : g_5c1734), a1, 0, 0, 1, 0, 0, 0, 0) ? 1 : 0;
    if (idx == 81)
        return FUN_44d720(g_5a4360, (void *)(FUN_43f860() && g_830394_c ? g_5c1710 : g_5c16f0), a1, 0, 0, 1, 0, 0, 0, 0) ? 1 : 0;
    if (idx == 82)
        return FUN_44d720(g_5a434c, (void *)(FUN_43f860() && g_830394_c ? g_5c16d4 : g_5c16bc), a1, 0, 0, 1, 0, 0, 0, 0) ? 1 : 0;
    if (idx == 83)
        return FUN_44d720(g_5a434c, (void *)(FUN_43f860() && g_830394_c ? g_5c1698 : g_5c1678), a1, 0, 0, 1, 0, 0, 0, 0) ? 1 : 0;
    return 0;
}
KEEP_FUNCTION(placeholder_48b550)

struct Mission_7f2504
{
    unsigned char course;
    char pad1[3];
    int f4;
    char pad8[0x18];
    int split[5];
    int left;
    char pad38[8];
    signed char splits;
    char pad41[3];
};
struct Event_464350
{
    short f0;
    short f2;
    short f4;
    unsigned short f6;
    unsigned short f8;
};
extern Mission_7f2504 g_7f2504[];
extern Mission_7f2504 g_7f2548_m[];
extern int g_7f247c[];
extern int g_7f2448[];
extern int g_7f2434[];
extern int g_7f24c8;
extern int g_7f24d0;
extern int g_7f24d4;
extern int g_7f24e4;
extern int g_7f1c94;
extern int g_7f2468;
extern int g_7f1c54;
extern int g_7f1c58;
extern short g_7f1c5a;
extern int g_7f1c5c;
extern int g_7f1c60;
extern int g_7f2478;
extern int g_78024c;
extern char g_5a94d8[];
extern char g_5ac818[];
extern Event_464350 *g_7f2430;
extern int g_7f242c;
extern int g_7f2510;
extern float g_7f2514;
extern int g_7f2470;
extern short g_7f8bb4;
extern short g_7f8bb8;
extern short g_7f8bba;
extern int g_7f19f8;
extern int g_7f1978;
extern int g_7f8afc;
extern int g_7f1c3c;
extern short g_7f23bc;
extern short g_7f23be;
extern int g_7f23c0;
extern int g_7f8b3c;
extern short g_7f1c88;
extern short g_7f1c8a;
extern short g_7f1c8c;
extern char g_7f1c8e;
extern char g_7f1c8f;
extern int g_7f1c90;
extern short g_7f2530;
extern short g_7f2532;
extern int g_7f2534;
extern int g_7f2538;
extern short g_7f253c;
extern int g_7f2540;
extern short g_7f1cb4;
extern short g_7f1cb6;
extern short g_7f1cb8;
extern short g_7f1cba;
extern short g_7f1cbc;
extern int g_7f1cc0;
extern short g_7f1c6c;
extern short g_7f1c6e;
extern char g_7f1c70;
extern char g_7f1c71;
extern int g_7f1c74;
extern short g_7f8a68;
extern short g_7f8a6a;
extern char g_7f8a6c;
extern char g_7f8a6d;
extern char g_7f8a6e;
extern int g_7f23e0[];
int FUN_44ff10();
void FUN_487dd0(int);
void FUN_46e4a0(int);
void FUN_45e050();
int FUN_45d360(int slot);
int FUN_45c160(int key, unsigned char course);
int FUN_45c2c0(int key);
// NONMATCHING: the EXE keeps the constant 1 in ebp for every return and store
int FUN_463950(Event_464350 *ev, short pos);
void FUN_45c0e0(int pos, int v);
void FUN_45d8e0();
void FUN_45e5b0(short a, short b);
void FUN_45f310(unsigned short a, unsigned short b, unsigned short c, unsigned short d);
// NONMATCHING: the EXE stores the seven 0x118 laps as dwords
void FUN_45b300(short a, short b, unsigned short c, unsigned short d);
void FUN_45f5d0(short a, short b);
void FUN_45c950(short a, short b, unsigned char c);
void FUN_45ca20(short a, short b, int c);
void FUN_45d040(short a, short b, short c, unsigned short d);
void FUN_45d0a0(short a, short b);
// NONMATCHING: register convention (a in edi in the EXE)
void FUN_45d0f0(short a, unsigned short b, unsigned short c, unsigned short d);
char FUN_45c8e0(short a, short b, int c);
// NONMATCHING: float temporaries in other xmm registers, f zeroed before the first compare
void FUN_462ff0(int slot);
// NONMATCHING: the EXE adds the two counters in another order and keeps bonus in ebp
void FUN_4635c0(int slot);
// NONMATCHING: the EXE zeroes f before the first compare and multiplies f in place
void FUN_4636f0(int slot);
// NONMATCHING: the 700000 bonus path is laid out as ja/ucomiss in the EXE
void FUN_463150(int slot);
// NONMATCHING: float scheduling (the EXE multiplies by 300000 before the speed compare)
void FUN_463250(int *data, int slot);
// NONMATCHING: secs = 80 placement and short compares
void FUN_4633a0(int slot);
// NONMATCHING: secs = 80 placement and short compares
void FUN_4634b0(int slot);
void FUN_463840(int slot);
void FUN_463df0(int slot);
// NONMATCHING: the 700000 bonus path is laid out as ja/ucomiss in the EXE
void FUN_463f00(int *data, int slot);
// NONMATCHING: 3052 loads the two short counters as dwords and folds the 800000 add
void FUN_464040(int slot);
// NONMATCHING: 3052 reads the first short counter with a dword load
void FUN_4641d0(int slot);
void FUN_464000(int slot);
// NONMATCHING: the slot argument is loaded before the g_7f8b30 store
void FUN_464160(int slot);
void FUN_4642c0(int slot);
// NONMATCHING: 45ddc0/462ea0 conventions; zero kept in eax in the EXE
void FUN_462f10(short rank, int slot, int time);

static inline void clear_464350()
{
    g_7f1978 = 0;
    g_7f8afc = 0;
    g_7f1c3c = 0;
    g_7f19f8 = 1;
}

void FUN_464350()
{
    int mode = g_7f2428;
    Car_464d20 *car = g_799d18_q;
    short pos = *(short *)((char *)car + 0x64);
    int started = car->f5c;
    int key = car->key;
    int slot = FUN_44c940(key);
    if (FUN_450130())
    {
        Mission_7f2504 *e = &g_7f2504[slot];
        g_7f247c[slot] = key;
        g_7f24c8 = 0;
        g_7f24d0 = 0;
        g_7f24d4 = 0;
        g_7f8b34 = 0;
        g_7f24e4 = 0;
        g_7f1c94 = 0;
        FUN_487dd0(1);
        FUN_46e4a0(1);
        FUN_45e050();
        int t = g_7f23c4 / 10000 - g_7f2468;
        g_7f2448[slot] = t;
        int r = FUN_45d360(slot - 1);
        if (r > 0)
        {
            t += r;
            r *= 10000;
        }
        g_7f2434[slot] = t;
        g_7f23c4 += r;
        g_7f1c80 = g_7f23c4;
        e->left = t;
        for (int i = 0; i < e->splits; i++)
            e->left -= e->split[i];
        g_7f1c54 = 0;
        g_7f1c58 = 0;
        g_7f1c5c = 0;
        g_7f2468 = g_7f23c4 / 10000;
        g_7f2464 = 0;
        g_7f1c60 = 0;
        g_7f1c5a = -1;
    }
    else if (FUN_44ff10() && !g_7f2478)
    {
        Mission_7f2504 *e = &g_7f2548_m[slot];
        int t = g_7f23c4 / 10000 - g_7f2468;
        int r = FUN_45d360(slot);
        if (r > 0)
        {
            t += r;
            r *= 10000;
        }
        g_7f23c4 += r;
        g_7f1c80 = g_7f23c4;
        g_7f2464 = t;
        e->left = t;
        for (int i = 0; i < e->splits; i++)
            e->left -= e->split[i];
        g_7f2478 = 1;
    }
    g_7f2460 = g_7f1c80 / 10000 - g_7f2468;
    if (!started)
    {
        int idx = g_7f24e4;
        Mission_7f2504 *e = &g_7f2548_m[FUN_44c940(key)];
        int course;
        if (e->course != 0xff)
        {
            course = FUN_45c160(key, e->course);
            e->f4 = course;
        }
        else
            course = FUN_45c2c0(key);
        char *tab = g_78024c ? g_5ac818 : g_5a94d8;
        Event_464350 *ev = (Event_464350 *)(tab + course * 0x140) + idx;
        if (FUN_463950(ev, pos))
            g_7f24e4++;
        else if (mode == 3)
        {
            if (!ev->f0 || ev->f0 > pos || ev->f2 <= 0)
                goto done;
            car = g_799d18_q;
            FUN_45c0e0(pos, ev->f4);
            g_7f2430 = ev;
            g_7f242c = course;
            g_7f24e4++;
            g_7f2510 = 0;
            g_7f2520 = 0;
            g_7f2514 = car->speed;
            g_7f251c = 0.0f;
            FUN_45bd30(0xe8, 0x3c, 9);
            switch (g_7f2428)
            {
            case 0:
                FUN_45e5b0(ev->f0, ev->f2);
                g_7f19f8 = 1;
                break;
            case 2:
            case 22:
                FUN_45f310(ev->f0, ev->f2, ev->f6, ev->f8);
                g_7f19f8 = 1;
                break;
            case 6:
                clear_464350();
                g_7f23bc = ev->f0;
                g_7f23be = ev->f2;
                g_7f23c0 = 0;
                g_7f8b3c = 0;
                break;
            case 7:
            case 24:
                g_7f1c8c = 0x14;
                g_7f1c88 = ev->f0;
                g_7f1c8a = ev->f2;
                g_7f1c90 = (short)ev->f6;
                g_7f1c8e = 0;
                g_7f1c8f = 0;
                clear_464350();
                g_7f1c8c = ev->f8;
                break;
            case 8:
            case 23:
                clear_464350();
                g_7f2530 = ev->f0;
                g_7f2532 = ev->f2;
                g_7f2538 = (short)ev->f6;
                g_7f253c = -1;
                g_7f2540 = 0;
                g_7f2534 = 0;
                break;
            case 9:
                clear_464350();
                FUN_45b300(ev->f0, ev->f2, ev->f6, ev->f8);
                break;
            case 11:
                clear_464350();
                g_7f1cb4 = ev->f0;
                g_7f1cb6 = ev->f2;
                g_7f1cc0 = 0;
                g_7f1cb8 = ev->f6;
                g_7f1cbc = ev->f8;
                g_7f1cba = 0;
                FUN_46ef10();
                break;
            case 14:
                FUN_45f5d0(ev->f0, ev->f2);
                g_7f19f8 = 1;
                break;
            case 15:
                clear_464350();
                FUN_45c950(ev->f0, ev->f2, (unsigned char)ev->f8);
                break;
            case 16:
            case 25:
                clear_464350();
                g_7f1c6c = ev->f0;
                g_7f1c6e = ev->f2;
                g_7f1c74 = (short)ev->f6;
                g_7f1c71 = 0;
                g_7f1c70 = (char)ev->f8;
                break;
            case 17:
                clear_464350();
                FUN_45ca20(ev->f0, ev->f2, (short)ev->f6);
                break;
            case 19:
                clear_464350();
                FUN_45d040(ev->f0, ev->f2, ev->f8, ev->f6);
                break;
            case 18:
                clear_464350();
                FUN_45d0a0(ev->f0, ev->f2);
                break;
            case 20:
                clear_464350();
                FUN_45d0f0(ev->f0, ev->f2, ev->f6, ev->f8);
                break;
            case 21:
                clear_464350();
                g_7f8a68 = ev->f0;
                g_7f8a6a = ev->f2;
                g_7f8a6c = FUN_45c8e0(ev->f0, ev->f2, 5);
                g_7f8a6e = 0;
                g_7f8a6d = 0;
                break;
            }
            g_7f8bb8 = 0;
            g_7f8bb4 = 10;
            g_7f8bba = 1;
            g_7f2470++;
            return;
        }
    }
    if (mode == 3 || g_7f2430->f2 > pos)
        goto done;
    FUN_45d8e0();
    switch (mode)
    {
    case 0:
        FUN_462ff0(slot);
        g_7f2470++;
        return;
    case 2:
    case 22:
        FUN_4635c0(slot);
        g_7f2470++;
        return;
    case 6:
        FUN_4636f0(slot);
        g_7f2470++;
        return;
    case 7:
    case 24:
        FUN_463150(slot);
        g_7f2470++;
        return;
    case 8:
    case 23:
        FUN_463250(g_7f23e0, slot);
        break;
    case 9:
        FUN_4633a0(slot);
        g_7f2470++;
        return;
    case 11:
        FUN_4634b0(slot);
        g_7f2470++;
        return;
    case 14:
        FUN_463840(slot);
        g_7f2470++;
        return;
    case 15:
        FUN_463df0(slot);
        g_7f2470++;
        return;
    case 16:
    case 25:
        FUN_463f00(g_7f23e0, slot);
        break;
    case 19:
        FUN_464040(slot);
        g_7f2470++;
        return;
    case 20:
        FUN_4641d0(slot);
        g_7f2470++;
        return;
    case 17:
        FUN_464000(slot);
        g_7f2470++;
        return;
    case 18:
        FUN_464160(slot);
        g_7f2470++;
        return;
    case 21:
        FUN_4642c0(slot);
        g_7f2470++;
        return;
    default:
        FUN_462f10(0, slot, 0);
        break;
    }
done:
    g_7f2470++;
}
KEEP_FUNCTION(FUN_464350)

struct Mat_460970
{
    float m[16];
};
extern "C" Mat_460970 *__stdcall D3DXMatrixTranslation(Mat_460970 *, float, float, float);
extern "C" Mat_460970 *__stdcall D3DXMatrixScaling(Mat_460970 *, float, float, float);
extern "C" Mat_460970 *__stdcall D3DXMatrixMultiply(Mat_460970 *, const Mat_460970 *, const Mat_460970 *);
struct Mat16;
void FUN_4287b0(int index, const Mat16 *m);
int FUN_428320(int, int, int);
void FUN_428940(int, int);
void FUN_45bec0();
extern int g_5a9484[];
extern int g_5a93f0[];
extern int g_7f8b48;
extern int g_7f8b4c;
extern int g_7f8b50;
extern int g_7f8b54;
extern int g_7f8b58;
extern short g_7f8b5c;
extern short g_7f8b5e;
extern int g_7f8b60;
extern int g_7f8b64;
extern int g_7f8b68;
extern float g_7f8b6c;
extern float g_7f8b70;
extern float g_7f8bbc;
extern float g_7f8bc0;

// NONMATCHING: register convention follows the unwritten callers
void FUN_460970(int a, int b, int c, short d, short e)
{
    Mat_460970 t;
    Mat_460970 s;
    int snd = g_5a9484[b];
    if (!c)
        return;
    int text;
    if (!a)
        text = 0x2b003e;
    else
        text = g_5a93f0[c];
    FUN_45bec0();
    g_7f8b54 = FUN_428320(snd, 2, 0);
    g_7f8b58 = FUN_428320(text, 3, 2);
    g_7f8b68 = -1;
    FUN_428940(g_7f8b54, -1);
    g_7f8bc0 = 96.0f;
    g_7f8b48 = a;
    g_7f8b4c = a;
    g_7f8bbc = g_7f8b6c = 176.0f;
    g_7f8b50 = 0;
    g_7f8b60 = c;
    g_7f8b5c = d;
    g_7f8b5e = e;
    g_7f8b64 = b;
    g_7f8bb4 = 0;
    g_7f8b70 = (-78.0f);
    D3DXMatrixTranslation(&t, 176.0f, 78.0f, 0.0f);
    D3DXMatrixScaling(&s, 0.0f, 0.0f, 1.0f);
    D3DXMatrixMultiply(&t, &s, &t);
    FUN_4287b0(g_7f8b54, (const Mat16 *)&t);
    FUN_4287b0(g_7f8b58, (const Mat16 *)&t);
}

void FUN_462d80(int r)
{
    int n;
    switch (r)
    {
    case 0:
    case 1:
        FUN_460970(1, 1, 11, -1, 0x78);
        return;
    case 2:
        FUN_460970(1, 1, 10, -1, 0x78);
        return;
    case 4:
        n = 8;
        break;
    case 3:
        n = 9;
        break;
    case 5:
        n = 7;
        break;
    case 6:
        n = 6;
        break;
    default:
        n = 5;
        break;
    }
    FUN_460970(1, 0, n, -1, 0x78);
}

struct Mission_462ea0
{
    char pad0[8];
    int ranks[5];
    int total;
    int split[6];
    unsigned char count[8];
    signed char splits;
    char pad41[3];
};
extern Mission_462ea0 g_7f2548_r[];
extern short g_7f8b2c;

// NONMATCHING: register convention (rank in edi in the EXE)
void FUN_462ea0(int time, int slot, short rank)
{
    Mission_462ea0 *m = &g_7f2548_r[slot];
    int r = rank;
    FUN_49a650_i(r);
    m->count[r]++;
    m->ranks[g_7f24c8] = r;
    m->total += r;
    m->split[m->splits] = time;
    g_7f23c4 += time * 10000;
    m->splits++;
    FUN_462d80(r);
    g_7f8b2c = (short)r;
}

extern int g_7f24ec;
extern int g_7f24f0;
extern int g_7f24f4;
extern int g_7f24f8;
extern int g_7f24fc;
extern int g_7f2500;
extern int g_7f2504_i;
extern int g_7f2508;
extern int g_7f2474;
extern int g_7f24e8;
// NONMATCHING: 3052 cross-jumps one case into the next case's call/ret tail
void FUN_45ddc0(int rank, short mode);
void FUN_45ded0(int rank);
void FUN_4ef870(int value);

void FUN_462f10(short rank, int slot, int time)
{
    FUN_45bec0();
    if (rank > 7)
        rank = 7;
    else if (rank < 0)
        rank = 0;
    FUN_45ddc0(rank, (short)g_7f2428);
    FUN_45ded0(rank);
    FUN_462ea0(time, slot, rank);
    g_7f24ec = 0;
    g_7f24f0 = 0;
    g_7f24f4 = 0;
    g_7f24f8 = 0;
    g_7f24fc = 0;
    g_7f2500 = 0;
    g_7f2504_i = 0;
    g_7f2428 = 3;
    g_7f2434[0] = -1;
    g_7f2470 = 0;
    g_7f2474 = 0;
    g_7f24e8 = 0;
    g_7f24e0 = 4e+02f;
    g_7f2508 = 0;
    g_7f24c8++;
    g_7f24d0 = 0;
    g_7f24d4 = 0;
    g_7f19f8 = 2;
    FUN_4ef870(0);
}

extern int g_5b0098[];
extern int g_5b0098_b[];
extern int g_5b0098_c[];
extern int g_5b0098_d[];
extern int g_5b00b8[];
extern int g_5b00d8[];
extern int g_5b00d8_b[];
extern int g_5b00f8[];

// NONMATCHING: 3052 cross-jumps one case into the next case's call/ret tail
void FUN_45ddc0(int rank, short mode)
{
    switch (mode)
    {
    case 7:
    case 8:
    case 23:
    case 24:
        FUN_45bd30(g_5b0098[rank], 0x3c, 9);
        return;
    case 0:
        FUN_45bd30(g_5b00f8[rank], 0x3c, 9);
        return;
    case 6:
    case 11:
        FUN_45bd30(g_5b00d8[rank], 0x3c, 9);
        return;
    case 2:
    case 9:
    case 22:
        FUN_45bd30(g_5b00b8[rank], 0x3c, 9);
        return;
    case 16:
    case 25:
        FUN_45bd30(g_5b0098_b[rank], 0x3c, 9);
        return;
    case 19:
        FUN_45bd30(g_5b0098_c[rank], 0x3c, 9);
        return;
    case 15:
    case 20:
        FUN_45bd30(g_5b0098_d[rank], 0x3c, 9);
        return;
    default:
        FUN_45bd30(g_5b00d8_b[rank], 0x3c, 9);
        return;
    }
}

struct Car_45ded0
{
    char pad0[0x11];
    char kind;
};
extern unsigned g_7f8bc8;
extern Car_45ded0 *g_7f8bc4;
extern Car_45ded0 *g_799d18_k;
extern const int g_5b0118[];
extern const int g_5b0138[];
void FUN_487d60(int i, int value);

void FUN_45ded0(int rank)
{
    if (!(g_7f8bc8 & 1))
    {
        g_7f8bc8 |= 1;
        g_7f8bc4 = g_799d18_k;
    }
    char kind = g_7f8bc4->kind;
    const int *tab = g_5b0138;
    if (kind == 9 && rank == 5)
        return;
    switch (kind)
    {
    case 2:
    case 3:
    case 5:
    case 8:
    case 9:
    case 12:
    case 15:
    case 17:
    case 18:
    case 24:
        tab = g_5b0118;
        break;
    }
    FUN_487dd0(1);
    if (rank > 0)
        FUN_487d60(1, tab[rank]);
}

int FUN_45c160(int key, unsigned char course)
{
    int v = FUN_44dc50(key);
    if (v > 14)
        v -= 15;
    if (course == 1)
    {
        switch (key)
        {
        case 3:
            return 0xf;
        case 4:
            return 0x10;
        case 5:
            return 0x11;
        case 6:
            return 0x12;
        case 7:
            return 0x13;
        case 8:
            return 0x14;
        case 9:
            return 0x15;
        case 10:
            return 0x1a;
        case 11:
            return 0x1b;
        case 12:
            return 0x1c;
        case 13:
            return 0x1d;
        case 14:
            return 0x1e;
        }
    }
    else if (course == 2)
    {
        switch (key)
        {
        case 6:
            return 0x16;
        case 7:
            return 0x17;
        case 8:
            return 0x18;
        case 9:
            return 0x19;
        case 10:
            return 0x1f;
        case 11:
            return 0x20;
        case 12:
            return 0x21;
        case 13:
            return 0x22;
        case 14:
            return 0x23;
        }
    }
    else if (course == 3)
    {
        switch (key)
        {
        case 10:
            return 0x24;
        case 11:
            return 0x25;
        case 12:
            return 0x26;
        case 13:
            return 0x27;
        case 14:
            return 0x28;
        }
    }
    return v;
}

struct Mission_45c2c0
{
    signed char course;
    char pad1[3];
    int f4;
    int ranks[5];
    int total;
    int split[6];
    signed char count[8];
    signed char splits;
    char pad41[3];
};
extern Mission_45c2c0 g_7f2548_s[];

// NONMATCHING: the EXE duplicates the FUN_45c160 tail per path and sums in another order
int FUN_45c2c0(int key)
{
    int sum;
    int i;
    int slot = FUN_44c940(key);
    Mission_45c2c0 *m = &g_7f2548_s[slot];
    m->course = 0;
    switch (slot)
    {
    case 2:
        for (i = 0; i <= 4; i++)
        {
            if (g_7f2548_s[0].count[i] || g_7f2548_s[1].count[i])
                goto out;
        }
        m->course = 1;
        break;
    case 3:
        if (g_7f2548_s[2].course > 0)
        {
            for (i = 0; i <= 4; i++)
            {
                if (g_7f2548_s[2].count[i])
                    goto one3;
            }
            m->course = 2;
            break;
        }
    one3:
        m->course = 1;
        for (i = 0; i <= 3; i++)
        {
            if (g_7f2548_s[2].count[i])
            {
                m->course = 0;
                break;
            }
        }
        break;
    case 4:
    {
        signed char c0 = g_7f2548_s[3].count[0];
        signed char c1 = g_7f2548_s[3].count[1];
        signed char c2 = g_7f2548_s[3].count[2];
        if (g_7f2548_s[3].course == 2)
        {
            sum = c1 + c0 + c2 + g_7f2548_s[3].count[3] + g_7f2548_s[3].count[4] + g_7f2548_s[3].count[5];
            if (!sum)
            {
                m->course = 3;
                break;
            }
        }
        else if (g_7f2548_s[3].course <= 0)
            goto one4;
        sum = c0 + c1 + c2 + g_7f2548_s[3].count[3] + g_7f2548_s[3].count[4];
        if (!sum)
        {
            m->course = 2;
            break;
        }
    one4:
        m->course = 1;
        for (i = 0; i <= 3; i++)
        {
            if (g_7f2548_s[3].count[i])
            {
                m->course = 0;
                break;
            }
        }
        break;
    }
    }
out:
    return m->f4 = FUN_45c160(key, m->course);
}

extern int g_7f24cc;
extern int g_5b0088[];

// NONMATCHING: the EXE places the default return after the case blocks
int FUN_45dce0(short rank, int raw)
{
    Car_464d20 *car = g_799d18_q;
    Mission_45c2c0 *m = &g_7f2548_s[FUN_44c940(car->key)];
    int base = 0;
    if (rank >= 5)
    {
        int bonus;
        switch (car->key)
        {
        case 2:
        case 4:
        case 7:
        case 11:
            bonus = 10;
            break;
        case 5:
        case 8:
        case 12:
            bonus = 20;
            break;
        case 9:
        case 13:
            bonus = 30;
            break;
        case 14:
            bonus = 50;
            break;
        default:
            bonus = 0;
            break;
        }
        base = (g_5b0088[m->course] + bonus) * 30000;
    }
    switch (g_7f24cc)
    {
    case 3:
        return base / 3 + raw;
    case 2:
        return raw * 3 / 2 + base / 3 * 2;
    case 1:
        return base + raw * 2 + raw;
    default:
        return raw;
    }
}

short FUN_45c990(int secs)
{
    short r;
    if (secs < 12)
        r = 1;
    else if (secs < 20)
        r = 2;
    else if (secs < 30)
        r = 3;
    else if (secs < 45)
        r = 4;
    else if (secs < 60)
        r = 5;
    else
        r = (secs >= 80) + 6;
    short cap = 7;
    if (g_7f24f4)
        cap = 5;
    if (g_7f24f8)
        cap -= 3;
    if (g_7f24fc)
        cap -= 4;
    if (r > cap)
        r = cap;
    if (r < 0)
        r = 0;
    return r;
}

extern int g_7f2500_i;
extern int g_7f2504_j;
extern int g_7f2508_j;
extern float g_7f2518_f;
extern const float g_628244;
extern const float g_62806c;
extern int g_5b0038[];
extern int g_7f8b28;

// NONMATCHING: the EXE zeroes f before the first compare and multiplies f in place
void FUN_4636f0(int slot)
{
    int t = g_7f8afc;
    int bonus = 0;
    int secs = (0 > t ? 0 : t) / 10000;
    int raw = t >= 0 ? t : 0;
    short rank = FUN_45c990(secs);
    if (rank == 7)
    {
        if (!g_7f2504_j && !g_7f2500_i && !g_7f2508_j)
            bonus = 400000;
        float f;
        float d = g_7f2514 - g_7f2518_f;
        if (d < g_628244)
            f = g_62806c;
        else
        {
            f = 0.0f;
            if (d < 3e+01f)
            {
                f = (3e+01f - d) * 0.05f;
                if (f > g_62806c)
                    f = g_62806c;
            }
        }
        raw = bonus - (int)(f * (-3e+05f)) + 800000;
    }
    else
    {
        int lim = g_5b0038[rank];
        if (secs > lim)
        {
            secs = lim;
            raw = lim * 10000;
        }
    }
    int score = FUN_45dce0(rank, raw);
    g_7f8b30 = (secs + secs / 2) * 10 / 7;
    g_7f8b28 = 0x78;
    FUN_462f10(rank, slot, score / 10000);
}

void FUN_464000(int slot)
{
    int score = FUN_45dce0(0, 0);
    g_7f8b28 = 0x78;
    g_7f8b30 = 0;
    FUN_462f10(0, slot, score / 10000);
}

// NONMATCHING: the slot argument is loaded before the g_7f8b30 store
void FUN_464160(int slot)
{
    int t = g_7f8afc;
    g_7f8b28 = 0x78;
    int secs = (0 > t ? 0 : t) / 10000;
    g_7f8b30 = secs * 20 / 7;
    FUN_462f10((short)secs / 8, slot, 0);
}

void FUN_4642c0(int slot)
{
    int t = g_7f8afc;
    int secs = (0 > t ? 0 : t) / 10000;
    short rank = (short)secs / 8;
    int score = FUN_45dce0(rank, secs);
    g_7f8b30 = secs * 20 / 7;
    g_7f8b28 = 0x78;
    FUN_462f10(rank, slot, score / 10000);
}

extern int g_7f8ab0;
extern short g_7f8ab4;
extern short g_7f8ab6;

// NONMATCHING: float temporaries in other xmm registers, f zeroed before the first compare
void FUN_462ff0(int slot)
{
    int t = g_7f8afc;
    int secs = (0 > t ? 0 : t) / 10000;
    float ratio = (float)g_7f8ab0 / (float)(short)(g_7f8ab6 - g_7f8ab4);
    Car_464d20 *car = g_799d18_q;
    short rank = FUN_45c990(secs);
    int raw;
    if (rank == 7)
    {
        raw = 0;
        if (ratio >= 0.9f)
            raw = (int)((ratio - 0.9f) * g_628244 * 3e+05f);
        float f;
        float d = g_7f2514 - car->speed;
        if (d < g_628244)
            f = g_62806c;
        else
        {
            f = 0.0f;
            if (d < 3e+01f)
            {
                f = (3e+01f - d) * 0.05f;
                if (f > g_62806c)
                    f = g_62806c;
            }
        }
        raw = raw - (int)(f * (-4e+05f)) + 800000;
    }
    else
        raw = t >= 0 ? t : 0;
    int score = FUN_45dce0(rank, raw);
    g_7f8b30 = (secs + secs / 2) * 10 / 7;
    g_7f8b28 = 0x78;
    FUN_462f10(rank, slot, score / 10000);
}

// NONMATCHING: the 700000 bonus path is laid out as ja/ucomiss in the EXE
void FUN_463150(int slot)
{
    int t = g_7f8afc;
    int raw = t < 0 ? 0 : t;
    int secs = raw / 10000;
    short rank = FUN_45c990(secs);
    if (rank == 7)
    {
        float f;
        float d = g_7f2514 - g_799d18_q->speed;
        if (d < g_628244)
            f = g_62806c;
        else
        {
            f = 0.0f;
            if (d < 3e+01f)
            {
                f = (3e+01f - d) * 0.05f;
                if (f > g_62806c)
                    f = g_62806c;
            }
        }
        raw += f == g_62806c ? 700000 : (int)(f * 7e+05f);
    }
    int score = FUN_45dce0(rank, raw);
    g_7f8b30 = secs * 20 / 7;
    g_7f8b28 = 0x78;
    FUN_462f10(rank, slot, score / 10000);
}

extern short g_7f23d0;
extern short g_7f23d2;
extern short g_7f23d4;

// NONMATCHING: float scheduling (the EXE multiplies by 300000 before the speed compare)
void FUN_463250(int *data, int slot)
{
    int t = g_7f8afc;
    Car_464d20 *car = g_799d18_q;
    int bonus = 0;
    int secs = (0 > t ? 0 : t) / 10000;
    short rank = FUN_45c990(secs);
    if (rank == 7)
    {
        float r = (float)g_7f2540 / (float)(g_7f2532 - g_7f2530) * g_628244;
        if (r > g_62806c)
            r = g_62806c;
        secs = 80;
        float d = *(float *)((char *)data + 0x134) - car->speed;
        bonus = (int)(r * 3e+05f);
        float f;
        if (d < g_628244)
            f = g_62806c;
        else
        {
            f = 0.0f;
            if (d < 3e+01f)
            {
                f = (3e+01f - d) * 0.05f;
                if (f > g_62806c)
                    f = g_62806c;
            }
        }
        bonus += (int)(f * 4e+05f);
    }
    int score = FUN_45dce0(rank, secs * 10000 + bonus);
    g_7f8b30 = (secs + secs / 2) * 10 / 7;
    g_7f8b28 = 0x78;
    FUN_462f10(rank, slot, score / 10000);
}

// NONMATCHING: secs = 80 placement and short compares
void FUN_4633a0(int slot)
{
    int t = g_7f8afc;
    int bonus = 0;
    int secs = (0 > t ? 0 : t) / 10000;
    short rank = FUN_45c990(secs);
    if (rank == 7)
    {
        secs = 80;
        if (!g_7f2504_j && !g_7f24ec)
            bonus = 400000;
        short a = g_7f23d2;
        short b = g_7f23d0;
        if (a > b)
        {
            short c = g_7f23d4;
            if (a >= c)
                bonus += (a - c + 6) * 50000;
            else
                bonus = (int)((float)(a - c) / (float)(c - b) * 3e+05f);
        }
    }
    int score = FUN_45dce0(rank, secs * 10000 + bonus);
    g_7f8b30 = (secs + secs / 2) * 10 / 7;
    g_7f8b28 = 0x78;
    FUN_462f10(rank, slot, score / 10000);
}

extern short g_7f1c50;
extern short g_7f1c52;
extern int g_7f2988;
int FUN_4f2b10();
int FUN_4f2b00();

// NONMATCHING: secs = 80 placement and short compares
void FUN_4634b0(int slot)
{
    int t = g_7f8afc;
    int bonus = 0;
    int secs = (0 > t ? 0 : t) / 10000;
    short rank = FUN_45c990(secs);
    if (rank == 7)
    {
        secs = 80;
        if (!g_7f2504_j && !g_7f24ec)
            bonus = 400000;
        short a = g_7f1cba;
        short b = g_7f1cb8;
        if (a > b)
        {
            short c = g_7f1cbc;
            if (a >= c)
                bonus += (a - c + 6) * 50000;
            else
                bonus += (int)((float)(a - c) / (float)(c - b) * 3e+05f);
        }
    }
    int score = FUN_45dce0(rank, secs * 10000 + bonus);
    g_7f8b30 = (secs + secs / 2) * 10 / 7;
    g_7f8b28 = 0x78;
    FUN_462f10(rank, slot, score / 10000);
}

// NONMATCHING: the EXE adds the two counters in another order and keeps bonus in ebp
void FUN_4635c0(int slot)
{
    int t = g_7f8afc;
    int secs = (0 > t ? 0 : t) / 10000;
    int n = FUN_4f2b10() - g_7f2988;
    n = FUN_4f2b00() + n;
    int bonus = 0;
    short rank = FUN_45c990(secs);
    if (rank == 7)
    {
        secs = 80;
        if (!g_7f2500_i && !g_7f2508_j)
            bonus = 25;
        if (!g_7f2504_j && !g_7f24f4)
            bonus += 25;
        int lim = g_7f1c52;
        if (n >= lim)
            bonus += (n - lim + 4) * 5;
        else
            bonus += (int)((float)(n - g_7f1c50) * 2e+01f / (float)(lim - g_7f1c50));
    }
    int score = FUN_45dce0(rank, (secs + bonus) * 10000);
    g_7f8b30 = (secs + secs / 2) * 10 / 7;
    g_7f8b28 = 0x78;
    FUN_462f10(rank, slot, score / 10000);
}

extern const float g_599440;
extern short g_7f8ade;
extern short g_7f8ae0;
extern short g_7f8ae2;
extern signed char g_7f8ae4;

void FUN_463840(int slot)
{
    int t = g_7f8afc;
    int secs = (0 > t ? 0 : t) / 10000;
    short rank = FUN_45c990(secs);
    int bonus = 0;
    if (rank == 7)
    {
        secs = 80;
        if (!g_7f24ec)
            bonus = 200000;
        float k = 0.016666668f;
        if (g_7f2504_j < 60)
            bonus += (int)(2e+05f * (k * (60 - g_7f2504_j)));
        if (g_7f2500_i < 60)
            bonus += (int)(3e+05f * (k * (60 - g_7f2500_i)));
    }
    int score = FUN_45dce0(rank, secs * 10000 + bonus);
    g_7f8b30 = (secs + secs / 2) * 10 / 7;
    g_7f8b28 = 0x78;
    FUN_462f10(rank, slot, score / 10000);
}

// NONMATCHING: 3052 loads the two short counters as dwords and folds the 800000 add
void FUN_464040(int slot)
{
    int t = g_7f8afc;
    int raw = t < 0 ? 0 : t;
    int secs = raw / 10000;
    short rank = FUN_45c990(secs);
    if (rank == 7)
    {
        short a = g_7f8ae0;
        short b = g_7f8ae2;
        secs = 80;
        if (b >= a)
            raw = (b - a) * 10000 + 0x46;
        else
        {
            float q = 7e+01f / (float)(a - g_7f8ade);
            raw = (int)(q * (float)(b - g_7f8ade));
        }
        raw -= (int)((float)(g_7f8ae4 * 10000) * g_599440);
        raw += 800000;
    }
    else
    {
        int lim = g_5b0038[rank];
        if (secs > lim)
        {
            secs = lim;
            raw = secs * 10000;
        }
    }
    int score = FUN_45dce0(rank, raw);
    g_7f8b30 = secs * 20 / 7;
    g_7f8b28 = 0x78;
    FUN_462f10(rank, slot, score / 10000);
}

extern signed char g_7f1ca0;
extern signed char g_7f1ca1;
extern signed char g_7f1ca2;
extern signed char g_7f1ca3;
struct Count_7f198c
{
    short a;
    short b;
    int c;
};
extern Count_7f198c g_7f198c_s;

void FUN_463df0(int slot)
{
    int t = g_7f8afc;
    int secs = (0 > t ? 0 : t) / 10000;
    int bonus = 0;
    short rank = FUN_45c990(secs);
    if (secs > 80)
        secs = 80;
    int base = secs * 10000;
    if (rank == 7)
    {
        signed char d = g_7f1ca3;
        int sum = g_7f1ca1 + d;
        signed char e = g_7f1ca2;
        if (d == e)
            bonus = 700000;
        else
            bonus = (int)((float)d / (float)e * 7e+05f);
        if (sum > g_7f1ca0)
            bonus += (int)((sum - g_7f1ca0) * 0.5f) * 10000;
    }
    int score = FUN_45dce0(rank, bonus + base);
    g_7f8b30 = secs * 20 / 7;
    g_7f8b28 = 0x78;
    FUN_462f10(rank, slot, score / 10000);
}

// NONMATCHING: the 700000 bonus path is laid out as ja/ucomiss in the EXE
void FUN_463f00(int *data, int slot)
{
    int t = g_7f8afc;
    int raw = t < 0 ? 0 : t;
    int secs = raw / 10000;
    short rank = FUN_45c990(secs);
    if (rank == 7)
    {
        float f;
        float d = *(float *)((char *)data + 0x134) - g_799d18_q->speed;
        if (d < g_628244)
            f = g_62806c;
        else
        {
            f = 0.0f;
            if (d < 3e+01f)
            {
                f = (3e+01f - d) * 0.05f;
                if (f > g_62806c)
                    f = g_62806c;
            }
        }
        raw += f == g_62806c ? 700000 : (int)(f * 7e+05f);
    }
    int score = FUN_45dce0(rank, raw);
    g_7f8b30 = secs * 20 / 7;
    g_7f8b28 = 0x78;
    FUN_462f10(rank, slot, score / 10000);
}

// NONMATCHING: 3052 reads the first short counter with a dword load
void FUN_4641d0(int slot)
{
    int t = g_7f8afc;
    int secs = (0 > t ? 0 : t) / 10000;
    short rank = FUN_45c990(secs);
    int bonus = 0;
    if (rank == 7)
    {
        short a = g_7f198c_s.a;
        short b = g_7f198c_s.b;
        secs = 80;
        if (a > b)
        {
            short c = (short)g_7f198c_s.c;
            if (a < c)
                bonus = (int)((float)(a - b) * 7e+05f / (float)(c - b));
            else
                bonus = (a - c + 14) * 50000;
        }
    }
    int score = FUN_45dce0(rank, secs * 10000 + bonus);
    g_7f8b30 = secs * 20 / 7;
    g_7f8b28 = 0x78;
    FUN_462f10(rank, slot, score / 10000);
}

struct Slot_7f8c80
{
    int used;
    short id;
};
extern int g_7f8c80[];
extern int g_7f8cbc[];
extern int g_7f8cf8[];
extern int g_7f8d34[];
extern int g_7f8cac;
extern short g_7f8c84;
extern int g_7f8ce8;
extern unsigned short g_7f8cc0;
extern short g_7f8cfc;
extern int g_7f8d24;
extern short g_7f8d38;
extern int g_7f8d60;
extern int *g_7f24d0_p;
extern int *g_7f24d4_p;
extern int *g_7f24d8;
extern int *g_7f24dc;
extern int g_64a9e8[];
extern int g_64aa00[];
extern int g_7f2524;
extern char g_7f8a64;
int FUN_450380(int);
struct Vec3_40f480
{
    float x, y, z;
};
struct Key_45b000
{
    int a;
    int b;
    short id;
    short pad;
    int fc;
};
struct Info_45b000
{
    int f0;
    int f4;
    Vec3_40f480 pos;
    char pad14[0x10];
    Vec3_40f480 c24;
    Vec3_40f480 c30;
    Vec3_40f480 c3c;
    Vec3_40f480 c48;
    char pad54[0x10];
};
struct __declspec(align(16)) Mat_449640
{
    float m[16];
};
struct Vec3_449640
{
    float x, y, z;
};
struct Slot_45b000
{
    int used;
    short id;
    short pad;
    Vec3_40f480 pos;
    Vec3_40f480 rot;
};
void FUN_43e570(Info_45b000 *out, Key_45b000 *key, int flags);
void FUN_40f180(Vec3_40f480 *out, const Vec3_40f480 *a, float ta, const Vec3_40f480 *b, float tb);
void FUN_40efa0(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *b);
float FUN_40eeb0(Vec3_40f480 *v);
void FUN_40eff0(Vec3_40f480 *out, const Vec3_40f480 *a, const Vec3_40f480 *b);
void FUN_449640(Vec3_449640 *out, Mat_449640 *m);

void FUN_40f180_o(Vec3_40f480 *out, const Vec3_40f480 *a, float ta, const Vec3_40f480 *b, float tb);
// NONMATCHING: our build shares the matrix stack slot with info; the EXE keeps all locals apart (0x118 frame)
void FUN_45b000(int *p, int id)
{
    Slot_45b000 *slot = (Slot_45b000 *)p;
    Vec3_40f480 fwd;
    Vec3_40f480 up;
    Vec3_40f480 side;
    Key_45b000 key;
    Vec3_40f480 m0;
    Vec3_40f480 m1;
    Vec3_40f480 m2;
    Vec3_40f480 m3;
    Mat_449640 mat;
    Info_45b000 info;
    key.a = 0;
    key.b = 0;
    key.id = slot->id;
    FUN_43e570(&info, &key, id);
    slot->pos = info.pos;
    slot->pos.y += 4.0f;
    FUN_40f180_o(&m0, &info.c24, 0.5f, &info.c3c, 0.5f);
    FUN_40f180_o(&m1, &info.c30, 0.5f, &info.c48, 0.5f);
    FUN_40f180_o(&m2, &info.c24, 0.5f, &info.c30, 0.5f);
    FUN_40f180_o(&m3, &info.c3c, 0.5f, &info.c48, 0.5f);
    FUN_40efa0(&fwd, &m1, &m0);
    FUN_40efa0(&side, &m3, &m2);
    FUN_40eeb0(&fwd);
    FUN_40eeb0(&side);
    FUN_40eff0(&up, &side, &fwd);
    mat.m[0] = fwd.x;
    mat.m[1] = fwd.y;
    mat.m[2] = fwd.z;
    mat.m[4] = up.x;
    mat.m[5] = up.y;
    mat.m[6] = up.z;
    mat.m[8] = side.x;
    mat.m[9] = side.y;
    mat.m[10] = side.z;
    FUN_449640((Vec3_449640 *)&slot->rot, &mat);
}

void FUN_461080(int v);
void FUN_4611d0(int v, unsigned short w);
void FUN_45b5b0(int v, unsigned short w);
void FUN_45c880(int v);
void FUN_45d710(int v);
void FUN_462e20(int a, short b, short c);
void FUN_45d830();
void FUN_45b520();

int FUN_4493c0_o();
// NONMATCHING: the EXE keeps the constant 1 in ebp for every return and store
int FUN_463950(Event_464350 *ev, short pos)
{
    if (!ev->f0 || ev->f0 > pos || ev->f2 >= 0)
        return 0;
    int ok = 1;
    switch (ev->f2)
    {
    case -1:
        FUN_46e4a0(0);
        return ok;
    case -2:
        FUN_46e4a0(1);
        return ok;
    case -3:
        FUN_460970(0, 2, ev->f4, 0x1e, -1);
        return ok;
    case -4:
        FUN_460970(1, 2, ev->f4, -1, 0x78);
        return ok;
    case -5:
    {
        int k = FUN_44dc50(FUN_450380(8));
        g_7f8cac = g_64a9e8[FUN_4493c0_o()];
        g_7f8c84 = ev->f4;
        g_7f8ce8 = g_64aa00[FUN_4493c0_o()];
        g_7f8cc0 = ev->f6;
        g_7f24d0_p = g_7f8c80;
        g_7f24d4_p = g_7f8cbc;
        FUN_45b000(g_7f8c80, -1);
        FUN_45b000(g_7f24d4_p, -1);
        g_7f24d8 = 0;
        g_7f24dc = 0;
        int s = FUN_44ddc0(k, g_7f8c84);
        if (s != -1)
        {
            g_7f8cfc = g_7f8c84;
            g_7f8d24 = g_64a9e8[FUN_4493c0_o()];
            g_7f8cf8[0] = 1;
            g_7f24d8 = g_7f8cf8;
            FUN_45b000(g_7f8cf8, s);
        }
        s = FUN_44ddc0(k, g_7f8cc0);
        if (s != -1)
        {
            g_7f8d38 = g_7f8cc0;
            g_7f8d60 = g_64aa00[FUN_4493c0_o()];
            g_7f8d34[0] = 1;
            g_7f24dc = g_7f8d34;
            FUN_45b000(g_7f8d34, s);
        }
        return ok;
    }
    case -6:
        switch (ev->f4)
        {
        case 0:
            FUN_45bd30(0xe5, 0x3c, 10);
            return ok;
        case 2:
            FUN_45bd30(0xe7, 0x3c, 10);
            return ok;
        case 6:
            FUN_45bd30(0xe6, 0x3c, 10);
            return ok;
        case 7:
        case 24:
            FUN_45bd30(0xe9, 0x3c, 10);
            return ok;
        case 8:
        case 23:
            if (ev->f6 == 1)
            {
                FUN_45bd30(0xeb, 0x3c, 10);
                return ok;
            }
            FUN_45bd30(0xea, 0x3c, 10);
            return ok;
        case 9:
            FUN_45bd30(0xde, 0x3c, 10);
            return ok;
        case 11:
            FUN_45bd30(0xdd, 0x3c, 10);
            return ok;
        case 15:
            FUN_45bd30(0xe0, 0x3c, 10);
            return ok;
        case 16:
        case 25:
            FUN_45bd30(0xe3, 0x3c, 10);
            return ok;
        case 19:
            FUN_45bd30(0xe1, 0x3c, 10);
            return ok;
        case 14:
            FUN_45bd30(0xe2, 0x3c, 10);
            return ok;
        case 20:
            FUN_45bd30(0xe4, 0x3c, 10);
            return ok;
        case 22:
            FUN_45bd30(0xdf, 0x3c, 10);
            return ok;
        }
        return ok;
    case -10:
        FUN_461080(ev->f4);
        return ok;
    case -13:
        FUN_45c880(ev->f4);
        return ok;
    case -11:
        FUN_4611d0(ev->f4, ev->f6);
        return ok;
    case -12:
        FUN_45b5b0(ev->f4, ev->f6);
        return ok;
    case -15:
        FUN_462e20(ev->f4, ev->f6, ev->f8);
        return ok;
    case -16:
        g_7f2528 = 0;
        g_7f2524 = 0;
        return ok;
    case -14:
        FUN_45d710(ev->f4);
        return ok;
    case -17:
        FUN_45d830();
        return ok;
    case -18:
        FUN_45b520();
        return ok;
    case -19:
        g_7f8a64 = (char)ev->f4;
        return ok;
    }
    return ok;
}

extern int g_7f8a74;

void FUN_45c880(int kind)
{
    int i;
    switch (kind)
    {
    case 19:
        for (i = 0; i < 40; i++)
            FUN_4401d0(i + 0x134);
        break;
    case 17:
        for (i = 0; i < g_7f8a74 / 2; i++)
            FUN_4401d0(i + 0x134);
        break;
    }
}

struct Step_45d710
{
    char pad0[4];
    short f4;
    signed char f6;
    char pad7;
};
extern char g_644c28[];
extern char g_63ee68[];
extern Step_45d710 *g_7f24b8;
extern int g_7f24bc;
extern int g_7f24c0;
extern int g_7f24c4;
extern int g_7f250c;
int FUN_45d470(Step_45d710 *s);
void FUN_45d710(int v);

struct Car_45b520
{
    char pad0[0x5c];
    char pos5c[0x168];
    float f1c4;
    char pad1c8[0x2c];
    int f1f4;
    char pad1f8[0x12c];
    int f324;
    char pad328[0x830];
    int fb58;
    char padb5c[0x100];
    unsigned fc5c;
};
struct CarSlot_799b38
{
    Car_45b520 *car;
    char pad[0x38];
};
extern CarSlot_799b38 g_799b38_c[];
extern Car_45b520 *g_799d18_b;
extern int g_680ad4;
extern int g_680ad8;
extern const float g_5a460c;
extern const float g_5afd28;
extern int g_7f8a50;
struct Vec3_470240
{
    float x, y, z;
};
int FUN_470240(char *pos, int a, Vec3_470240 *p, Vec3_470240 *d, float *speed);


struct Fx_461080
{
    float r, g, b;
    float x, y, z;
    int kind;
    int count;
    int f20;
    int f24;
};
struct Info_4f0bd0;
void FUN_4f0bd0(int i, int k, const Info_4f0bd0 *info);

// NONMATCHING: 3052 hoists the shared colour/offset stores out of the two cases
void FUN_461080(int kind)
{
    Fx_461080 fx;
    int i;
    switch (kind)
    {
    case 19:
        fx.r = (-99999.9f);
        fx.g = (-99999.9f);
        fx.b = (-99999.9f);
        fx.x = 0.0f;
        fx.y = 0.0f;
        fx.z = 0.0f;
        fx.kind = 0x12;
        fx.count = 8;
        fx.f20 = 7;
        fx.f24 = 0;
        for (i = 0; i < 40; i++)
            FUN_4f0bd0(i + 0x134, 0x61, (const Info_4f0bd0 *)&fx);
        break;
    case 17:
    {
        fx.r = (-99999.9f);
        fx.g = (-99999.9f);
        fx.b = (-99999.9f);
        fx.x = 0.0f;
        fx.y = 0.0f;
        fx.z = 0.0f;
        fx.kind = 0x15;
        fx.count = 9;
        fx.f20 = 0;
        fx.f24 = 0;
        int a = FUN_45c8e0(((unsigned short *)g_7f24d0_p)[2], ((unsigned short *)g_7f24d4_p)[2], 0xe);
        int n = (a + FUN_45c8e0(((unsigned short *)g_7f24d0_p)[2], ((unsigned short *)g_7f24d4_p)[2], 0x16)) / 2;
        for (i = 0; i < n; i++)
            FUN_4f0bd0(i + 0x134, 0x4b, (const Info_4f0bd0 *)&fx);
        break;
    }
    }
}

extern int g_7f246c;

// NONMATCHING: LTCG passes pos in edx (eax in the EXE); the EXE zeroes two groups from two registers
void FUN_45c0e0(int pos, int mode)
{
    g_7f24ec = 0;
    g_7f24f0 = 0;
    g_7f24f4 = 0;
    g_7f24f8 = 0;
    g_7f24fc = 0;
    g_7f2500_i = 0;
    g_7f246c = pos;
    g_7f2504_j = 0;
    g_7f2428 = mode;
    g_7f2434[0] = -1;
    g_7f2470 = 0;
    g_7f2474 = 0;
    g_7f24e8 = 0;
    g_7f24e0 = 4e+02f;
    g_7f2508_j = 0;
    if (mode == 3)
    {
        g_7f24c8++;
        g_7f24d0_p = 0;
        g_7f24d4_p = 0;
    }
}

extern int g_7f8a90;
extern int g_7f8a94;
extern int g_7f8a98;
extern int g_7f8a9c;
extern int g_7f8aa0;
extern int g_7f8aa4;
extern int g_7f8aa8;
extern short g_7f8aac;

void FUN_45e5b0(short a, short b)
{
    g_7f8a90 = 1;
    g_7f8a94 = 0;
    g_7f8a98 = 0;
    g_7f8a9c = 0;
    g_7f8aa0 = 0;
    g_7f8aa4 = 0;
    g_7f8aa8 = 0;
    g_7f8ab4 = a;
    g_7f8ab6 = b;
    g_7f8ab0 = 0;
    g_7f8aac = 0;
    g_7f1978 = 0;
    g_7f8afc = 0;
    g_7f1c3c = 0;
}

struct CarPos_462e20
{
    char pad0[0x14];
    float pos[3];
};
struct Pos3_7f8a84
{
    float v[3];
};
extern short g_7f8a78;
extern short g_7f8a7a;
extern char g_7f8a7c;
extern int g_7f8a80;
extern Pos3_7f8a84 g_7f8a84_p;
extern float g_7f8b44;
extern void (*g_7f2524_f)();
extern void (*g_7f2528_f)();
extern CarPos_462e20 *g_799d18_p;
void FUN_461940();
void FUN_45ca70();

// NONMATCHING: LTCG passes kind in eax (edx in the EXE)
void FUN_462e20(int kind, short a, short b)
{
    switch (kind)
    {
    case 19:
        FUN_45d040(a, b, 0x32, 0x28);
        g_7f2528_f = FUN_461940;
        break;
    case 17:
    {
        g_7f8a7a = b;
        g_7f8a78 = a;
        g_7f8a80 = 14;
        g_7f8a7c = 0;
        const int *src = (const int *)g_799d18_p->pos;
        ((int *)&g_7f8a84_p)[0] = src[0];
        ((int *)&g_7f8a84_p)[1] = src[1];
        ((int *)&g_7f8a84_p)[2] = src[2];
        g_7f8b44 = 0.0f;
        g_7f2524_f = FUN_45ca70;
        break;
    }
    }
}

extern short g_7f8ad8;
extern short g_7f8ada;
extern short g_7f8adc;
extern int g_7f8af0;
extern int g_7f8af4;
extern int g_7f8af8;

void FUN_45d040(short a, short b, short c, unsigned short d)
{
    g_7f8ae0 = c;
    g_7f8ae2 = 0;
    g_7f8af0 = 0;
    g_7f8ad8 = a;
    g_7f8ada = b;
    g_7f8af4 = -1;
    g_7f8af8 = 1;
    g_7f8ade = d;
    g_7f8adc = (signed char)FUN_45c8e0(a, b, 0x12);
}

struct Car_45d0f0
{
    char pad0[4];
    unsigned char flags;
    char pad5[0x5f];
    short pos;
    char pad66[0xb00];
    short fb66;
};
struct CarSlot_45d0f0
{
    Car_45d0f0 *car;
    char pad[0x38];
};
extern CarSlot_45d0f0 g_799b38_f[];
extern short g_7f197c;
extern short g_7f197e;
extern int g_7f1980;
extern int g_7f1984;
extern int g_7f1988;
void FUN_429780(int id, int *a, int *b);

void FUN_45d0f0(short a, unsigned short b, unsigned short c, unsigned short d)
{
    g_7f197c = a;
    g_7f197e = b;
    g_7f198c_s.a = 0;
    FUN_429780(0x2c00e5, &g_7f1980, &g_7f1984);
    *(short *)&g_7f198c_s.c = d;
    g_7f198c_s.b = c;
    g_7f1988 = 0;
    for (int i = 1; i < 24; i++)
    {
        if ((g_79fb48[i + 8] & 3) != 2)
            continue;
        Car_45d0f0 *car = g_799b38_f[i + 8].car;
        if (car->flags & 1)
            continue;
        short p = car->pos;
        if (p >= a && p <= (short)b)
            car->fb66 = 0;
    }
}

struct Times_4f0030
{
    char pad0[0xe];
    short lap[7];
    short best[7];
    char rest[0x1c];
};
Times_4f0030 *FUN_4f0030(void *src, int i);
extern Times_4f0030 g_7f23e0_t;
extern short g_7f23cc;
extern short g_7f23ce;
extern int g_7f23d8;

void FUN_45b300(short a, short b, unsigned short c, unsigned short d)
{
    g_7f23ce = b;
    g_7f23cc = a;
    g_7f23d0 = c;
    g_7f23d8 = 0;
    g_7f23d4 = d;
    g_7f23d2 = 0;
    g_7f23e0_t = *FUN_4f0030((char *)g_799d18_q + 0x5c, 0);
    for (int k = 0; k < 7; k++)
        g_7f23e0_t.lap[k] = 0x118;
    FUN_4ef870((int)&g_7f23e0_t);
}

struct Spawn_45b5b0
{
    unsigned short pos;
    unsigned char lane;
    char pad3;
    int model;
    unsigned char color;
    unsigned char f9;
    char pada[2];
};
struct Place_45b5b0
{
    int a;
    int b;
    unsigned short pos;
    unsigned char lane;
    char padb;
    int d;
};
struct Car_45b5b0
{
    char pad0[0x5c];
    Place_45b5b0 place;
    char pad6c[0x158];
    float f1c4;
    char pad1c8[0x2c];
    int f1f4;
    char pad1f8[0x66];
    unsigned short f25e;
    char pad260[0xc4];
    int f324;
    char pad328[0x830];
    int fb58;
    int fb5c;
    char padb60[4];
    short fb64;
    char padb66[0xe];
    char fb74;
    char padb75[0xe7];
    unsigned fc5c;
};
struct CarSlot_45b5b0
{
    Car_45b5b0 *car;
    char pad[0x38];
};
extern Spawn_45b5b0 g_64aad8[];
extern CarSlot_45b5b0 g_799b38_g[];
extern Car_45b5b0 *g_799d18_g5;
void FUN_46e830(Car_45b5b0 *car, int idx, int model, unsigned char color, Vec3_470240 a, Vec3_470240 b,
                Place_45b5b0 *p, int z, unsigned short lane, int one);

// NONMATCHING: first draft; slot search and the by-value vector arguments are laid out differently
void FUN_45b5b0(int group, unsigned short off)
{
    Car_45b5b0 *me = g_799d18_g5;
    Spawn_45b5b0 *e = &g_64aad8[group * 10];
    for (int n = 0; n < 8; n++, e++)
    {
        Place_45b5b0 p = me->place;
        p.pos = e->pos + off;
        p.lane = e->lane;
        if ((short)e->pos < 0)
            break;
        int k;
        for (k = 1; k < g_680ad8; k++)
        {
            if (!(g_79fb48[g_680ad4 + k + 8] & 3))
                break;
        }
        if (k == g_680ad8)
            break;
        int idx = g_680ad4 + k + 8;
        float speed;
        Vec3_470240 d;
        Vec3_470240 a;
        if (!FUN_470240((char *)&p, 0, &a, &d, &speed))
            break;
        FUN_440110(idx, 0x59);
        Car_45b5b0 *c = g_799b38_g[idx].car;
        FUN_46e830(c, idx, e->model, e->color, a, d, &p, 0, me->f25e + p.pos, 1);
        c->f324 = 6;
        c->fc5c = (c->fc5c & ~1u) | 0x40000;
        c->f25e = me->f25e;
        c->fb64 = 0;
        c->fb74 = e->f9;
        c->fb58 = 0x12;
        c->fb5c = 0x12;
        c->f1c4 = 0.0f;
        c->f1f4 = 0;
    }
    g_7f8a50 = 0;
}

struct Car_45f5d0
{
    char pad0[0x64];
    short f64;
    char pad66[0x2be];
    int f324;
    char pad328[2];
    unsigned char f32a;
};
struct CarSlot_45f5d0
{
    Car_45f5d0 *car;
    char pad[0x38];
};
extern CarSlot_45f5d0 g_799b38_s5f[];
extern Car_45f5d0 *g_799d18_s5f;
struct Mission_7f89a8
{
    int list[40];
    short f48;
    short f4a;
    short f4c;
    short f4e;
    short f50;
    short f52;
    short count;
    short f56;
    short f58;
    short f5a;
    short f5c;
    short f5e;
    short f60;
    short f62;
};
extern Mission_7f89a8 g_7f89a8;

// NONMATCHING: the EXE spills me to the stack for the f32a read; we reload g_799d18
void FUN_45f5d0(short a, short b)
{
    Car_45f5d0 *me = g_799d18_s5f;
    g_7f89a8.f4c = a;
    g_7f89a8.f4e = b;
    g_7f89a8.f48 = 0;
    g_7f89a8.f4a = me->f64;
    g_7f89a8.count = 0;
    for (int i = 0; i < 24; i++)
    {
        if ((g_79fb48[i + 9] & 3) == 2 && g_799b38_s5f[i + 9].car->f324 == 6)
            g_7f89a8.list[g_7f89a8.count++] = i + 9;
    }
    short n = g_7f89a8.count + 1;
    g_7f89a8.f58 = n;
    g_7f89a8.f56 = n;
    g_7f89a8.f5a = 0;
    g_7f89a8.f60 = me->f32a;
    g_7f89a8.f62 = n;
    g_7f89a8.f5c = 0;
    g_7f89a8.f5e = 0;
    FUN_45b520();
    g_7f1978 = 0;
    g_7f8afc = 0;
    g_7f1c3c = 0;
}

struct Slot_45b200
{
    int used;
    short id;
    short pad;
    float x, y, z;
    float rx, ry, rz;
    float ox, oy, oz;
    int model;
};
int FUN_44bea0();
void FUN_40a170(void *);
void FUN_40a290(float, float, float);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
void FUN_405360(int, int, int, int, int, int);
void FUN_4052b0();
void FUN_409ef0();
void FUN_40a010();
void FUN_4052c0();
extern float g_7f1c40;

void FUN_45b200(int *p)
{
    Slot_45b200 *slot = (Slot_45b200 *)p;
    if (!slot->used)
    {
        slot->used = 1;
        FUN_45b000(p, -1);
        slot->ox = 0.0f;
        slot->oy = 0.0f;
        slot->oz = 0.0f;
    }
    FUN_40a170((void *)FUN_44bea0());
    FUN_40a290(slot->x, slot->y, slot->z);
    FUN_40a410(slot->ry);
    FUN_40a3e0(slot->rx);
    FUN_40a440(slot->rz);
    FUN_40a290(slot->ox, slot->oy + g_7f1c40, slot->oz);
    FUN_405360(slot->model, 0, 0, 0, -1, 0);
}

void FUN_45b2a0()
{
    if (!g_7f24d0_p || !g_7f24d4_p)
        return;
    FUN_4052b0();
    FUN_409ef0();
    FUN_45b200(g_7f24d0_p);
    FUN_45b200(g_7f24d4_p);
    if (g_7f24d8)
        FUN_45b200(g_7f24d8);
    if (g_7f24dc)
        FUN_45b200(g_7f24dc);
    FUN_40a010();
    FUN_4052c0();
}

static __forceinline int course_45c7e0(int key)
{
    Mission_7f2504 *e = &g_7f2548_m[FUN_44c940(key)];
    if (e->course != 0xff)
    {
        int course = FUN_45c160(key, e->course);
        e->f4 = course;
        return course;
    }
    return FUN_45c2c0(key);
}

int FUN_45c7e0(int key)
{
    FUN_44c940(key);
    int course = course_45c7e0(key);
    if (course < 15)
        return 0;
    switch (course)
    {
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
        return 1;
    case 22:
    case 23:
    case 24:
    case 25:
    case 31:
    case 32:
    case 33:
    case 34:
    case 35:
        return 2;
    case 36:
    case 37:
    case 38:
    case 39:
    case 40:
        return 3;
    }
    return 0;
}

KEEP_FUNCTION(FUN_45c7e0)

struct Car_45e050
{
    char pad0[0x68];
    int key;
};
extern Car_45e050 *g_799d18_s5e;
extern int g_7f24cc;
extern Event_464350 g_5a94d8_e[][32];
extern Event_464350 g_5ac818_e[][32];

// NONMATCHING: the EXE builds the table pointer in ecx (shl per branch) and keeps the count in eax
void FUN_45e050()
{
    int course = course_45c7e0(g_799d18_s5e->key);
    Event_464350 *ev;
    if (!g_78024c)
        ev = (Event_464350 *)&g_5a94d8[course * 0x140];
    else
        ev = (Event_464350 *)&g_5ac818[course * 0x140];
    int n = 0;
    g_7f24cc = n;
    for (int i = 0; ev[i].f0 > 0 && i < 32; i++)
    {
        if (ev[i].f2 > 0 && ev[i].f4 >= 0 && ev[i].f4 < 26)
            g_7f24cc = ++n;
    }
}

static __forceinline void model_45eca0(int id)
{
    FUN_405360(id, 0, 0, 0, -1, 0);
}

void FUN_45eca0()
{
    int key = g_799d18_s5e->key;
    int course = course_45c7e0(key);
    FUN_4052b0();
    FUN_409ef0();
    FUN_40a170((void *)FUN_44bea0());
    FUN_40a290(0.0f, 0.1f, 0.0f);
    if (course >= 15)
    {
        switch (course)
        {
        case 15:
            model_45eca0(0xfb0001);
            break;
        case 16:
            model_45eca0(0xf50001);
            break;
        case 17:
            model_45eca0(0xf40002);
            break;
        case 18:
            model_45eca0(0xf80001);
            break;
        case 20:
            model_45eca0(0xfc0001);
            break;
        case 26:
            model_45eca0(0x1020001);
            break;
        case 31:
            model_45eca0(0x1020002);
            break;
        case 32:
            model_45eca0(0xfa0002);
            break;
        case 28:
            model_45eca0(0x100000a);
            break;
        case 29:
            model_45eca0(0x1010003);
            model_45eca0(0x1010004);
            break;
        }
    }
    else
    {
        switch (FUN_44dc50(key))
        {
        case 20:
            model_45eca0(0xf40001);
            break;
        case 25:
            model_45eca0(0xfa0001);
            break;
        case 29:
            model_45eca0(0x1020003);
            break;
        }
    }
    FUN_40a010();
    FUN_4052c0();
}

void FUN_45e9b0()
{
    int key = g_799d18_s5e->key;
    int course = course_45c7e0(key);
    if (course != 15 && course != 17 && course != 19 && course != 21 && course != 31 && course != 27 &&
        course != 37 && course != 28 && course != 38 && course != 29 && course != 34 && course != 30 &&
        course != 35 && course != 40)
        return;
    FUN_4052b0();
    FUN_409ef0();
    FUN_40a170((void *)FUN_44bea0());
    FUN_40a290(0.0f, 0.1f, 0.0f);
    switch (course)
    {
    case 15:
        model_45eca0(0x5e0004);
        model_45eca0(0x5e0003);
        break;
    case 17:
        model_45eca0(0x610003);
        model_45eca0(0x610004);
        break;
    case 19:
        model_45eca0(0x5a0004);
        model_45eca0(0x5a0003);
        break;
    case 21:
        model_45eca0(0x5f0003);
        break;
    case 31:
        model_45eca0(0x620005);
        break;
    case 27:
        model_45eca0(0x630004);
        break;
    case 37:
        model_45eca0(0x630005);
        break;
    case 28:
    case 38:
        model_45eca0(0x640003);
        break;
    case 29:
        model_45eca0(0x660003);
        model_45eca0(0x660004);
        break;
    case 34:
        model_45eca0(0x660004);
        break;
    case 30:
    case 40:
        model_45eca0(0x650006);
        model_45eca0(0x650007);
        break;
    case 35:
        model_45eca0(0x650006);
        model_45eca0(0x650008);
        break;
    }
    FUN_40a010();
    FUN_4052c0();
}

extern const char g_5afd68[];
extern const char g_5afd78[];
extern const char g_5afd88[];
extern const char g_5afd98[];
extern const char g_5afda8[];
extern const char g_5afdb8[];
extern const char g_5afdc8[];
extern const char g_5afdd8[];
extern const char g_5afde8[];
extern const char g_5afdf8[];
extern const char g_5afe08[];
extern const char g_5afe18[];
extern const char g_5afe28[];
extern const char g_5afe38[];
extern const char g_5afe48[];
extern const char g_5afe58[];
extern const char g_5afe68[];
extern const char g_5afe78[];
extern const char g_5afe88[];
extern const char g_5afe98[];
extern const char g_5afea8[];
extern const char g_5afeb8[];
extern const char g_5afec8[];
extern const char g_5afed8[];
extern const char g_5afee8[];
extern const char g_5afef8[];
extern const char g_5aff08[];
extern const char g_5aff18[];
extern const char g_5aff28[];
extern const char g_5aff38[];
extern const char g_5aff48[];
extern const char g_5aff58[];
extern const char g_5aff68[];
extern const char g_5aff78[];
extern const char g_5aff88[];
extern const char g_5aff98[];
extern const char g_5affa8[];
extern const char g_5affb8[];
extern const char g_5affc8[];
extern const char g_5affd8[];
extern const char g_5affe8[];
extern const char g_5afff8[];
extern const char g_5b0008[];
extern const char g_5b0018[];
extern const char g_5b0028[];

const char *FUN_45c470(int key)
{
    int v = FUN_44dc50(key);
    int course = course_45c7e0(key);
    if (course >= 15)
    {
        if (!g_78024c)
        {
            switch (course)
            {
            case 15:
                return g_5b0028;
            case 18:
                return g_5b0018;
            case 20:
                return g_5b0008;
            case 21:
                return g_5afff8;
            case 23:
                return g_5affe8;
            case 26:
                return g_5affd8;
            case 27:
                return g_5affc8;
            case 28:
                return g_5affb8;
            case 30:
                return g_5affa8;
            case 31:
                return g_5aff98;
            case 32:
                return g_5aff88;
            case 33:
                return g_5aff78;
            case 34:
                return g_5aff68;
            case 35:
                return g_5aff58;
            case 36:
                return g_5aff48;
            case 37:
                return g_5aff38;
            case 38:
                return g_5aff28;
            case 39:
                return g_5aff18;
            case 40:
                return g_5aff08;
            }
        }
        else
        {
            switch (course)
            {
            case 15:
            case 17:
            case 19:
            case 27:
            case 28:
            case 29:
            case 30:
            case 31:
            case 34:
            case 35:
                return 0;
            case 16:
                return g_5afef8;
            case 18:
                return g_5afee8;
            case 20:
                return g_5afed8;
            case 21:
                return g_5afec8;
            case 22:
                return g_5afeb8;
            case 23:
                return g_5afea8;
            case 24:
                return g_5afe98;
            case 25:
                return g_5afe88;
            case 26:
                return g_5afe78;
            case 32:
                return g_5afe68;
            case 33:
                return g_5afe58;
            case 38:
                return g_5afe58;
            case 36:
                return g_5afe48;
            case 37:
                return g_5afe38;
            case 39:
                return g_5afe28;
            case 40:
                return g_5afe18;
            }
        }
    }
    else if (!g_78024c)
    {
        switch (v)
        {
        case 21:
            return g_5afe08;
        case 15:
        case 20:
        case 25:
        case 29:
            return 0;
        case 16:
            return g_5afdf8;
        case 17:
            return g_5afde8;
        case 18:
            return g_5afdd8;
        case 19:
            return g_5afdc8;
        case 22:
            return g_5afdb8;
        case 23:
            return g_5afda8;
        case 24:
            return g_5afd98;
        case 26:
            return g_5afd88;
        case 27:
            return g_5afd78;
        case 28:
            return g_5afd68;
        }
    }
    return 0;
}
KEEP_FUNCTION(FUN_45c470)

struct FVec3_43f370;
struct Vec3;
short FUN_43f370(const FVec3_43f370 *v);
float FUN_40f140(const Vec3_40f480 *a, const Vec3_40f480 *b);
int FUN_44f0f0(int type, unsigned short code);
void FUN_40a2d0(const Vec3 *v);
void FUN_40a0d0(void *m);
void FUN_409f30();
struct D3DXVECTOR3
{
    float x, y, z;
};
void FUN_40a7d0(D3DXVECTOR3 *out, const D3DXVECTOR3 *v);

struct Car_4611d0
{
    char pad0[0x40];
    Vec3_40f480 pos;
    char pad4c[4];
    float speed;
    char pad54[0x5c - 0x54];
    int kind;
    char pad60[0x68 - 0x60];
    float rx;
    float ry;
    float rz;
    char pad74[0xa4 - 0x74];
    int base;
    char pada8[0xb4 - 0xa8];
    float fb4;
    float fb8;
    float fbc;
    float fc0;
};
struct Slot_4611d0
{
    Car_4611d0 *car;
    char pad[0x38];
};
struct Pair_7f1cc8
{
    Car_4611d0 *a;
    Car_4611d0 *b;
    float ax;
    float az;
    float bx;
    float bz;
    float dist;
    Vec3_449800 dir;
    int f28;
};
struct Speed_5afb58
{
    float a;
    float b;
    float c;
    float split;
};
struct Mark_7f24d0
{
    int f0;
    unsigned short pos;
};
extern Slot_4611d0 g_799b38_t[];
extern Pair_7f1cc8 g_7f1cc8[20];
extern int g_7f8a74;
extern Mark_7f24d0 *g_7f24d0_m;
extern Mark_7f24d0 *g_7f24d4_m;
extern Speed_5afb58 g_5afb58[];

// NONMATCHING: first draft: EXE tests v == 16 first, keeps me in esi, 0x184 frame and other loop registers
void FUN_4611d0(int v, unsigned short w)
{
    Car_45e050 *me = g_799d18_s5e;
    switch (v)
    {
    case 16:
    {
        Speed_5afb58 *e = &g_5afb58[w];
        int idx = 0;
        int count = (signed char)FUN_45c8e0(g_7f24d0_m->pos, g_7f24d4_m->pos, 0xb);
        int n = count;
        int loop = FUN_44f0f0(FUN_44dc50(me->key), g_7f24d0_m->pos);
        int total = count;
        if (loop)
            n = count / 2;
        float sp[83];
        int i = 0;
        for (Slot_4611d0 *sl = &g_799b38_t[32]; sl < &g_799b38_t[308]; sl++, i++)
        {
            if ((g_79fb48[i + 32] & 3) != 2)
                continue;
            Car_4611d0 *c = sl->car;
            if (c->kind != 0xb)
                continue;
            if (idx == 0)
            {
                int n1 = (int)((float)n * e->split);
                c->speed = (float)c->base;
                float step = (e->b - e->a) / (float)n1;
                int k;
                for (k = 0; k < n1; k++)
                    sp[k] = ((float)k * step + e->a) * c->speed;
                int n2 = n - n1;
                float step2 = (e->c - e->b) / (float)n2;
                for (k = 0; k < n2; k++)
                    sp[n1 + k] = ((float)k * step2 + e->b) * c->speed;
            }
            c->speed = sp[idx];
            if (2.5f > sp[idx] * 3.0f)
                c->speed = 0.8333333f;
            float t = c->speed * 3.0f;
            FUN_409f30();
            FUN_40a2d0((const Vec3 *)&c->pos);
            FUN_40a440(c->rz);
            FUN_40a410(c->ry);
            FUN_40a3e0(c->rx);
            D3DXVECTOR3 in;
            D3DXVECTOR3 out;
            in.x = t;
            in.y = 0.0f;
            in.z = 0.0f;
            FUN_40a7d0(&out, &in);
            c->fb4 = out.x;
            c->fb8 = out.z;
            in.x = 0.0f - t;
            FUN_40a7d0(&out, &in);
            c->fbc = out.x;
            c->fc0 = out.z;
            FUN_40a010();
            idx++;
            if (loop && idx == n)
                idx = 0;
            if (idx == total)
                return;
        }
        break;
    }
    case 17:
    {
        memset(g_7f1cc8, 0, sizeof(g_7f1cc8));
        int half = 0;
        int pairs = 0;
        g_7f8a74 = 0;
        int i = 0;
        int base = 0;
        for (Slot_4611d0 *sl = &g_799b38_t[32]; sl < &g_799b38_t[308]; sl++, i++)
        {
            if ((g_79fb48[i + 32] & 3) != 2)
                continue;
            Car_4611d0 *c = sl->car;
            short p = FUN_43f370((const FVec3_43f370 *)&c->pos);
            if (c->kind != 0xe && c->kind != 0x16)
                continue;
            if (p < (short)g_7f24d0_m->pos || p > (short)g_7f24d4_m->pos)
                continue;
            g_7f8a74++;
            ((Car_4611d0 **)g_7f1cc8)[half + base] = c;
            if (half == 1)
            {
                pairs++;
                base += 11;
            }
            half ^= 1;
        }
        Pair_7f1cc8 *pr = g_7f1cc8;
        for (int k = pairs; k > 0; k--, pr++)
        {
            pr->dist = FUN_40f140(&pr->a->pos, &pr->b->pos);
            Vec3_40f480 d;
            FUN_40efa0(&d, &pr->a->pos, &pr->b->pos);
            FUN_449800(&pr->dir, (Vec3_449800 *)&d);
            pr->dir.z = 0.0f;
            pr->ax = pr->a->pos.x;
            pr->az = pr->a->pos.z;
            pr->bx = pr->b->pos.x;
            pr->bz = pr->b->pos.z;
        }
        for (int j = 0; j < pairs; j++)
        {
            if ((g_79fb48[j + 308] & 3) != 2)
                continue;
            Pair_7f1cc8 *q = &g_7f1cc8[j];
            Car_4611d0 *s = g_799b38_t[j + 308].car;
            Vec3_40f480 m;
            FUN_40f180(&m, &q->a->pos, 0.5f, &q->b->pos, 0.5f);
            m.y += 1.5f;
            FUN_409f30();
            FUN_40a2d0((const Vec3 *)&m);
            FUN_40a410(q->dir.y + 1.5707964f);
            FUN_40a3e0(q->dir.x);
            FUN_40a0d0(s);
            FUN_40a010();
            s->pos = m;
        }
        break;
    }
    }
}

struct Pos_469ff0
{
    float x, y, z;
};
struct D3DXMATRIX
{
    float m[16];
};
struct Car_45ca70
{
    char pad0[0x14];
    Pos_469ff0 pos;
    char pad20[0x40 - 0x20];
    Pos_469ff0 p40;
    char pad4c[0x54 - 0x4c];
    unsigned int f54;
    char pad58[0x74 - 0x58];
    float frame;
    char pad78[0xb0 - 0x78];
    int fb0;
    int fb4;
};
struct Slot_45ca70
{
    Car_45ca70 *car;
    char pad[0x38];
};
struct Pair_45ca70
{
    char pad0[0x28];
    unsigned int flags;
};
extern Car_45ca70 *g_799d18_v;
extern char *g_79f574_v;
extern Slot_45ca70 g_799b38_v[];
extern Pair_45ca70 g_7f1cc8_v[];
extern int g_7f8a74;
void FUN_429780(unsigned int id, int *outA, int *outB);
float FUN_449940(int a, int b, Pos_469ff0 *in, float *out);
void FUN_4289e0(unsigned int id, int colour, const D3DXMATRIX *m, int frame, float scale);
D3DXMATRIX *__stdcall FUN_4393a6(D3DXMATRIX *out, float x, float y, float z);

// NONMATCHING: first draft
void FUN_45ca70()
{
    Car_45ca70 *me = g_799d18_v;
    char *cam = g_79f574_v;
    FUN_409f90(cam + 0x140);
    unsigned int anim;
    float scale;
    for (int i = 0; i < g_7f8a74 / 2; i++)
    {
        unsigned int fl = g_7f1cc8_v[i].flags;
        if (fl & 1)
            continue;
        if ((g_79fb48[i + 308] & 3) != 2)
            continue;
        Car_45ca70 *s = g_799b38_v[i + 308].car;
        if (!(s->f54 & 1) && !fl)
            continue;
        int frame = (int)s->frame;
        int loop = 0;
        Pos_469ff0 p;
        if (!fl)
        {
            p = s->p40;
            anim = 0x2c0003;
            loop = 1;
            scale = 0.4f;
        }
        else if (fl & 2)
        {
            p = me->pos;
            p.y += 1.5f;
            anim = 0x2c0004;
            scale = 0.4f;
        }
        int n;
        FUN_429780(anim, (int *)&p, &n);
        if (!loop && frame == n)
            continue;
        FUN_449940(me->fb0, me->fb4, &p, (float *)&p);
        float k;
        if (1.1920929e-07f > (float)fabs(p.z))
            k = 0.0f;
        else
            k = *(float *)&me->fb0 * scale / (0.0f - p.z) * 0.03125f;
        D3DXMATRIX m;
        FUN_4393a6(&m, p.x, 0.0f - p.z, 0.0f);
        if (anim == 0x2c0004)
            FUN_4289e0(anim, 5, &m, frame, k);
        frame++;
        if (loop)
        {
            if (frame >= n)
                frame = 0;
        }
        else if (frame >= n)
            frame = n;
        s->frame = (float)frame;
    }
    FUN_40a010();
}
KEEP_FUNCTION(FUN_45ca70)

struct Spawn_7e16f8
{
    int f0;
    unsigned b0 : 1;
    unsigned b1 : 1;
    unsigned b2 : 1;
    unsigned b3 : 4;
    unsigned b7 : 4;
    unsigned b11 : 2;
    unsigned b13 : 5;
    unsigned b18 : 1;
    unsigned b19 : 4;
    unsigned b23 : 4;
    unsigned b27 : 3;
    unsigned b30 : 1;
    unsigned b31 : 1;
    char pad8[6];
    short se;
    short s10;
    char pad12[0x85c - 0x12];
};
struct Car_45a5d0
{
    int key;
    char pad4[0x11 - 4];
    unsigned char model;
    unsigned char paint;
    char pad13;
    Pos_469ff0 pos;
    Pos_469ff0 vel;
    short r[3];
    char pad32[0x5c - 0x32];
    int f5c;
    char pad60[0x64 - 0x60];
    short s64;
    char pad66[0x25e - 0x66];
    short s25e;
    short s260;
    char pad262[0x2f0 - 0x262];
    unsigned f2f0_0 : 1;
    unsigned f2f0_1 : 1;
    unsigned f2f0_2 : 5;
    unsigned f2f0_7 : 3;
    unsigned f2f0_10 : 22;
    char pad2f4[0xb08 - 0x2f4];
    float fb08;
    char padb0c[0xb58 - 0xb0c];
    int fb58;
    char padb5c[0xc5c - 0xb5c];
    unsigned c0 : 1;
    unsigned c1 : 8;
    unsigned c9 : 1;
    unsigned c10 : 1;
    unsigned c11 : 21;
    char padc60[0xd21 - 0xc60];
    unsigned char bd21;
    char padd22[0xdc8 - 0xd22];
    unsigned char bdc8;
    char paddc9[3];
    int fdcc;
    short sdd0;
    char paddd2[0x1050 - 0xdd2];
    float f1050;
};
extern Spawn_7e16f8 g_7e16f8[];
int FUN_4f53c0();
void FUN_4593f0(Pos_469ff0 *pos, Pos_469ff0 *vel, Pos_469ff0 *ang, int *mode, short *seg, Spawn_7e16f8 *e, int v);
short FUN_43d470(int dir);
float FUN_458460(int *mode, Pos_469ff0 *pos);
int __stdcall FUN_4493b0(float x);

// NONMATCHING: first draft
void FUN_45a5d0(Car_45a5d0 *car)
{
    FUN_4f53c0();
    Spawn_7e16f8 *e = &g_7e16f8[car->key - 8];
    int old = car->f5c;
    car->sdd0 = e->se;
    car->fdcc = e->f0;
    car->s260 = e->s10;
    Pos_469ff0 vel;
    Pos_469ff0 ang;
    FUN_4593f0(&car->pos, &vel, &ang, &car->f5c, &car->s260, e, FUN_4f53c0());
    if (!car->f5c && old)
    {
        if (car->s64 < 50)
            car->s25e += FUN_43d470(1);
        else
            car->s25e -= FUN_43d470(0);
    }
    if (car->f5c && !old)
    {
        if (car->s64 < 50)
            car->s25e += FUN_43d470(0);
        else
            car->s25e -= FUN_43d470(1);
    }
    car->vel = vel;
    car->s260 = car->s25e + car->s64;
    car->r[0] = (short)FUN_4493b0(ang.x * 10430.378f);
    car->r[1] = (short)FUN_4493b0(ang.y * 10430.378f);
    car->r[2] = (short)FUN_4493b0(ang.z * 10430.378f);
    car->bdc8 = e->b3;
    car->paint = e->b11;
    car->bd21 = e->b19;
    car->model = e->b13;
    if (e->b18)
        car->f2f0_1 = 0;
    car->f2f0_1 = e->b18;
    car->f2f0_2 = e->b23;
    car->f2f0_7 = e->b27;
    car->c9 = e->b30;
    car->c10 = e->b31;
    if (e->b0)
        car->c0 = 0;
    else
        car->c0 = 1;
    if (e->b2)
        car->fb58 = 0x12;
    car->fb08 = 0.0f;
    car->f1050 = FUN_458460(&car->f5c, &car->pos);
}
KEEP_FUNCTION(FUN_45a5d0)

struct Bonus_45e2f0;
struct Car_45f7f0
{
    int key;
    char pad4[0x11 - 4];
    signed char model;
    char pad12[0x68 - 0x12];
    int team;
    char pad6c[0x260 - 0x6c];
    unsigned short seg;
    char pad262[0x324 - 0x262];
    int kind;
};
struct CarSlot_45f7f0
{
    Car_45f7f0 *car;
    char pad[0x38];
};
struct Rival_7f8b00
{
    Car_45f7f0 *car;
    int rank;
};
extern Car_45f7f0 *g_799d18_r7;
extern CarSlot_45f7f0 g_799b38_r7[];
extern int g_7f89e8[];
extern int g_7f8a14[3];
extern int g_7f8a40;
extern int g_7f8a44;
extern Rival_7f8b00 g_7f8b00[3];
extern int g_5afc70[];
extern int g_7f24e8;
extern char g_5b01d8[];
int FUN_45e2f0(Bonus_45e2f0 *b);
void FUN_424940(int);
int FUN_487df0_r(int i);
void FUN_487d60(int i, int value);
int FUN_580f40();

#define ORD_45f7f0 (g_7f89a8.list + 16)
// NONMATCHING: first draft
void FUN_45f7f0()
{
    Car_45f7f0 *me = g_799d18_r7;
    int quiet = 0;
    switch (me->model)
    {
    case 2:
    case 3:
    case 5:
    case 8:
    case 9:
    case 12:
    case 15:
    case 17:
    case 18:
    case 24:
        quiet = 1;
        break;
    }
    FUN_45e2f0((Bonus_45e2f0 *)g_5b01d8);
    g_7f89a8.f58 = g_7f89a8.f56;
    g_7f8a40 = 0;
    ORD_45f7f0[0] = 8;
    int n = 1;
    for (int i = 0; i < g_7f89a8.count; i++)
    {
        int k = g_7f89a8.list[i];
        if ((g_79fb48[k] & 3) == 2)
        {
            Car_45f7f0 *c = g_799b38_r7[k].car;
            if (c->kind != 6)
                continue;
            if (c->team == me->team)
            {
                ORD_45f7f0[(short)n] = c->key;
                n++;
                continue;
            }
        }
        g_7f8a40++;
    }
    int cnt = (short)n;
    int last = cnt - 1;
    for (int a = 1; a <= last; a++)
    {
        for (int b = a; b < cnt; b++)
        {
            int x = ORD_45f7f0[a - 1];
            int y = ORD_45f7f0[b];
            if (g_799b38_r7[x].car->seg < g_799b38_r7[y].car->seg)
            {
                ORD_45f7f0[b] = x;
                ORD_45f7f0[a - 1] = y;
            }
        }
    }
    int idx = 0;
    while (idx < cnt && ORD_45f7f0[idx] != 8)
        idx++;
    short pos = (short)(g_7f8a40 + idx + 1);
    short prev = g_7f89a8.f58;
    g_7f89a8.f56 = pos;
    if (g_7f89a8.f5e > 0)
    {
        if (pos > prev)
        {
            int t = prev - g_7f8a40 - 1;
            g_7f89a8.f56 = prev;
            for (int j = last; j > t; j--)
                ORD_45f7f0[j] = ORD_45f7f0[j - 1];
            ORD_45f7f0[t] = 8;
            pos = g_7f89a8.f56;
            prev = g_7f89a8.f58;
        }
        g_7f89a8.f5e--;
    }
    if (g_7f89a8.f5c > 0)
        g_7f89a8.f5c--;
    else
    {
        if (cnt > 0)
            g_7f8a14[0] = ORD_45f7f0[0];
        else
            g_7f8a14[0] = 0x19a;
        if (cnt > 1)
            g_7f8a14[1] = ORD_45f7f0[1];
        else
            g_7f8a14[1] = 0x19a;
        if (cnt > 2)
            g_7f8a14[2] = ORD_45f7f0[2];
        else
            g_7f8a14[2] = 0x19a;
        g_7f89a8.f5c = 20;
    }
    int rank = g_7f8a40;
    for (int r = 0; r < 3; r++)
    {
        int id = g_7f8a14[r];
        g_7f8b00[r].car = 0;
        if (id == 0x19a || rank >= 3)
            break;
        if (id != 8)
        {
            g_7f8b00[r].car = g_799b38_r7[id].car;
            g_7f8b00[r].rank = rank;
        }
        rank++;
    }
    if (pos < prev)
    {
        FUN_424940(0x5c);
        pos = g_7f89a8.f56;
        prev = g_7f89a8.f58;
        g_7f89a8.f5e = 15;
    }
    g_7f8a44 = g_5afc70[pos];
    g_7f8afc = g_7f8a44 - g_7f24e8;
    if (pos < prev)
    {
        if (!quiet && FUN_487df0_r(1))
        {
            if ((float)FUN_580f40() * 3.051851e-05f >= 0.5f)
                FUN_487d60(1, 0x220000);
            else
                FUN_487d60(1, 0x220003);
        }
    }
    else if (!quiet && FUN_487df0_r(1) && g_7f89a8.f56 != 1)
        FUN_487d60(1, 0x220011);
}
#undef ORD_45f7f0
KEEP_FUNCTION(FUN_45f7f0)

struct Car_4628d0
{
    int key;
    unsigned char b4;
    char pad5[0x5c - 5];
    int kind;
    char pad60[0x1f8 - 0x60];
    float speed;
    char pad1fc[0x24c - 0x1fc];
    unsigned int f24c;
    unsigned int f250;
    unsigned int f254;
    unsigned int f258;
    char pad25c[0x260 - 0x25c];
    unsigned short seg;
    char pad262[0x2a8 - 0x262];
    unsigned int f2a8;
    char pad2ac[0x3f8 - 0x2ac];
    int f3f8;
    int f3fc;
    char pad400[0xd36 - 0x400];
    signed char bd36;
};
struct Slot_4628d0
{
    Car_4628d0 *car;
    char pad[0x38];
};
extern Car_4628d0 *g_799d18_s46;
extern Slot_4628d0 g_799b38_s46[];
extern short g_7f1c58_s;
extern int g_7f1c54_s;
extern short g_7f1c5a;
extern short g_7f1c5c_s;
extern short g_7f1c5e;
extern short g_7f1c60_s;
extern short g_7f1c62;

// NONMATCHING: first draft
void FUN_4628d0()
{
    Car_4628d0 *me = g_799d18_s46;
    if (g_78026c != 16)
        return;
    if (me->b4 & 8)
        return;
    for (int j = 0; j < 276; j++)
    {
        if ((g_79fb48[j + 32] & 3) != 2)
            continue;
        Car_4628d0 *c = g_799b38_s46[j + 32].car;
        if (c->kind != 4 || !c->f3f8 || c->f3fc != 8)
            continue;
        g_7f1c58_s++;
        int pts;
        if (me->speed >= 2.9e+02f)
            pts = 10;
        else if (me->speed >= 2.5e+02f)
            pts = 8;
        else if (me->speed >= 2e+02f)
            pts = 4;
        else
            pts = 2;
        g_7f1c54_s += pts;
    }
    if (me->kind != 1)
        return;
    if (g_7f1c5a < 0)
        g_7f1c5a = me->seg;
    if (me->bd36 > 0)
    {
        short v = g_7f1c5e;
        if (v > 0)
        {
            if (me->seg > v)
            {
                g_7f1c5c_s += (short)(me->seg - v);
                g_7f1c5e = me->seg;
            }
        }
        else
            g_7f1c5e = me->seg;
    }
    else
        g_7f1c5e = -1;
    if (!(*(unsigned int *)&me->b4 & 0x80000) && ((me->f258 | me->f254 | me->f250 | me->f24c) & 0x3b00) &&
        !(me->f2a8 & 0x10f407c))
    {
        short v = g_7f1c62;
        if (v > 0)
        {
            if (me->seg > v)
            {
                g_7f1c60_s += (short)(me->seg - v);
                g_7f1c62 = me->seg;
            }
        }
        else
            g_7f1c62 = me->seg;
    }
    else
        g_7f1c62 = -1;
}
KEEP_FUNCTION(FUN_4628d0)

struct Mission_4603f0
{
    char pad0[8];
    int split[3];
    char pad14[0x1c - 0x14];
    int score;
    int times[3];
    char pad2c[0x40 - 0x2c];
    signed char parts;
    char pad41[3];
};
struct Car_4603f0
{
    char pad0[0x11];
    char model;
    char pad12[0x5c - 0x12];
    int f5c;
    char pad60[0x68 - 0x60];
    int key;
};
extern Car_4603f0 *g_799d18_t4;
extern Mission_4603f0 g_7f2548_t4[];
extern unsigned int g_7f8b34_u;
extern int g_7f24c8;
extern unsigned int g_5b0288[];
extern const float g_5b0274[];
extern int g_5afc54[];
extern unsigned int g_5c21e8[];
extern int g_5b0258[];
extern int g_5b0238[];
extern unsigned int g_5b0214[];
extern int g_5a94b0[];
extern int g_5a9490[];
extern const char g_5b026c[];
int FUN_4294c0(unsigned int id, float *x, float *y);
void FUN_429530_f(unsigned int id, float x, float y, int layer, int flag);
int FUN_5802dd(char *, const char *, ...);
void FUN_4bc990(int, int, int, const char *);
int FUN_428320(int, int, int);
int FUN_45b380(char c);
int FUN_450250(int a, int b);
int FUN_43fa00();

static __forceinline void sprite_4603f0(unsigned int id, float dx, float dy)
{
    float x = 0.0f;
    float y = 0.0f;
    FUN_4294c0(id, &x, &y);
    FUN_429530_f(id, x - dx, y - dy, 9, 0);
}

// NONMATCHING: first draft
void FUN_4603f0()
{
    Car_4603f0 *me = g_799d18_t4;
    if (!me->f5c)
        return;
    int key = me->key;
    int k = FUN_44c940(key);
    Mission_4603f0 *m = &g_7f2548_t4[k];
    if (k == 4)
        return;
    if (g_7f8b34_u < 540)
    {
        if (g_7f8b34_u < 120)
            return;
        if (g_7f8b34_u - 120 < (unsigned int)FUN_43fa00())
            FUN_424940(0xa9);
        if (g_7f8b34_u < 360)
        {
            sprite_4603f0(g_5b0288[k], 3.2e+02f, 2.4e+02f);
            switch (g_7f24c8)
            {
            case 1:
                FUN_429530_f(0x2c0096, 0.0f, 0.0f, 9, 0);
                break;
            case 2:
                FUN_429530_f(0x2c0097, 0.0f, 0.0f, 9, 0);
                break;
            case 3:
                FUN_429530_f(0x2c0098, 0.0f, 0.0f, 9, 0);
                break;
            }
            unsigned int at = 120;
            for (int i = 0; i < g_7f24c8; i++, at += 60)
            {
                int px = (int)g_5b0274[i];
                if (g_7f8b34_u >= at + 60)
                {
                    int v = m->split[i];
                    if (g_7f8b34_u - at - 60 < (unsigned int)FUN_43fa00())
                        FUN_424940(g_5afc54[v]);
                    float x = 0.0f;
                    float y = 0.0f;
                    FUN_4294c0(g_5c21e8[v], &x, &y);
                    FUN_429530_f(g_5c21e8[v], x - 44.0f, (float)px, 9, 0);
                }
                else if (g_7f8b34_u >= at)
                {
                    float x = 0.0f;
                    float y = 0.0f;
                    FUN_4294c0(g_5c21e8[(g_7f8b34_u >> 2) & 7], &x, &y);
                    FUN_429530_f(g_5c21e8[(g_7f8b34_u >> 2) & 7], x - 44.0f, (float)px, 9, 0);
                }
                char buf[32];
                FUN_5802dd(buf, g_5b026c, m->times[i]);
                FUN_4bc990(10, 0x19d, g_5b0258[i], buf);
            }
        }
        if (g_7f8b34_u >= 420)
        {
            int r = m->score / m->parts;
            if (r < 0)
                r = 0;
            else if (r > 7)
                r = 7;
            if (g_7f8b34_u - 420 < (unsigned int)FUN_43fa00())
            {
                FUN_424940(g_5afc54[r]);
                FUN_428320(g_5b0238[r], 9, 3);
                int *tab = FUN_45b380(me->model) ? g_5a94b0 : g_5a9490;
                if (r < 1)
                    r = 1;
                FUN_487d60(1, tab[r]);
            }
            sprite_4603f0(0x2c0087, 3.2e+02f, 244.0f);
        }
        else if (g_7f8b34_u >= 360)
        {
            sprite_4603f0(0x2c0087, 3.2e+02f, 244.0f);
            sprite_4603f0(g_5b0214[(g_7f8b34_u >> 2) & 7], 3.2e+02f, 244.0f);
        }
    }
    else
    {
        int mode = FUN_451350(k);
        if (mode == 2)
            return;
        int c = FUN_450250(key, mode);
        if (g_7f8b34_u - 630 < (unsigned int)FUN_43fa00())
        {
            switch (FUN_45c7e0(c))
            {
            case 1:
                FUN_424940(0xdb);
                FUN_428320(0x2b0040, 7, 3);
                break;
            case 2:
                FUN_424940(0xdb);
                FUN_428320(0x2b0041, 7, 3);
                break;
            case 3:
                FUN_424940(0xdb);
                FUN_428320(0x2b0042, 7, 3);
                break;
            }
        }
        if (g_7f8b34_u - 660 < (unsigned int)FUN_43fa00())
        {
            switch (FUN_45c7e0(c))
            {
            case 1:
                FUN_424940(0x1cc);
                break;
            case 2:
                FUN_424940(0x1cd);
                FUN_424940(0xd9);
                break;
            case 3:
                FUN_424940(0x1ce);
                FUN_424940(0xda);
                break;
            }
        }
    }
}
KEEP_FUNCTION(FUN_4603f0)

struct Mat16_460ad0
{
    float m[16];
};
struct Car_460ad0
{
    char pad0[0x5c];
    int f5c;
};
extern Car_460ad0 *g_799d18_m4;
extern int g_7f8b4c;
extern int g_7f8b50;
extern int g_7f8b54;
extern int g_7f8b58;
extern short g_7f8b5c;
extern short g_7f8b5e;
extern int g_7f8b60;
extern int g_7f8b64;
extern int g_7f8b68;
extern float g_7f8b6c;
extern float g_7f8b70;
extern Mat16_460ad0 g_7f8b74;
extern short g_7f8bb4;
extern short g_7f8bb8;
extern short g_7f8bba;
extern float g_7f8bbc;
extern float g_7f8bc0;
extern int g_5a93f0[];
extern int g_5a9484[];
Mat16_460ad0 *__stdcall FUN_4393a6_m(Mat16_460ad0 *out, float x, float y, float z);
Mat16_460ad0 *__stdcall FUN_4393ca_m(Mat16_460ad0 *out, float x, float y, float z);
Mat16_460ad0 *__stdcall FUN_439394_m(Mat16_460ad0 *out, Mat16_460ad0 *a, Mat16_460ad0 *b);
void FUN_4287b0_m(int index, const Mat16_460ad0 *m);
void FUN_428770(int index, int v);
void FUN_45bec0();
void FUN_428940(int, int);

static __forceinline void ident_460ad0(Mat16_460ad0 *m)
{
    m->m[1] = m->m[2] = m->m[3] = m->m[4] = m->m[6] = m->m[7] = 0.0f;
    m->m[8] = m->m[9] = m->m[11] = m->m[12] = m->m[13] = m->m[14] = 0.0f;
    m->m[0] = m->m[5] = m->m[10] = m->m[15] = g_62806c;
}

// NONMATCHING: first draft
void FUN_460ad0()
{
    Car_460ad0 *me = g_799d18_m4;
    if (g_7f8b58 == -1)
        return;
    int n = g_7f8b50;
    if (n <= 10)
    {
        float k = 64.0f - g_7f8b70;
        Mat16_460ad0 m;
        Mat16_460ad0 t;
        Mat16_460ad0 s;
        Mat16_460ad0 u;
        ident_460ad0(&m);
        if (n <= 5)
        {
            float a = (float)n * 0.2f;
            float b = ((-1.6e+02f) - k) * (-0.0078125f);
            FUN_4393a6_m(&t, 0.0f, -64.0f, 0.0f);
            FUN_4393ca_m(&s, (g_62806c - b) * a, a * b, 1.0f);
            FUN_4393a6_m(&u, g_7f8b6c, 0.0f - g_7f8b70, 0.0f);
            FUN_439394_m(&m, &t, &s);
            FUN_439394_m(&m, &m, &u);
            FUN_4287b0_m(g_7f8b54, &m);
            FUN_4287b0_m(g_7f8b58, &m);
            g_7f8b74 = m;
        }
        else
        {
            float a = ((float)n - 5.0f) * 0.2f;
            float b = ((-1.6e+02f) - k) * (-0.0078125f);
            FUN_4393a6_m(&t, 0.0f, 64.0f, 0.0f);
            FUN_4393ca_m(&s, (g_62806c - a) * b + a, a, 1.0f);
            FUN_4393a6_m(&u, g_7f8b6c, -160.0f, 0.0f);
            FUN_439394_m(&m, &t, &s);
            FUN_439394_m(&m, &m, &u);
            FUN_4287b0_m(g_7f8b54, &m);
            FUN_4287b0_m(g_7f8b58, &m);
            g_7f8b74 = m;
            if (g_7f8b50 == 10)
            {
                FUN_428770(g_7f8b58, 0);
                g_7f8b70 = 1.6e+02f;
            }
        }
    }
    else
    {
        if (!g_7f8b4c)
        {
            if (g_7f8b5c < 0 || n - 20 < g_7f8b5c)
                goto next;
            int a = g_5a93f0[g_7f8b60];
            int b = g_5a9484[g_7f8b64];
            int keep = g_7f8b60;
            FUN_45bec0();
            g_7f8b60 = keep;
            g_7f8b54 = FUN_428320(b, 2, 0);
            g_7f8b58 = FUN_428320(a, 3, 2);
            FUN_428940(g_7f8b54, g_7f8b68);
            g_7f8b6c = 176.0f;
            g_7f8b50 = 0;
            g_7f8b4c = 1;
            g_7f8b70 = (-78.0f);
            Mat16_460ad0 t;
            Mat16_460ad0 s;
            FUN_4393a6_m(&t, 176.0f, 78.0f, 0.0f);
            FUN_4393ca_m(&s, 0.0f, 0.0f, 1.0f);
            FUN_439394_m(&t, &s, &t);
            FUN_4287b0_m(g_7f8b54, &t);
            FUN_4287b0_m(g_7f8b58, &t);
            g_7f8bb4 = 0;
            FUN_487d60(1, 0x25000c);
            goto anim;
        }
        if (g_7f8b5e < 0 || n - 10 < g_7f8b5e)
            goto next;
        FUN_45bec0();
        goto anim;
    }
next:
    g_7f8b50++;
anim:
    if (me->f5c || !g_7f8bb4)
        return;
    g_7f8b70 = (float)g_7f8bb8 * (-0.2f);
    g_7f8b6c = (float)g_7f8bb8 * 2.4f;
    {
        Mat16_460ad0 m = g_7f8b74;
        Mat16_460ad0 t;
        FUN_4393a6_m(&t, g_7f8b6c, g_7f8b70, 0.0f);
        FUN_439394_m(&m, &m, &t);
        FUN_4287b0_m(g_7f8b58, &m);
        g_7f8bbc = g_7f8b6c + 176.0f;
        g_7f8bc0 = 96.0f - g_7f8b70;
        FUN_4287b0_m(g_7f8b54, &m);
    }
    g_7f8bb8 += g_7f8bba;
    g_7f8bb4--;
}
KEEP_FUNCTION(FUN_460ad0)

struct Vec2_45b860
{
    float x, y;
};
struct Gauge_7f1a08
{
    int on;
    float x;
    float y;
    float sx;
    float sy;
    int sprite;
    short state;
    short pad;
};
struct Cam_45fb80
{
    char pad0[0xb0];
    int fb0;
    int fb4;
    char padb8[0x140 - 0xb8];
    char m140[0x34a - 0x140];
    signed char b34a;
};
struct Car_45fb80
{
    char pad0[0xb0];
    char mb0[0x40];
};
extern Cam_45fb80 *g_79f574_c;
extern Car_45fb80 *g_799d18_c4;
extern float g_7f19fc;
extern float g_7f1a00;
extern int g_7f19f8;
extern short g_7f1ca8;
extern int g_7f1c3c_g;
extern short g_7f8c78;
extern int g_7f8b28;
extern int g_7f8c74;
extern int g_7f8c70;
extern int g_7f2510_g;
extern int g_7f8afc_g;
extern int g_7f2428;
extern int g_7f1978_g;
extern int g_7f8b54_g;
extern int g_7f8b68_g;
extern float g_7f8bbc_g;
extern float g_7f8bc0_g;
extern float g_7f8bcc[19][2];
extern int g_7f24ec;
extern int g_7f24f0;
extern int g_7f24f4;
extern int g_7f24f8;
extern int g_7f24fc;
extern float g_5e0ac8[][3];
extern int g_5a9468[];
extern unsigned char g_5a94d0[];
extern Vec2_45b860 g_5b01f0;
extern const float g_5a91b8;
char FUN_48b140();
void FUN_4285a0(int);
void FUN_45b860(const Vec2_45b860 *pos, const Vec2_45b860 *vel, int kind, int type, float size, short colour);
int FUN_428460(int, int, int, int, int);
void FUN_428800_f(int index, float v);
int FUN_428880(int index);
float FUN_449370(float x);
float FUN_449360(float x);
void FUN_4287b0_g(int index, const Mat16_460ad0 *m);

extern Gauge_7f1a08 g_7f1a08_a[20];

static __forceinline int bar_45fb80(Gauge_7f1a08 *g)
{
    if (g < &g_7f1a08_a[10])
        return 4;
    if (g < &g_7f1a08_a[20])
        return 5;
    return 6;
}

int FUN_428460_o(int, int, int, int, int);
// NONMATCHING: first draft
void FUN_45fb80()
{
    Cam_45fb80 *cam = g_79f574_c;
    Car_45fb80 *car = g_799d18_c4;
    if (cam->b34a > 1)
    {
        Pos_469ff0 p = *(Pos_469ff0 *)g_5e0ac8[FUN_48b140()];
        FUN_409f90(car->mb0);
        FUN_40a7d0((D3DXVECTOR3 *)&p, (D3DXVECTOR3 *)&p);
        FUN_40a170(cam->m140);
        FUN_449940(cam->fb0, cam->fb4, &p, (float *)&p);
        g_7f19fc = p.x;
        g_7f1a00 = 0.0f - p.y;
        FUN_40a010();
    }
    else
    {
        g_7f19fc = 234.0f;
        g_7f1a00 = 108.0f;
    }
    switch (g_7f19f8)
    {
    case 1:
    {
            g_7f8c74--;
            if (g_7f2510_g > 0)
                g_7f2510_g--;
            int t = g_7f8afc_g;
            int whole = t / 10000 + 1;
            int gain = t - g_7f1c3c_g;
            int step = whole - g_7f1c3c_g / 10000 - 1;
            if (t < 0)
            {
                float f = (float)t * (-1.0f);
                float a = f >= 2.8e+05f ? 0.0f : g_62806c - 3.5714286e-06f * f;
                unsigned int c = (unsigned char)(int)(g_5a91b8 * a);
                g_7f8b68_g = ((c << 8 | c) << 8) | 0xff0000ff;
            }
            else
                g_7f8b68_g = -1;
            FUN_428940(g_7f8b54_g, g_7f8b68_g);
            g_7f1c3c_g = t;
            float gx = g_7f19fc;
            float gy = g_7f1a00;
            if (!g_7f1a08_a[0].on)
            {
                g_7f1a08_a[0].sprite = 0;
                g_7f1a08_a[0].on = 1;
                g_7f1a08_a[0].x = 0.0f;
                g_7f1a08_a[0].y = 0.0f;
                g_7f1a08_a[0].state = 0;
                g_7f1a08_a[0].sprite = FUN_428460_o(0x2b000f, 1, 0, 0x1f, 0x3c);
            }
            g_7f1a08_a[0].sx = gx;
            g_7f1a08_a[0].sy = gy;
            Mat16_460ad0 m;
            FUN_4393a6_m(&m, gx, gy, 0.0f);
            FUN_4287b0_g(g_7f1a08_a[0].sprite, &m);
            if (step >= 0 && gain >= 0)
            {
                if (step > 0)
                {
                    g_7f1a08_a[0].state = (short)((whole < 0 ? 0 : whole) % 7);
                    switch (g_7f2428)
                    {
                    case 0:
                    case 6:
                    case 8:
                    case 23:
                        if (g_7f2510_g > 0)
                            break;
                    default:
                        g_7f2510_g = 20;
                        FUN_4285a0(g_7f1a08_a[0].sprite);
                        g_7f1a08_a[0].sprite = FUN_428460_o(g_5a9468[g_7f1a08_a[0].state], 1, 0, 0x1f, 0x3c);
                        FUN_4287b0_g(g_7f1a08_a[0].sprite, &m);
                        if (g_7f8c74 <= 0)
                        {
                            FUN_424940(0x52);
                            g_7f8c74 = 10;
                            Vec2_45b860 v;
                            v.x = g_7f8bbc_g;
                            v.y = 0.0f - g_7f8bc0_g;
                        if (whole < 0)
                            FUN_45b860((Vec2_45b860 *)&g_7f19fc, &v, 2, 1, 1.0f, 0);
                        else
                            FUN_45b860((Vec2_45b860 *)&g_7f19fc, &v, 2, 5, 1.0f, 0);
                        }
                        break;
                    }
                }
            }
            else
            {
                if (!g_7f8c78)
                {
                    int s = FUN_428320(0x2b000e, 4, 3);
                    FUN_428800_f(s, 2.5f);
                    FUN_4287b0_g(s, &m);
                    g_7f8c78 = 20;
                }
                g_7f1a08_a[0].state = (short)((whole < 0 ? 0 : whole) % 7);
                FUN_4285a0(g_7f1a08_a[0].sprite);
                g_7f1a08_a[0].sprite = FUN_428460_o(g_5a9468[g_7f1a08_a[0].state], 1, 0, 0x1f, 0x3c);
                FUN_4287b0_g(g_7f1a08_a[0].sprite, &m);
                g_7f1978_g = 0;
            }
            int shown = whole < 0 ? 0 : whole;
            float bx = g_7f8bbc_g;
            float by = g_7f8bc0_g;
            int bars = (int)((float)shown * 0.25f);
            int sound = 0;
            if (bars > 19)
                bars = 19;
            if (g_7f24ec > 0)
            {
                int lim = g_7f24f0 ? 6 : 7;
                if (g_7f24f4)
                    lim -= 2;
                if (g_7f24f8)
                    lim -= 3;
                if (g_7f24fc)
                    lim -= 4;
                if (lim < 0)
                    lim = 0;
                int cap = (int)((float)lim * 2.7142856f);
                if (bars > cap)
                    bars = cap;
                if (bars > 19)
                    bars = 19;
            }
            if (!g_7f8c70)
            {
                g_7f8c70 = 1;
                for (int k = 0; k < 19; k++)
                {
                    float a = (float)k * 0.3306939f;
                    g_7f8bcc[k][1] = FUN_449370(a) * 64.0f;
                    g_7f8bcc[k][0] = FUN_449360(a) * (-64.0f);
                }
            }
            int n = 1;
            for (Gauge_7f1a08 *g = &g_7f1a08_a[1]; g < &g_7f1a08_a[20]; g++, n++)
            {
                float *o = g_7f8bcc[n];
                if (g->on)
                {
                    if (n > bars)
                    {
                        g->on = 0;
                        FUN_4285a0(g->sprite);
                        g->sprite = -1;
                        int s = FUN_428320(0x2b000e, bar_45fb80(g), 3);
                        FUN_428800_f(s, 2.5f);
                        FUN_4393a6_m(&m, o[0] + bx, 0.0f - (by - o[1]), 0.0f);
                        FUN_4287b0_g(s, &m);
                    }
                    else
                    {
                        if (FUN_428880(g->sprite) == 3)
                        {
                            FUN_4285a0(g->sprite);
                            g->sprite = FUN_428460_o(0x2b0015, bar_45fb80(g), 0, 1, 0x3b);
                        }
                        g->x = o[0] + bx;
                        g->y = o[1] - by;
                        FUN_4393a6_m(&m, g->x, g->y, 0.0f);
                        FUN_4287b0_g(g->sprite, &m);
                    }
                }
                else
                {
                    if (n > bars)
                        break;
                    g->on = 1;
                    g->state = 7;
                    g->sprite = FUN_428460_o(0x2b0015, bar_45fb80(g), 1, 0x3d, 0x69);
                    g->x = o[0] + bx;
                    g->y = 0.0f - by - o[1];
                    FUN_4393a6_m(&m, g->x, g->y, 0.0f);
                    FUN_4287b0_g(g->sprite, &m);
                    sound = 1;
                }
            }
            if (sound)
                FUN_424940(0xd7);
            g_7f1ca8 = (short)shown;
        break;
    }
    case 2:
    {
            unsigned int i = 0;
            for (Gauge_7f1a08 *g = g_7f1a08_a; g < &g_7f1a08_a[20]; g++, i++)
            {
                if (!g->on)
                    continue;
                g->on = 0;
                int kind = g_5a94d0[i % 3];
                FUN_4285a0(g->sprite);
                g->sprite = -1;
                if (g_7f1ca8 > 6)
                    FUN_45b860((Vec2_45b860 *)&g->sx, &g_5b01f0, kind, g->state, (2e+01f - (float)(int)i) * 0.3f + 0.5f, 0);
                g->state = -1;
            }
            g_7f19f8 = 0;
            g_7f1ca8 = 0;
            g_7f1c3c_g = 0;
        break;
    }
    default:
        g_7f8c78 = 0;
        g_7f1ca8 = 0;
        g_7f1c3c_g = 0;
        g_7f8b28--;
        return;
    }
    if (g_7f8c78 > 0)
        g_7f8c78--;
    g_7f8b28--;
}
KEEP_FUNCTION(FUN_45fb80)

struct Prop_461940
{
    char pad0[0x30];
    Vec3_40f480 f30;
    char pad3c[4];
    Vec3_40f480 pos;
    char pad4c[4];
    float scale;
    char pad54[0x5c - 0x54];
    int kind;
    char pad60[0x64 - 0x60];
    short s64;
    char pad66[2];
    Vec3_40f480 rot;
    float fall;
    char pad78[4];
    int f7c;
    int f80;
    char pad84[0x94 - 0x84];
    int f94;
    char pad98[0xa4 - 0x98];
    Vec3_40f480 rest;
    Vec3_40f480 vel;
    int moving;
    int active;
    int fc4;
    char padc8[0xcc - 0xc8];
    short trigger;
    short model;
};
struct Slot_461940
{
    Prop_461940 *car;
    char pad[0x38];
};
struct Piece_461940
{
    Vec3_40f480 pos;
    float rx;
    float ry;
    float rz;
    float s;
};
struct Prop_m3gs;
extern Prop_461940 *g_799d18_p46;
extern Slot_461940 g_799b38_p46[];
extern Piece_461940 *g_64aaa8[];
extern int g_7f8ae8;
extern int g_7f8af0;
extern short g_7f8adc_p;
extern short g_7f8ade_p;
extern short g_7f8ae2_p;
extern unsigned char g_7f8ae4_p;
extern int g_7f8afc_p;
extern int g_7f24e8_p;
extern char g_5b02c4[];
void FUN_40ef10(Vec3_40f480 *a, const Vec3_40f480 *b);
void FUN_40a360(float x, float y, float z);
void FUN_440bb0_f(int i, void (*cb)(Prop_m3gs *));
void FUN_4ac440(Prop_m3gs *p);
void FUN_43eb60_p(int, Vec3_40f480 *, void *, int, int);

static __forceinline void fall_461940(Prop_461940 *c)
{
    if (c->f7c == 2 || !(c->pos.y > c->rest.y))
        return;
    float y = c->fall * 2e+01f + c->rest.y + 0.05f - c->fall * c->fall * 39.2f;
    c->pos.y = y;
    if (c->rest.y >= y)
    {
        c->pos.y = c->rest.y;
        c->fall = 0.0f;
    }
    else
        c->fall += 0.016666668f;
}

// NONMATCHING: first draft
void FUN_461940()
{
    Prop_461940 *me = g_799d18_p46;
    FUN_45e2f0((Bonus_45e2f0 *)g_5b02c4);
    for (int j = 32; j < 282; j++)
    {
        if ((g_79fb48[j] & 3) != 2)
            continue;
        Prop_461940 *c = g_799b38_p46[j].car;
        if (c->kind != 0x12)
            continue;
        if (c->active)
        {
            if (c->moving)
            {
                if (c->pos.y > c->rest.y)
                {
                    FUN_40ef10(&c->pos, &c->vel);
                    if (c->rest.y >= c->pos.y)
                    {
                        c->pos = c->rest;
                        c->pos.y += 0.05f;
                        c->moving = 0;
                        c->fall = 0.0f;
                    }
                }
            }
            else if (c->f7c != 2 && c->pos.y > c->rest.y)
            {
                float y = c->fall * 2e+01f + c->rest.y + 0.05f - c->fall * c->fall * 39.2f;
                c->pos.y = y;
                if (c->rest.y >= y)
                {
                    c->pos.y = c->rest.y;
                    c->fall = 0.0f;
                    Piece_461940 *pc = g_64aaa8[c->model];
                    if (g_7f8ae8 >= 40)
                        g_7f8ae8 = 0;
                    int k = g_7f8ae8;
                    for (int i = 0; i < 5; i++, pc++)
                    {
                        if ((g_79fb48[308 + k + i] & 3) != 2)
                            continue;
                        Prop_461940 *p = g_799b38_p46[308 + k + i].car;
                        FUN_409f30();
                        FUN_40a2d0((const Vec3 *)&c->pos);
                        FUN_40a2d0((const Vec3 *)&pc->pos);
                        FUN_40a410(pc->ry);
                        FUN_40a3e0(pc->rx);
                        FUN_40a440(pc->rz);
                        FUN_40a360(pc->s, pc->s, pc->s);
                        FUN_40a0d0(p);
                        p->pos = p->f30;
                        p->rot.x = pc->rx;
                        p->rot.y = pc->ry;
                        p->rot.z = pc->rz;
                        p->scale = pc->s;
                        FUN_43eb60_p(0x100, &p->pos, 0, 0, 0);
                        p->rest = p->pos;
                        p->pos.y += 0.05f;
                        p->f94 = 1;
                        p->moving = 0;
                        p->active = 1;
                        p->fc4 = 0;
                        p->fall = 0.0f;
                        p->f7c = 0;
                        p->f80 = -1;
                        FUN_40a010();
                        g_7f8ae8++;
                        FUN_440bb0_f(k + i + 0x134, FUN_4ac440);
                    }
                }
                else
                    c->fall += 0.016666668f;
            }
            if (c->f7c == 1 && c->f80 == 8)
            {
                g_7f8ae2_p++;
                FUN_487d60(1, 0x260009);
            }
        }
        else if (g_7f8af0 < g_7f8adc_p && me->s64 + 40 >= c->trigger)
        {
            if (!g_7f8af0)
                FUN_487d60(1, 0x220011);
            c->active = 1;
            g_7f8af0++;
        }
    }
    for (int j = 308; j < 348; j++)
    {
        if ((g_79fb48[j] & 3) != 2)
            continue;
        Prop_461940 *c = g_799b38_p46[j].car;
        fall_461940(c);
        if (c->kind == 0x12 && c->f7c == 1 && c->f80 == 8)
            g_7f8ae4_p++;
    }
    g_7f8afc_p = (int)(8e+05f / (float)g_7f8ade_p * (float)g_7f8ae2_p - (float)g_7f24e8_p);
}
KEEP_FUNCTION(FUN_461940)
