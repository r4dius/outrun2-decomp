#include "matching.h"
#include <math.h>
// Options screen: draws the ten option rows with their current values and
// places the cursor.

const char *FUN_465eb0(int id);

struct Item_4933a0
{
    char pad0[0x14];

    int FUN_4461d0();
    void FUN_446220(int x, int y, int w);
};

struct Label_4933a0
{
    char pad0[0x8c];

    void FUN_4edcc0(int x, int y);
    void FUN_4edcf0(const char *s);
    void FUN_4edb90();
};

struct Sprite_4933a0
{
    char pad0[0xa0];

    void FUN_465250();
    void FUN_465860(int id, int a1, int a2, int a3, int mode, float x, float y, float sx, float sy, float alpha, int shared);
    void FUN_4653c0(float x, float y, float time, int next);
    void FUN_465970();
    void FUN_4659f0();
};

struct Text_4933a0
{
    void FUN_48e530(float x, float y);
};

struct Scroll_4933a0
{
    float FUN_48cae0();
};

extern const float g_5c1c68;
extern double g_5c1c60;

struct Options_4933a0
{
    char pad0[0x4ac];
    Sprite_4933a0 cursor;
    Text_4933a0 text;
    char pad54d[0x47f];
    int f9cc;
    char pad9d0[0x8];
    Item_4933a0 items[10];
    Label_4933a0 labels[10];
    char showValues;
    char pad1019[0x3];
    Scroll_4933a0 scroll;
    char pad101d[0x12af];
    char alt;

    void FUN_4933a0();
};

// NONMATCHING: 0.99: the EXE schedules fabs before the y - 240 add
void Options_4933a0::FUN_4933a0()
{
    int y = (int)((int)(scroll.FUN_48cae0() - 240.0f) + 240 + g_5c1c68);
    for (int i = 0; i < 10; i++)
    {
        Label_4933a0 *label = &labels[i];
        label->FUN_4edcc0(0x140, y);
        Item_4933a0 *item;
        const char *s;
        if (i == 5)
        {
            if (items[4].FUN_4461d0() == 0x11a)
                continue;
            item = &items[5];
            s = FUN_465eb0(item->FUN_4461d0());
            item->FUN_446220(0x140, y, 0x97);
        }
        else
        {
            if (i == 7)
            {
                if (items[6].FUN_4461d0() == 0x18f || items[6].FUN_4461d0() == 0x18e)
                    continue;
            }
            else if (i == 3)
                continue;
            item = &items[i];
            s = FUN_465eb0(item->FUN_4461d0());
            item->FUN_446220(0x140, y, 0x97);
        }
        if (showValues)
            label->FUN_4edcf0(s);
        label->FUN_4edb90();
        y += 0x11;
    }
    showValues = 0;
    cursor.FUN_465250();
    if (alt)
        cursor.FUN_465860(0x440066, 0x2e, 0x2e, 9, 1, -82.0f, 120.0f, 1.0f, 1.0f, 1.0f, 0);
    else
        cursor.FUN_465860(0x440066, 0x2d, 0x2d, 9, 1, -82.0f, 120.0f, 1.0f, 1.0f, 1.0f, 0);
    cursor.FUN_465970();
    int cy = (int)((float)fabs(g_5c1c60) + (y - 240));
    cursor.FUN_4653c0(-82.0f, (float)cy, 0.0f, 0);
    cursor.FUN_4659f0();
    text.FUN_48e530(238.0f, (float)(cy + 240));
    f9cc = 12;
}
KEEP_METHOD(void, Options_4933a0, FUN_4933a0, ())

struct Settings_4e6410
{
    char pad0[0x4];
    int online;
};

struct Game_4e6410
{
    Settings_4e6410 *FUN_535ef0();
};
Game_4e6410 *FUN_4035f0();

struct Net_4e6410
{
    char pad0[0x7];
    char host;
};
extern Net_4e6410 *g_7d68ac;
extern float g_69bd40;

struct Options_4e6410
{
    char pad0[0x70];
    Sprite_4933a0 cursor;
    Text_4933a0 text;
    char pad111[0x47f];
    int f590;
    char pad594[0x8];
    Item_4933a0 items[12];
    Label_4933a0 labels[12];
    char showValues;
    char padd1d[0x12b3];
    char name[0x11];
    char alt;

    void FUN_4e6410();
};

// NONMATCHING: 0.99: the EXE schedules fabs before the y - 240 add
void Options_4e6410::FUN_4e6410()
{
    int y = 0x70;
    for (int i = 0; i < 12; i++)
    {
        Label_4933a0 *label = &labels[i];
        label->FUN_4edcc0(0x140, y);
        if (!FUN_4035f0()->FUN_535ef0()->online)
        {
            if (i == 0 || i == 1 || i == 4)
                continue;
        }
        Item_4933a0 *item;
        const char *s;
        if (i == 7)
        {
            item = &items[7];
            s = FUN_465eb0(item->FUN_4461d0());
            if (g_7d68ac && g_7d68ac->host)
                item->FUN_446220(0x140, y, 0x97);
        }
        else if (i == 5)
            continue;
        else if (i == 2)
            s = name;
        else
        {
            item = &items[i];
            s = FUN_465eb0(item->FUN_4461d0());
            if (g_7d68ac && g_7d68ac->host)
                item->FUN_446220(0x140, y, 0x97);
        }
        if (showValues)
            label->FUN_4edcf0(s);
        label->FUN_4edb90();
        y += 0x11;
    }
    showValues = 0;
    cursor.FUN_465250();
    if (alt)
        cursor.FUN_465860(0x440066, 0x2e, 0x2e, 9, 1, g_69bd40, 120.0f, 1.0f, 1.0f, 1.0f, 0);
    else
        cursor.FUN_465860(0x440066, 0x2d, 0x2d, 9, 1, g_69bd40, 120.0f, 1.0f, 1.0f, 1.0f, 0);
    cursor.FUN_465970();
    int cy = (int)((y - 240) + (float)fabs(g_5c1c60));
    cursor.FUN_4653c0(g_69bd40, (float)cy, 0.0f, 0);
    cursor.FUN_4659f0();
    text.FUN_48e530(g_69bd40 + 320.0f, (float)(cy + 240));
    f590 = 12;
}
KEEP_METHOD(void, Options_4e6410, FUN_4e6410, ())
