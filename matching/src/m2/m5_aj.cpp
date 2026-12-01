// Game functions from 0x482f20 upwards (thirty-fourth batch).
#include "matching.h"

struct Style_4d01a0
{
    char pad0[0x400];
    int f400;
    int f404;
    char pad408[0x14];
    char f41c;
    char pad41d[3];
    unsigned int f420;
    char pad424[0x438 - 0x424];

    void FUN_48d570();
};

struct Txt_4d01a0
{
    virtual void v0();
    virtual void v1();

    void FUN_48f2d0(Style_4d01a0 *);
    void FUN_48e530(float, float);
};
void FUN_48ee80(Txt_4d01a0 *, const char *, ...);
extern char g_6255d5[];

struct List_4d01a0
{
    void FUN_51c440(int, int);
    void FUN_51e140(int, int, int, int, int, int, int, short, int, int, int, int);
    void FUN_51f280(int, int, int);
    void FUN_51ec80();
};

struct Tbl_659930
{
    int FUN_48fb40(int, char, char);
};
extern Tbl_659930 g_659930;

struct Game_m5g
{
    void FUN_440f70(int, int, int);
    void FUN_442f20(int, int);
    void FUN_440ea0(int, int, int, int, int, int, int, int);
};
Game_m5g *FUN_4035f0_m5g();
float FUN_4af500();
extern char g_85b317;
void *keep_m5_g_85b317 = &g_85b317;
extern int g_691534;
extern char g_7d68bc;
extern char g_7d68d2;

struct Mode_4d01a0
{
    char pad0[4];
    int f4;
    char pad8[0x34 - 8];
    char f34;
    char pad35[0x3d0 - 0x35];
    char f3d0;
    char pad3d1;
    char f3d2;
    char pad3d3;
    char f3d4;
    char pad3d5[0x3dc - 0x3d5];
    List_4d01a0 list;
    char pad3dd[0x264f9 - 0x3dd];
    signed char f264f9;
    char pad264fa[0x27280 - 0x264fa];
    int f27280;
    char f27284;
    char pad27285[3];
    Txt_4d01a0 t27288;
    char pad2728c[0x27714 - 0x2728c];
    Txt_4d01a0 t27714;
    char pad27718[0x27ba0 - 0x27718];
    float f27ba0;
    int f27ba4;

    void FUN_4cfc40(int);
    void FUN_4cf980(int, int);
    char FUN_4cfb90();
    bool FUN_4d01a0();
};

// NONMATCHING: the EXE stores g_85b317 before pushing edi
bool Mode_4d01a0::FUN_4d01a0()
{
    Style_4d01a0 st;
    f34 = 0;
    f3d0 = 0;
    f3d2 = 0;
    f4 = 0x53;
    f3d4 = 0;
    f27284 = 0;
    g_85b317 = 0;
    g_691534 = 5;
    f27ba4 = 0;
    f27ba0 = FUN_4af500();
    st.FUN_48d570();
    st.f400 = 9;
    st.f404 = 0xd;
    st.f41c = 0;
    st.f420 = 0xff3f474a;
    t27288.v1();
    t27288.FUN_48f2d0(&st);
    FUN_48ee80(&t27288, g_6255d5);
    t27288.FUN_48e530(60.0f, 342.0f);
    t27714.v1();
    t27714.FUN_48f2d0(&st);
    FUN_48ee80(&t27714, g_6255d5);
    t27714.FUN_48e530(60.0f, 82.0f);
    FUN_4cfc40(0);
    f27280 = 0;
    list.FUN_51c440(1, 0);
    f264f9 = 0;
    if (g_7d68bc && !g_7d68d2)
        FUN_4cf980(0, 5);
    else
    {
        short v = FUN_4cfb90();
        int i;
        for (i = 0; i < 10; i++)
            list.FUN_51e140(6, i, 0, 0, 0, 0, 0, v, i, 0, 0, -1);
        list.FUN_51f280(0, 0, 0);
    }
    if (g_7d68bc && !g_7d68d2)
    {
        Game_m5g *g = FUN_4035f0_m5g();
        g->FUN_440ea0(4, 0x295, 0x10, g_659930.FUN_48fb40(f264f9, 1, 0), -1, -1, 8, 0x296);
    }
    else
        FUN_4035f0_m5g()->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
    list.FUN_51ec80();
    return true;
}
KEEP_METHOD(bool, Mode_4d01a0, FUN_4d01a0, ())

struct Win_4e44f0
{
    virtual void v0();
    virtual void v1();

    void FUN_48d0c0(int, const char *, int, float, float, float, float, int, int);
    int FUN_48ca90();
    float FUN_48cae0();
    float FUN_48cad0();
    void FUN_48cac0(int);
};

struct List_4e44f0
{
    int f0;

    void FUN_4ecfb0(const char *, float, char, char, int);
    int FUN_4ed9b0(int, int);
    void FUN_4ed8c0(int);
    void FUN_4ed880(float);
    void FUN_4ed8a0(float, float);
    void FUN_4ed360(int);
    void FUN_4f1ce0(int);
    int FUN_4ed810();
    void FUN_4ed8d0();
};

struct Ent_4e44f0
{
    char pad0[0x38];
    int f38;
    int f3c;
};

struct Hdr_4e44f0
{
    char pad0[5];
    char f5;
    char pad6;
    char f7;
    char pad8[0xc];
    int f14;
    Ent_4e44f0 *ents[1];
};
extern Hdr_4e44f0 *g_7d68ac_hdr;
extern Hdr_4e44f0 g_98a650_hdr;
extern int g_830d58;
extern int g_830d5c;
extern int g_95ad7c;
extern char g_6999d8[];
extern float g_699ad0;
extern float g_699ad4;
extern float g_699ad8;
extern float g_699adc;
int FUN_465eb0(int);

struct Scr_4e44f0
{
    char pad0[0x3194];
    Win_4e44f0 win;
    char pad3198[0x4444 - 0x3198];
    char f4444;
    char pad4445[7];
    char f444c;
    char pad444d[3];
    int f4450;
    List_4e44f0 list;

    void FUN_4e44f0();
};

// NONMATCHING: the EXE loads ecx before pushing the FUN_4ed360 argument at the shared label
void Scr_4e44f0::FUN_4e44f0()
{
    f444c = 1;
    f4444 = 0;
    f4450 = 0;
    win.v1();
    win.FUN_48d0c0(FUN_465eb0(0x3a0), g_6255d5, 0, g_699ad0, g_699ad4, g_699ad8, g_699adc, 0xb, 0);
    list.FUN_4ecfb0(g_6999d8, (float)win.FUN_48ca90(), 1, 0, 0);
    list.FUN_4ed9b0(8, 0);
    list.FUN_4ed9b0(9, 0);
    list.FUN_4ed9b0(0x10, 0);
    list.FUN_4ed9b0(0xa, 0);
    list.FUN_4ed9b0(0xb, 0);
    list.FUN_4ed9b0(0xe, 0);
    list.FUN_4ed9b0(0xf, 0);
    list.FUN_4ed8c0(0xc);
    list.FUN_4ed880(17.0f);
    list.FUN_4ed8a0(win.FUN_48cad0(), win.FUN_48cae0() + 6.0f);
    list.FUN_4ed360(0);
    list.FUN_4ed360(1);
    list.FUN_4ed360(2);
    list.FUN_4ed360(3);
    list.FUN_4ed360(5);
    Hdr_4e44f0 *h = g_7d68ac_hdr;
    if (h && h->f5 && h == &g_98a650_hdr && h->f7)
    {
        int n = h->f14;
        int i;
        for (i = 0; i < n; i++)
        {
            if (g_830d58 == h->ents[i]->f38 && g_830d5c == h->ents[i]->f3c)
                goto other;
        }
        if (g_95ad7c)
        {
            f4450 = 4;
            list.FUN_4f1ce0(4);
            goto done;
        }
    }
other:
    list.FUN_4ed360(4);
    f4450 = 6;
    list.FUN_4f1ce0(6);
done:
    float w = (int)(list.FUN_4ed810() * 17.0f);
    if (!(w > 34.0f))
        w = 34.0f;
    win.FUN_48cac0((int)w);
    list.FUN_4ed8d0();
    f4450 = list.f0;
}
KEEP_METHOD(void, Scr_4e44f0, FUN_4e44f0, ())
