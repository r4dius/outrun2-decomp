// flags: /O2 /Ob1 /Gy /arch:SSE
// Game functions from 0x4b99e0 upwards (tenth batch).
#include "matching.h"
#include <stdlib.h>

struct Sprite_m3j_465860
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    char data[0xa0];
};

struct Game_m3j_4035f0
{
    char pad[0x218];
    int mode;

    void FUN_440f70(int, int, int);
    void FUN_440de0(int);
    void FUN_442f20(int, int);
    void FUN_440ea0(int, int, int, int, int, int, int, int);
};
Game_m3j_4035f0 *FUN_4035f0();

struct Screen_4deab0
{
    char pad0[0x34];
    Sprite_m3j_465860 s34;
    Sprite_m3j_465860 sd4;
    char b174;

    bool FUN_4deab0();
};

bool Screen_4deab0::FUN_4deab0()
{
    b174 = 0;
    s34.FUN_465860(0x440003, 0, 0xe, 9, 1, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    s34.FUN_465970();
    sd4.FUN_465860(0x440003, 0xe, 0x1f, 9, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    FUN_4035f0()->FUN_440f70(1, 0x1e, 7);
    return true;
}
KEEP_METHOD(bool, Screen_4deab0, FUN_4deab0, ())

struct Rec_4f3950
{
    int a;
    int b;
    int c;
    int d;
};
extern Rec_4f3950 g_84df40[][5][10];
extern Rec_4f3950 g_84fe80[][10];
extern int g_7c23fc;

void FUN_4f3950(int mode, int group, int index, Rec_4f3950 rec)
{
    rec.c ^= ((g_7c23fc << 12) ^ rec.c) & 0x1f000;
    if (mode == 2 || mode == 3)
    {
        g_84fe80[mode - 2][index] = rec;
        return;
    }
    g_84df40[mode][group][index] = rec;
}
KEEP_FUNCTION(FUN_4f3950)

struct Toggle_m3j_446080
{
    int FUN_446080();
    char data[0x18];
};
extern unsigned char g_7c27d4;
extern int g_7c24b8;
extern int g_7c24bc;
extern int g_7c24c0;
extern char g_7c24c9;

struct Options_4d76f0
{
    char pad0[0x6dc];
    Toggle_m3j_446080 t0;
    Toggle_m3j_446080 t1;
    Toggle_m3j_446080 t2;
    Toggle_m3j_446080 t3;

    void FUN_4d76f0();
};

// NONMATCHING: the EXE sets the option flag with or-to-memory for the first two toggles only.
void Options_4d76f0::FUN_4d76f0()
{
    if (FUN_4035f0()->mode == 2)
    {
        g_7c27d4 |= 2;
        g_7c24b8 = t0.FUN_446080();
    }
    g_7c27d4 |= 2;
    g_7c24bc = t1.FUN_446080();
    g_7c27d4 |= 2;
    g_7c24c0 = t2.FUN_446080();
    g_7c27d4 |= 2;
    g_7c24c9 = t3.FUN_446080();
}
KEEP_METHOD(void, Options_4d76f0, FUN_4d76f0, ())

struct Text_48d0c0
{
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
    void FUN_48cbc0(const char *);
    void FUN_48cef0(int, int);
};
const char *FUN_465eb0(int);
extern int g_780258;
void FUN_440930();

struct Screen_4eb1e0
{
    char pad0[0x960];
    Text_48d0c0 text;
    char pad961[0x1c05 - 0x961];
    char b1c05;

    void FUN_48d6d0();
    bool FUN_4eb1e0();
};

bool Screen_4eb1e0::FUN_4eb1e0()
{
    FUN_48d6d0();
    b1c05 = 1;
    text.FUN_48d0c0(FUN_465eb0(0x33b), FUN_465eb0(0x338), 1, 100.0f, 150.0f, 440.0f, 100.0f, 0x11, 0);
    text.FUN_48cbc0(FUN_465eb0(0x210));
    text.FUN_48cef0(1, 0);
    if (g_780258 != 4)
        FUN_440930();
    return true;
}
KEEP_METHOD(bool, Screen_4eb1e0, FUN_4eb1e0, ())

struct Iface_4c6670
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};

struct Part_m3j_48e440
{
    void FUN_48e440();
};

struct Part_m3j_4eda60
{
    void FUN_4eda60();
};

struct Screen_4c6670
{
    char pad0[0x38];
    Sprite_m3j_465860 sprite;
    char padd8[0xa8c - 0xd8];
    char busy;
    char pada8d[0xa94 - 0xa8d];
    Iface_4c6670 iface;
    char pada98[0x1d44 - 0xa98];
    Part_m3j_4eda60 list;
    char pad1d45[0x1d80 - 0x1d45];
    Part_m3j_48e440 part;
    char pad1d81[0x21f8 - 0x1d81];
    int f21f8;

    void FUN_4ee380();
    void FUN_4c6670();
};

void Screen_4c6670::FUN_4c6670()
{
    sprite.FUN_465250();
    part.FUN_48e440();
    list.FUN_4eda60();
    iface.v4();
    FUN_4ee380();
    sprite.FUN_465250();
    sprite.FUN_465860(0x440001, 0x17, 0, 0, 1, 0.0f, 0.0f, 1.0f, 1.0f, -1.0f, 0);
    sprite.FUN_465970();
    busy = 1;
    f21f8 = 5;
}
KEEP_METHOD(void, Screen_4c6670, FUN_4c6670, ())

struct Iface_4ecb00
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
};

struct List_4ed250
{
    void FUN_4ed250();
    void FUN_4ed2a0();
};

struct Menu_4ecb00
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);
    char pad4[0x1a8 - 4];
    List_4ed250 list;
    char pad1a9[0x1e4 - 0x1a9];
    Iface_4ecb00 iface;

    void FUN_4eca10();
    void FUN_4ec930();
    void FUN_4ec850();
    int FUN_4ecb00();
};

int Menu_4ecb00::FUN_4ecb00()
{
    iface.v2();
    switch (v5(1))
    {
    case 0:
        FUN_4eca10();
    case 1:
        return 2;
    case 2:
        list.FUN_4ed250();
        return 0;
    case 4:
        list.FUN_4ed2a0();
        return 0;
    case 3:
        FUN_4ec930();
        return 0;
    case 5:
        FUN_4ec850();
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Menu_4ecb00, FUN_4ecb00, ())

struct Rect_48eee0
{
    int l;
    int t;
    int r;
    int b;
};

struct Text_48ee70
{
    void FUN_48ee70(int);
    void FUN_48ef40(int);
    void FUN_48ef30(int);
    void FUN_48e530(float, float);
    void FUN_48eee0(Rect_48eee0);
};

struct Screen_4e92d0
{
    char pad0[0x34];
    char b34;
    char pad35[0x3ffc - 0x35];
    Text_48ee70 text;
    char pad3ffd[0x446c - 0x3ffd];
    char b446c;
    char pad446d[0x447c - 0x446d];
    int f447c;

    void FUN_4e8f80();
    bool FUN_4e92d0();
};

bool Screen_4e92d0::FUN_4e92d0()
{
    Rect_48eee0 r;
    b34 = 0;
    FUN_4e8f80();
    text.FUN_48ee70(9);
    text.FUN_48ef40(5);
    text.FUN_48ef30(0xff3f474a);
    f447c = 1;
    text.FUN_48e530(300.0f, 330.0f);
    r.l = 300;
    r.t = 330;
    r.r = 570;
    r.b = 370;
    text.FUN_48eee0(r);
    b446c = 1;
    return true;
}
KEEP_METHOD(bool, Screen_4e92d0, FUN_4e92d0, ())

struct Screen_4ea330
{
    char pad0[0x34];
    char b34;
    char pad35[3];
    int f38;
    char pad3c[0x1f7c - 0x3c];
    Text_48ee70 text;
    char pad1f7d[0x23ec - 0x1f7d];
    char b23ec;
    char pad23ed[0x23fc - 0x23ed];
    int f23fc;

    void FUN_4ea210();
    bool FUN_4ea330();
};

bool Screen_4ea330::FUN_4ea330()
{
    Rect_48eee0 r;
    b34 = 0;
    f38 = 0;
    FUN_4ea210();
    text.FUN_48ee70(9);
    text.FUN_48ef40(5);
    text.FUN_48ef30(0xff3f474a);
    f23fc = 1;
    text.FUN_48e530(300.0f, 330.0f);
    r.l = 300;
    r.t = 330;
    r.r = 570;
    r.b = 370;
    text.FUN_48eee0(r);
    b23ec = 1;
    return true;
}
KEEP_METHOD(bool, Screen_4ea330, FUN_4ea330, ())

struct Car_50db50
{
    void FUN_505ca0(int, int, float, float, float);
};

struct Def_50db50
{
    int id;
    char pad4[0x70];
    short count;
};

struct Ent_50db50
{
    char pad[0x58];
    Def_50db50 *def;
};

struct Obj_50db50
{
    char pad0[0x80];
    Ent_50db50 *ent;
    char pad84[0x7660 - 0x84];
    int car;
};
int FUN_45afa0();

struct Hook_50db50
{
    int f0;
    Obj_50db50 *obj;
    int id;
    char padc[0x113c - 0xc];
    int items[0x20];

    void FUN_49a650();
    void FUN_50db50();
};

void Hook_50db50::FUN_50db50()
{
    Obj_50db50 *o;
    Ent_50db50 *e;
    Def_50db50 *d;
    int i;
    FUN_49a650();
    o = obj;
    if (!o)
        return;
    e = o->ent;
    if (!e)
        return;
    d = e->def;
    if (!d || !o->car || d->id != id)
        return;
    for (i = 0; i < d->count; i++)
    {
        int item = items[i];
        ((Car_50db50 *)obj)->FUN_505ca0(item, FUN_45afa0(), 5.0f, 1.5f, 2.5f);
    }
}
KEEP_METHOD(void, Hook_50db50, FUN_50db50, ())

extern char g_84b200;
int FUN_43f8f0();
void FUN_4409c0();

struct Obj_m3j_4c5440
{
    void FUN_4c5440();
    char data[0xc0];
};

struct Screen_4d5db0
{
    int f0;
    int state;
    char pad8[0x2c];
    Part_m3j_48e440 part;
    char pad35[0x73c - 0x35];
    Obj_m3j_4c5440 a;
    Obj_m3j_4c5440 b;
    Obj_m3j_4c5440 c;

    void FUN_4d5db0();
};

void Screen_4d5db0::FUN_4d5db0()
{
    if ((FUN_4035f0()->mode == 3 && g_780258 != 4) || g_84b200 == 1)
    {
        FUN_4409c0();
        g_84b200 = 0;
    }
    if (FUN_4035f0()->mode == 3 && state != 0x21)
    {
        Game_m3j_4035f0 *g = FUN_4035f0();
        g->FUN_440de0(FUN_43f8f0());
    }
    part.FUN_48e440();
    a.FUN_4c5440();
    b.FUN_4c5440();
    c.FUN_4c5440();
}
KEEP_METHOD(void, Screen_4d5db0, FUN_4d5db0, ())

struct Blob_4f1f90
{
    char *data;
    int f4;
};
extern char g_62563c[];
int FUN_4239c0(const char *, const char *);
int FUN_423f10(int);
void FUN_440d90(const char *);
void FUN_440d10(int);
void FUN_440d50(int);
void FUN_440d30();
void FUN_440d70();
void FUN_423cb0(char *, int, int, int);
void FUN_423bd0(int);

int FUN_4f1f90(const char *name, Blob_4f1f90 **out)
{
    int f = FUN_4239c0(name, g_62563c);
    int size;
    char *buf;
    Blob_4f1f90 *b;
    if (f)
    {
        size = FUN_423f10(f);
        FUN_440d90(name);
        FUN_440d10(0);
        FUN_440d50(0);
        buf = (char *)malloc(size + 8);
        b = (Blob_4f1f90 *)(buf + size);
        b->data = buf;
        b->f4 = 0;
        *out = b;
        FUN_440d30();
        FUN_440d70();
        FUN_440d90(0);
        FUN_423cb0((*out)->data, size, 1, f);
        FUN_423bd0(f);
        return 1;
    }
    return 0;
}
KEEP_FUNCTION(FUN_4f1f90)

// NONMATCHING: the EXE jump table also covers case 16 (default value).
int FUN_4d6700(int what)
{
    switch (what)
    {
    case 1:
    case 9:
        return 0;
    case 2:
    case 10:
        return 1;
    case 3:
    case 11:
        return 2;
    case 4:
    case 12:
        return 3;
    case 5:
    case 8:
        return 5;
    case 6:
    case 7:
        return 4;
    case 13:
        return 8;
    case 14:
        return 6;
    case 15:
        return 7;
    case 16:
    default:
        return -1;
    }
}
KEEP_FUNCTION(FUN_4d6700)

struct Frame_51bba0
{
    int a;
    int b;
    int c;
};
void FUN_4249f0(int);

struct Anim_51bba0
{
    Frame_51bba0 *frames;
    Sprite_m3j_465860 sprite;
    char pada4[0xb0 - 0xa4];
    int current;
    int left;
    int f8;
    float fbc;
    float fc0;
    char padc4[0xe0 - 0xc4];
    float fe0;
    float fe4;

    void FUN_51bba0();
};

// NONMATCHING: the EXE reloads the frame index after storing it.
void Anim_51bba0::FUN_51bba0()
{
    int n = left;
    Frame_51bba0 *f;
    if (n <= 0)
        return;
    current = n;
    left = n - 1;
    f = &frames[current * 2];
    sprite.FUN_465250();
    sprite.FUN_465860(f->a, f->c, f->b, f8, 3, fbc, fc0, fe0, fe4, -1.0f, 0);
    sprite.FUN_465970();
    FUN_4249f0(1);
}
KEEP_METHOD(void, Anim_51bba0, FUN_51bba0, ())

extern signed char g_698af9;
extern int g_7b17f8;
void FUN_448520(int);

struct Screen_4e19e0
{
    char pad0[0x34];
    char b34;
    char b35;
    char pad36[2];
    int f38;
    int f3c;
    char pad40[8];
    int f48;
    int f4c;
    char pad50[0x578 - 0x50];
    int f578;
    char pad57c[0x1323 - 0x57c];
    char b1323;

    void FUN_4e0c70();
    bool FUN_4e19e0();
};

bool Screen_4e19e0::FUN_4e19e0()
{
    if (g_698af9 != -1)
    {
        FUN_448520(g_698af9);
        g_698af9 = -1;
    }
    b35 = 0;
    b34 = 0;
    f578 = 2;
    f38 = 0;
    f3c = -1;
    FUN_4e0c70();
    f4c = 0;
    f48 = g_7b17f8;
    b1323 = 0;
    FUN_4035f0()->FUN_442f20(0, 0);
    FUN_4035f0()->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
    return true;
}
KEEP_METHOD(bool, Screen_4e19e0, FUN_4e19e0, ())
