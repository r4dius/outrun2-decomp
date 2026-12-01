// Per-frame input state update (button history and repeat counters).
#include "matching.h"

struct Pad_406fa0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void Poll();
};
extern Pad_406fa0 *g_8606d0[];
extern int g_7398d4;
extern int g_95aec4;

struct Input_406fa0
{
    int f0;
    int down;
    int pressed;
    int released;
    char pad10[0xf4];
    int repeat;
    int repeat2;
    int hold[28];
    signed char held[28];
    signed char count[28];
    signed char state[28];
};
extern Input_406fa0 g_8999c0_in;
extern int g_8999c4;
extern int g_8999cc;
extern int g_8999d4;
extern int g_8999d8;
extern int g_8999dc;
extern int g_8999e0;
extern int g_8999e4[28];

void FUN_407430();

// NONMATCHING: EXE keeps the mask in ebp and spills the released bits (register choice swapped)
void FUN_4077f0(Input_406fa0 *in)
{
    int pressed = in->pressed;
    int released = in->released;
    int mask;
    mask = 0;
    for (int i = 0; i < 28; i++)
    {
        int bit = 1 << i;
        switch (in->held[i])
        {
        default:
            in->held[i] = 0;
            if (released & bit)
            {
                in->held[i] = 1;
                in->hold[i] = 0;
            }
            break;
        case 1:
            if (++in->hold[i] <= 15)
            {
                if (!(pressed & bit))
                    break;
                mask |= bit;
            }
            in->held[i] = 0;
            break;
        }
    }
    in->repeat = mask;
}

void FUN_407880(Input_406fa0 *in)
{
    int mask = 0;
    int down = in->down;
    for (int i = 0; i < 28; i++)
    {
        int bit = 1 << i;
        if ((down & bit) && (bit & 0xf05fe))
        {
            signed char st = in->state[i];
            switch (st)
            {
            default:
                mask |= bit;
                in->state[i] = 1;
                in->count[i] = 0;
                break;
            case 2:
                if (++in->count[i] > 7)
                {
                    mask |= bit;
                    in->count[i] = 0;
                }
                break;
            case 1:
                in->count[i]++;
                if (in->count[i] > 15)
                {
                    mask |= bit;
                    in->state[i] = st + 1;
                    in->count[i] = 0;
                }
                break;
            }
        }
        else
            in->state[i] = 0;
    }
    in->repeat2 = mask;
}

void FUN_406fa0()
{
    g_8999e0 = g_8999dc;
    g_8999dc = g_8999d8;
    g_8999d8 = g_8999d4;
    int sel = g_7398d4;
    int n = g_95aec4;
    if (sel >= 0)
    {
        if (sel < n - 1 && g_8606d0[sel + 1])
        {
            g_8606d0[sel + 1]->Poll();
            sel = g_7398d4;
            n = g_95aec4;
        }
    }
    if ((sel >= 0 || n == 1) && g_8606d0[n])
        g_8606d0[n]->Poll();
    FUN_407430();
    FUN_4077f0(&g_8999c0_in);
    int down = g_8999c4;
    int released = g_8999cc;
    for (int i = 0; i < 28; i++)
    {
        int bit = 1 << i;
        if ((down & bit) && (bit & 0x1e))
            g_8999e4[i]++;
        else if (!(released & bit))
            g_8999e4[i] = 0;
    }
    FUN_407880(&g_8999c0_in);
}
KEEP_FUNCTION(FUN_406fa0)
