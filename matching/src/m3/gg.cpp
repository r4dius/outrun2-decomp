// flags: /O2 /Ob1 /Gy /arch:SSE
#include "matching.h"

struct Scroll_51bc40
{
    char pad0[0xe0];
    float x;
    float y;
    float z;
    float to_x;
    float to_y;
    float rate;
    float step_x;
    float step_y;
    float f100;
    char pad104[4];
    int active;

    void FUN_51bc40(float tx, float ty, float time);
};

// NONMATCHING: SSE register numbering differs (EXE: zero in xmm3, time in xmm4, 1.0 in xmm2)
void Scroll_51bc40::FUN_51bc40(float tx, float ty, float time)
{
    to_x = tx;
    active = 1;
    f100 = 0.0f;
    to_y = ty;
    if (time == 0.0f)
    {
        step_y = 0.0f;
        x = tx;
        y = ty;
        z = 0.0f;
        rate = 0.0f;
        step_x = 0.0f;
    }
    else
    {
        float inv = 1.0f;
        rate = 1.0f;
        inv = inv / time;
        step_x = (tx - x) * inv;
        step_y = (ty - y) * inv;
    }
}

KEEP_METHOD(void, Scroll_51bc40, FUN_51bc40, (float, float, float))

struct Entry_m3gg
{
    void *fn;
    int lo;
    int hi;
    void *fn2;
    int c;
    int d;
};

struct Obj_4474e0
{
    bool FUN_4474e0(int bit);
};

struct List_m3gg
{
    void FUN_48c3f0();
    void FUN_48c170(int, unsigned char);
    void FUN_48c290(int, unsigned char, unsigned char);
};

struct Sprite_m3gg
{
    void FUN_465250();
    void FUN_4659f0();
    void FUN_465860(void *, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
};

struct Scroll_m3gg
{
    char pad0[0xb4];
    int sel;

    void FUN_51bba0();
    void FUN_51bb10();
    bool FUN_51bc30();
    void FUN_51be30();
    void FUN_51b7b0(Entry_m3gg *, int, int);
    void FUN_51bd00(int, int, int);
    void FUN_51bdb0(int);
    void FUN_51bc40(float, float, float);
};

struct Game_m3gg
{
    void FUN_440ea0(int, int, int, int, int, int, int, int);
    void FUN_442f20(char, char);
};

struct Shop_m3gg
{
    void FUN_48c3f0();
};

struct Dialog_m3gg
{
    virtual void f0();
    virtual void f1();
    virtual void open();
    virtual void f3();
    virtual void close();
};

struct Input_m3gg
{
    int f0;
    int f4;
    unsigned int buttons;
};

struct Menu_4c9010
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int poll(int);
    int state;
    char pad8[0x34 - 8];
    List_m3gg list;
    char pad35[0xc8 - 0x35];
    Scroll_m3gg scroll;
    char pad180[0x1e0 - 0x180];
    Dialog_m3gg dialog;
    char pad1e4[0x1530 - 0x1e4];
    Sprite_m3gg sprite;
    char pad1531[0x15d0 - 0x1531];
    char busy;
    char held;
    char pad15d2[2];
    Sprite_m3gg lock;

    char FUN_4c9010();
    int FUN_4c9290();
    void Input();
};

extern char g_84b0ea;
extern char g_84b0e9;
extern char g_84b0e8;
extern Entry_m3gg g_84af80[15];
extern Entry_m3gg g_84ae18[15];
extern short g_68ea88[];
extern short g_68eac8[];
extern char g_68eca8[];
extern Obj_4474e0 g_7c23e0;
extern char g_4400c1[];
extern char g_4400db[];
void FUN_4400c0();
Game_m3gg *FUN_4035f0();
Input_m3gg *FUN_407930();
unsigned int FUN_4536c0(unsigned int bits);
char FUN_4c8f90(int);
void FUN_4249f0(int);
void FUN_48b130(unsigned char);
void FUN_48b150(unsigned char);
void FUN_48b190(int);
void FUN_4c50d0();
void FUN_4c50f0(int);
void FUN_4c5100(float);
extern unsigned int g_68ea10[];
extern char g_440047[];

static __forceinline unsigned char Owned_m3gg(int idx)
{
    if (idx == 1 || idx == 0)
        return 1;
    return g_7c23e0.FUN_4474e0(g_68ea88[idx]);
}

char Menu_4c9010::FUN_4c9010()
{
    if (!g_84b0ea)
    {
        state = 0x53;
        busy = 0;
        int i = 0;
        for (int v = 20; v < 320; v += 20, i++)
        {
            g_84af80[i].fn = FUN_4400c0;
            g_84af80[i].lo = v - 20;
            g_84af80[i].hi = v;
            g_84af80[i].fn2 = FUN_4400c0;
            g_84af80[i].c = v;
            g_84af80[i].d = v;
            g_84ae18[i].fn = g_4400c1;
            g_84ae18[i].lo = v - 20;
            g_84ae18[i].hi = v;
            g_84ae18[i].fn2 = g_4400c1;
            g_84ae18[i].c = v;
            g_84ae18[i].d = v;
        }
        int idx;
        if (g_84b0e9)
        {
            scroll.FUN_51b7b0(g_84ae18, 0, 30);
            idx = g_84b0e8 + 15;
        }
        else
        {
            scroll.FUN_51b7b0(g_84af80, 0, 30);
            idx = g_84b0e8;
        }
        scroll.FUN_51bd00(0, 0, 0);
        scroll.FUN_51bc40(1.0f, 1.0f, 0.0f);
        scroll.FUN_51bdb0(g_84b0e8);
        if (idx == 1 || idx == 0 || g_7c23e0.FUN_4474e0(g_68ea88[idx]))
        {
            int v = g_68eac8[idx * 8 + g_68eca8[idx]];
            if (v == -2 || (v != -1 && !g_7c23e0.FUN_4474e0(v)))
            {
                int j;
                for (j = 0; j < 8; j++)
                {
                    int w = g_68eac8[idx * 8 + j];
                    if (w != -2 && (w == -1 || g_7c23e0.FUN_4474e0(w)))
                        break;
                }
                if (j == 8)
                    j = 0;
                g_68eca8[idx] = (char)j;
            }
        }
        list.FUN_48c170(idx, Owned_m3gg(idx));
        list.FUN_48c290(idx, g_68eca8[idx] + 1, Owned_m3gg(idx));
        FUN_4035f0()->FUN_440ea0(4, 0x295, 0x10, 0x29b, -1, -1, 8, 0x296);
        sprite.FUN_465860(g_4400db, 0, 0, 4, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
        sprite.FUN_465970();
    }
    g_84b0ea = 1;
    return 1;
}

KEEP_METHOD(char, Menu_4c9010, FUN_4c9010, ())

static __forceinline void Refresh_m3gg(Menu_4c9010 *m, int k)
{
    m->list.FUN_48c290(k, g_68eca8[k] + 1, FUN_4c8f90(k));
    m->sprite.FUN_465250();
    m->sprite.FUN_465860(g_4400db, 0, 0, 4, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    m->sprite.FUN_465970();
}

__forceinline void Menu_4c9010::Input()
{
    if (FUN_407930()->buttons & 0x2000)
    {
        int idx;
        scroll.FUN_51bc30();
        g_84b0e9 = 1 - g_84b0e9;
        sprite.FUN_465250();
        if (g_84b0e9)
        {
            scroll.FUN_51b7b0(g_84ae18, 0, 30);
            idx = g_84b0e8 + 15;
        }
        else
        {
            scroll.FUN_51b7b0(g_84af80, 0, 30);
            idx = g_84b0e8;
        }
        scroll.FUN_51bd00(0, 0, 0);
        scroll.FUN_51bc40(1.0f, 1.0f, 0.0f);
        scroll.FUN_51bdb0(g_84b0e8);
        list.FUN_48c290(idx, g_68eca8[idx] + 1, Owned_m3gg(idx));
        sprite.FUN_465860(g_4400db, 0, 0, 4, 0, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
        sprite.FUN_465970();
    }
    int k;
    if (FUN_4536c0(0x10))
    {
        if (!held)
        {
            held = 1;
            k = g_84b0e9 * 15 + g_84b0e8;
            if (FUN_4c8f90(k))
            {
                int old = g_68eca8[k];
                for (g_68eca8[k]++; g_68eca8[k] != old; g_68eca8[k]++)
                {
                    if (g_68eca8[k] >= 8)
                        g_68eca8[k] = 0;
                    int v = g_68eac8[k * 8 + g_68eca8[k]];
                    if (v != -2 && (v == -1 || g_7c23e0.FUN_4474e0(v)))
                        break;
                }
                if (g_68eca8[k] != old)
                    list.FUN_48c290(k, g_68eca8[k] + 1, FUN_4c8f90(k));
            }
        }
    }
    else
        held = 0;
}

int Menu_4c9010::FUN_4c9290()
{
    list.FUN_48c3f0();
    FUN_4c50d0();
    FUN_4c50f0(0);
    FUN_4c5100(1.0f);
    FUN_4035f0()->FUN_442f20(0, 0);
    if (busy)
    {
        dialog.open();
        poll(1);
        int r = poll(1);
        if (r >= 0 && r <= 1)
        {
            dialog.close();
            busy = 0;
        }
    }
    else
    {
        int k;
        switch (poll(0))
        {
        case 0:
            if (!FUN_4c8f90(g_84b0e9 * 15 + g_84b0e8))
            {
                FUN_4249f0(3);
                return 0;
            }
            state = 0x10;
            k = g_84b0e9 * 15 + g_84b0e8;
            FUN_48b130((unsigned char)g_68ea10[k]);
            if (g_84b0e9)
                FUN_48b190(1);
            else
                FUN_48b190(0);
            FUN_48b150(g_68eca8[k] + 1);
            FUN_4249f0(0x40);
            return 4;
        case 1:
            return 2;
        case 3:
        {
            int old = scroll.sel;
            scroll.FUN_51bba0();
            if (old != scroll.sel)
            {
                g_84b0e8 = (char)scroll.sel;
                k = g_84b0e9 * 15 + g_84b0e8;
                Refresh_m3gg(this, k);
            }
            break;
        }
        case 5:
        {
            int old = scroll.sel;
            scroll.FUN_51bb10();
            if (old != scroll.sel)
            {
                g_84b0e8 = (char)scroll.sel;
                k = g_84b0e9 * 15 + g_84b0e8;
                Refresh_m3gg(this, k);
            }
            break;
        }
        }
        Input();
    }
    scroll.FUN_51be30();
    lock.FUN_4659f0();
    int idx = g_84b0e9 * 15 + scroll.sel;
    if (idx == 1 || idx == 0 || g_7c23e0.FUN_4474e0(g_68ea88[idx]))
        lock.FUN_465250();
    else
    {
        lock.FUN_465860(g_440047, 5, 5, 5, 1, -275.0f, -24.0f, 1.0f, 1.0f, 1.0f, 0);
        lock.FUN_465970();
    }
    return 0;
}

KEEP_METHOD(int, Menu_4c9010, FUN_4c9290, ())
