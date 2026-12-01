// Game functions of the m7 share (thirteenth batch).
#include "matching.h"

struct Board_m7m
{
    void FUN_51cb70(int, int);
};

struct Row_m7m
{
    int ready;
    char pad[0x1448];
};

extern char g_7d68bc;

// ---------------------------------------------------------------- 4cfe10

extern int g_691534;

struct Menu_4cfe10
{
    char pad0[0x34];
    char sel;
    char pad35[0x3dc - 0x35];
    Board_m7m board;
    char pad3dd[0x134b4 - 0x3dd];
    Row_m7m rows[14];
    char pad[0x264f8 - 0x134b4 - 14 * 0x144c];
    char f264f8;
    char state;
    char pad264fa[0x26a28 - 0x264fa];
    int mode;
    char pad26a2c[0x27280 - 0x26a2c];
    int top;

    void FUN_4cfe10(char f, char a, int b, int c, int d);
};

// NONMATCHING: 0.84: block order of the shared clear path and the per-path reloads of c and sel differ (EXE: a-path head right after the first !a branch)
void Menu_4cfe10::FUN_4cfe10(char f, char a, int b, int c, int d)
{
    char done = 0;
    if (!a)
    {
        if (g_7d68bc)
            goto clear;
        if (state != 3 && state != 0)
            return;
        if (!sel)
            return;
        if (d == 1)
        {
            if (sel == 1)
            {
                c = 5;
                f264f8 = 1;
                done = 1;
            }
            else if (sel == 7)
            {
                c = 0;
                sel = 7;
                f264f8 = 2;
                done = 1;
            }
        }
        if (f && d == 1 && mode == 1)
            board.FUN_51cb70(b, b);
        if (done)
            goto finish;
        rows[c + b].ready = 1;
        g_691534 = c;
        top = b;
        return;
    }
    if (g_7d68bc && state != 3)
    {
    clear:
        sel = 0;
        f264f8 = 0;
        g_691534 = 5;
        return;
    }
    if (state != 3 && (state != 0 || g_7d68bc))
        return;
    if (!sel)
        return;
    if (d == 6)
    {
        int m = mode;
        if (m == 5 && c == 5)
        {
            c = 4;
            sel = 1;
        }
        if (m == 1 && c == 5)
        {
            c = 4;
            sel = 2;
        }
    }
    else if (d == 1)
    {
        int m = mode;
        if (m == 6)
        {
            b = 0;
            if (sel == 1)
                c = 5;
            else if (sel == 7)
            {
                c = 0;
                sel = 6;
            }
        }
        if (m == 1)
        {
            if (sel == 1)
            {
                c = 5;
                f264f8 = 1;
                done = 1;
            }
            else if (sel == 7)
            {
                c = 0;
                sel = 7;
                f264f8 = 2;
                done = 1;
            }
        }
        if (m == 5)
        {
            if (sel == 1)
                c = 4;
            else if (sel == 7)
            {
                c = 0;
                sel = 5;
            }
            b = 0;
        }
        if (m == 1)
            board.FUN_51cb70(b, b);
        if (done)
            goto finish;
    }
    rows[c + b].ready = 1;
finish:
    top = b;
    g_691534 = c;
}
KEEP_METHOD(void, Menu_4cfe10, FUN_4cfe10, (char, char, int, int, int))

// ---------------------------------------------------------------- 4d1d50

extern int g_691c3c;

struct Menu_4d1d50
{
    char pad0[0x34];
    char sel;
    char pad35[0x51c - 0x35];
    Board_m7m board;
    char pad51d[0x135f4 - 0x51d];
    Row_m7m rows[14];
    char pad[0x26638 - 0x135f4 - 14 * 0x144c];
    char f26638;
    char state;
    char pad2663a[0x26b68 - 0x2663a];
    int mode;
    char pad26b6c[0x273c0 - 0x26b6c];
    int top;

    void FUN_4d1d50(char f, char a, int b, int c, int d);
};

// NONMATCHING: 0.84: same code as FUN_4cfe10 on another menu
void Menu_4d1d50::FUN_4d1d50(char f, char a, int b, int c, int d)
{
    char done = 0;
    if (!a)
    {
        if (g_7d68bc)
            goto clear;
        if (state != 3 && state != 0)
            return;
        if (!sel)
            return;
        if (d == 1)
        {
            if (sel == 1)
            {
                c = 5;
                f26638 = 1;
                done = 1;
            }
            else if (sel == 7)
            {
                c = 0;
                sel = 7;
                f26638 = 2;
                done = 1;
            }
        }
        if (f && d == 1 && mode == 1)
            board.FUN_51cb70(b, b);
        if (done)
            goto finish;
        rows[c + b].ready = 1;
        g_691c3c = c;
        top = b;
        return;
    }
    if (g_7d68bc && state != 3)
    {
    clear:
        sel = 0;
        f26638 = 0;
        g_691c3c = 5;
        return;
    }
    if (state != 3 && (state != 0 || g_7d68bc))
        return;
    if (!sel)
        return;
    if (d == 6)
    {
        int m = mode;
        if (m == 5 && c == 5)
        {
            c = 4;
            sel = 1;
        }
        if (m == 1 && c == 5)
        {
            c = 4;
            sel = 2;
        }
    }
    else if (d == 1)
    {
        int m = mode;
        if (m == 6)
        {
            b = 0;
            if (sel == 1)
                c = 5;
            else if (sel == 7)
            {
                c = 0;
                sel = 6;
            }
        }
        if (m == 1)
        {
            if (sel == 1)
            {
                c = 5;
                f26638 = 1;
                done = 1;
            }
            else if (sel == 7)
            {
                c = 0;
                sel = 7;
                f26638 = 2;
                done = 1;
            }
        }
        if (m == 5)
        {
            if (sel == 1)
                c = 4;
            else if (sel == 7)
            {
                c = 0;
                sel = 5;
            }
            b = 0;
        }
        if (m == 1)
            board.FUN_51cb70(b, b);
        if (done)
            goto finish;
    }
    rows[c + b].ready = 1;
finish:
    top = b;
    g_691c3c = c;
}
KEEP_METHOD(void, Menu_4d1d50, FUN_4d1d50, (char, char, int, int, int))

// ---------------------------------------------------------------- 4c6cb0

struct Anim_4c6cb0
{
    void FUN_4659f0();
    int FUN_4652e0();
    void FUN_465250();
    void FUN_465860(int, int, int, int, int, int, int, float, float, float, int);
    void FUN_465970();
};

struct Scr_4c6cb0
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
    virtual void leave();

    char pad4[0x34];
    Anim_4c6cb0 anim;
    char pad39[0xa8c - 0x39];
    char hasResult;
    char pada8d[3];
    int result;
    char pada94[0x21f8 - 0xa94];
    int phase;

    int FUN_4c6b40(int);
    int FUN_4c6540(int);
    void FUN_4c6440();
    void FUN_4c6610();
    int FUN_4c6cb0();
};

int Scr_4c6cb0::FUN_4c6cb0()
{
    anim.FUN_4659f0();
    int r = poll(1);
    switch (phase)
    {
    case 0:
        if (anim.FUN_4652e0())
        {
            phase = 1;
            anim.FUN_465250();
            anim.FUN_465860(0x440001, 0x17, 0x17, 0, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
            anim.FUN_465970();
        }
        return 0;
    case 1:
        leave();
        return FUN_4c6b40(r);
    case 3:
        leave();
        return FUN_4c6540(r);
    case 2:
        FUN_4c6440();
        return 0;
    case 4:
        FUN_4c6610();
        return 0;
    case 5:
        if (anim.FUN_4652e0())
        {
            phase = 6;
            return 0;
        }
        return 0;
    }
    if (hasResult)
    {
        int v = result;
        hasResult = 0;
        return v;
    }
    return 0;
}
KEEP_METHOD(int, Scr_4c6cb0, FUN_4c6cb0, ())

// ---------------------------------------------------------------- 521c00

#include <new>

struct C_m7_5ea328
{
    virtual ~C_m7_5ea328()
    {
    }
};

void matching_init_m7_5ea328(void *p)
{
    new (p) C_m7_5ea328;
}
