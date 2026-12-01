// Game functions of the m3 share (batch fi).
#include "matching.h"

extern float g_6b058c;
extern float g_6b0590;

void FUN_429530(unsigned int, float, float, int, int);
void FUN_429580(unsigned int, float, float, unsigned int, int, float);
unsigned int FUN_4537b0();
int FUN_42a030(int);
void FUN_424940(unsigned int);
void FUN_45bd30(int, int, int);

struct Gauge_507620
{
    char pad0[0x10];
    int f10;
    char pad14[4];
    int open;
    char pad1c[4];
    int closed;
    char pad24[4];
    int filled;
    unsigned char level;
    char pad2d[0x27];
    int width;
    int height;
    char pad5c[4];
    int margin;
    float angle;
    float top;
    int frame;
    int cueA;
    int cueB;
    char pad78[4];
    int tex;

    void FUN_507450(int, float, float, float, float, float, float, int);
    void FUN_49a650();
    void FUN_507620();
};

// NONMATCHING: operand order of 'height + top' and register order in the bar loop test differ; rest matches
void Gauge_507620::FUN_507620()
{
    if (f10 != -1)
    {
        if (level == 10)
            FUN_429530(0x2c00e5, 0.0f, 0.0f, 0, 0x19);
        else
            FUN_429530(0x2c00e5, 0.0f, 0.0f, 0, level * 2);
        int a = (int)(angle * 0.63661975f * 200.0f);
        if (a > 180)
            a = 180;
        else if (a < -180)
            a = -180;
        FUN_429530(0x2c00e5, (float)a, 0.0f, 1, (10 - level) * 2);
        FUN_4537b0();
        FUN_429580(0x460065, (float)(a + 50), -20.0f, 9, frame, (float)level * 0.05f + 0.5f);
        if (++frame > 28)
            frame = 0;
    }
    if (open && !closed)
    {
        float w = (float)width;
        float left = 320.0f - w * 0.5f;
        FUN_507450(FUN_42a030(0x3000a), 0.1f, 0.1f, left - 5.0f, left + w + 5.0f, top - 10.0f, (float)height + top + 20.0f, 1);
        w = (float)width;
        float h = (float)height;
        left = 320.0f - w * 0.5f;
        FUN_507450(tex, w * 0.00390625f, h * 0.00390625f, left, left + w, top, h + top, 0);
        if (top >= 240.0f - (float)margin - (float)height * 0.5f)
        {
            int i;
            for (i = 0; i < 10; i++)
            {
                if (i * 6 > 75 - open)
                    continue;
                if (i < filled)
                    FUN_429530(0x2b0013, (float)(i * 18) + g_6b058c, g_6b0590, 13, 0);
                else
                    FUN_429530(0x2b000f, (float)(i * 18) + g_6b058c, g_6b0590, 13, 0);
                if (cueA && i == 2)
                {
                    cueA = 0;
                    if (level > 8)
                        FUN_424940(0xa5);
                    else if (level > 4)
                        FUN_424940(0xa6);
                    else
                        FUN_424940(0xa7);
                }
                if (cueB && i == 9)
                {
                    if (level > 8)
                        FUN_45bd30(0xf2, 0x3c, 5);
                    else if (level > 4)
                        FUN_45bd30(0x1ca, 0x3c, 5);
                    else
                        FUN_45bd30(0xf5, 0x3c, 5);
                }
            }
        }
    }
    FUN_49a650();
}
KEEP_METHOD(void, Gauge_507620, FUN_507620, ())
