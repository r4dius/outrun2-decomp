// Lobby pick screen: slides the title in, lets the player page through the entries.
#include "matching.h"
#include <string.h>

struct Sprite_m3lp
{
    int f0;
    int f4;
    int f8;
    char padc[0xa0 - 0xc];

    void FUN_465250();
    void FUN_4653c0(float x, float y, float z, int flag);
    void FUN_465860(int, int, int, int, int, float, float, float, float, float, int);
    void FUN_465970();
    void FUN_4659f0();
};

struct Approach_m3lp
{
    float target;
    float speed;
    float to;

    float FUN_4e0a70();
};

struct Entry_m3lp
{
    int id;
    int f4;
    int f8;
};

struct Game_m3lp
{
    int FUN_442ec0();
};

struct Msg_m3lp
{
    void FUN_4dd590(const char *text);
};

struct Pick_m3lp
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);
    int f4;
    char pad8[0x38 - 0x8];
    int state;
    int f3c;
    int count;
    int sel;
    char pad48[0x50 - 0x48];
    int f50;
    int f54;
    char names[16][0x16];
    Sprite_m3lp title;
    Sprite_m3lp left;
    Sprite_m3lp right;
    char pad398[0x578 - 0x398];
    int result;
    char pad57c[0x9c94 - 0x57c];
    Entry_m3lp entries[16];

    void FUN_4e1c00();
    const char *FUN_4e1bb0(int i);
    void FUN_4e0dd0();
    void FUN_4e2150();
    void FUN_4e12b0();
    void FUN_4e1230();
    void FUN_4e0d80();
    int FUN_4e1cf0(Approach_m3lp *a);
    void FUN_4e1680();
    void FUN_4e1a70();
    void FUN_4e1260();
    int FUN_4e2970();
};

extern unsigned int g_84b22c;
extern Approach_m3lp g_84b220;
extern int g_7b17f8;
extern unsigned char g_7c27d4;
extern Msg_m3lp g_7c23e0;
void FUN_595720();
int FUN_4e0a40();
int atexit(void (*fn)());
Game_m3lp *FUN_4035f0();
const char *FUN_465eb0(int id);
void FUN_448520(int id);
void FUN_4249f0(int);

// NONMATCHING: the input-5 case jumps into the input-3 tail in the EXE (ours shares it the other way); the EXE size also covers the next function at +0x8d0
int Pick_m3lp::FUN_4e2970()
{
    if (!(g_84b22c & 1))
    {
        g_84b22c |= 1;
        atexit(FUN_595720);
    }
    bool back = false;
    int mode = FUN_4035f0()->FUN_442ec0();
    if (mode == 0xd || mode == 0xc)
        back = true;
    switch (state)
    {
    case 0:
        state = 1;
        return 0;
    case 1:
    {
        title.FUN_465860(0x440075, 0, 0, 1, 0, 480.0f, -380.0f, 1.0f, 1.0f, 1.0f, 0);
        title.FUN_465970();
        g_84b220.target = -380.0f;
        g_84b220.speed = 38.0f;
        g_84b220.to = 0.0f;
        FUN_4e1c00();
        for (int i = 0; i < count; i++)
            strcpy(names[i], FUN_4e1bb0(i));
        sel = g_7b17f8;
        if (sel < 0 || sel >= count)
            sel = 0;
        f50 = FUN_4e0a40();
        if (f50 >= 0)
        {
            count = count + 1;
            f3c = count - 1;
            strcpy(names[f3c], FUN_465eb0(0x218));
        }
        state = 2;
        return 0;
    }
    case 2:
    {
        float v = g_84b220.FUN_4e0a70();
        title.FUN_4653c0(480.0f, v, 0.0f, 0);
        title.FUN_4659f0();
        if (v != 0.0f)
            return 0;
        if (back)
        {
            state = 0xb;
            FUN_4e0dd0();
            return 0;
        }
        state = 3;
        if (sel > 0)
        {
            left.FUN_465860(0x44006d, 1, 1, 1, 0, -200.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
            left.FUN_465970();
        }
        if (sel < count - 1)
        {
            right.FUN_465860(0x44006c, 1, 1, 1, 0, 200.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
            right.FUN_465970();
        }
        FUN_4e2150();
        return 0;
    }
    case 3:
    {
        title.FUN_4659f0();
        int in = v5(1);
        left.FUN_4659f0();
        right.FUN_4659f0();
        switch (in)
        {
        case 0:
            if (f3c == sel)
            {
                f54 = g_7b17f8;
                FUN_448520(entries[sel].id);
                g_7c27d4 |= 1;
                g_7c23e0.FUN_4dd590(FUN_465eb0(0x219));
                f4 = 0x18;
                result = 4;
            }
            else
            {
                FUN_4e12b0();
                state = 4;
                return 0;
            }
            break;
        case 1:
            f4 = 0;
            result = (g_7b17f8 == -1) + 2;
            break;
        case 3:
            if (sel <= 0)
                return 0;
            left.FUN_465250();
            left.FUN_465860(0x44006d, 2, 0x16, 1, 0, -200.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
            left.FUN_465970();
            state = 7;
            g_84b220.target = 480.0f;
            g_84b220.speed = 48.0f;
            g_84b220.to = 960.0f;
            FUN_4e0d80();
            FUN_4249f0(1);
            return 0;
        case 5:
            if (sel >= count - 1)
                return 0;
            right.FUN_465860(0x44006c, 2, 0x16, 1, 0, 200.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
            right.FUN_465970();
            state = 6;
            g_84b220.target = 480.0f;
            g_84b220.speed = -48.0f;
            g_84b220.to = 0.0f;
            FUN_4e0d80();
            FUN_4249f0(1);
            return 0;
        default:
            return 0;
        }
        g_84b220.target = 0.0f;
        g_84b220.speed = -38.0f;
        g_84b220.to = -380.0f;
        FUN_4e1230();
        return 0;
    }
    case 4:
        title.FUN_4659f0();
        if (!FUN_4e1cf0(&g_84b220))
            return 0;
        state = 3;
        FUN_4e1680();
        return 0;
    case 5:
    {
        float v = g_84b220.FUN_4e0a70();
        title.FUN_4653c0(480.0f, v, 0.0f, 0);
        title.FUN_4659f0();
        if (v != -380.0f)
            return 0;
        FUN_4e1a70();
        title.FUN_465250();
        return result;
    }
    case 6:
    {
        left.FUN_4659f0();
        right.FUN_4659f0();
        float v = g_84b220.FUN_4e0a70();
        title.FUN_4653c0(v, 0.0f, 0.0f, 0);
        title.FUN_4659f0();
        if (v != 0.0f)
            return 0;
        state = 8;
        g_84b220.target = 960.0f;
        g_84b220.speed = -48.0f;
        g_84b220.to = 480.0f;
        return 0;
    }
    case 8:
    {
        left.FUN_4659f0();
        right.FUN_4659f0();
        float v = g_84b220.FUN_4e0a70();
        title.FUN_4653c0(v, 0.0f, 0.0f, 0);
        title.FUN_4659f0();
        if (v != 480.0f)
            return 0;
        title.FUN_4653c0(480.0f, 0.0f, 0.0f, 0);
        state = 3;
        if (sel == 0)
        {
            left.FUN_465860(0x44006d, 1, 1, 1, 0, -200.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
            left.FUN_465970();
        }
        sel++;
        right.FUN_465250();
        if (sel < count - 1)
        {
            right.FUN_465860(0x44006c, 1, 1, 1, 0, 200.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
            right.FUN_465970();
        }
        FUN_4e2150();
        return 0;
    }
    case 7:
    {
        left.FUN_4659f0();
        right.FUN_4659f0();
        float v = g_84b220.FUN_4e0a70();
        title.FUN_4653c0(v, 0.0f, 0.0f, 0);
        title.FUN_4659f0();
        if (v != 960.0f)
            return 0;
        state = 9;
        g_84b220.target = 0.0f;
        g_84b220.speed = 48.0f;
        g_84b220.to = 480.0f;
        return 0;
    }
    case 9:
    {
        left.FUN_4659f0();
        right.FUN_4659f0();
        float v = g_84b220.FUN_4e0a70();
        title.FUN_4653c0(v, 0.0f, 0.0f, 0);
        title.FUN_4659f0();
        if (v != 480.0f)
            return 0;
        title.FUN_4653c0(480.0f, 0.0f, 0.0f, 0);
        state = 3;
        if (sel == count - 1)
        {
            right.FUN_465860(0x44006c, 1, 1, 1, 0, 200.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
            right.FUN_465970();
        }
        sel--;
        left.FUN_465250();
        if (sel > 0)
        {
            left.FUN_465860(0x44006d, 1, 1, 1, 0, -200.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
            left.FUN_465970();
        }
        FUN_4e2150();
        return 0;
    }
    case 11:
    {
        title.FUN_4659f0();
        int in = v5(1);
        if (in >= 0 && in <= 1)
        {
            result = 2;
            g_84b220.target = 0.0f;
            g_84b220.speed = -38.0f;
            g_84b220.to = -380.0f;
            FUN_4e1260();
        }
        return 0;
    }
    }
    return 0;
}

KEEP_METHOD(int, Pick_m3lp, FUN_4e2970, ())
