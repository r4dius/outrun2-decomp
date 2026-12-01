#include "matching.h"
// Per-frame network session service: login checks, lobby updates and game polling.

struct Start_494790
{
    void FUN_494790();
    bool FUN_4942e0();
};

struct Game_4f1f00
{
    int FUN_4f1f00();
    void FUN_531720();
    void FUN_52fae0();
};

struct Factory_526d10
{
    int FUN_526d10();
};

struct Holder_454670
{
    int f0;
    int f4;
    Game_4f1f00 *game;
    char padc[0x80];
    Factory_526d10 *factory;
};

struct Rank_56ee70
{
    int FUN_56ee70();
};

struct Profile_4035f0
{
    char pad0[0x218];
    int online;
    char pad21c[0x2fc];
    int banned;
};

struct Task_48f8e0
{
    void FUN_48f8e0();
};

struct Lobby_434000
{
    bool FUN_433c40(bool);
};

struct Session_454670
{
    void FUN_453c60();
    bool FUN_454260();
};

extern Start_494790 g_83612c;
extern Holder_454670 *g_98a6fc;
extern char g_7d68bc;
extern int g_7d68c0;
extern Rank_56ee70 g_659930;
extern char g_7d68d2;
extern int g_98ab04;
extern Task_48f8e0 g_98ab04_t;
extern char g_7d68bf;
extern int g_98ab1c;
extern int g_98ab08;
extern Lobby_434000 g_988f40;
extern Session_454670 *g_7d68ac;
extern Session_454670 *g_7d68b0;

Profile_4035f0 *FUN_4035f0();
void FUN_4f5680();

void FUN_454670()
{
    g_83612c.FUN_494790();
    if (g_98a6fc && g_98a6fc->game->FUN_4f1f00() == 2)
    {
        g_98a6fc->game->FUN_531720();
        if (g_7d68bc && g_98a6fc->factory)
        {
            g_7d68c0 = g_98a6fc->factory->FUN_526d10();
            if (g_7d68c0 == 0 || g_7d68c0 == 4)
            {
                if (g_659930.FUN_56ee70() == 2 && FUN_4035f0()->online != 2)
                    g_7d68d2 = 1;
                else if ((g_98ab04 == 0 || g_98ab04 == 1) && !g_7d68d2 && FUN_4035f0()->banned <= 0 && !g_7d68bf)
                {
                    g_98ab1c = 0;
                    g_98ab04_t.FUN_48f8e0();
                    g_98ab04 = 5;
                    g_98ab08 = (g_988f40.FUN_433c40(true) != 0) + 0x3c;
                }
            }
        }
    }
    if (g_7d68ac)
        g_7d68ac->FUN_453c60();
    if (g_7d68b0 && g_7d68b0 != g_7d68ac)
        g_7d68b0->FUN_453c60();
    if (g_98a6fc && g_98a6fc->game->FUN_4f1f00() == 2)
        g_98a6fc->game->FUN_52fae0();
    if (g_7d68ac)
        FUN_4f5680();
    if (g_83612c.FUN_4942e0())
    {
        if (!g_7d68ac || g_7d68ac->FUN_454260())
        {
            if (g_7d68b0 && g_7d68b0 != g_7d68ac)
                g_7d68b0->FUN_454260();
        }
    }
}
KEEP_FUNCTION(FUN_454670)
