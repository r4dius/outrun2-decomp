// Game functions of the m3 share (hundred-and-thirty-fifth batch).
#include "matching.h"

struct Desc_m3ee_48d570
{
    Desc_m3ee_48d570();
    char b0;
    char pad1[0x3ff];
    int f400;
    int f404;
    char pad408[0x18];
    int color;
    char pad424[8];
    float dx;
    float dy;
    int f434;
};

struct Text_m3ee
{
    virtual void v0();
    virtual void v1();
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
    int FUN_48ca90();
    float FUN_48cae0();
    float FUN_48cad0(float);
    void FUN_48f2d0(Desc_m3ee_48d570 *);
    void FUN_48e530(float, float);
    char pad4[0x48c - 4];
};

struct List_m3ee
{
    void FUN_4ecfb0(char *, float, int, int, int);
    void FUN_4ed8a0(float);
    void FUN_4ed880(float);
    void FUN_4ed8c0(int);
    void FUN_4ed160(const char *, int);
    char pad0[0x13];
    char b13;
};

struct Cursor_m3ee
{
    void FUN_445fe0(int, int, int, int);
    void FUN_446100(int);
};

struct Table_m3ee
{
    int v[10];
};

struct Game_m3ee
{
    void FUN_440f70(int, int, int);
};
Game_m3ee *FUN_4035f0();
const char *FUN_465eb0(int);
char FUN_48b160();
char FUN_48b180();
void FUN_4c50e0(int);
extern char g_6255d5[];
extern char g_6a1e4c[];
extern float g_6a1e84;
extern float g_6a1e88;
extern float g_6a1e8c;
extern float g_6a1e90;
extern float g_6a1e94;
extern Table_m3ee g_65a7a4;

struct Page_4ecd30
{
    char pad0[0x1a8];
    List_m3ee list;
    char pad1bc[0x1e4 - 0x1bc];
    Text_m3ee text;
    char pad670[0x16c4 - 0x670];
    Table_m3ee table;
    char pad16ec[0x1704 - 0x16ec];
    Cursor_m3ee cur;
    char pad1705[0x174c - 0x1705];
    Text_m3ee rows[4];
    char b297c;

    void FUN_4ecb90();
    void FUN_4ec5b0();
    void FUN_4ec2d0(int);
    void FUN_4ecd30();
};

// NONMATCHING: scheduling: the EXE does the table copy in the middle of the argument pushes of text.FUN_48d0c0
void Page_4ecd30::FUN_4ecd30()
{
    table = g_65a7a4;
    text.FUN_48d0c0(FUN_465eb0(0x2c), g_6255d5, 0, g_6a1e84, g_6a1e88, g_6a1e8c, g_6a1e90, 5, 0);
    Desc_m3ee_48d570 d;
    d.dx = -122.0f;
    d.b0 = 0;
    d.f400 = 9;
    d.f404 = 7;
    d.color = 0xff3f474a;
    d.dy = -8.0f;
    d.f434 = 9;
    list.FUN_4ecfb0(g_6a1e4c, (float)text.FUN_48ca90(), 1, 0, 0);
    list.b13 = 0;
    list.FUN_4ed8a0(text.FUN_48cad0(text.FUN_48cae0() + 5.0f));
    list.FUN_4ed880(17.0f);
    list.FUN_4ed8c0(6);
    list.FUN_4ed160(FUN_465eb0(0x1a4), 0);
    list.FUN_4ed160(FUN_465eb0(0x1c3), 0);
    list.FUN_4ed160(FUN_465eb0(0x1c9), 0);
    list.FUN_4ed160(FUN_465eb0(0x1d2), 0);
    d.f434 = 9;
    int n = 0;
    Text_m3ee *t = rows;
    for (int c = 4; c > 0; c--)
    {
        t->v1();
        t->FUN_48f2d0(&d);
        t->FUN_48e530(g_6a1e94, text.FUN_48cae0() + (float)n * 17.0f + 5.0f);
        n++;
        t++;
    }
    b297c = FUN_48b160();
    FUN_4ecb90();
    FUN_4ec5b0();
    cur.FUN_445fe0(0x1c4, 0x1c5, 0, 7);
    cur.FUN_446100(FUN_48b180());
    FUN_4c50e0(5);
    FUN_4035f0()->FUN_440f70(1, 0x1e, 7);
    for (int k = 0; k < 4; k++)
        FUN_4ec2d0(k);
}
KEEP_METHOD(void, Page_4ecd30, FUN_4ecd30, ())
