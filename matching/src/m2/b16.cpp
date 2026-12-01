#include "matching.h"

struct Member_48d570
{
    char b0;
    char pad1[0x400 - 1];
    int f400;
    int f404;
    int f408;
    int f40c;
    int f410;
    int f414;
    int f418;
    char b41c;
    char pad41d[3];
    unsigned int f420;
    float f424;
    float f428;
    float f42c;
    float f430;
    int f434;

    __declspec(dllexport) Member_48d570();
};

struct Text_48d6d0
{
    virtual void v0();
    virtual void v1();

    void FUN_48f2d0(Member_48d570 *s);
};

struct Dialog_48d6d0
{
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
};

extern float g_65771c;
extern float g_657720;
extern float g_657730;
extern float g_657734;
extern int g_8303e0;
extern char g_6255d5[];

struct Screen_48d6d0
{
    char pad[0x4d0];
    int f4d0;
    Text_48d6d0 text;
    char pad4d8[0x960 - 0x4d8];
    Dialog_48d6d0 dialog;

    bool FUN_48d6d0();
};

bool Screen_48d6d0::FUN_48d6d0()
{
    f4d0 = 0;
    text.v1();
    Member_48d570 m;
    m.f40c = (int)(g_65771c + 10.0f);
    m.f414 = (int)(g_657720 + 10.0f);
    m.f410 = (int)(g_657730 + g_65771c - 10.0f);
    m.f418 = (int)(g_657734 + g_65771c - 10.0f);
    text.FUN_48f2d0(&m);
    int style = 0x11;
    if (g_8303e0)
    {
        style = g_8303e0;
        g_8303e0 = 0;
    }
    dialog.FUN_48d0c0(g_6255d5, g_6255d5, 0, g_65771c, g_657720, g_657730, g_657734, style, 0);
    return true;
}

KEEP_METHOD(bool, Screen_48d6d0, FUN_48d6d0, ())

struct Rect_491e70
{
    int x0, y0, x1, y1;
};

struct Source_491e70
{
    int count;
    char pad4[0x20 - 4];
    char name[1];
};

struct Clip_491e70
{
    char FUN_48f980(Rect_491e70 r);
};

extern Clip_491e70 g_659930;

struct Item_491e70
{
    Source_491e70 *source;
    void *owner;
    Item_491e70 *parent;
    const char *name;
    Rect_491e70 rect;
    int pad20[2];
    bool has_source;
    char visible;
    bool has_owner;
    bool orphan;
    bool filled;
    char b2d;
    char b2e;
    char b2f;
    char b30;
    char b31;
    char b32;
    char b33;
    char b34;
    char b35;
    char b36;
    char b37;

    void FUN_491e70(Source_491e70 *source, void *owner, Item_491e70 *parent, Rect_491e70 rect);
};

void Item_491e70::FUN_491e70(Source_491e70 *source, void *owner, Item_491e70 *parent, Rect_491e70 rect)
{
    this->source = source;
    this->owner = owner;
    this->parent = parent;
    if (source)
    {
        has_source = 1;
        name = source->name;
    }
    else
    {
        has_source = 0;
        if (parent)
            name = (const char *)parent;
        else
            name = g_6255d5;
    }
    this->rect = rect;
    visible = g_659930.FUN_48f980(rect);
    has_owner = owner != 0;
    orphan = parent && !owner;
    filled = source && source->count;
    b2d = 0;
    b2e = 0;
    b30 = 0;
    b31 = 0;
    b32 = 0;
    b33 = 0;
    b34 = 0;
    b35 = 0;
    b36 = 0;
    if (parent && (owner || !source))
        b2e = parent->orphan;
    b2f = 0;
    b37 = 0;
    if (visible || has_owner)
    {
        b2d = 0;
        b30 = 0;
    }
}

KEEP_METHOD(void, Item_491e70, FUN_491e70, (Source_491e70 *, void *, Item_491e70 *, Rect_491e70))

struct Elem_492410
{
    char pad[0x18];
    int a;
    int b;
    char pad20[0x88 - 0x20];
};

struct Group_492410
{
    char pad[8];
    int type;
    char padc[0x18 - 0xc];
    int count;
    char pad1c[4];
    Elem_492410 elems[1];
};

struct Mgr_492410
{
    char pad[5];
    char active;
    char pad6[0x14 - 6];
    int count;
    Group_492410 *groups[16];
    Group_492410 *current;
};

extern Mgr_492410 *g_7d68ac_m492410;
extern Mgr_492410 g_98a650;
extern int g_7dd130;
extern Elem_492410 g_7dcbe0[];

// NONMATCHING: EXE compares stack args each iteration and keeps the inner count in ebp
void __stdcall FUN_492410(int a, int b, int, int, Group_492410 **group, Elem_492410 **elem)
{
    Mgr_492410 *m = g_7d68ac_m492410;
    if (m == &g_98a650 && m->active)
    {
        for (int i = 0; i < g_7d68ac_m492410->count; i++)
        {
            Group_492410 *g = g_7d68ac_m492410->groups[i];
            *group = g;
            if (g->type == 0 || g->type == 7)
                continue;
            if (g == g_7d68ac_m492410->current)
                continue;
            for (int j = 0; j < (*group)->count; j++)
            {
                Elem_492410 *e = &(*group)->elems[j];
                *elem = e;
                if (a == e->a && b == e->b)
                    return;
            }
        }
        for (int k = 0; k < g_7dd130; k++)
        {
            Elem_492410 *e = &g_7dcbe0[k];
            *elem = e;
            if (a == e->a && b == e->b)
            {
                *group = 0;
                return;
            }
        }
    }
    *group = 0;
    *elem = 0;
}

KEEP_FUNCTION(FUN_492410)

struct Stage_7f2548
{
    char pad[0x38];
    char flags[6];
    char pad3e[0x44 - 0x3e];
};

struct Tune_45d360
{
    char pad[0x2438];
    float grip;
};

struct Me_45d360
{
    char pad[0x260];
    unsigned short time;
    char pad262[0x2b4 - 0x262];
    Tune_45d360 *tune;
};

extern Me_45d360 *g_799d18_m45d360;
extern Stage_7f2548 g_7f2548_s45d360[];
extern short g_7f1c5a;
extern short g_7f1c5c;
extern short g_7f1c60;
extern int g_7f1c54;
double FUN_4505f0(int);


int FUN_45d360(int stage)
{
    Me_45d360 *me = g_799d18_m45d360;
    Stage_7f2548 *s = &g_7f2548_s45d360[stage];
    for (int i = 0; i < 6; i++)
    {
        char f = s->flags[i];
        if (f)
            return 0;
    }
    float t = (float)(me->time - g_7f1c5a);
    float ta = t * 0.7f;
    int a = (int)((float)g_7f1c5c / (ta * 0.2f));
    if (a > 5)
        a = 5;
    float tb = t * 0.8f;
    int b = (int)((float)g_7f1c60 / (tb * 0.2f));
    if (b > 5)
        b = 5;
    if (a > b)
        b = a;
    g_7f1c54 = g_7f1c54 + b * 10;
    float f = FUN_4505f0(stage);
    float v = me->tune->grip * f;
    if (v > 250.0f)
        g_7f1c54 = g_7f1c54 + (int)(v - 250.0f) * 2;
    return g_7f1c54;
}

KEEP_FUNCTION(FUN_45d360)

struct Car_46dd00
{
    int id;
    unsigned int flags;
    char pad8[0x14 - 8];
    float x;
    float y;
    float z;
};

struct Entry_46dd00
{
    Car_46dd00 *car;
    char pad[0x38];
};

extern Entry_46dd00 g_799d18_e46dd00[24];
extern unsigned char g_79fb50[];
extern float g_802af0[24][24];
float FUN_449380(float);

// NONMATCHING: register allocation: EXE keeps i in ecx with entry pointer on the stack
void FUN_46dd00()
{
    Entry_46dd00 *ea = g_799d18_e46dd00;
    for (int i = 0; i < 24; i++, ea++)
    {
        if ((g_79fb50[i] & 3) != 2)
            continue;
        Car_46dd00 *a = ea->car;
        a->flags = ((a->flags * 2 | a->flags) * 2 ^ a->flags) & 0x40000 ^ a->flags;
        Entry_46dd00 *eb = g_799d18_e46dd00;
        for (int j = 0; j < 24; j++, eb++)
        {
            if (i <= j && (g_79fb50[j] & 3) == 2)
            {
                Car_46dd00 *b = eb->car;
                if (i == j)
                {
                    g_802af0[a->id][b->id] = 0.0f;
                }
                else
                {
                    float dx = a->x - b->x;
                    float dz = a->z - b->z;
                    float d = FUN_449380(dx * dx + dz * dz);
                    g_802af0[b->id][a->id] = d;
                    g_802af0[a->id][b->id] = d;
                }
            }
        }
    }
}

KEEP_FUNCTION(FUN_46dd00)

struct Point_481650
{
    int f0;
    float y;
    int pad[8];
};

struct Path_481650
{
    Point_481650 *points;
    int f4;
};

extern "C" void *malloc(unsigned int);
Point_481650 *FUN_4f03e0(int);
void FUN_440d10(int);
void FUN_440d50(int);
void FUN_440d30();
void FUN_440d70();

struct Track_481650
{
    char pad[0x174];
    int count;
    int capacity;

    int FUN_481650(Path_481650 **out);
};

int Track_481650::FUN_481650(Path_481650 **out)
{
    count = 0;
    Point_481650 *src = FUN_4f03e0(0);
    capacity = 250;
    if (src)
    {
        for (int i = 0; i < capacity; i++)
        {
            if (-10000.0f > src[i].y)
                break;
            count++;
        }
    }
    FUN_440d10(0);
    FUN_440d50(0);
    Point_481650 *buf = (Point_481650 *)malloc(capacity * sizeof(Point_481650) + 0x30);
    Path_481650 *path = (Path_481650 *)&buf[capacity + 1];
    path->points = buf;
    path->f4 = 0;
    *out = path;
    FUN_440d30();
    FUN_440d70();
    Point_481650 *dst = (*out)->points;
    for (int i = 0; i < capacity; i++)
        dst[i].y = -10001.0f;
    int n;
    for (n = 0; n < count; n++)
        dst[n] = src[n];
    dst[n].y = -99999.9f;
    return 0;
}

KEEP_METHOD(int, Track_481650, FUN_481650, (Path_481650 **))

extern int g_8a8cdc;
extern int g_836d10;
extern int g_67f614;
void FUN_4999f0();
void FUN_43f8c0(int);
void FUN_450230(int);
void FUN_455730();
void FUN_44fd00();
void FUN_42ebf0();
void FUN_4489f0();
void FUN_4489c0();
void FUN_44c3d0();
void FUN_44a1a0();
void FUN_43de50(int);
void FUN_4f11b0(int);
void FUN_4f0600(int);
void FUN_46fc30(int);
void FUN_4f2210();
void FUN_42dfd0();
void FUN_429a10();
void FUN_47ed40();
void FUN_465fa0();
void FUN_45aef0();
void FUN_451a00();
void FUN_4276b0();
void FUN_49ad00();
int FUN_428440(int, int, int, int);

void FUN_49b190()
{
    if (g_8a8cdc)
        return;
    switch (g_836d10)
    {
    case 0:
        FUN_49ad00();
        g_67f614 = FUN_428440(0x480000, 3, 0x28, 0x3b);
        g_836d10 = 1;
        break;
    case 1:
        FUN_44fd00();
        FUN_42ebf0();
        FUN_4489f0();
        FUN_4489c0();
        FUN_44c3d0();
        FUN_44a1a0();
        FUN_43de50(0);
        FUN_43de50(1);
        FUN_43de50(2);
        FUN_43de50(3);
        FUN_4f11b0(0);
        FUN_4f11b0(1);
        FUN_4f11b0(2);
        FUN_4f0600(0);
        FUN_4f0600(1);
        FUN_4f0600(2);
        FUN_46fc30(0);
        FUN_46fc30(1);
        FUN_4f2210();
        FUN_42dfd0();
        FUN_429a10();
        FUN_47ed40();
        FUN_465fa0();
        FUN_45aef0();
        FUN_451a00();
        FUN_4276b0();
        g_836d10 = 2;
        break;
    case 2:
        FUN_4999f0();
        FUN_43f8c0(0xd);
        FUN_450230(0);
        FUN_455730();
        break;
    }
}

KEEP_FUNCTION(FUN_49b190)

struct Rank_46f990
{
    int team;
    int pad4;
    short pos;
    short pad;
    int key;
};

extern int g_80fb14;
extern short g_804388;
int FUN_46c500();
int FUN_46f920(Rank_46f990 *, Rank_46f990 *);
int FUN_44c940(int);
unsigned short FUN_43d470(int);

// NONMATCHING: team==0 path must push literal 0 then jump into the shared call (cross-jump); team regs edx/ecx swapped
int FUN_46f990(Rank_46f990 *a, Rank_46f990 *b)
{
    if ((g_80fb14 && g_804388 > 0) || FUN_46c500())
        return FUN_46f920(a, b);
    int la = FUN_44c940(a->key);
    int lb = FUN_44c940(b->key);
    int d = la - lb;
    if (d > 1)
        return 100000;
    if (d < -1)
        return -100000;
    if (a->team == b->team)
    {
        if (a->key == b->key)
            return a->pos - b->pos;
        return la > lb ? 100000 : -100000;
    }
    if (a->key == b->key)
    {
        if (a->team == 0)
            goto behind;
        return FUN_43d470(b->team) + (a->pos - b->pos) + 1;
    }
    if (g_80fb14 && a->team == 1)
    {
    behind:
        return a->pos - b->pos - FUN_43d470(a->team) - 1;
    }
    return FUN_43d470(b->team) + (a->pos - b->pos) + 1;
}

KEEP_FUNCTION(FUN_46f990)
