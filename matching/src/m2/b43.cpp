#include "matching.h"

struct Track_455d50
{
    int count;
    int time;
    float key;
    float value;
    float avg;
    float hist[60];
};

struct Tracks_7dd140
{
    Track_455d50 t[3];
};

struct Voice_4560a0
{
    int time;
    float a0;
    float a1;
    float b0;
    float b1;
    float a2;
    float b2;
    unsigned int flags;
    unsigned int packed;
};

struct Car_4560a0
{
    char pad[0x5c];
    int lane;
    char pad60[0x260 - 0x60];
    short speed;
    short speed0;
    char pad264[0x1054 - 0x264];
    int voice;
};

extern Tracks_7dd140 g_7dd140[];
extern int g_7f1938;
Voice_4560a0 *FUN_456000_v(int, int);

// NONMATCHING: the EXE computes the slope before the field stores
void FUN_455d50(Track_455d50 *t, int now, float value, float key)
{
    if (now <= t->time)
        return;
    int dt = now - t->time;
    int n = t->count;
    float slope = (value - t->value) / (float)dt;
    t->time = now;
    t->key = key;
    t->avg = 0.0f;
    t->value = value;
    for (int i = n; i > 0; i--)
    {
        t->hist[i] = t->hist[i - 1];
        t->avg = t->hist[i] + t->avg;
    }
    t->hist[0] = slope;
    t->avg = (t->avg + slope) / ((float)t->count + 1.0f);
    t->count++;
    if (t->count >= 59)
        t->count = 59;
}

__forceinline void Reset_4560a0(Track_455d50 *t, int now, float key, float value)
{
    t->count = 0;
    t->key = key;
    t->value = value;
    t->time = now;
}

void FUN_4560a0(Car_4560a0 *car)
{
    int ch = car->voice;
    Voice_4560a0 *v = FUN_456000_v(ch, g_7f1938);
    if (!v)
        return;
    if (v->flags & 1)
    {
        Reset_4560a0(&g_7dd140[ch].t[0], v->time, v->a0, v->b0);
        Reset_4560a0(&g_7dd140[ch].t[1], v->time, v->a1, v->b1);
        Reset_4560a0(&g_7dd140[ch].t[2], v->time, v->a2, v->b2);
    }
    else
    {
        FUN_455d50(&g_7dd140[ch].t[0], v->time, v->b0, v->a0);
        FUN_455d50(&g_7dd140[ch].t[1], v->time, v->b1, v->a1);
        Reset_4560a0(&g_7dd140[ch].t[2], v->time, v->a2, v->b2);
    }
    car->lane = v->packed >> 30;
    car->speed0 = car->speed;
    car->speed = (short)(v->packed >> 8);
}

KEEP_FUNCTION(FUN_4560a0)
