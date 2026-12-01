#include "matching.h"
// HUD popups: spawn, slide in, hold and fade out of the score/bonus effect sprites.

struct Mat_45b950
{
    float m[4][4];
};

struct Popup_45b950
{
    int active;
    int state;
    int frame;
    float x0;
    float y0;
    float x1;
    float y1;
    float x;
    float y;
    int effect;
    int motion;
    int kind;
    float speed;
    short timer;
    short pad36;
};

extern int g_7f8b20;
extern int g_7f8b24;
extern Popup_45b950 g_7f2038[16];
extern int g_5a9468[];
extern const float g_5a9254;
extern const float g_5afd38;
extern const float g_5afd34;
extern const float g_5afd30;
extern const float g_6282cc;

int FUN_428460(int, int, int, int, int);
void FUN_428800(int index, float v);
Mat_45b950 *__stdcall FUN_4393a6(Mat_45b950 *out, float x, float y, float z);
void FUN_4287b0(int index, const Mat_45b950 *m);
int FUN_428880(int index);
void FUN_4285a0(int index);

static __forceinline void Place_45b950(Popup_45b950 *p, Mat_45b950 *m)
{
    FUN_4393a6(m, p->x, p->y, 0.0f);
    FUN_4287b0(p->effect, m);
}

// NONMATCHING: operand evaluation order in the slide motions
void FUN_45b950()
{
    int found = 0;
    int i = 0;
    Mat_45b950 m;
    int count = g_7f8b20;
    if (count <= 0)
        return;
    do
    {
        if (i >= 16)
            break;
        Popup_45b950 *p = &g_7f2038[i];
        if (p->active)
        {
            found++;
            switch (p->state)
            {
            case 0:
                if (--p->timer < 0)
                    p->state++;
                break;
            case 1:
                p->state++;
                break;
            case 2:
                p->effect = FUN_428460(g_5a9468[p->kind], 3, 1, 0x4c, 0x5a);
                FUN_428800(p->effect, p->speed);
                Place_45b950(p, &m);
                p->state++;
                break;
            case 3:
                if (FUN_428880(p->effect) == 3)
                {
                    FUN_4285a0(p->effect);
                    p->effect = -1;
                    p->state++;
                }
                else
                {
                    switch (p->motion)
                    {
                    case 1:
                    {
                        float k = p->speed * g_5a9254;
                        float d = p->frame * k * (p->x1 - p->x0);
                        p->x = (float)(int)d + p->x0;
                        p->y = (p->y1 - p->y) * (p->speed * g_5afd38) + p->y;
                    }
                        break;
                    case 2:
                    {
                        float t = p->speed * g_5a9254 * p->frame;
                        p->x = (float)(int)((p->x1 - p->x0) * t) + p->x0;
                        p->y = (float)(int)((p->y1 - p->y0) * t) + p->y0;
                        break;
                    }
                    case 3:
                        p->x = (p->x1 - p->x) * (p->speed * g_5afd38) + p->x;
                    {
                        float k = p->speed * g_5a9254;
                        float d = p->frame * k * (p->y1 - p->y0);
                        p->y = (float)(int)d + p->y0;
                    }
                        break;
                    case 0:
                    {
                        float k = p->speed * g_5a9254 * p->frame;
                        float d = k * (p->y1 - p->y0);
                        p->y = (float)(int)d + p->y0;
                    }
                    {
                        float t = p->y - g_6282cc;
                        p->x = t * t * g_5afd34 + g_5afd30;
                    }
                        break;
                    }
                    Place_45b950(p, &m);
                    p->frame++;
                    break;
                }
            case 4:
                p->effect = FUN_428460(g_5a9468[p->kind], 3, 1, 0x5b, 0x69);
                FUN_428800(p->effect, p->speed);
                Place_45b950(p, &m);
                p->state++;
                break;
            case 5:
                if (FUN_428880(p->effect) == 3)
                {
                    g_7f8b24 = i;
                    FUN_4285a0(p->effect);
                    p->effect = -1;
                    p->active = 0;
                    g_7f8b20--;
                }
                break;
            }
        }
        i++;
    } while (found < count);
}
KEEP_FUNCTION(FUN_45b950)
