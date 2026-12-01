// Game functions of the m3 share (hundred-and-fourteenth batch).
#include "matching.h"

struct Text_m3dj
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();

    float FUN_48cae0();
};

struct List_4ec220
{
    void FUN_4ec220(int, int, int, int, int);
    char pad[0x78];
    int count;
};

struct Cursor_m3dj
{
    int FUN_446080();
    void FUN_446090(int, int, int);
    char pad[0x18];
};

struct Menu_m3dj
{
    void FUN_4ed3e0();
};

struct Row_m3dj
{
    void FUN_4edb90();
    void FUN_4f1ce0(int);
    char pad[0x8c];
};

extern int g_6a1e7c;
extern float g_6a1e94;

struct Page_4ec650
{
    char pad0[0x34];
    List_4ec220 list0;
    List_4ec220 list1;
    List_4ec220 list2;
    Menu_m3dj menu;
    char pad1a9[0x1e4 - 0x1a9];
    Text_m3dj text;
    char pad1e8[0x1494 - 0x1e8];
    Row_m3dj rows[4];
    char pad16c4[0x16ec - 0x16c4];
    Cursor_m3dj curs[4];

    void FUN_4ec650();
};

// NONMATCHING: the EXE merges the row counter n into the switch index (stores ebp into n after each increment) without folding (float)n per case; ours keeps n as its own memory counter
void Page_4ec650::FUN_4ec650()
{
    int a;
    int b;
    int c;
    int i;
    menu.FUN_4ed3e0();
    text.v3();
    a = curs[0].FUN_446080();
    b = curs[2].FUN_446080();
    c = curs[3].FUN_446080();
    if (a < 0 || a >= list0.count)
        a = 0;
    int n = 0;
    int sel = 0;
    for (i = 4; i > 0; i--)
    {
        switch (sel)
        {
        case 0:
            list0.FUN_4ec220(a, (int)g_6a1e94, (int)(text.FUN_48cae0() + (float)n * 17.0f + 5.0f), g_6a1e7c, 0x40e00000);
            break;
        case 1:
            list1.FUN_4ec220(b, (int)g_6a1e94, (int)(text.FUN_48cae0() + (float)n * 17.0f + 5.0f), g_6a1e7c, 0x40e00000);
            break;
        case 2:
            list2.FUN_4ec220(c, (int)g_6a1e94, (int)(text.FUN_48cae0() + (float)n * 17.0f + 5.0f), g_6a1e7c, 0x40e00000);
            break;
        case 3:
            curs[n].FUN_446090((int)g_6a1e94, (int)(text.FUN_48cae0() + (float)n * 17.0f + 5.0f), g_6a1e7c);
            break;
        }
        n++;
        sel++;
    }
    for (i = 0; i < 4; i++)
    {
        rows[i].FUN_4f1ce0(7);
        rows[i].FUN_4edb90();
    }
}
KEEP_METHOD(void, Page_4ec650, FUN_4ec650, ())
