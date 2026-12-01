// Course zones, vector helpers and the ghost loader.
#include "matching.h"

struct Node_482010
{
    void *data;
    Node_482010 *next;
};

struct List_482010
{
    char pad0[0xc];
    Node_482010 *head;
    int f10;
    Node_482010 *cur;

    void *first()
    {
        cur = head;
        return cur ? cur->data : 0;
    }
    void *next()
    {
        if (!cur)
            return 0;
        cur = cur->next;
        if (!cur)
            return 0;
        return cur->data;
    }
};

struct Zone_482010
{
    short lo;
    short hi;
    int kind;
    int level;
};

struct Car_482010
{
    char pad0[0x5c];
    int f5c;
    int f60;
    short pos;
};

struct Event_4819c0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void FUN_start();

    int f4;
    int kind;
};

struct Track_4819c0
{
    char pad0[0x58];
    int *mode;
};

struct Screen_482140
{
    char pad0[0x78];
    List_482010 *events;
    List_482010 *zones;
    Zone_482010 *zone;
    char pad84[0x7660 - 0x84];
    Car_482010 *car;

    void FUN_482010();
};

void Screen_482140::FUN_482010()
{
    Zone_482010 *z;
    if (!car)
        return;
    if (car->f5c)
    {
        zone = 0;
        return;
    }
    if (zone && zone->level < 7)
        return;
    z = (Zone_482010 *)zones->first();
    zone = 0;
    for (; z; z = (Zone_482010 *)zones->next())
    {
        int pos = car->pos;
        if (pos > z->lo - 0x20 && pos < z->hi + 0x1e)
            zone = z;
    }
}
KEEP_METHOD(void, Screen_482140, FUN_482010, ())

struct Menu_7f9460
{
    char pad0[0x78];
    List_482010 *events;
    List_482010 *zones;
    Track_4819c0 *track;
    char pad84[0x7660 - 0x84];
    Car_482010 *car;

    void FUN_4819c0();
};

void Menu_7f9460::FUN_4819c0()
{
    Event_4819c0 *e;
    int found;
    if (!track || !car || !track->mode || *track->mode != 0x18 || !events)
        return;
    e = (Event_4819c0 *)events->first();
    found = 0;
    while (e)
    {
        if (found)
            break;
        if (e->kind == 0x18)
            found = 1;
        else
            e = (Event_4819c0 *)events->next();
    }
    if (found)
        e->FUN_start();
}
KEEP_METHOD(void, Menu_7f9460, FUN_4819c0, ())

struct Vec3_46e380
{
    float x;
    float y;
    float z;
};

float FUN_40f0e0_v(const Vec3_46e380 *v);
void FUN_40f050_v(Vec3_46e380 *out, const Vec3_46e380 *v, float s);
float FUN_40efd0_v(const Vec3_46e380 *a, const Vec3_46e380 *b);

float FUN_46e380(const Vec3_46e380 *a, const Vec3_46e380 *b)
{
    Vec3_46e380 na;
    Vec3_46e380 nb;
    float len = FUN_40f0e0_v(a);
    if (0.01f > len)
        return 0.0f;
    FUN_40f050_v(&na, a, 1.0f / len);
    len = FUN_40f0e0_v(b);
    if (0.01f > len)
        return 0.0f;
    FUN_40f050_v(&nb, b, 1.0f / len);
    return FUN_40efd0_v(&na, &nb);
}

extern int g_7f1960;
extern int g_7f1974;
extern int g_7f196c;
extern int g_63e770[];
extern char g_7f1958[];
extern char g_7f1970[];
extern char g_7f1964[];
int FUN_44fd80(int, int);
int FUN_44f880(int);
void FUN_44fc60(int, int, int, int);

int FUN_45ae40(int index)
{
    int r = 1;
    switch (g_7f1960)
    {
    case 1:
        if (FUN_44f880(g_7f1974))
        {
            FUN_44fc60(g_7f1974, (int)g_7f1958, (int)g_7f1970, (int)g_7f1964);
            g_7f1974 = 0;
            g_7f1960 = 2;
            r = 0;
        }
        break;
    case 0:
        g_7f1974 = FUN_44fd80(g_63e770[index], 9);
        g_7f1960 = r;
        break;
    default:
        r = 0;
        break;
    }
    return r;
}
KEEP_FUNCTION(FUN_45ae40)

int FUN_45aec0()
{
    if (g_7f1960 != 2)
        FUN_45ae40(g_7f196c);
    return 1;
}
KEEP_FUNCTION(FUN_45aec0)
