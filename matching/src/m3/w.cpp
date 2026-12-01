// Game functions from 0x4b99e0 upwards (twenty-third batch).
#include "matching.h"
#include <stdlib.h>
#include <stdio.h>

struct Ent_m3w_44c910
{
    int id;
    int f4;
    int kind;
};

struct Rule_7c274e
{
    unsigned char type;
    unsigned char pad;
};
extern Rule_7c274e g_7c274e[];
int FUN_44c930();
Ent_m3w_44c910 *FUN_44c910(int);

struct Race_500150
{
    char pad0[0x68];
    int mode;
    char pad6c[0x158 - 0x6c];
    int ready;
    int target;

    void FUN_500150();
};

// NONMATCHING: the EXE widens the rule byte to int before masking and merges the two pick tails.
void Race_500150::FUN_500150()
{
    int special[5];
    int normal[15];
    int ns;
    int nn;
    int n;
    int i;
    if (mode == 1)
    {
        target = -1;
        ready = 1;
        return;
    }
    nn = 0;
    ns = 0;
    n = FUN_44c930();
    for (i = 0; i < n; i++)
    {
        Ent_m3w_44c910 *e = FUN_44c910(i);
        if (e && (g_7c274e[e->id].type & 0xf) == 7)
        {
            if (e->kind == 4)
                special[ns++] = e->id;
            else
                normal[nn++] = e->id;
        }
    }
    if (ns > 0)
        target = special[rand() % ns];
    else if (nn > 0)
        target = normal[rand() % nn];
    else
        target = -1;
    ready = 1;
}
KEEP_METHOD(void, Race_500150, FUN_500150, ())

struct Panel_m3w_51c310
{
    int f0;
    int visible;
    int f8;
    float x;
    float y;
    float fz;
    float x2;
    float y2;
    float f20;
    float f24;
    float f28;
    float f2c;
    int f30;
    char pad34[0x144c - 0x34];

    void FUN_51c310();
};

struct Board_51ca90
{
    int count;
    char pad4[0x130a4 - 4];
    Panel_m3w_51c310 panels[10];
    char pad[0x2666c - 0x130a4 - 10 * 0x144c];
    char wide;

    void FUN_51ca90(int, int);
};

void Board_51ca90::FUN_51ca90(int first, int scroll)
{
    int shown = (wide != 0) + 5;
    int i;
    float dy;
    Panel_m3w_51c310 *p;
    for (i = 0; i < count; i++)
    {
        p = &panels[i];
        dy = (float)scroll * 36.0f;
        p->x = 99.0f;
        p->y = dy + p->y;
        p->fz = 0.0f;
        p->x2 = 99.0f;
        p->y2 = p->y;
        p->f20 = 0.0f;
        p->f24 = 0.0f;
        p->f28 = 0.0f;
        p->f2c = 0.0f;
        p->f30 = 1;
        if (i >= first && i < shown + first)
            p->visible = 1;
        else
        {
            p->visible = 0;
            p->FUN_51c310();
        }
    }
}
KEEP_METHOD(void, Board_51ca90, FUN_51ca90, (int, int))

struct Text_m3w_51b7b0
{
    void FUN_51b7b0(const char *, int, int);
    void FUN_51bdb0(int);
};

struct Cfg_m3w_535ef0
{
    char pad[0x208];
    union
    {
        struct
        {
            unsigned int laps : 2;
            unsigned int course : 3;
            unsigned int mode : 3;
        };
        unsigned int flags;
    };
};

struct Part_m3w_447000
{
    void FUN_447000(int, int);
};

struct Game_m3w_4035f0
{
    char pad[0x51c];
    Part_m3w_447000 part;

    Part_m3w_447000 *getPart()
    {
        return &part;
    }
    Cfg_m3w_535ef0 *FUN_535ef0();
    void FUN_442f20(int, int);
    void FUN_440ea0(int, int, int, int, int, int, int, int);
    void FUN_440e00(int);
};
Game_m3w_4035f0 *FUN_4035f0();
extern char g_5c9530[];

struct Screen_4c5450
{
    char pad0[0x34];
    Text_m3w_51b7b0 text;
    char pad35[0x14c - 0x35];
    char b14c;
    char pad14d[3];
    int f150;

    bool FUN_4c5450();
};

bool Screen_4c5450::FUN_4c5450()
{
    unsigned int *flags;
    b14c = 0;
    f150 = 0;
    flags = &FUN_4035f0()->FUN_535ef0()->flags;
    *flags &= ~0xe0;
    text.FUN_51b7b0(g_5c9530, 0, 10);
    if (FUN_4035f0()->FUN_535ef0()->course < 5)
        text.FUN_51bdb0(FUN_4035f0()->FUN_535ef0()->course);
    FUN_4035f0()->FUN_442f20(1, 1);
    FUN_4035f0()->getPart()->FUN_447000(1, 0);
    FUN_4035f0()->FUN_440ea0(4, 0x295, 0x8000, 0x297, 0x4000, 0x29a, 8, 0x296);
    return true;
}
KEEP_METHOD(bool, Screen_4c5450, FUN_4c5450, ())

struct Text_m3w_48d0c0
{
    virtual void v0();
    virtual void v1();
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
    void FUN_48cbc0(const char *);
    void FUN_48cef0(int, int);
};

struct Obj_m3w_659930
{
    int FUN_56ee70();
};
extern Obj_m3w_659930 g_659930;
const char *FUN_465eb0(int);
extern char g_626468[];
extern char g_5cec74[];
extern float g_69fcb4;
extern float g_69fcb8;
extern float g_69fcbc;
extern float g_69fcc0;
void FUN_440930();

struct Screen_4eb310
{
    char pad0[0x960];
    Text_m3w_48d0c0 text;
    char pad964[0x1c05 - 0x964];
    char b1c05;
    char pad1c06[0x1c10 - 0x1c06];
    char b1c10;

    void FUN_48d6d0();
    bool FUN_4eb310();
};

bool Screen_4eb310::FUN_4eb310()
{
    char buf[0x100];
    b1c10 = 0;
    FUN_48d6d0();
    sprintf(buf, g_626468, FUN_465eb0(0x276));
    sprintf(buf, buf, g_5cec74);
    text.v1();
    b1c05 = 1;
    text.FUN_48d0c0(FUN_465eb0(0x26a), buf, 1, g_69fcb4, g_69fcb8, g_69fcbc, g_69fcc0, 0x11, 0);
    text.FUN_48cbc0(FUN_465eb0(0x210));
    text.FUN_48cef0(1, 0);
    if (g_659930.FUN_56ee70() == 1)
        FUN_440930();
    return true;
}
KEEP_METHOD(bool, Screen_4eb310, FUN_4eb310, ())

struct Frame_m3w
{
    int a;
    int b;
    int c;
};

struct Sprite_m3w_465860
{
    void FUN_4659f0();
    int FUN_4652e0();
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    int f0;
    int f4;
    int handle;
    char pad[0xa0 - 0xc];
};
float FUN_4af500();

struct Anim_51be30
{
    Frame_m3w *frames;
    Sprite_m3w_465860 sprite;
    char pada4[0xb4 - 0xa4];
    int current;
    int f8;
    float fbc;
    float fc0;
    char padc4[0xe0 - 0xc4];
    float fe0;
    float fe4;
    char pade8[0x104 - 0xe8];
    int moving;
    int fading;
    float last;
    float now;
    float delta;

    void FUN_51b9f0();
    void FUN_51b8d0();
    void FUN_51be30();
};

void Anim_51be30::FUN_51be30()
{
    sprite.FUN_4659f0();
    if (sprite.FUN_4652e0() || sprite.handle == -1)
    {
        int k = current * 2 + 1;
        sprite.FUN_465250();
        sprite.FUN_465860(frames[k].a, frames[k].b, frames[k].c, f8, 0, fbc, fc0, fe0, fe4, 1.0f, 0);
        sprite.FUN_465970();
    }
    last = now;
    now = FUN_4af500();
    delta = now - last;
    if (moving || fading)
    {
        if (moving)
            FUN_51b9f0();
        if (fading)
            FUN_51b8d0();
    }
}
KEEP_METHOD(void, Anim_51be30, FUN_51be30, ())

struct Anim_m3w_51bba0
{
    void FUN_51be30();
    void FUN_51bba0();
    void FUN_51bb10();
};

struct Pick_68c164
{
    int state;
    int f4;
};
extern Pick_68c164 g_68c164[];
extern char g_7d68bc;
extern int g_63aa6c;

struct Screen_4c5bf0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);
    int state;
    char pad8[0x2c];
    Anim_m3w_51bba0 anim;
    char pad35[0xe8 - 0x35];
    int choice;

    int FUN_4c5bf0();
};

// NONMATCHING: functions.csv gives 217 bytes: the last 9 belong to a separate thunk at 4c5cc0 (add ecx,0x34; jmp FUN_51bc30); the 208-byte body matches.
int Screen_4c5bf0::FUN_4c5bf0()
{
    anim.FUN_51be30();
    switch (v5(1))
    {
    case 0:
        state = g_68c164[choice].state;
        if (state == 8)
        {
            FUN_4035f0()->FUN_440e00(0);
            state = 8;
            return 1;
        }
        FUN_4035f0()->FUN_440e00(1);
        if (!g_7d68bc)
        {
            g_63aa6c = 1;
            state = 0x16;
            return 4;
        }
        state = 7;
        return 1;
    case 1:
        return 2;
    case 3:
        anim.FUN_51bba0();
        return 0;
    case 5:
        anim.FUN_51bb10();
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Screen_4c5bf0, FUN_4c5bf0, ())

struct Panel_m3w_51c600
{
    void FUN_51c600();
    void FUN_51c440(int, int);
    void FUN_51e140(int, int, int, int, int, int, int, short, int, int, int, int);
    void FUN_51f280(unsigned char, unsigned char, int);
};

struct Obj_m3w_65f0c0
{
    void FUN_493dd0();
};
extern Obj_m3w_65f0c0 g_65f0c0;
extern char g_6255d5[];
extern char g_672df8;
void FUN_48ee80(char *, const char *);

struct Menu_4d0470
{
    char pad0[0x34];
    char b34;
    char pad35[0x3dc - 0x35];
    Panel_m3w_51c600 panel;
    char pad3dd[0x264f9 - 0x3dd];
    unsigned char page;
    char pad264fa[0x27280 - 0x264fa];
    int f27280;
    char b27284;
    char pad27285[3];
    char name[0x40];

    void FUN_4cf980(int, int);
    char FUN_4cfb90();
    void FUN_4d0470();
};

void Menu_4d0470::FUN_4d0470()
{
    unsigned char p;
    int i;
    b27284 = 0;
    FUN_48ee80(name, g_6255d5);
    f27280 = 0;
    b34 = 0;
    panel.FUN_51c600();
    panel.FUN_51c440(1, 0);
    g_65f0c0.FUN_493dd0();
    p = page;
    if (p == 0 || p == 4 || p == 6 || p == 5)
    {
        if (p == 6)
            g_672df8 = 1;
        FUN_4cf980(0, 5);
        return;
    }
    if (p == 1 || p == 2 || p == 3)
    {
        short r = FUN_4cfb90();
        for (i = 0; i < 10; i++)
            panel.FUN_51e140(6, i, 0, 0, 0, 0, 0, r, i, 0, 0, -1);
        panel.FUN_51f280(page, (unsigned char)f27280, 0);
    }
}
KEEP_METHOD(void, Menu_4d0470, FUN_4d0470, ())
