// Game functions of the m7 share (fifteenth batch).
#include "matching.h"
#include <string.h>

const char *FUN_465eb0(int);

// ---------------------------------------------------------------- 4d5e40

struct Style_4d5e40
{
    char text[0x400];
    int f400;
    int f404;
    int f408;
    char pad40c[0x10];
    char f41c;
    char pad41d[3];
    unsigned int f420;
    float f424;
    float f428;
    float f42c;
    float f430;
    char pad434[4];

    void FUN_48d570();
};

struct Wheel_4d5e40
{
    char pad0[0x20];
    float h;

    void FUN_48d970(void *, int, int, int, int, int, Style_4d5e40 *, int);
    void FUN_48e260(float, float);
    void FUN_48e2a0(int);
    void FUN_48e390(int);
    int FUN_48e200();
};

struct Box_4d5e40
{
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
    void FUN_48cbc0(const char *);
    void FUN_48cbe0(const char *);
    void FUN_48cac0(int);
};

struct Game_4d5e40
{
    char pad[0x218];
    int f218;
};

struct Peer_4d5e40
{
    char pad[8];
    int state;
};

struct Net_4d5e40
{
    char pad[0x5c];
    Peer_4d5e40 *peer;
};

Game_4d5e40 *FUN_4035f0();
extern char g_5cbf10[];
extern int g_692b30;
extern float g_692bb4;
extern float g_692bb8;
extern int g_692c0c;
extern int g_692b2c;
extern float g_692c9c;
extern int g_780258;
extern Net_4d5e40 *g_7d68ac;
Net_4d5e40 **g_7d68ac_addr_m7_o = &g_7d68ac;
extern int g_692b28;
extern int g_692c10;
extern int g_692c14;
extern int g_692c18;
extern int g_692c1c;
extern const char g_6255d5[];

struct Scr_4d5e40
{
    char pad0[0x34];
    Wheel_4d5e40 wheel;
    char pad58[0x49c - 0x58];
    int f49c;
    char pad4a0[0x9ac - 0x4a0];
    int count;
    char pad9b0[0xc];
    Box_4d5e40 box;

    char FUN_4d5e40();
};

char Scr_4d5e40::FUN_4d5e40()
{
    Style_4d5e40 st;
    st.FUN_48d570();
    memset(st.text, 0, sizeof(st.text));
    st.f424 = 1.0f;
    st.f428 = 1.0f;
    st.f42c = -70.0f;
    st.f400 = 9;
    st.f404 = g_692b30;
    st.f408 = 0x20;
    st.f41c = 0;
    st.f420 = 0xff3f474a;
    st.f430 = -7.0f;
    wheel.FUN_48d970(g_5cbf10, 1, 2, 1, 0, 0x60, &st, 1);
    wheel.FUN_48e260(g_692bb4, g_692bb8);
    f49c = g_692c0c;
    wheel.FUN_48e2a0(g_692b2c);
    g_692c9c = 0.0f;
    if (FUN_4035f0()->f218 == 3)
    {
        g_692c9c = 15.05f;
        wheel.FUN_48e390(8);
        if (g_780258 == 4)
        {
            if (g_7d68ac && g_7d68ac->peer->state != 7)
                wheel.FUN_48e390(9);
        }
        else
            wheel.FUN_48e390(7);
        wheel.FUN_48e390(6);
    }
    wheel.FUN_48e390(10);
    wheel.FUN_48e390(11);
    wheel.FUN_48e390(13);
    if (FUN_4035f0()->f218 == 2)
        wheel.FUN_48e390(14);
    float h = wheel.h;
    float y = (float)wheel.FUN_48e200() * h + 24.0f;
    box.FUN_48d0c0(g_6255d5, g_6255d5, 3, (float)g_692c14, (float)g_692c10, (float)g_692c18, (float)g_692c1c,
                   g_692b28, 0);
    box.FUN_48cbc0(FUN_465eb0(0x295));
    box.FUN_48cbe0(FUN_465eb0(0x296));
    box.FUN_48cac0((int)y);
    count++;
    return 1;
}
KEEP_METHOD(char, Scr_4d5e40, FUN_4d5e40, ())

// ---------------------------------------------------------------- 4e03a0

struct Text_4e03a0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
};

struct List2_4e03a0
{
    virtual void v0();
    virtual void v1();
    virtual int v2();

    void FUN_468780(int, int);
    void FUN_4687c0(int, float);
    void FUN_468870(int);
    void FUN_468d70(int);
};

struct List_4e03a0
{
    int sel;

    void FUN_4ed250();
    void FUN_4ed2a0();
};

struct Pad_4e03a0
{
    void FUN_4942b0();
};

int FUN_4164d0();
extern char g_7d68ca;
extern char g_84b21c;
extern int g_7d68d8;
extern Pad_4e03a0 g_83612c;

struct Scr_4e03a0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int poll(int);

    int next;
    char pad8[0x38 - 8];
    List_4e03a0 list;
    char pad3c[0x74 - 0x3c];
    List2_4e03a0 list2;
    char pad78[0x780 - 0x78];
    Text_4e03a0 text;
    char pad784[0x1b61 - 0x784];
    char f1b61;
    char f1b62;
    char f1b63;
    int f1b64;

    int FUN_4dfc30();
    void FUN_4dfcf0();
    int FUN_4dfe40();
    int FUN_4dfe80();
    void FUN_4dfec0();
    void FUN_4e00a0(int);
    int FUN_4e03a0();
};

int Scr_4e03a0::FUN_4e03a0()
{
    int r;
    if (!f1b61 && !f1b62)
        r = poll(1);
    else
        r = poll(-1);
    if (f1b63)
    {
        int st = f1b64;
        if (st == 0)
            goto again;
        if (st == 1)
        {
            if (FUN_4164d0())
            {
                next = 0x16;
                f1b64 = 4;
                f1b63 = 0;
                return 4;
            }
            next = 0x16;
            f1b64 = 4;
        }
        else
        {
            f1b63 = 0;
            return st;
        }
    }
    text.v2();
    if (f1b61 || f1b62)
    {
        FUN_4e00a0(list2.v2());
        FUN_4dfec0();
        return 0;
    }
    switch (r)
    {
    case 0:
        switch (list.sel)
        {
        case 0:
            f1b61 = 0;
            f1b62 = 0;
            list2.v1();
            f1b61 = 1;
            list2.FUN_468780(6, 0x10);
            list2.FUN_4687c0(0, 60.0f);
            list2.FUN_468870(0x12);
            list2.FUN_468d70(1);
            return 0;
        case 1:
            f1b61 = 0;
            f1b62 = 0;
            list2.v1();
            f1b62 = 1;
            list2.FUN_468780(4, 8);
            list2.FUN_4687c0(0, 60.0f);
            list2.FUN_468870(0x12);
            list2.FUN_468d70(1);
            return 0;
        case 2:
            if (FUN_4dfe80() || FUN_4dfe40())
            {
                FUN_4dfec0();
                return 0;
            }
            if (g_7d68ca)
            {
                FUN_4dfcf0();
                if (!g_84b21c)
                {
                again:
                    f1b64 = 1;
                }
                return FUN_4dfc30();
            }
            g_7d68d8 = 2;
            g_83612c.FUN_4942b0();
            f1b63 = 1;
            f1b64 = 0;
            FUN_4dfcf0();
            return 0;
        }
        break;
    case 1:
        next = 0x16;
        f1b64 = 4;
        FUN_4dfcf0();
        return 0;
    case 2:
        list.FUN_4ed250();
        FUN_4dfec0();
        return 0;
    case 4:
        list.FUN_4ed2a0();
        FUN_4dfec0();
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Scr_4e03a0, FUN_4e03a0, ())
