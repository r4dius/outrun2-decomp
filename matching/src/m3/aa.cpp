// Game functions from 0x4b99e0 upwards (twenty-seventh batch).
#include "matching.h"

struct Rec_4fbfc0
{
    int f0;
    int f4;
    short w8;
    signed char ba;
    char padb[9];
};

struct Race_4fbfc0
{
    char pad0[0x7630];
    Rec_4fbfc0 *table;
    int f7634;
    int f7638;
    int f763c;
    int f7640;

    void FUN_4fbfc0(Rec_4fbfc0 *, int);
};

void Race_4fbfc0::FUN_4fbfc0(Rec_4fbfc0 *t, int b)
{
    int i;
    table = t;
    f7634 = b;
    f7638 = 0;
    f763c = 0;
    f7640 = 0;
    if (!t)
        return;
    for (i = 0; i < 100; i++)
    {
        Rec_4fbfc0 *r = &table[i];
        if (r->w8 < 0 || r->ba < 0)
            return;
        r->f0 = 0;
    }
}
KEEP_METHOD(void, Race_4fbfc0, FUN_4fbfc0, (Rec_4fbfc0 *, int))

struct Vec3_m3aa
{
    float x;
    float y;
    float z;
};
void FUN_40f050_aa(Vec3_m3aa *, Vec3_m3aa *, float);
void FUN_40ef10_aa(Vec3_m3aa *, Vec3_m3aa *);

struct Mover_51c220
{
    char pad0[8];
    float dt;
    Vec3_m3aa pos;
    Vec3_m3aa target;
    Vec3_m3aa vel;
    int active;

    void FUN_51c220();
};

// NONMATCHING: register allocation of the two done flags swapped (ebp/stack)
void Mover_51c220::FUN_51c220()
{
    Vec3_m3aa step;
    int doneX;
    int doneY = 0;
    if (active == doneY)
        return;
    doneX = 1;
    if (vel.x != 0.0f)
        doneX = doneY;
    if (vel.y == 0.0f)
        doneY = 1;
    FUN_40f050_aa(&step, &vel, dt);
    FUN_40ef10_aa(&pos, &step);
    if ((0.0f > vel.x && target.x >= pos.x) || (vel.x > 0.0f && pos.x >= target.x))
        doneX = 1;
    if ((0.0f > vel.y && target.y >= pos.y) || (vel.y > 0.0f && pos.y >= target.y))
        doneY = 1;
    if (doneX && doneY)
    {
        pos = target;
        active = 0;
    }
}
KEEP_METHOD(void, Mover_51c220, FUN_51c220, ())

struct Cfg_m3aa_535ef0
{
    char pad[0x208];
    unsigned int laps : 2;
    unsigned int course : 3;
    unsigned int mode : 3;
};

struct Game_m3aa_4035f0
{
    Cfg_m3aa_535ef0 *FUN_535ef0();
};
Game_m3aa_4035f0 *FUN_4035f0();

struct Panel_m3aa_51c600
{
    void FUN_51c600();
    void FUN_51c440(int, int);
    void FUN_51f280(unsigned char, unsigned char, int);
};
extern char g_6255d5[];
extern char g_7d68bc;
extern int g_69012c;
void FUN_48ee80(char *, const char *);

struct Menu_4cc650
{
    char pad0[0x34];
    int f34;
    char pad38[0xec - 0x38];
    int fec;
    char padf0[0x33c - 0xf0];
    Panel_m3aa_51c600 panel;
    char pad33d[0x26459 - 0x33d];
    unsigned char page;
    char pad2645a[0x271e0 - 0x2645a];
    char b271e0;
    char pad271e1[3];
    char name[0x40];
    char pad27224[0x27f98 - 0x27224];
    int f27f98;

    void FUN_4cc170(int, int, int);
    void FUN_4cc410();
    void FUN_4cc650();
};

void Menu_4cc650::FUN_4cc650()
{
    unsigned char p;
    b271e0 = 0;
    FUN_48ee80(name, g_6255d5);
    f34 = 0;
    panel.FUN_51c600();
    if (FUN_4035f0()->FUN_535ef0()->mode != 1)
    {
        if (f27f98 == 5)
            panel.FUN_51c440(5, 0);
        else
            panel.FUN_51c440(6, 0);
    }
    else if (fec < 2)
    {
        f27f98 = 6;
        g_69012c = 5;
        panel.FUN_51c440(6, 0);
    }
    else
    {
        f27f98 = 5;
        g_69012c = 4;
        panel.FUN_51c440(1, 0);
    }
    if (g_7d68bc)
    {
        p = page;
        if (p == 0 || p == 4 || p == 6 || p == 5)
        {
            FUN_4cc170(fec, 0, 5);
            return;
        }
    }
    FUN_4cc410();
    panel.FUN_51f280(page, (unsigned char)f34, 0);
}
KEEP_METHOD(void, Menu_4cc650, FUN_4cc650, ())

extern char g_626468[];
void FUN_42ccb0(int);
void FUN_42ca60(int);
void FUN_42cca0(int);
void FUN_42c360(int);
void FUN_42cc00(int, int);
void FUN_42c820(int, int);
void FUN_42c840();
void FUN_42cdd0(const char *, ...);

struct Label_4edb90
{
    int font;
    int x;
    int y;
    int scroll;
    int width;
    int clip;
    char pad18[0xc];
    char text[0x64];
    int color;

    void FUN_4edb90();
};

void Label_4edb90::FUN_4edb90()
{
    int w;
    int px;
    FUN_42ccb0(font);
    FUN_42ca60(9);
    FUN_42cca0(color);
    FUN_42c360(0x100);
    if (width <= clip)
    {
        FUN_42c360(1);
        FUN_42cc00(x, y);
        FUN_42cdd0(g_626468, text);
        return;
    }
    FUN_42c360(0x100);
    w = 32;
    if (clip < w)
        w = clip;
    scroll--;
    if (scroll <= -width)
        scroll = scroll + width + w;
    FUN_42c360(1);
    FUN_42c820(x, x + clip);
    px = x + scroll;
    FUN_42cc00(px, y);
    FUN_42cdd0(g_626468, text);
    FUN_42cc00(px + width + w, y);
    FUN_42cdd0(g_626468, text);
    FUN_42c840();
}
KEEP_METHOD(void, Label_4edb90, FUN_4edb90, ())

struct Text_m3aa_48d0c0
{
    virtual void v0();
    virtual void v1();
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
    int FUN_48ca90();
    float FUN_48cae0();
    float FUN_48cad0(float);
};

struct List_m3aa_4ecfb0
{
    void FUN_4ecfb0(char *, float, int, int, int);
    void FUN_4ed8a0(float);
    void FUN_4ed880(float);
    void FUN_4ed8c0(int);
    void FUN_4ed160(const char *, int);
    char pad[0x13];
    char b13;
};
const char *FUN_465eb0(int);
extern float g_68d598;
extern float g_68d59c;
extern float g_68d5a0;
extern float g_68d5a4;
extern char g_68d56c[];

struct Screen_4c6440
{
    char pad0[0xa94];
    Text_m3aa_48d0c0 text;
    char pada98[0x1d44 - 0xa98];
    List_m3aa_4ecfb0 list;
    char pad1d58[0x21f8 - 0x1d58];
    int f21f8;

    void FUN_4c6440();
};

void Screen_4c6440::FUN_4c6440()
{
    int i;
    f21f8 = 3;
    text.v1();
    text.FUN_48d0c0(FUN_465eb0(0x1ef), FUN_465eb0(0x1f0), 0, g_68d598, g_68d59c, g_68d5a0, g_68d5a4, 4, 0);
    list.FUN_4ecfb0(g_68d56c, (float)text.FUN_48ca90(), 1, 0, 0);
    list.b13 = 0;
    list.FUN_4ed8a0(text.FUN_48cad0(text.FUN_48cae0() + 4e+01f));
    list.FUN_4ed880(17.0f);
    list.FUN_4ed8c0(6);
    for (i = 0; i < 2; i++)
        list.FUN_4ed160(FUN_465eb0(0x1f1 + i), 0);
}
KEEP_METHOD(void, Screen_4c6440, FUN_4c6440, ())
