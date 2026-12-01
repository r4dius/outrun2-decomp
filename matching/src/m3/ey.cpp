// Game functions of the m3 share (batch ey).
#include "matching.h"

struct Sprite_m3ey
{
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_465250();
    char pad[0xa0];
};

struct Look_m3ey
{
    int id;
    int a;
    int b;
};

struct Pos_m3ey
{
    float x;
    float y;
};

extern Look_m3ey g_5ce160[];
extern Look_m3ey g_5ce1c0[];
extern Look_m3ey g_5ce220[];
extern Look_m3ey g_5ce280[];
extern Look_m3ey g_5ce2e0[];
extern Look_m3ey g_5ce340[];
extern Pos_m3ey g_5ce480[];
extern int g_69dbbc[];
extern int g_69dbd8[];
extern int g_69dbf4[];
extern int g_69dc30[];
extern int g_84b7f0;
extern char g_626468[];

void FUN_42ca60(int);
void FUN_42cc60(float, float);
void FUN_42ccb0(int);
void FUN_42cca0(int);
void FUN_42c360(int);
void FUN_42cc00(int, int);
int FUN_4e82a0(int, void *);
const char *FUN_465eb0(int);
void FUN_42cdd0(const char *, ...);

struct Menu_4e8c60
{
    char pad0[0x34];
    Sprite_m3ey cars[7];
    Sprite_m3ey info;
    Sprite_m3ey title;

    bool FUN_4e8410(int);
    int FUN_4e8b20();
    void FUN_4e8c60();
};

void Menu_4e8c60::FUN_4e8c60()
{
    unsigned int i;
    for (i = 0; i < 7; i++)
    {
        cars[i].FUN_465250();
        if (FUN_4e8410(i))
            cars[i].FUN_465860(g_5ce160[i].id, g_5ce160[i].a, g_5ce160[i].b, 2, 0, g_5ce480[i].x - 320.0f, g_5ce480[i].y - 240.0f, 1.0f, 1.0f, 1.0f, 0);
        else
            cars[i].FUN_465860(g_5ce1c0[i].id, g_5ce1c0[i].a, g_5ce1c0[i].b, 1, 0, g_5ce480[i].x - 320.0f, g_5ce480[i].y - 240.0f, 1.0f, 1.0f, 1.0f, 0);
        cars[i].FUN_465970();
    }
    int n = FUN_4e8b20();
    title.FUN_465250();
    if (g_84b7f0 <= 3)
        title.FUN_465860(0x4400b5, n, n, 1, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
    else if (FUN_4e8410(g_84b7f0))
        title.FUN_465860(g_5ce2e0[g_84b7f0].id, g_5ce2e0[g_84b7f0].a, g_5ce2e0[g_84b7f0].b, 1, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
    else
        title.FUN_465860(g_5ce340[g_84b7f0].id, g_5ce340[g_84b7f0].a, g_5ce340[g_84b7f0].b, 1, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
    title.FUN_465970();
    FUN_42ca60(9);
    FUN_42cc60(1.0f, 1.0f);
    FUN_42ccb0(6);
    FUN_42cca0(0xff3f474a);
    FUN_42c360(1);
    FUN_42cc00(0x41, 0xd2);
    info.FUN_465250();
    if (FUN_4e8410(g_84b7f0))
    {
        int k = FUN_4e82a0(g_84b7f0, 0);
        if (k == 6)
            FUN_42cdd0(g_626468, FUN_465eb0(g_69dbf4[g_84b7f0]));
        else
            FUN_42cdd0(g_626468, FUN_465eb0(g_69dbd8[g_84b7f0]));
        FUN_42cca0(0xff4d5559);
        FUN_42cc00(0x208, 0x16b);
        FUN_42c360(4);
        FUN_42cdd0(g_626468, g_69dc30[k]);
        info.FUN_465860(g_5ce220[g_84b7f0].id, g_5ce220[g_84b7f0].a, g_5ce220[g_84b7f0].b, 1, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
        info.FUN_465970();
    }
    else
    {
        if (g_69dbbc[g_84b7f0] > 0)
            FUN_42cdd0(g_626468, FUN_465eb0(g_69dbbc[g_84b7f0]));
        info.FUN_465860(g_5ce280[g_84b7f0].id, g_5ce280[g_84b7f0].a, g_5ce280[g_84b7f0].b, 1, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
        info.FUN_465970();
    }
}
KEEP_METHOD(void, Menu_4e8c60, FUN_4e8c60, ())
