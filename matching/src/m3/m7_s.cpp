// Game functions of the m7 share (nineteenth batch: lobby).
#include "matching.h"

const char *FUN_465eb0(int);
void FUN_4249f0(int);

// ---------------------------------------------------------------- 4c7770

struct Game_4c7770
{
    void FUN_442f20(int, int);
    void FUN_440ea0(int, int, int, int, int, int, int, int);
    void FUN_4459f0(int);
};

Game_4c7770 *FUN_4035f0();

struct Anim_4c7770
{
    void FUN_4659f0();
    int FUN_4652e0();
};

struct Net_4c7770
{
    char pad0[5];
    char host;
    char pad6;
    char ready;
    char pad8[0xc];
    int players;
};

struct Names_4c7770
{
    void FUN_48f960();
};

extern Net_4c7770 *g_7d68ac_l4c7770;
Net_4c7770 **g_7d68ac_l4c7770_addr_m7_s = &g_7d68ac_l4c7770;
extern int g_659940;
extern Names_4c7770 g_659930_n4c7770;
extern const char g_65a7b8[];
void FUN_4ee930();
void FUN_48ee80(void *, const char *);
void FUN_492690(int, const char *, int, int);

struct Lobby_4c7770
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int poll(int);
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();

    int next;
    char pad8[0x30];
    Anim_4c7770 anim;
    char pad39[0x570 - 0x39];
    char f570;
    char pad571[3];
    int f574;
    char pad578[0x58f - 0x578];
    char f58f;
    char pad590[0x9ec - 0x590];
    Anim_4c7770 anim2;
    char pad9ed[0xa8c - 0x9ed];
    char hasResult;
    char pada8d[3];
    int result;
    char pada94[0x1a84 - 0xa94];
    int sel;
    char title[0x31c4 - 0x1a88];
    char f31c4;
    char f31c5;

    int FUN_4c74c0();
    void FUN_4c7570(int);
    void FUN_4c7670();
    void FUN_4ede00();
    void FUN_4ede10();
    int FUN_4c7770();
};

int Lobby_4c7770::FUN_4c7770()
{
    FUN_4035f0()->FUN_442f20(1, 0);
    FUN_4035f0()->FUN_440ea0(4, 0x295, 0x8000, 0x297, -1, -1, 8, 0x296);
    anim.FUN_4659f0();
    anim2.FUN_4659f0();
    if (!anim.FUN_4652e0())
        return 0;
    if (hasResult)
    {
        int v = result;
        hasResult = 0;
        return v;
    }
    FUN_48ee80(title, g_65a7b8);
    if (g_7d68ac_l4c7770)
    {
        if (g_7d68ac_l4c7770->host)
        {
            v9();
            FUN_4ee930();
        }
        if (g_7d68ac_l4c7770 && sel >= g_7d68ac_l4c7770->players)
        {
            sel = g_7d68ac_l4c7770->players - 1;
            g_659940 = g_7d68ac_l4c7770->players - 1;
        }
    }
    if (f31c4)
    {
        FUN_4c7670();
        return 0;
    }
    if (f31c5)
    {
        f31c5 = 0;
        if (g_7d68ac_l4c7770 && g_7d68ac_l4c7770->players < 2)
            goto leave;
    }
    switch (poll(1))
    {
    case 0:
        if (f570)
        {
        switch (f574)
        {
        case 0:
            if (g_7d68ac_l4c7770 && g_7d68ac_l4c7770->ready)
            {
                next = 0x19;
                result = 4;
                break;
            }
            goto back;
        case 1:
            next = 0x11;
            return 4;
        case 2:
            if (g_7d68ac_l4c7770 && g_7d68ac_l4c7770->ready)
            {
                g_659930_n4c7770.FUN_48f960();
                result = 0;
                return 0;
            }
        back:
            next = 0x53;
            result = 2;
            break;
        case 3:
            if (!g_7d68ac_l4c7770)
                break;
            if (!g_7d68ac_l4c7770->ready || g_7d68ac_l4c7770->players <= 1)
                goto leave;
            if (FUN_4c74c0())
                break;
            next = 0x13;
            f31c5 = 1;
            return 4;
        }
        if (result == 4)
            return 4;
        if (g_7d68ac_l4c7770->players > 1)
            v10();
        return 0;
    leave:
        FUN_4c7570(0);
        return 0;
        }
        g_659940 = sel;
        next = 0x22;
        result = 4;
        hasResult = 1;
        return 0;
    case 1:
    {
        const char *s = FUN_465eb0(0x429);
        FUN_492690(0xe, s, -1, 10);
    }
        FUN_4035f0()->FUN_4459f0(0);
        return 0;
    case 2:
        if (f570)
        {
            f570 = 0;
            f58f = 1;
            FUN_4249f0(1);
            return 0;
        }
        v7();
        return 0;
    case 4:
        if (f570)
            return 0;
        if (!g_7d68ac_l4c7770)
            return 0;
        if (sel == g_7d68ac_l4c7770->players - 1)
        {
            f570 = 1;
            f58f = 0;
            FUN_4249f0(1);
            return 0;
        }
        v6();
        return 0;
    case 3:
        if (f570)
            FUN_4ede10();
        return 0;
    case 5:
        if (f570)
            FUN_4ede00();
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Lobby_4c7770, FUN_4c7770, ())

// ---------------------------------------------------------------- 50b780

#include <stdio.h>
#include <string.h>

void *FUN_4239c0(const char *, const char *);
void FUN_423f40(const void *, int, int, void *);
void FUN_423bd0(void *);

struct Name_50b780
{
    char s[16];
};

struct Pt_50b780
{
    float speed;
    float pos;
};

extern const Name_50b780 g_5e5bf0;
extern const char g_5e5a10[];
extern const char g_5e5a0c[];
extern const char g_5e59d4[];
extern const char g_5e5bdc[];
extern const char g_5e59a8[];
extern const char g_5e5bbc[];
extern const char g_5e5ba8[];
extern const char g_5e5b90[];
extern const char g_5e5914[];
extern const char g_5e5b7c[];
extern const char g_5e5b60[];
extern const char g_5e5908[];
extern Pt_50b780 g_856948[];

__forceinline void put_50b780(void *f, const char *s)
{
    FUN_423f40(s, strlen(s), 1, f);
}

struct Line_50b780
{
    char pad[0x10];
    int count;

    void FUN_50b780();
};

void Line_50b780::FUN_50b780()
{
    Name_50b780 name = g_5e5bf0;
    char buf[0x200];
    char path[0x50];
    sprintf(path, g_5e5a10, name.s);
    void *f = FUN_4239c0(path, g_5e5a0c);
    if (!f)
        return;
    sprintf(buf, g_5e59d4);
    put_50b780(f, buf);
    sprintf(buf, g_5e5bdc);
    put_50b780(f, buf);
    sprintf(buf, g_5e59d4);
    put_50b780(f, buf);
    sprintf(buf, g_5e59a8, name.s);
    put_50b780(f, buf);
    for (int i = 0; i < count; i++)
    {
        sprintf(buf, g_5e5bbc);
        put_50b780(f, buf);
        sprintf(buf, g_5e5ba8, (double)g_856948[i].speed);
        put_50b780(f, buf);
        sprintf(buf, g_5e5b90, (double)g_856948[i].pos);
        put_50b780(f, buf);
        sprintf(buf, g_5e5914);
        put_50b780(f, buf);
    }
    sprintf(buf, g_5e5bbc);
    put_50b780(f, buf);
    sprintf(buf, g_5e5b7c);
    put_50b780(f, buf);
    sprintf(buf, g_5e5b60);
    put_50b780(f, buf);
    sprintf(buf, g_5e5914);
    put_50b780(f, buf);
    sprintf(buf, g_5e5908);
    put_50b780(f, buf);
    FUN_423bd0(f);
}
KEEP_METHOD(void, Line_50b780, FUN_50b780, ())
