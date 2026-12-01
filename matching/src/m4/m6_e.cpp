// Race HUD: lap and best time records.
#include "matching.h"

struct Time_4ba3a0
{
    unsigned int total;
    unsigned short h;
    unsigned short m;
    unsigned short s;
    unsigned short ms;
    char neg;
    char pad[3];
};

struct Race_4ba3a0
{
    int id;
    char pad4[0x64];
    int course;
};

extern Race_4ba3a0 *g_799d18_race;
extern short g_844894;
extern Time_4ba3a0 g_8446b0_shown[1];
extern Time_4ba3a0 g_8446d4_best[1];
extern Time_4ba3a0 g_844780_diffs[];
extern Time_4ba3a0 g_844848_laps[];
extern char g_844896_neg[];
extern char g_8448a5;

int FUN_44c940(int);
int FUN_450750(int v);
void FUN_450650(int *a, int *b);
int FUN_450610(int a, int b);
int FUN_450630(int a, int b);
int FUN_4505a0(int i);
bool FUN_48b310();
bool FUN_48b350();
int FUN_451350(int i);
int FUN_450380(int i);
void FUN_4ba280(int course);
void FUN_4ba2c0(int a, unsigned int best, int lap, int car);
void FUN_449ac0(unsigned short *h, unsigned short *m, unsigned short *s, unsigned short *ms, unsigned int t);

// NONMATCHING: depends on the 4ba2c0 convention; register allocation of mode/prev differs
void FUN_4ba3a0()
{
    int mode;
    int idx;
    int cur;
    int flag;
    Race_4ba3a0 *race = g_799d18_race;
    int course = FUN_44c940(race->course);
    int has;
    int prev;
    int best;
    int shown;
    Time_4ba3a0 *slot;
    int v;
    flag = 0;
    has = FUN_450750(course);
    FUN_450650(&idx, &mode);
    if (has && mode == 2)
        prev = course;
    else
        prev = course - 1;
    if (mode == 3 || has && mode == 2)
        flag = 1;
    best = FUN_450610(idx, mode);
    if (mode == 3)
    {
        if (FUN_48b310() && FUN_48b350() && prev < 0)
            prev = 0;
        shown = FUN_4505a0(prev);
        FUN_4ba2c0(mode, shown, 0, prev);
        FUN_4ba2c0(mode, shown, 1, prev);
        cur = shown;
        if (FUN_48b310() && !FUN_48b350())
        {
            shown = best;
            FUN_4ba2c0(mode, best, 1, prev);
        }
        g_844894 = FUN_451350(prev) != 1 ? 1 : 2;
    }
    else
    {
        if (has)
        {
            if (flag)
                shown = FUN_4505a0(course);
            else
                shown = FUN_450630(idx, mode);
            FUN_4ba2c0(mode, shown, 0, course);
            FUN_4ba2c0(mode, best, 1, course);
            cur = shown;
            if (FUN_48b310() && !FUN_48b350())
            {
                shown = best;
                FUN_4ba2c0(mode, best, 1, course);
            }
            g_844894 = 4;
        }
        else
        {
            shown = FUN_450630(idx, mode);
            FUN_4ba2c0(mode, shown, 0, course);
            FUN_4ba2c0(mode, shown, 1, course);
            cur = shown;
            if (FUN_48b310() && !FUN_48b350())
            {
                shown = best;
                FUN_4ba2c0(mode, best, 1, course);
            }
            g_844894 = 3;
        }
    }
    if (FUN_48b310())
        g_844894 = 2;
    g_8446b0_shown[0].total = shown;
    FUN_449ac0(&g_8446b0_shown[0].h, &g_8446b0_shown[0].m, &g_8446b0_shown[0].s, &g_8446b0_shown[0].ms, shown);
    g_8446d4_best[0].total = best;
    FUN_449ac0(&g_8446d4_best[0].h, &g_8446d4_best[0].m, &g_8446d4_best[0].s, &g_8446d4_best[0].ms, best);
    if (flag)
    {
        int k;
        if (mode == 3)
            k = FUN_451350(prev);
        else
            k = 0;
        if (FUN_48b310())
            k = 1;
        g_8448a5 = g_844896_neg[prev] = g_844780_diffs[k].neg;
    }
    slot = &g_844848_laps[mode];
    if (!mode)
    {
        FUN_4ba280(FUN_450380(race->id));
        v = cur;
    }
    else
        v = cur - slot[-1].total;
    slot->total = cur;
    FUN_449ac0(&slot->h, &slot->m, &slot->s, &slot->ms, v);
}
KEEP_FUNCTION(FUN_4ba3a0)

struct Font_5c6df8
{
    int sprite;
    int width;
    float dx;
    float dy;
};

extern Font_5c6df8 g_5c6df8_fonts[];
extern int g_688de0_digits[][10];
int FUN_429800();
void FUN_42d280(int, int, int, int, float, int);
void FUN_429580(unsigned int id, float x, float y, int colour, int frame, float alpha);
void FUN_42cc30(int *x, int *y);
void FUN_42cc00(int, int);

// NONMATCHING: frame layout differs: the EXE keeps digits/width/py in stack slots and computes px/py before FUN_429800
void FUN_4ba9d0(int font, int x, int y, const char *text, int colour, float alpha)
{
    int *digits = g_688de0_digits[font];
    Font_5c6df8 *f = &g_5c6df8_fonts[font];
    int width = f->width;
    int pos;
    char c;
    if (!*text)
        return;
    pos = 0;
    do
    {
        c = *text;
        if (c >= '0' && c <= '9')
        {
            int d = c - '0';
            if (d >= 0 && d < 10)
            {
                if (f->sprite < 0)
                {
                    int px = (int)((float)(pos + x) + f->dx);
                    int py = (int)((float)y + f->dy);
                    int col = FUN_429800() & 0xffffff;
                    col |= (unsigned char)(alpha * 255.0f) << 24;
                    FUN_42d280(digits[d], px, py, 0, (float)colour, col);
                }
                else
                    FUN_429580(f->sprite, (float)pos + f->dx + (float)x, (float)y + f->dy, colour, d, alpha);
            }
        }
        else
        {
            int cx;
            int cy;
            FUN_42cc30(&cx, &cy);
            FUN_42cc00(x, y + width);
        }
        pos += width;
        text++;
    } while (*text);
}
KEEP_FUNCTION(FUN_4ba9d0)
