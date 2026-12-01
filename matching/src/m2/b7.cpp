#include "matching.h"
#include <string.h>

struct D3DXMATRIX
{
    float m[16];
};

extern "C" D3DXMATRIX *__stdcall D3DXMatrixTranslation(D3DXMATRIX *, float, float, float);

struct Step_653788
{
    int type;
    char pad[0x24];
    int active;
};

struct Car_4871a0
{
    char pad[0x2dc];
    float f2dc;
    char pad2[0x2f0 - 0x2e0];
    unsigned int flags;
};

extern unsigned char g_82e7d4;
extern Step_653788 *g_653788[];
extern short g_82e7c4;
extern int g_82e7c8;
extern short g_82e7dc;
extern short g_82e7cc;
extern Car_4871a0 *g_799d18;
extern int g_82e7d8;
extern float g_82e7e0;
extern float g_82e7e8;
extern int g_82e7e4;
extern int g_82e7d0;
extern int g_82e7c0;
extern int g_82e7ec;

// NONMATCHING: 3052 schedules the constant stores before the step loop differently.
void FUN_4871a0(unsigned char tutorial)
{
    g_82e7d4 = tutorial;
    Step_653788 *s = g_653788[tutorial];
    g_82e7c4 = 0;
    g_82e7c8 = 0;
    g_82e7dc = 0;
    g_82e7cc = 0;
    Car_4871a0 *c = g_799d18;
    g_82e7d8 = 1;
    g_82e7e0 = 0.0f;
    g_82e7e8 = 0.0f;
    g_82e7e4 = 2;
    g_82e7d0 = 1;
    g_82e7c0 = 1;
    while (s->type != 0x1f)
    {
        s->active = 1;
        s++;
    }
    c->flags = (c->flags & ~0x46) | 0x38;
}

KEEP_FUNCTION(FUN_4871a0)

// NONMATCHING: 3052 keeps 0 in ecx; the EXE uses edx and stores in another order.
void FUN_487240()
{
    if (g_82e7d4 != 0xff)
    {
        Step_653788 *s = g_653788[g_82e7d4];
        while (s->type != 0x1f)
        {
            s->active = 0;
            s++;
        }
    }
    g_799d18->f2dc = 0.0f;
    g_82e7d8 = 0;
    g_82e7e0 = 3.4028235e+38f;
    g_82e7c4 = 0x7fff;
    g_82e7d4 = 0xff;
    g_82e7c8 = 0;
    g_82e7ec = 0;
    g_82e7e4 = 2;
    g_82e7dc = 0;
    g_82e7d0 = 1;
    g_82e7c0 = 1;
    g_82e7cc = 0;
}

KEEP_FUNCTION(FUN_487240)

struct Slot_482af0
{
    int active;
    int pad[3];
};

struct Cam_482920
{
    void FUN_482920();
};

struct View_482af0
{
    char pad[0x7c];
    Cam_482920 *cam;
    int pad80;
    int f84;
    char pad88[0x98 - 0x88];
    Slot_482af0 slots[1];
    int fa8[2];
    int fb0;
    int fb4;
    int fb8;
    int fbc;
    int fc0;
    int fc4;
    int fc8;
    int fcc;
    int fd0;
    int fd4;
    int fd8;
    int fdc;
    int fe0;
    int fe4;
    int fe8;

    void FUN_482af0(int index);
};

// NONMATCHING: the EXE clears the 15 counters through edx in the else branch only; 3052 shares a zero register.
void View_482af0::FUN_482af0(int index)
{
    slots[index].active = 1;
    if (index == 1)
    {
        if (cam)
        {
            cam->FUN_482920();
            f84 = 0;
        }
    }
    else
    {
        fb0 = 0;
        fb4 = 0;
        fb8 = 0;
        fbc = 0;
        fc0 = 0;
        fc4 = 0;
        fc8 = 0;
        fcc = 0;
        fd0 = 0;
        fd4 = 0;
        fd8 = 0;
        fdc = 0;
        fe0 = 0;
        fe4 = 0;
        fe8 = 0;
    }
}

KEEP_METHOD(void, View_482af0, FUN_482af0, (int))

struct Rec_495a60
{
    int key;
    int sub;
    char pad[0x3c];
};

struct Mode_495a60
{
    char pad[0x24];
    int level;
};

extern char g_836398;
extern int g_67e6a4;
extern int g_67e6a8;
extern unsigned char g_7c25b7[][5];
extern Mode_495a60 *g_83637c;
extern char g_836350[];
extern char g_5c1d6c[];
Rec_495a60 *FUN_4f1a90(void *, void *);
unsigned int FUN_4f1ba0(void *, void *);

char FUN_495a60()
{
    if (!g_836398)
        return 0;
    if (g_7c25b7[g_67e6a4][g_67e6a8] < g_83637c->level)
        return 0;
    {
        Rec_495a60 *recs = FUN_4f1a90(g_5c1d6c, g_836350);
        unsigned int n = FUN_4f1ba0(g_5c1d6c, g_836350);
        int next = ++g_67e6a8;
        char found = 0;
        for (unsigned int i = 0; i < n; i++)
        {
            if (recs[i].key == g_67e6a4 && recs[i].sub == next)
            {
                found = 1;
                goto done;
            }
        }
        g_67e6a8 = next - 1;
    done:
        return found;
    }
    return 0;
}

KEEP_FUNCTION(FUN_495a60)

void FUN_4289b0(int, int, D3DXMATRIX *, int);
int FUN_4b1680(int, int);

void FUN_4b17e0(int x, int y, int frame, int digits, int sprite)
{
    D3DXMATRIX m;
    D3DXMatrixTranslation(&m, (float)x, (float)y, 0.0f);
    FUN_4289b0(sprite, frame, &m, 0);
    if (sprite != 0x360009 && sprite != 0x3d0011)
    {
        for (int i = 0; i <= 4; i++)
        {
            int d = FUN_4b1680(digits, i);
            if (d < 15 && d >= 0)
                FUN_4289b0(sprite, frame + 1, &m, d + 0x20);
        }
    }
}

KEEP_FUNCTION(FUN_4b17e0)

struct Ghost_47ee70
{
    int magic;
    int time;
    int pad8;
    int fc;
    char pad10[0x2f - 0x10];
    char course;
    char slot;
    char pad31[0xfd4 - 0x31];
};

extern Ghost_47ee70 *g_81373c_g;
extern char *g_813740;
int FUN_450780();

// NONMATCHING: slot and course loads take swapped registers (eax/edi).
void FUN_47ee70(int *out)
{
    for (int i = 0; i <= FUN_450780(); i++)
    {
        Ghost_47ee70 *list = g_81373c_g;
        if (!list)
            continue;
        Ghost_47ee70 *s = list + i;
        if (s->fc && s->magic == 0x544f4851)
        {
            char c = s->course;
            Ghost_47ee70 *g = (Ghost_47ee70 *)(g_813740 + (c * 2 + s->slot) * 0xfd4);
            int best = 0xfffffff;
            if (g->magic == 0x544f4851 && c == g->course)
                best = g->time;
            out[i] = s->time >= best;
        }
        else
            out[i] = 2;
    }
}

KEEP_FUNCTION(FUN_47ee70)
