// Game functions of the m3 share (hundred-and-thirteenth batch).
#include "matching.h"

struct Text_m3di
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();

    void FUN_48e530(float x, float y);
    int FUN_48eec0();
    char pad4[0x48c - 4];
};

struct Row_m3di
{
    int f0;
    int state;
    char pad8[0x34];
    int kind;
    int value;
    char pad44[0x24];
    Text_m3di text0;
    Text_m3di text1;
    Text_m3di text2;
    char pade0c[0x144c - 0xe0c];
};

struct List_m3di
{
    void FUN_4edb90();
    void FUN_4edcc0(int, int);
    void FUN_4edd50(int);
    char pad[0x8c];
};

struct Cfg_m3di
{
    char pad[0x208];
    unsigned int laps : 2;
    unsigned int course : 3;
    unsigned int mode : 3;
};

struct Game_m3di
{
    Cfg_m3di *FUN_535ef0();
};
Game_m3di *FUN_4035f0();
float FUN_4af500();
void FUN_42ca60(int);
void FUN_42c360(int);
extern char g_85b319;
extern char g_84b0f6;

struct Board_51edc0
{
    int count;
    char pad4[0x130a4 - 4];
    Row_m3di rows[15];
    char pad26118[0x261c0 - 0x26118];
    Text_m3di title;
    char pad2664c[0x26660 - 0x2664c];
    float last;
    float now;
    float delta;
    char pad2666c;
    char showTitle;
    char pad2666e[2];
    List_m3di lists[15];

    void FUN_51cc40(int, int);
    void FUN_51edc0();
};

void Board_51edc0::FUN_51edc0()
{
    int n;
    last = now;
    now = FUN_4af500() * 0.016611295f;
    delta = now - last;
    n = 0;
    if (g_85b319 && showTitle)
    {
        title.FUN_48e530(280.0f, 98.0f);
        title.v3();
    }
    for (int i = 0; i < count; i++)
    {
        if (rows[i].state == 1)
        {
            float y = (float)n * 36.0f + 124.0f;
            int yi = (int)y;
            rows[i].text1.FUN_48e530(316.0f, (float)yi);
            rows[i].text2.FUN_48e530(484.0f, y);
            rows[i].text0.FUN_48e530(484.0f, y);
            FUN_42ca60(9);
            FUN_42c360(0x100);
            lists[i].FUN_4edd50(rows[i].text1.FUN_48eec0());
            lists[i].FUN_4edcc0(0x13c, yi);
            lists[i].FUN_4edb90();
            if (FUN_4035f0()->FUN_535ef0()->mode == 4 && g_84b0f6 != 2)
            {
                if (rows[i].kind != 3)
                    rows[i].text2.v3();
            }
            else if (rows[i].kind != 3)
                rows[i].text0.v3();
            int k = rows[i].kind;
            if ((k == 3 || k == 5 || k == 0 || k == 6 || k == 7) && rows[i].value > 0x71)
                FUN_51cc40(rows[i].value - 0x5d, n);
            n++;
        }
    }
}
KEEP_METHOD(void, Board_51edc0, FUN_51edc0, ())
