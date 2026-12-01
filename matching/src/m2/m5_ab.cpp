// Game functions from 0x482f20 upwards (twenty-sixth batch).
#include "matching.h"
#include <string.h>

struct Anim_ab
{
    void FUN_48cb00(float, float, float);
};

struct Win_ab
{
    virtual void v0();
    virtual void v1();

    void FUN_48d0c0(int, const char *, int, float, float, float, float, int, int);
    void FUN_48cac0(int);
};

struct List_ab
{
    void FUN_48d970(void *, int, int, int, int, int, int, int);
    int FUN_48e390(int);
};

int FUN_465eb0(int);
extern char g_6255d5[];
extern float g_69a8c8;
extern float g_69a8cc;
extern float g_69a8d0;
extern float g_69a8d4;
extern float g_69a8d8;
extern char g_69a838[];

struct Scr_4e5800
{
    char pad0[4];
    int f4;
    char pad8[0x34 - 8];
    Win_ab win;
    char pad38[0x12e4 - 0x38];
    char f12e4;
    char pad12e5[0x12ec - 0x12e5];
    List_ab list;
    char pad12ed[0x1764 - 0x12ed];
    int f1764;

    bool FUN_4e5800();
};

bool Scr_4e5800::FUN_4e5800()
{
    f12e4 = 0;
    win.v1();
    win.FUN_48d0c0(FUN_465eb0(0x39f), g_6255d5, 0, g_69a8c8, g_69a8d0, g_69a8d4, g_69a8d8, 0xb, 0);
    ((Anim_ab *)&win)->FUN_48cb00(g_69a8cc, g_69a8d0, 0.15f);
    f4 = 0x21;
    list.FUN_48d970(g_69a838, 1, 10, 9, 0, 0x60, 0, 0);
    list.FUN_48e390(0);
    list.FUN_48e390(1);
    list.FUN_48e390(2);
    list.FUN_48e390(3);
    list.FUN_48e390(4);
    f1764 = 0;
    return true;
}
KEEP_METHOD(bool, Scr_4e5800, FUN_4e5800, ())

extern char g_62646c[];
extern float g_69af88;
extern float g_69af8c;
extern float g_69af90;
extern float g_69af94;
extern float g_69af98;
extern int g_84b344;

struct Name_830d48
{
    const char *FUN_563b10();
};
extern Name_830d48 g_830d48;

struct Scr_4e5c70
{
    char pad0[4];
    int f4;
    char pad8[0x34 - 8];
    Win_ab win;
    char pad38[0x12e4 - 0x38];
    char f12e4;
    char pad12e5[0x1cec - 0x12e5];
    char name[0x100];

    bool FUN_4e5c70();
};

bool Scr_4e5c70::FUN_4e5c70()
{
    f12e4 = 0;
    strncpy(name, (const char *)FUN_465eb0(0x33e), 0x100);
    strncat(name, g_62646c, 1);
    strncat(name, g_830d48.FUN_563b10(), 0xfe - strlen(name));
    win.v1();
    win.FUN_48d0c0(FUN_465eb0(0x39e), name, 0, g_69af88, g_69af90, g_69af94, g_69af98, 9, 0);
    ((Anim_ab *)&win)->FUN_48cb00(g_69af8c, g_69af90, 0.15f);
    f4 = 0x21;
    g_84b344 = 0;
    return true;
}
KEEP_METHOD(bool, Scr_4e5c70, FUN_4e5c70, ())

struct Game_m5g
{
    void FUN_440f70(int, int, int);
    void FUN_442f20(int, int);
    void FUN_440ea0(int, int, int, int, int, int, int, int);
};
Game_m5g *FUN_4035f0_m5g();

struct Txt_4defe0
{
    virtual void v0();
    virtual void v1();

    void FUN_48e530(float, float);
    void FUN_48ef40(int);
    void FUN_48eed0(int);
};
void FUN_48f280(Txt_4defe0 *, const char *, int, int);
extern char g_5cdaa0[];

struct Db_98ab00
{
    void FUN_438900(void *);
};
extern Db_98ab00 g_98ab00;
extern int g_98ab18;
extern char g_659952_rows[16][16];
extern float g_696ff0;
extern float g_696ff4;
extern float g_696ff8;
extern float g_696ffc;
extern float g_697000;
extern float g_697004;

struct Text_4defe0
{
    int FUN_4ed810();
};

struct Scr_4defe0
{
    char pad0[0x34];
    int f34;
    Text_4defe0 text;
    char pad39[0x74 - 0x39];
    Txt_4defe0 txt;
    char pad78[0x500 - 0x78];
    Win_ab win;
    char pad504[0x17b0 - 0x504];
    char f17b0;

    void FUN_4ded80();
    bool FUN_4defe0();
};

bool Scr_4defe0::FUN_4defe0()
{
    f17b0 = 0;
    f34 = 0;
    FUN_4035f0_m5g()->FUN_440f70(1, 0x1e, 7);
    txt.v1();
    FUN_48f280(&txt, g_5cdaa0, 0, -1);
    txt.FUN_48e530(160.0f, 240.0f);
    txt.FUN_48ef40(10);
    txt.FUN_48eed0(0xff);
    g_98ab00.FUN_438900(g_659952_rows);
    f34 = g_98ab18;
    win.FUN_48d0c0(FUN_465eb0(0x399), g_6255d5, 0, g_696ff0, g_696ff4, g_697000, g_697004, 8, 0);
    ((Anim_ab *)&win)->FUN_48cb00(g_696ff8, g_696ffc, 0.15f);
    FUN_4ded80();
    win.FUN_48cac0((int)(text.FUN_4ed810() * 17.0f));
    FUN_4035f0_m5g()->FUN_442f20(0, 0);
    FUN_4035f0_m5g()->FUN_440ea0(4, 0x295, -1, -1, -1, -1, 8, 0x296);
    return true;
}
KEEP_METHOD(bool, Scr_4defe0, FUN_4defe0, ())
