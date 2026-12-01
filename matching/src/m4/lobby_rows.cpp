#include "matching.h"
#include <stdlib.h>
// Network lobby screens: one player row (flag, rank icon, car name, player
// name). The two screens share the same row code.

struct Sprite_4c7b20
{
    char pad0[0xa0];

    void FUN_465250();
    void FUN_465860(int id, int a1, int a2, int a3, int mode, float x, float y, float sx, float sy, float alpha, int shared);
    void FUN_4653c0(float x, float y, float time, int next);
    void FUN_465770(int color);
    void FUN_465970();
};

struct Label_4c7b20
{
    char pad0[0x8c];

    void FUN_4edda0(int color);
    void FUN_4edd50(const char *s);
    void FUN_4edcc0(int a, int b);
    void FUN_4f1ce0(int v);
    void FUN_4edb90();
};

struct Text_4c7b20
{
    char pad0[0x3c];

    void FUN_51bf50(int a, int b, int c, float x, float y, int d);
    void FUN_51bfd0();
};

struct Player_4c7b20
{
    char pad0[0x8];
    int state;
    int ready;
    char pad10[0x10];
    char name[0x74];
    int rank;
    int car;
    int flag;
};

struct Net_4c7b20
{
    char pad0[0x18];
    Player_4c7b20 *players[8];
};

extern Net_4c7b20 *g_7d68ac;
extern int g_6a3290[];
extern float g_68dc84;
extern float g_68e360;

float FUN_4af500();

struct Lobby_4c7b20
{
    char pad0[0xa94];

    void FUN_4c7b20(int i, char flag);
};

// NONMATCHING: register allocation (EXE spills this, keeps both lit flags in esi/ebp) and the colour shifts are not distributed in the EXE
void Lobby_4c7b20::FUN_4c7b20(int i, char flag)
{
    Sprite_4c7b20 *icon = (Sprite_4c7b20 *)((char *)this + i * 0xa0 + 0xa94);
    icon->FUN_465250();
    Sprite_4c7b20 *rank = (Sprite_4c7b20 *)((char *)this + i * 0xa0 + 0xe54);
    rank->FUN_465250();
    Sprite_4c7b20 *flagIcon = (Sprite_4c7b20 *)((char *)this + i * 0xa0 + 0x1214);
    flagIcon->FUN_465250();
    float y = i * 30.0f - 100.0f;
    float textY = y - g_68dc84 + 240.0f;
    char on;
    if (g_7d68ac && g_7d68ac->players[i]->ready)
        on = !flag;
    else
        on = flag;
    int lit;
    int lit2;
    Label_4c7b20 *label;
    if (on)
    {
        lit = 1;
        lit2 = lit;
        label = (Label_4c7b20 *)((char *)this + i * 0x8c + 0x173c);
        label->FUN_4edda0(0xff3f474a);
    }
    else
    {
        lit = 0;
        lit2 = 0;
        label = (Label_4c7b20 *)((char *)this + i * 0x8c + 0x173c);
        label->FUN_4edda0(-1);
    }
    icon->FUN_465860(0x440063, lit, lit2, 3, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    icon->FUN_4653c0(-122.0f, y, 0.0f, 0);
    icon->FUN_465970();
    int color;
    if (g_7d68ac && !g_7d68ac->players[i]->ready)
        color = -1;
    else
    {
        int k = (int)FUN_4af500() * 4 % 256 - 128;
        k = abs(k) + 127;
        color = (((k - 127) << 8) | k) << 16 | 0x4040;
    }
    icon->FUN_465770(color);
    if (g_7d68ac)
    {
        Player_4c7b20 *p = g_7d68ac->players[i];
        int car = p->car - 1;
        int r = p->rank;
        int fl = p->flag;
        int mode;
        switch (p->state)
        {
        case 0:
        case 1:
            mode = 0x10;
            break;
        case 2:
            mode = 0xf;
            break;
        case 3:
        case 4:
            mode = 0xd;
            break;
        default:
            mode = 3;
            break;
        }
        int id = 0x440065;                                                                              if (r >= 15)                                                                                        id = 0x4400cd;
        rank->FUN_465860(id, car + (r >= 15 ? r - 15 : r) * 8, car + (r >= 15 ? r - 15 : r) * 8,
                         4, 0, -22.0f, y, 1.0f, 1.0f, 1.0f, 0);
        flagIcon->FUN_465860(0x440062, fl, fl, 4, 0, -57.0f, y, 1.0f, 1.0f, 1.0f, 0);
        Text_4c7b20 *text = (Text_4c7b20 *)((char *)this + i * 0x3c + 0x15d4);
        text->FUN_51bf50(g_6a3290[mode], 4, 0, 228.0f, textY, -1);
        rank->FUN_465970();
        flagIcon->FUN_465970();
        text->FUN_51bfd0();
    }
    label->FUN_4edd50(g_7d68ac->players[i]->name);
    label->FUN_4edcc0(0x47, (int)(y - 8.0f + 240.0f));
    label->FUN_4f1ce0(4);
    label->FUN_4edb90();
}
KEEP_METHOD(void, Lobby_4c7b20, FUN_4c7b20, (int, char))

struct Lobby_4c8880
{
    char pad0[0xa94];

    void FUN_4c8880(int i, char flag);
};

// NONMATCHING: register allocation (EXE spills this, keeps both lit flags in esi/ebp) and the colour shifts are not distributed in the EXE
void Lobby_4c8880::FUN_4c8880(int i, char flag)
{
    Sprite_4c7b20 *icon = (Sprite_4c7b20 *)((char *)this + i * 0xa0 + 0xa94);
    icon->FUN_465250();
    Sprite_4c7b20 *rank = (Sprite_4c7b20 *)((char *)this + i * 0xa0 + 0xe54);
    rank->FUN_465250();
    Sprite_4c7b20 *flagIcon = (Sprite_4c7b20 *)((char *)this + i * 0xa0 + 0x1214);
    flagIcon->FUN_465250();
    float y = i * 30.0f - 100.0f;
    float textY = y - g_68e360 + 240.0f;
    char on;
    if (g_7d68ac && g_7d68ac->players[i]->ready)
        on = !flag;
    else
        on = flag;
    int lit;
    int lit2;
    Label_4c7b20 *label;
    if (on)
    {
        lit = 1;
        lit2 = lit;
        label = (Label_4c7b20 *)((char *)this + i * 0x8c + 0x173c);
        label->FUN_4edda0(0xff3f474a);
    }
    else
    {
        lit = 0;
        lit2 = 0;
        label = (Label_4c7b20 *)((char *)this + i * 0x8c + 0x173c);
        label->FUN_4edda0(-1);
    }
    icon->FUN_465860(0x440063, lit, lit2, 3, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    icon->FUN_4653c0(-122.0f, y, 0.0f, 0);
    icon->FUN_465970();
    int color;
    if (g_7d68ac && !g_7d68ac->players[i]->ready)
        color = -1;
    else
    {
        int k = (int)FUN_4af500() * 4 % 256 - 128;
        k = abs(k) + 127;
        color = (((k - 127) << 8) | k) << 16 | 0x4040;
    }
    icon->FUN_465770(color);
    if (g_7d68ac)
    {
        Player_4c7b20 *p = g_7d68ac->players[i];
        int car = p->car - 1;
        int r = p->rank;
        int fl = p->flag;
        int mode;
        switch (p->state)
        {
        case 0:
        case 1:
            mode = 0x10;
            break;
        case 2:
            mode = 0xf;
            break;
        case 3:
        case 4:
            mode = 0xd;
            break;
        default:
            mode = 3;
            break;
        }
        int id = 0x440065;                                                                              if (r >= 15)                                                                                        id = 0x4400cd;
        rank->FUN_465860(id, car + (r >= 15 ? r - 15 : r) * 8, car + (r >= 15 ? r - 15 : r) * 8,
                         4, 0, -22.0f, y, 1.0f, 1.0f, 1.0f, 0);
        flagIcon->FUN_465860(0x440062, fl, fl, 4, 0, -57.0f, y, 1.0f, 1.0f, 1.0f, 0);
        Text_4c7b20 *text = (Text_4c7b20 *)((char *)this + i * 0x3c + 0x15d4);
        text->FUN_51bf50(g_6a3290[mode], 4, 0, 228.0f, textY, -1);
        rank->FUN_465970();
        flagIcon->FUN_465970();
        text->FUN_51bfd0();
    }
    label->FUN_4edd50(g_7d68ac->players[i]->name);
    label->FUN_4edcc0(0x47, (int)(y - 8.0f + 240.0f));
    label->FUN_4f1ce0(4);
    label->FUN_4edb90();
}
KEEP_METHOD(void, Lobby_4c8880, FUN_4c8880, (int, char))
