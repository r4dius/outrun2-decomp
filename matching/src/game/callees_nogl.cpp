// flags: /O2 /Ob1 /Gy /arch:SSE
// Small callees from modules built without whole program optimisation: their callers
// in the EXE keep the standard register convention around the call.
#include "matching.h"
#include <string.h>

struct Obj_83637c
{
    char pad[0x14];
    int a14;
    char pad2[8];
    int a20;
    char pad3[0x10];
    int a34;
};
struct Inner_7d3188b
{
    char pad[0x7c];
    short w7c;
};
struct Obj_7d3188b
{
    char pad[0x14];
    Inner_7d3188b *a14;
};
extern Obj_83637c *g_83637c;
extern Obj_7d3188b *g_7d3188_b;
extern char *g_842824;
extern char g_5c6a90[];
extern int g_84284c;
extern signed char g_842850;
extern char g_842874_c;
extern char g_84286c;
extern signed char g_842851;
extern char g_842828;
extern char g_655b59;
extern char g_830374;
extern char g_83036d;
extern unsigned char g_836398;
extern int g_688b3c;
extern int g_842880;
extern int g_780258;

struct Entry_5c9204
{
    void *next;
    int pad4;
    int key;
};
extern signed char g_689fa8[];
extern Entry_5c9204 *g_5c9204[];

struct Pair_5b2fe0
{
    int first;
    int second;
};
extern Pair_5b2fe0 g_5b2fe0[];

struct Entry48
{
    int a0;
    int pad[3];
    int a10;
    int a14;
    int pad2[6];
    int a30;
    int a34;
    int a38;
    int pad3[3];
};
extern Entry48 g_7c2800_e[0x223];
extern int g_7cc1d8;

struct Load_448850
{
    char pad0[0x14];
    int state;
    char pad18[0x30];
};
extern Load_448850 g_7c2800_load[];

struct Obj_79f010
{
    char pad[0x68];
    int a68;
    char pad2[0xc];
    int a78;
};
struct Obj_79f010_x
{
    char pad[0x7c];
    int a7c;
};
struct Entry_79f010
{
    Obj_79f010 *obj;
    char rest[0x38];
};
extern Entry_79f010 g_79f010[];
int FUN_46c530();
extern int g_8514a0;
extern char g_655b5a;

struct SlotDesc
{
    int a;
    int b;
    int c;
    int d;
    void (*callback)(int);
};
struct SlotState
{
    int pad0[2];
    int arg;
    int extra;
    SlotDesc desc;
};
struct Slot
{
    int pad0[4];
    SlotState state;
    int pad2[2];
};
extern Slot g_799b20[];
struct Obj_slot_arg
{
    char pad[0x68];
    int a68;
};
struct Obj_x4
{
    int pad;
    int a4;
    char pad2[0x38];
    int a40;
};
extern Obj_x4 *g_7d3188_x;
extern char g_836374;
extern char g_780260;
extern int g_7f94d4;
extern int g_6af268[][3];
struct Table_780140
{
    int pad[3];
    int count;
};
extern Table_780140 *g_780140[];
extern short *g_780228[];
extern char g_780248;
extern char g_7d2da0[];

extern signed char g_7df10a;
extern int g_7f1994;
extern int g_7f1c64;
extern int g_7d38f0;
int FUN_44ddc0(int, unsigned short);
extern int g_7d3944;
extern int g_7d3874;

int FUN_495b20()
{
    if (g_83637c)
        return g_83637c->a20;
    return 0;
}

void FUN_4b6f60()
{
    g_842824 = g_5c6a90;
    g_84284c = 12;
}

void FUN_4b6f80()
{
    g_842850 = 0;
    g_842874_c = 0;
    g_84286c = 0;
    g_842851 = 3;
    g_842828 = 0;
}

int FUN_44b780()
{
    if (g_7d3188_b)
        return g_7d3188_b->a14->w7c;
    return 0;
}

KEEP_FUNCTION(FUN_4b6f80)

char FUN_48b140()
{
    return g_655b59;
}

char FUN_48b180()
{
    return g_830374;
}

char FUN_48b1a0()
{
    return g_83036d;
}

char FUN_495b80()
{
    return g_836398;
}

void FUN_4b8de0(int value)
{
    g_688b3c = value;
}

void FUN_4b6f30(int value)
{
    g_842880 = value;
}

void FUN_43f940(int value)
{
    g_780258 = value;
}

KEEP_FUNCTION(FUN_4b8de0)
KEEP_FUNCTION(FUN_4b6f30)
KEEP_FUNCTION(FUN_43f940)

int FUN_4bfa70(int idx, int key)
{
    char i = 0;
    Entry_5c9204 *tab = g_5c9204[g_689fa8[idx]];
    Entry_5c9204 *e = tab;
    do
    {
        if (key == e->key)
            return 1;
        i++;
        e = &tab[i];
    } while (e->next);
    return 0;
}

int FUN_46bbe0(int i)
{
    return g_5b2fe0[i].first;
}

void FUN_448ad0(int i, int v)
{
    if (i < 0x223)
    {
        Entry48 *e = &g_7c2800_e[i];
        if (e->a10 != 1 && e->a14 == 7)
        {
            g_7cc1d8 = 1;
            e->a14 = 0;
            e->a30 = v;
        }
    }
}

int FUN_448960(int i)
{
    return g_7c2800_load[i].state == 7;
}

void FUN_487dd0(int i)
{
    ((Obj_79f010_x *)g_79f010[i].obj)->a7c = 0;
}

void FUN_487d60(int i, int value)
{
    if (FUN_46c530() && i == 1)
        return;
    Obj_79f010 *o = g_79f010[i].obj;
    o->a68 = value;
    o->a78 = 2;
}

KEEP_FUNCTION(FUN_4bfa70)
KEEP_FUNCTION(FUN_46bbe0)
KEEP_FUNCTION(FUN_448ad0)
KEEP_FUNCTION(FUN_448960)
KEEP_FUNCTION(FUN_487dd0)
KEEP_FUNCTION(FUN_487d60)

int FUN_44f0f0(int type, unsigned short code)
{
    int r = 0;
    if (FUN_44ddc0(type, code) != -1)
        r = 1;
    return r;
}

KEEP_FUNCTION(FUN_44f0f0)

void FUN_450650(int *a, int *b)
{
    *a = g_7d3944;
    *b = g_7d3874;
}

KEEP_FUNCTION(FUN_450650)

void FUN_45bcc0()
{
    g_7f1c64 = g_7f1994;
}

int FUN_450240()
{
    return g_7d38f0;
}

int FUN_47f110()
{
    return 0;
}

int FUN_455c20()
{
    return g_7df10a;
}

void *FUN_44bea0()
{
    return g_7d2da0;
}

// NONMATCHING: the EXE keeps two zero returns (xor ax,ax then xor eax,eax).
short FUN_43d470(int i)
{
    Table_780140 *t = g_780140[i];
    if (!t)
        return 0;
    int n = t->count - 1;
    if (n == -1)
        return 0;
    return g_780228[i][n];
}

char FUN_43f9c0()
{
    return g_780248;
}

char FUN_43f860()
{
    return g_780260;
}

int FUN_46c520()
{
    return g_7f94d4;
}

int FUN_505340(int a, int b)
{
    return g_6af268[a][b];
}

KEEP_FUNCTION(FUN_505340)

void FUN_4957d0()
{
    g_836374 = 1;
}

int FUN_450380(int i)
{
    return ((Obj_slot_arg *)g_799b20[i].state.arg)->a68;
}

KEEP_FUNCTION(FUN_450380)

int FUN_44c830()
{
    if (g_7d3188_x)
        return g_7d3188_x->a4;
    return 15;
}

void FUN_5051c0(int value)
{
    g_8514a0 = value;
}

KEEP_FUNCTION(FUN_5051c0)

char FUN_48b160()
{
    return g_655b5a;
}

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

// NONMATCHING: xmm register numbering differs
void Fade_445e60::FUN_445e60(float x, float y, float t)
{
    active = 1;
    f20 = 0.0f;
    f14 = 0.0f;
    y1 = y;
    x1 = x;
    if (t == 0.0f)
    {
        x0 = x;
        y0 = y;
        z0 = 0.0f;
        dx = 0.0f;
        dy = 0.0f;
        return;
    }
    float k = 1.0f / t;
    dx = (x - x0) * k;
    dy = (y - y0) * k;
}

KEEP_METHOD(void, Fade_445e60, FUN_445e60, (float, float, float))

struct Flags_7e16fc
{
    unsigned char flags;
    char rest[0x85b];
};
extern Flags_7e16fc g_7e16fc[];
extern int g_89bd5c;
extern int g_8a8ce0;
extern char g_7de418;

struct Load_448820
{
    char pad0[0x10];
    int loaded;
    int state;
    char rest[0x30];
};
extern Load_448820 g_7c2800_m[];

struct Mask_453720
{
    int mask;
    int a;
    int b;
    int c;
};
extern Mask_453720 g_7d6810_m[][7];
extern Mask_453720 g_7d6790_m[8];

int FUN_4551c0(int i)
{
    return (g_7e16fc[i].flags & 1) == 1 ? 1 : 0;
}

void FUN_40ec60(int v)
{
    g_89bd5c = v;
}

KEEP_FUNCTION(FUN_4551c0)
KEEP_FUNCTION(FUN_40ec60)

int FUN_417f70()
{
    return g_8a8ce0;
}

char FUN_456d60()
{
    return g_7de418;
}

int FUN_448820(int i)
{
    if (g_7c2800_m[i].loaded == 1 && g_7c2800_m[i].state == 7)
        return 1;
    return 0;
}

int FUN_453720(int i)
{
    int k = FUN_47f110();
    Mask_453720 *m;
    if (k >= 0)
        m = g_7d6810_m[k];
    else
        m = g_7d6790_m;
    return m[i].a;
}

KEEP_FUNCTION(FUN_448820)
KEEP_FUNCTION(FUN_453720)

extern unsigned char g_79fcc7;
unsigned int FUN_440a50(int i);
extern int g_956124;
extern int g_9560c0;
extern int g_9563e8[32];

void FUN_424940(int id)
{
    if ((g_79fcc7 & 3) == 2 && !FUN_440a50(0x17f))
    {
        if (g_956124 != g_9560c0)
        {
            for (int i = 0; i < 32; i++)
            {
                if (g_9563e8[i] == id)
                    return;
            }
            g_9563e8[g_956124] = id;
            if (++g_956124 == 32)
                g_956124 = 0;
        }
    }
}

KEEP_FUNCTION(FUN_424940)

float FUN_449470(float a)
{
    while (a > 3.1415927f)
        a -= 6.2831855f;
    while (a < -3.1415927f)
        a += 6.2831855f;
    return a;
}

KEEP_FUNCTION(FUN_449470)

extern float g_68a66c;
extern float g_68a674;
extern unsigned char g_84a9fd;
extern int *g_7f8d74;
extern int g_842804;
extern int g_83daf4;

void FUN_4c50f0(float v)
{
    g_68a66c = v;
}

void FUN_4c5100(float v)
{
    g_68a674 = v;
}

void FUN_4c5110()
{
    g_84a9fd = 0;
}

void FUN_4c50d0()
{
    g_84a9fd = 1;
}

int FUN_465eb0(int i)
{
    return g_7f8d74[i];
}

KEEP_FUNCTION(FUN_4c50f0)
KEEP_FUNCTION(FUN_4c5100)
KEEP_FUNCTION(FUN_465eb0)

int FUN_4b0960()
{
    return g_842804;
}

int FUN_49eed0()
{
    return g_83daf4;
}

void FUN_449ac0(unsigned short *h, unsigned short *m, unsigned short *s, unsigned short *ms, unsigned int t)
{
    unsigned int secs = t / 1000;
    *ms = t - secs * 1000;
    *h = secs / 3600;
    *m = secs / 60 - (secs / 3600) * 3600;
    *s = secs - *m * 60 - *h * 3600;
}

KEEP_FUNCTION(FUN_449ac0)

extern short g_956bb8;
extern short g_956bba;
extern short g_956bb4;
extern short g_956bb6;

void FUN_42cc00(int x, int y)
{
    g_956bb8 = x;
    g_956bba = y;
    g_956bb4 = x;
    g_956bb6 = y;
}

KEEP_FUNCTION(FUN_42cc00)

struct Obj_48caf0
{
    char pad[0x12ac];
    int value;

    float FUN_48caf0();
};
struct Pos_48e260
{
    char pad0[0x20];
    float x20;
    float x24;

    void FUN_4ed8a0(float a, float b);
};
struct Obj_48e250
{
    char pad[0x18];
    float a18;
    float a1c;

    void FUN_4ed880(float v);
    void FUN_4ed890(float v);
};

float Obj_48caf0::FUN_48caf0()
{
    return (float)value;
}

void Pos_48e260::FUN_4ed8a0(float a, float b)
{
    x20 = a;
    x24 = b;
}

void Obj_48e250::FUN_4ed880(float v)
{
    a1c = v;
}

KEEP_METHOD(float, Obj_48caf0, FUN_48caf0, ())
KEEP_METHOD(void, Pos_48e260, FUN_4ed8a0, (float, float))
KEEP_METHOD(void, Obj_48e250, FUN_4ed880, (float))

struct Obj_4ed8c0
{
    char pad[0x28];
    int field;

    void FUN_4ed8c0(int value);
};

void Obj_4ed8c0::FUN_4ed8c0(int value)
{
    field = value;
}

KEEP_METHOD(void, Obj_4ed8c0, FUN_4ed8c0, (int))

// Moved out of accessors.cpp (renamed copies stay there to keep its layout).
struct Obj_48cac0
{
    char pad[0x38];
    short value;

    void FUN_48cac0(int v);
};

void Obj_48cac0::FUN_48cac0(int v)
{
    value = (short)(v + 0x50);
}

void Obj_48e250::FUN_4ed890(float v)
{
    a18 = v;
}

KEEP_METHOD(void, Obj_48cac0, FUN_48cac0, (int))
KEEP_METHOD(void, Obj_48e250, FUN_4ed890, (float))

void FUN_449a60(void *dst, const void *src, unsigned int n)
{
    memcpy(dst, src, n);
}
KEEP_FUNCTION(FUN_449a60)

extern int g_84d8e0;

int FUN_4f0db0()
{
    return g_84d8e0;
}

struct IntFloat
{
    int i;
    float f;
};
extern IntFloat g_5e08e8[];

int FUN_4f6570(signed char i)
{
    return g_5e08e8[i].i;
}

struct Global_4474e0
{
    bool FUN_4474e0(int bit);
};
extern Global_4474e0 g_7c23e0_g;
extern short g_68eac8[][8];

bool FUN_4c8fc0(int a, int b)
{
    int v = g_68eac8[a][b];
    if (v == -2)
        return 0;
    if (v == -1)
        return 1;
    return g_7c23e0_g.FUN_4474e0(v);
}

extern int g_780278;

int FUN_43fa00()
{
    return g_780278;
}

extern int g_7d31d4;

int FUN_44c520()
{
    return g_7d31d4;
}

