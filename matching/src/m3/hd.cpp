// Game functions of the m3 share (online setup screen input).
#include "matching.h"
#include <string.h>
#include <stdlib.h>

struct Pick_m3hd
{
    int FUN_4461c0();
    void FUN_4461e0(int);
    void FUN_446150();
    void FUN_446190();
    char data[0x14];
};

struct List_m3hd
{
    int sel;
    int count;

    int FUN_4ed7c0();
    int FUN_4ed810();
    void FUN_4ed250();
    void FUN_4ed2a0();
    void FUN_4ed8d0();
    void FUN_4f1ce0(int);
};

struct Text_m3hd
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    bool FUN_48cbb0();
};

struct Edit_m3hd
{
    virtual void v0();
    virtual void v1();
    virtual int v2();
};

struct Net_m3hd
{
    char FUN_48fea0(char *);
    void FUN_48f940();
};

struct Peer_m3hd
{
    char pad0[7];
    char ready;
};

struct State_m3hd
{
    void FUN_48f8e0();
};

extern Net_m3hd g_659930;
extern Peer_m3hd *g_7d68ac;
Peer_m3hd **g_7d68ac_addr_hd = &g_7d68ac;
extern Peer_m3hd g_98a650;
extern int g_7d68d8;
extern char g_84b3a0[];
extern char g_65a7b8[];
extern char g_6255d5[];
extern State_m3hd g_988ed8_s;
extern int g_988ed8;
extern int g_988edc;

void FUN_4249f0(int);

struct Scr_m3hd
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    char pad4[0x34 - 4];
    List_m3hd list;
    char pad3c[0x47 - 0x3c];
    char f47;
    char pad48[0x59c - 0x48];
    Pick_m3hd picks[12];
    char pad68c[0xd1c - 0x68c];
    char dirty;
    char padd1d[0xd20 - 0xd1d];
    Text_m3hd count;
    char padd24[0x1fe1 - 0xd24];
    char f1fe1;
    char f1fe2;
    char editing;
    Edit_m3hd edit;
    char pad1fe8[0x26f0 - 0x1fe8];
    char closed;
    int result;

    void FUN_4e63d0();
    void FUN_4e6620();
    void FUN_4e66c0();
    void FUN_4e6720(int);
    void FUN_4e6c80();
    void FUN_4e7130();
    int FUN_4e71f0();
};

int Scr_m3hd::FUN_4e71f0()
{
    int key;
    if (editing)
        key = v5(-1);
    else
        key = v5(1);
    count.v2();
    if (!count.FUN_48cbb0())
        return 0;
    if (closed)
        return result;
    FUN_4e7130();
    if (picks[3].FUN_4461c0() < picks[4].FUN_4461c0() - 1)
        picks[4].FUN_4461e0(picks[3].FUN_4461c0() + 1);
    if (editing)
    {
        FUN_4e6720(edit.v2());
        return 0;
    }
    switch (key)
    {
    case 0:
        if (f1fe2)
        {
            if (f1fe1)
            {
                if (g_7d68ac && g_7d68ac->ready)
                {
                    if (g_7d68ac == &g_98a650)
                    {
                        g_7d68d8 = 30;
                        if (strlen(g_84b3a0) && strcmp(g_84b3a0, g_65a7b8) && !g_659930.FUN_48fea0(g_84b3a0))
                        {
                            strncpy(g_84b3a0, g_6255d5, 0x10);
                            g_988ed8_s.FUN_48f8e0();
                            g_988ed8 = 2;
                            g_988edc = 14;
                            FUN_4e63d0();
                            return 0;
                        }
                    }
                    g_659930.FUN_48f940();
                }
                FUN_4e63d0();
                return 0;
            }
        }
        else if (f1fe1)
        {
            FUN_4e63d0();
            return 0;
        }
        if (list.sel == 2)
        {
            FUN_4e66c0();
            return 0;
        }
        f47 = 1;
        f1fe1 = 1;
        return 0;
    case 1:
        result = 2;
        FUN_4e63d0();
        return 0;
    case 2:
        if (f1fe2)
        {
            if (list.FUN_4ed7c0() > 0 && !f1fe1)
            {
                f47 = 0;
                list.FUN_4ed250();
                f1fe1 = 0;
            }
            else if (f1fe1)
            {
                f47 = 0;
                list.FUN_4f1ce0(list.count - 1);
                f1fe1 = 0;
                FUN_4249f0(1);
            }
            else
            {
                f47 = 1;
                f1fe1 = 1;
                FUN_4249f0(1);
            }
        }
        else
        {
            f47 = 1;
            f1fe1 = 1;
        }
        return 0;
    case 4:
        if (f1fe2)
        {
            if (list.FUN_4ed7c0() == list.FUN_4ed810() - 1 && !f1fe1)
            {
                f47 = 1;
                f1fe1 = 1;
                FUN_4249f0(1);
            }
            else if (f1fe1)
            {
                f47 = 0;
                list.FUN_4ed8d0();
                f1fe1 = 0;
                FUN_4249f0(1);
            }
            else
            {
                list.FUN_4ed2a0();
                f47 = 0;
            }
        }
        else
        {
            f47 = 1;
            f1fe1 = 1;
        }
        return 0;
    case 3:
        if (f1fe2 && !f1fe1)
        {
            picks[list.sel].FUN_446190();
            dirty = 1;
            if (list.sel == 6)
            {
                FUN_4e6620();
                return 0;
            }
            if (list.sel == 8)
            {
                FUN_4e6c80();
                return 0;
            }
            if (list.sel == 3)
            {
                if (picks[3].FUN_4461c0() < picks[4].FUN_4461c0() - 1)
                    picks[4].FUN_4461e0(picks[3].FUN_4461c0() + 1);
            }
        }
        break;
    case 5:
        if (f1fe2 && !f1fe1)
        {
            picks[list.sel].FUN_446150();
            dirty = 1;
            if (list.sel == 6)
            {
                FUN_4e6620();
                return 0;
            }
            if (list.sel == 8)
            {
                FUN_4e6c80();
                return 0;
            }
            if (list.sel == 4)
            {
                if (picks[3].FUN_4461c0() < picks[4].FUN_4461c0() - 1)
                    picks[3].FUN_4461e0(picks[4].FUN_4461c0() - 1);
            }
        }
        break;
    }
    return 0;
}
KEEP_METHOD(int, Scr_m3hd, FUN_4e71f0, ())

struct Item_m3hd
{
    int f0;
    char pad4[4];
    unsigned short state : 2;
    unsigned short rest8 : 14;
    unsigned char fa : 2;
    unsigned char fa2 : 6;
    char padb;
    int fc;
    char pad10[0x1d - 0x10];
    char car;
    unsigned char colour;
    char course;
    char trans;
    unsigned char b21;
    unsigned char b22;
    unsigned char b23;
    char b24;
    char b25;
    char b26;
    char b27;
};

struct Desc_m3hd
{
    int kind;
};

struct Slot_m3hd
{
    int f0;
    int f4;
    unsigned char colour;
    char pad9[3];
};

extern Desc_m3hd *g_5c91dc[];
extern Slot_m3hd *g_5c9204[];
extern unsigned char *g_5c8d00[];
extern int g_844948;
extern int g_844954;
struct Pair_m3hd
{
    signed char mode;
    signed char laps;
    signed char c;
    signed char d;
};
extern Pair_m3hd g_65a7a8;
extern unsigned char g_65a7a9;
extern signed char g_65a7a6;
extern signed char g_65a7a4;
extern signed char g_65a7aa;
extern signed char g_65a7ad;
extern signed char g_65a7af;
extern int g_84a9b0;
extern int g_84a9b4;
extern int g_84a9b8;
extern int g_84a9bc;
extern int g_84a9c0;
extern int g_84a9c4;
extern int g_84a9c8;
extern int g_84a9cc;
extern int g_84a9d0;
extern int g_84a9d4;
extern float g_84a9d8;
extern int g_84a9dc;
extern char g_84a9e0;
extern char g_6898c9;
extern unsigned char g_6898ca;
extern char g_6898cb;
extern char g_6898cc;
extern char g_6898cd;
extern unsigned char g_6898ce;
extern char g_6898cf;
extern char g_84a2cd;
extern char g_84a2ce;
extern char g_84a2cf;
extern int g_84a2d0;
extern int g_84a2d4;

int FUN_49b460();
void FUN_457a60();
unsigned char FUN_455ad0();
signed char FUN_4591f0(int);
signed char FUN_4591c0(int);
int FUN_455ae0(int);
void FUN_48b130(unsigned char);
void FUN_48b150(unsigned char);
void FUN_48b170(unsigned char);
void FUN_48b190(unsigned char);
void FUN_48b1b0(unsigned char);
void FUN_48b1d0(unsigned char);
void FUN_48b200(unsigned char);
void FUN_455660(int);
void FUN_43f940(int);
void FUN_4957d0();
void FUN_495a10(int);
unsigned char FUN_456d60();
int FUN_580f40();
void FUN_47ef20(int);
void FUN_4b6ee0(unsigned char);
void FUN_452ed0(short, short);
void FUN_452cd0(short, short);
void FUN_452d20(short, int);
int FUN_417f70();

// NONMATCHING: EXE keeps 3/5/-1 in ebx/edx/bl (no-/GL build gets these but then loses the unaliased store scheduling of 6898c9..84a2d4); rand table index not cross-jumped
void FUN_4c05f0(Item_m3hd *it)
{
    if (it->state == 3)
        return;
    it->state = 0;
    it->fa = 0;
    if (FUN_49b460())
    {
        FUN_457a60();
        FUN_48b130(FUN_4591f0(FUN_455ad0()));
        FUN_48b150(FUN_4591c0(FUN_455ad0()));
        FUN_48b170(FUN_455ae0(FUN_455ad0()));
        FUN_48b200(g_65a7a9 + 1);
        FUN_455660(g_65a7ad);
        Pair_m3hd v = g_65a7a8;
        switch (v.mode)
        {
        case 0:
            g_84a9c4 = 0;
            g_84a9b0 = v.laps;
            break;
        case 1:
            g_84a9c4 = 5;
            g_84a9b0 = v.laps;
            break;
        case 2:
            g_84a9c4 = 3;
            g_84a9b0 = v.laps;
            break;
        case 3:
            g_84a9c4 = 4;
            g_84a9b0 = v.laps;
            break;
        }
        switch (g_65a7a6)
        {
        case 0:
            g_84a9d0 = 0;
            break;
        case 2:
            g_84a9d0 = 2;
            break;
        case 3:
            g_84a9d0 = 3;
            break;
        case 1:
            g_84a9d0 = 1;
            break;
        case 4:
        case 5:
            g_84a9d0 = 6;
            break;
        }
        switch (g_65a7af)
        {
        case 0:
            g_84a9bc = 1;
            break;
        case 1:
            g_84a9bc = 0;
            break;
        }
        g_84a9b4 = 0;
        g_84a9b8 = 0;
        g_84a9c0 = g_65a7ad == 0;
        g_84a9d8 = 0.0f;
        switch (g_65a7aa)
        {
        case 1:
            g_84a9dc = 5;
            break;
        case 2:
            g_84a9dc = 10;
            break;
        case 0:
            g_84a9dc = 3;
            break;
        case 3:
            g_84a9dc = 3;
            break;
        default:
            g_84a9dc = 3;
            break;
        }
        g_84a9c8 = 0;
        g_84a9cc = 0;
        g_84a9d4 = 0;
        g_84a9e0 = g_65a7a4 == 0;
        FUN_43f940(4);
        FUN_4957d0();
        FUN_495a10((int)&g_84a9b0);
        return;
    }
    FUN_48b130(*(unsigned char *)g_5c91dc[it->car]);
    if (FUN_456d60() <= 1 && g_844948)
        it->colour = g_5c9204[it->car][g_844954].colour;
    int kind = g_5c91dc[it->car]->kind;
    if ((kind == 6 || kind == 5 || kind == 3 || kind == 9) && it->colour == 4)
        it->colour = 5;
    FUN_48b150(it->colour);
    FUN_48b170(it->b22);
    FUN_48b190(it->b23);
    FUN_48b1b0(it->b21);
    unsigned char *p;
    if (it->trans == 7)
        p = g_5c8d00[FUN_580f40() % 7];
    else if (it->trans == 15)
        p = g_5c8d00[FUN_580f40() % 7 + 8];
    else
        p = g_5c8d00[it->trans];
    FUN_48b1d0(*p);
    if (it->course == -1)
        it->course = 1;
    if (!it->course)
        FUN_47ef20(1);
    else
        FUN_47ef20(0);
    if (FUN_456d60() <= 1)
    {
        FUN_43f940(it->course);
        FUN_4b6ee0(it->course);
    }
    FUN_452ed0(it->course, it->b27);
    FUN_452cd0(it->course, it->b27);
    FUN_452d20(it->course, abs(FUN_417f70() - it->fc));
    g_6898ca = it->b22;
    g_6898c9 = it->car;
    g_6898cb = it->trans;
    g_6898cc = it->b24;
    g_6898cd = it->course;
    if (!it->course)
        g_6898cf = it->b23;
    else
        g_6898cf = -1;
    g_84a2cd = it->b25;
    g_84a2ce = it->b26;
    g_84a2cf = it->b27;
    g_6898ce = it->colour;
    g_84a2d0 = g_844954;
    g_84a2d4 = g_844948;
}
KEEP_FUNCTION(FUN_4c05f0)

struct Peer2_m3hd
{
    virtual void v0();
    virtual void v1(int);
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    bool FUN_453ca0();
    void FUN_453c40();
};

struct Game_m3hd
{
    bool FUN_4412f0();
    int FUN_442ef0();
    int FUN_443040();
    void FUN_444b20(int, int, int);
    int FUN_564c90();
};

struct Course_m3hd
{
    void FUN_4946e0();
};

struct Lobby_m3hd
{
    void FUN_435ff0();
};

extern Peer2_m3hd *g_7d68ac_hd;
Peer2_m3hd **g_7d68ac_hd_addr_hd = &g_7d68ac_hd;
extern Peer2_m3hd *g_7d68b0_hd;
extern char g_7d68d0;
extern char g_7d68d3;
extern int g_7d68cc;
extern int g_63aa6c;
extern char g_98a5f4;
extern Course_m3hd g_83612c;
extern Lobby_m3hd g_98a708;

Game_m3hd *FUN_4035f0();
bool FUN_454230();
void FUN_454220(int);

struct Menu_m3hd
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    int next;
    char pad8[0x34 - 8];
    char active;

    int FUN_4dcd60();
};

int Menu_m3hd::FUN_4dcd60()
{
    if ((!(g_7d68ac_hd && g_7d68ac_hd->FUN_453ca0() || g_7d68b0_hd && g_7d68b0_hd->FUN_453ca0()) || FUN_454230()) && !g_7d68d0)
    {
        FUN_454220(0);
        if (active)
        {
            if (g_7d68ac_hd)
                g_7d68ac_hd->v6();
            g_98a5f4 = 0;
        }
        switch (g_7d68d8)
        {
        case 15:
            next = 6;
            return 3;
        case 16:
            FUN_4035f0()->FUN_444b20(0, 0, 1);
            next = 8;
            return 2;
        case 17:
            FUN_4035f0()->FUN_444b20(0, 0, 1);
            next = 7;
            return 2;
        case 2:
            g_83612c.FUN_4946e0();
            return 2;
        case 5:
        case 14:
        case 25:
        case 28:
        case 29:
        case 30:
            return 2;
        case 6:
            g_63aa6c = 0;
            next = 0x16;
            return 4;
        case 7:
            g_63aa6c = 1;
            next = 0x16;
            return 4;
        case 8:
            g_63aa6c = 2;
            next = 0x16;
            return 4;
        case 9:
        case 13:
            next = 0;
            return 1;
        default:
            next = FUN_4035f0()->FUN_442ef0();
            return 3;
        }
    }
    if (v5(1))
        return 0;
    active = 1;
    if (g_7d68d8 != 2)
    {
        if ((FUN_4035f0()->FUN_4412f0() || FUN_4035f0()->FUN_442ef0() == 0x2c) && g_7d68d3 && g_7d68d8 != 31)
        {
            g_7d68d3 = 0;
            g_7d68d8 = 25;
            active = 0;
        }
        else
        {
            if (g_7d68cc == 9)
            {
                active = 0;
                if (g_7d68ac_hd)
                    g_7d68ac_hd->v1(0);
            }
            if (g_7d68d3 && g_7d68d8 != 31)
            {
                g_7d68d3 = 0;
                g_7d68d8 = 25;
                active = 0;
            }
            else if (g_7d68d8 == 30)
                active = 0;
            else if (g_7d68d8 == 31)
            {
                if (FUN_4035f0()->FUN_443040() == 13 || FUN_4035f0()->FUN_443040() == 12 || FUN_4035f0()->FUN_443040() == 11 ||
                    FUN_4035f0()->FUN_443040() == 21 || FUN_4035f0()->FUN_443040() == 7)
                    next = 6;
                else
                    next = FUN_4035f0()->FUN_443040();
            }
            else if (g_7d68d8 == 28 || g_7d68d8 == 29)
            {
                active = 0;
                g_98a708.FUN_435ff0();
            }
            else if (FUN_4035f0()->FUN_443040() == 1)
                g_7d68d8 = 14;
            else if (FUN_4035f0()->FUN_443040() == 13 || FUN_4035f0()->FUN_443040() == 12 || FUN_4035f0()->FUN_443040() == 11 ||
                     FUN_4035f0()->FUN_443040() == 21)
                g_7d68d8 = (FUN_4035f0()->FUN_564c90() != 0) + 16;
            else if (FUN_4035f0()->FUN_443040() == 0)
                g_7d68d8 = 6;
            else if (FUN_4035f0()->FUN_443040() == 6)
                g_7d68d8 = 7;
            else if (FUN_4035f0()->FUN_443040() == 8)
                g_7d68d8 = 16;
            else if (FUN_4035f0()->FUN_443040() == 7)
                g_7d68d8 = 17;
        }
    }
    if (g_7d68d0)
        g_7d68d0 = 0;
    FUN_454220(1);
    if (active)
    {
        if (g_7d68b0_hd && !g_7d68ac_hd)
            g_7d68b0_hd->FUN_453c40();
        if (g_7d68ac_hd)
            g_7d68ac_hd->v1(0);
    }
    return 0;
}
KEEP_METHOD(int, Menu_m3hd, FUN_4dcd60, ())
