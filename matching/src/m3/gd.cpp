#include "matching.h"

struct Vec3_m3gd
{
    float x, y, z;
};

struct Chan_m3gd
{
    char pad0[0x24];
    short count;
    char pad26[0x22];
};

struct Node_m3gd
{
    char pad0[0x44];
    char type;
    char kind;
    char pad46;
    char nchild;
    Chan_m3gd ch[3];
    char pad120[0x2d0 - 0x120];
    Vec3_m3gd ofs;
    Vec3_m3gd pos;
    Vec3_m3gd rot;
    Vec3_m3gd scale;
    Vec3_m3gd ofs_out;
    Vec3_m3gd pos_out;
    Vec3_m3gd rot_out;
    Vec3_m3gd scale_out;
    Node_m3gd **child;
    char pad334[4];
    int space;
};

extern int g_85b2e8;
extern int g_85b2e0;
extern int g_85b2e4;
extern int g_85b2c0;
extern int g_85b2b8;
extern float g_85b2c4;
extern float g_85b2d4;
extern float g_85b2d8;
extern float g_85b2dc;

void FUN_409f30();
void FUN_40a010();
void FUN_40a250(Vec3_m3gd *);
void FUN_40a290(float, float, float);
void FUN_40a410(float);
void FUN_40a470(float, float, float);
void FUN_519ce0(float *, float *);
float FUN_519c30(float);

static __forceinline void Pos_m3gd(Node_m3gd *n)
{
    if (g_85b2e8 & 4)
    {
        Vec3_m3gd *o = &n->pos_out;
        if (n->space != g_85b2e0 && n->space == g_85b2c0)
        {
            FUN_409f30();
            FUN_40a290(0.0f - g_85b2d4, 0.0f - g_85b2d8, 0.0f - g_85b2dc);
            FUN_40a410(0.0f - g_85b2c4);
            FUN_40a290(n->pos.x, n->pos.y, n->pos.z);
            FUN_40a250(o);
            FUN_40a010();
        }
        else
        {
            o->x = n->pos.x;
            o->y = n->pos.y;
            o->z = n->pos.z;
        }
    }
}

static __forceinline void Rot_m3gd(Node_m3gd *n)
{
    if (g_85b2e8 & 4)
    {
        Vec3_m3gd *o = &n->rot_out;
        if (n->space == g_85b2e0)
        {
            o->x = n->rot.x;
            o->y = n->rot.y;
            o->z = n->rot.z;
        }
        else if (n->space == g_85b2e4)
        {
            o->x = n->rot.x;
            o->y = FUN_519c30(n->rot.y - g_85b2c4);
            o->z = n->rot.z;
        }
        else if (n->space == g_85b2b8)
        {
            FUN_409f30();
            FUN_40a410(0.0f - g_85b2c4);
            FUN_40a470(n->rot.x, n->rot.y, n->rot.z);
            FUN_519ce0(&o->x, 0);
            FUN_40a010();
        }
        else
        {
            o->x = n->rot.x;
            o->y = n->rot.y;
            o->z = n->rot.z;
        }
    }
}

static __forceinline void Scale_m3gd(Node_m3gd *n)
{
    if (g_85b2e8 & 4)
    {
        Vec3_m3gd *o = &n->scale_out;
        if (n->space == g_85b2e0)
        {
            o->x = n->scale.x;
            o->y = n->scale.y;
            o->z = n->scale.z;
        }
        else
        {
            o->x = n->scale.x;
            o->y = n->scale.y;
            o->z = n->scale.z;
        }
    }
}

static __forceinline void Ofs_m3gd(Node_m3gd *n)
{
    if (g_85b2e8 & 4)
    {
        Vec3_m3gd *o = &n->ofs_out;
        if (g_85b2c4 != 0.0f && n->space != g_85b2c0 && n->space != g_85b2b8)
        {
            FUN_409f30();
            FUN_40a410(0.0f - g_85b2c4);
            FUN_40a290(n->ofs.x - g_85b2d4, n->ofs.y - g_85b2d8, n->ofs.z - g_85b2dc);
            FUN_40a250(o);
            FUN_40a010();
        }
        else
        {
            o->x = n->ofs.x - g_85b2d4;
            o->y = n->ofs.y - g_85b2d8;
            o->z = n->ofs.z - g_85b2dc;
        }
    }
}

static __forceinline bool Idle_m3gd(Node_m3gd *n)
{
    return n->ch[0].count == 0 && n->ch[1].count == 0 && n->ch[2].count == 0;
}

void FUN_519e60(Node_m3gd *n)
{
    Pos_m3gd(n);
    Rot_m3gd(n);
    Scale_m3gd(n);
}

void FUN_51a050(Node_m3gd *n)
{
    Node_m3gd *b;
    Node_m3gd *a;
    Node_m3gd *c;
    switch (n->kind)
    {
    case 1:
        a = n->child[0];
        c = a->child[0];
        if (Idle_m3gd(c))
            FUN_519e60(a);
        else
        {
            Ofs_m3gd(c);
            Scale_m3gd(a);
        }
        break;
    case 2:
        a = n->child[0];
        b = a->child[0];
        c = b->child[0];
        if (Idle_m3gd(c))
            FUN_519e60(a);
        else
        {
            Ofs_m3gd(c);
            Scale_m3gd(a);
        }
        if (Idle_m3gd(c))
            FUN_519e60(b);
        else
            Scale_m3gd(b);
        break;
    }
}

void FUN_51b260(Node_m3gd *n)
{
    switch (n->type)
    {
    case 0:
    case 1:
        FUN_519e60(n);
        break;
    case 2:
        FUN_519e60(n);
        FUN_51a050(n);
        break;
    case 4:
        Rot_m3gd(n);
        Scale_m3gd(n);
        break;
    }
    for (int i = 0; i < n->nchild; i++)
        FUN_51b260(n->child[i]);
}

KEEP_FUNCTION(FUN_51b260)
