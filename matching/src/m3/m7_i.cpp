// Game functions of the m7 share (ninth batch: menus).
#include "matching.h"

const char *FUN_465eb0(int);

// ---------------------------------------------------------------- 4ca400

struct Rules_4ca400
{
    char pad0[0x208];
    unsigned int b0 : 2;
    unsigned int b2 : 3;
    unsigned int mode : 3;
};

struct Game_4ca400
{
    Rules_4ca400 *FUN_535ef0();
};

Game_4ca400 *FUN_4035f0();

struct Pad_4ca400
{
    void FUN_4940d0();
    int FUN_493c10(int, int);
    void FUN_493de0(int, int, int, int);
    void FUN_493e50();
};

struct Names_4ca400
{
    int FUN_48f990(int, int, int, int, int, int);
};

struct List_4ca400
{
    void FUN_51c600();
    void FUN_51c440(int, char);
};

extern Pad_4ca400 g_65f0c0;
extern Names_4ca400 g_659930_names;
extern int g_68fa84;
extern int g_7d68d8;

struct Menu_4ca400
{
    char pad0[0xec];
    int players;
    char padf0[0x33c - 0xf0];
    List_4ca400 list;
    char pad33d[0x26459 - 0x33d];
    char state;
    char pad2645a[0x271e0 - 0x2645a];
    char f271e0;
    char pad271e1[0x27f90 - 0x271e1];
    int rows;
    int f27f94;
    int rows2;

    void FUN_4ca400(int a, int b, int c);
};

void Menu_4ca400::FUN_4ca400(int a, int b, int c)
{
    g_65f0c0.FUN_4940d0();
    list.FUN_51c600();
    int mode = FUN_4035f0()->FUN_535ef0()->mode;
    if (mode == 1 && players < 2 || mode == 4)
    {
        rows = 6;
        rows2 = 6;
    }
    else
    {
        rows = 5;
        rows2 = 5;
    }
    if (FUN_4035f0()->FUN_535ef0()->mode != 1)
    {
        if (rows2 == 5)
            list.FUN_51c440(5, 0);
        else
            list.FUN_51c440(6, 0);
    }
    else
    {
        if (players < 2)
        {
            rows = 6;
            rows2 = 6;
            g_68fa84 = 5;
            list.FUN_51c440(6, 0);
        }
        else
        {
            rows = 5;
            rows2 = 5;
            g_68fa84 = 4;
            list.FUN_51c440(1, 0);
        }
    }
    if (players < 2)
    {
        for (int i = 0; i < rows; i++)
        {
            int m = FUN_4035f0()->FUN_535ef0()->mode;
            int h = g_659930_names.FUN_48f990(m, 0, i, a, -1, 0);
            h = g_65f0c0.FUN_493c10(1, h);
            g_65f0c0.FUN_493de0(h, 0, -1, -1);
        }
    }
    else
    {
        int k = players == 2 ? 6 : 12;
        char s = state;
        if (s == 0)
            g_65f0c0.FUN_493de0(k, 1, b + 1, c);
        else if (s == 5)
            g_65f0c0.FUN_493de0(k, 4, b + 1, c);
        else if (s == 4)
            g_65f0c0.FUN_493de0(k, 2, b + 1, c);
        else if (s == 6)
            g_65f0c0.FUN_493de0(k, 3, b + 1, c);
    }
    f271e0 = 1;
    g_7d68d8 = 0x1c;
    g_65f0c0.FUN_493e50();
}
KEEP_METHOD(void, Menu_4ca400, FUN_4ca400, (int, int, int))

// ---------------------------------------------------------------- 4d78c0

struct Wheel_4d78c0
{
    char pad0[0x20];
    float h;

    void FUN_48d970(void *, int, int, int, int, int, int, int);
    void FUN_48e260(float, float);
    void FUN_48e2a0(int);
    void FUN_48e390(int);
    int FUN_48e200();
};

struct Range_4d78c0
{
    char pad[0xc0];

    void FUN_446340(void *, int, int, float, float, int);
    void FUN_446430(int);
};

struct Pick_4d78c0
{

    void FUN_445fe0(int, int, int, int);
    void FUN_446100(int);
};

struct Box_4d78c0
{
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
    void FUN_48cbe0(const char *);
    void FUN_48cac0(int);
};

extern char g_5cbf10[];
extern char g_5cc048[];
extern float g_692bd4;
extern float g_692bd8;
extern int g_692b2c;
extern float g_692bbc;
extern float g_692bc0;
extern int g_692b30;
extern int g_7c24b4;
extern int g_7c24b0;
extern char g_7c24cd;
extern int g_692b28;
extern int g_692c20;
extern int g_692c10;
extern int g_692c24;
extern int g_692c4c;
extern const char g_6255d5[];

struct Scr_4d78c0
{
    char pad0[0x34];
    Wheel_4d78c0 wheel;
    char pad58[0x7fc - 0x58];
    Range_4d78c0 r1;
    Range_4d78c0 r2;
    Pick_4d78c0 pick;
    char pad97d[0x9ac - 0x97d];
    int count;
    char pad9b0[0xc];
    Box_4d78c0 box;

    char FUN_4d78c0();
};

char Scr_4d78c0::FUN_4d78c0()
{
    wheel.FUN_48d970(g_5cbf10, 1, 2, 1, 0, 0x60, 0, 0);
    wheel.FUN_48e260(g_692bd4, g_692bd8);
    wheel.FUN_48e2a0(g_692b2c);
    for (int i = 0x15; i <= 0x16; i++)
        wheel.FUN_48e390(i);
    r1.FUN_446340(g_5cc048, 0, 10, g_692bbc, g_692bc0, g_692b30);
    if (g_7c24b4 > 10 || g_7c24b4 < 0)
        g_7c24b4 = 0;
    r1.FUN_446430(g_7c24b4);
    r2.FUN_446340(g_5cc048, 0, 10, g_692bbc, g_692bc0 + 16.0f, g_692b30);
    if (g_7c24b0 > 10 || g_7c24b0 < 0)
        g_7c24b0 = 0;
    r2.FUN_446430(g_7c24b0);
    pick.FUN_445fe0(0x23, 0x24, 0, g_692b30);
    pick.FUN_446100(g_7c24cd);
    float h = wheel.h;
    float y = (float)wheel.FUN_48e200() * h + 24.0f;
    box.FUN_48d0c0(g_6255d5, g_6255d5, 2, (float)g_692c20, (float)g_692c10, (float)g_692c24, (float)g_692c4c,
                   g_692b28, 0);
    box.FUN_48cbe0(FUN_465eb0(0x296));
    box.FUN_48cac0((int)y);
    count++;
    return 1;
}
KEEP_METHOD(char, Scr_4d78c0, FUN_4d78c0, ())

// ---------------------------------------------------------------- 4e3e70

struct Text_4e3e70
{
    virtual void v0();
    virtual void v1();
    virtual void v2();

    bool FUN_48cbb0();
    void FUN_48cac0(int);
};

struct Row_4e3e70
{
    char pad[8];
    int f8;
};

struct List_4e3e70
{
    int sel;

    Row_4e3e70 *FUN_4ed0d0(int);
    void FUN_4ed360(int);
    void FUN_4ed390(int);
    int FUN_4ed810();
    void FUN_4ed250();
    void FUN_4ed2a0();
};

struct Net_4e3e70
{
    int FUN_4920d0();
    void FUN_491fe0(int, int);
};

struct Game_4e3e70
{
    void FUN_4459f0(int);
};

Game_4e3e70 *FUN_4035f0_g();
void FUN_4e5b10(int);
void FUN_492690(int, const char *, int, int);

extern char g_830d76;
extern char g_830d7e;
extern Net_4e3e70 g_830d48;

struct Scr_4e3e70
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int poll(int);

    int next;
    char pad8[0x3194 - 8];
    Text_4e3e70 text;
    char pad3198[0x4444 - 0x3198];
    List_4e3e70 list;
    char pad4448[0x4480 - 0x4448];
    char f4480;
    char f4481;
    char f4482;
    char pad4483;
    int result;

    void FUN_4e3760();
    int FUN_4e3e70();
};

// NONMATCHING: 0.90: EXE pushes edi in the prologue; our build delays the push past the early returns of the f4480 path
int Scr_4e3e70::FUN_4e3e70()
{
    text.v2();
    if (!text.FUN_48cbb0())
        return 0;
    if (f4480)
    {
        f4482 = 0;
        if (f4481)
        {
            FUN_4e5b10(0x20);
            next = 0x2a;
            return 4;
        }
        return result;
    }
    if (!g_830d76)
    {
        if (list.FUN_4ed0d0(1)->f8)
            list.FUN_4ed360(1);
    }
    else
    {
        if (!list.FUN_4ed0d0(1)->f8)
            list.FUN_4ed390(1);
    }
    int v = (int)((float)list.FUN_4ed810() * 17.0f);
    text.FUN_48cac0((int)((float)v > 34.0f ? (float)v : 34.0f));
    switch (poll(1))
    {
    case 0:
        switch (list.sel)
        {
        case 0:
            if (g_830d7e)
                g_830d48.FUN_491fe0(4, 0);
            else if (g_830d48.FUN_4920d0() >= 100)
            {
                FUN_492690(0x1d, FUN_465eb0(0x464), -1, 10);
                FUN_4035f0_g()->FUN_4459f0(0);
                result = 0;
                return 0;
            }
            else
                g_830d48.FUN_491fe0(1, 0);
            result = 0;
            FUN_4e3760();
            return 0;
        case 1:
            result = 2;
            next = 0x53;
            FUN_4e3760();
            return 0;
        case 2:
            result = 2;
            next = 0x53;
            FUN_4e3760();
            return 0;
        default:
            result = 2;
            FUN_4e3760();
            return 0;
        }
    case 1:
        result = 2;
        FUN_4e3760();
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
KEEP_METHOD(int, Scr_4e3e70, FUN_4e3e70, ())
