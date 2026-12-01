// Game functions of the m3 share (batch er).
#include "matching.h"

struct Vec3_m3er
{
    float x, y, z;
};

struct Box_m3er
{
    float x;
    float y;
    float z;
    float r;
};

struct Cam_m3er
{
    char pad0[0xb4];
    int view;
    int fb8;
    float zmin;
    float zmax;
};

struct Obj_m3er
{
    char pad0[0x40];
    Vec3_m3er pos;
    float scale;
    float radius;
    unsigned int flags;
};

struct Slot_m3er
{
    Obj_m3er *obj;
    char pad4[0x38];
};

struct Range_m3er
{
    int start;
    int count;
};

extern Slot_m3er g_799b38[];
extern Slot_m3er g_79e368[40];
extern unsigned char g_79fb48[];
extern Range_m3er g_5da050[3];
extern Cam_m3er *g_79f574;
extern int g_84d8e0;

void FUN_4f0920();
void FUN_4f0c30();
void FUN_409f90(void *);
void FUN_40a010();
float FUN_449e70(int, Box_m3er *, Box_m3er *);

static inline int Visible_m3er(Cam_m3er *c, Box_m3er *a, Box_m3er *b)
{
    FUN_449e70(c->view, a, b);
    if (c->zmin > a->r - b->z)
        return 0;
    if (0.0f - b->z - a->r > c->zmax)
        return 0;
    if (b->x + b->r < -320.0f)
        return 0;
    if (b->x - b->r > 320.0f)
        return 0;
    if (-240.0f > b->y + b->r)
        return 0;
    if (b->y - b->r > 240.0f)
        return 0;
    return 1;
}

// NONMATCHING: first range loop keeps start in eax and the range pointer in edx; the player loop counts 0x134.. in ebp where we count from 0; the first inlined visibility test loads x before the radius
void FUN_4f0e40()
{
    FUN_4f0920();
    FUN_4f0c30();
    Cam_m3er *cam = g_79f574;
    g_84d8e0++;
    FUN_409f90((char *)cam + 0x140);
    int k;
    for (k = 0; k < 3; k++)
    {
        int i;
        int end = g_5da050[k].start + g_5da050[k].count;
        for (i = g_5da050[k].start; i < end; i++)
        {
            if ((g_79fb48[i] & 3) == 2)
            {
                Obj_m3er *o = g_799b38[i].obj;
                Box_m3er a;
                Box_m3er b;
                *(Vec3_m3er *)&a = o->pos;
                a.r = o->radius * o->scale;
                if (Visible_m3er(cam, &a, &b))
                    o->flags |= 1;
                else
                    o->flags &= ~1;
            }
        }
    }
    int j;
    for (j = 0; j < 40; j++)
    {
        int id = j + 0x134;
        if ((g_79fb48[id] & 3) == 2)
        {
            Obj_m3er *o = g_79e368[j].obj;
            Box_m3er a;
            Box_m3er b;
            *(Vec3_m3er *)&a = o->pos;
            a.r = o->radius * o->scale;
            if (Visible_m3er(cam, &a, &b))
                o->flags |= 1;
            else
                o->flags &= ~1;
        }
    }
    FUN_40a010();
}
KEEP_FUNCTION(FUN_4f0e40)
