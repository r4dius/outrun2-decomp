// Game functions from 0x4b99e0 upwards (eighteenth batch).
#include "matching.h"
#include <string.h>
#include <stdio.h>

struct Pick_m3r_4461c0
{
    int FUN_4461c0();
    void FUN_4461e0(int);
    char data[0x14];
};

struct Obj_m3r_659930
{
    void FUN_48f930();
};
extern Obj_m3r_659930 g_659930;
extern int g_84b370_values[12];
extern char g_84b3a0[];
extern int g_84b394;

struct Setup2_4e7130
{
    char pad0[0x59c];
    Pick_m3r_4461c0 picks[12];
    char pad68c[0x1fd0 - 0x68c];
    char name[0x12];
    char online;

    void FUN_4e6c80();
    void FUN_4e7130();
};

void Setup2_4e7130::FUN_4e7130()
{
    int i;
    size_t len;
    if (online)
    {
        for (i = 0; i < 12; i++)
            g_84b370_values[i] = picks[i].FUN_4461c0();
        return;
    }
    g_659930.FUN_48f930();
    for (i = 0; i < 12; i++)
        picks[i].FUN_4461e0(g_84b370_values[i]);
    len = strlen(g_84b3a0);
    if (len)
        strncpy(name, g_84b3a0, 0x10);
    else
        name[0] = 0;
    FUN_4e6c80();
    picks[9].FUN_4461e0(g_84b394);
}
KEEP_METHOD(void, Setup2_4e7130, FUN_4e7130, ())

struct Text_m3r_48d0c0
{
    virtual void v0();
    virtual void v1();
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
    void FUN_48cbc0(const char *);
};
const char *FUN_465eb0(int);
extern float g_68dc88;
extern float g_68dc8c;
extern float g_68dc90;
extern float g_68dc94;

struct Part_m3r_446fc0
{
    void FUN_446fc0();
};

struct Game_m3r_4035f0
{
    char pad[0x51c];
    Part_m3r_446fc0 part;

    Part_m3r_446fc0 *getPart()
    {
        return &part;
    }

    void FUN_440e10();
    void FUN_440ea0(int, int, int, int, int, int, int, int);
    void FUN_442f20(int, int);
};
Game_m3r_4035f0 *FUN_4035f0();

struct Screen_4c7570
{
    char pad0[0x1f14];
    Text_m3r_48d0c0 text;
    char pad1f18[0x31c4 - 0x1f18];
    char b31c4;

    void FUN_4c7570(int);
};

void Screen_4c7570::FUN_4c7570(int)
{
    b31c4 = 1;
    text.v1();
    text.FUN_48d0c0(FUN_465eb0(0x345), FUN_465eb0(0x346), 1, g_68dc88, g_68dc8c, g_68dc90, g_68dc94, 6, 0);
    text.FUN_48cbc0(FUN_465eb0(0x210));
    FUN_4035f0()->getPart()->FUN_446fc0();
    FUN_4035f0()->FUN_440e10();
    FUN_4035f0()->FUN_440ea0(-1, -1, -1, -1, -1, -1, -1, -1);
    FUN_4035f0()->FUN_442f20(0, 0);
}
KEEP_METHOD(void, Screen_4c7570, FUN_4c7570, (int))

struct Course_830e0c
{
    const char *name;
    char pad4[0x18];
    char b1c;
    char pad1d[3];
    char b20[11];
    char pad2b[0xb8 - 0x2b];
};
extern Course_830e0c g_830e0c[];
void FUN_48ee80(void *, const char *);

struct Card_4e3a00
{
    char pad0[0x918];
    char b[12];
    char pad924[0x9e0 - 0x924];
    char ready;

    bool FUN_4e3a00(int);
};

bool Card_4e3a00::FUN_4e3a00(int k)
{
    if (!ready)
        return false;
    b[0] = g_830e0c[k].b1c;
    b[1] = g_830e0c[k].b20[0];
    b[2] = g_830e0c[k].b20[1];
    b[3] = g_830e0c[k].b20[2];
    b[4] = g_830e0c[k].b20[3];
    b[5] = g_830e0c[k].b20[4];
    b[6] = g_830e0c[k].b20[5];
    b[7] = g_830e0c[k].b20[6];
    b[8] = g_830e0c[k].b20[7];
    b[9] = g_830e0c[k].b20[8];
    b[10] = g_830e0c[k].b20[9];
    b[11] = g_830e0c[k].b20[10];
    FUN_48ee80(this, g_830e0c[k].name);
    return true;
}
KEEP_METHOD(bool, Card_4e3a00, FUN_4e3a00, (int))

struct Desc_48d570
{
    Desc_48d570();
    char b0;
    char pad1[0x3ff];
    int f400;
    int f404;
    char pad408[0x14];
    char b41c;
    char pad41d[3];
    int color;
    char pad424[0x438 - 0x424];
};

struct Card_4e3870
{
    virtual void v0();
    virtual void v1();
    char pad4[0x918 - 4];
    char b[12];
    float f924;
    float f928;
    char pad92c[0x9e0 - 0x92c];
    char ready;

    void FUN_48f2d0(Desc_48d570 *);
    void FUN_4e3870();
};

void Card_4e3870::FUN_4e3870()
{
    Desc_48d570 d;
    d.b0 = 0;
    d.f400 = 9;
    d.f404 = 10;
    d.b41c = 0;
    d.color = 0xff3f474a;
    v1();
    FUN_48f2d0(&d);
    b[0] = 0;
    b[1] = 0;
    b[2] = 0;
    b[3] = 0;
    b[4] = 0;
    b[5] = 0;
    b[6] = 0;
    b[7] = 0;
    b[8] = 0;
    b[9] = 0;
    b[10] = 0;
    b[11] = 0;
    f924 = 0.0f;
    f928 = 0.0f;
    ready = 1;
}
KEEP_METHOD(void, Card_4e3870, FUN_4e3870, ())

struct Cfg_m3r_535ef0
{
    char pad[0x208];
    unsigned int low : 5;
    unsigned int mode : 3;
};

struct Game2_m3r_4035f0
{
    Cfg_m3r_535ef0 *FUN_535ef0();
};
Game2_m3r_4035f0 *FUN_4035f0_r();
extern char g_85b318;

struct Panel_m3r_51e140
{
    void FUN_51e140(int, int, int, int, int, int, int, int, int, int, int, int);
};

struct Menu_4ce480
{
    char pad0[0x298];
    Panel_m3r_51e140 panel;
    char pad299[0x27a64 - 0x299];
    char b27a64;
    char b27a65;

    void FUN_4ce480();
};

void Menu_4ce480::FUN_4ce480()
{
    int i;
    g_85b318 = 0;
    for (i = 0; i < 5; i++)
        panel.FUN_51e140(1, i, 0, 0, 0, i, 0, i, 0, 0, 0, -1);
    b27a65 = 5;
    if (FUN_4035f0_r()->FUN_535ef0()->mode != 1 && FUN_4035f0_r()->FUN_535ef0()->mode != 4)
    {
        g_85b318 = 0;
        b27a64 = 5;
        return;
    }
    g_85b318 = 1;
    b27a64 = 6;
    b27a65 = 6;
    panel.FUN_51e140(1, 5, 0, 0, 0, 0, 0, 5, 0, 0, 0, -1);
    g_85b318 = 0;
}
KEEP_METHOD(void, Menu_4ce480, FUN_4ce480, ())

struct Opt_48eec0
{
    int a;
    int b;
    int c;
    int d;
};

struct Text_m3r_48eec0
{
    Opt_48eec0 *FUN_48eec0();
};

struct Name_468770
{
    void FUN_468d70(int);
    const char *FUN_468770();
};
extern unsigned char g_7c27d4;
extern int g_7c23e0_words[4];

struct Entry_4ddb90
{
    char pad0[0x5ec];
    Text_m3r_48eec0 text;
    char pad5ed[0xa78 - 0x5ed];
    Name_468770 name;
    char pada79[0x1184 - 0xa79];
    char editing;

    void FUN_4ddb90(int);
};

void Entry_4ddb90::FUN_4ddb90(int k)
{
    Opt_48eec0 *o;
    switch (k)
    {
    case 2:
        editing = 0;
        name.FUN_468d70(0);
        return;
    case 1:
        editing = 0;
        name.FUN_468d70(0);
        o = text.FUN_48eec0();
        g_7c27d4 |= 2;
        g_7c23e0_words[0] = o->a;
        g_7c23e0_words[1] = o->b;
        g_7c23e0_words[2] = o->c;
        g_7c23e0_words[3] = o->d;
        return;
    case 0:
    case 3:
    case 4:
    case 5:
        if (editing)
            FUN_48ee80(&text, name.FUN_468770());
        return;
    }
}
KEEP_METHOD(void, Entry_4ddb90, FUN_4ddb90, (int))

struct Mat_m3r
{
    float m[16];
};
extern "C" Mat_m3r *__stdcall D3DXMatrixTranslation(Mat_m3r *, float, float, float);
void FUN_4287b0(int, Mat_m3r *);

struct Sprite_m3r
{
    int f0;
    int f4;
    int handle;
    char pad[0xa0 - 0xc];
};

struct Panel_51c160
{
    char pad0[0xc];
    float x;
    float y;
    float z;
    char pad18[0xe0c - 0x18];
    Sprite_m3r bar;
    char padeac[0xf4c - 0xeac];
    Sprite_m3r items[8];

    void FUN_51c160();
};

void Panel_51c160::FUN_51c160()
{
    Mat_m3r m;
    D3DXMatrixTranslation(&m, x, y, z);
    FUN_4287b0(bar.handle, &m);
    FUN_4287b0(items[0].handle, &m);
    FUN_4287b0(items[1].handle, &m);
    FUN_4287b0(items[2].handle, &m);
    FUN_4287b0(items[3].handle, &m);
    FUN_4287b0(items[4].handle, &m);
    FUN_4287b0(items[5].handle, &m);
    FUN_4287b0(items[6].handle, &m);
    FUN_4287b0(items[7].handle, &m);
}
KEEP_METHOD(void, Panel_51c160, FUN_51c160, ())

struct Label_m3r_4edcf0
{
    void FUN_4edcf0(const char *);
    char data[0x8c];
};

struct Net_m3r_7d68ac
{
    char pad[0x14];
    int count;
};
extern Net_m3r_7d68ac *g_7d68ac;
Net_m3r_7d68ac **g_7d68ac_addr_r = &g_7d68ac;
extern char g_5c9828[];
extern char g_5c2130[];

struct Menu_4edfc0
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
    char pad4[0x30];
    char dirty;
    char pad35[0xd8 - 0x35];
    Label_m3r_4edcf0 rows[5];
    Label_m3r_4edcf0 time;
    char pad420[0x4c0 - 0x420];
    int laps;

    int FUN_4ede20(char);
    void FUN_4edfc0();
};

// NONMATCHING: the EXE pushes the shared last sprintf argument before the branch.
void Menu_4edfc0::FUN_4edfc0()
{
    char buf[0x100];
    char i;
    v8();
    if (dirty)
    {
        for (i = 0; i < 7; i++)
        {
            if (i == 5)
            {
                if (g_7d68ac)
                {
                    sprintf(buf, g_5c9828, g_7d68ac->count, laps);
                    time.FUN_4edcf0(buf);
                }
                else
                {
                    sprintf(buf, g_5c2130, laps);
                    time.FUN_4edcf0(buf);
                }
            }
            else if (i != 6)
                rows[i].FUN_4edcf0(FUN_465eb0(FUN_4ede20(i)));
        }
    }
    dirty = 0;
}
KEEP_METHOD(void, Menu_4edfc0, FUN_4edfc0, ())
