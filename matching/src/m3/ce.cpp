// Game functions of the m3 share (eighty-third batch).
#include "matching.h"

struct Net_m3ce
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    char pad4;
    char b5;

    void FUN_453c40();
    void FUN_454200();
};
extern Net_m3ce *g_7d68ac;
Net_m3ce **g_7d68ac_addr_ce = &g_7d68ac;
extern Net_m3ce *g_7d68b0;
extern char g_7d68d2;

struct Lobby_m3ce_830bec
{
    void FUN_490530(int);
};
extern Lobby_m3ce_830bec g_830bec;

struct List_m3ce_659930
{
    int FUN_56ee70();
};
extern List_m3ce_659930 g_659930;

struct Game_m3ce_4035f0
{
    char pad0[0x218];
    int f218;

    void FUN_444b20(int, int, int);
};
Game_m3ce_4035f0 *FUN_4035f0();
bool FUN_454240();
void FUN_450230(int);
void FUN_43f8c0(int);
void FUN_4409c0();

struct Screen_m3ce
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    void FUN_48d600();
    void FUN_4eb6a0();
    void FUN_4ebaf0();
    int FUN_4eb730();
    int FUN_4ebb70();
    int FUN_4eb410();
};

int Screen_m3ce::FUN_4eb730()
{
    FUN_48d600();
    if (v5(1))
        return 0;
    if (g_659930.FUN_56ee70() == 2)
    {
        if (FUN_4035f0()->f218 == 3)
            return 2;
        if (FUN_4035f0()->f218 != 2)
            return 2;
        if (g_7d68ac && g_7d68ac->b5)
        {
            if (g_7d68b0)
                g_7d68b0->FUN_453c40();
            g_7d68ac->FUN_453c40();
            g_830bec.FUN_490530(0);
            g_7d68ac->FUN_454200();
            g_7d68ac->v6();
            if (FUN_454240())
                return 2;
            FUN_4eb6a0();
            return 3;
        }
        if (g_7d68b0)
            g_7d68b0->FUN_453c40();
        if (g_7d68ac)
        {
            g_7d68ac->FUN_453c40();
            g_830bec.FUN_490530(0);
            g_7d68ac->FUN_454200();
            g_7d68ac->v6();
        }
        if (FUN_454240())
            return 2;
        FUN_4eb6a0();
        return 3;
    }
    if (g_659930.FUN_56ee70() == 1 && g_7d68ac && g_7d68ac->b5 && !g_7d68d2)
    {
        if (g_7d68b0)
            g_7d68b0->FUN_453c40();
        if (g_7d68ac)
            g_7d68ac->FUN_453c40();
        g_7d68d2 = 1;
        FUN_4035f0()->FUN_444b20(1, 1, 1);
        FUN_450230(7);
        FUN_43f8c0(0x22);
        FUN_4409c0();
    }
    return 2;
}
KEEP_METHOD(int, Screen_m3ce, FUN_4eb730, ())

int Screen_m3ce::FUN_4ebb70()
{
    FUN_48d600();
    if (v5(1))
        return 0;
    if (g_659930.FUN_56ee70() == 2)
    {
        if (FUN_4035f0()->f218 == 3)
            return 2;
        if (FUN_4035f0()->f218 != 2)
            return 2;
        if (g_7d68ac && g_7d68ac->b5)
        {
            if (g_7d68b0)
                g_7d68b0->FUN_453c40();
            g_7d68ac->FUN_453c40();
            g_830bec.FUN_490530(0);
            g_7d68ac->FUN_454200();
            g_7d68ac->v6();
            if (FUN_454240())
                return 2;
            FUN_4ebaf0();
            return 3;
        }
        if (g_7d68b0)
            g_7d68b0->FUN_453c40();
        if (g_7d68ac)
        {
            g_7d68ac->FUN_453c40();
            g_830bec.FUN_490530(0);
            g_7d68ac->FUN_454200();
            g_7d68ac->v6();
        }
        if (FUN_454240())
            return 2;
        FUN_4ebaf0();
        return 3;
    }
    if (g_659930.FUN_56ee70() == 1 && g_7d68ac && g_7d68ac->b5 && !g_7d68d2)
    {
        if (g_7d68b0)
            g_7d68b0->FUN_453c40();
        if (g_7d68ac)
            g_7d68ac->FUN_453c40();
        g_7d68d2 = 1;
        FUN_4035f0()->FUN_444b20(1, 1, 1);
        FUN_450230(7);
        FUN_43f8c0(0x22);
        FUN_4409c0();
    }
    return 2;
}
KEEP_METHOD(int, Screen_m3ce, FUN_4ebb70, ())

int Screen_m3ce::FUN_4eb410()
{
    FUN_48d600();
    if (v5(1))
        return 0;
    if (g_659930.FUN_56ee70() == 2)
    {
        if (FUN_4035f0()->f218 == 3)
            return 2;
        if (FUN_4035f0()->f218 != 2)
            return 2;
        if (g_7d68ac && g_7d68ac->b5)
        {
            if (g_7d68b0)
                g_7d68b0->FUN_453c40();
            g_7d68ac->FUN_453c40();
            g_830bec.FUN_490530(0);
            g_7d68ac->FUN_454200();
            g_7d68ac->v6();
            if (FUN_454240())
                return 2;
            FUN_4ebaf0();
            return 3;
        }
        if (g_7d68b0)
            g_7d68b0->FUN_453c40();
        if (g_7d68ac)
        {
            g_7d68ac->FUN_453c40();
            g_830bec.FUN_490530(0);
            g_7d68ac->FUN_454200();
            g_7d68ac->v6();
        }
        if (FUN_454240())
            return 2;
        g_7d68d2 = 0;
        FUN_4ebaf0();
        return 3;
    }
    if (g_659930.FUN_56ee70() == 1 && g_7d68ac && g_7d68ac->b5 && !g_7d68d2)
    {
        if (g_7d68b0)
            g_7d68b0->FUN_453c40();
        if (g_7d68ac)
            g_7d68ac->FUN_453c40();
        g_7d68d2 = 1;
        FUN_4035f0()->FUN_444b20(1, 1, 1);
        FUN_450230(7);
        FUN_43f8c0(0x22);
        FUN_4409c0();
    }
    return 2;
}
KEEP_METHOD(int, Screen_m3ce, FUN_4eb410, ())
