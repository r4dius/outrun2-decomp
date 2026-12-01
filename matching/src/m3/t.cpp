// Game functions from 0x4b99e0 upwards (twentieth batch).
#include "matching.h"

struct Node_514700
{
    char pad[0x350];
};

struct Model_514700
{
    char pad0[0x10];
    short count;
    char pad12[0xa];
    Node_514700 *nodes;
};
extern unsigned int g_712e44;
extern unsigned short g_712e40;
extern unsigned short g_8577d0;
extern int g_712e3c;
void FUN_409ef0();
void FUN_40a220(Node_514700 *);
float __fastcall FUN_4493a0(int);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a290(int, int, int);
void FUN_40a360(float, float, float);
void FUN_405360(int, int, int, int, int, int);
void FUN_40a010();

void FUN_514700(Model_514700 *m)
{
    Node_514700 *n = m->nodes;
    int i;
    for (i = 0; i < m->count; i++, n++)
    {
        if (!(g_712e44 & (1 << i)))
        {
            FUN_409ef0();
            FUN_40a220(n);
            FUN_40a410(FUN_4493a0(g_712e40) * 9.58738019e-05f);
            FUN_40a3e0(FUN_4493a0(g_8577d0) * 9.58738019e-05f);
            FUN_40a290(0, 0, g_712e3c);
            FUN_40a360(0.1f, 0.1f, 0.2f);
            FUN_405360(0, 1, 0, 0, -1, 0);
            FUN_40a010();
        }
    }
}
KEEP_FUNCTION(FUN_514700)

unsigned char FUN_456d60();
int FUN_455b60(int);
unsigned char FUN_455b00(int);
void FUN_429530(int, float, float, int, int);

void FUN_4bb7c0()
{
    int i;
    for (i = 0; i < FUN_456d60(); i++)
    {
        if (FUN_455b60(i))
        {
            int v = FUN_455b00(i);
            FUN_429530(0x2c00e0, 8.0f, (float)v * 24.0f + 81.0f, 5, v);
        }
    }
    for (i = 0; i < FUN_456d60(); i++)
    {
        if (FUN_455b60(i))
        {
            int v = FUN_455b00(i);
            FUN_429530(0x2c00e1, 8.0f, (float)v * 24.0f + 93.0f, 5, v);
        }
    }
}
KEEP_FUNCTION(FUN_4bb7c0)

struct Panel_m3t_51c600
{
    void FUN_51c600();
    void FUN_51c440(int, int);
    void FUN_51e140(int, int, int, int, int, int, int, int, int, int, int, int);
    void FUN_51f280(unsigned char, unsigned char, int);
};
extern char g_6255d5[];
extern char g_7d68bc;
void FUN_48ee80(char *, const char *);

struct Menu_4d03a0
{
    char pad0[0x3dc];
    Panel_m3t_51c600 panel;
    char pad3dd[0x264f9 - 0x3dd];
    unsigned char page;
    char pad264fa[0x27280 - 0x264fa];
    int f27280;
    char b27284;
    char pad27285[3];
    char name[0x40];

    void FUN_4cfc40(int);
    void FUN_4cf980(int, int);
    char FUN_4cfb90();
    void FUN_4d03a0(int);
};

void Menu_4d03a0::FUN_4d03a0(int keep)
{
    int i;
    b27284 = 0;
    FUN_48ee80(name, g_6255d5);
    f27280 = 0;
    panel.FUN_51c600();
    panel.FUN_51c440(1, 0);
    page = 0;
    if (!keep)
        FUN_4cfc40(0);
    if (g_7d68bc)
        FUN_4cf980(0, 5);
    else
    {
        int r = FUN_4cfb90();
        for (i = 0; i < 10; i++)
            panel.FUN_51e140(6, i, 0, 0, 0, 0, 0, r, i, 0, 0, -1);
        panel.FUN_51f280(page, (unsigned char)f27280, 0);
    }
    if (!keep)
        FUN_4cfc40(0);
}
KEEP_METHOD(void, Menu_4d03a0, FUN_4d03a0, (int))

struct Name_m3t_468750
{
    void FUN_468d70(int);
    void FUN_468750(char *, int);
};

struct List_m3t_4eddb0
{
    int FUN_4eddb0(char *);
    void FUN_4edcf0(char *);
};

struct Login_4e00a0
{
    char pad0[0x74];
    Name_m3t_468750 name;
    char pad75[0x1a30 - 0x75];
    List_m3t_4eddb0 list;
    char pad1a31[0x1b48 - 0x1a31];
    char user[0x10];
    char pass[9];
    char b1b61;
    char b1b62;

    void FUN_4dfde0();
    void FUN_4dfe10();
    void FUN_4e00a0(int);
};

void Login_4e00a0::FUN_4e00a0(int k)
{
    switch (k)
    {
    case 2:
        if (b1b61)
            FUN_4dfde0();
        else if (b1b62)
            FUN_4dfe10();
    case 1:
        b1b61 = 0;
        b1b62 = 0;
        name.FUN_468d70(0);
        return;
    case 0:
    case 3:
    case 4:
    case 5:
        if (b1b61)
        {
            name.FUN_468750(user, 0x10);
            if (list.FUN_4eddb0(user))
                list.FUN_4edcf0(user);
            return;
        }
        if (b1b62)
            name.FUN_468750(pass, 8);
        return;
    }
}
KEEP_METHOD(void, Login_4e00a0, FUN_4e00a0, (int))

struct Iface_m3t_4c6540
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
};

struct List_m3t_4ed250
{
    int current;

    void FUN_4ed250();
    void FUN_4ed2a0();
};

struct Game_m3t_4035f0
{
    int FUN_442ec0();
};
Game_m3t_4035f0 *FUN_4035f0();
extern int g_7d68d8;
void FUN_454220(int);
void FUN_454100(int);

struct Screen_4c6540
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
    char pad4[0xa90 - 4];
    int fa90;
    Iface_m3t_4c6540 iface;
    char pada98[0x1d44 - 0xa98];
    List_m3t_4ed250 list;
    char pad1d48[0x21f8 - 0x1d48];
    int f21f8;

    int FUN_4c6540(int);
};

int Screen_4c6540::FUN_4c6540(int k)
{
    iface.v2();
    switch (k)
    {
    case 0:
        switch (list.current)
        {
        case 0:
        {
            int mode = FUN_4035f0()->FUN_442ec0();
            if (mode == 8)
            {
                g_7d68d8 = 0x16;
                FUN_454220(1);
                FUN_454100(0);
            }
            else
            {
                g_7d68d8 = 0x16;
                FUN_454100(1);
            }
            fa90 = 2;
            v10();
            return 0;
        }
        case 1:
            f21f8 = 4;
            return 0;
        }
        return 0;
    case 1:
        f21f8 = 4;
        return 0;
    case 2:
        list.FUN_4ed250();
        return 0;
    case 4:
        list.FUN_4ed2a0();
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Screen_4c6540, FUN_4c6540, (int))

struct Wheel_m3t_48dda0
{
    int value;

    void FUN_48dda0();
    void FUN_48dc10(int);
    void FUN_48dc60(int);
};

struct Bar_m3t_4467a0
{
    void FUN_4467a0();
    void FUN_446930();
    void FUN_4468a0();
};

struct Sprite_m3t_4652e0
{
    int FUN_4652e0();
    char data[0xa0];
};

struct Screen_4d5060
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);
    char pad4[0x37c - 4];
    int count;
    Wheel_m3t_48dda0 wheel;
    char pad384[0x938 - 0x384];
    Sprite_m3t_4652e0 sprite;
    Bar_m3t_4467a0 bar;
    char pad9d9[0xbdc - 0x9d9];
    char bbdc;
    char padbdd[3];
    int offset;

    void FUN_4d3e80(int);
    void FUN_4d46e0(int, int);
    int FUN_4d5060();
};

int Screen_4d5060::FUN_4d5060()
{
    wheel.FUN_48dda0();
    bar.FUN_4467a0();
    if (sprite.FUN_4652e0())
        FUN_4d3e80(0x17);
    switch (v5(0))
    {
    case 0:
        FUN_4d46e0(offset + wheel.value, 7);
        return 0;
    case 1:
        count++;
        return 0;
    case 2:
        wheel.FUN_48dc10(0);
        bar.FUN_446930();
        bbdc = 1;
        return 0;
    case 4:
        wheel.FUN_48dc60(0);
        bar.FUN_4468a0();
        bbdc = 1;
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Screen_4d5060, FUN_4d5060, ())

extern int g_8449e0;
extern int g_844944;
extern int g_689e60[4];
extern int g_84a24c;
extern int g_84a250;
extern int g_84a254;
extern int g_84a258;
extern int g_84a23c;
extern int g_8449cc;
extern int g_8449d8;
extern int g_8449c4;
extern int g_8449bc;
extern int g_8449c0;
extern int g_844958;
extern int g_689e50[];
int FUN_453320();
int FUN_428460(int, int, int, int, int);

void FUN_4c0110()
{
    int r = FUN_453320();
    g_8449e0 = r;
    if (r)
    {
        if (r > 0 && r <= 2)
            g_844944 = 1;
    }
    else
        g_844944 = 0;
    g_84a24c = g_689e60[0];
    g_84a23c = 0x2e0022;
    g_84a250 = g_689e60[1];
    g_84a254 = g_689e60[2];
    g_84a258 = g_689e60[3];
    g_8449cc = FUN_428460(g_84a23c, 4, 1, 0, 0x3b);
    g_8449d8 = FUN_428460(0x2e0024, 9, 1, 0, 0x3b);
    g_8449c4 = FUN_428460(g_689e50[g_844944], 7, 1, 0, 0x3b);
    g_8449bc = -1;
    g_8449c0 = -1;
    g_844958 = 1;
}
KEEP_FUNCTION(FUN_4c0110)

struct Pos_m3t_5cdd44
{
    float x;
    float y;
};
extern Pos_m3t_5cdd44 g_5cdd44[];

struct Mover_m3t_51bf50
{
    void FUN_51bf50(int, int, int, float, float, int);
    void FUN_51bfd0();
    char data[0x3c];
};

struct Card_m3t_4e48a0
{
    char pad[0x91d];
    char b91d;
    char b91e;
    char pad91f[2];
    char b921;
    char b922;
    char pad923[0x9e4 - 0x923];
};

struct Page_4e48a0
{
    char pad0[0x34];
    int selected;
    int count;
    int first;
    Mover_m3t_51bf50 movers[3];
    char padf4[0x13e0 - 0xf4];
    Card_m3t_4e48a0 cards[3];

    void FUN_4e48a0();
};

void Page_4e48a0::FUN_4e48a0()
{
    int i;
    for (i = 0; i < count; i++)
    {
        if (i >= 3)
            break;
        if (i == selected - first)
            movers[i].FUN_51bf50(0x2c01bc, 9, 0, g_5cdd44[i].x, g_5cdd44[i].y, -1);
        else if (!cards[i].b921 && !cards[i].b922 && !cards[i].b91d && !cards[i].b91e)
            movers[i].FUN_51bf50(0x2c01bd, 9, 0, g_5cdd44[i].x, g_5cdd44[i].y, -1);
        else
            movers[i].FUN_51bf50(0x2c0209, 9, 0, g_5cdd44[i].x, g_5cdd44[i].y, -1);
        movers[i].FUN_51bfd0();
    }
}
KEEP_METHOD(void, Page_4e48a0, FUN_4e48a0, ())
