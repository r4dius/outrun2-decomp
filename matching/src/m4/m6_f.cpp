// Race HUD: score and point popups.
#include "matching.h"
#include <stdio.h>

struct Popup_8444c8
{
    int rank;
    int kind;
    int points;
    int timer;
    int y;
    float alpha;
    int font;
    int a;
    int b;
};

extern Popup_8444c8 g_8444c8_popups[10];
extern int g_8447dc_bonus[];
extern int g_78026c;
extern int g_688b50_icons[][3];

struct Car_4bd480
{
    int id;
    char pad4[0x15e];
    short steer;
    char pad164[0x1c4 - 0x164];
    float speed;
    char pad1c8[0x244 - 0x1c8];
    unsigned char flags;
    char pad245[0xe64 - 0x245];
    float limit;
    float slide;
};

struct Car_4b96f0;
struct Mat_4bd480
{
    float m[16];
};

int FUN_4b96f0(Car_4b96f0 *c);
void FUN_4ba9d0(int font, int x, int y, const char *text, int a, float scale);
void FUN_429530(int id, float x, float y, int a, int b);
char FUN_483eb0();
int FUN_428320(int, int, int);
Mat_4bd480 *__stdcall FUN_4393a6(Mat_4bd480 *out, float x, float y, float z);
void FUN_4287b0_b(int index, const Mat_4bd480 *m);
void FUN_4249f0(int);

// NONMATCHING: ebx/ebp swapped between the popup index and the rank counter
void FUN_4bd480(Car_4bd480 *car)
{
    char text[16];
    Mat_4bd480 m[3];
    int n;
    int i;
    int id = car->id;
    int score = FUN_4b96f0((Car_4b96f0 *)car) + g_8447dc_bonus[id];
    for (i = 0; i < 10; i++)
    {
        if (g_8444c8_popups[i].timer > 0)
            score -= g_8444c8_popups[i].points;
    }
    if (score <= 9999999)
        sprintf(text, "%07d", score);
    else
        sprintf(text, "9999999");
    int steer;
    if (car->slide > 0.18f && (steer = car->steer, steer > -1500) && steer < 1500 && car->speed > car->limit)
        FUN_4ba9d0(12, 0x1e1, 0x49, text, 9, 1.0f);
    else if (!(car->flags & 0x9c))
        FUN_4ba9d0(1, 0x1e1, 0x49, text, 9, 1.0f);
    else
        FUN_4ba9d0(13, 0x1e1, 0x49, text, 9, 1.0f);
    for (i = 0; i < 10; i++)
    {
        int t = g_8444c8_popups[i].timer;
        int j;
        int d;
        if (t <= 0)
            continue;
        n = 0;
        for (j = 0; j < 10; j++)
        {
            if (j != i && g_8444c8_popups[j].timer > 0 && g_8444c8_popups[j].timer <= t)
                n++;
        }
        g_8444c8_popups[i].rank = n;
        if (t < 10)
            g_8444c8_popups[i].y = (int)((float)g_8444c8_popups[i].y * 0.6666667f);
        else
        {
            int target = (n + 1) * 26;
            g_8444c8_popups[i].y = target - (int)((float)(g_8444c8_popups[i].y - target) * -0.6666667f);
        }
        if (t < 60)
        {
            if (t >= 50 && g_78026c != 0x12)
                g_8444c8_popups[i].alpha += 0.1f;
            if (t < 10)
                g_8444c8_popups[i].alpha *= 0.8f;
        }
        sprintf(text, "%7d", g_8444c8_popups[i].points);
        FUN_4ba9d0(g_8444c8_popups[i].font, 0x1e0, g_8444c8_popups[i].y + 0x49, text, 4, g_8444c8_popups[i].alpha);
        d = 0x8c - g_8444c8_popups[i].timer;
        if (d < 0x5a && g_8444c8_popups[i].kind > 0)
        {
            int frame;
            if (g_8444c8_popups[i].kind <= 3)
                frame = g_688b50_icons[g_8444c8_popups[i].a][g_8444c8_popups[i].b] + d;
            else if (g_8444c8_popups[i].kind == 4)
                frame = d + 0x113a;
            else
                goto no_icon;
            FUN_429530(0x2b0044, -10.0f, (float)(g_8444c8_popups[i].y - 0x12) + 20.0f, 5, frame);
        }
    no_icon:
        if (g_78026c != 0x12)
        {
            char mode = FUN_483eb0();
            int v = g_78026c;
            if (g_8444c8_popups[i].font == 0xf && g_8444c8_popups[i].timer == 5)
            {
                if (mode == 2 && v == 0x10)
                {
                    int s = FUN_428320(0x2b0046, 0, 3);
                    FUN_4393a6(&m[0], 60.0f, 50.0f, 0.0f);
                    FUN_4287b0_b(s, &m[0]);
                }
                FUN_4249f0(0x52);
            }
            if (g_8444c8_popups[i].font == 0x11 && (g_8444c8_popups[i].timer == 5 || g_8444c8_popups[i].timer == 0xf))
            {
                if (g_8444c8_popups[i].timer == 5 && mode == 2 && v == 0x10)
                {
                    int s = FUN_428320(0x2b0046, 0, 3);
                    FUN_4393a6(&m[1], 60.0f, 50.0f, 0.0f);
                    FUN_4287b0_b(s, &m[1]);
                }
                FUN_4249f0(0x52);
            }
            if (g_8444c8_popups[i].font == 0xe && (g_8444c8_popups[i].timer == 5 || g_8444c8_popups[i].timer == 0xf || g_8444c8_popups[i].timer == 0x19))
            {
                if (g_8444c8_popups[i].timer == 5 && mode == 2 && v == 0x10)
                {
                    int s = FUN_428320(0x2b0046, 0, 3);
                    FUN_4393a6(&m[2], 60.0f, 50.0f, 0.0f);
                    FUN_4287b0_b(s, &m[2]);
                }
                FUN_4249f0(0x52);
            }
        }
        g_8444c8_popups[i].timer--;
    }
}
