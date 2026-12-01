// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
// Sprite drawing through the matrix stack (x87 code).

struct D3DXMATRIX
{
    float m[16];
};
struct __declspec(align(16)) Matrix16_428a10
{
    float m[16];
};
extern "C" D3DXMATRIX *__stdcall D3DXMatrixTranslation(D3DXMATRIX *, float, float, float);
extern "C" D3DXMATRIX *__stdcall D3DXMatrixScaling(D3DXMATRIX *, float, float, float);
extern "C" D3DXMATRIX *__stdcall D3DXMatrixRotationZ(D3DXMATRIX *, float);
extern "C" D3DXMATRIX *__stdcall D3DXMatrixMultiply(D3DXMATRIX *, const D3DXMATRIX *, const D3DXMATRIX *);
extern D3DXMATRIX *g_89b564;
extern int g_89b568;

struct SpritePart_428a10
{
    char pad[0x4c];
};

struct Sprite_428a10
{
    short w;
    short h;
    char pad4[0x18];
    int count;
    SpritePart_428a10 *parts;
};

extern void **g_9568b8[];
extern int g_986b28;
extern int g_9564f4;
extern int g_9564f8;
extern float g_9564e0;
extern float g_9564e4;
extern float g_9564e8;

Sprite_428a10 *FUN_48bd20_s(void *);
int FUN_48bcf0_s(Sprite_428a10 *, float);
void FUN_409ef0();
void FUN_429350(SpritePart_428a10 *, float, float, int);

void FUN_428ea0(Sprite_428a10 *s, float scale, float angle)
{
    Matrix16_428a10 t;
    int w = s->w;
    int h = s->h;
    float hw = w * 0.5f;
    float hh = h * 0.5f;
    D3DXMATRIX *g = g_89b564;
    g->m[1] = g->m[2] = g->m[3] = g->m[4] = g->m[6] = g->m[7] =
        g->m[8] = g->m[9] = g->m[11] = g->m[12] = g->m[13] = g->m[14] = 0.0f;
    g->m[0] = g->m[5] = g->m[10] = g->m[15] = 1.0f;
    D3DXMatrixTranslation((D3DXMATRIX *)&t, 320.0f - hw, 240.0f - hh, 0);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&t, g_89b564);
    D3DXMatrixTranslation((D3DXMATRIX *)&t, hw, hh, 0);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&t, g_89b564);
    D3DXMatrixRotationZ((D3DXMATRIX *)&t, angle);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&t, g_89b564);
    D3DXMatrixScaling((D3DXMATRIX *)&t, scale, scale, 1.0f);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&t, g_89b564);
    D3DXMatrixTranslation((D3DXMATRIX *)&t, -hw, -hh, 0);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&t, g_89b564);
    g_9564e0 = angle;
    g_9564e4 = scale;
    g_9564e8 = scale;
}

void FUN_429460(Sprite_428a10 *s, float t, float alpha, int colour)
{
    if (FUN_48bcf0_s(s, t))
    {
        for (int i = s->count - 1; i >= 0; i--)
            FUN_429350(&s->parts[i], t, alpha, colour);
    }
}

// NONMATCHING: EXE masks the low half of id before the range checks
void FUN_428a10(unsigned int id, const D3DXMATRIX *m, int colour, int frame, float alpha, float scale, float angle)
{
    int hi = id >> 16;
    int lo = id & 0xffff;
    if (hi < 0x20 || hi >= 0x4b || hi < 0 || !g_9568b8[hi])
        return;
    {
        void *d = g_9568b8[hi][lo];
        Sprite_428a10 *s = FUN_48bd20_s(d);
        if (s)
        {
            g_986b28 = 0;
            FUN_409ef0();
            FUN_428ea0(s, scale, angle);
            if (m)
                D3DXMatrixMultiply(g_89b564, g_89b564, m);
            FUN_429460(s, (float)frame, alpha, colour);
            if (--g_89b568 >= 0)
                g_89b564--;
        }
    }
}

// NONMATCHING: EXE masks the low half of id before the range checks
void FUN_428af0(unsigned int id, const D3DXMATRIX *m, int frame, float alpha, float scale, float angle, int mode)
{
    int hi = id >> 16;
    int lo = id & 0xffff;
    if (hi < 0 || hi >= 0x4b || !g_9568b8[hi])
        return;
    {
        void *d = g_9568b8[hi][lo];
        Sprite_428a10 *s = FUN_48bd20_s(d);
        if (s)
        {
            g_986b28 = 0;
            if (mode == 0)
                g_9564f4 = 1;
            else
                g_9564f8 = 1;
            FUN_409ef0();
            FUN_428ea0(s, scale, angle);
            if (m)
                D3DXMatrixMultiply(g_89b564, g_89b564, m);
            FUN_429460(s, (float)frame, alpha, 0);
            if (--g_89b568 >= 0)
                g_89b564--;
            g_9564f4 = 0;
            g_9564f8 = 0;
        }
    }
}

void FUN_429010(Sprite_428a10 *s, const D3DXMATRIX *m)
{
    Matrix16_428a10 t;
    int w = s->w;
    int h = s->h;
    float hw = w * 0.5f;
    float hh = h * 0.5f;
    D3DXMATRIX *g = g_89b564;
    g->m[1] = g->m[2] = g->m[3] = g->m[4] = g->m[6] = g->m[7] =
        g->m[8] = g->m[9] = g->m[11] = g->m[12] = g->m[13] = g->m[14] = 0.0f;
    g->m[0] = g->m[5] = g->m[10] = g->m[15] = 1.0f;
    D3DXMatrixTranslation((D3DXMATRIX *)&t, 320.0f - hw, 240.0f - hh, 0);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&t, g_89b564);
    D3DXMatrixTranslation((D3DXMATRIX *)&t, hw, hh, 0);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&t, g_89b564);
    D3DXMatrixMultiply(g_89b564, m, g_89b564);
    D3DXMatrixTranslation((D3DXMATRIX *)&t, -hw, -hh, 0);
    D3DXMatrixMultiply(g_89b564, (D3DXMATRIX *)&t, g_89b564);
    g_9564e0 = 0;
    g_9564e4 = 1.0f;
    g_9564e8 = 1.0f;
}

struct Particle_428170
{
    int active;
    int visible;
    int pad8;
    float frame;
    int state;
    int colour;
    char pad18[0x14];
    int value;
    D3DXMATRIX m;
    int pad70;
    Sprite_428a10 *sprite;
    int pad78;
};
extern Particle_428170 g_95e028_p[21][64];
extern int g_956558[21];
extern int g_7551b4;
extern int g_89b56c;

// NONMATCHING: EXE biases the particle pointer to the value field (+0x2c); same code otherwise
void FUN_428170()
{
    int *cnt = g_956558;
    for (int grp = 0; grp < 21; grp++, cnt++)
    {
        int n = *cnt;
        int k = 0;
        Particle_428170 *e = g_95e028_p[grp];
        for (int j = 0; n > k; j++, e++)
        {
            if (j >= 64)
                break;
            if (e->active && e->visible)
            {
                g_7551b4 = e->value;
                Sprite_428a10 *s = e->sprite;
                if (!s)
                    return;
                g_986b28 = 0;
                if (++g_89b568 < g_89b56c)
                {
                    D3DXMATRIX *top = g_89b564;
                    top[1] = top[0];
                    g_89b564 = top + 1;
                }
                FUN_429010(s, &e->m);
                FUN_429460(s, e->frame, 1.0f, e->colour);
                if (--g_89b568 >= 0)
                    g_89b564--;
                if (e->state == 4)
                {
                    e->active = 0;
                    (*cnt)--;
                }
                k++;
            }
        }
    }
}
KEEP_FUNCTION(FUN_428170)

void FUN_428980(unsigned int id, int colour, const D3DXMATRIX *m)
{
    FUN_428a10(id, m, colour, 1, 1.0f, 1.0f, 0);
}

void FUN_4289b0(unsigned int id, int colour, const D3DXMATRIX *m, int frame)
{
    FUN_428a10(id, m, colour, frame, 1.0f, 1.0f, 0);
}

void FUN_4289e0(unsigned int id, int colour, const D3DXMATRIX *m, int frame, float scale)
{
    FUN_428a10(id, m, colour, frame, 1.0f, scale, 0);
}

void FUN_428ac0(unsigned int id, const D3DXMATRIX *m, int frame, float scale, float angle, int mode)
{
    FUN_428af0(id, m, frame, 1.0f, scale, angle, mode);
}

void FUN_429530(unsigned int id, float x, float y, int colour, int frame)
{
    D3DXMATRIX t;
    D3DXMatrixTranslation(&t, x, y, 0);
    FUN_428a10(id, &t, colour, frame, 1.0f, 1.0f, 0);
}

void FUN_429580(unsigned int id, float x, float y, int colour, int frame, float alpha)
{
    D3DXMATRIX t;
    D3DXMatrixTranslation(&t, x, y, 0);
    FUN_428a10(id, &t, colour, frame, alpha, 1.0f, 0);
}

KEEP_FUNCTION(FUN_428980)
KEEP_FUNCTION(FUN_4289b0)
KEEP_FUNCTION(FUN_4289e0)
KEEP_FUNCTION(FUN_428ac0)
KEEP_FUNCTION(FUN_429530)
KEEP_FUNCTION(FUN_429580)
