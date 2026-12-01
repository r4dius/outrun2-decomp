// Game functions from 0x4b99e0 upwards (eighth batch).
#include "matching.h"

struct Rec_5212d0
{
    char pad0[8];
    short a;
    signed char b;
    char padb[9];
};

// NONMATCHING: the EXE unrolls the scan five times with two counters.
int FUN_5212d0(Rec_5212d0 *r)
{
    int i;
    for (i = 0; i < 100; i++)
    {
        if (r[i].a < 0 || r[i].b < 0)
            return i;
    }
    return i;
}
KEEP_FUNCTION(FUN_5212d0)

struct Base_m3h_49a650
{
    void FUN_49a650();
};

struct Hud_507100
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
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
    int f18;
    int f1c;
    int f20;
    int f24;
    int f28;
    char b2c;
    char pad2d[3];
    int f30;
    char pad34[0x54 - 0x34];
    int f54;
    int f58;
    int f5c;
    int f60;
    float f64;
    char pad68[0x7c - 0x68];
    int handle;

    void FUN_49a650();
    void FUN_507100();
};
void FUN_411b20(int);
void FUN_440d50(int);
void FUN_440d70();

void Hud_507100::FUN_507100()
{
    FUN_49a650();
    fc = 0;
    f10 = -1;
    f14 = 0;
    f18 = 0;
    f1c = 0;
    f20 = 0;
    f30 = 0;
    f24 = 0;
    f54 = 0xae;
    f58 = 0x9a;
    f5c = 4;
    f60 = 0x1e;
    f64 = 0.0f;
    f28 = 0;
    b2c = 0;
    if (handle)
        FUN_411b20(handle);
    FUN_440d50(1);
    v9();
    FUN_440d70();
}
KEEP_METHOD(void, Hud_507100, FUN_507100, ())

extern unsigned int g_689b24;
extern int g_84a2e8[];
extern int g_689ad4[];
int FUN_46bbe0(int);
void FUN_448ad0(int, int);
int FUN_448960(int);

void FUN_4bf260()
{
    int state;
    if (g_689b24 >= 10)
        return;
    state = g_84a2e8[g_689b24];
    if (state == 0)
    {
        FUN_448ad0(FUN_46bbe0(g_689ad4[g_689b24]), state);
        g_84a2e8[g_689b24] = 1;
        return;
    }
    if (state == 1 && FUN_448960(FUN_46bbe0(g_689ad4[g_689b24])))
    {
        g_84a2e8[g_689b24] = 2;
        g_689b24++;
    }
}
KEEP_FUNCTION(FUN_4bf260)

struct Obj_65f0c0
{
    void FUN_493dd0();
};
extern Obj_65f0c0 g_65f0c0;
extern char g_6255d5[];
extern char g_672df8;
void FUN_48ee80(char *, const char *);

struct Panel_51c600
{
    void FUN_51c600();
    void FUN_51c440(int, int);
};

struct Screen_4db320
{
    char pad0[0x34];
    char b34;
    char pad35[3];
    int f38;
    char pad3c[8];
    Panel_51c600 panel;
    char pad45[0x26161 - 0x45];
    char page;
    char pad26162[0x27140 - 0x26162];
    char b27140;
    char pad27141[3];
    char name[0x40];

    void FUN_4db1e0(int, int);
    void FUN_4db320();
};

void Screen_4db320::FUN_4db320()
{
    char p;
    b27140 = 0;
    FUN_48ee80(name, g_6255d5);
    f38 = 0;
    b34 = 0;
    g_65f0c0.FUN_493dd0();
    panel.FUN_51c600();
    panel.FUN_51c440(1, 0);
    p = page;
    if (p == 0 || p == 4 || p == 6 || p == 5)
    {
        if (p == 6)
            g_672df8 = 1;
        FUN_4db1e0(0, 5);
    }
}
KEEP_METHOD(void, Screen_4db320, FUN_4db320, ())

struct Item_50e460
{
    char pad[0x24];
    unsigned char kind;
    char pad25[7];
};

struct Def_50e460
{
    char pad[0x70];
    short count1;
    short count2;
};

struct Src_50e460
{
    char pad[0x58];
    Def_50e460 *def;
};

struct Board_50e460
{
    char pad0[0xc];
    Item_50e460 items[0x30];
    char pad[0x8a4 - 0xc - 0x30 * 0x2c];
    Item_50e460 items2[0x30];

    void FUN_50dbe0(Src_50e460 *, Item_50e460 *, int);
    void FUN_50e460(Src_50e460 *);
};

void Board_50e460::FUN_50e460(Src_50e460 *src)
{
    Def_50e460 *def = src->def;
    int i;
    for (i = 0; i < def->count1; i++)
        FUN_50dbe0(src, &items[i], items[i].kind);
    for (i = 0; i < def->count2; i++)
        FUN_50dbe0(src, &items2[i], items[i].kind);
}
KEEP_METHOD(void, Board_50e460, FUN_50e460, (Src_50e460 *))

struct Iface_4de930
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};
extern unsigned char g_7c27d4;
extern int g_7c24ec;
void FUN_4409c0();
void FUN_450230(int);
int FUN_4505d0();
void FUN_4857c0();
bool FUN_43f860();
void FUN_43f8c0(int);

struct Screen_4de930
{
    char pad0[0x34];
    int state;
    Iface_4de930 iface;
    char pad3c[0x12e8 - 0x3c];
    char b12e8;

    void FUN_4de930();
};

void Screen_4de930::FUN_4de930()
{
    int v;
    iface.v4();
    if (b12e8)
    {
        FUN_4409c0();
        b12e8 = 0;
    }
    if (state == 3)
    {
        FUN_450230(7);
        int old = g_7c24ec;
        v = FUN_4505d0();
        v += old;
        g_7c27d4 |= 2;
        g_7c24ec = v;
        FUN_4857c0();
        if (FUN_43f860())
            FUN_43f8c0(0x22);
        else
            FUN_43f8c0(0x1b);
    }
}
KEEP_METHOD(void, Screen_4de930, FUN_4de930, ())

struct Cfg_535ef0
{
    char pad[0x208];
    unsigned int flags;
};

struct Game_m3h_4035f0
{
    Cfg_535ef0 *FUN_535ef0();
};
Game_m3h_4035f0 *FUN_4035f0();
extern int *g_69e868[];
extern int g_5ce70c[];
struct Mgr_m3h_7c23e0
{
    int pad;
};
extern Mgr_m3h_7c23e0 g_7c23e0;
int FUN_4e81d0(int, Mgr_m3h_7c23e0 *);

// NONMATCHING: eax/ecx swapped for the slot value and the sum.
bool __stdcall FUN_4e90e0(int k)
{
    unsigned int i;
    int idx = (FUN_4035f0()->FUN_535ef0()->flags >> 8) & 7;
    if (!k)
        return true;
    for (i = 0; i < 4; i++)
    {
        int v = g_69e868[idx][k * 4 + i];
        if (v != -1)
        {
            int r = FUN_4e81d0(v + g_5ce70c[idx], &g_7c23e0);
            if (r != 7 && r >= 4)
                return true;
        }
    }
    return false;
}
KEEP_FUNCTION(FUN_4e90e0)

struct Voice_51b650
{
    char pad0[0x16];
    unsigned short id;
    char pad18[4];
    int bank;
};
extern int g_85b2e8;
extern float g_85b2bc;
extern float g_85b2d4;
extern float g_85b2d8;
extern float g_85b2dc;
void FUN_409f30();
void FUN_40a010();
void FUN_51b420(int, float, unsigned short);

void FUN_51b650(Voice_51b650 *v, float pitch, float volume)
{
    g_85b2e8 = 2;
    g_85b2bc = volume;
    if (v)
    {
        g_85b2d4 = 0.0f;
        g_85b2d8 = 0.0f;
        g_85b2dc = 0.0f;
        FUN_409f30();
        FUN_51b420(v->bank, pitch * (1.0f / 60.0f), v->id);
        FUN_40a010();
    }
    g_85b2e8 = 0;
}
KEEP_FUNCTION(FUN_51b650)

struct Sprite_m3h_465860
{
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    char data[0xa0];
};

struct Hud2_4fe3c0
{
    char pad0[0x5808];
    int level;
    char pad580c[0x5d28 - 0x580c];
    Sprite_m3h_465860 sprite5d28;
    Sprite_m3h_465860 sprite;
    char pad5e68[0x7624 - 0x5e68];
    float f7624;
    int f7628;
    int counter;

    void FUN_4fe3c0();
};

void Hud2_4fe3c0::FUN_4fe3c0()
{
    int c = counter;
    if (c == 0)
    {
        sprite.FUN_465860(0x2b0020, -1, -1, 2, c, 170.0f, -50.0f, 1.3f, 1.1f, 1.0f, c);
        counter++;
        return;
    }
    if (c == 200)
    {
        sprite.FUN_465970();
        counter++;
        return;
    }
    if (c == 340)
        sprite.FUN_465250();
    counter++;
}
KEEP_METHOD(void, Hud2_4fe3c0, FUN_4fe3c0, ())

struct Sprite_m3h_4652e0
{
    int FUN_4652e0();
    char data[0xa0];
};

struct Net_m3h_7d68ac
{
    char pad[5];
    char active;
};
extern Net_m3h_7d68ac *g_7d68ac;
Net_m3h_7d68ac **g_7d68ac_addr_h = &g_7d68ac;

struct Iface_4c7fb0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
};

struct Part_m3h_48dda0
{
    void FUN_48dda0();
};
void FUN_4465e0(int, int, int);

struct Screen_4c7fb0
{
    char pad0[0x38];
    Sprite_m3h_4652e0 sprite;
    char padd8[0x574 - 0xd8];
    Part_m3h_48dda0 part;
    char pad575[0xa8c - 0x575];
    char busy;
    char pada8d[0x1a88 - 0xa8d];
    Iface_4c7fb0 iface;
    char pad1a8c[0x1f14 - 0x1a8c];
    Iface_4c7fb0 iface2;
    char pad1f18[0x31c4 - 0x1f18];
    char hasExtra;

    void FUN_4ee090();
    void FUN_4c7f30();
    void FUN_4c7fb0();
};

void Screen_4c7fb0::FUN_4c7fb0()
{
    if (sprite.FUN_4652e0() && !busy)
    {
        if (g_7d68ac && g_7d68ac->active)
            FUN_4ee090();
        part.FUN_48dda0();
        iface.v3();
        FUN_4c7f30();
        FUN_4465e0(0, 0, 2);
        if (hasExtra)
            iface2.v3();
    }
}
KEEP_METHOD(void, Screen_4c7fb0, FUN_4c7fb0, ())

struct Item_4c2240
{
    char pad0[8];
    unsigned char b8;
    char pad9;
    unsigned char ba;
    char padb[5];
    short timer;
    short count;
    char pad14[5];
    char b19;
    char b1a;
    char pad1b[0x3e - 0x1b];
    char b3e;
};

struct Game_m3h2_4035f0
{
    char pad[0x518];
    int f518;
};
Game_m3h2_4035f0 *FUN_4035f0_h2();
int FUN_453720(int);
extern int g_844950;
extern char g_84a2a8;
extern int g_8449f4;

// NONMATCHING: the EXE masks the first flag byte in memory and puts the zero branch first.
void FUN_4c2240(Item_4c2240 *p)
{
    p->b8 &= ~3;
    p->ba &= ~3;
    g_844950 = 0;
    p->timer = 600;
    p->count = 60;
    if (FUN_4035f0_h2()->f518 > 0 || FUN_453720(0) <= 100)
    {
        p->b3e = 0;
        p->b19 = 0;
        p->b1a = 0;
        g_84a2a8 = 0;
        g_8449f4 = 3;
        return;
    }
    p->b3e = 1;
    p->b19 = 1;
    p->b1a = 1;
    g_84a2a8 = 0;
    g_8449f4 = 3;
}
KEEP_FUNCTION(FUN_4c2240)

extern char g_65a7ac;
struct Ids_m3h
{
    int ids[30];
    int count;
};
extern Ids_m3h g_84b880;
int FUN_4bfa70(int, int);

struct Mgr2_m3h_7c23e0
{
    bool FUN_447730(int, int);
};

void FUN_4ee7d0(int a)
{
    int i;
    g_84b880.count = 0;
    if (g_65a7ac == 1)
    {
        for (i = 1; i < 9; i++)
        {
            if (FUN_4bfa70(a, i))
                g_84b880.ids[g_84b880.count++] = i;
        }
        return;
    }
    for (i = 1; i < 9; i++)
    {
        if (((Mgr2_m3h_7c23e0 *)&g_7c23e0)->FUN_447730(a, i))
            g_84b880.ids[g_84b880.count++] = i;
    }
}
KEEP_FUNCTION(FUN_4ee7d0)

struct Slider_4469c0
{
    void FUN_4469c0();
    void FUN_4463a0(int, int, int);
    char data[0xc0];
};
extern float g_692bfc;
extern float g_692c00;

struct Options_4d6370
{
    char pad0[0x34];
    Part_m3h_48dda0 part;
    char pad35[0x7fc - 0x35];
    Slider_4469c0 music;
    Slider_4469c0 effects;

    void FUN_4d6370();
};

void Options_4d6370::FUN_4d6370()
{
    part.FUN_48dda0();
    music.FUN_4469c0();
    effects.FUN_4469c0();
    music.FUN_4463a0((int)g_692bfc, (int)(float)(int)g_692c00, 0x97);
    effects.FUN_4463a0((int)g_692bfc, (int)((float)(int)g_692c00 + 16.0f), 0x97);
}
KEEP_METHOD(void, Options_4d6370, FUN_4d6370, ())

extern int g_5e0d40[];
extern int g_5e0d5c[];
extern int g_5e0d78[];
extern int *g_850b98;

struct Hud_4fe290
{
    char pad0[0x74];
    int mode;
    char pad78[0x5808 - 0x78];
    int level;
    char pad580c[0x5d28 - 0x580c];
    Sprite_m3h_465860 sprite;
    char pad5dc8[0x7624 - 0x5dc8];
    float f7624;
    int f7628;

    void FUN_4fe290();
};

void Hud_4fe290::FUN_4fe290()
{
    int *table;
    switch (mode)
    {
    default:
        table = g_5e0d5c;
        break;
    case 0:
        table = g_5e0d40;
        break;
    case 1:
        table = g_5e0d5c;
        break;
    case 2:
        table = g_5e0d78;
        break;
    }
    int id = table[level];
    g_850b98 = table;
    sprite.FUN_465860(id, -1, -1, 4, 1, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    sprite.FUN_465970();
    f7624 = 0.0f;
    f7628 = 1;
}
KEEP_METHOD(void, Hud_4fe290, FUN_4fe290, ())

struct Cell_509d00
{
    int a;
    int b;
    float f8;
    float fc;
    float f10;
    float f14;
    float f18;
    float f1c;
    float f20;
    float f24;
    float f28;
    float f2c;
    float f30;
    char b34;
    char b35;
    char b36;
    char pad37;
};

struct Map_509d00 : Base_m3h_49a650
{
    int f0;
    int f4;
    int f8;
    Cell_509d00 cells[20];
    float f46c;
    float f470;

    void FUN_509d00();
};

// NONMATCHING: the EXE biases the cell pointer and keeps 410 in esi.
void Map_509d00::FUN_509d00()
{
    Cell_509d00 *c;
    int n;
    FUN_49a650();
    c = cells;
    for (n = 20; n; n--)
    {
        c->a = 410;
        c->b = 410;
        c->f10 = 0.0f;
        c->fc = 0.0f;
        c->f8 = 0.0f;
        c->f1c = 0.0f;
        c->f18 = 0.0f;
        c->f14 = 0.0f;
        c->f28 = 0.0f;
        c->f24 = 0.0f;
        c->f20 = 0.0f;
        c->f2c = 0.0f;
        c->f30 = 0.0f;
        c->b34 = 0;
        c->b35 = 0;
        c->b36 = 0;
        c++;
    }
    f46c = 0.0f;
    f470 = 0.0f;
}
KEEP_METHOD(void, Map_509d00, FUN_509d00, ())
