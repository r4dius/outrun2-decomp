// Game functions from 0x4b99e0 upwards (forty-eighth batch).
#include "matching.h"

struct Cfg_m3av_535ef0
{
    char pad[0x208];
    unsigned int laps : 2;
    unsigned int course : 3;
    unsigned int mode : 3;
};

struct Game_m3av_4035f0
{
    Cfg_m3av_535ef0 *FUN_535ef0();
};
Game_m3av_4035f0 *FUN_4035f0();

struct Panel_m3av_51c440
{
    void FUN_51c440(int, int);
    void FUN_51c600();
    void FUN_51e140(int, int, int, int, int, int, int, int, int, int, bool, int);
    void FUN_51f280(unsigned char, unsigned char, int);
};

struct Sound_m3av_65f0c0
{
    void FUN_493dd0();
};
extern Sound_m3av_65f0c0 g_65f0c0;
extern char g_6255d5[];
extern char g_7d68bc;
extern char g_85b317;
void FUN_48ee80(char *, const char *);

struct Menu_4ce8e0
{
    char pad0[0x34];
    char b34;
    char pad35[0xec - 0x35];
    int fec;
    char padf0[0x298 - 0xf0];
    Panel_m3av_51c440 panel;
    char pad299[0x263b5 - 0x299];
    unsigned char page;
    char pad263b6[0x2713c - 0x263b6];
    int sel;
    char b27140;
    char pad27141[3];
    char name[0x40];
    char pad27184[0x27a65 - 0x27184];
    char b27a65;

    void FUN_4ce230();
    void FUN_4ce420();
    void FUN_4ce480();
    void FUN_4ce8e0(int);
    void FUN_4cea20();
};

void Menu_4ce8e0::FUN_4ce8e0(int keep)
{
    int i;
    b27140 = 0;
    FUN_48ee80(name, g_6255d5);
    if (!keep)
        FUN_4ce420();
    sel = 0;
    if (fec)
    {
        if (b27a65 == 6)
            panel.FUN_51c440(6, 0);
        else
            panel.FUN_51c440(1, 0);
        g_85b317 = 1;
        if (g_7d68bc)
        {
            FUN_4ce230();
            return;
        }
        for (i = 0; i < 15; i++)
            panel.FUN_51e140(2, i, 1, 4, 1, 2, 0, i, 0, 0, 0, -1);
        panel.FUN_51f280(page, sel, 0);
    }
    else
    {
        if (FUN_4035f0()->FUN_535ef0()->mode == 4)
            panel.FUN_51c440(6, 0);
        else
            panel.FUN_51c440(5, 0);
        g_85b317 = 0;
        if (g_7d68bc)
        {
            FUN_4ce230();
            return;
        }
        FUN_4ce480();
        panel.FUN_51f280(page, sel, 0);
    }
}
KEEP_METHOD(void, Menu_4ce8e0, FUN_4ce8e0, (int))

void Menu_4ce8e0::FUN_4cea20()
{
    int i;
    b27140 = 0;
    FUN_48ee80(name, g_6255d5);
    sel = 0;
    b34 = 0;
    g_65f0c0.FUN_493dd0();
    panel.FUN_51c600();
    if (fec)
    {
        if (b27a65 == 6)
            panel.FUN_51c440(6, 0);
        else
            panel.FUN_51c440(1, 0);
        g_85b317 = 1;
        if (page == 0)
            FUN_4ce230();
        else if (page == 1 || page == 2 || page == 3)
        {
            for (i = 0; i < 15; i++)
                panel.FUN_51e140(2, i, 1, 4, 1, 2, 0, i, 0, 0, 0, -1);
            panel.FUN_51f280(page, sel, 0);
        }
    }
    else
    {
        if (FUN_4035f0()->FUN_535ef0()->mode == 4)
            panel.FUN_51c440(6, 0);
        else
            panel.FUN_51c440(5, 0);
        g_85b317 = 0;
        if (page == 0)
            FUN_4ce230();
        else if (page == 1 || page == 2 || page == 3)
        {
            FUN_4ce480();
            panel.FUN_51f280(page, sel, 0);
        }
    }
}
KEEP_METHOD(void, Menu_4ce8e0, FUN_4cea20, ())
