#include "matching.h"
#include <stdio.h>
// HUD counter widget: draws its value in the style of the widget mode.

struct Counter_465aa0
{
    int value;
    int value2;
    int f8;
    char padc[0x18];
    int mode;
    int style;
    char pad2c[0x14];
    float x;
    float y;

    void FUN_465aa0();
};

extern int g_7c24bc;
extern int g_64b26c;
extern int g_64b270;
extern int g_64b274;
extern const char g_5b0334[];
extern const float g_5b033c;
extern float g_5b0330;
extern const float g_5b032c;
extern const float g_6281c8;
extern const float g_6281cc;
extern const float g_6282d4;

void FUN_4bab40(int font, int x, int y, const char *s, int scale, int color);
void FUN_429530(unsigned int id, float x, float y, int colour, int frame);
void FUN_42d280(int id, int x, int y, unsigned char flags, float scale, int extra);

void Counter_465aa0::FUN_465aa0()
{
    char text[8];
    if (!mode || f8 == -1)
        return;
    float scale;
    int icon;
    if (!g_7c24bc)
    {
        scale = 1.0f;
        icon = 0x3003d;
    }
    else
    {
        scale = g_5b033c;
        icon = 0x3003c;
    }
    if (mode == 1)
    {
        sprintf(text, g_5b0334, value);
        FUN_4bab40(2, (int)(g_64b270 + x + g_6281c8), (int)(g_64b274 + y + g_6281cc), text, 5, -1);
        return;
    }
    if (mode == 2)
    {
        if (value2 != -1 && style == 1)
        {
            FUN_429530(0x460062, 180.0f, -110.0f, 0xb, 0);
            sprintf(text, g_5b0334, value);
            float fy = g_64b274 + y;
            FUN_4bab40(2, (int)(g_64b270 + x + g_5b032c), (int)(fy + g_5b0330), text, 0xc, -1);
            sprintf(text, g_5b0334, value2);
            float fy2 = g_64b274 + y;
            FUN_4bab40(2, (int)(g_64b270 + x + g_5b032c), (int)(fy2 + g_6281cc - g_6282d4), text, 0xc, 0xffff8080);
            return;
        }
        sprintf(text, g_5b0334, value);
        FUN_4bab40(2, (int)(g_64b270 + x + g_6281c8), (int)(g_64b274 + y + g_6281cc - g_6282d4), text, 0xc, -1);
        return;
    }
    sprintf(text, g_5b0334, (int)(value * scale));
    if (mode == 4)
    {
        float fa = g_64b274 + y;
        FUN_4bab40(2, (int)(g_64b270 + x + g_6281c8), (int)(fa + g_6281cc), text, 5, -1);
        float fb = g_64b274 + y;
        FUN_42d280(icon, (int)((float)g_64b26c + g_64b270 + x + g_6281c8), (int)(fb + g_6281cc), 0, 5.0f, -1);
    }
    else if (mode == 3)
    {
        float fa = g_64b274 + y;
        FUN_4bab40(2, (int)(g_64b270 + x + g_6281c8), (int)(fa + g_6281cc), text, 5, 0xffff8080);
        float fb = g_64b274 + y;
        FUN_42d280(icon, (int)((float)g_64b26c + g_64b270 + x + g_6281c8), (int)(fb + g_6281cc), 0, 5.0f, 0xffff8080);
    }
}
KEEP_METHOD(void, Counter_465aa0, FUN_465aa0, ())
