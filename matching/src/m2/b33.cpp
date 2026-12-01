#include "matching.h"

struct Me_4b9450
{
    int id;
    char pad4[0x5c - 4];
    int state;
};

struct Course_7d3188
{
    char pad[0x14];
    int *course;
};

extern Me_4b9450 *g_799d18_m4b9450;
extern int g_688b4c;
extern unsigned short g_844900;
extern unsigned short g_844708;
extern Course_7d3188 *g_7d3188_c4b9450;
extern int g_6890e0[];
char FUN_4957f0();
char FUN_495b00();
int FUN_44c830();
int FUN_450380(int);
void FUN_4294c0(int, float *, float *);
void FUN_429530(int, float, float, int, int);

void FUN_4b9450()
{
    Me_4b9450 *me = g_799d18_m4b9450;
    int state = me->state;
    float offset = -340.0f;
    float w1;
    float h1;
    float w2;
    float h2;
    if (FUN_4957f0() && !FUN_495b00())
        offset = (float)g_688b4c - 340.0f;
    if (state)
    {
        int area = FUN_44c830();
        if (area == FUN_450380(me->id))
            return;
        int course = *g_7d3188_c4b9450->course;
        switch (g_844900)
        {
        case 0:
            g_844900++;
            g_844708 = 0;
            break;
        case 1:
            if (g_844708 & 0x10)
            {
                h1 = 0.0f;
                w1 = 0.0f;
                FUN_4294c0(g_6890e0[course], &w1, &h1);
                FUN_429530(g_6890e0[course], w1 + offset - 320.0f, h1 + 5.0f - 240.0f, 5, 0);
            }
            if (g_844708 == 0x78)
                g_844900++;
            break;
        case 2:
            h2 = 0.0f;
            w2 = 0.0f;
            FUN_4294c0(g_6890e0[course], &w2, &h2);
            FUN_429530(g_6890e0[course], w2 + offset - 320.0f, h2 + 5.0f - 240.0f, 5, 0);
            g_844708++;
            return;
        }
        g_844708++;
    }
    else
        g_844900 = 0;
}

KEEP_FUNCTION(FUN_4b9450)

struct Hooks_8369b4
{
    char pad[8];
    void (*reset)();
};

extern Hooks_8369b4 *g_8369b4;
extern int g_78024c;
void FUN_440a30(int, int);
void FUN_428600();
void FUN_42dfb0(int);
void FUN_4299c0(int);
void FUN_440330(int, int);
void FUN_4401d0(int);
void FUN_499bb0();
void FUN_448990(int);
int FUN_44dbb0(int);
int FUN_44c500();
int FUN_44c510();
void FUN_43de50(int);
void FUN_44c3d0();
void FUN_4f11b0(int);
void FUN_4f0600(int);
void FUN_46fc30(int);
void FUN_4276b0();
void FUN_45aef0();

void FUN_49cdf0()
{
    if (g_8369b4->reset)
        g_8369b4->reset();
    FUN_440a30(0x182, 1);
    FUN_428600();
    FUN_42dfb0(0x3c);
    FUN_4299c0(0x3c);
    FUN_440330(8, 0x18);
    FUN_440330(0x16a, 0x15);
    FUN_4401d0(0x18a);
    FUN_4401d0(0x167);
    FUN_4401d0(0x181);
    FUN_4401d0(0x186);
    FUN_4401d0(0x187);
    FUN_4401d0(0x18d);
    FUN_4401d0(0x184);
    FUN_4401d0(0x17f);
    FUN_4401d0(0x183);
    FUN_4401d0(6);
    FUN_499bb0();
    FUN_448990(0xe);
    FUN_448990(0xbf);
    FUN_448990(0xc4);
    FUN_448990(0xca);
    FUN_448990(0xbe);
    FUN_448990(0x1eb);
    FUN_448990(0x1ec);
    FUN_448990(0xc6);
    FUN_448990(0xc7);
    FUN_448990(0xcb);
    FUN_448990(0xc5);
    if (g_78024c == 1 || g_78024c == 3)
        FUN_448990(0xc3);
    else
        FUN_448990(0x12b);
    FUN_448990(0x67);
    FUN_448990(FUN_44dbb0(0xc));
    FUN_448990(FUN_44dbb0(0xd));
    FUN_448990(FUN_44c500());
    FUN_448990(FUN_44c510());
    FUN_43de50(0);
    FUN_43de50(1);
    FUN_43de50(2);
    FUN_43de50(3);
    FUN_44c3d0();
    FUN_4f11b0(0);
    FUN_4f11b0(1);
    FUN_4f11b0(2);
    FUN_4f0600(0);
    FUN_4f0600(1);
    FUN_4f0600(2);
    FUN_46fc30(0);
    FUN_46fc30(1);
    FUN_4276b0();
    FUN_45aef0();
}

KEEP_FUNCTION(FUN_49cdf0)
