// Text box word wrapping.
#include "matching.h"
#include <string.h>
#include <stdlib.h>

void FUN_42ca60_t(int);
void FUN_42cc60_t(float, float);
void FUN_42ccb0_t(int);
void FUN_42cca0_t(int);
void FUN_42c360_t(int);
int FUN_42c370_t(const char *s);
void FUN_42cc00_t(int x, int y);
void FUN_42cdd0_t(const char *fmt, ...);
extern const char g_626468[];
extern const char g_62646c[];
extern const char g_5c18c4[];
extern char g_8303e8[16][0x80];
extern char g_830be8[];

struct Text_48e6d0
{
    char pad0[0x4e];
    char name[0x450 - 0x4e];
    int font;
    int align;
    char pad458[0x460 - 0x458];
    int left;
    int f464;
    int right;
    char pad46c[0x474 - 0x46c];
    int color;
    float sx;
    float sy;
    int style;
    int lineH;
    int scroll;

    int FUN_48e6d0(const char *text, int x, int y, int right, int bottom, int skip);
    void FUN_48eb60();
};

// NONMATCHING: word wrap renderer, register allocation and spills not reproduced
int Text_48e6d0::FUN_48e6d0(const char *text, int x, int y, int r, int bottom, int skip)
{
    char line[0x108];
    char word[0x100];
    int width = r - x;
    FUN_42ca60_t(font);
    FUN_42cc60_t(sx, sy);
    FUN_42ccb0_t(align);
    FUN_42cca0_t(color);
    FUN_42c360_t(style | 0x100);
    int cy = y - lineH * skip;
    int space = FUN_42c370_t(g_62646c);
    word[0] = 0;
    int len = strlen(text) + 1;
    int lineLen = 0;
    int wordLen = 0;
    int lines = 0;
    int lineW = 0;
    for (int i = 0; i < len; i++)
    {
        char c = text[i];
        if (c != ' ' && c != '\n' && c && wordLen + lineLen != 0xff)
        {
            word[wordLen++] = c;
            word[wordLen] = 0;
            if (FUN_42c370_t(word) + lineW <= width)
                continue;
            if (!lineLen)
            {
                i--;
                wordLen--;
                word[wordLen] = 0;
                memcpy(line, word, wordLen);
                line[wordLen] = 0;
                if (cy >= y && cy <= bottom - lineH)
                {
                    FUN_42cc00_t(x, cy);
                    FUN_42cdd0_t(g_626468, line);
                    FUN_42c360_t(style | 0x100);
                }
                else if (cy > bottom - lineH)
                    lines++;
                cy += lineH;
                wordLen = 0;
                lineLen = 0;
            }
            else
            {
                line[lineLen] = 0;
                if (cy >= y && cy <= bottom - lineH)
                {
                    FUN_42cc00_t(x, cy);
                    FUN_42cdd0_t(g_626468, line);
                    FUN_42c360_t(style | 0x100);
                }
                else if (cy > bottom - lineH)
                    lines++;
                cy += lineH;
                lineW = 0;
                lineLen = 0;
            }
            continue;
        }
        memcpy(line + lineLen, word, wordLen);
        lineLen += wordLen;
        wordLen = 0;
        int w = FUN_42c370_t(word) + lineW;
        c = text[i];
        if (c != '\n' && c && lineLen != 0xff)
        {
            line[lineLen++] = ' ';
            lineW = w + space;
            continue;
        }
        line[lineLen] = 0;
        if (cy >= y && cy <= bottom - lineH)
        {
            FUN_42cc00_t(x, cy);
            FUN_42cdd0_t(g_626468, line);
            FUN_42c360_t(style | 0x100);
        }
        else if (cy > bottom - lineH)
            lines++;
        cy += lineH;
        lineW = 0;
        lineLen = 0;
    }
    return lines;
}
KEEP_METHOD(int, Text_48e6d0, FUN_48e6d0, (const char *, int, int, int, int, int))

// NONMATCHING: word wrap into the 16 x 128 line table, register allocation and spills not reproduced
void Text_48e6d0::FUN_48eb60()
{
    char word[0x80];
    int width = right - left;
    FUN_42c360_t(0x100);
    FUN_42c370_t(g_62646c);
    FUN_42c370_t(g_5c18c4);
    word[0] = 0;
    const char *text = name;
    int len = strlen(text) + 1;
    int row = -scroll;
    int lineLen = 0;
    int wordLen = 0;
    int lineW = 0;
    if (len > 0)
    {
        char *dst = g_8303e8[row];
        for (int i = 0; i < len; i++)
        {
            char c = text[i];
            if (c != ' ' && c != '-' && c != '\n' && c && lineLen + wordLen != 0x7f)
            {
                word[wordLen++] = c;
                word[wordLen] = 0;
                if (FUN_42c370_t(word) + lineW <= width)
                    continue;
                if (!lineLen)
                {
                    i--;
                    wordLen--;
                    word[wordLen] = 0;
                    if (dst >= g_8303e8[0] && dst < g_830be8)
                    {
                        memcpy(dst, word, wordLen);
                        g_8303e8[row][wordLen] = 0;
                    }
                    wordLen = 0;
                }
                else if (dst >= g_8303e8[0] && dst < g_830be8)
                    g_8303e8[row][lineLen] = 0;
                row++;
                dst += 0x80;
                if (dst == g_830be8)
                    break;
                lineLen = 0;
                lineW = 0;
                continue;
            }
            if (dst >= g_8303e8[0] && dst < g_830be8)
                memcpy(g_8303e8[row] + lineLen, word, wordLen);
            lineLen += wordLen;
            c = text[i];
            if (c != '\n' && c && lineLen != 0x7f)
            {
                word[wordLen] = c;
                word[wordLen + 1] = 0;
                lineW += FUN_42c370_t(word);
                wordLen = 0;
                if (dst >= g_8303e8[0] && dst < g_830be8)
                    g_8303e8[row][lineLen] = text[i];
                lineLen++;
                continue;
            }
            wordLen = 0;
            if (dst >= g_8303e8[0] && dst < g_830be8)
                g_8303e8[row][lineLen] = 0;
            row++;
            dst += 0x80;
            if (dst == g_830be8)
                break;
            lineW = 0;
            lineLen = 0;
        }
    }
    if (row < 16)
    {
        for (char *p = g_8303e8[row]; p < g_830be8; p += 0x80)
            *p = 0;
    }
}
KEEP_METHOD(void, Text_48e6d0, FUN_48eb60, ())

struct Icon_48dda0
{
    int a;
    int b;
    int c;
};

struct Sprite_465860
{
    char pad0[0xa0];

    void FUN_465250();
    void FUN_465860(int a, int b, int c, int d, int e, float x, float y, float sx, float sy, float sz, int f);
    void FUN_465970();
};

struct Label_48dda0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();

    void FUN_48e530(float x, float y);
    void FUN_48ef40(int font);
};

struct Item_48dda0
{
    int f0;
    int enabled;
    int f8;
    int icon;
    Sprite_465860 s10;
    Sprite_465860 sb0;
    Label_48dda0 label;
    char pad154[0x5dc - 0x154];
    Item_48dda0 *next;
};

struct List_48dda0
{
    int sel;
    int count;
    Item_48dda0 *items;
    Icon_48dda0 *icons;
    int iconOn;
    int iconOff;
    char vertical;
    char horizontal;
    char hidden;
    char keepIcon;
    char textOnly;
    char arrows;
    char pad1e[2];
    float step;
    float x;
    float y;
    int font;
    char pad30[0x45c - 0x30];
    float lx;
    float ly;
    char pad464[4];
    int indent;
    char autoScroll;
    char pad46d[3];
    int top;
    int visible;

    void FUN_48dda0();
};

float FUN_4af500_t();
int FUN_4294c0_t(int id, float *w, float *h);
void FUN_42d280_t(int id, int x, int y, int flags, float scale, unsigned int color);

// NONMATCHING: menu list drawing, register allocation and spills not reproduced
void List_48dda0::FUN_48dda0()
{
    float cx = x;
    float cy = y;
    if (autoScroll)
    {
        if (top + visible <= sel)
        {
            if (sel < count)
                top++;
        }
        else if (sel < top)
            top--;
        else if (top < 0)
            top = 0;
    }
    else
    {
        visible = 0x60;
        top = 0;
    }
    float ax = cx - 5.0f;
    int t = ((int)FUN_4af500_t() << 2) % 256;
    int alpha = abs(t - 0x80) + 0x7f;
    float half = step * 0.5f;
    float w;
    float h;
    if (arrows)
    {
        if (!icons || (FUN_4294c0_t(icons[iconOn].a, &w, &h) == -1 && FUN_4294c0_t(icons[iconOn].a, &w, &h) == -1))
        {
            w = 0.0f;
            h = 0.0f;
        }
        ax = ax - w + 320.0f;
        if (top && !hidden)
            FUN_42d280_t(0x3004b, (int)ax, (int)(cy + 240.0f - half - 5.0f), 0, (float)(font + 1), (alpha << 24) | 0xffffff);
    }
    int i = 0;
    for (Item_48dda0 *it = items; it; )
    {
        Item_48dda0 *next = it->next;
        it->s10.FUN_465250();
        it->sb0.FUN_465250();
        if (i >= top && i < top + visible)
        {
            if (it->enabled && !hidden)
            {
                if (vertical)
                {
                    if (it->icon == -1 && textOnly)
                    {
                        it->label.FUN_48e530(cx + 320.0f - (float)indent + lx, cy + 240.0f + ly);
                        it->label.FUN_48ef40(font + 1);
                        it->label.v3();
                    }
                    else
                    {
                        Icon_48dda0 *ic = &icons[it->icon];
                        it->s10.FUN_465860(ic->a, ic->b, ic->c, font + 1, 1, cx - (float)indent, cy, 1.0f, 1.0f, 1.0f, 0);
                        it->s10.FUN_465970();
                    }
                    int idx = (i == sel && !keepIcon) ? iconOn : iconOff;
                    Icon_48dda0 *ic = &icons[idx];
                    it->sb0.FUN_465860(ic->a, ic->b, ic->c, font + 1, 1, alpha, cy, 1.0f, 1.0f, 1.0f, 0);
                    it->sb0.FUN_465970();
                }
                else
                {
                    int on = i == sel;
                    it->s10.FUN_465860(icons[it->icon].a, on + 1, on + 1, font + 1, 1, cx, cy, 1.0f, 1.0f, 1.0f, 0);
                    it->s10.FUN_465970();
                }
            }
            if (!(horizontal))
                cy += step;
            else
                cx += step;
        }
        i++;
        it = next;
    }
    if (arrows && i > top + visible && !hidden)
        FUN_42d280_t(0x3004b, (int)ax, (int)(cy + 240.0f - half), 2, (float)(font + 1), (alpha << 24) | 0xffffff);
}
KEEP_METHOD(void, List_48dda0, FUN_48dda0, ())

struct Vec3_494ee0
{
    float x, y, z;
};

float FUN_449390_s(float x);

// NONMATCHING: Hermite coefficients, LTCG register parameters (eax, ecx, edi, esi) not reproduced
void FUN_494e20(const Vec3_494ee0 *a, const Vec3_494ee0 *b, const Vec3_494ee0 *t0, const Vec3_494ee0 *t1, Vec3_494ee0 *out)
{
    float dx = a->x - b->x;
    float dz = a->z - b->z;
    float d;
    float y0;
    float y1;
    if (FUN_449390_s(dx) > FUN_449390_s(dz))
    {
        y1 = t0->x;
        y0 = t1->x;
        d = dx;
    }
    else
    {
        d = dz;
        y1 = t0->z;
        y0 = t1->z;
    }
    float k = 1.0f / d;
    out->x = (y0 + y1) * k - 2.0f;
    out->y = 3.0f - (y1 * 2.0f + y0) * k;
    out->z = k * y1;
}

// NONMATCHING: Newton solve of the Hermite cubic, SSE register allocation not reproduced
float FUN_494d30(const Vec3_494ee0 *c, float x)
{
    float a = c->x;
    float b = c->y;
    float d = c->z;
    if (a != 0.0f)
    {
        float t = b / (a * -3.0f);
        if (!(0.0f >= t) && !(t >= 1.0f))
        {
            float m = 0.0f - x;
            float f = ((t * a + b) * t + d) * t + m;
            if (f == 0.0f)
                return t;
        }
    }
    float m = 0.0f - x;
    for (int i = 0; i < 3; i++)
    {
        float at = x * a;
        float f = ((at + b) * x + d) * x + m;
        if (f == 0.0f)
            break;
        x -= f / ((at * 3.0f + b * 2.0f) * x + d);
    }
    return x;
}

void FUN_40efa0_s(Vec3_494ee0 *out, const Vec3_494ee0 *a, const Vec3_494ee0 *b);
float FUN_449860_s(int mode, Vec3_494ee0 *a, Vec3_494ee0 *b, float *c);
void FUN_40f180_s(Vec3_494ee0 *out, const Vec3_494ee0 *a, float ta, const Vec3_494ee0 *b, float tb);

// NONMATCHING: spline position on a 4-point patch, first pass
void FUN_494ee0(Vec3_494ee0 *out, float t, float u, float v, const Vec3_494ee0 *p, const Vec3_494ee0 *tan)
{
    Vec3_494ee0 c;
    if (p[0].x != p[1].x || p[0].z != p[1].z)
        FUN_494e20(&p[1], &p[0], &tan[0], &tan[1], &c);
    if (p[3].x != p[2].x || p[3].z != p[2].z)
        FUN_494e20(&p[2], &p[3], &tan[2], &tan[3], &c);
    FUN_494e20(&p[3], &p[0], &tan[4], &tan[5], &c);
    float s1 = FUN_494d30(&c, t);
    FUN_494e20(&p[2], &p[1], &tan[6], &tan[7], &c);
    float s2 = FUN_494d30(&c, u);
    float s = (s2 - s1) * t + s1;
    float a = s * s - s;
    float b = a * s;
    float cc = b - a;
    float h = 0.0f - (a * 2.0f - s) * s;
    float h0 = 1.0f - h;
    Vec3_494ee0 q;
    q.x = tan[4].x * cc + p[3].x * h + tan[5].x * b + p[0].x * h0;
    q.y = tan[4].y * cc + p[3].y * h + tan[5].y * b + p[0].y * h0;
    q.z = tan[4].z * cc + p[3].z * h + tan[5].z * b + p[0].z * h0;
    Vec3_494ee0 r;
    r.x = tan[6].x * cc + p[2].x * h + tan[7].x * b + p[1].x * h0;
    r.y = tan[6].y * cc + p[2].y * h + tan[7].y * b + p[1].y * h0;
    r.z = tan[6].z * cc + p[2].z * h + tan[7].z * b + p[1].z * h0;
    Vec3_494ee0 d;
    FUN_40efa0_s(&d, &r, &q);
    Vec3_494ee0 w;
    w.x = t;
    w.y = 0.0f;
    w.z = v;
    float k;
    float f = FUN_449860_s(0, &d, &q, &k);
    FUN_40f180_s(out, &q, 1.0f - f, &r, f);
}
KEEP_FUNCTION(FUN_494ee0)

struct Lobby_49d4a0
{
    int FUN_493c10(bool sel, int mode, int base, int flag, int extra, unsigned char alt);
    char FUN_493db0(int v);
    void FUN_494140(int a, int b, int c, int d, int e, int f, int g, int h, int i);
};

extern Lobby_49d4a0 g_65f0c0;
extern char g_7d68bc;
extern char g_7d68d2;
extern int g_836d14;
extern int g_83691c;
extern int g_836920;
extern int g_836924;
extern char g_836928;
extern char g_836929;
extern int g_83692c;
extern int g_836930;
extern int g_836934;
extern unsigned char g_836938;
extern int g_83693c;
extern int g_836940;
extern int g_836944;
extern unsigned char g_836948;
extern int g_83694c;
extern int g_836950;
extern int g_7d68d8;
extern int g_7c23fc;
extern int g_78024c;
extern int g_780258;
extern void *g_799d18_v49d4a0;
int FUN_4b99d0_s(void *car);
unsigned char FUN_48b140_s();
bool FUN_43f860_s();
bool FUN_48b350_s();
int FUN_466190_s(int);
int FUN_451180_s(int);
char FUN_48b180_s();
char FUN_48b1a0_s();
int FUN_4b1670_s();
int FUN_4b1680_s(int bits, int count);
int FUN_45b820_s();
int FUN_48b320_s();
bool FUN_48b360_s();
char FUN_4954a0_s();
int FUN_4954f0_s();
bool FUN_4954b0_s();
bool FUN_466dd0_s();
void FUN_467a50_s();

// NONMATCHING: ranking upload setup, first pass
void FUN_49d4a0()
{
    if (!g_7d68bc || g_7d68d2)
    {
        g_836d14 = 3;
        return;
    }
    g_83691c = FUN_4b99d0_s(g_799d18_v49d4a0);
    g_836920 = FUN_48b140_s();
    g_83694c = g_780258;
    if (FUN_43f860_s())
    {
        if (!(g_83694c == 7 && FUN_48b350_s()))
            g_836924 = FUN_451180_s(1);
        else
            g_836924 = FUN_466190_s(2);
    }
    else
        g_836924 = FUN_451180_s(0);
    g_836928 = FUN_48b180_s() == 1;
    g_836929 = FUN_48b1a0_s() == 1;
    g_83692c = FUN_4b1670_s();
    g_836930 = FUN_4b1680_s(g_83692c, 4) - 10;
    g_836934 = g_78024c;
    if (!(g_836934 == 0 || g_836934 == 2))
        g_836938 = 0;
    else
        g_836938 = 1;
    g_83693c = -1;
    g_836940 = -1;
    g_836944 = -1;
    g_836948 = 0;
    if (FUN_43f860_s())
    {
        switch (g_83694c)
        {
        case 1:
            g_836940 = g_83691c;
            goto bonus;
        case 2:
            g_836940 = FUN_45b820_s() / 10000;
            break;
        case 9:
            g_836940 = g_83691c;
            break;
        case 7:
            if (FUN_48b350_s())
            {
                int r = FUN_48b320_s();
                g_836944 = r;
                if (r < 0 || r > 0xe)
                {
                    if (r >= 0xf && r <= 0x1d)
                        r -= 0xf;
                    else if (r >= 0x1e && r <= 0x2c)
                        r -= 0x1e;
                    else if (r >= 0x2d && r <= 0x3b)
                        r -= 0x2d;
                    else
                        goto rank;
                    g_836944 = r;
                }
            rank:;
            }
            g_836948 = FUN_48b360_s();
            g_83693c = g_836924;
            g_83692c = FUN_48b320_s();
            if (g_83692c >= 0x50)
                g_836930 = 5;
            break;
        case 8:
            if (FUN_4954a0_s())
                g_836944 = FUN_4954f0_s();
            g_836948 = FUN_4954b0_s();
            g_836940 = g_83691c;
            break;
        }
    }
    else
    {
        switch (g_83694c)
        {
        case 0:
            g_83693c = g_836924;
            goto bonus;
        case 1:
            g_836940 = g_83691c;
            goto bonus;
        case 2:
            g_836940 = FUN_45b820_s() / 10000;
            break;
        }
    }
    goto done;
bonus:
    if (g_836934 == 3 || g_836934 == 2)
    {
        g_83692c = 0x10;
        g_836930 = 5;
    }
done:
    g_836950 = g_65f0c0.FUN_493c10(FUN_43f860_s(), g_83694c, g_836930, g_836938, g_836944, g_836948);
    g_836d14 = 0;
    g_7d68d8 = 0x1c;
    if (g_65f0c0.FUN_493db0(g_836950))
    {
        if (FUN_48b350_s())
        {
            if (!FUN_466dd0_s())
            {
                g_836d14 = 3;
                return;
            }
        }
        else
            FUN_467a50_s();
        g_65f0c0.FUN_494140(g_836950, g_836920, g_836929, g_7c23fc, g_836928, g_83692c, 0, g_836940, g_83693c);
        g_836d14 = -1;
        return;
    }
    g_65f0c0.FUN_494140(g_836950, g_836920, g_836929, g_7c23fc, g_836928, g_83692c, 0, g_836940, g_83693c);
    g_836d14 = 2;
}
KEEP_FUNCTION(FUN_49d4a0)

struct Hdr_492b90
{
    virtual void v0();
    virtual void v1(int);

    char f4;
    char f5;
    char f6;
    char f7;
};

struct Game_492b90
{
    char pad0[0x218];
    int f218;

    void FUN_440e00(int);
    void FUN_442f20(int, int);
    int FUN_442ec0();
};

struct Pad_492b90
{
    bool FUN_48f970();
    void FUN_48ff00(int);
};

struct Ctrl_492b90
{
    void FUN_434c60(int);
    void FUN_434e00();
};

struct Net_492b90
{
    void FUN_491fe0(int, int);
};

struct Dw_492b90
{
    bool FUN_524100(const void *);
};

struct Pick_492b90
{
    int index;

    void FUN_4ed250();
    void FUN_4ed2a0();
};

extern int g_65994c;
extern Pad_492b90 g_659930;
extern char g_830c10[];
extern char g_830c20[];
extern char g_7c23e0[];
extern Hdr_492b90 *g_7d68ac;
extern Hdr_492b90 g_98a650;
extern int g_7d68d8;
extern char g_98a5f4;
extern Ctrl_492b90 g_988f40;
extern Dw_492b90 g_7dcbc8;
extern char g_989328[];
extern char g_672df7;
extern Net_492b90 g_830d48;
extern int g_8a8cac;
extern int g_65e00c;
extern int g_65e018;
extern char g_65e014;
Game_492b90 *FUN_4035f0_492b90();
int FUN_4249f0_b(unsigned int code);
void FUN_454220_b(int);
void FUN_454240_b();
void FUN_454100_b(int);

struct Lobby_492b90
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    int f4;
    char pad8[0x34 - 8];
    Pick_492b90 pick;
    char pad38[0x1320 - 0x38];
    char f1320;
    char f1321;
    char f1322;

    int FUN_492a00();
    void FUN_492a40();
    int FUN_492a80();
    int FUN_492b90();
};

// NONMATCHING: lobby menu handler, first pass
int Lobby_492b90::FUN_492b90()
{
    int key = v5(-1);
    if (f1320)
    {
        if (g_65994c)
        {
            if (FUN_492a00() == 5)
            {
                if (f1321)
                {
                    g_65994c = 1;
                    f1320 = 0;
                    f1321 = 0;
                    return 2;
                }
                FUN_492a40();
                f1320 = 0;
                return 2;
            }
        }
        else
        {
            if (g_659930.FUN_48f970())
            {
                FUN_4035f0_492b90()->FUN_440e00(1);
                strcpy(g_830c10, g_830c20);
            }
            f1320 = 0;
            return 2;
        }
    }
    switch (key)
    {
    case 0:
        FUN_4249f0_b(0x40);
        switch (pick.index)
        {
        case 0:
            switch (g_65e00c)
            {
            case 3:
            {
                FUN_4035f0_492b90()->FUN_442f20(1, 1);
                strcpy(g_830c10, g_7c23e0);
                Hdr_492b90 *h = g_7d68ac;
                if (h && h->f5)
                {
                    if (h == &g_98a650 && FUN_4035f0_492b90()->f218 == 3)
                    {
                        FUN_454220_b(1);
                        g_7d68d8 = 0x15;
                        g_7d68ac->v1(1);
                        return 2;
                    }
                    FUN_454220_b(1);
                    g_7d68d8 = 0x13;
                    g_7d68ac->v1(1);
                    return 2;
                }
                FUN_454240_b();
                return 2;
            }
            case 0:
                g_7d68d8 = 0x19;
                g_98a5f4 = 0;
                g_988f40.FUN_434c60(1);
                return 2;
            case 1:
            {
                Hdr_492b90 *h = g_7d68ac;
                g_98a5f4 = 0;
                if (h && h->f5)
                {
                    if (h == &g_98a650 && !h->f7 && g_7dcbc8.FUN_524100(g_989328))
                    {
                        g_7d68d8 = 1;
                        return 2;
                    }
                    g_7d68d8 = 0x18;
                }
                else
                    g_7d68d8 = 0x16;
                FUN_4035f0_492b90()->FUN_440e00(1);
                FUN_454220_b(1);
                g_988f40.FUN_434e00();
                f4 = 0xd;
                return 2;
            }
            case 2:
                g_672df7 = 1;
                return 2;
            case 29:
                f4 = 0x20;
                return 4;
            case 22:
                g_830d48.FUN_491fe0(0, 0);
                return 2;
            case 23:
                g_8a8cac = 1;
                return 2;
            case 19:
                g_7d68d8 = 0x19;
                g_830d48.FUN_491fe0(4, 0);
                return 2;
            case 20:
                if (FUN_4035f0_492b90()->FUN_442ec0() == 8)
                {
                    g_7d68d8 = 0x16;
                    FUN_454220_b(1);
                    FUN_454100_b(0);
                }
                else
                {
                    g_7d68d8 = 0x16;
                    FUN_454100_b(1);
                }
                return 2;
            case 14:
                g_659930.FUN_48ff00(0x12);
                return 2;
            case 24:
            case 25:
            case 26:
            case 27:
            case 28:
            case 30:
                return 2;
            }
            break;
        case 1:
            return FUN_492a80();
        }
        break;
    case 1:
        FUN_4249f0_b(0);
        return FUN_492a80();
    case 2:
        if (f1322 && !pick.index)
        {
            if (g_65e018 > 0)
                g_65e018--;
            return 0;
        }
        pick.FUN_4ed250();
        return 0;
    case 4:
        if (f1322 && g_65e014)
        {
            g_65e018++;
            return 0;
        }
        pick.FUN_4ed2a0();
        return 0;
    }
    return 0;
}
KEEP_METHOD(int, Lobby_492b90, FUN_492b90, ())

// NONMATCHING: 3052 merges the identical case 15 and case 19 blocks; the EXE keeps both (0.54)
int Lobby_492b90::FUN_492a80()
{
    switch (g_65e00c)
    {
    case 0:
        g_7d68d8 = 0x19;
        g_98a5f4 = 0;
        g_988f40.FUN_434c60(0);
        break;
    case 1:
        g_98a5f4 = 0;
        return 2;
    case 2:
    case 11:
    case 14:
    case 18:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
    case 28:
    case 30:
        return 2;
    case 15:
        f4 = 0x21;
        return 4;
    case 3:
        FUN_4035f0_492b90()->FUN_442f20(1, 1);
        return 2;
    case 19:
        f4 = 0x21;
        return 4;
    case 29:
        f4 = 0x20;
        return 4;
    }
    return 2;
}
KEEP_METHOD(int, Lobby_492b90, FUN_492a80, ())
