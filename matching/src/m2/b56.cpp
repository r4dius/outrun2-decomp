#include "matching.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

struct Vec3_43f730
{
    float x, y, z;
};

struct Hit_43f730
{
    int kind;
    int sound;
    short surface;
    int material;
};

extern short *g_780228[];
int FUN_43ed20(int kind, int mask, Vec3_43f730 *pos, int *index, float *dist, int *miss);
int FUN_44bdd0();
int FUN_44be00();
int FUN_450560(int i);
int FUN_44c940(int key);
int FUN_451350(int);

int FUN_43f730(const Vec3_43f730 *pos, Hit_43f730 *hit, int kind)
{
    float dist;
    Vec3_43f730 v = *pos;
    int miss;
    memset(hit, 0, sizeof(Hit_43f730));
    int r;
    if (kind != 4)
    {
        r = FUN_43ed20(kind, 0x100, &v, &kind, &dist, &miss);
        if (miss == 1)
            return 0;
    }
    else
    {
        r = FUN_43ed20(1, 0x100, &v, &kind, &dist, &miss);
        if (miss == 1)
            return 0;
    }
    hit->kind = r;
    short surface;
    if (kind == -1)
        surface = 0;
    else
        surface = g_780228[r][kind];
    hit->surface = surface;
    if (r == 0)
    {
        hit->material = FUN_44bdd0();
        hit->sound = 0;
        return 1;
    }
    int m = FUN_450560(FUN_44be00());
    hit->material = m;
    int s = FUN_451350(FUN_44c940(m));
    if (s == 0)
    {
        hit->sound = 100;
        return 1;
    }
    hit->sound = s == 1 ? 0x65 : -1;
    return 1;
}

KEEP_FUNCTION(FUN_43f730)

struct Mode_444650
{
    int FUN_564c90();
    virtual void v0(int);
    virtual char v1();
};

struct Game_444650
{
    char pad0[0x48c];
    char started;
    char pad48d[3];
    Mode_444650 *next;
    char queued;

    void FUN_4430b0();
    void FUN_441200(Mode_444650 *m);
    char FUN_441260();
    Mode_444650 *FUN_443eb0(int id);
    void FUN_4440f0(int id);
    void FUN_444650();
};

extern char g_7b17ed;
extern char g_7d68cb;
extern char g_7d68d0;

void Game_444650::FUN_444650()
{
    if (g_7b17ed)
    {
        FUN_4440f0(0x4b);
        g_7b17ed = 0;
    }
    char r = FUN_441260();
    int id;
    if (!r && !g_7d68cb)
        return;
    if (g_7d68cb)
    {
        g_7d68cb = 0;
        g_7d68d0 = 1;
        id = 0xf;
    }
    else
        id = 0xe;
    if (next && id == next->FUN_564c90())
        return;
    Mode_444650 *m = FUN_443eb0(id);
    if (!m)
        return;
    if (queued)
    {
        if (m->FUN_564c90() == 0xf)
        {
            int a = m->FUN_564c90();
            if (a == next->FUN_564c90())
                return;
            if (queued || started)
                FUN_4430b0();
            next = m;
            if (!m->v1())
            {
                FUN_441200(next);
                next = 0;
                return;
            }
        }
        else
        {
            FUN_441200(m);
            return;
        }
    }
    else
    {
        next = m;
        if (!m->v1())
        {
            FUN_441200(next);
            next = 0;
            return;
        }
    }
    queued = 1;
}

KEEP_METHOD(void, Game_444650, FUN_444650, ())

struct Sprite_444e10
{
    void FUN_465860(int, int, int, int, int, int, int, float, float, float, int);
    void FUN_465970();
    void FUN_465250();
};

struct Setup_444e10
{
    int kind;
    int f4;
    int cars[0x80];
    int rest[2];
};

struct Mode_444e10
{
    int FUN_564c90();
    virtual void v0(int);
    virtual char v1();
};

struct Menus_444e10
{
    void FUN_447000(char on, char force);
};

struct Game_444e10
{
    int pad0;
    Setup_444e10 setup;
    char pad214[0x284 - 0x214];
    Mode_444e10 *stack[0x80];
    int count;
    char pad488[0x51c - 0x488];
    Menus_444e10 menus;
    char pad51d[0xce8 - 0x51d];
    int title;
    char pad_cec[4];
    char has_title;
    char title_shown;
    char pad_cf2[2];
    Sprite_444e10 banner;

    Mode_444e10 *FUN_443eb0(int id);
    int FUN_4432b0(int id);
    int FUN_443ff0(int id);
    void FUN_444e10();
};

extern Setup_444e10 g_7b15d8;

void Game_444e10::FUN_444e10()
{
    int i;
    for (i = 0; i < 0x80; i++)
        setup.cars[i] = 0x53;
    setup = g_7b15d8;
    for (i = 0; i < 0x80; i++)
    {
        int id = setup.cars[i];
        if (id >= 0 && id != 0x53)
        {
            Mode_444e10 *m = FUN_443eb0(id);
            if (!m)
                return;
            stack[count] = m;
            count++;
        }
    }
    stack[count - 1]->v1();
    menus.FUN_447000(0, 1);
    menus.FUN_447000(1, 0);
    int top = stack[count - 1]->FUN_564c90();
    title = FUN_4432b0(top);
    has_title = title != -1;
    title_shown = 0;
    int sprite = FUN_443ff0(top);
    if (sprite == -1)
    {
        banner.FUN_465250();
        return;
    }
    banner.FUN_465250();
    banner.FUN_465860(sprite, 0, 0, 0, 0, 0, 0, 1.0f, 1.0f, 1.0f, 0);
    banner.FUN_465970();
}

KEEP_METHOD(void, Game_444e10, FUN_444e10, ())

struct Game_443ff0
{
    char pad0[0xd94];
    char menus_on;

    int FUN_442ec0();
    int FUN_443ff0(int id);
};

Game_443ff0 *FUN_4035f0();

int Game_443ff0::FUN_443ff0(int id)
{
    if (menus_on)
    {
        switch (id)
        {
        case 46:
            return FUN_443ff0(FUN_4035f0()->FUN_442ec0());
        case 0:
        case 1:
        case 21:
        case 24:
            return 0x440094;
        case 2:
            return 0x44008e;
        case 3:
        case 6:
        case 7:
        case 8:
            return 0x440093;
        case 4:
            return 0x440092;
        case 5:
        case 44:
        case 55:
        case 58:
        case 59:
        case 60:
            return 0x44008b;
        case 10:
        case 43:
            return 0x440096;
        case 11:
        case 12:
        case 13:
            return 0x440095;
        case 36:
        case 37:
        case 38:
        case 39:
            return 0x44008f;
        case 48:
        case 49:
        case 50:
        case 51:
        case 52:
        case 53:
        case 57:
            return 0x440090;
        }
    }
    return -1;
}

KEEP_METHOD(int, Game_443ff0, FUN_443ff0, (int))

struct Player_4465e0
{
    char pad0[8];
    int state;
    char pad0c[0x85c - 0xc];
    char ready;
    char pad85d[3];
    float meter;
    char boosted;
    char pad865[3];
    int icon;
};

struct Session_4465e0
{
    char pad0[0x14];
    int count;
    Player_4465e0 *players[8];
};

extern Session_4465e0 *g_7d68ac_hud;
extern int g_59dcb4[];
extern float g_59dccc;
void FUN_429530(int id, float x, float y, int layer, int value);

// NONMATCHING: the EXE converts the meter before loading the icon id
void FUN_4465e0(int x, int y, int layer)
{
    if (!g_7d68ac_hud)
        return;
    char shown = 0;
    for (int i = 0; i < g_7d68ac_hud->count; i++)
    {
        Player_4465e0 *p = g_7d68ac_hud->players[i];
        if (p && p->state == 3 && p->ready)
        {
            if (!shown)
            {
                shown = 1;
                if (p->boosted)
                    FUN_429530(0x4400c2, (float)x, (float)y, layer, 0);
                else
                    FUN_429530(0x4400c3, (float)x, (float)y, layer, 0);
            }
            float v;
            if (p->boosted)
                v = p->meter * 12.0f;
            else
                v = p->meter * g_59dccc;
            FUN_429530(g_59dcb4[p->icon], (float)x, (float)y, layer, (int)v);
        }
    }
}

KEEP_FUNCTION(FUN_4465e0)

struct Pair_448b90
{
    int key;
    int value;
};

struct Dict_448b90
{
    Pair_448b90 e[0xc80];
    int count;
    char sorted;

    __forceinline void Add(const char *s, int value)
    {
        int h = 0;
        for (; *s; s++)
            h = h * 0x83 + (char)toupper(*s);
        e[count].key = h;
        e[count].value = value;
        count++;
        sorted = 0;
    }
};

struct Name_448b90
{
    char *name;
    int value;
};

extern Dict_448b90 g_7cc1e0_dict;
extern int g_7c27f0;
extern int g_7c27f4;
extern int g_7c27f8;
extern char g_5a2798[];
int FUN_44f880(int);
void FUN_44fc60(int, int *, int *, int *);
int FUN_44fd80(const char *, int);

int FUN_448b90()
{
    int r = 1;
    switch (g_7c27f4)
    {
    case 0:
        g_7c27f0 = FUN_44fd80(g_5a2798, 8);
        g_7c27f4 = 1;
        break;
    case 1:
        if (FUN_44f880(g_7c27f0))
        {
            int base;
            int size;
            FUN_44fc60(g_7c27f0, &base, &size, &g_7c27f8);
            for (int i = 0; i < 0x2b; i++)
            {
                ((int *)base)[i] += base;
                for (Name_448b90 *n = ((Name_448b90 **)base)[i]; n->value != -1; n++)
                {
                    n->name += base;
                    g_7cc1e0_dict.Add(n->name, n->value);
                }
            }
            free((void *)base);
            g_7c27f0 = 0;
            g_7c27f4 = 2;
            r = 0;
        }
        break;
    default:
        r = 0;
        break;
    }
    return r;
}

KEEP_FUNCTION(FUN_448b90)

struct Rec_44a940
{
    short id;
    char pad2[6];
    float fade;
    char padc[0xb0 - 0xc];
};

struct Node_44a940
{
    char pad0[0xc];
    float tag;
    float v[3];
    char pad1c[0x2c - 0x1c];
};

extern int g_7d26c4[];
extern int g_7d26cc;
extern float g_59943c;
int *FUN_451890(int i);
int *FUN_449fa0(int i);
int *FUN_449fb0();
Rec_44a940 **FUN_451890_r(int i);
Rec_44a940 **FUN_449fa0_r(int i);
int FUN_44bea0();
void FUN_409f90(int);
void FUN_40a7d0(float *, const float *);
void FUN_40a010();

// NONMATCHING: record loops keep the pointer in eax instead of ecx
void FUN_44a940()
{
    int *dst;
    int k;
    int j;
    for (k = 0; k < 3; k++)
    {
        int *src = (int *)g_7d26c4[k];
        if (!src)
            continue;
        for (j = 0; j < 3; j++)
        {
            switch (k)
            {
            case 0:
                dst = FUN_451890(j);
                break;
            case 1:
                dst = FUN_449fa0(j);
                break;
            case 2:
                *FUN_449fb0() = g_7d26cc;
                break;
            }
            if (k != 2)
                *dst = src[j] + g_7d26c4[k];
        }
    }
    FUN_409f90(FUN_44bea0());
    for (j = 0; j < 3; j++)
    {
        Rec_44a940 *r = *FUN_451890_r(j);
        if (r)
        {
            for (;; r++)
            {
                short id = r->id;
                if (id == -2)
                    continue;
                if (id == -1)
                    break;
                r->fade = g_59943c;
            }
        }
        r = *FUN_449fa0_r(j);
        if (r)
        {
            for (;; r++)
            {
                short id = r->id;
                if (id == -2)
                    continue;
                if (id == -1)
                    break;
                r->fade = g_59943c;
            }
        }
    }
    Node_44a940 *n = *(Node_44a940 **)FUN_449fb0();
    if (n)
    {
        for (;; n++)
        {
            if (n->tag == (-1e+02f))
                continue;
            if (n->tag == (-999.9f))
                break;
            FUN_40a7d0(n->v, n->v);
        }
    }
    FUN_40a010();
}

KEEP_FUNCTION(FUN_44a940)

struct Game_4432b0
{
    char pad0[0x20c];
    int options;

    int FUN_442ec0();
    int FUN_4432b0(int id);
};

int Game_4432b0::FUN_4432b0(int id)
{
    switch (id)
    {
    case 46:
        return FUN_4432b0(FUN_442ec0());
    case 0:
        return -1;
    case 1:
        return 0x440051;
    case 2:
        return 0x440058;
    case 3:
    case 6:
    case 7:
    case 8:
    case 47:
        return 0x440050;
    case 4:
        return 0x44004f;
    case 5:
    case 55:
    case 58:
    case 59:
    case 60:
        return 0x440054;
    case 10:
        return 0x440053;
    case 11:
    case 12:
    case 13:
        return 0x440052;
    case 21:
    case 24:
        return 0x44004a;
    case 36:
        return 0x440040;
    case 37:
        return (options & 3) ? 0x440048 : 0x440049;
    case 38:
        return (options & 3) ? 0x44004b : 0x44004c;
    case 39:
        return (options & 3) ? 0x44005a : 0x44005b;
    case 43:
        return 0x440059;
    case 44:
        return 0x44004e;
    case 49:
    case 50:
    case 51:
    case 52:
    case 53:
    case 57:
        return 0x440056;
    }
    return -1;
}

KEEP_METHOD(int, Game_4432b0, FUN_4432b0, (int))

struct Menus_445be0
{
    void FUN_446cf0();
};

struct Game_445be0
{
    int state;
    char pad4[0x214 - 4];
    int f214;
    int mode;
    int f21c;
    char depth;
    char a[32];
    char b[32];
    char pad261[0x51c - 0x261];
    Menus_445be0 menus;
    char pad51d[0xd98 - 0x51d];
    float prev_time;
    float time;
    float delta;

    void FUN_445500();
    void FUN_441020();
    void FUN_443110();
    void FUN_444840();
    void FUN_445810();
    void FUN_444530();
    void FUN_445a50();
    void FUN_4411a0();
    int FUN_442cb0(int *kind);
    char FUN_445430(int r, int kind);
    void FUN_444350();
    void FUN_444470();
    void FUN_444650();
    int FUN_442d70(int *kind);
    char FUN_4454b0(int r, int kind);
    void FUN_4430b0();
    int FUN_445be0();
};

double FUN_4af500();
extern float g_62812c;

int Game_445be0::FUN_445be0()
{
    prev_time = time;
    time = FUN_4af500() * g_62812c;
    int kind = -1;
    delta = time - prev_time;
    int r;
    switch (mode)
    {
    case 0:
        return 1;
    case 1:
        FUN_445500();
        if (state == 0xe)
            mode = 2;
        break;
    case 2:
        FUN_441020();
        FUN_443110();
        FUN_444840();
        menus.FUN_446cf0();
        FUN_445810();
        FUN_444530();
        FUN_445a50();
        FUN_4411a0();
        r = FUN_442cb0(&kind);
        if (FUN_445430(r, kind))
        {
            FUN_444350();
            return 0;
        }
        break;
    case 4:
        f214 = 0;
        a[depth] = 1;
        b[depth] = 0;
        mode = 3;
        return 1;
    case 3:
        FUN_444470();
        FUN_444650();
        menus.FUN_446cf0();
        r = FUN_442d70(&kind);
        if (FUN_4454b0(r, kind))
        {
            FUN_4430b0();
            return 0;
        }
        break;
    }
    return 1;
}

KEEP_METHOD(int, Game_445be0, FUN_445be0, ())

struct Slot_4485e0
{
    int a;
    int b;
    char used;
    char pad9[0x20 - 9];

    Slot_4485e0()
    {
        used = 0;
        a = 0;
        b = 0;
    }
};

struct Vec5_4485e0
{
    int v[5];

    void Clear()
    {
        v[0] = 0;
        v[1] = 0;
        v[2] = 0;
        v[3] = 0;
        v[4] = 0;
    }
};

struct Obj_4485e0
{
    int id;
    Vec5_4485e0 pos;
    char used;
    char pad19[0x30 - 0x19];

    Obj_4485e0()
    {
        used = 0;
        id = 0;
        pos.Clear();
    }
};

struct Flag_4485e0
{
    int id;
    char used;
    char pad5[0x1c - 5];

    Flag_4485e0()
    {
        used = 0;
        id = 0;
    }
};

struct Path_4485e0
{
    int id;
    int v[15];
    char used;
    char pad41[0x58 - 0x41];

    Path_4485e0()
    {
        used = 0;
        id = 0;
        memset(v, 0, sizeof(v));
    }
};

struct Track_4485e0
{
    char data[0xb0];

    Track_4485e0();
};

struct World_4485e0
{
    int id;
    char pad4[0x18 - 4];
    Slot_4485e0 a1[100];
    Slot_4485e0 a2[20];
    Slot_4485e0 a3[100];
    Slot_4485e0 a4[100];
    Obj_4485e0 b1[200];
    Flag_4485e0 c1[0x26c];
    Path_4485e0 d1[40];
    Obj_4485e0 b2[200];
    Flag_4485e0 c2[0x26c];
    char pad10878[0x10924 - 0x10878];
    Track_4485e0 tracks[4];

    __declspec(dllexport) World_4485e0();
};

// NONMATCHING: the EXE keeps one zero register for all member stores and loops by count
World_4485e0::World_4485e0() : id(-1)
{
}
