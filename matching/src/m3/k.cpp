// Game functions from 0x4b99e0 upwards (eleventh batch).
#include "matching.h"
#include <string.h>

struct Game_m3k_4035f0
{
    char pad[0x51c];
    struct Part_m3k_447000
    {
        void FUN_447000(int, int);
    } part;

    Part_m3k_447000 *getPart()
    {
        return &part;
    }

    void FUN_440ea0(int, int, int, int, int, int, int, int);
    void FUN_442f20(int, int);
};
Game_m3k_4035f0 *FUN_4035f0();
extern char g_7d68bc;
extern char g_5ca08c[];
void FUN_48ee80(char *, const char *);

struct Slot_4cad70
{
    int active;
    char pad[0x144c - 4];
};

struct Lobby_4cad70
{
    char pad0[0x330];
    char shown;
    char pad331[0x13414 - 0x331];
    Slot_4cad70 slots[10];

    void FUN_4cad70();
};

void Lobby_4cad70::FUN_4cad70()
{
    int i;
    if (g_7d68bc)
        return;
    for (i = 0; i < 10; i++)
    {
        if (slots[i].active)
        {
            if (!shown)
            {
                FUN_4035f0()->FUN_440ea0(-1, -1, -1, -1, -1, -1, 8, 0x296);
                shown = 1;
            }
            return;
        }
    }
    if (shown)
    {
        FUN_4035f0()->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
        shown = 0;
    }
}
KEEP_METHOD(void, Lobby_4cad70, FUN_4cad70, ())

struct Slot_4ce7a0
{
    int active;
    char pad[0x144c - 4];
};

struct Lobby_4ce7a0
{
    char pad0[0x291];
    char shown;
    char pad292[0x13370 - 0x292];
    Slot_4ce7a0 slots[10];

    void FUN_4ce7a0();
};

void Lobby_4ce7a0::FUN_4ce7a0()
{
    int i;
    if (g_7d68bc)
        return;
    for (i = 0; i < 10; i++)
    {
        if (slots[i].active)
        {
            if (!shown)
            {
                FUN_4035f0()->FUN_440ea0(-1, -1, -1, -1, -1, -1, 8, 0x296);
                shown = 1;
            }
            return;
        }
    }
    if (shown)
    {
        FUN_4035f0()->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
        shown = 0;
    }
}
KEEP_METHOD(void, Lobby_4ce7a0, FUN_4ce7a0, ())

struct Slot_4d0040
{
    int active;
    char pad[0x144c - 4];
};

struct Lobby_4d0040
{
    char pad0[0x3d2];
    char shown;
    char pad3d3[0x134b4 - 0x3d3];
    Slot_4d0040 slots[10];

    void FUN_4d0040();
};

void Lobby_4d0040::FUN_4d0040()
{
    int i;
    if (g_7d68bc)
        return;
    for (i = 0; i < 10; i++)
    {
        if (slots[i].active)
        {
            if (!shown)
            {
                FUN_4035f0()->FUN_440ea0(-1, -1, -1, -1, -1, -1, 8, 0x296);
                shown = 1;
            }
            return;
        }
    }
    if (shown)
    {
        FUN_4035f0()->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
        shown = 0;
    }
}
KEEP_METHOD(void, Lobby_4d0040, FUN_4d0040, ())

struct Slot_4d1f80
{
    int active;
    char pad[0x144c - 4];
};

struct Lobby_4d1f80
{
    char pad0[0x513];
    char shown;
    char pad514[0x135f4 - 0x514];
    Slot_4d1f80 slots[10];

    void FUN_4d1f80();
};

void Lobby_4d1f80::FUN_4d1f80()
{
    int i;
    if (g_7d68bc)
        return;
    for (i = 0; i < 10; i++)
    {
        if (slots[i].active)
        {
            if (!shown)
            {
                FUN_4035f0()->FUN_440ea0(-1, -1, -1, -1, -1, -1, 8, 0x296);
                shown = 1;
            }
            return;
        }
    }
    if (shown)
    {
        FUN_4035f0()->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
        shown = 0;
    }
}
KEEP_METHOD(void, Lobby_4d1f80, FUN_4d1f80, ())

struct Menu_4cb270
{
    char pad0[0x26459];
    signed char page;
    char pad2645a[0x27afc - 0x2645a];
    char name[0x40];

    void FUN_4ca9b0(int);
    void FUN_4cb270();
};

void Menu_4cb270::FUN_4cb270()
{
    if (g_7d68bc)
    {
        switch (page)
        {
        case 0:
            FUN_4ca9b0(0);
            return;
        case 1:
            FUN_4ca9b0(2);
            return;
        case 2:
            FUN_4ca9b0(1);
            return;
        case 3:
            FUN_4ca9b0(6);
            return;
        case 4:
            FUN_4ca9b0(3);
            return;
        case 5:
            FUN_4ca9b0(4);
            return;
        case 6:
            FUN_4ca9b0(5);
            return;
        }
    }
    else
    {
        switch (page)
        {
        case 0:
            FUN_4ca9b0(6);
            return;
        case 1:
            FUN_4ca9b0(2);
            return;
        case 2:
            FUN_4ca9b0(1);
            return;
        }
    }
    FUN_48ee80(name, g_5ca08c);
}
KEEP_METHOD(void, Menu_4cb270, FUN_4cb270, ())

struct Menu_4ceb60
{
    char pad0[0x263b5];
    signed char page;
    char pad263b6[0x275d0 - 0x263b6];
    char name[0x40];

    void FUN_4ce540(int);
    void FUN_4ceb60();
};

void Menu_4ceb60::FUN_4ceb60()
{
    if (g_7d68bc)
    {
        switch (page)
        {
        case 0:
            FUN_4ce540(0);
            return;
        case 1:
            FUN_4ce540(2);
            return;
        case 2:
            FUN_4ce540(1);
            return;
        case 3:
            FUN_4ce540(6);
            return;
        case 4:
            FUN_4ce540(3);
            return;
        case 5:
            FUN_4ce540(4);
            return;
        case 6:
            FUN_4ce540(5);
            return;
        }
    }
    else
    {
        switch (page)
        {
        case 0:
            FUN_4ce540(6);
            return;
        case 1:
            FUN_4ce540(2);
            return;
        case 2:
            FUN_4ce540(1);
            return;
        }
    }
    FUN_48ee80(name, g_5ca08c);
}
KEEP_METHOD(void, Menu_4ceb60, FUN_4ceb60, ())

struct Menu_4d0550
{
    char pad0[0x264f9];
    signed char page;
    char pad264fa[0x27714 - 0x264fa];
    char name[0x40];

    void FUN_4cfdb0(int);
    void FUN_4d0550();
};

void Menu_4d0550::FUN_4d0550()
{
    if (g_7d68bc)
    {
        switch (page)
        {
        case 0:
            FUN_4cfdb0(0);
            return;
        case 1:
            FUN_4cfdb0(2);
            return;
        case 2:
            FUN_4cfdb0(1);
            return;
        case 3:
            FUN_4cfdb0(6);
            return;
        case 4:
            FUN_4cfdb0(3);
            return;
        case 5:
            FUN_4cfdb0(4);
            return;
        case 6:
            FUN_4cfdb0(5);
            return;
        }
    }
    else
    {
        switch (page)
        {
        case 0:
            FUN_4cfdb0(6);
            return;
        case 1:
            FUN_4cfdb0(2);
            return;
        case 2:
            FUN_4cfdb0(1);
            return;
        }
    }
    FUN_48ee80(name, g_5ca08c);
}
KEEP_METHOD(void, Menu_4d0550, FUN_4d0550, ())

struct Menu_4d2680
{
    char pad0[0x26639];
    signed char page;
    char pad2663a[0x27854 - 0x2663a];
    char name[0x40];

    void FUN_4d1cf0(int);
    void FUN_4d2680();
};

void Menu_4d2680::FUN_4d2680()
{
    if (g_7d68bc)
    {
        switch (page)
        {
        case 0:
            FUN_4d1cf0(0);
            return;
        case 1:
            FUN_4d1cf0(2);
            return;
        case 2:
            FUN_4d1cf0(1);
            return;
        case 3:
            FUN_4d1cf0(6);
            return;
        case 4:
            FUN_4d1cf0(3);
            return;
        case 5:
            FUN_4d1cf0(4);
            return;
        case 6:
            FUN_4d1cf0(5);
            return;
        }
    }
    else
    {
        switch (page)
        {
        case 0:
            FUN_4d1cf0(6);
            return;
        case 1:
            FUN_4d1cf0(2);
            return;
        case 2:
            FUN_4d1cf0(1);
            return;
        }
    }
    FUN_48ee80(name, g_5ca08c);
}
KEEP_METHOD(void, Menu_4d2680, FUN_4d2680, ())


struct Text_m3k_48e530
{
    virtual void v0();
    virtual void v1();
    void FUN_48e530(float, float);
    void FUN_48ef40(int);
    char pad[0x48c - 4];
};
extern char g_626468[];
extern int g_69cd58[];
extern float g_69cdd0;
extern float g_69cdd4;
void FUN_48f280(Text_m3k_48e530 *, const char *, int, int, int);

struct Screen_4e7b60
{
    char pad0[0x34];
    int f34;
    Text_m3k_48e530 texts[30];

    bool FUN_4e7b60();
};

bool Screen_4e7b60::FUN_4e7b60()
{
    int base = 0;
    int group = 8;
    int i;
    Text_m3k_48e530 *t;
    for (i = 0, t = texts; i < 30; i++, t++)
    {
        if (i >= base + 5)
        {
            base = i;
            group++;
        }
        t->v1();
        FUN_48f280(t, g_626468, 0, -1, g_69cd58[i]);
        t->FUN_48e530(75.0f, (float)i * g_69cdd0 + g_69cdd4);
        t->FUN_48ef40(group);
    }
    f34 = 0;
    return true;
}
KEEP_METHOD(bool, Screen_4e7b60, FUN_4e7b60, ())

struct Car_518420
{
    char pad0[0x340];
    float f340;
    char pad344[0x434 - 0x344];
    float f434;
    char pad438[0x528 - 0x438];
    float f528;
    char pad52c[2];
    short w52e;
    char pad530[0x61c - 0x530];
    float f61c;
    char pad620[2];
    short w622;
};

void FUN_518420(Car_518420 *c)
{
    if (c->w52e < 0 && c->f434 > c->f340)
        c->f434 = c->f340;
    if (c->w622 > 0 && c->f340 > c->f434)
        c->f340 = c->f434;
    if (c->f340 > c->f528)
        c->f528 = c->f340;
    if (c->f434 > c->f61c)
        c->f61c = c->f434;
}
KEEP_FUNCTION(FUN_518420)

void FUN_401030(int);
void FUN_4afea0(int);
int FUN_428320(int, int, int);

struct Screen_4c5180
{
    int f0;
    int state;
    char pad8[0x740 - 8];
    int f740;
    int sound;
    char pad748[4];
    int f74c;
    char b750;
    char b751;
    char pad752[2];
    int f754;

    bool FUN_4c5180();
};

bool Screen_4c5180::FUN_4c5180()
{
    state = 0x15;
    f74c = 0;
    f754 = 0;
    FUN_401030(0);
    FUN_4afea0(1);
    sound = FUN_428320(0x4400d8, 0, 0);
    f740 = 0;
    b751 = 0;
    FUN_4035f0()->FUN_442f20(0, 0);
    FUN_4035f0()->getPart()->FUN_447000(0, 0);
    FUN_4035f0()->FUN_440ea0(-1, -1, -1, -1, -1, -1, -1, -1);
    b750 = 1;
    return true;
}
KEEP_METHOD(bool, Screen_4c5180, FUN_4c5180, ())

void FUN_42ca60(int);
void FUN_42c360(int);
int FUN_42c370(const char *);

struct Label_4edaf0
{
    int kind;
    int x;
    int y;
    int fc;
    int width;
    int f14;
    int length;
    int f1c;
    int f20;
    char text[0x63];
    char b87;
    int f88;

    void FUN_4edaf0(const char *, int, int, int, int);
    void FUN_4f1ce0(int);
};

void Label_4edaf0::FUN_4edaf0(const char *s, int a, int b, int c, int d)
{
    kind = 0xe;
    x = a;
    y = b;
    fc = 0;
    f20 = 0;
    f1c = 0;
    width = 0;
    f14 = 0x280;
    length = 0;
    FUN_42ca60(9);
    FUN_42c360(0x100);
    width = FUN_42c370(s);
    f14 = c;
    length = strlen(s);
    strncpy(text, s, 100);
    b87 = 0;
    f88 = d;
}
KEEP_METHOD(void, Label_4edaf0, FUN_4edaf0, (const char *, int, int, int, int))

struct Sprite_m3k_465250
{
    void FUN_465250();
    char data[0xa0];
};
extern char g_6255d5[];
extern int g_6a3328;

struct Menu_4ee2e0
{
    char pad0[0x34];
    char b34;
    char pad35[0xd8 - 0x35];
    Label_4edaf0 rows[7];
    int marks[7];
    Sprite_m3k_465250 sprite;
    int f568;

    void FUN_4ee2e0();
};

void Menu_4ee2e0::FUN_4ee2e0()
{
    int i = 0;
    int *mark = marks;
    Label_4edaf0 *row = rows;
    int n;
    for (n = 7; n; n--)
    {
        row->FUN_4edaf0(g_6255d5, 0x1d3, (int)((float)i * 13.0f + 2.4e+02f), g_6a3328, -1);
        row->FUN_4f1ce0(1);
        *mark = -2;
        i++;
        mark++;
        row++;
    }
    sprite.FUN_465250();
    f568 = 0;
    b34 = 1;
}
KEEP_METHOD(void, Menu_4ee2e0, FUN_4ee2e0, ())

struct Tune_502420
{
    char pad[0x10a0];
    unsigned int maxGear;
};

struct Car_502420
{
    char pad0[0x38];
    int mode;
    char pad3c[0x1c4 - 0x3c];
    float rpm;
    char pad1c8[0x208 - 0x1c8];
    unsigned int gear;
    char pad20c[0x282 - 0x20c];
    char b282;
    char pad283[0x296 - 0x283];
    char shift;
    char pad297[0x2b4 - 0x297];
    Tune_502420 *tune;
    char pad2b8[0xe10 - 0x2b8];
    float up[7];
    float down[7];
    float down2[7];
};

// NONMATCHING: register choice for the gear clamp (the EXE loads the tune pointer into edx).
void FUN_502420(Car_502420 *c)
{
    float *down = c->mode < 0x80 ? c->down : c->down2;
    unsigned int g = c->gear;
    unsigned int max;
    Tune_502420 *t;
    if (c->rpm > c->up[g] && c->mode < 0x80)
    {
        g++;
        c->shift = 1;
        c->gear = g;
    }
    else if (down[g] > c->rpm && !c->b282)
    {
        g--;
        c->shift = 3;
        c->gear = g;
    }
    t = c->tune;
    g = c->gear;
    max = t->maxGear;
    if (g > max)
        c->gear = max;
    else
        c->gear = g;
}
KEEP_FUNCTION(FUN_502420)

struct Mat_82f5f0
{
    char pad[0xa4];
};
extern Mat_82f5f0 g_82f5f0[];
extern int g_82f388[];

struct Vec3_514ac0
{
    float x;
    float y;
    float z;
};

struct Obj_514ac0
{
    int mat;
    int flags;
    int tex;
    int fc;
    Vec3_514ac0 pos;
};
void FUN_409f90_k(Vec3_514ac0 *);
void FUN_4052b0();
void FUN_4052c0();
void FUN_40a010();
int FUN_514eb0(Obj_514ac0 *);
void FUN_514280(Mat_82f5f0 *, int, int, int, int);

struct Draw_514ac0
{
    char pad0[0x50];
    int f50;
    int f54;
    int f58;
    int f5c;

    void FUN_513d10(Mat_82f5f0 *);
    void FUN_513e40(Mat_82f5f0 *, int, int);
    void FUN_514ac0(Obj_514ac0 *);
};

void Draw_514ac0::FUN_514ac0(Obj_514ac0 *o)
{
    Mat_82f5f0 *m = &g_82f5f0[o->mat];
    int fl = o->flags;
    if (!(fl & 0x8000))
        return;
    if ((fl & 8) && !(fl & 4))
        return;
    FUN_409f90_k(&o->pos);
    FUN_4052b0();
    FUN_514280(m, g_82f388[o->tex], FUN_514eb0(o), 0, -1);
    FUN_513d10(m);
    FUN_513e40(m, f50, f58);
    FUN_513e40(m, f54, f5c);
    FUN_4052c0();
    FUN_40a010();
}
KEEP_METHOD(void, Draw_514ac0, FUN_514ac0, (Obj_514ac0 *))
