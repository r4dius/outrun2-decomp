#include "matching.h"

struct Vec3_b19
{
    float x, y, z;
};

struct Mat_b19
{
    float m[16];
};

float __fastcall FUN_4493a0(int);
float FUN_449360(float);
void FUN_409f30();
void FUN_409ef0();
void FUN_40a010();
void FUN_40a020();
void FUN_40a240();
void FUN_40a250(Vec3_b19 *);
void FUN_40a290(float, float, float);
void FUN_40a2d0(Vec3_b19 *);
void FUN_40a360(float, float, float);
void FUN_40a410(float);
void FUN_40a3e0(float);
void FUN_40a440(float);
void FUN_40a7d0(Vec3_b19 *, Vec3_b19 *);
void FUN_40a0d0(Mat_b19 *);
void FUN_449800(Vec3_b19 *, Vec3_b19 *);

struct Item_45b3d0
{
    int id;
    char pad4[0x28 - 4];
    Vec3_b19 pos[2];
    char pad40[0x4c - 0x40];
    int shown[2];
    char pad54[4];
    short angle;
    char pad5a[2];
};

struct Pool_45b3d0
{
    Item_45b3d0 items[32];
};

Pool_45b3d0 *FUN_46ef00();
void FUN_4044a0();
void FUN_4044e0(int);
void FUN_4044c0();
void FUN_4052b0();
void FUN_4052c0();
void FUN_405360(void *, int, int, int, int, int);
extern char g_57002f[];

void FUN_45b3d0()
{
    Pool_45b3d0 *pool = FUN_46ef00();
    FUN_4044a0();
    FUN_4044e0(9);
    FUN_409ef0();
    FUN_4052b0();
    Item_45b3d0 *it = pool->items;
    for (int i = 0; i < 32; i++, it++)
    {
        if (it->id == 0x19a)
            continue;
        float angle = FUN_4493a0(it->angle * 0x444) * 9.58738019e-05f;
        float lift = FUN_449360(angle) * 0.5f + 1.0f;
        float scale = 1.0f / lift;
        for (int j = 0; j < 2; j++)
        {
            if (it->shown[j] == 0)
                continue;
            FUN_40a020();
            FUN_40a290(it->pos[j].x, it->pos[j].y + lift, it->pos[j].z);
            FUN_40a410(angle);
            FUN_40a360(scale, 1.0f, scale);
            FUN_405360(g_57002f, 0, 0, 0, -1, 0);
        }
    }
    FUN_4052c0();
    FUN_40a010();
    FUN_4044c0();
}

KEEP_FUNCTION(FUN_45b3d0)

struct Node_470360
{
    int f0;
    Vec3_b19 pos;
};

struct Body_470360
{
    int f0;
    Node_470360 *node;
};

struct Model_470360
{
    Body_470360 *body;
};

struct Info_470360
{
    Model_470360 *model;
};

struct Cam_470360
{
    Vec3_b19 offset;
    Vec3_b19 rot;
    char pad18[0x20 - 0x18];
    Mat_b19 mat;
    Mat_b19 prev;
};

struct Car_470360
{
    char pad[0x11];
    signed char course;
    char pad12[0x14 - 0x12];
    Vec3_b19 pos;
    char pad20[0x2c - 0x20];
    short rx;
    short ry;
    short rz;
    char pad32[0xc70 - 0x32];
    Cam_470360 cam;
};

Info_470360 *FUN_4866c0(int);

void FUN_470360(Car_470360 *car)
{
    Cam_470360 *cam = &car->cam;
    Vec3_b19 *rot = &cam->rot;
    Node_470360 *node = FUN_4866c0(car->course)->model->body->node;
    Vec3_b19 tmp;
    FUN_409f30();
    FUN_40a2d0(&car->pos);
    FUN_40a410(FUN_4493a0(car->ry) * 9.58738019e-05f);
    FUN_40a3e0(FUN_4493a0(car->rx) * 9.58738019e-05f);
    FUN_40a440(FUN_4493a0(car->rz) * 9.58738019e-05f);
    FUN_409ef0();
    FUN_40a240();
    FUN_40a7d0(&tmp, &cam->offset);
    FUN_40a010();
    FUN_449800(rot, &tmp);
    FUN_40a410(rot->y);
    FUN_40a3e0(rot->x);
    FUN_40a440(rot->z);
    FUN_40a290(0.0f, 0.0f, 12.0f);
    FUN_40a250(&cam->offset);
    FUN_40a010();
    FUN_409f30();
    cam->prev = cam->mat;
    FUN_40a2d0(&node->pos);
    FUN_40a410(rot->y);
    FUN_40a3e0(rot->x);
    FUN_40a440(rot->z);
    FUN_40a0d0(&cam->mat);
    FUN_40a010();
}

KEEP_FUNCTION(FUN_470360)

struct Music_4035f0
{
    int FUN_440dc0();
};

Music_4035f0 *FUN_4035f0();
extern short g_8367bc;
extern int g_836cec;
extern int g_780258;
extern char g_836ce8;
char FUN_43f9c0();
int FUN_44be40();
void FUN_4278c0(int);
void FUN_44b9c0();
void FUN_44b9d0();
void FUN_44b9e0();
void FUN_44b9f0();
void FUN_43f8c0(int);
int FUN_450240();

void FUN_49c840()
{
    if (g_8367bc > 0)
    {
        if (!FUN_43f9c0())
            g_8367bc--;
        if (g_8367bc == 0)
        {
            if (g_780258 == 6 || g_780258 == 4)
                g_836cec = 420;
            else
                g_836cec = 120;
        }
    }
    else if (g_836cec > 0 && --g_836cec == 0)
    {
        if (FUN_44be40())
            g_836cec = 1;
        else
        {
            FUN_4278c0(0x207);
            if (g_780258 == 2)
                FUN_44b9c0();
            else if (g_780258 == 5)
                FUN_44b9d0();
            else if (g_780258 == 6 || g_780258 == 4)
            {
                FUN_4278c0(0x869b);
                FUN_44b9e0();
            }
            else
                FUN_44b9f0();
        }
    }
    int track = FUN_4035f0()->FUN_440dc0();
    if (track != -1)
    {
        g_836ce8 = 1;
        FUN_43f8c0(track);
        return;
    }
    switch (FUN_450240())
    {
    case 2:
        FUN_43f8c0(0x14);
        break;
    case 1:
    case 3:
        FUN_43f8c0(0x13);
        break;
    case 5:
        FUN_43f8c0(0x15);
        break;
    case 4:
        FUN_43f8c0(0x16);
        break;
    }
}

KEEP_FUNCTION(FUN_49c840)

struct Car_4a2130
{
    char pad[4];
    unsigned char flags;
    char pad5[0x5c - 5];
    int mode;
    char pad60[4];
    unsigned short progress;
    char pad66[0x25e - 0x66];
    unsigned short laps;
    unsigned short last;
    unsigned short prev;
};

struct Lap_841b50
{
    unsigned short last;
    unsigned short laps;
};

extern int g_80fb14;
extern int g_680bd0;
extern Lap_841b50 g_841b50[];
char FUN_4957f0();
short FUN_43d470(int);

// NONMATCHING: needs FUN_43d470 without /GL (requested); then car pointer lands in esi instead of ebx
void FUN_4a2130(Car_4a2130 *car)
{
    int mode = car->mode;
    unsigned short rel = car->progress - car->last;
    unsigned short laps = car->laps;
    int moved = 0;
    rel += laps;
    short len;
    if (mode == 1)
    {
        len = FUN_43d470(0);
        if (len && (short)rel < -(len / 2))
        {
            laps += len + 1;
            goto check;
        }
        len = FUN_43d470(1);
        if (!len || (short)rel <= len / 2)
            goto store;
        laps += 0xffff - len;
    }
    else if (mode == 0)
    {
        len = FUN_43d470(1);
        if (len && (short)rel < -(len / 2))
        {
            laps += len + 1;
            goto check;
        }
        len = FUN_43d470(0);
        if (!len || (short)rel <= len / 2)
            goto store;
        laps += 0xffff - len;
    }
    else
        goto store;
check:
    moved = 1;
    if ((unsigned short)(car->progress + laps) < car->last)
        return;
    car->laps = laps;
store:
    unsigned short now = car->progress + car->laps;
    unsigned short old = car->last;
    car->last = now;
    car->prev = old;
    if ((car->flags & 1) && moved && (g_80fb14 || FUN_4957f0()) && g_680bd0 < 30)
    {
        g_841b50[g_680bd0].laps = car->laps;
        g_841b50[g_680bd0].last = car->last;
        g_680bd0++;
    }
}

KEEP_FUNCTION(FUN_4a2130)

struct Rect_4aff00
{
    int x0, y0, x1, y1;
};

struct Text_4aff00
{
    virtual void v0();
    virtual void v1();

    void FUN_48eee0(Rect_4aff00 r);
    void FUN_48e530(float, float);
    void FUN_48ef30(unsigned int);
    void FUN_48ef40(int);
};

struct Dialog_4aff00
{
    void FUN_48d0c0(const char *, const char *, int, float, float, float, float, int, int);
};

struct Part_4aff00
{
    void FUN_48e440();
};

struct Group_4aff00
{
    void FUN_4f4cd0(int);
};

struct Session_4aff00
{
    char pad[7];
    char hosting;
    char pad8[0x14 - 8];
    int count;
    Group_4aff00 *groups[16];
    Group_4aff00 *local;
    Group_4aff00 *host;
};

extern char g_6255d5[];
extern char g_5c51b0[];
extern int g_78026c;
extern Session_4aff00 *g_7d68ac_s4aff00;
void FUN_48ee80(void *, const char *, ...);
void FUN_440930();

struct Screen_4aff00
{
    char pad0[0x38];
    Part_4aff00 part;
    char pad39[0x4d0 - 0x39];
    int f4d0;
    Text_4aff00 text;
    char pad4d8[0x960 - 0x4d8];
    Dialog_4aff00 dialog;
    char pad961[0x1c05 - 0x961];
    char ready;

    bool FUN_48d6d0();
    bool FUN_4aff00();
};

bool Screen_4aff00::FUN_4aff00()
{
    FUN_48d6d0();
    ready = 1;
    f4d0 = 0;
    text.v1();
    Rect_4aff00 r;
    r.x0 = 0x6e;
    r.y0 = 0x8c;
    r.x1 = 0x212;
    r.y1 = 0x154;
    text.FUN_48eee0(r);
    text.FUN_48e530(120.0f, 180.0f);
    text.FUN_48ef30(0xff3f474a);
    text.FUN_48ef40(0x13);
    dialog.FUN_48d0c0(g_6255d5, g_6255d5, 0, 100.0f, 120.0f, 440.0f, 240.0f, 0x11, 0);
    part.FUN_48e440();
    FUN_48ee80(&text, g_5c51b0);
    FUN_440930();
    if ((g_78026c == 0xd || g_78026c == 0x10 || g_78026c == 0x12) && g_780258 == 4)
    {
        if (g_7d68ac_s4aff00->hosting)
        {
            for (int i = 0; i < g_7d68ac_s4aff00->count; i++)
            {
                if (g_7d68ac_s4aff00->groups[i] != g_7d68ac_s4aff00->local)
                    g_7d68ac_s4aff00->groups[i]->FUN_4f4cd0(4);
            }
            return true;
        }
        g_7d68ac_s4aff00->host->FUN_4f4cd0(4);
    }
    return true;
}

KEEP_METHOD(bool, Screen_4aff00, FUN_4aff00, ())

struct Peer_459f60
{
    unsigned short id;
    char pad2[6];
    int type;

    void FUN_4f4cd0(int);
};

struct Entry_459f60
{
    char pad[4];
    Peer_459f60 *peer;
    int id;
    char pending;
    char padd[2];
    char name[0x58 - 0xf];
    int time;
    char pad5c[0x6c - 0x5c];
};

struct Chat_459aa0
{
    void FUN_459aa0(int, char *);
};

struct Net_659930_b19
{
    char FUN_4164f0();
};

struct Session_459f60
{
    char pad[7];
    char hosting;
    char pad8[0x5c - 8];
    Peer_459f60 *host;
};

struct Car_459f60
{
    char pad[0x1054];
    unsigned int slot;
};

struct Entry_799d18_b19
{
    Car_459f60 *car;
    char pad[0x38];
};

extern int g_7f1938;
extern Chat_459aa0 g_7ee070;
extern Net_659930_b19 g_659930_b19;
extern Session_459f60 *g_7d68ac_s459f60;
extern Entry_799d18_b19 g_799d18_e459f60[];
char FUN_4f53b0();
void FUN_4401d0(int);

struct List_459f60
{
    unsigned int count;

    Entry_459f60 *entries()
    {
        return (Entry_459f60 *)this;
    }
    void FUN_459f60();
};

void List_459f60::FUN_459f60()
{
    for (unsigned int i = 0; i < count; i++)
    {
        int age = g_7f1938 - entries()[i].time;
        Entry_459f60 *e = &entries()[i];
        if (!FUN_4f53b0())
            age = 0;
        if (e->peer->id == e->id && (e->peer->type == 3 || e->peer->type == 4) && age < 0xff)
            continue;
        if (e->pending != 1)
            continue;
        if (g_659930_b19.FUN_4164f0())
        {
            int type = e->peer->type;
            if (type == 6)
                g_7ee070.FUN_459aa0(0x3cc, e->name);
            else if (type == 5)
                g_7ee070.FUN_459aa0(0x481, e->name);
            else
                g_7ee070.FUN_459aa0(0x481, e->name);
        }
        if (g_7d68ac_s459f60)
        {
            int left = g_7f1938 - e->time;
            if (FUN_4f53b0() && left >= 0xff)
            {
                if (i == 0)
                    g_7d68ac_s459f60->host->FUN_4f4cd0(0);
                else if (g_7d68ac_s459f60->hosting && e->peer->id == e->id)
                    e->peer->FUN_4f4cd0(0);
            }
        }
        for (unsigned int j = 0; j < count; j++)
        {
            if (g_799d18_e459f60[j].car->slot == i)
            {
                if (j != 0)
                    FUN_4401d0(j + 8);
                break;
            }
        }
        e->pending = 0;
    }
}

KEEP_METHOD(void, List_459f60, FUN_459f60, ())

struct Car_46ca60
{
    char pad[4];
    unsigned char flags;
    char pad5[0x5c - 5];
    int state;
    char pad60[4];
    short progress;
    char pad66[0x18c - 0x66];
    short start;
    char pad18e[0x324 - 0x18e];
    int kind;
    char pad328[0xb64 - 0x328];
    short timer;
    char padb66[0xc5c - 0xb66];
    unsigned int status;
};

struct Entry_46ca60
{
    Car_46ca60 *car;
    char pad[0x38];
};

extern int g_64e08c;
extern unsigned char g_79fb50[];
extern Entry_46ca60 g_799d18_e46ca60[24];
extern int g_680ad4;
int FUN_45c440();
short FUN_45c450();
short FUN_45c460();

void FUN_46ca60(int *busy)
{
    if (g_780258 != 2 || *busy != 0)
        return;
    if (g_64e08c == 0)
    {
        Entry_46ca60 *e = &g_799d18_e46ca60[1];
        for (int i = 1; i < 24; e++, i++)
        {
            if ((g_79fb50[i] & 3) != 2)
                continue;
            Car_46ca60 *c = e->car;
            if (c->flags & 1)
                continue;
            if (c->state)
                continue;
            if (c->kind == 6)
                continue;
            if (c->status & 0x40000)
                continue;
            if (c->status & 1)
                continue;
            c->timer = 60;
            c->status |= 1;
        }
        return;
    }
    int m = FUN_45c440();
    if (m != 2 && m != 6)
        return;
    short lo = FUN_45c450();
    short hi = FUN_45c460();
    for (int i = g_680ad4; i < 24; i++)
    {
        if ((g_79fb50[i] & 3) != 2)
            continue;
        Car_46ca60 *c = g_799d18_e46ca60[i].car;
        if (c->flags & 0x21)
            continue;
        if (c->state)
            continue;
        if (c->status & 0x40000)
            continue;
        if (c->kind == 6)
            continue;
        if (c->start < lo || c->start > hi)
            continue;
        if (c->progress >= lo && c->progress <= hi)
            continue;
        c->timer = 60;
        c->status |= 1;
    }
}

KEEP_FUNCTION(FUN_46ca60)
