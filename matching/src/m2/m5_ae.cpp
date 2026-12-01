// Game functions from 0x482f20 upwards (twenty-ninth batch).
#include "matching.h"

struct Snd_5c7170
{
    int id;
    int a;
    int b;
};
extern Snd_5c7170 g_5c7170[];
extern int g_689f58[];
extern int g_689f8c[];
extern int g_844968;
extern int g_844964;
extern int g_8449dc;
extern int g_84a214;
extern short g_84a2c0;
int FUN_428880(int);
void FUN_4285a0(int);
int FUN_428460(int, int, int, int, int);
unsigned char FUN_456d60();
void FUN_455b10();
void FUN_4b89e0();
int FUN_455c10();
void FUN_429530(int, int, int, int, int);

void FUN_4c2430()
{
    if (g_844968 >= 0 && FUN_428880(g_844968) == 3)
    {
        int k;
        if (g_8449dc == 0 || g_8449dc == 2 || g_8449dc == 4)
            k = 9;
        else if (g_8449dc == 1)
            k = 10;
        else
            k = (g_8449dc != 3) + 11;
        Snd_5c7170 *s = &g_5c7170[g_689f58[k]];
        FUN_4285a0(g_844964);
        FUN_4285a0(g_844968);
        g_844968 = -1;
        g_844964 = FUN_428460(s->id, 2, 0, s->a, s->b);
    }
    if (g_84a214)
    {
        Snd_5c7170 *s = &g_5c7170[g_689f58[g_84a214]];
        FUN_4285a0(g_844964);
        FUN_4285a0(g_844968);
        g_844964 = -1;
        g_844968 = FUN_428460(s->id, 2, 1, s->a, s->b);
    }
    if (!g_84a2c0)
    {
        int n = FUN_456d60();
        if (n < 0 || n > 1)
        {
            FUN_455b10();
            FUN_4b89e0();
            FUN_429530(0x2e0049, 0, 0, 3, g_689f8c[FUN_455c10()]);
        }
    }
}
KEEP_FUNCTION(FUN_4c2430)

int FUN_404020();
int FUN_465eb0(int);
extern int g_95aec4;
extern int g_692c98;
extern int g_692b28;
extern int g_692b2c;
extern int g_692c2c;
extern int g_692c30;
extern int g_692c3c;
extern int g_692c40;
extern int g_692c94;
extern int g_692c50[];
extern char g_6255d5[];

struct Win_4d7e00
{
    void FUN_48d0c0(const char *, int, char, float, float, float, float, int, int);
    void FUN_48cbc0(int);
    void FUN_48cbe0(int);
    int FUN_48ca90();
    float FUN_48cae0();
    float FUN_48cad0();
};

struct Text_4d7e00
{
    void FUN_4ecfb0(int, float, char, char, int);
    void FUN_4ed8a0(float, float);
    void FUN_4ed880(float);
    void FUN_4ed8c0(int);
    void FUN_4ed160(int, int);
};

struct Scr_4d7e00
{
    char pad0[0x9ac];
    int f9ac;
    char pad9b0[0x9bc - 0x9b0];
    Win_4d7e00 win;
    char pad9bd[0x1c6c - 0x9bd];
    Text_4d7e00 text;
    char pad1c6d[0x1d68 - 0x1c6d];
    int f1d68;
    int f1d6c;
    int f1d70;
    int f1d74;
    char pad1d78[4];
    int f1d7c;
    char pad1d80[8];
    int f1d88;
    int f1d8c;

    void FUN_4d7080();
    bool FUN_4d7e00();
};

bool Scr_4d7e00::FUN_4d7e00()
{
    f1d6c = FUN_404020();
    f1d70 = -1;
    f1d74 = FUN_404020();
    f1d7c = 7;
    f1d68 = 0;
    f1d88 = 0;
    f1d8c = 0;
    g_692c98 = 0;
    if (f1d6c < 0 && g_95aec4)
        f1d6c = g_95aec4 - 1;
    char lines = 2;
    if (f1d6c >= 0)
        lines = 3;
    win.FUN_48d0c0(g_6255d5, FUN_465eb0(0x4a1), lines, (float)g_692c40, (float)g_692c2c, (float)g_692c3c, (float)g_692c30, g_692b28, 0);
    win.FUN_48cbc0(FUN_465eb0(0x295));
    win.FUN_48cbe0(FUN_465eb0(0x296));
    text.FUN_4ecfb0(0, (float)win.FUN_48ca90(), 1, 0, 0);
    text.FUN_4ed8a0(win.FUN_48cad0(), win.FUN_48cae0() + 44.0f);
    text.FUN_4ed880(17.0f);
    text.FUN_4ed8c0(g_692b2c);
    int i;
    for (i = 0; i < g_692c94; i++)
        text.FUN_4ed160(FUN_465eb0(g_692c50[i]), 0);
    FUN_4d7080();
    f9ac++;
    return true;
}
KEEP_METHOD(bool, Scr_4d7e00, FUN_4d7e00, ())

int FUN_455c20();
void FUN_40ec60(int);
int FUN_49eed0();
int FUN_49eee0();
void FUN_43f940(int);
void FUN_43f950(int);
void FUN_44c0a0(unsigned char);
void FUN_44da00(int, int);
void FUN_49fa60();
void FUN_49a650();
void FUN_44c0d0();
void FUN_4efb50(int);
void FUN_49b2a0(int);
void FUN_401050();
int FUN_428320(int, int, int);
extern unsigned char g_842850;
extern unsigned char g_84286c;
extern unsigned char g_842874;
extern int g_842840;
extern int g_842860;
extern int g_842830;
extern int g_842820;
extern int g_842868;
extern int g_842864;
extern int g_687778;
extern signed char g_842884;
extern int g_84284c;
extern char g_842875;
extern int g_842878;
extern int g_84285c;
extern int g_84287c;
extern int g_84282c;
extern int g_842870;
extern float g_842838;
extern int g_842858;
extern int g_84283c;
extern float g_842848;

void FUN_4b7450()
{
    FUN_455c20();
    FUN_40ec60(-1);
    if (FUN_49eed0() == 4)
    {
        FUN_43f940(3);
        FUN_44c0a0(1);
    }
    else
    {
        if (g_842850 && g_84286c)
        {
            FUN_43f950(1);
            FUN_44da00(1, 0);
        }
        FUN_43f940(0);
        if (g_842850)
            FUN_44c0a0(g_842874);
        else
            FUN_44c0a0(FUN_49eee0());
    }
    FUN_49fa60();
    FUN_49a650();
    FUN_44c0d0();
    FUN_49a650();
    FUN_4efb50(0);
    FUN_49b2a0(0x3c);
    FUN_401050();
    g_842840 = 0;
    g_842860 = 0;
    g_842830 = 1;
    g_842820 = 0;
    switch (FUN_49eed0())
    {
    case 4:
        g_842868 = 0x320002;
        break;
    case 3:
        g_842868 = 0x320006;
        break;
    }
    g_842864 = FUN_428320(g_842868, 4, 1);
    if (FUN_49eed0() == 3)
    {
        FUN_4285a0(g_687778);
        g_687778 = -1;
    }
    signed char c = g_842884;
    g_842875 = 0;
    g_842878 = 0;
    g_84285c = 0;
    g_84287c = 0;
    if (c >= g_84284c || c < 0)
        g_842884 = 0;
    int r = FUN_49eed0();
    g_84282c = 0;
    if (r == 3)
        g_842870 = 1;
    else if (r == 4)
        g_842870 = FUN_455c20() != 1;
    g_842838 = 0.0f;
    g_842858 = 0;
    g_84283c = -1;
    g_842848 = 0.016666668f;
}
KEEP_FUNCTION(FUN_4b7450)

void FUN_4b7180();
int FUN_43f910();
void FUN_4b46f0();

void FUN_4b7600()
{
    int r = FUN_49eed0();
    if (g_842840 == 0x16)
    {
        if (r == 4)
        {
            FUN_4b7180();
            return;
        }
        FUN_4b7180();
        if (FUN_43f910() < 0x960)
            FUN_4b46f0();
    }
}
KEEP_FUNCTION(FUN_4b7600)
