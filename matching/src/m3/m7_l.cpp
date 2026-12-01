// Game functions of the m7 share (twelfth batch).
#include "matching.h"

// ---------------------------------------------------------------- 4bf570

unsigned char FUN_456d60();
int FUN_455bf0(int);
int FUN_455b60(int);
unsigned char FUN_455b00(int);
void FUN_429530(int, float, float, int, int);

// NONMATCHING: 0.72: block layout of the three all-of loops (EXE puts the clear-flag blocks right after each loop and the failure path of the first loop at the end); inline helpers do not reproduce it
void FUN_4bf570()
{
    int a = 1;
    int b = a;
    int i;
    for (i = 0; i < FUN_456d60(); i++)
    {
        if (!FUN_455bf0(i))
            goto other;
    }
    for (i = 0; i < FUN_456d60(); i++)
    {
        if (!FUN_455b60(i))
        {
            a = 0;
            break;
        }
    }
    for (i = 0; i < FUN_456d60(); i++)
    {
        if (!FUN_455b60(i))
        {
            b = 0;
            break;
        }
    }
    if (a)
    {
        for (i = 0; i < FUN_456d60(); i++)
        {
            int n = FUN_455b00(i);
            FUN_429530(0x2c00e1, 8.0f, (float)n * 24.0f + 93.0f, 5, n);
        }
    }
    if (b)
    {
        for (i = 0; i < FUN_456d60(); i++)
        {
            int n = FUN_455b00(i);
            FUN_429530(0x2c00e0, 8.0f, (float)n * 24.0f + 81.0f, 5, n);
        }
    }
    return;
other:
    for (i = 0; i < FUN_456d60(); i++)
    {
        if (FUN_455b60(i))
        {
            int n = FUN_455b00(i);
            FUN_429530(0x2c00e0, 8.0f, (float)n * 24.0f + 81.0f, 5, n);
        }
    }
    for (i = 0; i < FUN_456d60(); i++)
    {
        if (FUN_455b60(i))
        {
            int n = FUN_455b00(i);
            FUN_429530(0x2c00e1, 8.0f, (float)n * 24.0f + 93.0f, 5, n);
        }
    }
}
KEEP_FUNCTION(FUN_4bf570)

// ---------------------------------------------------------------- 4bc390

struct Car_4bc390
{
    char pad0[0x10];
    unsigned char course;
    char pad11;
    char racing;
};

struct Rec_4bc390
{
    Car_4bc390 *car;
    char pad[0x38];
};

struct Hud_4bc390
{
    int f0;
    int lap;
    short f8;
    short fa;
    float progress;
    int f10;
    int course;
    int course2;
    int f1c;
    int a[15];
    int b[15];
    int f98;
    int f9c;
    int fa0;
    int fa4;
    int fa8;
    int fac;
    int fb0;
    int fb4;
    char padb8[8];
    int fc0;
    char padc4[4];
    int fc8;
    char padcc[4];
    int fd0;
    char padd4[4];
    int fd8;
    char paddc[0x25c - 0xdc];
    float f25c;
    float f260;
    float f264;
    float f268;
    float f26c;
    float f270;
    float f274;
};

extern Rec_4bc390 g_799d18_r4[];
extern unsigned char g_79fb48[];
extern Hud_4bc390 g_842c18[];
extern int g_844890;
extern int g_8447a8;
extern int g_8446cc;
extern float g_84470c;
extern int g_844704;
extern int g_842a9c;
unsigned char FUN_45a2b0(int);

void FUN_4bc390()
{
    Car_4bc390 *cars[6];
    cars[0] = g_799d18_r4[0].car;
    cars[1] = g_799d18_r4[1].car;
    cars[2] = g_799d18_r4[2].car;
    cars[3] = g_799d18_r4[3].car;
    cars[4] = g_799d18_r4[4].car;
    cars[5] = g_799d18_r4[5].car;
    int mask = 1;
    if ((g_79fb48[9] & 3) == 2 && cars[1]->racing)
        mask = 3;
    if ((g_79fb48[10] & 3) == 2 && cars[2]->racing)
        mask |= 4;
    if ((g_79fb48[11] & 3) == 2 && cars[3]->racing)
        mask |= 8;
    if ((g_79fb48[12] & 3) == 2 && cars[4]->racing)
        mask |= 0x10;
    if ((g_79fb48[13] & 3) == 2 && cars[5]->racing)
        mask |= 0x20;
    int i = 0;
    int m = (short)mask;
    for (; i < 10; i++)
    {
        if (!(m & (1 << i)))
            continue;
        Car_4bc390 *c = cars[i];
        g_842c18[i].f0 = 0;
        g_842c18[i].lap = 0;
        g_842c18[i].f8 = 0;
        g_842c18[i].fa = 0;
        g_842c18[i].progress = 0.0f;
        g_842c18[i].f10 = 0;
        g_842c18[i].course = FUN_45a2b0(c->course);
        g_842c18[i].course2 = FUN_45a2b0(c->course);
        g_842c18[i].f1c = 0;
        for (int k = 0; k < 15; k++)
        {
            g_842c18[i].a[k] = 0;
            g_842c18[i].b[k] = -1;
        }
        g_842c18[i].f25c = 0.0f;
        g_842c18[i].f260 = 0.0f;
        g_842c18[i].f264 = 0.0f;
        g_842c18[i].f268 = 0.0f;
        g_842c18[i].f270 = 0.0f;
        g_842c18[i].f26c = 0.0f;
        g_842c18[i].f98 = 0;
        g_842c18[i].f9c = 0;
        g_842c18[i].fa0 = -1;
        g_842c18[i].fa4 = 0;
        g_842c18[i].fa8 = 0;
        g_842c18[i].fac = 0;
        g_842c18[i].fb0 = -1;
        g_842c18[i].fb4 = 0;
        g_842c18[i].fc0 = 0;
        g_842c18[i].fc8 = 0;
        g_842c18[i].fd0 = 0;
        g_842c18[i].fd8 = 0;
        g_842c18[i].f274 = -45.0f;
    }
    g_844890 = 0;
    g_8447a8 = -1;
    g_8446cc = -1;
    g_84470c = 200.0f;
    g_844704 = -1;
    g_842a9c = -1;
}
KEEP_FUNCTION(FUN_4bc390)

// ---------------------------------------------------------------- 4d8c50

struct Game_4d8c50
{
    char pad[0x218];
    int f218;
};

struct Cfg_4d8c50
{
    int FUN_55a930();
};

Game_4d8c50 *FUN_4035f0();
void FUN_46c270();
extern Cfg_4d8c50 g_7f9460;

struct Box_4d8c50
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
};

struct Quad_4d7fb0
{
    int v[4];
};

struct Peer_4d7fb0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6(int a, int b, int c);
    virtual void v7();
    virtual void v8(int a, int b);
    virtual void v9(int a, int b);
    virtual void v10();
    virtual int v11(int a);
    virtual void v12(int a);
    virtual void v13(int a);
    virtual int v14();
    virtual int v15();
    virtual int v16(int a);
    virtual int v17(void *a);
    char pad4[0x3c - 4];
    Quad_4d7fb0 q;
    char pad4c[0x170 - 0x4c];
    char name[4];
};

struct Pad_4d7fb0
{
    bool FUN_4037e0(int);
};

struct Label_4d7fb0
{
    float FUN_48cae0(int);
};

struct Text_4d7fb0
{
    void FUN_446340(char *, int, int, int, float);
    void FUN_4c5440();
};

struct List_4d7fb0
{
    int cur;
    void FUN_4ed250();
    void FUN_4ed2a0();
};

struct Row_4d7fb0
{
    void FUN_4d5b40(Quad_4d7fb0 q, int a);
    char pad[0xb0];
};

extern int g_692c98;
extern Peer_4d7fb0 *g_8606d4[];
extern Pad_4d7fb0 *g_8606d0[];
extern int g_95aec4;
extern int g_692b30;
extern int g_692ca0;
extern int g_692bbc;
extern char g_5cc048[];
extern const float g_628074;
extern const float g_6281cc;
extern const float g_5ccbf8;
extern Row_4d7fb0 g_7c211c[];
extern unsigned char g_7c27d4;

int FUN_4d6700(int);
void FUN_404030(int);
void FUN_404050(int);
void FUN_4249f0(int);

struct Scr_4d8c50
{
    virtual void w0();
    virtual void w1();
    virtual void w2();
    virtual void w3();
    virtual void w4();
    virtual int w5(int);
    char pad4[0x9ac - 4];
    int page;
    int f9b0;
    int f9b4;
    char f9b8;
    char pad9b9[3];
    Box_4d8c50 box;
    char pad9c0[0x1c6c - 0x9c0];
    List_4d7fb0 list;
    char pad1c70[0x1c7f - 0x1c70];
    char b1c7f;
    char pad1c80[0x1ca8 - 0x1c80];
    Text_4d7fb0 text;
    char pad1ca9[0x1d68 - 0x1ca9];
    int state;
    int peer;
    int active;
    int f1d74;
    int f1d78;
    int f1d7c;
    char b1d80;
    char pad1d81[3];
    int f1d84;
    int f1d88;
    int f1d8c;

    void FUN_4d5e40();
    int FUN_4d7300();
    void FUN_4d6090();
    void FUN_4d7440();
    int FUN_4d86f0();
    void FUN_4d7780();
    int FUN_4d8890();
    void FUN_4d6340();
    void FUN_4d78c0();
    int FUN_4d89b0();
    void FUN_4d63f0();
    void FUN_4d6430();
    int FUN_4d7b20();
    void FUN_4d7b80();
    void FUN_4d6530();
    int FUN_4d7c70();
    void FUN_4d6630();
    void FUN_4d66d0();
    int FUN_4d7da0();
    void FUN_4d7e00();
    int FUN_4d7fb0();
    int FUN_4d7fb0_s();
    void FUN_4d6ea0();
    void FUN_4d7010(int, int);
    void FUN_4d7080();
    void FUN_4d6e50();
    int FUN_4d8c50();
};

int Scr_4d8c50::FUN_4d8c50()
{
    if (f9b8)
    {
        int prev = f9b0;
        f9b0 = 0;
        if (prev == 2 || prev == 4)
        {
            if (FUN_4035f0()->f218 == 3 && g_7f9460.FUN_55a930())
                FUN_46c270();
            f9b0 = 1;
            return prev;
        }
        if (prev == 1)
        {
            page = f9b4;
            f9b8 = 0;
        }
    }
    box.v2();
    switch (page)
    {
    case 0:
        FUN_4d5e40();
        return 0;
    case 1:
        switch (FUN_4d7300())
        {
        case 1:
        page2:
            FUN_4d6090();
            return 0;
        }
        break;
    case 2:
        goto page2;
    case 3:

        FUN_4d7440();
        return 0;
    case 4:
        switch (FUN_4d86f0())
        {
        case 1:
            FUN_4d6090();
            return 0;
        }
        break;
    case 5:
        FUN_4d6090();
        return 0;
    case 6:
        FUN_4d7780();
        return 0;
    case 7:
        switch (FUN_4d8890())
        {
        case 1:
            FUN_4d6340();
            return 0;
        }
        break;
    case 8:
        FUN_4d6340();
        return 0;
    case 9:
        FUN_4d78c0();
        return 0;
    case 10:
        switch (FUN_4d89b0())
        {
        case 1:
            FUN_4d63f0();
            return 0;
        }
        break;
    case 11:
        FUN_4d63f0();
        return 0;
    case 12:
        FUN_4d6430();
        return 0;
    case 13:
        switch (FUN_4d7b20())
        {
        case 2:
            FUN_4d7b80();
            return 0;
        }
        break;
    case 14:
        FUN_4d7b80();
        return 0;
    case 15:
        FUN_4d6530();
        return 0;
    case 16:
        switch (FUN_4d7c70())
        {
        case 2:
            FUN_4d6630();
            return 0;
        }
        break;
    case 17:
        FUN_4d6630();
        return 0;
    case 18:
        FUN_4d66d0();
        return 0;
    case 19:
        switch (FUN_4d7da0())
        {
        case 1:
        case 5:
            f9b8 = 1;
            return 0;
        }
        break;
    case 20:
        f9b8 = 1;
        return 0;
    case 21:
        FUN_4d7e00();
        return 0;
    case 22:
        switch (FUN_4d7fb0_s())
        {
        case 5:
            FUN_4d6e50();
            return 0;
        }
        break;
    case 23:
        FUN_4d6e50();
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Scr_4d8c50, FUN_4d8c50, ())

// ---------------------------------------------------------------- 4cdf40

struct Rules_4cdf40
{
    unsigned int b0 : 2;
    unsigned int b2 : 3;
    unsigned int mode : 3;
};

struct Prof_4cdf40
{
    char pad[0x208];
    Rules_4cdf40 rules;
};

struct Game_4cdf40
{
    Prof_4cdf40 *FUN_535ef0();
};

Game_4cdf40 *FUN_4035f0_c();
extern char g_84b0f6;
extern char g_84b0f7;

struct List_4cdf40
{
    void FUN_51be30();
    void FUN_51bc30();
    void FUN_51bba0();
    void FUN_51bb10();
};

struct Scr_4cdf40
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void close();
    virtual void v4();
    virtual int poll(int);

    int next;
    char pad8[0x34 - 8];
    List_4cdf40 list;
    char pad35[0xe8 - 0x35];
    int sel;
    char padec[0x1ec - 0xec];
    char done;
    char pad1ed[3];
    int result;

    void FUN_4cdd70();
    int FUN_4cdf40();
};

// NONMATCHING: 0.83: ours cross-jumps the mode-4 tail of case 3 into the flags block; the EXE keeps both copies
int Scr_4cdf40::FUN_4cdf40()
{
    if (done)
        return result;
    list.FUN_51be30();
    switch (poll(1))
    {
    case 0:
        FUN_4cdd70();
        result = 1;
        g_84b0f7 = (char)sel;
        next = 0x30;
        list.FUN_51bc30();
        done = 1;
        close();
        return 0;
    case 1:
        result = 2;
        g_84b0f7 = 0;
        list.FUN_51bc30();
        done = 1;
        close();
        return 0;
    case 3:
        if (sel == 0)
            break;
        list.FUN_51bba0();
        FUN_4cdd70();
        if (g_84b0f6)
            goto flags;
        {
            int s = sel;
            Rules_4cdf40 *r = &FUN_4035f0_c()->FUN_535ef0()->rules;
            if (s < 2)
            {
                r->mode = s + 1;
                close();
                return 0;
            }
            r->mode = 4;
        }
        close();
        return 0;
    case 5:
        if (sel == 2)
            break;
        list.FUN_51bb10();
        if (!g_84b0f6)
        {
            FUN_4035f0_c()->FUN_535ef0()->rules.mode = sel + 1;
            close();
            return 0;
        }
        goto flags;
    flags:
        if (sel == 0)
            FUN_4035f0_c()->FUN_535ef0()->rules.mode = 1;
        if (sel == 1)
            FUN_4035f0_c()->FUN_535ef0()->rules.mode = 2;
        if (sel == 2)
            FUN_4035f0_c()->FUN_535ef0()->rules.mode = 4;
        break;
    }
    close();
    return 0;
}
KEEP_METHOD(int, Scr_4cdf40, FUN_4cdf40, ())

// NONMATCHING: written, not compared in detail yet
int Scr_4d8c50::FUN_4d7fb0()
{
    int key = 0xc;
    int sel = list.cur;
    if (g_692c98 > 0)
        g_692c98--;
    else
    {
        key = w5(1);
        if (peer != -1 && g_8606d0[g_95aec4]->FUN_4037e0(0xe))
        {
            if (sel > 0 && sel <= 6)
            {
                g_8606d4[peer]->v9(FUN_4d6700(sel), 8);
                return 0;
            }
            if (sel > 6)
                g_8606d4[peer]->v8(FUN_4d6700(sel), -1);
            return 0;
        }
    }
    if (active != -1 && state == 1)
    {
        if (g_8606d4[active]->v15() == -1 && g_692c98 > 0)
        {
            g_8606d4[active]->v4();
            if (g_5ccbf8 > (float)g_692c98)
                g_8606d4[active]->v11(8);
            FUN_4d6ea0();
            return 0;
        }
        g_692c98 = 0;
        if (b1d80)
        {
            f1d7c = g_8606d4[active]->v14();
            g_8606d4[active]->v12(f1d78);
            int w = list.cur;
            int tw = (int)((Label_4d7fb0 *)&box)->FUN_48cae0(g_692b30);
            text.FUN_446340(g_5cc048, 0, 10, g_692bbc, (float)(tw + g_692ca0 + 0x2c) + (float)w * g_628074 - g_6281cc);
            state = 2;
            g_692c98 = 0x25a;
            g_8606d4[active]->v10();
        }
        else
        {
            g_8606d4[active]->v13(f1d78);
            FUN_404030(f1d74);
            active = -1;
            b1c7f = 0;
            state = 0;
            g_692c98 = 0x3c;
        }
        FUN_4d6ea0();
        return 0;
    }
    if (state > 1)
    {
        f1d84 = 0;
        g_8606d4[active]->v4();
        if (g_5ccbf8 > (float)g_692c98)
        {
            f1d84 = g_8606d4[active]->v11(f1d7c);
            if (g_8606d4[active]->v15() != -1 && key == 0xc)
            {
                g_692c98 = 0x25a;
                key = 0;
                g_8606d4[active]->v10();
            }
        }
        FUN_4d6ea0();
    }
    switch (key)
    {
    case 0:
        if (peer != -1 && !state)
        {
            switch (sel)
            {
            case 0:
                FUN_404030(peer);
                return 0;
            case 1:
                FUN_4d7010(0, 1);
                return 0;
            case 2:
                FUN_4d7010(1, 1);
                return 0;
            case 3:
                FUN_4d7010(2, 1);
                return 0;
            case 4:
                FUN_4d7010(3, 1);
                return 0;
            case 5:
                FUN_4d7010(5, 1);
                return 0;
            case 6:
                FUN_4d7010(4, 1);
                return 0;
            case 7:
                FUN_4d7010(4, 0);
                return 0;
            case 8:
                FUN_4d7010(5, 0);
                return 0;
            case 9:
                FUN_4d7010(0, 0);
                return 0;
            case 10:
                FUN_4d7010(1, 0);
                return 0;
            case 11:
                FUN_4d7010(2, 0);
                return 0;
            case 12:
                FUN_4d7010(3, 0);
                return 0;
            case 13:
                FUN_4d7010(8, 0);
                return 0;
            case 14:
                FUN_4d7010(6, 0);
                return 0;
            case 15:
                FUN_4d7010(7, 0);
                return 0;
            case 16:
                if (peer >= 0)
                    FUN_404050(peer);
                return 0;
            }
            return 0;
        }
        if (state <= 1)
            return 0;
        if (state == 2)
        {
            f1d88 = f1d84;
            f1d8c = 0;
            state = 3;
            return 0;
        }
        g_692c98 = 0x3c;
        f1d8c = f1d84;
        g_8606d4[active]->v6(f1d7c, f1d88, f1d84);
        text.FUN_4c5440();
        f1d84 = 0;
        state = 0;
        FUN_404030(f1d74);
        active = -1;
        b1c7f = 0;
        FUN_4d6ea0();
        return 0;
    case 1:
    {
        Row_4d7fb0 *row = g_7c211c;
        for (int i = 0; i < g_95aec4; i++, row++)
        {
            Peer_4d7fb0 *p = g_8606d4[i];
            Quad_4d7fb0 q = p->q;
            row->FUN_4d5b40(q, p->v16(p->v17(p->name)));
        }
        g_7c27d4 |= 2;
        page++;
        f9b4 = 6;
        f9b0 = 1;
        return 0;
    }
    case 2:
        if (state < 1)
        {
            list.FUN_4ed250();
            FUN_4d6ea0();
        }
        return 0;
    case 4:
        if (state < 1)
        {
            list.FUN_4ed2a0();
            FUN_4d6ea0();
        }
        return 0;
    case 3:
        if (!sel && state < 1 && peer > 0)
        {
            peer--;
            FUN_4d7080();
            FUN_4249f0(1);
        }
        return 0;
    case 5:
        if (!sel && state < 1 && peer < g_95aec4 - 1)
        {
            peer++;
            FUN_4d7080();
            FUN_4249f0(1);
        }
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Scr_4d8c50, FUN_4d7fb0, ())
