// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
// Text width of the current font (x87 code).
#include <string.h>

struct Obj_42c410;
int FUN_42c410(Obj_42c410 *o, int x, const signed char *data);

extern char g_956ba0[];
extern signed char *g_956ba4;
extern short g_956bb8;
extern short g_956bba;
extern short g_956bbc;
extern short g_956bbe;
extern float g_956bc4;
extern int g_956bd4;
extern volatile int g_956bd8_v;
extern unsigned char g_956bd8_b;
extern float g_956bdc;


// NONMATCHING: stack slots of the length counter and the advance temporary are swapped
int FUN_42c480(const char *s, float space)
{
    int w = 0;
    int len = strlen(s);
    if (len > 0)
    {
        float sp = g_956bbc * g_956bc4;
        for (s++; len; len--, s++)
        {
            unsigned char c = s[-1];
            unsigned char next = s[0];
            if (c == '\n')
                continue;
            if (c == ' ')
            {
                if (g_956ba4 && (g_956bd8_v & 0x100))
                    w += (int)(sp * space);
                else
                    w += (int)sp;
            }
            else if (g_956ba4 && (g_956bd8_v & 0x100))
            {
                int adv;
                if (next == ' ')
                    adv = (int)((g_956ba4[(c - g_956bd4) * 2 + 1] + g_956bdc) * g_956bc4);
                else
                    adv = FUN_42c410((Obj_42c410 *)g_956ba0, c, (const signed char *)next);
                w = (int)((float)adv + w + g_956bdc);
            }
            else
                w += (int)(sp + g_956bdc);
        }
    }
    return w;
}


int FUN_42c370(const char *s)
{
    return FUN_42c480(s, 0.3f);
}
KEEP_FUNCTION(FUN_42c370)

void FUN_42c390(const char *s)
{
    unsigned char f = g_956bd8_b;
    if (!(f & 1))
    {
        int w = FUN_42c480(s, 0.3f);
        if (f & 4)
            g_956bb8 += -(w / 2);
        else
            g_956bb8 -= w;
    }
    if (f & 8)
        g_956bba += (int)(g_956bbe * -0.5f);
    else if (f & 0x10)
        g_956bba -= g_956bbe;
}
