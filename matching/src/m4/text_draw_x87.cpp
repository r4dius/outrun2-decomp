// flags: /O2 /Ob1 /GL /Gy /GS
#include "matching.h"
// Text output with the current font (x87 code).
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

struct Obj_42c410;
int FUN_42c410(Obj_42c410 *o, int x, const signed char *data);
void FUN_42c390(const char *s);

struct Info_42c2f0
{
    int id;
    int w14;
    int w16;
    int w18;
    int w1a;
};

struct Draw_42d280
{
    Info_42c2f0 info;
    float sx;
    float sy;
    int pad1c[2];
    float x;
    float y;
    int extra;
    int pad30;
    int flags;
    int pad38[4];
};
void FUN_42cfe0(Draw_42d280 *d, float scale);
void FUN_42a070_d(Draw_42d280 *d);

extern int g_956ba0_i;
extern char g_956ba0[];
extern signed char *g_956ba4;
extern int g_956bac;
extern short g_956bb4;
extern short g_956bb8;
extern short g_956bba;
extern short g_956bbc;
extern short g_956bbe;
extern float g_956bc4;
extern float g_956bc8;
extern int g_956bcc;
extern int g_956bd0;
extern int g_956bd4;
extern int g_956bd8;
extern float g_956bdc;
extern float g_956be0;
extern int g_95b21c;
extern int g_76f7e4;

struct Font_956ba0
{
    int font;
    signed char *pairs;
    int pad8[3];
    short x0;
    short pad16;
    short x;
    short y;
    short cellW;
    short cellH;
};
extern Font_956ba0 g_956ba0_fs;

static __forceinline void Advance_42c5a0(char c)
{
    float w = g_956ba0_fs.cellW * g_956bc4;
    if (c == '\n')
    {
        g_956ba0_fs.x = g_956ba0_fs.x0;
        g_956ba0_fs.y += (int)g_956be0 + g_956ba0_fs.cellH;
    }
    else if (c == ' ')
        g_956ba0_fs.x += (int)w;
    else
        g_956ba0_fs.x += (int)(w + g_956bdc);
}


void FUN_42c5a0(char c)
{
    float w = g_956ba0_fs.cellW * g_956bc4;
    if (c == '\n')
    {
        g_956ba0_fs.x = g_956ba0_fs.x0;
        g_956ba0_fs.y += (int)g_956be0 + g_956ba0_fs.cellH;
    }
    else if (c == ' ')
        g_956ba0_fs.x += (int)w;
    else
        g_956ba0_fs.x += (int)(w + g_956bdc);
}

void FUN_42c610(char c, char next)
{
    float w = g_956ba0_fs.cellW * g_956bc4;
    if (c == '\n')
    {
        g_956ba0_fs.x = g_956ba0_fs.x0;
        g_956ba0_fs.y += (int)g_956be0 + g_956ba0_fs.cellH;
    }
    else if (c == ' ')
        g_956ba0_fs.x += (int)(w * 0.3f);
    else if (g_956ba4)
    {
        int adv;
        if (next == ' ')
        {
            adv = (int)((g_956ba4[((unsigned char)c - g_956bd4) * 2 + 1] + g_956bdc) * g_956bc4);
            g_956ba0_fs.x = (int)((float)adv + g_956ba0_fs.x + g_956bdc);
        }
        else
        {
            adv = FUN_42c410((Obj_42c410 *)g_956ba0, (unsigned char)c, (const signed char *)(unsigned char)next);
            g_956ba0_fs.x = (int)((float)adv + g_956ba0_fs.x + g_956bdc);
        }
    }
    else
        g_956ba0_fs.x += (int)(w + g_956bdc);
}

// NONMATCHING: EXE keeps both cell sizes as 16-bit registers and sign-extends them again for each use
void FUN_42c720(char c)
{
    Draw_42d280 d;
    if (!g_956ba0_i || c < 0 || c > 0x7f || c == '\n' || c == '\t' || c == ' ')
        return;
    int idx = c - g_956bd4;
    FUN_42a070_d(&d);
    d.info.id = g_956bac;
    d.info.w14 = (idx & 0xf) * g_956ba0_fs.cellW;
    d.info.w16 = ((idx >> 4) & 0xf) * g_956ba0_fs.cellH;
    d.info.w18 = g_956ba0_fs.cellW + d.info.w14;
    d.info.w1a = g_956ba0_fs.cellH + d.info.w16;
    d.sx = g_956bc4;
    d.sy = g_956bc8;
    d.x = (float)g_956ba0_fs.x;
    d.y = (float)g_956ba0_fs.y;
    d.extra = g_956bcc;
    FUN_42cfe0(&d, (float)g_956bd0);
}

// NONMATCHING: same 16-bit cell size handling as FUN_42c720; field store order differs
void FUN_42c860(char c)
{
    Draw_42d280 d;
    if (!g_956ba0_i || c == '\n' || c == ' ')
        return;
    int idx = (unsigned char)c - g_956bd4;
    int row = (idx >> 4) & 0xf;
    int col = idx & 0xf;
    int kern = 0;
    if (g_956ba4)
        kern = (int)(-g_956ba4[idx * 2] * g_956bc4);
    memset(&d, 0, sizeof(d));
    d.info.id = g_956bac;
    d.info.w16 = g_956ba0_fs.cellH * row;
    d.info.w1a = g_956ba0_fs.cellH + d.info.w16;
    d.sx = g_956bc4;
    d.info.w14 = g_956ba0_fs.cellW * col;
    d.info.w18 = g_956ba0_fs.cellW + d.info.w14;
    d.sy = g_956bc8;
    d.x = (float)g_956ba0_fs.x + kern;
    d.y = (float)g_956ba0_fs.y;
    d.extra = g_956bcc;
    int right = (int)((float)(d.info.w18 - d.info.w14) + d.x);
    if (d.x < (float)g_95b21c)
    {
        if (right <= g_95b21c)
            return;
        d.info.w14 += (int)((float)g_95b21c - d.x);
        d.x = (float)g_95b21c;
    }
    if (right > g_76f7e4)
    {
        if (!((float)g_76f7e4 > d.x))
            return;
        d.info.w18 += g_76f7e4 - right;
    }
    FUN_42cfe0(&d, (float)g_956bd0);
}

void FUN_42ccc0(char c)
{
    FUN_42c720(c);
    FUN_42c5a0(c);
}
KEEP_FUNCTION(FUN_42ccc0)

void FUN_42cce0(const char *fmt, ...)
{
    char buf[256];
    va_list args;
    va_start(args, fmt);
    _vsnprintf(buf, sizeof(buf), fmt, args);
    FUN_42c390(buf);
    for (char *p = buf; *p; p++)
    {
        FUN_42c720(*p);
        Advance_42c5a0(*p);
    }
    g_956bd8 = 1;
}
KEEP_FUNCTION(FUN_42cce0)

void FUN_42cdd0(const char *fmt, ...)
{
    char buf[256];
    va_list args;
    va_start(args, fmt);
    _vsnprintf(buf, sizeof(buf), fmt, args);
    g_956bd8 |= 0x100;
    FUN_42c390(buf);
    for (char *p = buf; *p; p++)
    {
        FUN_42c860(*p);
        FUN_42c610(p[0], p[1]);
    }
    g_956bd8 = 1;
}
KEEP_FUNCTION(FUN_42cdd0)

static inline int CharWidth_42ce70(char c, char next)
{
    if (c == '\n' || c == 0)
        return 0;
    if (c == ' ')
        return (int)(g_956ba0_fs.cellW * g_956bc4 * 0.3f);
    return (int)(FUN_42c410((Obj_42c410 *)g_956ba0, (unsigned char)c, (const signed char *)(unsigned char)next) + g_956bdc);
}

void FUN_42ce70(int width, const char *fmt, ...)
{
    char buf[256];
    int w = 0;
    va_list args;
    va_start(args, fmt);
    _vsnprintf(buf, sizeof(buf), fmt, args);
    g_956bd8 |= 0x100;
    FUN_42c390(buf);
    for (char *p = buf; *p; p++)
    {
        w += CharWidth_42ce70(p[0], p[1]);
        if (w > width)
            break;
        FUN_42c860(p[0]);
        FUN_42c610(p[0], p[1]);
    }
    g_956bd8 = 1;
}
KEEP_FUNCTION(FUN_42ce70)

struct FontState_429b60
{
    int v[0x13];
};
extern FontState_429b60 g_956ba0_st;
extern void *g_956c00_l[21];
extern void *g_95b218;
extern void *g_89bd60;
void FUN_42de60();
void FUN_429820();
void FUN_42dcc0();
long __stdcall FUN_4393fa(void *device, void **sprite);

void FUN_429b60()
{
    FUN_42de60();
    FUN_429820();
    FUN_4393fa(g_89bd60, &g_95b218);
    for (int i = 0; i < 21; i++)
        g_956c00_l[i] = 0;
    memset(&g_956ba0_st, 0, sizeof(g_956ba0_st));
    g_956bbc = 0x10;
    g_956bbe = 0x10;
    g_956bc4 = 1.0f;
    g_956bc8 = 1.0f;
    g_956ba0_i = 0;
    g_956bcc = 0xffc0c0c0;
    g_956bd0 = 4;
    FUN_42dcc0();
}

struct FontDesc_42ca60
{
    int texture;
    signed char *pairs;
    int f8;
    short cellW;
    short cellH;
    int first;
    int spacing;
    int lineGap;
    short f1c;
};
extern FontDesc_42ca60 *g_76f7b8[10];
extern int g_956ba8;
extern short g_956bc0;
extern short g_956bb0;
extern short g_956bb2;

struct SurfaceDesc_42ca60
{
    int Format;
    int Type;
    unsigned long Usage;
    int Pool;
    int MultiSampleType;
    unsigned long MultiSampleQuality;
    unsigned int Width;
    unsigned int Height;
};

struct Texture_42ca60
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual long __stdcall GetLevelDesc(unsigned int level, SurfaceDesc_42ca60 *desc);
};

struct TexBank_42ca60
{
    int type;
    int pad4;
    Texture_42ca60 **textures;
    char padc[0x20];
};
extern TexBank_42ca60 g_956d88_t[0x4b];
extern Texture_42ca60 *g_956ba0_t;

static inline Texture_42ca60 *GetTexture_42ca60(int handle)
{
    int bank = (handle >> 16) & 0xffff;
    if (bank < 0 || bank >= 0x4b)
        return 0;
    TexBank_42ca60 *b = &g_956d88_t[bank];
    if (b->type != 2)
        return 0;
    return b->textures[handle & 0xffff];
}

void FUN_42ca60(int id)
{
    SurfaceDesc_42ca60 desc;
    FontDesc_42ca60 *f = g_76f7b8[0];
    for (int i = 0; i < 10; i++)
    {
        if (g_76f7b8[i] && g_76f7b8[i]->texture == id)
        {
            f = g_76f7b8[i];
            break;
        }
    }
    g_956ba4 = f->pairs;
    g_956ba8 = f->f8;
    g_956bbc = f->cellW;
    g_956bbe = f->cellH;
    g_956bc0 = f->f1c;
    g_956bdc = (float)f->spacing;
    g_956be0 = (float)f->lineGap;
    g_956bc4 = 1.0f;
    g_956bc8 = 1.0f;
    g_956bac = f->texture;
    g_956ba0_t = GetTexture_42ca60(f->texture);
    if (g_956ba0_t)
    {
        g_956ba0_t->GetLevelDesc(0, &desc);
        g_956bb0 = (short)desc.Width;
        g_956bb2 = (short)desc.Height;
        g_956bd4 = f->first;
        g_956bcc = -1;
        g_956bd8 = 1;
    }
    else
    {
        g_956bb0 = 0;
        g_956bb2 = 0;
    }
}
KEEP_FUNCTION(FUN_42ca60)
